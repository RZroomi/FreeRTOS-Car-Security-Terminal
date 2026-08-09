#include "stm32f10x.h"

#define DEM_CR          (*((volatile uint32_t *)0xE000EDFC))
#define DWT_CTRL        (*((volatile uint32_t *)0xE0001000))
#define DWT_CYCCNT      (*((volatile uint32_t *)0xE0001004))
#define DEM_CR_TRCENA   (1 << 24)
#define DWT_CTRL_CYCCNTENA  (1 << 0)

static void DWT_Init(void)
{
	DEM_CR |= DEM_CR_TRCENA;
	DWT_CYCCNT = 0;
	DWT_CTRL |= DWT_CTRL_CYCCNTENA;
}

void Delay_us(uint32_t xus)
{
	static uint8_t dwt_inited = 0;
	uint32_t ticks_start, ticks_need;
	
	if(!dwt_inited)
	{
		DWT_Init();
		dwt_inited = 1;
	}
	
	ticks_need = xus * (SystemCoreClock / 1000000);
	ticks_start = DWT_CYCCNT;
	while((DWT_CYCCNT - ticks_start) < ticks_need);
}

void Delay_ms(uint32_t xms)
{
	while(xms--)
	{
		Delay_us(1000);
	}
}

void Delay_s(uint32_t xs)
{
	while(xs--)
	{
		Delay_ms(1000);
	}
}

