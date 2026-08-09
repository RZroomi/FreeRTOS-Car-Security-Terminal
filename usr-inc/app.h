#ifndef __APP_H
#define __APP_H

#include "config.h"
#include "semphr.h"

#define WIFI_STATE_INIT        1
#define WIFI_STATE_UPLOAD      2


typedef struct
{
    uint32_t msgType;
    uint32_t subType;
    uint32_t param1;
    uint32_t param2;
} OS_EVENT;

typedef struct {
	uint32_t light;
	uint16_t charge;
	uint8_t human;
	uint8_t lat;
	uint8_t lon;

}SensorMsg_t;


typedef struct
{
	xQueueHandle xOLEDQueue;
  xQueueHandle xUPLOADQueue;
	
	
}xQueue_t;
typedef struct
{
	SemaphoreHandle_t xOledMutex;
	
}xSemphore_t;


#define TASK_DOG_NUM    4U
typedef struct
{
    uint32_t tickCnt;        // 心跳计数器
    uint32_t timeoutMax;     // 超时阈值，超过该值判定任务卡死
}TaskDog_t;
extern TaskDog_t gTaskDog[TASK_DOG_NUM];


// 任务索引，和gTaskDog数组一一对应
#define DOG_IDX_UPLOAD          0U
#define DOG_IDX_SENSORSAMPLE    1U
#define DOG_IDX_SERVERCMD       2U
#define DOG_IDX_OLEDSHOW        3U

#define TASK_DOG_FEED(idx)      do{gTaskDog[(idx)].tickCnt = 0;}while(0)



void OS_CreateQueue(void);
void OS_CreateSemaphore(void);

extern xQueue_t xqueue;
extern xSemphore_t xsem;

#endif

