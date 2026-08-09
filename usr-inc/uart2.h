#ifndef __UART2_H
#define __UART2_H

#include "stm32f10x.h"

// 宏放在最前面！！
#define USART2_RX_BUF_LEN 128

extern uint8_t usart2_rx_buf[USART2_RX_BUF_LEN];
extern uint16_t usart2_rx_cnt;

void USART2_Init(uint32_t baud);
void USART2_SendByte(uint8_t dat);
void USART2_SendBuffer(uint8_t *buf, uint16_t len);

#endif


