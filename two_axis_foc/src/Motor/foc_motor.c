#include "foc_motor.h"

#include "foc_math.h"

fsp_err_t foc_motor_init(foc_motor_t * m,
                         timer_instance_t const * t0, timer_cfg_t const * c0,
                         timer_instance_t const * t1, timer_cfg_t const * c1,
                         timer_instance_t const * t2, timer_cfg_t const * c2,
                         bsp_io_port_pin_t en_pin,
                         as5600_t * sensor, float pole_pairs, float vdc)
{
    timer_instance_t const * insts[3] = { t0, t1, t2 };
    timer_cfg_t const      * cfgs[3]  = { c0, c1, c2 };
    fsp_err_t                err;

    if ((m == NULL) || (sensor == NULL))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    for (uint32_t i = 0U; i < 3U; i++)
    {
        err = gpt_ch_init(&m->phase[i], insts[i], cfgs[i]);
        if (FSP_SUCCESS != err)
        {
            return err;
        }
    }

    /* EN 脚：配置为输出低，先关驱动 */
    m->en_pin = en_pin;
    (void) R_IOPORT_PinCfg(&g_ioport_ctrl, en_pin, IOPORT_CFG_PORT_DIRECTION_OUTPUT);
    (void) R_IOPORT_PinWrite(&g_ioport_ctrl, en_pin, BSP_IO_LEVEL_LOW);

    m->sensor        = sensor;
    m->pole_pairs    = pole_pairs;
    m->vdc           = vdc;
    m->direction     = 1.0f;
    m->angle_offset  = 0.0f;
    m->voltage_limit = 0.5f * vdc;

    return FSP_SUCCESS;
}

void foc_motor_enable(foc_motor_t * m, bool enable)
{
    for (uint32_t i = 0U; i < 3U; i++)
    {
        if (enable)
        {
            (void) gpt_ch_start(&m->phase[i]);
        }
        else
        {
            (void) gpt_ch_stop(&m->phase[i]);
        }
    }

    (void) R_IOPORT_PinWrite(&g_ioport_ctrl, m->en_pin,
                             enable ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW);
}

void foc_motor_set_phase_voltage(foc_motor_t * m, float ua, float ub, float uc)
{
    gpt_ch_set_voltage(&m->phase[0], ua, m->vdc);
    gpt_ch_set_voltage(&m->phase[1], ub, m->vdc);
    gpt_ch_set_voltage(&m->phase[2], uc, m->vdc);
}

void foc_motor_lock(foc_motor_t * m, float uq, float theta_e)
{
    float ualpha;
    float ubeta;
    float ua;
    float ub;
    float uc;

    if (uq > m->voltage_limit) { uq = m->voltage_limit; }
    if (uq < -m->voltage_limit) { uq = -m->voltage_limit; }

    foc_park_inv(0.0f, uq, theta_e, &ualpha, &ubeta);
    foc_clarke_inv(ualpha, ubeta, &ua, &ub, &uc);
    foc_motor_set_phase_voltage(m, ua, ub, uc);
}

void foc_motor_open_loop_sensor(foc_motor_t * m, float uq)
{
    float mech;
    float theta_e;

    if (as5600_read_angle(m->sensor, &mech) != FSP_SUCCESS)
    {
        return;
    }

    theta_e = mech * m->pole_pairs * m->direction + m->angle_offset;
    foc_motor_lock(m, uq, theta_e);
}

void foc_motor_align_zero(foc_motor_t * m)
{
    foc_motor_set_phase_voltage(m, 0.0f, 0.0f, 0.0f);
}
