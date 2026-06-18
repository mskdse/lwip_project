#include "OTA.h"
#include "lwip/dns.h"
#include "lwip/opt.h"
#include "lwip/sockets.h"     // socket API，例如 socket(), connect(), recv(), send() 等
#include "lwip/inet.h"        // 提供 inet_addr(), inet_ntoa() 等函数
#include "lwip/netdb.h"       // 提供 gethostbyname 和 netconn_gethostbyname
#include "lwip/ip_addr.h"     // 提供 ip_addr_t 类型和 ipaddr_ntoa 函数
#include "filesys.h"

/*********************************创建OTA任务相关API***************************************/

TaskHandle_t  OTATaskHandle;//OTA任务的句柄
static  void  OTATask(void*arg);//OTA任务函数
#define       OTATask_SIZE   512 //OTA任务的大小
#define       OTAPRO         2   //OTA任务优先级

/* 初始化OTA任务 */
void OTA_Init(void)
{
	/* 定义一个创建信息返回值，默认为pdPASS */
	BaseType_t xReturn = pdPASS;
	
	/* 创建OTA任务 */
	xReturn=xTaskCreate((TaskFunction_t ) OTATask,  /* 任务入口函数 */
											(const char*    ) "OTAtask",/* 任务名字 */
											(uint16_t       ) OTATask_SIZE,  /* 任务栈大小 */
											(void *         ) NULL,        /* 任务入口函数参数 */
											(UBaseType_t    ) OTAPRO,   /* 任务的优先级 */
											(TaskHandle_t * ) &OTATaskHandle  /* 任务控制块指针 */ 
						         );
  /* 打印出错信息 */           
  if(pdPASS == xReturn)
    printf("\r\n OTATaskCreateSuccees");
  else
		printf("\r\n OTATaskCreateError");
}

/* 系统复位 */
void OTA_SystemDeInit(void)
{
    __disable_irq();  // 先关中断

    RCC_DeInit();//时钟系统

    // GPIO
    GPIO_DeInit(GPIOA); 
	  GPIO_DeInit(GPIOB); 
	  GPIO_DeInit(GPIOC); 
	  GPIO_DeInit(GPIOD);
    GPIO_DeInit(GPIOE); 
	  GPIO_DeInit(GPIOF); 
	  GPIO_DeInit(GPIOG); 
	  GPIO_DeInit(GPIOH);
    GPIO_DeInit(GPIOI); 
	  GPIO_DeInit(GPIOJ); 
	  GPIO_DeInit(GPIOK);

    // 外设
    USART_DeInit(USART1);
    SDIO_DeInit();
    ETH_DeInit();
    FSMC_NORSRAMDeInit(FSMC_Bank1_NORSRAM4);

    // DMA
    DMA_DeInit(DMA1_Stream0); 
		DMA_DeInit(DMA1_Stream1); 
		DMA_DeInit(DMA1_Stream2);
    DMA_DeInit(DMA1_Stream3); 
		DMA_DeInit(DMA1_Stream4); 
		DMA_DeInit(DMA1_Stream5);
    DMA_DeInit(DMA1_Stream6); 
		DMA_DeInit(DMA1_Stream7);
    DMA_DeInit(DMA2_Stream0); 
		DMA_DeInit(DMA2_Stream1); 
		DMA_DeInit(DMA2_Stream2);
    DMA_DeInit(DMA2_Stream3); 
		DMA_DeInit(DMA2_Stream4); 
		DMA_DeInit(DMA2_Stream5);
    DMA_DeInit(DMA2_Stream6); 
		DMA_DeInit(DMA2_Stream7);

    // 清除 SysTick
    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL  = 0;

    // 关闭中断、清挂起
    for(uint8_t i = 0; i < 8; i++) {
        NVIC->ICER[i] = 0xFFFFFFFF;
        NVIC->ICPR[i] = 0xFFFFFFFF;
    }

    // 重定向中断向量表到 bootloader
    SCB->VTOR = NVIC_VectTab_FLASH | (NVIC_FLASHA_OFFSET & (uint32_t)0x1FFFFF80);

    // 不要 __enable_irq()，让 bootloader 决定何时开中断
}


/**********************************最终运行的OTA任务***************************************/

