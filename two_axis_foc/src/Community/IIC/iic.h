#ifndef COMMUNITY_IIC_H
#define COMMUNITY_IIC_H

#include <stdint.h>
#include <stdbool.h>

#include "hal_data.h"
#include "r_i2c_master_api.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    i2c_master_instance_t const * p_inst;       /* RASC 实例，如 &g_i2c4       */
    i2c_master_cfg_t const      * p_cfg;        /* RASC 配置，如 &g_i2c4_cfg   */
    uint8_t                       slave_addr;   /* 当前 7bit 从机地址          */
    volatile bool                 done;         /* 中断模式传输完成标志        */
    uint32_t                      timeout_ms;   /* 等待超时（毫秒）            */
    bool                          callback_mode;/* 是否走中断（由配置判定）    */
} iic_dev_t;

/* 初始化：打开外设，从配置里取默认从机地址 */
fsp_err_t iic_dev_init(iic_dev_t * dev, i2c_master_instance_t const * inst, i2c_master_cfg_t const * cfg);

/* 切换从机地址（7bit） */
fsp_err_t iic_dev_set_slave(iic_dev_t * dev, uint8_t addr);

/* 写数据（不含寄存器地址） */
fsp_err_t iic_dev_write(iic_dev_t * dev, uint8_t const * data, uint32_t len);

/* 读数据（不含寄存器地址） */
fsp_err_t iic_dev_read(iic_dev_t * dev, uint8_t * data, uint32_t len);

/* 读寄存器：先写 1 字节寄存器地址（restart），再读 len 字节 */
fsp_err_t iic_dev_read_reg(iic_dev_t * dev, uint8_t reg, uint8_t * data, uint32_t len);

/* 写寄存器：寄存器地址 + 数据连续写 */
fsp_err_t iic_dev_write_reg(iic_dev_t * dev, uint8_t reg, uint8_t const * data, uint32_t len);

/* 把 FSP 回调事件转发给本模块（中断模式在用户回调里调用） */
void iic_dev_on_event(iic_dev_t * dev, i2c_master_callback_args_t * args);

#ifdef __cplusplus
}
#endif

#endif /* COMMUNITY_IIC_H */
