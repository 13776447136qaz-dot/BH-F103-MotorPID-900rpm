#include "bsp_encoder.h"

void Encoder_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;

    RCC_APB2PeriphClockCmd(ENCODER_GPIO_CLK, ENABLE);
    RCC_APB1PeriphClockCmd(ENCODER_TIM_CLK, ENABLE);

    /* PA6、PA7 上拉输入（编码器多为开漏输出，必须内部上拉） */
    GPIO_InitStructure.GPIO_Pin   = ENCODER_CH1_PIN | ENCODER_CH2_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(ENCODER_GPIO_PORT, &GPIO_InitStructure);

    /* 时基：不分频，满量程计数 */
    TIM_TimeBaseStructure.TIM_Period        = 65535;
    TIM_TimeBaseStructure.TIM_Prescaler     = 0;
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode   = TIM_CounterMode_Up;
    TIM_TimeBaseInit(ENCODER_TIM, &TIM_TimeBaseStructure);

    /* 编码器接口模式：TI1、TI2 都计数，四倍频 */
    TIM_EncoderInterfaceConfig(ENCODER_TIM, TIM_EncoderMode_TI12,
                               TIM_ICPolarity_Rising, TIM_ICPolarity_Rising);

    TIM_SetCounter(ENCODER_TIM, 0);
    TIM_Cmd(ENCODER_TIM, ENABLE);
}

int32_t Encoder_ReadDelta(void)
{
    int32_t cnt = (int32_t)TIM_GetCounter(ENCODER_TIM);
    TIM_SetCounter(ENCODER_TIM, 0);     /* 读完清零，下个周期重新累计 */

    /* 计数方向反向时，16 位计数器会出现大数值，做符号修正 */
    if(cnt > 32767)  cnt -= 65536;

    return cnt;
}

float Encoder_CalcRpm(int32_t delta_cnt, float sample_time_s)
{
    float rev;

    if(sample_time_s <= 0.0f) return 0.0f;

    /* 脉冲数 -> 转数：除以 (PPR*4) */
    rev = (float)delta_cnt / (float)(ENCODER_PPR * ENCODER_MULT);

    /* 转数 / 采样时间(s) * 60 = rpm */
    return rev / sample_time_s * 60.0f;
}
