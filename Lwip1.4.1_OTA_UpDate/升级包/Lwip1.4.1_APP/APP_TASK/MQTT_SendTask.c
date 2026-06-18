#include "MQTT_SendTask.h"
#include "lwip/dns.h"
#include "lwip/opt.h"
#include "lwip/sockets.h"     // socket API，例如 socket(), connect(), recv(), send() 等
#include "lwip/inet.h"        // 提供 inet_addr(), inet_ntoa() 等函数
#include "lwip/netdb.h"       // 提供 gethostbyname 和 netconn_gethostbyname
#include "lwip/ip_addr.h"     // 提供 ip_addr_t 类型和 ipaddr_ntoa 函数
#include "filesys.h"

/*********************************创建MQTT发送任务相关API***************************************/

TaskHandle_t MQTT_SendTaskHandle;//MQTT发送任务的句柄
static  void MQTT_SendTask(void*arg);//MQTT发送任务函数
#define MQTT_SendTask_SIZE   512 //MQTT发送任务的大小
#define MQTT_SendPRO         1   //MQTT发送任务优先级

/* 初始化MQTT发送任务 */
void MQTT_SendTask_Init(void)
{
	/* 定义一个创建信息返回值，默认为pdPASS */
	BaseType_t xReturn = pdPASS;
	
	/* 创建OTA任务 */
	xReturn=xTaskCreate((TaskFunction_t ) MQTT_SendTask,  /* 任务入口函数 */
											(const char*    ) "mqtt_sendtask",/* 任务名字 */
											(uint16_t       ) MQTT_SendTask_SIZE,  /* 任务栈大小 */
											(void *         ) NULL,        /* 任务入口函数参数 */
											(UBaseType_t    ) MQTT_SendPRO,   /* 任务的优先级 */
											(TaskHandle_t * ) &MQTT_SendTaskHandle  /* 任务控制块指针 */ 
						         );
  /* 打印出错信息 */           
  if(pdPASS == xReturn)
    printf("\r\n MQTT_SendTaskCreateSuccees");
  else
		printf("\r\n MQTT_SendTaskCreateError");
}

/**********************************最终运行的MQTT发送任务***************************************/

volatile int ALi_Socket=-1;//阿里云套接字
ip_addr_t alip_addr;//阿里巴巴的地址	
struct sockaddr_in connect_msg;//连接族信息
extern SemaphoreHandle_t MQTT_SRSYN;//用以同步的信号量
uint8_t Ali_TBuf[56];//版本号的缓冲区

/* DNS回调函数 */
static void dns_callback(const char* name,ip_addr_t* ipaddr, void* arg)
{
    if (ipaddr != NULL) {
        alip_addr = *ipaddr;
        printf("\r\n DNS Async Success: %s resolved to %s", name, ipaddr_ntoa(ipaddr));
    } else {
        printf("\r\n DNS Async Failed for %s, fallback to default IP: %s", name, Ali_DeaultIP);
        if (!ipaddr_aton(Ali_DeaultIP, &alip_addr)) {
            printf("\r\n Failed to convert default IP");
        }
    }
    // 这里可以给信号量释放，通知等待任务
    if (MQTT_SRSYN) {
        xSemaphoreGive(MQTT_SRSYN);
    }
}

