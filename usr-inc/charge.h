#ifndef _CHARGE_H_
#define _CHARGE_H_

#include "config.h"

void ADC_PA1_Init(void);
uint16_t ADC_PA1_ReadRaw(void);
uint16_t ADC_PA1_ReadMv(void);

#endif