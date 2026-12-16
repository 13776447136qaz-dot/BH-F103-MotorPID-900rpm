#ifndef __ADC_H
#define __ADC_H

#include "stm32f10x.h"

/* 母线电压采样：PC3 = ADC1_IN13
 * 分压 R10=100k（上） / R11=27k（下），经 R15=1k 进 ADC，C14=100nF 滤波
 * 还原系数 = (100+27)/27 = 4.7037
 */
#define ADC_BUS_ADC          ADC1
#define ADC_BUS_ADC_CLK      RCC_APB2Periph_ADC1
#define ADC_BUS_CHANNEL      ADC_Channel_13

#define ADC_BUS_GPIO_PORT    GPIOC
#define ADC_BUS_GPIO_CLK     RCC_APB2Periph_GPIOC
#define ADC_BUS_GPIO_PIN     GPIO_Pin_3

#define ADC_DIV_TOP          100.0f
#define ADC_DIV_BOT          27.0f

void     ADC_Bus_Init(void);
uint16_t ADC_Bus_ReadPinMv(void);    /* 返回 PC3 上的电压，mV（8 次平均） */
float    ADC_Bus_ReadVolt(void);     /* 返回母线电压，V */

#endif