extern   QueueHandle_t     MQTT_ROTAURL;//用于MQTT接收线程接收URL请求包发送给OTA线程的消息队列
extern   SemaphoreHandle_t MQTT_ROTASYN;//用于接收与OTA线程同步的信号量
extern   QueueHandle_t     MQTT_ROTADOW;//用于MQTT接收线程接收OTA分片包发送给OTA线程的消息队列

#define  ALi_ShardDowSize  256          //OTA升级包每次分片最大字节数

static   Ali_OTAinfo       ALi_OTAURLInfo;//阿里云OTA升级包的信息
static   volatile uint8_t  OTAState=0;//OTA状态机
static   volatile uint8_t  OTADErrFlag=0;//OTA下载出错标志位
static   FIL*              OTAFp=NULL;//OTA文件指针
static   FIL*              OTAFlagFp=NULL;//OTAFlag的文件指针
static   volatile uint32_t NeedBytes=0;//文件需要写入的字节
static   volatile uint32_t ActualBytes=0;//文件实际写入的字节
static   volatile uint16_t Ali_OTADowSize=0;//每次分片写入的字节
static   volatile uint16_t Ali_OTADowNum=0;//分片号码
static   volatile uint32_t Ali_OTADowOfset=0;//分片偏移量
static   char              filpath[30];//OTA文件路径缓冲区
static   uint8_t           verBuf[32];//OTAFlag文件中的初始版本号
static   uint8_t           OTAFlagFpBuf[100];//OTAFlag文件的操作缓冲区

