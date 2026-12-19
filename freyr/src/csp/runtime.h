#pragma once

#include <csp/csp.h>

void csp_runtime_init(void);
int csp_runtime_add_route(uint8_t destination, csp_iface_t *iface);
void csp_runtime_start_router(void);
