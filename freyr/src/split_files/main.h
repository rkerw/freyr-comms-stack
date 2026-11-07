#pragma once

#include <stdlib.h>

/* Server port, the port the server listens on for incoming connections from the client. */
#define MY_SERVER_PORT		10
#define MY_SERVER_ADDRESS     0
#define MY_CLIENT_ADDRESS  0

/* test mode, used for verifying that host & client can exchange packets over the loopback interface */
static unsigned int server_received = 0;
static unsigned int run_duration_in_sec = 3;

struct usart_context_t;