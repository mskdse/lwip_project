#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "api.h"
#include "ip4_addr.h"
#include <string.h>
#include "lwip/sockets.h"
#include "lwip/sys.h"
#include "lwip/netif.h"
#include "lwip/init.h"
#include "lwip/tcp.h"
#include "lwip/ip.h"
#include "lwip/udp.h"
#include "pbuf.h"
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

/* 任务1用于发送 */
static void Test1_Task(void* parameter)
{	
	struct udp_pcb * newudp=NULL;
	err_t error;
	ip_addr_t ip_dset;
	IP4_ADDR(&ip_dset,169,254,12,42);
	struct pbuf*sendpbuf=NULL;
	char*sendstring="这是一个raw-api用udp发送的线程";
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
		 
		 /* udp连接 */
		 error=udp_connect(newudp,&ip_dset,8000);
		 if(error != ERR_OK)
		 {
			 printf("\r\n udp连接失败 \r\n");
			 udp_remove(newudp);
			 vTaskDelay(100);
			 continue;
		 }
		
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
		 
		for(;;)
		{
			udp_send(newudp,sendpbuf);
      vTaskDelay(4000);
		}
  }
}

/* 这个回调是这样的，RAW-API会自动接收，我们只需要处理回调的内容就行，而不是
   我们用这个回调来接收这个数据的意思。
*/
void task2_raw_recvcallback(void *arg, struct udp_pcb *pcb, struct pbuf *p,
                            const ip_addr_t *addr, u16_t port)
{
	 /* 检查接收到的数据是否为空 */
    if (p != NULL)
    {
			/* 打印发送方的 IP 地址和端口号和数据 */
			printf("Received UDP packet from %s: %d Data: %.*s \r\n \r\n",
			       ipaddr_ntoa(addr),port,p->len, (char *)p->payload);

			/* 释放接收到的数据缓冲区 */
			pbuf_free(p);
    }
    else
    {
      printf("Received empty packet or memory error.\n");
    }
}
/* 任务2用于接收,接收的优先级高 */
static void Test2_Task(void* parameter)
{
	struct udp_pcb * newudp=NULL;
	err_t error;
	ip_addr_t ip_home;
	IP4_ADDR(&ip_home,169,254,1,5);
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
		 
		 /* 绑定本地端口 */
		 error=udp_bind(newudp,&ip_home,8848);
		 if(error != ERR_OK)
		 {
			 printf("\r\n udp控制块绑定失败 \r\n");
			 vTaskDelay(100);
			 udp_remove(newudp);
			 continue;
		 }
		 
		 /* 这个回调函数比较特殊，只需要注册一次。 */
		 udp_recv(newudp,task2_raw_recvcallback,NULL);
		 for(;;)
		 {
			 
			 vTaskDelay(100);
		 }
	 }
}
