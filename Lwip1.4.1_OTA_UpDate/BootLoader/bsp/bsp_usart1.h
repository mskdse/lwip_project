#ifndef _BSP_USART1_H_
#define _BSP_USART1_H_

#include "stm32f4xx.h"                  // Device header

void bsp_usart1_init(uint32_t batue,
										 uint8_t* rbufaddr,
                     uint16_t rbufsize,
										 uint8_t* wbufaddr,
                     uint16_t wbufsize);


#endif
