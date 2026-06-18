#ifndef _BSP_LED_H_
#define _BSP_LED_H_

#include "stm32f4xx.h"

#define LED_R GPIO_Pin_6 
#define LED_G GPIO_Pin_7
#define LED_B GPIO_Pin_8 

void LED_Init(void);
void LED_ON(uint16_t LED);
void LED_OFF(uint16_t LED);


#endif
