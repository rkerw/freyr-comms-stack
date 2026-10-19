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
#include "client.h"
#include "server.h"


LOG_MODULE_REGISTER(main);


/* Commandline options */
static uint8_t server_address = 255;


static void router_task(void * p1, void * p2, void * p3) {

	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	/* Here there be routing */
	while (1) {
		csp_route_work();
	}
}

/* Server task - handles requests from clients */
/* End of server task */

/* Client task sending requests to server task */
/* End of client task */





K_THREAD_DEFINE(p_server_thread, 2048,
				server_task, NULL, NULL, NULL,
				0, 0, K_TICKS_FOREVER);

K_THREAD_DEFINE(p_client_thread, 2048,
				client_task, NULL, NULL, NULL,
				0, 0, K_TICKS_FOREVER);

K_THREAD_DEFINE(p_router_thread, 2048,
				router_task, NULL, NULL, NULL,
				0, 0, K_TICKS_FOREVER);




/* main - initialization of CSP and start of server/client tasks */
int main(int argc, char * argv[]) {

	LOG_INF("Starting main");

    uint8_t address = 0;

    LOG_INF("Initialising CSP");

    /* Init CSP */
    csp_init();

    /* Start router */
	k_thread_start(p_router_thread);

    /* Add interface(s) */
    csp_iface_t * default_iface = NULL;
    if (!default_iface) {
        /* no interfaces configured - run server and client in process, using loopback interface */
        server_address = address;
    }

    LOG_INF("Connection table");
    csp_conn_print_table();

    LOG_INF("Interfaces");
    csp_iflist_print();

    /* Start server thread */
	k_thread_start(p_server_thread);

    /* Start client thread */
	k_thread_start(p_client_thread);

    /* Wait for execution to end (ctrl+c) */
    while(1) {
    	k_sleep(K_USEC(10000));

        if (test_mode) {
            /* Test mode is intended for checking that host & client can exchange packets over loopback */
            if (server_received < 5) {
                LOG_INF("Serlolver received %u packets", server_received);
                exit(1);
            }
            LOG_INF("Serlolver received %u packets", server_received);
            exit(0);
        }
    }

    return 0;
}
