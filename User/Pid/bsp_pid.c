#include "bsp_pid.h"

void PID_Init(PID_t *pid, float kp, float ki, float kd, float out_max, float out_min)
{
    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;

    pid->target = 0.0f;
    pid->actual = 0.0f;

    pid->err   = 0.0f;
    pid->err_1 = 0.0f;
    pid->err_2 = 0.0f;

    pid->out      = 0.0f;
    pid->out_max  = out_max;
    pid->out_min  = out_min;
    pid->integral = 0.0f;
}

void PID_SetParam(PID_t *pid, float kp, float ki, float kd)
{
    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;
}

void PID_Reset(PID_t *pid)
{
    pid->err   = 0.0f;
    pid->err_1 = 0.0f;
    pid->err_2 = 0.0f;
    pid->out   = 0.0f;
    pid->integral = 0.0f;
}

/* 增量式 PID：Δu = Kp*(e-e1) + Ki*e + Kd*(e-2*e1+e2)
   适合电机调速，抗积分饱和，输出再做限幅 */
float PID_Calc(PID_t *pid, float target, float actual)
{
    float du;

    pid->target = target;
    pid->actual = actual;

    pid->err = pid->target - pid->actual;

    du = pid->Kp * (pid->err - pid->err_1)
       + pid->Ki * pid->err
       + pid->Kd * (pid->err - 2.0f * pid->err_1 + pid->err_2);

    pid->out += du;

    /* 输出限幅（同时起到抗饱和作用） */
    if(pid->out > pid->out_max) pid->out = pid->out_max;
    if(pid->out < pid->out_min) pid->out = pid->out_min;

    /* 误差递推 */
    pid->err_2 = pid->err_1;
    pid->err_1 = pid->err;

    return pid->out;
}
