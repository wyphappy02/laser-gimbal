/*
 * foc_math.c - FOC 基础数学实现
 */

#include "foc_math.h"

#include <math.h>

void foc_park_inv(float ud, float uq, float theta_e, float * ualpha, float * ubeta)
{
    float s = sinf(theta_e);
    float c = cosf(theta_e);

    *ualpha = -uq * s + ud * c;
    *ubeta  =  uq * c + ud * s;
}

void foc_clarke_inv(float ualpha, float ubeta, float * ua, float * ub, float * uc)
{
    *ua = ualpha;
    *ub = -0.5f * ualpha + FOC_SQRT3_2 * ubeta;
    *uc = -0.5f * ualpha - FOC_SQRT3_2 * ubeta;
}

void foc_spwm(float ua, float ub, float uc, float vdc, float * da, float * db, float * dc)
{
    float half;

    if (vdc <= 0.0f)
    {
        *da = 0.5f;
        *db = 0.5f;
        *dc = 0.5f;
        return;
    }

    half = 0.5f * vdc;

    *da = 0.5f + ua / vdc + 0.0f * half;
    *db = 0.5f + ub / vdc;
    *dc = 0.5f + uc / vdc;

    /* 钳制到 [0,1] */
    if (*da < 0.0f) { *da = 0.0f; }
    if (*da > 1.0f) { *da = 1.0f; }
    if (*db < 0.0f) { *db = 0.0f; }
    if (*db > 1.0f) { *db = 1.0f; }
    if (*dc < 0.0f) { *dc = 0.0f; }
    if (*dc > 1.0f) { *dc = 1.0f; }
}

float foc_normalize_2pi(float angle)
{
    while (angle < 0.0f)
    {
        angle += FOC_TWO_PI;
    }
    while (angle >= FOC_TWO_PI)
    {
        angle -= FOC_TWO_PI;
    }
    return angle;
}
