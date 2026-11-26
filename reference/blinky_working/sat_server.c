#include <stdio.h>
#include <csp/csp.h>
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/logging/log.h>

/* The devicetree node identifier for the "led0" alias. */
#define LED0_NODE DT_ALIAS(led0)


#define SERVER_PORT		10
#define SERVER_ADDRESS		1

LOG_MODULE_REGISTER(server);


/*
 * A build error on this line means your board is unsupported.
 * See the sample documentation for information on how to fix this.
 */
static const struct gpio_dt_spec led = GPIO_DT_SPEC_GET(LED0_NODE, gpios);

void server_task() {

	LOG_INF("Server task entered");

	//// Blinky example code ////
	int ret;
	bool led_state = true;

	if (!gpio_is_ready_dt(&led)) {
		LOG_ERR("LED GPIO device is not ready");
		return;
	}

	ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_ACTIVE);
	if (ret < 0) {
		LOG_ERR("LED GPIO config failed");
		return;
	}
	/////////////////////////////


	//// Server example code ////
	LOG_INF("Server task started");
	csp_socket_t sock = {0};/* Create socket with no specific socket options, e.g. accepts CRC32, HMAC, etc. if enabled during compilation */
	csp_bind(&sock, CSP_ANY);/* Bind socket to all ports, e.g. all incoming connections will be handled here */
	csp_listen(&sock, 10); /* Create a backlog of 10 connections, i.e. up to 10 new connections can be queued */
	/////////////////////////////


	while (1) {

		//// Blinky example code ////
		ret = gpio_pin_toggle_dt(&led);
		if (ret < 0) {
			return;
		}
		led_state = !led_state;
		/////////////////////////////


		//// Server example code ////
		csp_conn_t *conn; /* Wait for a new connection, 10000 mS timeout */
		if ((conn = csp_accept(&sock, 2000)) == NULL) {
			/* timeout */
			LOG_INF("Connection Timeout. LED state: %s", led_state ? "ON" : "OFF");
			continue;
		}

		LOG_INF("Accepted CSP connection: src=%u sport=%u dport=%d",
        	(unsigned int)csp_conn_src(conn),
        	(unsigned int)csp_conn_sport(conn),
        	csp_conn_dport(conn));

		csp_packet_t *packet; /* Read packets on connection, timeout is 100 mS */
		while ((packet = csp_read(conn, 50)) != NULL) {

		int dport = csp_conn_dport(conn);

    	LOG_INF("Received CSP packet: dport=%d len=%u",
            dport, (unsigned int)packet->length);

		switch (dport) {
			case SERVER_PORT:
				/* Process packet here */

				csp_buffer_free(packet);
				break;

			default:
				if (dport == CSP_PING) {
            		LOG_INF("Ping received; sending echo");
        		}

				/* Call the default CSP service handler, handle pings, buffer use, etc. */
				csp_service_handler(packet);
				break;
			}
		}

		csp_close(conn); /* Close current connection */
		/////////////////////////////

	}
}


K_THREAD_DEFINE(p_server_thread, 1024,
				server_task, NULL, NULL, NULL,
				0, 0, K_TICKS_FOREVER);

void start_server(void)
{
	k_thread_start(p_server_thread);
}