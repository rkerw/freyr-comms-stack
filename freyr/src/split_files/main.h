#pragma once

#include <stdlib.h>

/* Server port, the port the server listens on for incoming connections from the client. */
#define MY_SERVER_PORT		10
#define MY_SERVER_ADDRESS     1
#define MY_CLIENT_ADDRESS  2

extern unsigned int server_received;
extern unsigned int run_duration_in_sec; // Changed from static to extern

struct usart_context_t;