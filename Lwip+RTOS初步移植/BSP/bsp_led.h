#ifndef _BSP_LED_H_
#define _BSP_LED_H_

#include "stm32f4xx.h"
/* LED的RGB灯接在PF6，7，8三个引脚上 */
#define LED_R GPIO_Pin_6 //红灯
#define LED_G GPIO_Pin_7 //绿灯
#define LED_B GPIO_Pin_8 //蓝灯

void LED_Init(void);
void LED_ON(uint16_t LED);
void LED_OFF(uint16_t LED);


#endif
