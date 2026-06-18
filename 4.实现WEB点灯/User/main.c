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

/* 任务1用于接收,接收的优先级高,采用多路复用方式 */
#define RCV_SIZE 256
char Rcv_buffer[RCV_SIZE];
#define HOME_ADDRSS    "192.168.137.5"
/* 该地址一定要设置成80，因为我是HTTP服务器 */
#define SERVER_PORT     80

#define SND_SIZE 256
char Snd_buffer[SND_SIZE];
char *HtmlPage = 
"<html>"
"<head>"
"<meta http-equiv=\"Content-Type\" content=\"text/html; charset=gb2312\" />"
"<title>web 点灯</title>"
"<script defer=\"defer\">"
"	function ledSwitch(string) {"
"   	var xmlhttp;"
"       if (window.XMLHttpRequest) {"
"       	xmlhttp = new XMLHttpRequest();"
"       } else {"
"           xmlhttp = new ActiveXObject(\"Microsoft.XMLHTTP\");"
"       }"
"       xmlhttp.onreadystatechange = function () {"
"       	if (xmlhttp.readyState == 4 && xmlhttp.status == 200) {"
"           	document.getElementById(\"txtState\").style.backgroundColor = xmlhttp.responseText;"
"				console.log(xmlhttp.responseText);"
"			}"
"		};"
"       xmlhttp.open(\"GET\", string, true);"
"       xmlhttp.send(); "
"	}"
"</script>"
"</head>"
"<body style=\"background-color:gray\">"
"<font size=\"12\" color=\"yellow\">"
"<b>"
"<div class=\"text\" style=\" text-align:center;\"><big>Web 点灯</big></div>"
"</b>"
"</font>"
"<br> </br>     "
"<div align=\"center\" id=\"txtState\"style=\"margin:auto;width:160px;height:160px;border-radius:50%;background:white;\"></div>"
"<br> </br>"
"<div style=\" text-align:center;\">"
"<input type=\"button\" value=\"打开\" style=\"width:160px;height:80px;background:green;\" onclick=\"ledSwitch('on')\" />"
"<input type=\"button\" value=\"关闭\" style=\"width:160px;height:80px;background:red;\" onclick=\"ledSwitch('off')\" />"
"</div>"
"</body>"
"</html>";

static void Test1_Task(void* parameter)
{	
	int server_fd, client_fd;
	struct sockaddr_in server_addr, client_addr;
	fd_set read_fds, active_fds;
	
	socklen_t client_len;
	int max_fd, activity, i;
  int bytes_read;
	
	/* 设置服务器地址和端口 */
	memset(&server_addr, 0, sizeof(server_addr));
	server_addr.sin_family = AF_INET;
	server_addr.sin_addr.s_addr = inet_addr(HOME_ADDRSS);
	server_addr.sin_port = htons(SERVER_PORT);
	for(;;)
	{
		//创建服务器套接字
		server_fd = socket(AF_INET, SOCK_STREAM, 0);
		if (server_fd < 0) 
		{
			printf("\r\n 套接字创建失败 \r\n");
			vTaskDelay(100);
			continue;
		}

	// 绑定套接字
	if(bind(server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
	{
		printf("\r\n 套接字绑定失败 \r\n");
		close(server_fd);
		vTaskDelay(100);
		continue;
	}

	//监听连接
	if(listen(server_fd,5) < 0) 
	{
		printf("\r\n 设置套接字监听失败 \r\n");
		close(server_fd);
		vTaskDelay(100);
		continue;
	}

	//初始化文件描述符集合
	FD_ZERO(&active_fds);
	FD_SET(server_fd, &active_fds);
	max_fd=server_fd;

	for(;;)
	{
		read_fds = active_fds;

		/* 使用select监控文件描述符 */
		activity = select(max_fd +1, &read_fds,NULL, NULL, NULL);
		if(activity<0) 
		{
			perror("Select failed");
			vTaskDelay(100);
			continue;
		}

			// 检查是否有新的连接
			if (FD_ISSET(server_fd,&read_fds)) 
			{
				client_len = sizeof(client_addr);
				client_fd = accept(server_fd, (struct sockaddr *)&client_addr, &client_len);
				if(client_fd < 0)
				{
					perror("Accept failed");
					vTaskDelay(100);
					continue;
				}

				printf("New connection from %s:%d\n",
							 inet_ntoa(client_addr.sin_addr),
							 ntohs(client_addr.sin_port));

				FD_SET(client_fd, &active_fds);
				if (client_fd > max_fd) {
						max_fd = client_fd;
				}
			}

			// 检查现有的连接是否有数据可读
			for (i = 0; i <= max_fd; i++)
			{
				if (i != server_fd && FD_ISSET(i, &read_fds)) 
				{
						memset(Rcv_buffer,0,RCV_SIZE);
						bytes_read=read(i,Rcv_buffer,RCV_SIZE);

						if (bytes_read <= 0)
						{
							// 客户端关闭连接
							printf("Connection closed by client\n");
							close(i);
							FD_CLR(i,&active_fds);
						} 
						else 
						{
							
							/* 进行数据的处理，分支总共有三个，一个是GET网页然后我们回应网页，一个		
							  是GET开灯，然后我们回应开灯，剩下的GET关灯我们回应关灯,否则404
							*/
							//是否为请求主页
								if(strncmp(Rcv_buffer, "GET / HTTP/1.1", 14) == 0){	
									//响应头
									sprintf(Snd_buffer, "HTTP/1.1 200 OK\r\n");
									write(i, Snd_buffer, strlen(Snd_buffer));
									//响应首部
									sprintf(Snd_buffer, "Content-Type: text/html\r\n");
									write(i, Snd_buffer, strlen(Snd_buffer));
									sprintf(Snd_buffer, "Connection: Keep-Alive\r\n");
									write(i, Snd_buffer, strlen(Snd_buffer));
									sprintf(Snd_buffer, "Content-Length: %d\r\n", strlen(HtmlPage));
									write(i, Snd_buffer, strlen(Snd_buffer));
									sprintf(Snd_buffer, "\r\n");
									write(i, Snd_buffer, strlen(Snd_buffer));
									//响应主题
									write(i, HtmlPage, strlen(HtmlPage));	
								//是否为 打开led
								}else if(strncmp(Rcv_buffer, "GET /on HTTP/1.1", 16) == 0){
									write(i, "green", strlen("green"));
									HAL_GPIO_WritePin(GPIOF, GPIO_PIN_7, GPIO_PIN_RESET);
								//是否为 关闭led
								}else if(strncmp(Rcv_buffer, "GET /off HTTP/1.1", 17) == 0){
									write(i, "red", strlen("red"));
									HAL_GPIO_WritePin(GPIOF, GPIO_PIN_7, GPIO_PIN_SET);
								//请求资源无效， 就是404
								}else{
									printf("GET Method Error\r\n");
									close(i);	
								}
 
					}
				}
			}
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
