#ifndef _BSP_IAPFLASH_H_
#define _BSP_IAPFLASH_H_

#include "stm32f4xx.h"
#include "fifo.h"

void bsp_iapfalsh_Erase(uint8_t statsetornum,uint8_t numofsetor);
void bsp_iapflash_WriteByte(uint32_t startaddr,
															uint8_t* Data,
															uint32_t Size);

#endif
