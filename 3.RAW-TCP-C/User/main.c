#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "api.h"
#include "ip4_addr.h"
#include <string.h>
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

/* 该控制块为全局变量 */
struct tcp_pcb * tcp_ctrl_new=NULL;


/* 出错回调函数 */
void tcp_error_callback(void *arg, err_t err)
{
	printf("\r\n 连接失败 \r\n");
	tcp_close(tcp_ctrl_new);//失败了就释放内存
}

/* 发送回调函数 */
err_t tcp_sendcallback(void *arg, struct tcp_pcb *tpcb)
{
	char*sendstring="这个是一个raw-api的tcp发送的线程";
	tcp_write(tcp_ctrl_new,sendstring,strlen(sendstring)+1,TCP_WRITE_FLAG_COPY);
	return ERR_OK;
}

/* 连接回调函数 */
err_t tcp_connect_callback(void *arg, struct tcp_pcb *tpcb, err_t err)
{
	printf("\r\n 连接成功 \r\n");
	/* 注册一个周期性发送回调函数 */
	tcp_poll(tcp_ctrl_new,tcp_sendcallback,4);
	return ERR_OK;//连接上了才进行回调的动作，所以此时一定是ERR_OK
}

/* 任务2用于发送 */
static void Test2_Task(void* parameter)
{	 
	ip_addr_t dest_ipaddr;
	IP4_ADDR(&dest_ipaddr,169,254,12,42);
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
		
		/* 进行连接回调 */
		if(tcp_connect(tcp_ctrl_new,&dest_ipaddr,8000,tcp_connect_callback) != ERR_OK)
		{
			tcp_close(tcp_ctrl_new);//失败了就释放内存
			vTaskDelay(100);
			continue;
		}
		
		/* 注册异常函数回调 */
		tcp_err(tcp_ctrl_new,tcp_error_callback);
		for(;;)
		{
			
		}
  }
}