/* MQTT发送任务 */
static void MQTT_SendTask(void*arg)
{
	  err_t err;
    struct hostent* host;

    // 同步解析尝试
    host = lwip_gethostbyname(Ali_HostUrl);

    if (host == NULL) {
        printf("\r\n[DNS Error] lwip_gethostbyname failed, try async dns_gethostbyname for %s", Ali_HostUrl);

        err = dns_gethostbyname(Ali_HostUrl, &alip_addr, dns_callback, NULL);
        if (err == ERR_ARG) {
            printf("\r\n[DNS Debug] Error: Invalid argument (ERR_ARG)");
        } else if (err == ERR_VAL) {
            printf("\r\n[DNS Debug] Error: Invalid value (ERR_VAL)");
        } else if (err == ERR_MEM) {
            printf("\r\n[DNS Debug] Error: Out of memory (ERR_MEM)");
        } else if (err == ERR_INPROGRESS) {
            printf("\r\n[DNS Debug] DNS request was sent (ERR_INPROGRESS), waiting async callback");
            // 等待信号量或自行处理等待
            if (MQTT_SRSYN) {
                if (xSemaphoreTake(MQTT_SRSYN, pdMS_TO_TICKS(5000)) == pdTRUE) {
                    printf("\r\n[DNS] Async DNS callback done");
                } else {
                    printf("\r\n[DNS] Async DNS timeout, fallback to default IP: %s", Ali_DeaultIP);
                    if (!ipaddr_aton(Ali_DeaultIP, &alip_addr)) {
                        printf("\r\n Failed to convert default IP");
                    }
                }
            }
        } else {
            printf("\r\n[DNS Debug] Unknown error: err = %d", err);
            printf("\r\n Fallback to default IP: %s", Ali_DeaultIP);
            if (!ipaddr_aton(Ali_DeaultIP, &alip_addr)) {
                printf("\r\n Failed to convert default IP");
            }
        }
    } else {
        struct in_addr* addr = (struct in_addr*)host->h_addr;
        alip_addr.addr = addr->s_addr;
        printf("\r\n DNS Sync Success: %s resolved to %s", Ali_HostUrl, inet_ntoa(*addr));
    }
	
	/* 设置好连接族信息 */
	connect_msg.sin_family=AF_INET;//族
	connect_msg.sin_port=htons(Ali_Port);//端口
  connect_msg.sin_addr.s_addr=alip_addr.addr;//ip地址

	 for(;;)
	{
		/* 创建一个套接字 */
			ALi_Socket=socket(AF_INET, SOCK_STREAM,0);
      if(ALi_Socket<0)
			{
				printf("\r\n socket create failed!");
				vTaskDelay(300);//每300ms尝试一次创建
				continue;
			}
			else
				printf("\r\n socket create succees");
			
		/* 进行网络连接 */
		if( connect( ALi_Socket,
			          (struct sockaddr *)&connect_msg,
				         sizeof(connect_msg)) < 0
			)
	  {
				int sockerr = 0;
				socklen_t len = sizeof(sockerr);
				getsockopt(ALi_Socket, SOL_SOCKET, SO_ERROR, &sockerr, &len);
				printf("\r\n Ali Connect failed! Error %d: ", sockerr);
			
			 /* 打印目标地址信息帮助调试 */
			printf("\r\n Trying to connect to: %s port %d", 
							       inet_ntoa(connect_msg.sin_addr), 
							       ntohs(connect_msg.sin_port));
			
			close(ALi_Socket);
			vTaskDelay(300);
			continue;
	  }
	else
		printf("\r\n Ali Connect succees");	
	 
	  /* 在发送MQTT报文之前释放二值信号量同步发送线程与接收线程，此时可以接收 */
	   xSemaphoreGive(MQTT_SRSYN);//V操作
	
		/* 发送MQTT连接报文连接上对应物联网平台 */
		 AliBaBa_Connect();
	  
	 /* 订阅物模型下发的主题，质量为0 */
	   AliBaBa_SubTopic(Ali_SetTopic,0x8800,Seve_Qs0);
	
	 /* 订阅OTA升级包的URL,质量0 */
	   AliBaBa_SubTopic(Ali_OTAUpdate,0x8810,Seve_Qs0);
	
	 /* 订阅OTA下发分片下载包的信息,质量0 */
	   AliBaBa_SubTopic(Ali_OTAFileDowndRet,0x8820,Seve_Qs0);
	
	 /* 订阅主动发起请求包信息,质量0 */
	   AliBaBa_SubTopic(Ali_OTAURLSub,0x8830,Seve_Qs0);
	
	 /* 读取文件系统里面的版本信息然后发布出去 */
		SdCard_Moument();
		FIL* otaflagfp=SdCard_CreateFp();
		SdCard_OpenFile(otaflagfp,"1:OTAFlag.txt");
		SdCard_ReadFile(otaflagfp,Ali_TBuf,f_size(otaflagfp));
		SdCard_CloseFile(&otaflagfp);
		SdCard_UnMoument();
		char *version_str = NULL;
		for (uint16_t i = 0; i < sizeof(Ali_TBuf) - 8; i++) // 至少保证 "Version=" 后还有字符
		{
			if (Ali_TBuf[i] == 'V' && Ali_TBuf[i+1] == 'e' && Ali_TBuf[i+2] == 'r' &&
					Ali_TBuf[i+3] == 's' && Ali_TBuf[i+4] == 'i' && Ali_TBuf[i+5] == 'o' &&
					Ali_TBuf[i+6] == 'n' && Ali_TBuf[i+7] == '=')
			{
				version_str = (char*)&Ali_TBuf[i + 8]; // 指向版本号字符串起始处
				break;
			}
		}
		// 可选：将版本字符串截断成干净字符串（替换结尾 \r 或 \n）
		for(uint8_t j=0;j <15;j++) // 最多查找15字符防止越界
		{
			if (version_str[j] == '\r' || version_str[j] == '\n' || version_str[j] == '\0')
			{
				version_str[j] = '\0';
				break;
			}
		}
		AliBaBa_PubQS1_Version(version_str,0x8827);//发布版本号
		version_str=NULL;
		memset(Ali_TBuf,'\0',sizeof(Ali_TBuf));
		
		/* 进入MQTT发送线程 */
		uint32_t TimeCount=0;
		float temp=23.8;
		uint8_t humi=50;
		for(;;)
	 {
     vTaskDelay(1);
		 TimeCount++;
		 
		 /* 每2S上传一次温湿度和LED状态翻转一次蜂鸣器 */
		 if(TimeCount%2000==0)
		 {
			 Beep_Golise();
			 /* 模拟温湿度变化 */
			 if(temp<=50)
				 temp++;
			 else
				 temp-=20;
			 
			 if(humi<=90)
				 humi++;
			 else
				 humi-=20;
			 AliBaBa_PubQs0_temphumiled(&temp,&humi,NULL);
		 }
		 
		 /* 每50S发送一次心跳包 */
		 if(TimeCount>=50000)
		 {
			 TimeCount=0;
			 AliBaBa_PingReg();
		 }
	 }
	}
}
