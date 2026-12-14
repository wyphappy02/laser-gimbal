#include "gpt.h"

fsp_err_t gpt_ch_init(gpt_ch_t * ch, timer_instance_t const * inst, timer_cfg_t const * cfg)
{
    timer_info_t info;
    fsp_err_t    err;

    if ((ch == NULL) || (inst == NULL) || (cfg == NULL))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    ch->p_inst      = inst;
    ch->period_counts = 0U;
    ch->running     = false;

    err = inst->p_api->open(inst->p_ctrl, cfg);
    if (FSP_SUCCESS != err)
    {
        return err;
    }

    err = inst->p_api->infoGet(inst->p_ctrl, &info);
    if (FSP_SUCCESS == err)
    {
        ch->period_counts = info.period_counts;
    }

    return FSP_SUCCESS;
}

fsp_err_t gpt_ch_start(gpt_ch_t * ch)
{
    if (ch == NULL)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    ch->running = true;
    return ch->p_inst->p_api->start(ch->p_inst->p_ctrl);
}

fsp_err_t gpt_ch_stop(gpt_ch_t * ch)
{
    if (ch == NULL)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    ch->running = false;
    return ch->p_inst->p_api->stop(ch->p_inst->p_ctrl);
}

void gpt_ch_set_duty(gpt_ch_t * ch, float duty)
{
    uint32_t counts;

    if ((ch == NULL) || (ch->period_counts == 0U))
    {
        return;
    }

    if (duty < 0.0f) { duty = 0.0f; }
    if (duty > 1.0f) { duty = 1.0f; }

    counts = (uint32_t) (duty * (float) ch->period_counts);
    (void) ch->p_inst->p_api->dutyCycleSet(ch->p_inst->p_ctrl, counts, GPT_IO_PIN_GTIOCA);
}

void gpt_ch_set_voltage(gpt_ch_t * ch, float voltage, float vdc)
{
    float duty;

    if (vdc <= 0.0f)
    {
        gpt_ch_set_duty(ch, 0.5f);
        return;
    }

    duty = 0.5f + voltage / vdc;
    gpt_ch_set_duty(ch, duty);
}
