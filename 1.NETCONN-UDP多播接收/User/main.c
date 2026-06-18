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
#include "lwip/igmp.h"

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

/* 任务2多播接收 */
static void Test2_Task(void* parameter)
{	 
	struct netconn *recvconn;
	struct netbuf *new_buf;
	ip_addr_t multicast_ip;
	ip_addr_t local_ip;
	IP4_ADDR(&local_ip,192,168,137,5);//本地地址
  IP4_ADDR(&multicast_ip,224,1,1,1);//多播地址
	for(;;)
	{
		 /* 创建 netconn，UDP 格式 */
		 recvconn=netconn_new(NETCONN_UDP);
		 if(recvconn == NULL) 
		{
			printf("\r\n Failed to create netconn! \r\n");
			vTaskDelay(100);
			continue;
		}

     /* 绑定到本地端口 */
		 if(netconn_bind(recvconn,&local_ip,8848) != ERR_OK) 
		 {
			printf("\r\n Failed to bind to port! \r\n");
			netconn_delete(recvconn);
			vTaskDelay(100);
			continue;
		 }

    /* 加入多播组 */
		 if(netconn_join_leave_group(recvconn,&multicast_ip,&local_ip,NETCONN_JOIN) != ERR_OK)
		{
			printf("Failed to join multicast group!\n");
			netconn_delete(recvconn);
			vTaskDelay(100);
			continue;
		}

		for(;;) 
		{
			/* 接收数据 */
      if(netconn_recv(recvconn,&new_buf) == ERR_OK)
			{
				printf("\r\n 成功接收数据：");
        for (int i = 0; i < new_buf->p->len; i++)
         printf("%c", ((char *)new_buf->p->payload)[i]);
				printf("\r\n来自ip为%s 端口为%d \r\n",
				ip4addr_ntoa(&new_buf->addr),
				new_buf->port);		
        netbuf_delete(new_buf);// 释放 netbuf 资源
		  }
    }
	}
}
