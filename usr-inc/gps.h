#ifndef __GPS_H
#define __GPS_H

#include "stm32f10x.h"

//===================== 串口硬件配置宏，修改这里切换串口和引脚 =====================
// 0:USART1  1:USART2  2:USART3
#define GPS_USE_USART       1

#if (GPS_USE_USART == 0)
// USART1 PA9 TX  PA10 RX
#define GPS_USARTx              USART1
#define GPS_USART_IRQn          USART1_IRQn
#define GPS_USART_RCC           RCC_APB2Periph_USART1
#define GPS_GPIO_RCC            RCC_APB2Periph_GPIOA

#define GPS_TX_GPIO_PORT        GPIOA
#define GPS_TX_PIN              GPIO_Pin_9

#define GPS_RX_GPIO_PORT        GPIOA
#define GPS_RX_PIN              GPIO_Pin_10

#elif (GPS_USE_USART == 1)
// 默认：USART2 PA2 TX  PA3 RX
#define GPS_USARTx              USART2
#define GPS_USART_IRQn          USART2_IRQn
#define GPS_USART_RCC           RCC_APB1Periph_USART2
#define GPS_GPIO_RCC            RCC_APB2Periph_GPIOA

#define GPS_TX_GPIO_PORT        GPIOA
#define GPS_TX_PIN              GPIO_Pin_2

#define GPS_RX_GPIO_PORT        GPIOA
#define GPS_RX_PIN              GPIO_Pin_3

#elif (GPS_USE_USART == 2)
// USART3 PB10 TX PB11 RX
#define GPS_USARTx              USART3
#define GPS_USART_IRQn          USART3_IRQn
#define GPS_USART_RCC           RCC_APB1Periph_USART3
#define GPS_GPIO_RCC            RCC_APB2Periph_GPIOB

#define GPS_TX_GPIO_PORT        GPIOB
#define GPS_TX_PIN              GPIO_Pin_10

#define GPS_RX_GPIO_PORT        GPIOB
#define GPS_RX_PIN              GPIO_Pin_11
#endif

#define GPS_BAUDRATE        9600

// NMEA缓存配置
#define USART_REC_LEN       200
#define GPS_Buffer_Length   120
#define UTCTime_Length      12
#define latitude_Length     12
#define N_S_Length          2
#define longitude_Length    12
#define E_W_Length          2

// GPS解析结构体
typedef struct
{
    uint8_t  isGetData;        // 收到完整RMC帧
    uint8_t  isParseData;      // 解析完成
    uint8_t  isUsefull;        // A有效 V无效
    char GPS_Buffer[GPS_Buffer_Length];

    char UTCTime[UTCTime_Length];
    char latitude[latitude_Length];
    char N_S[N_S_Length];
    char longitude[longitude_Length];
    char E_W[E_W_Length];

    uint8_t lat_dec;     // 纬度 十进制度
    uint8_t lon_dec;     // 经度 十进制度
}_SaveData;

extern _SaveData Save_Data;

// 对外API
void GPS_NMEA_InitHard(void);   // 硬件初始化：串口+GPIO+中断
void GPS_NMEA_Process(uint8_t ch);
void GPS_NMEA_ParseFrame(void);
void GPS_NMEA_ClearStruct(void);

float GPS_DMS_To_DD(char *dms_str, char dir);
void GPS_CalcDecimal(void);

#endif

//解析获取到的数据
/*
		GPS_NMEA_ParseFrame();
		if(Save_Data.isParseData)
		{
			Save_Data.isParseData = 0;

			if(Save_Data.isUsefull)
			{
				OLED_ShowString(2, 1,  "LAT:");
				OLED_ShowString(2, 5,  Save_Data.latitude);
				OLED_ShowString(2, 14, Save_Data.N_S);

				OLED_ShowString(3, 1,  "LON:");
				OLED_ShowString(3, 5,  Save_Data.longitude);
				OLED_ShowString(3, 14, Save_Data.E_W);
			}
			else
			{
				OLED_ShowString(2, 1, "NO FIX");
				OLED_ShowString(3, 1, "NO FIX");
			}
		}
		else
		{

			OLED_ShowNum(1,1,1,1);
		}
	

*/

