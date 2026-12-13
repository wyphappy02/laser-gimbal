#include "uart.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* 粗略的超时循环计数，仅防止死等，不追求精确 */
#define UART_LOOP_PER_MS (12000U)

static bool uart_wait_flag(volatile bool * flag, uint32_t timeout_ms)
{
    uint32_t n = timeout_ms * UART_LOOP_PER_MS;

    while (!(*flag))
    {
        if (n == 0U)
        {
            return false;
        }
        n--;
    }
    return true;
}

fsp_err_t uart_dev_init(uart_dev_t * dev, uart_instance_t const * inst, uart_cfg_t const * cfg)
{
    if ((dev == NULL) || (inst == NULL) || (cfg == NULL))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    memset(dev, 0, sizeof(*dev));
    dev->p_inst        = inst;
    dev->p_cfg         = cfg;
    dev->tx_done       = true;
    dev->timeout_ms    = 1000U;
    dev->callback_mode = (cfg->p_callback != NULL);

    return inst->p_api->open(inst->p_ctrl, cfg);
}

fsp_err_t uart_dev_write(uart_dev_t * dev, void const * data, uint32_t len)
{
    fsp_err_t err;

    if ((dev == NULL) || (data == NULL) || (len == 0U))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    if (dev->callback_mode)
    {
        dev->tx_done = false;
        err = dev->p_inst->p_api->write(dev->p_inst->p_ctrl, (uint8_t const *) data, len);
        if (err != FSP_SUCCESS)
        {
            return err;
        }
        return uart_wait_flag(&dev->tx_done, dev->timeout_ms) ? FSP_SUCCESS : FSP_ERR_TIMEOUT;
    }

    /* 阻塞模式：write 返回即表示发送完成 */
    return dev->p_inst->p_api->write(dev->p_inst->p_ctrl, (uint8_t const *) data, len);
}

fsp_err_t uart_dev_puts(uart_dev_t * dev, char const * str)
{
    if (str == NULL)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }
    return uart_dev_write(dev, str, (uint32_t) strlen(str));
}

int uart_dev_printf(uart_dev_t * dev, char const * fmt, ...)
{
    char    buf[160];
    va_list ap;
    int     n;

    va_start(ap, fmt);
    n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    if (n <= 0)
    {
        return n;
    }
    if (n > (int) sizeof(buf))
    {
        n = (int) sizeof(buf);
    }

    if (uart_dev_write(dev, buf, (uint32_t) n) != FSP_SUCCESS)
    {
        return -1;
    }
    return n;
}

void uart_dev_on_event(uart_dev_t * dev, uart_callback_args_t * args)
{
    if ((dev == NULL) || (args == NULL))
    {
        return;
    }

    if (args->event == UART_EVENT_TX_COMPLETE)
    {
        dev->tx_done = true;
    }
}
