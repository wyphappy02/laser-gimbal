#ifndef FOC_MOTOR_H
#define FOC_MOTOR_H

#include <stdint.h>
#include <stdbool.h>

#include "gpt.h"
#include "as5600.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    gpt_ch_t          phase[3];    /* 三相 PWM 通道 */
    bsp_io_port_pin_t en_pin;      /* 驱动使能脚 */
    as5600_t        * sensor;      /* 编码器 */
    float             pole_pairs;  /* 极对数，2804 = 7 */
    float             vdc;         /* 母线电压 */
    float             direction;   /* 机械方向 +1 / -1 */
    float             angle_offset;/* 电角度偏移 */
    float             voltage_limit;/* 最大输出电压 */
} foc_motor_t;

/* 初始化：逐路打开三相 GPT，EN 配成输出低；不自动使能 */
fsp_err_t foc_motor_init(foc_motor_t * m,
                         timer_instance_t const * t0, timer_cfg_t const * c0,
                         timer_instance_t const * t1, timer_cfg_t const * c1,
                         timer_instance_t const * t2, timer_cfg_t const * c2,
                         bsp_io_port_pin_t en_pin,
                         as5600_t * sensor, float pole_pairs, float vdc);

/* 使能/失能：启停三路 PWM + EN 拉高/拉低 */
void foc_motor_enable(foc_motor_t * m, bool enable);

/* 按三相电压输出（相对母线中点，±Vdc/2） */
void foc_motor_set_phase_voltage(foc_motor_t * m, float ua, float ub, float uc);

/* 阶段 1：固定 q 轴电压与电角度（锁定转子） */
void foc_motor_lock(foc_motor_t * m, float uq, float theta_e);

/* 阶段 2：用传感器角度驱动（开环跟随） */
void foc_motor_open_loop_sensor(foc_motor_t * m, float uq);

/* 输出归零（占空比 50%） */
void foc_motor_align_zero(foc_motor_t * m);

#ifdef __cplusplus
}
#endif

#endif /* FOC_MOTOR_H */
