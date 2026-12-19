#include <csp/csp.h>
#include <csp/csp_debug.h>
#include <csp/csp_rtable.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>

#include "runtime.h"

LOG_MODULE_REGISTER(csp_runtime);

static void router_task(void *p1, void *p2, void *p3) {
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    while (1) {
        csp_route_work();
        k_msleep(1);
    }
}

K_THREAD_DEFINE(p_router_thread, 2048,
                router_task, NULL, NULL, NULL,
                0, 0, K_TICKS_FOREVER);

void csp_runtime_init(void) {
    csp_init();
}

int csp_runtime_add_route(uint8_t destination, csp_iface_t *iface) {
    int error = csp_rtable_set(destination, -1, iface, CSP_NO_VIA_ADDRESS);
    if (error != CSP_ERR_NONE) {
        LOG_ERR("Failed to add route, error: %d", error);
        return error;
    }

    LOG_INF("Route set in rtable");
    csp_rtable_print();
    return CSP_ERR_NONE;
}

void csp_runtime_start_router(void) {
    k_thread_start(p_router_thread);
}
