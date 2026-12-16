#ifndef __CTRL_TIMER_H
#define __CTRL_TIMER_H

#include "stm32f10x.h"

/* 控制周期 10ms：72MHz/(7199+1)=10kHz，10kHz/(99+1)=100Hz */
#define CTRL_TIM              TIM4
#define CTRL_TIM_CLK          RCC_APB1Periph_TIM4
#define CTRL_TIM_PSC          7199
#define CTRL_TIM_ARR          99
#define CTRL_PERIOD_S         0.010f

extern volatile u8 ctrl_tick;

void CtrlTimer_Init(void);

#endif
