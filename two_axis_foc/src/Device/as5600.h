#ifndef COMMUNITY_AS5600_H
#define COMMUNITY_AS5600_H

#include <stdint.h>
#include <stdbool.h>

#include "iic.h"

#ifdef __cplusplus
extern "C" {
#endif

#define AS5600_I2C_ADDR       (0x36U)   /* 7bit 地址，固定不可改 */
#define AS5600_RESOLUTION     (4096U)   /* 12bit */

/* 关键寄存器 */
#define AS5600_REG_ZMCO       (0x00U)
#define AS5600_REG_ZPOS       (0x01U)
#define AS5600_REG_MPOS       (0x03U)
#define AS5600_REG_MANG       (0x05U)
#define AS5600_REG_CONF       (0x07U)
#define AS5600_REG_STATUS     (0x0BU)
#define AS5600_REG_RAW_ANGLE  (0x0CU)
#define AS5600_REG_ANGLE      (0x0EU)
#define AS5600_REG_AGC        (0x1AU)
#define AS5600_REG_MAGNITUDE  (0x1BU)

/* STATUS 寄存器位 */
#define AS5600_STATUS_MD      (1U << 5)  /* 检测到磁铁 */
#define AS5600_STATUS_ML      (1U << 4)  /* 磁铁太弱（距离太远） */
#define AS5600_STATUS_MH      (1U << 3)  /* 磁铁太强（距离太近） */

typedef struct
{
    iic_dev_t * i2c;           /* 复用的 I2C 设备，如 &g_i2c4_dev */
    float       zero_offset;   /* 零位偏移（弧度） */
    float       direction;     /* +1.0 或 -1.0，机械方向 */
} as5600_t;

/* 初始化：切换到 AS5600 地址（0x36），默认零位 0、方向 +1 */
fsp_err_t as5600_init(as5600_t * dev, iic_dev_t * i2c);

/* 读 12bit 原始角度 0..4095 */
fsp_err_t as5600_read_raw(as5600_t * dev, uint16_t * raw);

/* 读角度（弧度），已做方向系数与零位偏移，结果归一化到 [0, 2π) */
fsp_err_t as5600_read_angle(as5600_t * dev, float * rad);

/* 读角度（度） */
fsp_err_t as5600_read_angle_deg(as5600_t * dev, float * deg);

/* 读 STATUS 寄存器原始值 */
fsp_err_t as5600_read_status(as5600_t * dev, uint8_t * status);

/* 磁铁是否正常（MD=1 且 ML=MH=0） */
fsp_err_t as5600_magnet_ok(as5600_t * dev, bool * ok);

/* 读 AGC（自动增益，可辅助判断气隙是否合适） */
fsp_err_t as5600_read_agc(as5600_t * dev, uint8_t * agc);

#ifdef __cplusplus
}
#endif

#endif /* COMMUNITY_AS5600_H */
