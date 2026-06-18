#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "bsp_led.h"
#include "bsp_debug_usart.h"
#include "netconf.h"
#include "bsp_phy.h"

static TaskHandle_t TCB1;
static TaskHandle_t TCB2; 

#define TASK1_SIZE     256
#define TASK2_SIZE     256

static void start_run(void*arg);
static void task1_run(void*arg);
static void task2_run(void*arg);

int main(void)
{
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
	LED_Init();
	Debug_USART_Config();
	phy_init();
	printf("\r\nPHYOK");
	LwIP_Init();
	printf("\r\nLWIPOK");
	xTaskCreate(start_run,"start",128,NULL,1,NULL);
	vTaskStartScheduler();//rtos内核任务调度的函数
}

/* 开始任务用于创建三个任务 */
static void start_run(void*arg)
{
	taskENTER_CRITICAL();
	xTaskCreate(task1_run,"task1",TASK1_SIZE,NULL,2,&TCB1);
	xTaskCreate(task2_run,"task2",TASK2_SIZE,NULL,3,&TCB2);
	vTaskDelete(NULL);
	taskEXIT_CRITICAL();
}

static void task1_run(void*arg)
{
	while(1)
	{
    printf("\r\n task1_run");
    vTaskDelay(1000);
	}
}

static void task2_run(void*arg)
{
	while(1)
	{
    printf("\r\n task2_run");
    vTaskDelay(1000);
	}
}
