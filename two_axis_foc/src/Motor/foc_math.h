/*
 * foc_math.h - FOC 基础数学（与硬件无关）
 *
 * 约定：电压/电流均为标量浮点，单位 V。
 *   逆 Park：q 轴电压 -> α/β 轴
 *   逆 Clarke：α/β -> 三相
 *   SPWM：三相电压 -> 占空比 [0,1]
 */

#ifndef FOC_MATH_H
#define FOC_MATH_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FOC_TWO_PI    (6.28318530718f)
#define FOC_SQRT3_2   (0.86602540378f)   /* sqrt(3)/2 */

/* 逆 Park：把 q/d 轴电压转到 α/β 轴
 * ualpha = -uq*sin(θe) + ud*cos(θe)
 * ubeta  =  uq*cos(θe) + ud*sin(θe)
 */
void foc_park_inv(float ud, float uq, float theta_e, float * ualpha, float * ubeta);

/* 逆 Clarke（等幅值）：α/β 转三相
 * ua =  ualpha
 * ub = -0.5*ualpha + (√3/2)*ubeta
 * uc = -0.5*ualpha - (√3/2)*ubeta
 */
void foc_clarke_inv(float ualpha, float ubeta, float * ua, float * ub, float * uc);

/* SPWM：三相电压（相对母线中点）-> 占空比 [0,1]
 * duty = 0.5 + u/vdc
 */
void foc_spwm(float ua, float ub, float uc, float vdc, float * da, float * db, float * dc);

/* 角度归一化到 [0, 2π) */
float foc_normalize_2pi(float angle);

#ifdef __cplusplus
}
#endif

#endif /* FOC_MATH_H */
