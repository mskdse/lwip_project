#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "api.h"
#include "ip4_addr.h"
#include <string.h>
#include "sockets.h"
#include "dns.h"


static TaskHandle_t AppTaskCreate_Handle = NULL;/* 创建任务句柄 */
static TaskHandle_t Test1_Task_Handle = NULL;/* LED任务句柄 */
static TaskHandle_t Test2_Task_Handle = NULL;/* KEY任务句柄 */

static void AppTaskCreate(void);/* 用于创建任务 */
static void Test1_Task(void* pvParameters);/* Test1_Task任务实现 */
static void Test2_Task(void* pvParameters);/* Test2_Task任务实现 */

extern void TCPIP_Init(void);

int main(void)
{	
  BaseType_t xReturn = pdPASS;/* 定义一个创建信息返回值，默认为pdPASS */
  
  /* 开发板硬件初始化 */
  BSP_Init();

  /* 创建AppTaskCreate任务 */
  xReturn = xTaskCreate((TaskFunction_t )AppTaskCreate,  /* 任务入口函数 */
                        (const char*    )"AppTaskCreate",/* 任务名字 */
                        (uint16_t       )512,  /* 任务栈大小 */
                        (void*          )NULL,/* 任务入口函数参数 */
                        (UBaseType_t    )1, /* 任务的优先级 */
                        (TaskHandle_t*  )&AppTaskCreate_Handle);/* 任务控制块指针 */ 
  /* 启动任务调度 */           
  if(pdPASS == xReturn)
    vTaskStartScheduler();   /* 启动任务，开启调度 */
  else
    return -1;  
  
  while(1);   /* 正常不会执行到这里 */    
}

static void AppTaskCreate(void)
{
  BaseType_t xReturn = pdPASS;/* 定义一个创建信息返回值，默认为pdPASS */
  
	/* TCP/IP协议栈初始化 */
  TCPIP_Init();
  
  taskENTER_CRITICAL();           //进入临界区

  /* 创建Test1_Task任务 */
  xReturn = xTaskCreate((TaskFunction_t )Test1_Task, /* 任务入口函数 */
                        (const char*    )"Test1_Task",/* 任务名字 */
                        (uint16_t       )512,   /* 任务栈大小 */
                        (void*          )NULL,	/* 任务入口函数参数 */
                        (UBaseType_t    )2,	    /* 任务的优先级 */
                        (TaskHandle_t*  )&Test1_Task_Handle);/* 任务控制块指针 */
  if(pdPASS == xReturn)
    printf("Create Test1_Task sucess...\r\n");
  
  /* 创建Test2_Task任务 */
  xReturn = xTaskCreate((TaskFunction_t )Test2_Task,  /* 任务入口函数 */
                        (const char*    )"Test2_Task",/* 任务名字 */
                        (uint16_t       )512,  /* 任务栈大小 */
                        (void*          )NULL,/* 任务入口函数参数 */
                        (UBaseType_t    )2, /* 任务的优先级 */
                        (TaskHandle_t*  )&Test2_Task_Handle);/* 任务控制块指针 */ 
  if(pdPASS == xReturn)
    printf("Create Test2_Task sucess...\n\n");
  
  vTaskDelete(AppTaskCreate_Handle); //删除AppTaskCreate任务
  
  taskEXIT_CRITICAL();            //退出临界区
}

/* 任务1 */
static void Test1_Task(void* parameter)
{	
  for(;;)
	{
		vTaskDelay(2000);
  }
}

/* 步骤总结 */
/* 1.在lwip的lwipopts.h中加上 
	#define LWIP_DNS               1
	#define LWIP_IGMP         1
	#ifndef DNS_SERVER_ADDRESS
	#define DNS_SERVER_ADDRESS(ipaddr)  (ip4_addr_set_u32(ipaddr, ipaddr_addr("8.8.8.8")))
	#endif
	#ifdef LWIP_IGMP
	#include <stdlib.h>
	#define LWIP_RAND                  rand
	#endif
  作用是使能DNS与IGMP功能，并且设置DNS默认的地址为几个大公司提供的
  DNS服务器地址，然后加上条件编译定义随机数生成由rand函数生成。
*/

/* 2.打开windows网络共享中心，将wifi的共享网络共享到以太网接口上，然后查看
     以太网的ip地址，我们修改开发板的ip地址让它和以太网的ip地址在同一网段
     并且设置开发板的网关地址就是以太网的ip地址，这样子顺利解决。 
*/

#define WEB_ADDR   "api.seniverse.com"
/* 任务2 */
static void Test2_Task(void* parameter)
{	   
	// 开始解析域名
	/* 解析域名为IP地址 */
	ip_addr_t ip_addr;
	if (netconn_gethostbyname(WEB_ADDR,&ip_addr) != ERR_OK) 
		printf("\r\n DNS Error \r\n");
	else
		printf("\r\n DNS Suceses ip=%s \r\n",ipaddr_ntoa(&ip_addr));
  for(;;)
	{
  }
}
