#ifndef __PID_H
#define __PID_H

#include "stm32f10x.h"

typedef struct
{
    float Kp;
    float Ki;
    float Kd;

    float target;        /* 目标值 */
    float actual;        /* 实际值 */

    float err;           /* e(k)   */
    float err_1;         /* e(k-1) */
    float err_2;         /* e(k-2) */

    float out;           /* 输出（累积后） */
    float out_max;
    float out_min;

    float integral;      /* 积分项（位置式用，增量式仅记录） */
} PID_t;

void  PID_Init(PID_t *pid, float kp, float ki, float kd, float out_max, float out_min);
void  PID_SetParam(PID_t *pid, float kp, float ki, float kd);
void  PID_Reset(PID_t *pid);
float PID_Calc(PID_t *pid, float target, float actual);

#endif
