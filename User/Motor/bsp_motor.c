#include "bsp_motor.h"

/* 上一次的方向，用于换向时先让两路归零 */
static int8_t s_last_dir = 0;

void Motor_Init(void)
{
    GPIO_InitTypeDef        GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_OCInitTypeDef       TIM_OCInitStructure;

    RCC_APB2PeriphClockCmd(MOTOR_PWM_CLK, ENABLE);
    RCC_APB1PeriphClockCmd(MOTOR_PWM_TIM_CLK, ENABLE);

    /* PA0 / PA1 复用推挽输出 */
    GPIO_InitStructure.GPIO_Pin   = MOTOR_PWM_A_PIN | MOTOR_PWM_B_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MOTOR_PWM_PORT, &GPIO_InitStructure);

    /* 时基：20kHz */
    TIM_TimeBaseStructure.TIM_Period        = MOTOR_PWM_ARR;
    TIM_TimeBaseStructure.TIM_Prescaler     = MOTOR_PWM_PSC;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode   = TIM_CounterMode_Up;
    TIM_TimeBaseInit(MOTOR_PWM_TIM, &TIM_TimeBaseStructure);

    /* CH1 / CH2 都是 PWM1 模式，初始占空比 0 */
    TIM_OCInitStructure.TIM_OCMode      = TIM_OCMode_PWM1;
    TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable;
    TIM_OCInitStructure.TIM_Pulse       = 0;
    TIM_OCInitStructure.TIM_OCPolarity  = TIM_OCPolarity_High;

    TIM_OC1Init(MOTOR_PWM_TIM, &TIM_OCInitStructure);
    TIM_OC2Init(MOTOR_PWM_TIM, &TIM_OCInitStructure);

    TIM_OC1PreloadConfig(MOTOR_PWM_TIM, TIM_OCPreload_Enable);
    TIM_OC2PreloadConfig(MOTOR_PWM_TIM, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(MOTOR_PWM_TIM, ENABLE);

    TIM_SetCompare1(MOTOR_PWM_TIM, 0);
    TIM_SetCompare2(MOTOR_PWM_TIM, 0);

    TIM_Cmd(MOTOR_PWM_TIM, ENABLE);

    s_last_dir = 0;
}

void Motor_SetSpeed(int16_t speed)
{
    uint16_t ccr;
    int8_t   dir;

    if(speed >  1000) speed =  1000;
    if(speed < -1000) speed = -1000;

    dir = (speed > 0) ? 1 : ((speed < 0) ? -1 : 0);

    /* 换向或停机：两路先同时写 0，靠 CCR 预装载在同一个更新事件生效，避免短暂直通 */
    if(dir != s_last_dir)
    {
        TIM_SetCompare1(MOTOR_PWM_TIM, 0);
        TIM_SetCompare2(MOTOR_PWM_TIM, 0);
        s_last_dir = dir;
    }

    if(dir > 0)
    {
        ccr = (uint16_t)((uint32_t)speed * (MOTOR_PWM_ARR + 1) / 1000);
        TIM_SetCompare2(MOTOR_PWM_TIM, 0);
        TIM_SetCompare1(MOTOR_PWM_TIM, ccr);
    }
    else if(dir < 0)
    {
        ccr = (uint16_t)((uint32_t)(-speed) * (MOTOR_PWM_ARR + 1) / 1000);
        TIM_SetCompare1(MOTOR_PWM_TIM, 0);
        TIM_SetCompare2(MOTOR_PWM_TIM, ccr);
    }
    else
    {
        TIM_SetCompare1(MOTOR_PWM_TIM, 0);
        TIM_SetCompare2(MOTOR_PWM_TIM, 0);
    }
}

void Motor_Brake(void)
{
    s_last_dir = 0;
    TIM_SetCompare1(MOTOR_PWM_TIM, MOTOR_PWM_ARR + 1);
    TIM_SetCompare2(MOTOR_PWM_TIM, MOTOR_PWM_ARR + 1);
}
