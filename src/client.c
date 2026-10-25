#include <csp/csp_debug.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#include <csp/csp.h>
#include <csp/drivers/usart.h>
#include <csp/drivers/can_socketcan.h>
#include <csp/interfaces/csp_if_zmqhub.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

#include "main.h"


LOG_MODULE_REGISTER(client);

void client_task(void * p1, void * p2, void * p3) {
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    LOG_INF("Client task started");

    static uint8_t server_address = 0;  // Where to define this?

    unsigned int count = 'A';  // Counts up using ascii characters

    while (1) {

        k_sleep(K_USEC(2000000));

        /* Send ping to server, timeout 1000 mS, ping size 100 bytes */
        int result = csp_ping(server_address, 10000, 100, CSP_O_NONE);
        LOG_INF("Ping address: %u, result %d [mS]", server_address, result);
        (void) result;

        /* Send data packet (string) to server */

        /* 1. Connect to host on 'server_address', port MY_SERVER_PORT with regular UDP-like protocol and 1000 ms timeout */
        csp_conn_t * conn = csp_connect(CSP_PRIO_NORM, server_address, MY_SERVER_PORT, 10000, CSP_O_NONE);
        if (conn == NULL) {
            /* Connect failed */
            LOG_INF("Connection failed");
            return;
        }

        /* 2. Get packet buffer for message/data */
        csp_packet_t * packet = csp_buffer_get(0);
        if (packet == NULL) {
            LOG_INF("Failed to get buffer");
            csp_close(conn);
        }

        /* 3. Copy data to packet */
        memcpy(packet->data, "Hello world ", 12);
        memcpy(packet->data + 12, &count, 1);
        memset(packet->data + 13, 0, 1);
        count++;

        /* 4. Set packet length */
        packet->length = (strlen((char *) packet->data) + 1); /* include the 0 termination */

        /* 5. Send packet */
        csp_send(conn, packet);

        /* 6. Close connection */
        csp_close(conn);
    }

}