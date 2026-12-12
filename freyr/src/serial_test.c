#include <csp/csp_debug.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#include <csp/csp.h>
#include <csp/drivers/usart.h>
#include <csp/csp_rtable.h>

#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/sys/printk.h>

#include <zephyr/device.h>
#include <zephyr/drivers/uart.h>

LOG_MODULE_REGISTER(usart);

static const struct device *const uart_dev = DEVICE_DT_GET(DT_ALIAS(uart2chirag));

int main(void)
{
    if (!device_is_ready(uart_dev)) {
        LOG_INF("Not ready");
        uart_poll_out();
        return -1;
    }

    uint8_t c;
    while (1) {
        if (uart_poll_in(uart_dev, &c) == 0) {

            LOG_INF("%s", c);
        }
        //k_sleep(K_USEC(1000));
    }
}