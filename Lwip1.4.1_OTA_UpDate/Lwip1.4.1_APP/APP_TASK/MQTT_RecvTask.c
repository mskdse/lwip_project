#include "MQTT_RecvTask.h"

/*********************************创建MQTT接收任务相关API***************************************/

TaskHandle_t   MQTT_RecvTaskHandle;//MQTT接收任务的句柄
extern TaskHandle_t MQTT_SendTaskHandle;//MQTT发送任务的句柄
static  void MQTT_RecvTask(void*arg);//MQTT接收任务函数
#define MQTT_RecvTask_SIZE   512 //MQTT接收任务的大小
#define MQTT_RecvPRO         1   //MQTT接收任务优先级

/* 初始化MQTT发送任务 */
void MQTT_RecvTask_Init(void)
{
	/* 定义一个创建信息返回值，默认为pdPASS */
	BaseType_t xReturn = pdPASS;
	
	/* 创建OTA任务 */
	xReturn=xTaskCreate((TaskFunction_t ) MQTT_RecvTask,  /* 任务入口函数 */
											(const char*    ) "mqtt_recvtask",/* 任务名字 */
											(uint16_t       ) MQTT_RecvTask_SIZE,  /* 任务栈大小 */
											(void *         ) NULL,        /* 任务入口函数参数 */
											(UBaseType_t    ) MQTT_RecvPRO,   /* 任务的优先级 */
											(TaskHandle_t * ) &MQTT_RecvTaskHandle  /* 任务控制块指针 */ 
						         );
  /* 打印出错信息 */           
  if(pdPASS == xReturn)
    printf("\r\n MQTT_RecvTaskCreateSuccees");
  else
		printf("\r\n MQTT_RecvTaskCreateError");
}

/**********************************字符串比对函数***********************************************/

/**
 * @brief 在数组中查找子字符串的起始位置
 * @param array 数组首地址
 * @param pattern 要比对的字符串
 * @param array_len 数组的实际长度
 * @return 成功返回子字符串起始位置(索引)，失败返回-1
 */
static int16_t find_substring(const uint8_t* array, const uint8_t* pattern, uint16_t array_len) {
    if (array == NULL || pattern == NULL || array_len == 0)
        return -1;
    
	  uint16_t i,j;
		
    // 计算pattern的长度(直到遇到'\0')
    uint16_t pattern_len = 0;
    while (pattern[pattern_len] != '\0') {
        pattern_len++;
        // 防止pattern没有终止符导致无限循环
        if (pattern_len > array_len)
            return -1;
    }
    
    // 如果pattern是空字符串或比array长
    if (pattern_len == 0 || pattern_len > array_len)
        return -1;
    
    // 主匹配循环
    for (i = 0; i <= array_len - pattern_len; i++) {
        for (j = 0; j < pattern_len; j++) {
            if (array[i + j] != pattern[j]) {
                break;
            }
        }
        
        // 如果完整匹配了pattern
        if (j == pattern_len)
            return i;
    }
    
    return -1;
}

/**********************************最终运行的MQTT接收任务***************************************/

extern volatile int ALi_Socket;//阿里云套接字,外部链接
extern SemaphoreHandle_t MQTT_SRSYN;//用以同步的信号量
extern QueueHandle_t     MQTT_RLib;//用于MQTT接收线程和MQTT库的消息传递的消息队列
extern QueueHandle_t     MQTT_ROTAURL;//用于MQTT接收线程接收URL请求包发送给OTA线程的消息队列
extern SemaphoreHandle_t MQTT_ROTASYN;//用于接收与OTA线程同步的信号量
extern QueueHandle_t     MQTT_ROTADOW;//用于MQTT接收线程接收OTA分片包发送给OTA线程的消息队列

#define ALi_RecvSize  2048     //最大接收字节数量
volatile static   int16_t ALi_RecvLen;//实际接收长度,带符号
volatile static   int16_t ALi_MechRet;//字符串匹配返回索引
static   uint8_t  ALiRecvBuf[ALi_RecvSize];//阿里云接收缓冲区大小
static   MQTT_LibType      MQTT_RLibMsg;//消息队列的实际内容
static   Ali_OTAinfo       ALi_OTAURLInfo;//阿里云OTA升级包的信息
static   uint8_t         Ali_OTABuf[512];//存储OTA分片下载包信息的缓冲区
static   uint8_t         Ota_repeatflag=0;//防止收到的数据包里面有OTA推送URL相关主题导致重复写队列

