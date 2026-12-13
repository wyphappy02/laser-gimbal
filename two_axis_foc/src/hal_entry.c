/*
 * hal_entry.c - 二轴云台编码器验证（串口打印版）
 *
 * 串口：g_uart7（P613 TX / P614 RX），115200 8N1，与板载 CH343 调试口相连
 * 输出格式：
 *   enc1 raw=xxxx mag=x err=x | enc2 raw=xxxx mag=x err=x | loop=xxxx
 *
 * 判断：
 *   err=0 且 raw 随电机转动变化 -> 编码器通信正常
 *   mag=1 -> 磁铁安装正常
 */

#include "hal_data.h"
#include "uart.h"
#include "iic.h"
#include "as5600.h"

static uart_dev_t g_dbg;

static iic_dev_t g_i2c4_dev;
static iic_dev_t g_i2c5_dev;

static as5600_t g_enc1;
static as5600_t g_enc2;

/* ================= RASC 生成的回调：转发给 Community 封装 ================= */

void g_uart7_callback(uart_callback_args_t * p_args)
{
    uart_dev_on_event(&g_dbg, p_args);
}

void g_uart9_callback(uart_callback_args_t * p_args)
{
    FSP_PARAMETER_NOT_USED(p_args);
}

void sci_i2c4_master_callback(i2c_master_callback_args_t * p_args)
{
    iic_dev_on_event(&g_i2c4_dev, p_args);
}

void sci_i2c5_master_callback(i2c_master_callback_args_t * p_args)
{
    iic_dev_on_event(&g_i2c5_dev, p_args);
}

/* ================= 主函数 ================= */

void hal_entry(void)
{
    fsp_err_t err;
    uint32_t  loop = 0U;

    /* 1. 串口 g_uart7 */
    err = uart_dev_init(&g_dbg, &g_uart7, &g_uart7_cfg);
    FSP_PARAMETER_NOT_USED(err);

    /* 2. 两路 I2C */
    err = iic_dev_init(&g_i2c4_dev, &g_i2c4, &g_i2c4_cfg);
    FSP_PARAMETER_NOT_USED(err);

    err = iic_dev_init(&g_i2c5_dev, &g_i2c5, &g_i2c5_cfg);
    FSP_PARAMETER_NOT_USED(err);

    /* 3. 两个编码器，地址都是 0x36，各占一路 I2C */
    as5600_init(&g_enc1, &g_i2c4_dev);
    as5600_init(&g_enc2, &g_i2c5_dev);

    uart_dev_puts(&g_dbg, "\r\n=== AS5600 encoder test ===\r\n");

    for (;;)
    {
        uint16_t  raw1 = 0U;
        uint16_t  raw2 = 0U;
        bool      ok1  = false;
        bool      ok2  = false;
        fsp_err_t e1;
        fsp_err_t e2;

        e1 = as5600_read_raw(&g_enc1, &raw1);
        e2 = as5600_read_raw(&g_enc2, &raw2);

        (void) as5600_magnet_ok(&g_enc1, &ok1);
        (void) as5600_magnet_ok(&g_enc2, &ok2);

        uart_dev_printf(&g_dbg,
                        "enc1 raw=%4u mag=%u err=%d | enc2 raw=%4u mag=%u err=%d | loop=%lu\r\n",
                        (unsigned) raw1, ok1 ? 1U : 0U, (int) e1,
                        (unsigned) raw2, ok2 ? 1U : 0U, (int) e2,
                        (unsigned long) loop);

        loop++;
        R_BSP_SoftwareDelay(500, BSP_DELAY_UNITS_MILLISECONDS);
    }
}