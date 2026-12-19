#include <errno.h>

#include <csp/csp.h>
#include <csp/csp_debug.h>
#include <csp/drivers/usart.h>

#include <zephyr/devicetree.h>
#include <zephyr/logging/log.h>

#include "link.h"

LOG_MODULE_REGISTER(uart_kiss);

int freyr_link_init(uint8_t local_address, csp_iface_t **out_iface) {
    if (out_iface == NULL) {
        return -EINVAL;
    }

    *out_iface = NULL;
    const char *device = DEVICE_DT_NAME(DT_ALIAS(uart2));
    csp_usart_conf_t config = {
        .device = device,
        .baudrate = 9600,
        .databits = 8,
        .stopbits = 1,
        .paritysetting = 0,
    };

    int error = csp_usart_open_and_add_kiss_interface(
        &config, "UART_SERVER", local_address, out_iface);
    if (error != CSP_ERR_NONE) {
        LOG_ERR("Failed to add KISS interface [%s], error: %d", device, error);
        return error;
    }

    if (*out_iface == NULL) {
        LOG_ERR("KISS interface [%s] was not created", device);
        return -EIO;
    }

    LOG_INF("Interface registered: %s, address: %u",
            (*out_iface)->name, (*out_iface)->addr);
    csp_iflist_print();

    return CSP_ERR_NONE;
}