/* MQTT接收任务 */
static void MQTT_RecvTask(void*arg)
{
	/* 在接收之前确保已经连接上 */
	  xSemaphoreTake(MQTT_SRSYN,portMAX_DELAY);//P操作
	
	/* 此时两条线程已经同步，可以删除信号量了 */
	  vSemaphoreDelete(MQTT_SRSYN);
	 for(;;)
	{
		/* 阻塞式接收数据 */
		ALi_RecvLen=read(ALi_Socket,ALiRecvBuf,sizeof(ALiRecvBuf));
		if(ALi_RecvLen>0)
		{
			
			/* 辨析MQTT3.1.1版本的全部应答报文 */
			if( ALi_RecvLen==4 && 
				  (((ALiRecvBuf[0]&0xf0)>>4)==CONNACK) &&
  		    ((ALiRecvBuf[0]&0x0f)==CONNACK_FLag) &&
          (ALiRecvBuf[1]==0x02)
			  )
			{
				printf("\r\nRecvd Mqtt_ConnectPacketACK");//接收到连接应答报文
				MQTT_RLibMsg.len=4;
				memcpy(MQTT_RLibMsg.MQACK,ALiRecvBuf,4);
				xQueueSend(MQTT_RLib,&MQTT_RLibMsg,portMAX_DELAY);
			}
		 else if( ALi_RecvLen==2 && 
			        (((ALiRecvBuf[0]&0xf0)>>4)==PINGRESP) &&
  		        ((ALiRecvBuf[0]&0x0f)==PINGRESP_FLag) &&
              (ALiRecvBuf[1]==0x00)
		        )
		 {
			 printf("\r\nRecvd Mqtt_PingREGACK");//接收到心跳应答报文
			 MQTT_RLibMsg.len=2;
			 memcpy(MQTT_RLibMsg.MQACK,ALiRecvBuf,2);
			 xQueueSend(MQTT_RLib,&MQTT_RLibMsg,portMAX_DELAY);
		 }
		 else if( ALi_RecvLen==5 && 
			        (((ALiRecvBuf[0]&0xf0)>>4)==SUBACK) &&
  		        ((ALiRecvBuf[0]&0x0f)==SUBACK_FLag) &&
              (ALiRecvBuf[1]==0x03)
		        )
		 {
			 printf("\r\nRecvd Mqtt_SubScribeGACK");//接收到订阅应答报文
			 MQTT_RLibMsg.len=5;
			 memcpy(MQTT_RLibMsg.MQACK,ALiRecvBuf,5);
			 xQueueSend(MQTT_RLib,&MQTT_RLibMsg,portMAX_DELAY);
		 }
		 else if( ALi_RecvLen==4 && 
			        (((ALiRecvBuf[0]&0xf0)>>4)==UNSUBACK) &&
  		        ((ALiRecvBuf[0]&0x0f)==UNSUBACK_FLag) &&
              (ALiRecvBuf[1]==0x02)
		        )
		 {
			 printf("\r\nRecvd Mqtt_UnSubScribeGACK");//接收到取消订阅应答报文
			 MQTT_RLibMsg.len=4;
			 memcpy(MQTT_RLibMsg.MQACK,ALiRecvBuf,4);
			 xQueueSend(MQTT_RLib,&MQTT_RLibMsg,portMAX_DELAY);
		 }
		 else if( ALi_RecvLen==4 && 
			        (((ALiRecvBuf[0]&0xf0)>>4)==PUBACK) &&
  		        ((ALiRecvBuf[0]&0x0f)==PUBACK_FLag) &&
              (ALiRecvBuf[1]==0x02)
		         )
		 {
			 printf("\r\nRecvd PUBLISHACK");//接收到质量为1的发布应答报文
			 MQTT_RLibMsg.len=4;
			 memcpy(MQTT_RLibMsg.MQACK,ALiRecvBuf,4);
			 xQueueSend(MQTT_RLib,&MQTT_RLibMsg,portMAX_DELAY);
		 }
		 
		 /* 既然超过5个字节，那必然不是应答报文 */
		 if(ALi_RecvLen>5)
		 {
        /* 回显机制用于测试，不然无法保证队列是否正确接收数据 */
				printf("\r\n------------------------------------------------\r\n");
				for (uint16_t i = 0; i < ALi_RecvLen; i++)
						 printf("%c", ALiRecvBuf[i]);
				printf("\r\n------------------------------------------------\r\n");
			 
			 /* 如果匹配到物模型下发命令的主题 */
			 if( (ALi_MechRet=find_substring( ALiRecvBuf,
																		    (uint8_t*)Ali_SetTopic,
																		     ALi_RecvLen))!=-1 )
			 {
				 printf("\r\nRecvd AliSetTSLModelPack");
				 if( (ALi_MechRet=find_substring( ALiRecvBuf,
					                                (uint8_t*)"\"LightSwitch\":1",
																		       ALi_RecvLen))!=-1 )
				 {
						LED_ON(LED_R);
				 }
				 else if( (ALi_MechRet=find_substring( ALiRecvBuf,
					                                (uint8_t*)"\"LightSwitch\":0",
																		       ALi_RecvLen))!=-1 )
				 {
						LED_OFF(LED_R);
				 }
			 }
			 
			 /* 如果匹配到被动或者主动OTA请求时的URL包那么对该包开始拆包
			    拆出Size,StreamID,版本号，写入到阿里OTA信息结构体中 */
			 if( (ALi_MechRet=find_substring( ALiRecvBuf,
																		    (uint8_t*)Ali_OTAUpdate,
																		     ALi_RecvLen))!=-1 ||
			     (ALi_MechRet=find_substring( ALiRecvBuf,
																		    (uint8_t*)Ali_OTAURLSub,
																		     ALi_RecvLen))!=-1 )
			  {
					/* 防止数据包中有OTA相关API造成重复提取然后写入队列 */
					if(Ota_repeatflag==0)
					{
						Ota_repeatflag=1;
						
            char *json_start = strchr((char *)ALiRecvBuf + ALi_MechRet, '{');
						// 提取 size
						char *p = strstr(json_start, "\"size\":");
						if (p)
						{
							p += 7; // 跳过 "size":
							ALi_OTAURLInfo.size = (uint32_t)atoi(p);
						}

						// 提取 streamId
						p = strstr(json_start, "\"streamId\":");
						if (p)
						{
							p += 11; // 跳过 "streamId":
							ALi_OTAURLInfo.stremid = (uint32_t)atoi(p);
						}

						// 提取 version
						p = strstr(json_start, "\"version\":\"");
						if (p)
						{
							p += strlen("\"version\":\"");
							int i = 0;
							while (i < sizeof(ALi_OTAURLInfo.version) - 1 && p[i] && p[i] != '"')
							{
									ALi_OTAURLInfo.version[i] = p[i];
									i++;
							}
							ALi_OTAURLInfo.version[i] = '\0'; // 终止符
						}
						json_start=NULL;//防止野指针
						
						printf("\r\n RecvdOTAURLInfo= %d %d %s",
										ALi_OTAURLInfo.size,
										ALi_OTAURLInfo.stremid,
										ALi_OTAURLInfo.version);
						
						/* 将数据写入到消息队列发送给OTA线程 */
						xQueueSend(MQTT_ROTAURL,&ALi_OTAURLInfo,portMAX_DELAY);
						
						/* 唤醒OTA的线程 */
	          xSemaphoreGive(MQTT_ROTASYN);//V操作
						
						/* 挂起发送任务防止与OTA任务中发生分片包互斥，OTA完成
						   后也不需要该线程因为直接跳A区了 */
						vTaskSuspend(MQTT_SendTaskHandle);
					}
				}
				
				/* 如果匹配到分片包的内容 */
				if( (ALi_MechRet=find_substring( ALiRecvBuf,
																		    (uint8_t*)Ali_OTAFileDowndRet,
																		     ALi_RecvLen))!=-1 )
				{
					 memcpy(Ali_OTABuf,&ALiRecvBuf[ALi_MechRet],sizeof(Ali_OTABuf));
					 uint8_t* ptr=Ali_OTABuf;//定义一个指针指向该缓冲区
					 xQueueSend(MQTT_ROTADOW,&ptr,portMAX_DELAY);//传递缓冲区指针
					 ptr=NULL;
				}
				
		  }
				
		}
		else if(ALi_RecvLen==0)
		{
			printf("\r\n ALi_SocketClosed");
		}
		else if(ALi_RecvLen<0)
		{
			printf("\r\n ALi_SocketRecvError");
		}
		memset(ALiRecvBuf,'\0',sizeof(ALiRecvBuf));//用完清空
	}
}
