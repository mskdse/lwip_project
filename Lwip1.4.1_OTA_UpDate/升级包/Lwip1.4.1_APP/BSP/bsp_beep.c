#include "bsp_led.h"

void Beep_OFF(void);

void Beep_Init(void)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG,ENABLE);//GPIOG挂载在AHB1总线上
	
	GPIO_InitTypeDef GPIO_Init_Beep;
	GPIO_Init_Beep.GPIO_Mode=GPIO_Mode_OUT;//输出模式
	GPIO_Init_Beep.GPIO_OType=GPIO_OType_PP;//推挽输出
	GPIO_Init_Beep.GPIO_Pin=GPIO_Pin_7;
	GPIO_Init_Beep.GPIO_PuPd=GPIO_PuPd_UP;//不让它上下拉
	GPIO_Init_Beep.GPIO_Speed=GPIO_Speed_2MHz;
	
	GPIO_Init(GPIOG,&GPIO_Init_Beep);//寄存器配置好了传入GPIOG
	
	Beep_OFF();//默认关闭
}

void Beep_ON(void)
{
	GPIO_SetBits(GPIOG,GPIO_Pin_7);
}

void Beep_OFF(void)
{
	GPIO_ResetBits(GPIOG,GPIO_Pin_7);
}

void Beep_Golise(void)
{
	GPIO_ToggleBits(GPIOG,GPIO_Pin_7);
}
