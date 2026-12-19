#pragma once

/* Destination port used for Freyr application commands. */
#define MY_SERVER_PORT 10

/*
 * Bind the ping and application sockets, start listening, and launch the
 * server thread.  Returns a libCSP error code.
 */
int server_start(void);
