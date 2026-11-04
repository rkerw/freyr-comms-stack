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


LOG_MODULE_REGISTER(csp_server_client);



static void router_task(void * p1, void * p2, void * p3) {

	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	/* Here there be routing */
	while (1) {
		csp_route_work();
	}
}


/* Server port, the port the server listens on for incoming connections from the client. */
#define MY_SERVER_PORT		10

/* Commandline options */
static uint8_t server_address = 255;

/* test mode, used for verifying that host & client can exchange packets over the loopback interface */
static bool test_mode = false;
static unsigned int server_received = 0;
static unsigned int run_duration_in_sec = 3;

/* Server task - handles requests from clients */
static void server_task(void * p1, void * p2, void * p3) {
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	LOG_INF("Server task started");

	/* Create socket with no specific socket options, e.g. accepts CRC32, HMAC, etc. if enabled during compilation */
	csp_socket_t sock = {0};

	/* Bind socket to all ports, e.g. all incoming connections will be handled here */
	csp_bind(&sock, CSP_ANY);

	/* Create a backlog of 10 connections, i.e. up to 10 new connections can be queued */
	csp_listen(&sock, 10);

	/* Wait for connections and then process packets on the connection */
	while (1) {

		k_sleep(K_USEC(10000));

		/* Wait for a new connection, 10000 mS timeout */
		csp_conn_t *conn;
		if ((conn = csp_accept(&sock, 10000)) == NULL) {
			/* timeout */
			continue;
		}

		/* Read packets on connection, timeout is 100 mS */
		csp_packet_t *packet;
		while ((packet = csp_read(conn, 50)) != NULL) {
			switch (csp_conn_dport(conn)) {
			case MY_SERVER_PORT:
				/* Process packet here */
				LOG_INF("Packet received on MY_SERVER_PORT: %s", (char *) packet->data);
				csp_buffer_free(packet);
				++server_received;
				break;

			default:
				/* This example exposes management services; see doc/security.md. */
				csp_service_handler(packet);
				break;
			}
		}

		/* Close current connection */
		csp_close(conn);

	}

}
/* End of server task */

/* Client task sending requests to server task */
static void client_task(void * p1, void * p2, void * p3) {
	ARG_UNUSED(p1);
	ARG_UNUSED(p2);
	ARG_UNUSED(p3);

	LOG_INF("Client task started");

	unsigned int count = 'A';

	while (1) {

		//usleep(test_mode ? 200000 : 1000000);
		k_sleep(K_USEC(2000000));

		/* Send ping to server, timeout 1000 mS, ping size 100 bytes */
		int result = csp_ping(server_address, 10000, 100, CSP_O_NONE);
		LOG_INF("Ping address: %u, result %d [mS]", server_address, result);
        (void) result;

		/* Send reboot request to server, the server has no actual implementation of csp_sys_reboot() and fails to reboot */
		csp_reboot(server_address);
		//LOG_INF("reboot system request sent to address: %u", server_address);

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
/* End of client task */

static void print_usage(void)
{
	LOG_INF("Usage:\n"
			  " -v <version>     set protocol version\n"
			  " -t               enable test mode\n"
			  " -T <duration>    enable test mode with running time in seconds\n"
			  " -h               print help\n");
}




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

	LOG_INF("starting main");

    uint8_t address = 0;
    int opt;
    while ((opt = getopt(argc, argv, "v:tT:h")) != -1) {
        switch (opt) {
            case 'a':
            	LOG_INF("case a");
                address = atoi(optarg);
                break;
            case 'r':
            	LOG_INF("case r");
                server_address = atoi(optarg);
                break;
			case 'v':
				LOG_INF("case v");
				csp_conf.version = atoi(optarg);
				break;
            case 't':
            	LOG_INF("case t");
                test_mode = true;
                break;
            case 'T':
            	LOG_INF("case T");
                test_mode = true;
                run_duration_in_sec = atoi(optarg);
                break;
            case 'h':
            	LOG_INF("case h");
				print_usage();
				exit(0);
                break;
            default:
            	LOG_INF("case default");
				print_usage();
                exit(1);
                break;
        }
    }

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
    //csp_conn_print_table();

    LOG_INF("Interfaces");
    //csp_iflist_print();

    /* Start server thread */
	k_thread_start(p_server_thread);

    /* Start client thread */
	k_thread_start(p_client_thread);

    /* Wait for execution to end (ctrl+c) */
    while(1) {
    	k_sleep(K_USEC(10000));
        //sleep(run_duration_in_sec);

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
