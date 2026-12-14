#ifndef COMMUNITY_GPT_H
#define COMMUNITY_GPT_H

#include <stdint.h>
#include <stdbool.h>

#include "hal_data.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    timer_instance_t const * p_inst; 
    uint32_t                 period_counts;
    bool                     running;
} gpt_ch_t;

/* 初始化：打开通道并读取周期计数 */
fsp_err_t gpt_ch_init(gpt_ch_t * ch, timer_instance_t const * inst, timer_cfg_t const * cfg);

/* 启动/停止 PWM 输出 */
fsp_err_t gpt_ch_start(gpt_ch_t * ch);
fsp_err_t gpt_ch_stop(gpt_ch_t * ch);

/* 设置占空比，范围 [0,1] */
void gpt_ch_set_duty(gpt_ch_t * ch, float duty);

/* 按电压设置占空比：0V -> 50%，+Vdc/2 -> 100%，-Vdc/2 -> 0% */
void gpt_ch_set_voltage(gpt_ch_t * ch, float voltage, float vdc);

#ifdef __cplusplus
}
#endif

#endif /* COMMUNITY_GPT_H */
