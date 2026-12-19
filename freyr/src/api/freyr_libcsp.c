#include "freyr_libcsp.h"

#include "csp/config.h"
#include "csp/runtime.h"
#include "link/link.h"
#include "server/server.h"

int freyr_libcsp_start_server(void) {
    /* Compose the layers here so the public API and application stay transport-agnostic. */
    csp_runtime_init();

    csp_iface_t *iface = NULL;
    int error = freyr_link_init(MY_SERVER_ADDRESS, &iface);
    if (error != CSP_ERR_NONE) {
        return error;
    }

    error = csp_runtime_add_route(MY_CLIENT_ADDRESS, iface);
    if (error != CSP_ERR_NONE) {
        return error;
    }

    error = server_start();
    if (error != CSP_ERR_NONE) {
        return error;
    }

    csp_runtime_start_router();
    return CSP_ERR_NONE;
}
