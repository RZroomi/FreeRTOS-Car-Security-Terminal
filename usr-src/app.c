#include "config.h"

xQueue_t xqueue;
xSemphore_t xsem;

TaskDog_t gTaskDog[];

TaskDog_t gTaskDog[TASK_DOG_NUM] =
{
    {0, pdMS_TO_TICKS(30000)},
    {0, pdMS_TO_TICKS(2000)},
    {0, pdMS_TO_TICKS(2000)},
    {0, pdMS_TO_TICKS(2000)},
};


void OS_CreateQueue(void)
{
	xqueue.xOLEDQueue = xQueueCreate(10,sizeof(SensorMsg_t));
	if (xqueue.xOLEDQueue == NULL)
	{
		
	}
	xqueue.xUPLOADQueue = xQueueCreate(10,sizeof(SensorMsg_t));
	if (xqueue.xUPLOADQueue == NULL)
	{
		
	}
	
}





void OS_CreateSemaphore(void)
{
	xsem.xOledMutex=xSemaphoreCreateMutex();
	
	
	
}




