#include "as5600.h"

#define AS5600_TWO_PI (6.28318530718f)

static float as5600_normalize_2pi(float angle)
{
    while (angle < 0.0f)
    {
        angle += AS5600_TWO_PI;
    }
    while (angle >= AS5600_TWO_PI)
    {
        angle -= AS5600_TWO_PI;
    }
    return angle;
}

fsp_err_t as5600_init(as5600_t * dev, iic_dev_t * i2c)
{
    if ((dev == NULL) || (i2c == NULL))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    dev->i2c         = i2c;
    dev->zero_offset = 0.0f;
    dev->direction   = 1.0f;

    return iic_dev_set_slave(i2c, AS5600_I2C_ADDR);
}

fsp_err_t as5600_read_raw(as5600_t * dev, uint16_t * raw)
{
    uint8_t   buf[2];
    fsp_err_t err;

    if ((dev == NULL) || (raw == NULL))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    err = iic_dev_read_reg(dev->i2c, AS5600_REG_RAW_ANGLE, buf, 2U);
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    *raw = (uint16_t) ((((uint16_t) buf[0]) << 8) | buf[1]) & 0x0FFFU;
    return FSP_SUCCESS;
}

fsp_err_t as5600_read_angle(as5600_t * dev, float * rad)
{
    uint16_t  raw;
    float     angle;
    fsp_err_t err;

    if (rad == NULL)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    err = as5600_read_raw(dev, &raw);
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    angle = (float) raw * (AS5600_TWO_PI / (float) AS5600_RESOLUTION);
    angle = angle * dev->direction - dev->zero_offset;

    *rad = as5600_normalize_2pi(angle);
    return FSP_SUCCESS;
}

fsp_err_t as5600_read_angle_deg(as5600_t * dev, float * deg)
{
    float     rad;
    fsp_err_t err;

    if (deg == NULL)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    err = as5600_read_angle(dev, &rad);
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    *deg = rad * (360.0f / AS5600_TWO_PI);
    return FSP_SUCCESS;
}

fsp_err_t as5600_read_status(as5600_t * dev, uint8_t * status)
{
    if ((dev == NULL) || (status == NULL))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    return iic_dev_read_reg(dev->i2c, AS5600_REG_STATUS, status, 1U);
}

fsp_err_t as5600_magnet_ok(as5600_t * dev, bool * ok)
{
    uint8_t   status;
    fsp_err_t err;

    if (ok == NULL)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    err = as5600_read_status(dev, &status);
    if (err != FSP_SUCCESS)
    {
        return err;
    }

    *ok = ((status & AS5600_STATUS_MD) != 0U) &&
          ((status & AS5600_STATUS_ML) == 0U) &&
          ((status & AS5600_STATUS_MH) == 0U);
    return FSP_SUCCESS;
}

fsp_err_t as5600_read_agc(as5600_t * dev, uint8_t * agc)
{
    if ((dev == NULL) || (agc == NULL))
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }

    return iic_dev_read_reg(dev->i2c, AS5600_REG_AGC, agc, 1U);
}
