#ifndef _MQTT_MEMCTRL_H_
#define _MQTT_MEMCTRL_H_

#include "sram_memctrl.h"

void* Mqtt_Malloc(uint32_t size);
void Mqtt_Free(void*ptr);

#endif
