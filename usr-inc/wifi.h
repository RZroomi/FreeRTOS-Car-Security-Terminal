#ifndef __WIFI_H__
#define __WIFI_H__

#include "config.h"
#include <stdint.h>

/************************* 宏定义配置 *************************/
#define WIFI_USARTx             USART1
#define WIFI_USART_RCC          RCC_APB2Periph_USART1
#define WIFI_GPIO_RCC           RCC_APB2Periph_GPIOA
#define WIFI_GPIO_PORT          GPIOA
#define WIFI_TX_PIN             GPIO_Pin_9
#define WIFI_RX_PIN             GPIO_Pin_10

/* 环形缓冲区大小，根据实际报文长度调整 */
#define WIFI_RB_SIZE            256
/* AT指令临时接收缓冲区大小 */
#define AT_TMP_BUF_SIZE         128

/************************* 结构体定义 *************************/
/* 环形缓冲区结构体 */
typedef struct
{
    uint8_t  buf[WIFI_RB_SIZE];   /* 数据存储区 */
    uint16_t wr;                  /* 写指针 */
    uint16_t rd;                  /* 读指针 */
} RingBuffer_t;

/************************* 对外接口函数 *************************/
/**
 * @brief  WiFi串口硬件初始化
 * @param  baud: 波特率，常用115200
 * @retval None
 */
void WiFi_USART1_Init(uint32_t baud);

/**
 * @brief  串口发送单个字节
 * @param  dat: 待发送字节
 * @retval None
 */
void WiFi_SendByte(uint8_t dat);

/**
 * @brief  串口发送字符串
 * @param  str: 字符串指针
 * @retval None
 */
void WiFi_SendString(char *str);

/**
 * @brief  环形缓冲区初始化
 * @param  rb: 环形缓冲区句柄
 * @retval None
 */
void WiFi_RB_Init(RingBuffer_t *rb);

/**
 * @brief  环形缓冲区写入单字节（中断中调用）
 * @param  rb: 环形缓冲区句柄
 * @param  dat: 待写入数据
 * @retval 0-写入失败(缓冲区满) 1-写入成功
 */
uint8_t WiFi_RB_Write(RingBuffer_t *rb, uint8_t dat);

/**
 * @brief  环形缓冲区读取单字节（任务中调用）
 * @param  rb: 环形缓冲区句柄
 * @param  dat: 读取数据输出指针
 * @retval 0-读取失败(缓冲区空) 1-读取成功
 */
uint8_t WiFi_RB_Read(RingBuffer_t *rb, uint8_t *dat);

/**
 * @brief  清空环形缓冲区
 * @param  rb: 环形缓冲区句柄
 * @retval None
 */
void WiFi_RB_Clear(RingBuffer_t *rb);

/**
 * @brief  发送AT指令并等待应答
 * @param  cmd: AT指令字符串
 * @param  ack: 期望匹配的应答关键词
 * @param  waitMs: 超时时间，单位ms
 * @retval 1-收到目标应答 0-超时未匹配
 * @note   依赖FreeRTOS系统时钟，调度器启动后才能调用
 */
uint8_t modem_send_Atcmd(char *cmd, char *ack, uint32_t waitMs);

#endif /* __WIFI_H__ */


