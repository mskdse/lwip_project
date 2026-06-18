#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "api.h"
#include "ip4_addr.h"
#include "ip.h"
#include <string.h>
#include "opt.h"
#include "udp.h"
#include "sockets.h"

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

/* 任务2用于发送 */
static void Test2_Task(void* parameter)
{
	struct udp_pcb * newudp=NULL;
	err_t error;
	ip_addr_t ip_boradcast;
	IP4_ADDR(&ip_boradcast,169,254,255,255);
	struct pbuf*sendpbuf=NULL;
	char*sendstring="这是一个raw-api用udp广播的线程";
  for(;;)
	{
		/* 创建udp控制块 */
		 newudp=udp_new();
		 if(newudp == NULL)
		 {
			 printf("\r\n udp控制块创建失败 \r\n");
			 vTaskDelay(100);
			 continue;
		 }
		 
		 /* 广播不需要连接 */
//		 /* udp连接 */
//		 error=udp_connect(newudp,&ip_dset,8000);
//		 if(error != ERR_OK)
//		 {
//			 printf("\r\n udp连接失败 \r\n");
//			 udp_remove(newudp);
//			 vTaskDelay(100);
//			 continue;
//		 }
		
		 /* 给pbuf的payload分配空间,注意这个只是给数据区域分配的空间 */
		 sendpbuf=pbuf_alloc(PBUF_RAW_TX,strlen(sendstring)+1,PBUF_RAM);
		 if(sendpbuf == NULL)
		 {
			 printf("\r\n pbuf分配空间失败 \r\n");
			 vTaskDelay(100);
			 udp_remove(newudp);
			 continue;
		 }
		 
		 /* 把数据拷贝到pbuf的payload内 */
		 error=pbuf_take(sendpbuf,sendstring,strlen(sendstring)+1);
		 if(error != ERR_OK)
		 {
			 printf("\r\n pbuf填充数据失败 \r\n");
			 udp_remove(newudp);
			 pbuf_free(sendpbuf);
			 vTaskDelay(100);
			 continue;
		 }
		
    /* 设置UDP控制块为广播模式（通常这一步可以省略，因为默认支持广播） */
    ip_set_option(newudp, SOF_BROADCAST);
		 
		for(;;)
		{
			udp_sendto(newudp,sendpbuf,&ip_boradcast,8080);
      vTaskDelay(4000);
		}
  }
}
