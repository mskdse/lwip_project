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
                        (UBaseType_t    )3, /* 任务的优先级 */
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
void task2_raw_recvcallback(void *arg, struct udp_pcb *pcb, struct pbuf *p,
                            const ip_addr_t *addr, u16_t port)
{
    /* 检查数据是否为空 */
    if (p != NULL)
    {
			/* 打印发送方的 IP 地址和端口号和内容 */
			printf("Received multicast packet from %s: %d Data: %.*s\n\n",
						 ipaddr_ntoa(addr),port,p->len,(char *)p->payload);

			/* 释放接收到的数据缓冲区 */
			pbuf_free(p);
    }
    else
    {
        printf("Received empty packet or memory error.\n");
    }
}

/* 任务2用于接收多播数据 */
static void Test2_Task(void* parameter)
{
	struct udp_pcb *newudp = NULL;
	err_t error;
	ip_addr_t ip_multicast, ip_bind;
	/* 设置多播地址（如 224.1.1.1）和绑定本地地址 */
	IP4_ADDR(&ip_multicast,224,1,1,1); // 示例多播地址
	IP4_ADDR(&ip_bind,169,254,1,5);        // 绑定本地地址，监听所有接口

	for (;;)
	{
		/* 创建 UDP 控制块 */
		newudp = udp_new();
		if (newudp == NULL)
		{
				printf("\r\nUDP控制块创建失败\r\n");
				vTaskDelay(100);
				continue;
		}

		/* 绑定本地端口（接收多播数据） */
		error = udp_bind(newudp, &ip_bind, 8080); // 监听端口8080
		if (error != ERR_OK)
		{
				printf("\r\nUDP绑定失败\r\n");
				udp_remove(newudp);
				vTaskDelay(100);
				continue;
		}

		/* 加入多播组 */
		error=igmp_joingroup(IP_ADDR_ANY,&ip_multicast);
		if (error != ERR_OK)
		{
			printf("\r\n加入多播组失败\r\n");
			udp_remove(newudp);
			vTaskDelay(100);
			continue;
		}

		/* 注册回调函数 */
		udp_recv(newudp, task2_raw_recvcallback, NULL);

		/* 持续监听多播数据 */
		for (;;)
		{
				vTaskDelay(100);
		}
	}
}

