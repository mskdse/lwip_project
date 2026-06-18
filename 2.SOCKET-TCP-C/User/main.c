#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "api.h"
#include "ip4_addr.h"
#include <string.h>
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

/* 任务1用于接收,接收的优先级高 */
static void Test1_Task(void* parameter)
{	
  for(;;)
	{
		vTaskDelay(2000);
  }
}

/* 任务2用于发送 */
#define Send_SIZE  52
char send_buffer[Send_SIZE];
static void Test2_Task(void* parameter)
{	 
	int tcp_socket;
	struct sockaddr_in send_cfg;
	send_cfg.sin_family = AF_INET;
  send_cfg.sin_port = htons(8478);
  send_cfg.sin_addr.s_addr = inet_addr("169.254.12.42");
	/* 填充发送缓冲区 */
	memset(send_buffer,0,sizeof(send_buffer)); // 确保缓冲区清零
	snprintf(send_buffer,sizeof(send_buffer),"我是用的socket进行tcp发送");
  for(;;)
	{
		/* 创建套接字 */
		tcp_socket=socket(AF_INET,SOCK_STREAM,0);
		if(tcp_socket == -1) 
		{
			printf("\r\n 套接字创建失败 \r\n");
			vTaskDelay(100);
			continue;
		}
		
		/* 进行连接 */
		if(connect(tcp_socket,(struct sockaddr *)&send_cfg,sizeof(send_cfg)) == 0)
		{
			printf("\r\n 连接成功 \r\n");
		}
		else
		{
			close(tcp_socket);
			vTaskDelay(100);
			continue;
		}
		
		for(;;)
		{
			/* 发送*/
			if(write(tcp_socket,send_buffer,sizeof(send_buffer)) == -1)
			{
					printf("\r\n 发送失败，errno: %d \r\n", errno);
			}
			/* 延时2秒 */
			vTaskDelay(2000);
		}
  }
}
