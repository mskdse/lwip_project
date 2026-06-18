#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "api.h"
#include "ip4_addr.h"
#include <string.h>
#include "tcp.h"
#include "ip4.h"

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
	struct netconn * newconn;//原NETCONN结构体
	struct netconn * new_new_conn;//新NETCONN结构体
	err_t error;
	ip_addr_t locltip;
	struct netbuf *new_buf;
	ip_addr_t client_ip;
	uint16_t client_port;
	/* 本地IP地址参数初始化 */
	IP4_ADDR(&locltip,192,168,137,5);
  for(;;)
	{
		/* 创建一个netconn结构体,TCP格式 */
    newconn=netconn_new(NETCONN_TCP);
		if(newconn==NULL)
		{
			printf("\r\n NETCONN创建失败 \r\n");
			vTaskDelay(100);
			continue;
		}
		
		/* 绑定本地IP与端口 */
		error=netconn_bind(newconn,&locltip,8848);
		if(error!=ERR_OK)
		{
			printf("\r\n 绑定本地IP和端口失败 \r\n");
			netconn_delete(newconn);//失败了得删除
			vTaskDelay(100);
			continue;
		}
		
		/* 设置监听 */
		error=netconn_listen(newconn);
		if(error!=ERR_OK)
		{
			printf("\r\n 设置监听失败 \r\n");
			netconn_delete(newconn);//失败了得删除
			vTaskDelay(100);
			continue;
		}
		
		/* 接收连接请求得到一个新的NETCONN结构体 */
		error=netconn_accept(newconn,&new_new_conn);
		if(error!=ERR_OK)
		{
			printf("\r\n 接收请求失败 \r\n");
			netconn_delete(newconn);//失败了得删除
			netconn_delete(new_new_conn);
			vTaskDelay(100);
			continue;
		}
		
		/* 进入接收阻塞状态 */
		for(;;)
		{
			error=netconn_recv(new_new_conn,&new_buf);
			if(error==ERR_OK)
			{
				/* 使用 netconn_peer 获取客户端的 IP 和端口 */
				error = netconn_peer(new_new_conn, &client_ip, &client_port);
				if(error == ERR_OK)
			  {
					/* 打印接收到的数据以及客户端信息 */
					printf("\r\n 成功接收数据：");
					for (int i = 0; i < new_buf->p->len; i++)
							printf("%c", ((char *)new_buf->p->payload)[i]);
					printf("，来自IP为%s 端口为%d\r\n", ip4addr_ntoa(&client_ip), client_port);
				} 
			 else 
				printf("\r\n 获取客户端地址失败 \r\n");	
        netbuf_delete(new_buf);// 释放 netbuf 资源
			}
			vTaskDelay(100);
		}
  }
}

/* 任务2 */
static void Test2_Task(void* parameter)
{	 
   for(;;)
	{
    vTaskDelay(2000);
  }
}
