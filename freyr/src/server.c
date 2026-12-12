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
    const char * kiss_device = DEVICE_DT_NAME(DT_ALIAS(uart2));

    csp_iface_t * server_iface = NULL;
    csp_usart_conf_t conf = {
        .device = kiss_device,
        .baudrate = 9600,
        .databits = 8,
        .stopbits = 1,
        .paritysetting = 0,
    };
    int error = csp_usart_open_and_add_kiss_interface(&conf, "UART_SERVER", MY_SERVER_ADDRESS, &server_iface);
    if (error != CSP_ERR_NONE || server_iface == NULL) {
        LOG_INF("Failed to add KISS interface [%s], error: %d\n", kiss_device, error);
        exit(1);
    }

    LOG_INF("Interface registered: %s, address: %u", server_iface->name, server_iface->addr);


    // Print the list of interfaces (should see server_iface)
    csp_iflist_print();

    // address, netmask, iface, via
    int rtable_error = csp_rtable_set(MY_CLIENT_ADDRESS, -1, server_iface, CSP_NO_VIA_ADDRESS);
    if (rtable_error != CSP_ERR_NONE) {
        LOG_INF("Failed to add rtable entry, error: %d\n", rtable_error);
        exit(1);
    }

    LOG_INF("Route set in rtable");

    // Print routing table
    csp_rtable_print();



    /* Create socket with no specific socket options, e.g. accepts CRC32, HMAC, etc. if enabled during compilation */
    csp_socket_t sock = {0};

    /* Bind socket to all ports, e.g. all incoming connections will be handled here */
    csp_bind(&sock, CSP_ANY);

    /* Create a backlog of 10 connections, i.e. up to 10 new connections can be queued */
    csp_listen(&sock, 10);



    /* Wait for connections and then process packets on the connection */
    while (1) {

        /* Wait for a new connection, 10000 mS timeout */
        csp_conn_t *conn;
        if ((conn = csp_accept(&sock, 10000)) == NULL) {
            /* timeout */
            continue;
        }

        /* Read packets on connection, timeout is 100 mS */
        csp_packet_t *packet;
        while ((packet = csp_read(conn, 100)) != NULL) {
            switch (csp_conn_dport(conn)) {
                case MY_SERVER_PORT:
                    LOG_INF("%.*s", packet->length, (char *)packet->data);  // If dealing with text data
                    LOG_HEXDUMP_INF(packet->data, packet->length, "Payload bytes:");  // If dealing with raw byte payload
                    csp_buffer_free(packet);
                    break;
                default:
                    /* This example exposes management services; see doc/security.md. */
                    csp_service_handler(packet);  // handles ping
                    break;
            }
        }
        LOG_INF("No more packets received.");

        /* Close current connection */
        csp_close(conn);

    }

}