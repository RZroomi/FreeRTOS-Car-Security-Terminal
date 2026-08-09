#include "wifi.h"
#include <string.h>

/************************* 内部全局变量 *************************/
/* WiFi串口环形缓冲区实例，静态封装，仅本文件可访问 */
static RingBuffer_t s_wifiRb;

/************************* 硬件初始化 *************************/
void WiFi_USART1_Init(uint32_t baud)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    USART_InitTypeDef USART_InitStruct;
    NVIC_InitTypeDef NVIC_InitStruct;

    /* 开启外设时钟 */
    RCC_APB2PeriphClockCmd(WIFI_USART_RCC | WIFI_GPIO_RCC, ENABLE);

    /* TX引脚配置：复用推挽输出 */
    GPIO_InitStruct.GPIO_Pin   = WIFI_TX_PIN;
    GPIO_InitStruct.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(WIFI_GPIO_PORT, &GPIO_InitStruct);

    /* RX引脚配置：浮空输入 */
    GPIO_InitStruct.GPIO_Pin  = WIFI_RX_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(WIFI_GPIO_PORT, &GPIO_InitStruct);

    /* 串口参数配置 */
    USART_InitStruct.USART_BaudRate            = baud;
    USART_InitStruct.USART_WordLength          = USART_WordLength_8b;
    USART_InitStruct.USART_StopBits            = USART_StopBits_1;
    USART_InitStruct.USART_Parity              = USART_Parity_No;
    USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStruct.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(WIFI_USARTx, &USART_InitStruct);

    /* 串口中断优先级配置 */
    NVIC_InitStruct.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 5;
    NVIC_InitStruct.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStruct.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStruct);

    /* 开启接收中断 */
    USART_ITConfig(WIFI_USARTx, USART_IT_RXNE, ENABLE);

    /* 使能串口 */
    USART_Cmd(WIFI_USARTx, ENABLE);

    /* 初始化环形缓冲区 */
    WiFi_RB_Init(&s_wifiRb);
}

/************************* 串口发送函数 *************************/
void WiFi_SendByte(uint8_t dat)
{
    /* 等待发送数据寄存器空 */
    while(USART_GetFlagStatus(WIFI_USARTx, USART_FLAG_TXE) == RESET);
    USART_SendData(WIFI_USARTx, dat);
}

void WiFi_SendString(char *str)
{
    while(*str != '\0')
    {
        WiFi_SendByte((uint8_t)*str);
        str++;
    }
}

/************************* 环形缓冲区操作 *************************/
void WiFi_RB_Init(RingBuffer_t *rb)
{
    rb->wr = 0;
    rb->rd = 0;
    memset(rb->buf, 0, sizeof(rb->buf));
}

uint8_t WiFi_RB_Write(RingBuffer_t *rb, uint8_t dat)
{
    uint16_t nextWr = (rb->wr + 1) % WIFI_RB_SIZE;

    /* 缓冲区满，丢弃数据 */
    if(nextWr == rb->rd)
    {
        return 0;
    }

    rb->buf[rb->wr] = dat;
    rb->wr = nextWr;
    return 1;
}

uint8_t WiFi_RB_Read(RingBuffer_t *rb, uint8_t *dat)
{
    uint8_t ret = 0;

    /* 关中断保护：防止读写指针并发修改 */
    __disable_irq();
    if(rb->wr != rb->rd)
    {
        *dat = rb->buf[rb->rd];
        rb->rd = (rb->rd + 1) % WIFI_RB_SIZE;
        ret = 1;
    }
    __enable_irq();

    return ret;
}

void WiFi_RB_Clear(RingBuffer_t *rb)
{
    /* 关中断保护：原子操作清空指针 */
    __disable_irq();
    rb->wr = rb->rd;
    __enable_irq();
}

/************************* AT指令收发核心函数 *************************/
uint8_t modem_send_Atcmd(char *cmd, char *ack, uint32_t waitMs)
{
    uint8_t  tmpBuf[AT_TMP_BUF_SIZE];
    uint16_t tmpIdx = 0;
    uint8_t  ch;
    TickType_t startTick;

    /* 1. 清空历史接收数据 */
    WiFi_RB_Clear(&s_wifiRb);
    memset(tmpBuf, 0, sizeof(tmpBuf));

    /* 2. 发送AT指令 */
    WiFi_SendString(cmd);

    /* 3. 等待模块处理，避免立刻读取为空 */
    vTaskDelay(pdMS_TO_TICKS(20));

    /* 4. 阻塞等待应答匹配 */
    startTick = xTaskGetTickCount();
    while((xTaskGetTickCount() - startTick) < pdMS_TO_TICKS(waitMs))
    {
        /* 批量读取缓冲区所有数据 */
        while(WiFi_RB_Read(&s_wifiRb, &ch))
        {
            if(tmpIdx < AT_TMP_BUF_SIZE - 1)
            {
                tmpBuf[tmpIdx++] = ch;
                tmpBuf[tmpIdx] = '\0'; /* 保证字符串合法结尾 */
            }
        }

        /* 匹配目标应答字符串 */
        if(strstr((char *)tmpBuf, ack) != NULL)
        {
            return 1;
        }

        /* 释放CPU，避免空转占用过高 */
        vTaskDelay(pdMS_TO_TICKS(5));
    }

    /* 超时未匹配 */
    return 0;
}

/************************* 串口接收中断服务函数 *************************/
void USART1_IRQHandler(void)
{
    uint8_t recvCh;

    /* 接收非空中断 */
    if(USART_GetITStatus(WIFI_USARTx, USART_IT_RXNE) != RESET)
    {
        recvCh = USART_ReceiveData(WIFI_USARTx);
        WiFi_RB_Write(&s_wifiRb, recvCh);
    }

    /* 溢出中断处理：防止溢出后不再触发接收 */
    if(USART_GetITStatus(WIFI_USARTx, USART_IT_ORE) != RESET)
    {
        USART_ReceiveData(WIFI_USARTx);
    }
}

