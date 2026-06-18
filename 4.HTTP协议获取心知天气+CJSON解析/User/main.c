#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "api.h"
#include "ip4_addr.h"
#include <string.h>
#include "sockets.h"
#include "dns.h"
#include "cJSON.h"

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


#define WEB_ADDR   "api.seniverse.com"
#define HTTP_PORT  80
/* 心知天气里面的什么key啦什么的都换成自己的，这个地址才有效 */
#define  KEY    "SfgIJRodRYdBrPTQ5"  //自己的私钥
#define  LOCAL  "xuchang"             //地区
char HTTP_Sendbuf[256];

#define BUFSIZE  1024
char HTTP_Rbuf[BUFSIZE];

static void Test2_Task(void* parameter) 
{
  int tcp_socket;
	struct sockaddr_in send_cfg;
  /* 解析域名为IP地址 */
	ip_addr_t ip_addr;
	if (netconn_gethostbyname(WEB_ADDR,&ip_addr) != ERR_OK) 
		printf("\r\n DNS Error \r\n");
	else
		printf("\r\n DNS Suseeses ip=%s \r\n",ipaddr_ntoa(&ip_addr));
	
	/* HTTP报文构建 */
	sprintf(HTTP_Sendbuf,"GET https://api.seniverse.com/v3/weather/now.json?key=%s&location=%s&language=zh-Hans&unit=c "
											 "HTTP/1.1"
											 "\r\n"
											 "Host:api.seniverse.com\r\n"
											 "\r\n",KEY,LOCAL);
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
	 /* 第一次返回的是响应参数 */
		memset(HTTP_Rbuf,'\0',sizeof(HTTP_Rbuf));
		recv(tcp_socket,HTTP_Rbuf,sizeof(HTTP_Rbuf),0);  //第一次返回的响应参数
		printf("\r\n %s \r\n",HTTP_Rbuf);
		/* 第二次返回的是数据 */
		memset(HTTP_Rbuf,'\0',sizeof(HTTP_Rbuf));
		recv(tcp_socket,HTTP_Rbuf,sizeof(HTTP_Rbuf),0);  //第一次返回的响应参数
		printf("\r\n %s \r\n",HTTP_Rbuf);
//////////////////////////////////////////////////////////////////////////////////		
		/* 使用CJSON库解析数据,CJSON库最少需要3kb的heap空间才能正常工作 */
		cJSON *json = cJSON_Parse(HTTP_Rbuf);
		if (json == NULL) {
				printf("\r\n 解析JSON失败！\r\n");
				close(tcp_socket);
		}

		/* 获取 "results" 数组 */
		cJSON *results = cJSON_GetObjectItem(json, "results");
		if (!results || cJSON_GetArraySize(results) == (size_t)-1) {
				printf("\r\n results 解析失败！\r\n");
				cJSON_Delete(json);
		}

		/* 获取第一个结果 */
		cJSON *result = cJSON_GetArrayItem(results, 0);
		
		/* 获取 "location" 对象 */
		cJSON *location = cJSON_GetObjectItem(result, "location");
		const char *city = cJSON_GetStringValue(cJSON_GetObjectItem(location, "name"));
		const char *country = cJSON_GetStringValue(cJSON_GetObjectItem(location, "country"));
		const char *path = cJSON_GetStringValue(cJSON_GetObjectItem(location, "path"));

		/* 获取 "now" 对象 */
		cJSON *now = cJSON_GetObjectItem(result, "now");
		const char *weather_text = cJSON_GetStringValue(cJSON_GetObjectItem(now, "text"));
		const char *temperature = cJSON_GetStringValue(cJSON_GetObjectItem(now, "temperature"));

		/* 获取最后更新时间 */
		const char *last_update = cJSON_GetStringValue(cJSON_GetObjectItem(result, "last_update"));

		/* 打印相关信息 */
		printf("\r\n 地点: %s \r\n", path);  // 显示完整路径，如“许昌,许昌,河南,中国”
		printf("\r\n 天气: %s \r\n", weather_text);
		printf("\r\n 温度: %s°C \r\n", temperature);
		printf("\r\n 最后更新时间: %s \r\n", last_update);

		/* 清理 JSON 对象 */
		cJSON_Delete(json);

		/* 关闭套接字 */
		close(tcp_socket);
		for(;;)
		{		
			
		}
  } 
}
