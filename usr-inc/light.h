#ifndef __LIGHT_H
#define __LIGHT_H

#include "stm32f10x.h"
#include "stm32f10x_gpio.h"  // 新增：包含GPIO结构体定义
#include "stm32f10x_adc.h"   // 新增：包含ADC结构体定义

// ------------------- 配置区 -------------------
#define USE_ANALOG_READING  1   // 1: 使用模拟读取（AO引脚），0: 不使用
#define USE_DIGITAL_READING 0   // 1: 使用数字读取（DO引脚），0: 不使用（本次未用）

// 模拟信号引脚配置（AO引脚：PA4 -> ADC1_IN4）
// 【修改点】PA3→PA4，ADC_Channel_3→ADC_Channel_4
#if USE_ANALOG_READING
    #define LIGHT_ADCx               ADC1
    #define LIGHT_ADC_Channel        ADC_Channel_4  // 修改：PA4对应ADC1通道4
    #define LIGHT_ADC_GPIO_Port      GPIOA
    #define LIGHT_ADC_GPIO_Pin       GPIO_Pin_4     // 修改：引脚从PA3改为PA4
#endif

// 数字信号引脚配置（DO引脚：PB0，本次未用）
#if USE_DIGITAL_READING
    #define LIGHT_DIGITAL_GPIO_Port  GPIOB
    #define LIGHT_DIGITAL_GPIO_Pin   GPIO_Pin_0
#endif
// ------------------------------------------------

// 函数声明（仅声明，实现放在light.c中）
void LIGHT_Init(void);                      // 光敏传感器初始化
uint16_t LIGHT_Read_Analog_Raw(void);       // 读取光照原始ADC值
float LIGHT_Read_Analog_Voltage(void);      // 读取光照电压值（可选）

#endif // __LIGHT_H  // 补全结束符，确保末尾有换行

