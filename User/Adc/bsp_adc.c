#include "bsp_adc.h"

void ADC_Bus_Init(void)
{
    GPIO_InitTypeDef      GPIO_InitStructure;
    ADC_InitTypeDef       ADC_InitStructure;

    RCC_APB2PeriphClockCmd(ADC_BUS_GPIO_CLK | ADC_BUS_ADC_CLK, ENABLE);

    /* PC3 模拟输入 */
    GPIO_InitStructure.GPIO_Pin  = ADC_BUS_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(ADC_BUS_GPIO_PORT, &GPIO_InitStructure);

    /* ADC 时钟 72MHz/6 = 12MHz（不超过 14MHz） */
    RCC_ADCCLKConfig(RCC_PCLK2_Div6);

    ADC_InitStructure.ADC_Mode               = ADC_Mode_Independent;
    ADC_InitStructure.ADC_ScanConvMode       = DISABLE;
    ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
    ADC_InitStructure.ADC_ExternalTrigConv   = ADC_ExternalTrigConv_None;
    ADC_InitStructure.ADC_DataAlign          = ADC_DataAlign_Right;
    ADC_InitStructure.ADC_NbrOfChannel       = 1;
    ADC_Init(ADC_BUS_ADC, &ADC_InitStructure);

    /* 通道 13，采样时间 239.5 周期（源阻抗 100k，取最长的） */
    ADC_RegularChannelConfig(ADC_BUS_ADC, ADC_BUS_CHANNEL, 1, ADC_SampleTime_239Cycles5);

    ADC_Cmd(ADC_BUS_ADC, ENABLE);

    /* ADC 校准 */
    ADC_ResetCalibration(ADC_BUS_ADC);
    while(ADC_GetResetCalibrationStatus(ADC_BUS_ADC) == SET);
    ADC_StartCalibration(ADC_BUS_ADC);
    while(ADC_GetCalibrationStatus(ADC_BUS_ADC) == SET);
}

static uint16_t ADC_Bus_ReadOnce(void)
{
    ADC_SoftwareStartConvCmd(ADC_BUS_ADC, ENABLE);
    while(ADC_GetFlagStatus(ADC_BUS_ADC, ADC_FLAG_EOC) == RESET);
    return ADC_GetConversionValue(ADC_BUS_ADC);
}

uint16_t ADC_Bus_ReadPinMv(void)
{
    uint32_t sum = 0;
    u8 i;

    for(i = 0; i < 8; i++)
    {
        sum += ADC_Bus_ReadOnce();
    }
    sum /= 8;

    return (uint16_t)((sum * 3300u) / 4095u);
}

float ADC_Bus_ReadVolt(void)
{
    uint16_t mv = ADC_Bus_ReadPinMv();

    return (float)mv * (ADC_DIV_TOP + ADC_DIV_BOT) / ADC_DIV_BOT / 1000.0f;
}
