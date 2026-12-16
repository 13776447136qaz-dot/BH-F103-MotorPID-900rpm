#include "bsp_ctrl_timer.h"

volatile u8 ctrl_tick = 0;

void CtrlTimer_Init(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef        NVIC_InitStructure;

    RCC_APB1PeriphClockCmd(CTRL_TIM_CLK, ENABLE);

    TIM_TimeBaseStructure.TIM_Period        = CTRL_TIM_ARR;
    TIM_TimeBaseStructure.TIM_Prescaler     = CTRL_TIM_PSC;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode   = TIM_CounterMode_Up;
    TIM_TimeBaseInit(CTRL_TIM, &TIM_TimeBaseStructure);

    TIM_ClearFlag(CTRL_TIM, TIM_FLAG_Update);
    TIM_ITConfig(CTRL_TIM, TIM_IT_Update, ENABLE);

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    NVIC_InitStructure.NVIC_IRQChannel                   = TIM4_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    TIM_Cmd(CTRL_TIM, ENABLE);
}
