#ifndef COMMUNITY_UART_H
#define COMMUNITY_UART_H

#include <stdint.h>
#include <stdbool.h>

#include "hal_data.h"       /* FSP 基础类型 fsp_err_t / FSP_HEADER 等 */
#include "r_uart_api.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uart_instance_t const * p_inst;       /* RASC 实例，如 &g_uart7       */
    uart_cfg_t const      * p_cfg;        /* RASC 配置，如 &g_uart7_cfg   */
    volatile bool           tx_done;      /* 中断模式下的发送完成标志      */
    uint32_t                timeout_ms;   /* 等待发送完成超时（毫秒）      */
    bool                    callback_mode;/* 是否走中断/DTC（由配置判定）  */
} uart_dev_t;

/* 初始化：打开外设并记录实例/配置，返回 FSP_SUCCESS 表示成功 */
fsp_err_t uart_dev_init(uart_dev_t * dev, uart_instance_t const * inst, uart_cfg_t const * cfg);

/* 发送任意数据，阻塞直到发送完成或超时 */
fsp_err_t uart_dev_write(uart_dev_t * dev, void const * data, uint32_t len);

/* 发送以 '\0' 结尾的字符串 */
fsp_err_t uart_dev_puts(uart_dev_t * dev, char const * str);

/* 格式化发送，返回写入长度；负值表示失败 */
int uart_dev_printf(uart_dev_t * dev, char const * fmt, ...);

/* 把 FSP 回调事件转发给本模块（中断/DTC 模式在用户回调里调用） */
void uart_dev_on_event(uart_dev_t * dev, uart_callback_args_t * args);

#ifdef __cplusplus
}
#endif

#endif /* COMMUNITY_UART_H */
