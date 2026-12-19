#include <csp/csp_debug.h>

#include <csp/csp.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "server.h"

LOG_MODULE_REGISTER(server);

static csp_socket_t ping_sock;
static csp_socket_t rdp_sock;

static void handle_connection(csp_conn_t *conn) {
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
                csp_buffer_free(packet);
                break;
            default:
                csp_service_handler(packet);
                break;
        }
    }
    LOG_INF("No more packets received.");

    csp_close(conn);
}

static void server_task(void * p1, void * p2, void * p3) {
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Server task started");

    /* Wait for connections and then process packets on the connection */
    while (1) {
        csp_conn_t *conn = csp_accept(&ping_sock, 20);
        if (conn != NULL) {
            handle_connection(conn);
        }

        conn = csp_accept(&rdp_sock, 20);
        if (conn != NULL) {
            handle_connection(conn);
        }
    }
}

K_THREAD_DEFINE(p_server_thread, 2048,
                server_task, NULL, NULL, NULL,
                0, 0, K_TICKS_FOREVER);

int server_start(void) {
    int error = csp_bind(&ping_sock, CSP_PING);
    if (error != CSP_ERR_NONE) {
        LOG_ERR("Failed to bind ping socket, error: %d", error);
        return error;
    }

    error = csp_listen(&ping_sock, 10);
    if (error != CSP_ERR_NONE) {
        LOG_ERR("Failed to listen on ping socket, error: %d", error);
        return error;
    }

    rdp_sock.opts = CSP_SO_RDPREQ;
    error = csp_bind(&rdp_sock, CSP_ANY);
    if (error != CSP_ERR_NONE) {
        LOG_ERR("Failed to bind RDP socket, error: %d", error);
        return error;
    }

    error = csp_listen(&rdp_sock, 10);
    if (error != CSP_ERR_NONE) {
        LOG_ERR("Failed to listen on RDP socket, error: %d", error);
        return error;
    }

    k_thread_start(p_server_thread);
    return CSP_ERR_NONE;
}