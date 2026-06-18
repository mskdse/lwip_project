#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "api.h"
#include "ip4_addr.h"
#include <string.h>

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
                        (UBaseType_t    )3,	    /* 任务的优先级 */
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
	struct netconn * newconn;
	err_t error;
	ip_addr_t locltip;
	struct netbuf *new_buf;
	/* 本地IP地址参数初始化 */
	IP4_ADDR(&locltip,169,254,1,5);
  for(;;)
	{
		/* 创建一个netconn结构体,UDP格式 */
    newconn=netconn_new(NETCONN_UDP);
		if(newconn==NULL)
		{
			printf("\r\n NETCONN创建失败 \r\n");
			vTaskDelay(100);
			continue;
		}
		
		/* 绑定本地IP与端口 */
		error=netconn_bind(newconn,&locltip,5002);
		if(error!=ERR_OK)
		{
			printf("\r\n 绑定本地IP和端口失败 \r\n");
			netconn_delete(newconn);//失败了得删除
			vTaskDelay(100);
			continue;
		}
		
		/* 进入接收阻塞状态 */
		for(;;)
		{
			error=netconn_recv(newconn,&new_buf);
			if(error==ERR_OK)
			{
				/* 用串口的方式进行回显或者也可以用UDP发送的方式进行回显 */
				printf("\r\n 成功接收数据 %s：来自ip为%s 端口为%d \r\n",
				(char*)new_buf->p->payload,//newbuf的结构体参数包含pbuf，pbuf的结构体参数payload指向数据
				ip4addr_ntoa(&new_buf->addr),
				new_buf->port);		
        netbuf_delete(new_buf);// 释放 netbuf 资源
			}
			vTaskDelay(100);
		}
  }
}

/* 任务2用于发送 */
static void Test2_Task(void* parameter)
{	 
	struct netconn * newconn;
	err_t error;
	ip_addr_t destip;
	struct netbuf* new_buf;
	char*senstring="这是一个UDP发送的线程";
	/* 目标IP地址参数初始化 */
	IP4_ADDR(&destip,169,254,12,42);
   for(;;)
	{
		/* 创建一个netconn结构体,UDP格式 */
    newconn=netconn_new(NETCONN_UDP);
		if(newconn==NULL)
		{
			printf("\r\n NETCONN创建失败 \r\n");
			vTaskDelay(100);
			continue;
		}
		
		/* 为了我们能一直发报文而消耗较少资源，我们进行连接操作 */
		error=netconn_connect(newconn,&destip,5001);
		if(error!=ERR_OK)
		{
			printf("\r\n 连接失败 \r\n");
			netconn_delete(newconn);//失败了得删除
			vTaskDelay(100);
			continue;
		}
		
		 /* 创建一个 netbuf */
		new_buf = netbuf_new();
		if(new_buf == NULL) 
		{
			printf("\r\n NETBUF 创建失败 \r\n");
			netconn_delete(newconn); // 删除 netconn
			vTaskDelay(100);
			continue;
		}

		/* 分配缓冲区并填充数据 */
		if(netbuf_ref(new_buf, senstring, strlen(senstring)) != ERR_OK)
	  {
			printf("\r\n NETBUF 数据赋值失败 \r\n");
			netbuf_delete(new_buf); // 删除 netbuf
			netconn_delete(newconn); // 删除 netconn
			vTaskDelay(100);
			continue;
		}
				
		for(;;)
		{
			error=netconn_send(newconn,new_buf);
			if(error!=ERR_OK)
			{
				printf("\r\n 发送失败 \r\n");
			}
			vTaskDelay(2000);
		} 
  }
}
