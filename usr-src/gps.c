#include "config.h"


static char USART_RX_BUF[USART_REC_LEN];
static uint16_t point1 = 0;

_SaveData Save_Data;

/**
 * @brief GPS硬件初始化：GPIO、串口、NVIC中断
 */
void GPS_NMEA_InitHard(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    //开启时钟
#if(GPS_USE_USART == 0)
    RCC_APB2PeriphClockCmd(GPS_USART_RCC | GPS_GPIO_RCC, ENABLE);
#else
    RCC_APB1PeriphClockCmd(GPS_USART_RCC, ENABLE);
    RCC_APB2PeriphClockCmd(GPS_GPIO_RCC, ENABLE);
#endif

    //TX引脚 复用推挽输出
    GPIO_InitStructure.GPIO_Pin = GPS_TX_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPS_TX_GPIO_PORT, &GPIO_InitStructure);

    //RX引脚 浮空输入
    GPIO_InitStructure.GPIO_Pin = GPS_RX_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPS_RX_GPIO_PORT, &GPIO_InitStructure);

    //NVIC中断配置
    NVIC_InitStructure.NVIC_IRQChannel = GPS_USART_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    //串口参数配置
    USART_InitStructure.USART_BaudRate = GPS_BAUDRATE;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;

    USART_Init(GPS_USARTx, &USART_InitStructure);
    USART_ITConfig(GPS_USARTx, USART_IT_RXNE, ENABLE);
    USART_Cmd(GPS_USARTx, ENABLE);

    //软件缓存初始化
    memset(USART_RX_BUF, 0, USART_REC_LEN);
    point1 = 0;
    GPS_NMEA_ClearStruct();
}

/**
 * @brief 单字节NMEA帧接收处理，串口中断内调用
 */
void GPS_NMEA_Process(uint8_t ch)
{
    if(ch == '$')
    {
        point1 = 0;
        memset(USART_RX_BUF, 0, USART_REC_LEN);
    }

    if(point1 < USART_REC_LEN - 1)
    {
        USART_RX_BUF[point1++] = ch;
    }

    //匹配 $GPRMC / $GNRMC
    if( (USART_RX_BUF[0] == '$') && (USART_RX_BUF[4] == 'M') && (USART_RX_BUF[5] == 'C') )
    {
        if(ch == '\n')
        {
            memset(Save_Data.GPS_Buffer, 0, GPS_Buffer_Length);
            memcpy(Save_Data.GPS_Buffer, USART_RX_BUF, point1);
            Save_Data.isGetData = 1;

            point1 = 0;
            memset(USART_RX_BUF, 0, USART_REC_LEN);
        }
    }
}

/**
 * @brief 解析GPRMC帧，主循环调用
 */
void GPS_NMEA_ParseFrame(void)
{
    char *subString;
    char *subStringNext;
    uint8_t i = 0;
    char usefullBuffer[2];

    if(Save_Data.isGetData != 1)
        return;

    Save_Data.isGetData = 0;

    for(i = 0; i <= 6; i++)
    {
        if(i == 0)
        {
            if( (subString = strstr(Save_Data.GPS_Buffer, ",")) == NULL )
                return;
        }
        else
        {
            subString++;
            if( (subStringNext = strstr(subString, ",")) != NULL )
            {
                switch(i)
                {
                    case 1:
                        memcpy(Save_Data.UTCTime, subString, subStringNext - subString);
                        break;
                    case 2:
                        memcpy(usefullBuffer, subString, subStringNext - subString);
                        break;
                    case 3:
                        memcpy(Save_Data.latitude, subString, subStringNext - subString);
                        break;
                    case 4:
                        memcpy(Save_Data.N_S, subString, subStringNext - subString);
                        break;
                    case 5:
                        memcpy(Save_Data.longitude, subString, subStringNext - subString);
                        break;
                    case 6:
                        memcpy(Save_Data.E_W, subString, subStringNext - subString);
                        break;
                    default:break;
                }
                subString = subStringNext;
                Save_Data.isParseData = 1;

                if(usefullBuffer[0] == 'A')
                    Save_Data.isUsefull = 1;
                else if(usefullBuffer[0] == 'V')
                    Save_Data.isUsefull = 0;
            }
            else
            {
                return;
            }
        }
    }
}

void GPS_NMEA_ClearStruct(void)
{
    Save_Data.isGetData = 0;
    Save_Data.isParseData = 0;
    Save_Data.isUsefull = 0;

    memset(Save_Data.GPS_Buffer, 0, GPS_Buffer_Length);
    memset(Save_Data.UTCTime, 0, UTCTime_Length);
    memset(Save_Data.latitude, 0, latitude_Length);
    memset(Save_Data.N_S, 0, N_S_Length);
    memset(Save_Data.longitude, 0, longitude_Length);
    memset(Save_Data.E_W, 0, E_W_Length);

    Save_Data.lat_dec = 0.0f;
    Save_Data.lon_dec = 0.0f;
}

/**
 * @brief NMEA度分字符串转十进制度
 * @param dms_str  "2234.1234"
 * @param dir  'N'/'S'/'E'/'W'
 * @retval 十进制度浮点数
 */
float GPS_DMS_To_DD(char *dms_str, char dir)
{
    float val = atof(dms_str);
    int deg = (int)(val / 100.0f);
    float min = val - deg * 100.0f;
    float dd = deg + min / 60.0f;

    if(dir == 'S' || dir == 'W')
        dd = -dd;
    return dd;
}

/**
 * @brief 计算十进制经纬度，解析完RMC后调用
 */
void GPS_CalcDecimal(void)
{
    if(Save_Data.isUsefull)
    {
        Save_Data.lat_dec = GPS_DMS_To_DD(Save_Data.latitude, Save_Data.N_S[0]);
        Save_Data.lon_dec = GPS_DMS_To_DD(Save_Data.longitude, Save_Data.E_W[0]);
    }
}