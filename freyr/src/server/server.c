#include <csp/csp.h>

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "server.h"

LOG_MODULE_REGISTER(server);

/* Separate sockets keep the built-in CSP ping service isolated from
 * application connections.  Sockets are initialized explicitly for clarity;
 * libCSP expects them to remain valid for the lifetime of the server task.
 */
static csp_socket_t ping_socket = {0};
static csp_socket_t rdp_socket = {0};

typedef const char *(*server_command_handler_t)(const csp_packet_t *packet);

typedef struct {
    const char *request;
    server_command_handler_t handler;
    bool prefix_match;
} server_command_t;

static const char *get_telemetry(const csp_packet_t *packet) {
    ARG_UNUSED(packet);

    static char response[2049];
    static bool seeded;

    if (!seeded) {
        srand((unsigned int)k_cycle_get_32());
        seeded = true;
    }

    for (size_t i = 0; i < sizeof(response) - 1; i++) {
        response[i] = (char)(' ' + rand() % ('~' - ' ' + 1));
    }
    response[sizeof(response) - 1] = '\0';

    return response;
}

static const char *get_payload(const csp_packet_t *packet) {
    ARG_UNUSED(packet);
    return "PAYLOAD";
}

static const char *count_tle_bytes(const csp_packet_t *packet) {
    static char response[16];
    snprintk(response, sizeof(response), "%u", (unsigned int)packet->length);
    return response;
}

static const server_command_t commands[] = {
    {"GET_TELEMETRY", get_telemetry, false},
    {"GET_PAYLOAD", get_payload, false},
    {"TLE", count_tle_bytes, true},
};

static void send_response(csp_conn_t *conn, const char *response, size_t length) {
    int error = csp_sfp_send(conn, response, length, 240, 1000);
    if (error != CSP_ERR_NONE) {
        LOG_ERR("Failed to send SFP response, error: %d", error);
        return;
    }

    LOG_INF("Sent SFP response: %u bytes", (unsigned int)length);
}

static void handle_command(csp_conn_t *conn, const csp_packet_t *packet) {
    for (size_t i = 0; i < sizeof(commands) / sizeof(commands[0]); i++) {
        size_t request_length = strlen(commands[i].request);
        bool request_matches = commands[i].prefix_match
                                   ? packet->length >= request_length
                                   : packet->length == request_length;
        if (request_matches &&
            memcmp(packet->data, commands[i].request, request_length) == 0) {
            /* Handlers return a null-terminated string that can be sent without
             * modifying or retaining the received packet.
             */
            const char *response = commands[i].handler(packet);
            send_response(conn, response, strlen(response));
            return;
        }
    }
}

static void handle_connection(csp_conn_t *conn) {
    /* Ping connections are non-RDP; application connections are expected to
     * use RDP.  Close mismatches instead of dispatching packets incorrectly.
     */
    int is_rdp = (csp_conn_flags(conn) & CSP_FRDP) != 0;
    int require_rdp = csp_conn_dport(conn) != CSP_PING;
    if (is_rdp != require_rdp) {
        csp_close(conn);
        return;
    }

    csp_packet_t *packet;
    while ((packet = csp_read(conn, 100)) != NULL) {
        switch (csp_conn_dport(conn)) {
            case MY_SERVER_PORT:
                LOG_INF("%.*s", packet->length, (char *)packet->data);
                LOG_HEXDUMP_INF(packet->data, packet->length, "Payload bytes:");
                handle_command(conn, packet);
                csp_buffer_free(packet);
                break;
            default:
                /* Built-in ports such as ping are handled by libCSP. */
                csp_service_handler(packet);
                break;
        }
    }
    LOG_INF("No more packets received.");

    csp_close(conn);
}

static void server_task(void *p1, void *p2, void *p3) {
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Server task started");

    /* Poll both sockets: the ping socket handles CSP_PING and the RDP socket
     * accepts application traffic bound to other destination ports.
     */
    while (1) {
        csp_conn_t *conn = csp_accept(&ping_socket, 20);
        if (conn != NULL) {
            handle_connection(conn);
        }

        conn = csp_accept(&rdp_socket, 20);
        if (conn != NULL) {
            handle_connection(conn);
        }
    }
}

K_THREAD_DEFINE(p_server_thread, 2048,
                server_task, NULL, NULL, NULL,
                0, 0, K_TICKS_FOREVER);

int server_start(void) {
    int error = csp_bind(&ping_socket, CSP_PING);
    if (error != CSP_ERR_NONE) {
        LOG_ERR("Failed to bind ping socket, error: %d", error);
        return error;
    }

    error = csp_listen(&ping_socket, 10);
    if (error != CSP_ERR_NONE) {
        LOG_ERR("Failed to listen on ping socket, error: %d", error);
        return error;
    }

    rdp_socket.opts = CSP_SO_RDPREQ;
    error = csp_bind(&rdp_socket, CSP_ANY);
    if (error != CSP_ERR_NONE) {
        LOG_ERR("Failed to bind RDP socket, error: %d", error);
        return error;
    }

    error = csp_listen(&rdp_socket, 10);
    if (error != CSP_ERR_NONE) {
        LOG_ERR("Failed to listen on RDP socket, error: %d", error);
        return error;
    }

    k_thread_start(p_server_thread);
    return CSP_ERR_NONE;
}