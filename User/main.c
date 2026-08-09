#include "config.h"

/*
问题


*/



static __INLINE void IWDG_Feed(void)
{
    IWDG_ReloadCounter();
}



#define Task_WatchdogFeed_PRORITY (tskIDLE_PRIORITY+6)
#define Task_Upload_PRORITY (tskIDLE_PRIORITY+5)
#define Task_SensorSample_PRORITY (tskIDLE_PRIORITY+4)
#define Task_ServerCmd_PRORITY (tskIDLE_PRIORITY+3)
#define Task_OLEDShow_PRORITY (tskIDLE_PRIORITY+2)

#define TASK_STACK_512  512




void Task_WatchdogFeed(void *pvParameters)
{
    while(1)
    {
			for(int i = 0; i < TASK_DOG_NUM; i++)
        {
            gTaskDog[i].tickCnt += pdMS_TO_TICKS(500);

            /* 判断任务卡死：心跳超时 */
            if(gTaskDog[i].tickCnt >= gTaskDog[i].timeoutMax)
            {
                /* 检测到任务卡死，不再喂硬件看门狗！等待IWDG溢出自动复位 */
                while(1)
                {
                    //死循环，不喂狗，硬件IWDG触发系统复位
                }
            }
        }
				IWDG_Feed();
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void Task_Upload(void *pvParameters)
{
		OS_EVENT wifi;
		SensorMsg_t upload_msg;
		wifi.msgType = WIFI_STATE_INIT;
	
	
	char send_buf[128];
	char at_cmd[64];
	uint16_t len;
		while(1)
    {
			TASK_DOG_FEED(DOG_IDX_UPLOAD);
			
			switch(wifi.msgType)
			{
				case WIFI_STATE_INIT:
					if(!modem_send_Atcmd("AT\r\n", "OK", 1000)){break;}
					if(xSemaphoreTake(xsem.xOledMutex, pdMS_TO_TICKS(100)) == pdTRUE)
					{
						OLED_ShowString(3,1,"init 1");
						xSemaphoreGive(xsem.xOledMutex);
					}
					if(!modem_send_Atcmd("AT+CWMODE=1\r\n", "OK", 1000)){break;}
					if(xSemaphoreTake(xsem.xOledMutex, pdMS_TO_TICKS(100)) == pdTRUE)
					{
						OLED_ShowString(3,1,"init 2");
						xSemaphoreGive(xsem.xOledMutex);
					}
					if(!modem_send_Atcmd("AT+CWJAP=\"666\",\"12345678.\"\r\n", "OK", 6000)){break;}
					if(xSemaphoreTake(xsem.xOledMutex, pdMS_TO_TICKS(100)) == pdTRUE)
					{
						OLED_ShowString(3,1,"init 3");
						xSemaphoreGive(xsem.xOledMutex);
					}
					if(!modem_send_Atcmd("AT+CIPMUX=0\r\n", "OK", 1000)){break;}
					if(xSemaphoreTake(xsem.xOledMutex, pdMS_TO_TICKS(100)) == pdTRUE)
					{
						OLED_ShowString(3,1,"init 4");
						xSemaphoreGive(xsem.xOledMutex);
					}
					if(modem_send_Atcmd("AT+CIPSTART=\"TCP\",\"119.91.50.141\",1000\r\n", "CONNECT", 5000))
					{
						if(xSemaphoreTake(xsem.xOledMutex, pdMS_TO_TICKS(100)) == pdTRUE)
						{
							OLED_ShowString(3,1,"init OK");
							xSemaphoreGive(xsem.xOledMutex);
						}
						wifi.msgType = WIFI_STATE_UPLOAD;
						break;
					}
					break;
					
				case WIFI_STATE_UPLOAD:
					if(xQueueReceive(xqueue.xUPLOADQueue,&upload_msg,pdMS_TO_TICKS(1000) ))
					{
							sprintf(send_buf,"id=2&charge=%d&human=%d&lat=%d&lon=%d&light=%d",
									upload_msg.charge, upload_msg.human,
									upload_msg.lat, upload_msg.lon,
									upload_msg.light);
							len = strlen(send_buf);
							sprintf(at_cmd,"AT+CIPSEND=%d\r\n",len);

							if(modem_send_Atcmd(at_cmd, ">", 1500))
							{
								WiFi_SendString(send_buf);
								OLED_ShowString(3,1,"Upload OK");
							}
							else
							{
								
							}
						
						break;
						
					}
			}
      vTaskDelay(pdMS_TO_TICKS(500));
    }
}

void Task_SensorSample(void *pvParameters)
{
	SensorMsg_t sensorMSG;
		while(1)
    {
			TASK_DOG_FEED(DOG_IDX_SENSORSAMPLE);
			GPS_NMEA_ParseFrame();
			
			
			sensorMSG.charge=ADC_PA1_ReadRaw();
			sensorMSG.human=Human_Read();
			sensorMSG.lat=Save_Data.lat_dec;
			sensorMSG.light=LIGHT_Read_Analog_Raw();
			sensorMSG.lon=Save_Data.lon_dec;
			
			xQueueSend(xqueue.xOLEDQueue,&sensorMSG,0);
			xQueueSend(xqueue.xUPLOADQueue,&sensorMSG,0);
			
      vTaskDelay(pdMS_TO_TICKS(500));
    }
	
}

void Task_ServerCmd(void *pvParameters)
{
		while(1)
    {
			TASK_DOG_FEED(DOG_IDX_SERVERCMD);
			
			
       vTaskDelay(pdMS_TO_TICKS(500));
    }
	
	
}
void Task_OLEDShow(void *pvParameters)
{
	SensorMsg_t recv_msg;
		while(1)
    {
			TASK_DOG_FEED(DOG_IDX_OLEDSHOW);
			
			if(xQueueReceive(xqueue.xOLEDQueue,&recv_msg,pdMS_TO_TICKS(1000)))
			{
				OLED_ShowNum(1,1,recv_msg .light,4);
				OLED_ShowNum(1,8,recv_msg .charge,4);
				OLED_ShowNum(2,1,recv_msg .lat,3);
				OLED_ShowNum(2,8,recv_msg .lon,3);
				OLED_ShowNum(4,1,recv_msg .human,1);
				
			}
			vTaskDelay(pdMS_TO_TICKS(500));
    }
	
}



void BSP_Init()
{
	OLED_Init();
	WiFi_USART1_Init(115200);
	GPS_NMEA_InitHard();
	ADC_PA1_Init();
	Human_Init();
	IWDG_Init();
}


int main(void)
{
		BSP_Init();
		OS_CreateQueue();
		OS_CreateSemaphore();
		xTaskCreate(Task_WatchdogFeed,"Task_WatchdogFeed",TASK_STACK_512,NULL,Task_WatchdogFeed_PRORITY,NULL);
		xTaskCreate(Task_Upload,"Task_Upload",TASK_STACK_512,NULL,Task_Upload_PRORITY,NULL);
		xTaskCreate(Task_SensorSample,"Task_SensorSample",TASK_STACK_512,NULL,Task_SensorSample_PRORITY,NULL);
		xTaskCreate(Task_ServerCmd,"Task_ServerCmd",TASK_STACK_512,NULL,Task_ServerCmd_PRORITY,NULL);
		xTaskCreate(Task_OLEDShow,"Task_OLEDShow",TASK_STACK_512,NULL,Task_OLEDShow_PRORITY,NULL);

	vTaskStartScheduler ();
	
	while (1)
	{
		
	}
}
