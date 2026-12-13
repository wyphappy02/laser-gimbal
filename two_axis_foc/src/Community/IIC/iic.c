#include "iic.h"

#include <string.h>

#define IIC_LOOP_PER_MS (12000U)

static bool iic_wait_flag(volatile bool * flag, uint32_t timeout_ms)
{
    uint32_t n = timeout_ms * IIC_LOOP_PER_MS;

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

static fsp_err_t iic_wait_done(iic_dev_t * dev)
{
    if (!dev->callback_mode)
    {
        return FSP_SUCCESS;     /* 阻塞模式：API 返回时已完成 */
    }
    return iic_wait_flag(&dev->done, dev->timeout_ms) ? FSP_SUCCESS : FSP_ERR_TIMEOUT;
}

fsp_err_t iic_dev_init(iic_dev_t * dev, i2c_master_instance_t const * inst, i2c_master_cfg_t const * cfg)
{
    if ((dev == NULL) || (inst == NULL) || (cfg == NULL))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    memset(dev, 0, sizeof(*dev));
    dev->p_inst        = inst;
    dev->p_cfg         = cfg;
    dev->slave_addr    = (uint8_t) cfg->slave;
    dev->done          = true;
    dev->timeout_ms    = 100U;
    dev->callback_mode = (cfg->p_callback != NULL);

    return inst->p_api->open(inst->p_ctrl, cfg);
}

fsp_err_t iic_dev_set_slave(iic_dev_t * dev, uint8_t addr)
{
    fsp_err_t err;

    if (dev == NULL)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }
    if (addr == dev->slave_addr)
    {
        return FSP_SUCCESS;
    }

    err = dev->p_inst->p_api->slaveAddressSet(dev->p_inst->p_ctrl, addr, I2C_MASTER_ADDR_MODE_7BIT);
    if (err == FSP_SUCCESS)
    {
        dev->slave_addr = addr;
    }
    return err;
}

fsp_err_t iic_dev_write(iic_dev_t * dev, uint8_t const * data, uint32_t len)
{
    fsp_err_t err;

    if ((dev == NULL) || (data == NULL) || (len == 0U))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    dev->done = false;
    err = dev->p_inst->p_api->write(dev->p_inst->p_ctrl, (uint8_t *) data, len, false);
    if (err != FSP_SUCCESS)
    {
        return err;
    }
    return iic_wait_done(dev);
}

fsp_err_t iic_dev_read(iic_dev_t * dev, uint8_t * data, uint32_t len)
{
    fsp_err_t err;

    if ((dev == NULL) || (data == NULL) || (len == 0U))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    dev->done = false;
    err = dev->p_inst->p_api->read(dev->p_inst->p_ctrl, data, len, false);
    if (err != FSP_SUCCESS)
    {
        return err;
    }
    return iic_wait_done(dev);
}

fsp_err_t iic_dev_read_reg(iic_dev_t * dev, uint8_t reg, uint8_t * data, uint32_t len)
{
    fsp_err_t err;

    if ((dev == NULL) || (data == NULL) || (len == 0U))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    /* 阶段1：写寄存器地址，restart=true 保持总线，不发 STOP */
    dev->done = false;
    err = dev->p_inst->p_api->write(dev->p_inst->p_ctrl, &reg, 1U, true);
    if (err != FSP_SUCCESS)
    {
        return err;
    }
    err = iic_wait_done(dev);
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    /* 阶段2：读数据，结束发 STOP */
    dev->done = false;
    err = dev->p_inst->p_api->read(dev->p_inst->p_ctrl, data, len, false);
    if (err != FSP_SUCCESS)
    {
        return err;
    }
    return iic_wait_done(dev);
}

fsp_err_t iic_dev_write_reg(iic_dev_t * dev, uint8_t reg, uint8_t const * data, uint32_t len)
{
    uint8_t   buf[8];
    uint32_t  total;
    fsp_err_t err;

    if ((dev == NULL) || (data == NULL) || (len == 0U) || (len > (sizeof(buf) - 1U)))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    buf[0] = reg;
    memcpy(&buf[1], data, len);
    total = len + 1U;

    dev->done = false;
    err = dev->p_inst->p_api->write(dev->p_inst->p_ctrl, buf, total, false);
    if (err != FSP_SUCCESS)
    {
        return err;
    }
    return iic_wait_done(dev);
}

void iic_dev_on_event(iic_dev_t * dev, i2c_master_callback_args_t * args)
{
    if ((dev == NULL) || (args == NULL))
    {
        return;
    }

    switch (args->event)
    {
        case I2C_MASTER_EVENT_TX_COMPLETE:
        case I2C_MASTER_EVENT_RX_COMPLETE:
        case I2C_MASTER_EVENT_ABORTED:
        {
            dev->done = true;
            break;
        }
        default:
        {
            break;
        }
    }
}
