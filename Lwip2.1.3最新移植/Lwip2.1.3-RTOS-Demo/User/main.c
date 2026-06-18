#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "bsp_debug_usart.h"
#include "bsp_phy.h"
#include "netconf.h"
#include "lwip/ip_addr.h"
#include "lwip/api.h"
#include "lwip/err.h"
#include <stdio.h>  // printf

static void start_task(void*arg);   //开始任务
#define  START_SIZE     512         //开始任务大小
#define  START_PRO      1           //开始任务优先级

static TaskHandle_t   Task1_Handle; //任务1的TCB控制块
static void Task1_Run(void*arg);    //任务1
#define  TASK1_SIZE     512         //任务大小
#define  TASK1_PRO      1           //任务优先级

int main(void)
{
	/* 定义一个创建信息返回值，默认为pdPASS */
	BaseType_t xReturn = pdPASS;
	
	/* 初始化向量表的偏移 */
	NVIC_SetVectorTable(NVIC_VectTab_FLASH,0);
	
	/* 初始化中断分组 */
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
	
	/* 初始化串口 */
	Debug_USART_Config();

	/* 初始化PHY介质 */
	bsp_phy_init();
	
	/* 初始化Lwip2.1.3协议栈 */
	LwIP_Init();
	
	/* 创建开始任务 */
	xReturn=xTaskCreate((TaskFunction_t ) start_task,  /* 任务入口函数 */
											(const char*    ) "start_task",/* 任务名字 */
											(uint16_t       ) START_SIZE,  /* 任务栈大小 */
											(void *         ) NULL,        /* 任务入口函数参数 */
											(UBaseType_t    ) START_PRO,   /* 任务的优先级 */
											(TaskHandle_t * ) NULL         /* 任务控制块指针，开始任务不需要 */ 
						         );
											
	/* 启动任务调度 */           
  if(pdPASS == xReturn)
    vTaskStartScheduler();   /* 启动任务，开启调度 */
  else
		printf("\r\n StartTaskCreateError");
	
	/* 出错必须卡死 */
	for(;;)
	{
	}
}

/* 开始任务用于创建任务 */
static void start_task(void*arg)
{
	/* 定义一个创建信息返回值，默认为pdPASS */
	BaseType_t xReturn = pdPASS;
	
	taskENTER_CRITICAL();//进入临界区
	
	/* 创建任务1 */
	xReturn=xTaskCreate((TaskFunction_t ) Task1_Run,    /* 任务入口函数 */
											(const char*    ) "Task1_Run",  /* 任务名字 */
											(uint16_t       ) TASK1_SIZE,   /* 任务栈大小 */
											(void *         ) NULL,         /* 任务入口函数参数 */
											(UBaseType_t    ) TASK1_PRO,    /* 任务的优先级 */
											(TaskHandle_t * ) &Task1_Handle /* 任务控制块指针 */ 
						         );        
  if(pdPASS != xReturn)
		 printf("\r\n Task1_RunCreateError");
											
	vTaskDelete(NULL);//删除自己，空闲任务时候删除
	
	taskEXIT_CRITICAL();//退出临界区
}

/* 任务1运行，我们测试一下DNS功能 */

#define WEB_ADDR   "baidu.com"
static void Task1_Run(void*arg)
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
