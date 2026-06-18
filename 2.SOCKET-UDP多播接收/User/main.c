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
char buffer[128];
static void Test2_Task(void* parameter)
{
	int sock;
	struct sockaddr_in local_addr, from_addr;
	struct ip_mreq multicast_req;
	
	socklen_t addr_len;

	/* 多播地址 */
	const char *multicast_ip = "224.1.1.1";
	const int multicast_port = 5001;
  
	/* 绑定到本地端口 */
	memset(&local_addr,0,sizeof(local_addr));
	local_addr.sin_family = AF_INET;
	local_addr.sin_addr.s_addr = htonl(INADDR_ANY);
	local_addr.sin_port = htons(multicast_port);
	for (;;)
	{
		/* 创建UDP套接字 */
		sock = socket(AF_INET, SOCK_DGRAM, 0);
		if (sock < 0)
		{
			printf("\r\n Failed to create socket! \r\n");
			vTaskDelay(100);
			continue;
		}
		
    /* 绑定端口 */
		if (bind(sock, (struct sockaddr *)&local_addr, sizeof(local_addr)) < 0)
		{
			printf("\r\n Failed to bind to port! \r\n");
			close(sock);
			vTaskDelay(100);
			continue;
		}

		/* 加入多播组 */
		multicast_req.imr_multiaddr.s_addr = inet_addr(multicast_ip);
		multicast_req.imr_interface.s_addr = htonl(INADDR_ANY);
		if(setsockopt(sock,IPPROTO_IP,IP_ADD_MEMBERSHIP,&multicast_req,sizeof(multicast_req))<0)
		{
			printf("Failed to join multicast group!\n");
			close(sock);
			vTaskDelay(100);
			continue;
		}

		for (;;)
		{
			/* 接收数据 */
			addr_len = sizeof(from_addr);
			int recv_len = recvfrom(sock,buffer,sizeof(buffer)-1,0,(struct sockaddr *)&from_addr, &addr_len);

			if(recv_len>0)
			{
				buffer[recv_len]='\0'; // 确保字符串以\0结尾
				printf("\r\n 成功接收数据 %s：来自ip为%s 端口为%d \r\n",
							 buffer,
							 inet_ntoa(from_addr.sin_addr),
							 ntohs(from_addr.sin_port));
			}
			else
			{
				printf("\r\n 接收失败或无数据 \r\n");
			}
			vTaskDelay(100);
		}
	}
}
