#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "api.h"
#include "ip4_addr.h"
#include <string.h>
#include "sockets.h"
#include "dns.h"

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

#define WEB_ADDR   "106.ihuyi.com"
#define HTTP_PORT   80
/* 跟心知天气差不多，你的POST请求也是要自己构建参数的 */
char HTTP_Sendbuf[512];
char POST_Data[512];

#define BUFSIZE  1024
char HTTP_Rbuf[BUFSIZE];

static void Test2_Task(void* parameter) 
{
  int tcp_socket;
	struct sockaddr_in send_cfg;
  /* 解析域名为IP地址 */
	ip_addr_t ip_addr;
	if (netconn_gethostbyname(WEB_ADDR,&ip_addr) != ERR_OK) 
		printf("\r\n DNS 解析失败 \r\n");
	else
		printf("\r\n DNS 解析成功，ip=%s \r\n",ipaddr_ntoa(&ip_addr));
	
	
	/* HTTP报文构建，直接抄互亿给的源码的格式，
     官方给的源码居然是错误的。	*/
	//发送数据
	  uint16_t len;
    memset(POST_Data, 0, 512); //清空数组
    strcat(POST_Data, "account=C09561036&password=7a907d246fd67c2ee9b49557a908a825&mobile=15057091531&content=您的验证码是：1438。请不要把验证码泄露给其他人。");
    char*str=(char *)malloc(128);
	  if(str==NULL)
			printf("\r\n malloc error \r\n");
    len = strlen(POST_Data);
    sprintf(str, "Content-Length: %d\r\n\r\n", len);  //计算待发送的请求包体的长度
    memset(HTTP_Sendbuf, 0, 512);//清空数组
    //构造POST请求行
    strcat(HTTP_Sendbuf, "POST /webservice/sms.php?method=Submit&format=json HTTP/1.1\r\n");
    //构造Host字段
    strcat(HTTP_Sendbuf, "Host: ");
    strcat(HTTP_Sendbuf, "106.ihuyi.com");
    strcat(HTTP_Sendbuf, "\r\n");
    //构造Content-Type字段
    strcat(HTTP_Sendbuf, "Content-Type: application/x-www-form-urlencoded\r\n");
    //构造Content-Length字段
    strcat(HTTP_Sendbuf, str);
		free(str);
		str=NULL;
    //构造请求包体
    strcat(HTTP_Sendbuf, POST_Data);
    strcat(HTTP_Sendbuf, "\r\n\r\n");
    //输出请求内容  测试
    printf("Request Data: \n%s\n",HTTP_Sendbuf);
	
	
	/* 设置发送 */
	send_cfg.sin_family=AF_INET;
  send_cfg.sin_port=htons(HTTP_PORT);
  send_cfg.sin_addr.s_addr=ip_addr.addr;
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
		
		/* 发送HTTP报文 */
		if(send(tcp_socket,HTTP_Sendbuf,strlen(HTTP_Sendbuf)+1,0)<0)
		{
				printf("\r\n 发送失败 \r\n");
				close(tcp_socket);
				vTaskDelay(100);
				continue;
		}
		printf("\r\n HTTP 请求已发送 \r\n");
		
		/* 顺利接收HTTP响应并打印 */
	 /* 返回的是响应结果，到底有没有发出去的结果 */
		memset(HTTP_Rbuf,'\0',sizeof(HTTP_Rbuf));
		recv(tcp_socket,HTTP_Rbuf,sizeof(HTTP_Rbuf),0);  //第一次返回的响应参数
		printf("\r\n %s \r\n",HTTP_Rbuf);
		for(;;)
		{		
		}
  } 
}

