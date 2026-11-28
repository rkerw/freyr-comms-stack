#include <csp/csp_debug.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#include <csp/csp.h>
#include <csp/drivers/usart.h>
#include <csp/drivers/can_socketcan.h>
#include <csp/csp_rtable.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

#include "main.h"

LOG_MODULE_REGISTER(server);


void server_task(void * p1, void * p2, void * p3) {
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Server task started");

    // Add interface
    const char * kiss_device = DEVICE_DT_NAME(DT_ALIAS(usart0rowan));

    csp_iface_t * server_iface = NULL;
    csp_usart_conf_t conf = {
        .device = kiss_device,
        .baudrate = 115200,
        .databits = 8,
        .stopbits = 1,
        .paritysetting = 0,
    };
    int error = csp_usart_open_and_add_kiss_interface(&conf, "UART_SERVER", MY_SERVER_ADDRESS, &server_iface);
    if (error != CSP_ERR_NONE || server_iface == NULL) {
        LOG_ERR("Failed to add KISS interface [%s], error: %d", kiss_device, error);
        return;
    }
    server_iface->is_default = 1;

    LOG_INF("Interface registered: %s, address: %u", server_iface->name, server_iface->addr);


    /* Create socket with no specific socket options, e.g. accepts CRC32, HMAC, etc. if enabled during compilation */
    csp_socket_t sock = {0};

    /* Bind socket to all ports, e.g. all incoming connections will be handled here */
    csp_bind(&sock, CSP_ANY);

    /* Create a backlog of 10 connections, i.e. up to 10 new connections can be queued */
    csp_listen(&sock, 10);
    LOG_INF("CSP server listening on all ports at address %u via %s",
            (unsigned int)server_iface->addr, server_iface->name);

    /* Wait for connections and then process packets on the connection */
    while (1) {

        k_sleep(K_USEC(10000));

        /* Wait for a new connection, 10000 mS timeout */
        csp_conn_t *conn;
        if ((conn = csp_accept(&sock, 10000)) == NULL) {
            LOG_INF("No CSP connection accepted (accept timed out)");
            continue;
        }

        LOG_INF("Accepted CSP connection: src=%u sport=%u dport=%u",
                (unsigned int)csp_conn_src(conn),
                (unsigned int)csp_conn_sport(conn),
                (unsigned int)csp_conn_dport(conn));

        /* Read packets on connection, timeout is 250 ms */
        csp_packet_t *packet;
        while ((packet = csp_read(conn, 250)) != NULL) {
            switch (csp_conn_dport(conn)) {
                case MY_SERVER_PORT:
                    /* Process packet here */
                    LOG_INF("Packet received on MY_SERVER_PORT: %s", (char *) packet->data);
                    csp_buffer_free(packet);
                    ++server_received;
                    break;

                case CSP_PING:
                    LOG_INF("CSP PING received: src=%u sport=%u",
                            (unsigned int)csp_conn_src(conn),
                            (unsigned int)csp_conn_sport(conn));
                    csp_service_handler(packet);
                    LOG_INF("CSP PING passed to service handler");
                    break;

                default:
                    /* This example exposes management services; see doc/security.md. */
                    LOG_INF("Handling CSP service packet: src=%u sport=%u dport=%u",
                            (unsigned int)csp_conn_src(conn),
                            (unsigned int)csp_conn_sport(conn),
                            (unsigned int)csp_conn_dport(conn));
                    csp_service_handler(packet);
                    break;
            }
        }

        /* Close current connection */
        csp_close(conn);

    }

}