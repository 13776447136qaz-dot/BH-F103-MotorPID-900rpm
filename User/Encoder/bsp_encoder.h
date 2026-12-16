#ifndef __ENCODER_H
#define __ENCODER_H

#include "stm32f10x.h"

#define ENCODER_TIM          TIM3
#define ENCODER_TIM_CLK      RCC_APB1Periph_TIM3

#define ENCODER_GPIO_PORT    GPIOA
#define ENCODER_GPIO_CLK     RCC_APB2Periph_GPIOA
#define ENCODER_CH1_PIN      GPIO_Pin_6      /* PA6 = TIM3_CH1 */
#define ENCODER_CH2_PIN      GPIO_Pin_7      /* PA7 = TIM3_CH2 */

/* 每转脉冲数：编码器线数，四倍频后 = PPR*4
   请按你们电机实际参数修改（常见 11 线霍尔电机 PPR=11） */
#define ENCODER_PPR          11
#define ENCODER_MULT         4

void    Encoder_Init(void);
int32_t Encoder_ReadDelta(void);     /* 读并清零计数值，返回自上次调用以来的脉冲数 */
float   Encoder_CalcRpm(int32_t delta_cnt, float sample_time_s);

#endif
