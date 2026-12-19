#pragma once

#include <csp/csp.h>

/*
 * Register the selected communication medium as a CSP interface.
 * On success, out_iface receives the registered interface.
 */
int freyr_link_init(uint8_t local_address, csp_iface_t **out_iface);
