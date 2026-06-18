#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "bsp_led.h"
#include "bsp_debug_usart.h"
#include "bsp_phy.h"
#include "netconf.h"
#include "lwip/sockets.h"
#include "lwip/err.h"
#include "lwip/netif.h"
#include "lwip/ip_addr.h"
#include "lwip/netdb.h"     // 含有 gethostbyname/netconn_gethostbyname
#include "lwip/dns.h"
#include "lwip/api.h"       // 若使用 netconn API
#include <string.h>

TaskHandle_t Task1Handle;
TaskHandle_t Task2Handle;

#define TASK1_SIZE   512
#define TASK2_SIZE   512

static void start_run(void*arg);
static void task1_run(void*arg);
static void task2_run(void*arg);

int main(void)
{
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
	LED_Init();//初始化LED
	Debug_USART_Config();//初始化串口
	bsp_phy_init();//初始化PHY介质
	LwIP_Init();//初始化LWIP协议栈
	xTaskCreate(start_run,"start",128,NULL,1,NULL);
	vTaskStartScheduler();//rtos内核任务调度的函数
}

/* 开始任务用于创建三个任务 */
void start_run(void*arg)
{
	taskENTER_CRITICAL();
	xTaskCreate(task1_run,"task1",TASK1_SIZE,NULL,2,&Task1Handle);
	xTaskCreate(task2_run,"task2",TASK2_SIZE,NULL,3,&Task2Handle);
	vTaskDelete(NULL);
	taskEXIT_CRITICAL();
}

static void task1_run(void*arg)
{
	 for(;;)
	{
		
    vTaskDelay(1000);
	}
}

/* DNS服务器选稳定一点的，不然容易出错 */
#define WEB_ADDR   "baidu.com"
static void task2_run(void*arg)
{
	 ip_addr_t ip_addr;
	if (netconn_gethostbyname(WEB_ADDR,&ip_addr) != ERR_OK) 
		printf("\r\n DNS Error \r\n");
	else
		printf("\r\n DNS Suceses ip=%s \r\n",ipaddr_ntoa(&ip_addr));
	 for(;;)
	{
		
	}
}
