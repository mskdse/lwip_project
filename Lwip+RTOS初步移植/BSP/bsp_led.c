#include "bsp_led.h"

void LED_Init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF,ENABLE);//GPIOF挂载在AHB1总线上
	
	GPIO_InitTypeDef GPIO_Init_LED;
	GPIO_Init_LED.GPIO_Mode=GPIO_Mode_OUT;//输出模式
	GPIO_Init_LED.GPIO_OType=GPIO_OType_PP;//推挽输出
	GPIO_Init_LED.GPIO_Pin=GPIO_Pin_6|GPIO_Pin_7|GPIO_Pin_8;
	GPIO_Init_LED.GPIO_PuPd=GPIO_PuPd_UP;//默认上拉，因为灯是低电平亮
	GPIO_Init_LED.GPIO_Speed=GPIO_Speed_2MHz;
	
	GPIO_Init(GPIOF,&GPIO_Init_LED);//寄存器配置好了传入GPIOF
	
	GPIO_SetBits(GPIOF,LED_R);//就算你设置上拉也没用，根据数据手册ODR数据寄存器复位值为0，灯亮
	GPIO_SetBits(GPIOF,LED_G);
	GPIO_SetBits(GPIOF,LED_B);
}

void LED_ON(uint16_t LED)
{
	GPIO_ResetBits(GPIOF,LED);
}

void LED_OFF(uint16_t LED)
{
	GPIO_SetBits(GPIOF,LED);
}
