#ifndef __IWDG_H
#define __IWDG_H

#include "stm32f10x_iwdg.h"

//======== IWDG硬件看门狗配置 ========
#define IWDG_PRESCALER   IWDG_Prescaler_64
#define IWDG_RELOAD_VAL  6250U    // ≈10s超时



void IWDG_Init(void);

#endif
