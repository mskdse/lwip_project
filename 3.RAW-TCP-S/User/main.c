#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "api.h"
#include "ip4_addr.h"
#include <string.h>
#include "tcp.h"
#include "ip4.h"
#include "sockets.h"
#include "tcp.h"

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

/* 该控制块为全局变量 */
struct tcp_pcb * tcp_ctrl_new=NULL;

/* 处理接收数据的函数 */
err_t tcp_recv_callback(void *arg, struct tcp_pcb *tpcb,
                             struct pbuf *p, err_t err)
{
	  if(p == NULL) // 客户端关闭连接
    {
        printf("\r\n 客户端关闭连接 \r\n");
        tcp_close(tpcb);
        return ERR_OK;
    }

    if (err != ERR_OK) // 检查是否有其他错误
    {
        printf("\r\n 接收数据错误: %d \r\n", err);
        pbuf_free(p);
        return err;
    }

    /* 打印接收方 IP 和端口号 */
    printf("\r\n 来自IP: %s 来自端口: %u \r\n",
		        ipaddr_ntoa(&tpcb->remote_ip), 
		        tpcb->remote_port);

    /* 打印接收到的数据 */
    printf("\r 数据: ");
    struct pbuf *q = p;
    while (q != NULL) // 遍历所有 pbuf 链，打印数据
    {
        printf("%.*s", q->len, (char *)q->payload);
        q = q->next;
    }
    printf("\r\n");

    /* 确认接收到的数据 */
    tcp_recved(tpcb, p->tot_len);

    /* 释放 pbuf */
    pbuf_free(p);

    return ERR_OK;
}

/* 处理连接请求的回调函数 */
err_t tcp_accept_callback(void *arg, struct tcp_pcb *newpcb, err_t err)
{
	/* 注意不要搞错，要用这个函数参数newpcb而不是用我们之前的 */
	tcp_recv(newpcb,tcp_recv_callback);
	return ERR_OK;
}											

/* 任务1用于接收,接收的优先级高 */
static void Test1_Task(void* parameter)
{
  ip_addr_t home_ipaddr;
	IP4_ADDR(&home_ipaddr,169,254,1,5);	
	for(;;)
	{
		/* 创建一个tcp控制块 */
		tcp_ctrl_new=tcp_new();
		if(tcp_ctrl_new == NULL)
		{
			printf("\r\n tcp控制块创建失败 \r\n");
			vTaskDelay(100);
			continue;
		}
		
		/* 绑定自家端口 */
		if(tcp_bind(tcp_ctrl_new,&home_ipaddr,8848) != ERR_OK)
		{
			printf("\r\n tcp控制块绑定失败 \r\n");
			tcp_close(tcp_ctrl_new);
			vTaskDelay(100);
			continue;
		}
		
		/* 开启监听,监听函数会释放原有内存，然后返回新的内存块 */
		tcp_ctrl_new=tcp_listen_with_backlog(tcp_ctrl_new,5);
		if(tcp_ctrl_new == NULL)
		{
			printf("\r\n tcp控制块设置监听失败 \r\n");
			vTaskDelay(100);
			continue;
		}
		
		/* 注册处理连接请求的回调函数 */
		tcp_accept(tcp_ctrl_new,tcp_accept_callback);
		for(;;)
		{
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
