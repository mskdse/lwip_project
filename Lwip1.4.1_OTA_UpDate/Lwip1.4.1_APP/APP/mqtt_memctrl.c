#include "mqtt_memctrl.h"

/* 分配内存 */
void* Mqtt_Malloc(uint32_t size)
{
	return sram_malloc(size);
}

/* 释放内存 */
void Mqtt_Free(void*ptr)
{
	sram_free(ptr);
}