/* OTA任务 */
static void OTATask(void*arg)
{
	 /* 该线程一直睡眠直到发生OTA事件则被唤醒 */
	  xSemaphoreTake(MQTT_ROTASYN,portMAX_DELAY);//P操作
	
	/* 已经唤醒了，可以删除信号量了 */
	  vSemaphoreDelete(MQTT_ROTASYN);
	
	/* 读取对应的URL */
		xQueueReceive(MQTT_ROTAURL,&ALi_OTAURLInfo,portMAX_DELAY);
		printf("\r\n OTATaskRecvURL:Size=%d streamID=%d Version=%s",
						ALi_OTAURLInfo.size,
						ALi_OTAURLInfo.stremid,
						ALi_OTAURLInfo.version);

	 for(;;)
	{
		
		/* 默认进入状态0先挂载我们的文件系统创建好
		   我们的文件用于下载,并且判断需要写入的字
		   节是否为0，如果为0则更新需要写入的字节 */
		 if(OTAState==0)
		{
			SdCard_Moument(); //挂载文件系统

			OTAFp = SdCard_CreateFp();       //创建OTA文件指针
			OTAFlagFp = SdCard_CreateFp();   //创建OTAFlag的文件指针

			sprintf(filpath, "1:%s.bin", ALi_OTAURLInfo.version);
			SdCard_CreateFile(OTAFp, filpath);    //创建OTA文件
			SdCard_OpenFile(OTAFp, filpath);      //打开OTA文件
			SdCard_OpenFile(OTAFlagFp, "1:OTAFlag.txt"); //打开OTAFlag文件

			SdCard_ReadFile(OTAFlagFp, OTAFlagFpBuf, f_size(OTAFlagFp)); //读取内容
			OTAFlagFpBuf[f_size(OTAFlagFp)] = '\0'; //加结束符保证字符串安全

			/* 读取NeedBytes */
			char* pNeed = strstr((char*)OTAFlagFpBuf, "NeedWBytes=");
			if (pNeed)
				NeedBytes = (uint32_t)atoi(pNeed + strlen("NeedWBytes="));

			/* 读取ActualBytes */
			char* pActual = strstr((char*)OTAFlagFpBuf, "ActualBytes=");
			if (pActual)
				ActualBytes = (uint32_t)atoi(pActual + strlen("ActualBytes="));

			/* 如果NeedBytes不等于OTA包size，说明需更新NeedBytes字段，但保留原版本号 */
			if (NeedBytes != ALi_OTAURLInfo.size)
			{
				NeedBytes = ALi_OTAURLInfo.size;

				/* 提取原始Version字段 */
				char* pVer = strstr((char*)OTAFlagFpBuf, "Version=");
				char* pVerEnd = NULL;
				if (pVer)
				{
					pVer += strlen("Version=");
					pVerEnd = strpbrk(pVer, "\r\n");
					if (pVerEnd && ((pVerEnd - pVer) < sizeof(verBuf)))
						strncpy((char*)verBuf, pVer, pVerEnd - pVer);
					else
						strncpy((char*)verBuf, pVer, sizeof(verBuf) - 1);
				}
				else
				{
					strcpy((char*)verBuf, "unknown");
				}

				/* 构造新OTAFlag内容 */
				memset(OTAFlagFpBuf, 0, sizeof(OTAFlagFpBuf));
				sprintf((char*)OTAFlagFpBuf,
								"OTAFlag=False\r\nVersion=%s\r\nNeedWBytes=%d\r\nActualBytes=%d",
								verBuf,
								NeedBytes,
								ActualBytes);

				SdCard_ClearFile(OTAFlagFp); //清空旧文件
				SdCard_WriteFile(OTAFlagFp, OTAFlagFpBuf, strlen((char*)OTAFlagFpBuf)); //写入新内容
			}

			printf("\r\n NeedBytes=%d ActualBytes=%d", NeedBytes, ActualBytes);

			SdCard_CloseFile(&OTAFlagFp);
			SdCard_CloseFile(&OTAFp);
			
			/* 更新分片号,断点不足256字节的后半部分认为是新分片号 */
			Ali_OTADowNum=ActualBytes/ALi_ShardDowSize;
			
			OTAState = 1;
		}

		/* 分片下载状态 */
    else if(OTAState==1)
		{
			if(OTADErrFlag==1)
			{
				Ali_OTADowNum--;//一旦数据出错那就偏移回原来的分片块号码重新发起请求
				OTADErrFlag=0;
			}
				
			Ali_OTADowOfset=Ali_OTADowNum*ALi_ShardDowSize;
			if(Ali_OTADowOfset>=NeedBytes)
				OTAState=3;//偏移量已经大于等于所需字节了认为完成
			else
			{
				if((NeedBytes-Ali_OTADowOfset)>ALi_ShardDowSize)
					Ali_OTADowSize=ALi_ShardDowSize;//如果不是最后一片剩余长度必然大于宏定义
				else
					Ali_OTADowSize=NeedBytes-Ali_OTADowOfset;//不足宏定义取实际字节数
				
				AliBaBa_PubQS0_DowInfo(ALi_OTAURLInfo.stremid,Ali_OTADowSize,Ali_OTADowOfset);
				Ali_OTADowNum++;//分片号偏移到下一块
				OTAState=2;//处理接收数据状态，处理完成后回来
			}
		}			
		
		/* 处理分片下载状态 */
    else if(OTAState==2)
		{
			uint8_t* ptr=NULL;//接收缓冲区的指针
			if( xQueueReceive(MQTT_ROTADOW,
												&ptr,
												(TickType_t)500) == pdTRUE)//等待500MS超时
			{
         
				/* 创建对应的文件指针准备开始写文件 */
				OTAFp = SdCard_CreateFp();       //创建OTA文件指针
				OTAFlagFp = SdCard_CreateFp();   //创建OTAFlag的文件指针
				
				SdCard_OpenFile(OTAFp, filpath);      //打开OTA文件
				SdCard_OpenFile(OTAFlagFp, "1:OTAFlag.txt"); //打开OTAFlag文件
				
				/* 偏移到实际偏移位置然后从该地方截断文件 */
				SdCard_FileLseek(OTAFp,Ali_OTADowOfset);
				f_truncate(OTAFp);
				
				/* 找到 "message":"success"} 后的内容作为有效载荷 */
				const char *end_flag = "\"message\":\"success\"}";
				uint16_t end_flag_len = strlen(end_flag);
				uint16_t index = 0;
				uint8_t found = 0;

				for (uint16_t i = 0; i <= 512 - end_flag_len; i++)  // 限定范围，防止越界
				{
					if (memcmp(&ptr[i], end_flag, end_flag_len) == 0)
					{
						index = i + end_flag_len;  // 有效载荷起始位置
						found = 1;
						break;
					}
				}

				if (found && (index + Ali_OTADowSize <= 512)) // 保证不会超出缓冲区
				{
					
					/* 先对数据进行CRC16_Modebus校验，校验无误之后再整片写入，拆包加擦写
					   FLASH在A区完成，B区只负责写入并不拆包，每次校验254字节。
					*/
					if( crc16_modbus((const uint8_t*)&ptr[index],Ali_OTADowSize-2) ==
						  (ptr[index+Ali_OTADowSize-2]|(ptr[index+Ali_OTADowSize-1]<<8)) )
					{			
						
						/* 如果写入失败则重新偏移回去然后截断然后关闭 */
						if( SdCard_WriteFile(OTAFp, 
								(const void*)&ptr[index], 
								Ali_OTADowSize) == 0 )
						{
							 /* 从原来的偏移位置截断防止冗余数据 */
							 SdCard_FileLseek(OTAFp,Ali_OTADowOfset);
							 f_truncate(OTAFp);
							 
							/* OTAFLAG文件中的ActualBytes也不需要更新，直接关闭 */
							 SdCard_CloseFile(&OTAFlagFp);
							 SdCard_CloseFile(&OTAFp);
							
							 OTADErrFlag=1;
						}
						else
						{
							/* 写入成功则必须更新OTAFLAG中的ActualBytes为当前的偏移加当前写入字节 */
							memset(OTAFlagFpBuf, 0, sizeof(OTAFlagFpBuf));
							ActualBytes=Ali_OTADowOfset+Ali_OTADowSize;
							sprintf((char*)OTAFlagFpBuf,
											"OTAFlag=False\r\nVersion=%s\r\nNeedWBytes=%d\r\nActualBytes=%d",
											verBuf,
											NeedBytes,
											ActualBytes);

							SdCard_ClearFile(OTAFlagFp); //清空旧文件
							SdCard_WriteFile(OTAFlagFp, OTAFlagFpBuf, strlen((char*)OTAFlagFpBuf)); //写入新内容
							
							SdCard_CloseFile(&OTAFlagFp);
							SdCard_CloseFile(&OTAFp);	
						 }
					
				  }
					else
					{
						OTADErrFlag=1;
					}
				}
				else
				{
					OTADErrFlag=1;
				}
				
				/* 清空缓冲区用于下次使用然后防止野指针 */
				memset(ptr,'\0',512);
				ptr=NULL;
			}
			else
			{
				OTADErrFlag=1;
			}
	
			OTAState=1;//返回状态1，进行重传或者传递下一块
		}	
		
		/* 完成状态 */
    else if(OTAState==3)
		{
			/* 断开阿里云MQTT的连接，更新版本号与标志位和AucBytes然后取消挂载文件系统 */
			Mqtt_DisConnect();//断开连接
			OTAFlagFp=SdCard_CreateFp();   //创建OTAFlag的文件指针
			SdCard_OpenFile(OTAFlagFp, "1:OTAFlag.txt"); //打开OTAFlag文件
			memset(OTAFlagFpBuf, 0, sizeof(OTAFlagFpBuf));
			ActualBytes=ALi_OTAURLInfo.size;
			sprintf((char*)OTAFlagFpBuf,
							"OTAFlag=True\r\nVersion=%s\r\nNeedWBytes=%d\r\nActualBytes=%d",
							ALi_OTAURLInfo.version,
							NeedBytes,
							ActualBytes);
			SdCard_ClearFile(OTAFlagFp); //清空旧文件
			SdCard_WriteFile(OTAFlagFp, OTAFlagFpBuf, strlen((char*)OTAFlagFpBuf)); //写入新内容
			SdCard_CloseFile(&OTAFlagFp);
			SdCard_UnMoument();//取消挂载文件系统
			
			/* B区跳回A区采用软复位而不是函数指针进行跳转 */
			printf("\r\n FlashA_Jump_Start --------------------------- \r\n");
			printf("\r\n FlashA_StackTop = 0x%08X \r\n", *((uint32_t*)FLASHA_START));

			OTA_SystemDeInit();  // ✅ 清理中断/外设/SDIO/DMA/SysTick 等

			*BOOT_JUMP_FLAG_ADDR = BOOT_JUMP_MAGIC;  // ✅ 设置跳转标志（写入 SRAM）
			__DSB();  // ✅ 数据同步屏障，确保写入完成
			__ISB();  // ✅ 指令同步屏障，避免指令乱序

			NVIC_SystemReset();  // ✅ 执行软复位，相当于按复位键
			
			for(;;)//跳转出错防止程序跑飞
			{
				/* 跳转出错则每秒发送一次出错信息 */
				printf("\r\n FlashA_Jump_Error-------------------- \r\n");
				vTaskDelay(1000);
			}
		}	
		
		vTaskDelay(500);
	}
}
