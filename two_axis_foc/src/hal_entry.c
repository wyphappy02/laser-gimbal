#include "hal_data.h"
#include "uart.h"
#include "iic.h"
#include "as5600.h"
#include "foc_math.h"
#include "foc_motor.h"

static uart_dev_t g_dbg;

static iic_dev_t g_i2c4_dev;   /* yaw 编码器 */
static iic_dev_t g_i2c5_dev;   /* pitch 编码器 */

static as5600_t g_enc_yaw;
static as5600_t g_enc_pitch;

static foc_motor_t g_yaw_motor;
static foc_motor_t g_pitch_motor;

/* 参数 */
#define TEST_UQ          (6.0f)      /* 驱动电压 V */
#define OPENLOOP_HZ      (1.0f)      /* 电角速度频率 Hz */
#define CTRL_PERIOD_MS   (5U)        /* 控制周期 ms */
#define PRINT_DIV        (100U)      /* 每 100 次（500ms）打印一次 */

static float wrap_2pi(float a)
{
    while (a >= FOC_TWO_PI) { a -= FOC_TWO_PI; }
    while (a < 0.0f) { a += FOC_TWO_PI; }
    return a;
}

/* ================= RASC 回调转发 ================= */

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
    float     theta_e = 0.0f;
    float     omega_e = FOC_TWO_PI * OPENLOOP_HZ;
    float     dt      = (float) CTRL_PERIOD_MS / 1000.0f;
    uint32_t  loop    = 0U;

    /* 串口 */
    (void) uart_dev_init(&g_dbg, &g_uart7, &g_uart7_cfg);

    /* I2C + 编码器 */
    (void) iic_dev_init(&g_i2c4_dev, &g_i2c4, &g_i2c4_cfg);
    (void) iic_dev_init(&g_i2c5_dev, &g_i2c5, &g_i2c5_cfg);
    (void) as5600_init(&g_enc_yaw, &g_i2c4_dev);
    (void) as5600_init(&g_enc_pitch, &g_i2c5_dev);

    /* 驱动 */
    err = foc_motor_init(&g_yaw_motor,
                         &g_timer4, &g_timer4_cfg,
                         &g_timer5, &g_timer5_cfg,
                         &g_timer6, &g_timer6_cfg,
                         BSP_IO_PORT_07_PIN_07,
                         &g_enc_yaw, 7.0f, 12.0f);
    FSP_PARAMETER_NOT_USED(err);

    err = foc_motor_init(&g_pitch_motor,
                         &g_timer7, &g_timer7_cfg,
                         &g_timer8, &g_timer8_cfg,
                         &g_timer9, &g_timer9_cfg,
                         BSP_IO_PORT_07_PIN_08,
                         &g_enc_pitch, 7.0f, 12.0f);
    FSP_PARAMETER_NOT_USED(err);

    uart_dev_puts(&g_dbg, "\r\n=== FOC stage 2: open-loop spin ===\r\n");

    foc_motor_enable(&g_yaw_motor, false);
    foc_motor_enable(&g_pitch_motor, true);

    for (;;)
    {
        theta_e = wrap_2pi(theta_e + omega_e * dt);

        foc_motor_lock(&g_pitch_motor, TEST_UQ, theta_e);

        if ((loop % PRINT_DIV) == 0U)
        {
            uint16_t raw_pitch = 0U;

            (void) as5600_read_raw(&g_enc_pitch, &raw_pitch);

            uart_dev_printf(&g_dbg, "pitch raw=%4u | loop=%lu\r\n",
                            (unsigned) raw_pitch, (unsigned long) loop);
        }

        loop++;
        R_BSP_SoftwareDelay(CTRL_PERIOD_MS, BSP_DELAY_UNITS_MILLISECONDS);
    }
}
