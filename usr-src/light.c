#include "light.h"

void LIGHT_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

#if USE_ANALOG_READING
    // 只初始化PA4 GPIO！ADC1硬件、时钟、校准已经在ADC_PA1_Init完成
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin = LIGHT_ADC_GPIO_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;
    GPIO_Init(LIGHT_ADC_GPIO_Port, &GPIO_InitStructure);
#endif

#if USE_DIGITAL_READING
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    GPIO_InitStructure.GPIO_Pin = LIGHT_DIGITAL_GPIO_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(LIGHT_DIGITAL_GPIO_Port, &GPIO_InitStructure);
#endif
}

uint16_t LIGHT_Read_Analog_Raw(void)
{
#if USE_ANALOG_READING
    // 仅切换通道4，ADC1已经使能好
    ADC_RegularChannelConfig(LIGHT_ADCx, LIGHT_ADC_Channel, 1, ADC_SampleTime_239Cycles5);

    ADC_SoftwareStartConvCmd(LIGHT_ADCx, ENABLE);
    while(!ADC_GetFlagStatus(LIGHT_ADCx, ADC_FLAG_EOC));

    uint16_t val = ADC_GetConversionValue(LIGHT_ADCx);
    ADC_ClearFlag(LIGHT_ADCx, ADC_FLAG_EOC);
    return val;
#else
    return 0;
#endif
}

float LIGHT_Read_Analog_Voltage(void)
{
    uint16_t adc_val = LIGHT_Read_Analog_Raw();
    return (float)adc_val * 3.3f / 4095.0f;
}