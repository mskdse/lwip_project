#include "stm32f4xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "bsp_led.h"
#include "bsp_beep.h"
#include "bsp_debug_usart.h"
#include "bsp_phy.h"
#include "bsp_sram.h"
#include "sram_memctrl.h"
#include "netconf.h"
#include "MQTT_SendTask.h"
#include "MQTT_RecvTask.h"
#include "OTA.h"
#include "filesys.h"
#include "F407FLASH.h"


static void start_task(void*arg);//开始任务
#define  START_SIZE     512      //开始任务大小
#define  START_PRO      1        //开始任务优先级

SemaphoreHandle_t MQTT_SRSYN;//用于发送与接收同步的信号量
SemaphoreHandle_t MQTT_ROTASYN;//用于接收与OTA线程同步的信号量
QueueHandle_t     MQTT_RLib;//用于MQTT接收线程和MQTT库的消息传递的消息队列
QueueHandle_t     MQTT_ROTAURL;//用于MQTT接收线程接收URL请求包发送给OTA线程的消息队列
QueueHandle_t     MQTT_ROTADOW;//用于MQTT接收线程接收OTA分片包发送给OTA线程的消息队列

int main(void)
{
	/* 定义一个创建信息返回值，默认为pdPASS */
	BaseType_t xReturn = pdPASS;
	
	/* 使能中断 */
	__enable_irq();
	
	/* 初始化向量表的偏移 */
	NVIC_SetVectorTable(NVIC_VectTab_FLASH,NVIC_FLASHB_OFFSET);
	
	/* 初始化中断分组 */
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
	
	/* 初始化LED */
	LED_Init();
	
	/* 初始化蜂鸣器 */
	Beep_Init();
	
	/* 初始化串口 */
	Debug_USART_Config();
	
	/* 初始化串口底层的_write确保printf线程安全 */
	Init_DebugUsart1PrintfMutex();
	
	/* 初始化PHY介质 */
	bsp_phy_init();
	
	/* 初始化LWIP协议栈 */
	LwIP_Init();
	
	/* 初始化FSMC外设 */
	bsp_sram_init();
	
	/* 初始化FSMC外设管理的SRAM的内存池 */
	sram_heap_init();
	
	/* 初始化文件系统的指针 */
	SdCardFs_Init();
	
	/* 创建开始任务 */
	xReturn=xTaskCreate((TaskFunction_t ) start_task,  /* 任务入口函数 */
											(const char*    ) "start_task",/* 任务名字 */
											(uint16_t       ) START_SIZE,  /* 任务栈大小 */
											(void *         ) NULL,        /* 任务入口函数参数 */
											(UBaseType_t    ) START_PRO,   /* 任务的优先级 */
											(TaskHandle_t * ) NULL         /* 任务控制块指针，开始任务不需要 */ 
						         );
											
	/* 启动任务调度 */           
  if(pdPASS == xReturn)
    vTaskStartScheduler();   /* 启动任务，开启调度 */
  else
		printf("\r\n StartTaskCreateError");
	
	/* 出错必须卡死 */
	for(;;)
	{
	}
}

/* 开始任务用于创建任务 */
static void start_task(void*arg)
{
	taskENTER_CRITICAL();//进入临界区
	
	MQTT_SRSYN=xSemaphoreCreateBinary();//创建一个用于线程同步的二值信号量
	if(MQTT_SRSYN==NULL)
		printf("\r\nMQTT_SRSYNCreateError");
	
	MQTT_RLib=xQueueCreate(1,sizeof(MQTT_LibType));//创建一个用于MQTT接收和MQTT库的消息队列
	if(MQTT_RLib==NULL)
		printf("\r\nMQTT_LibTypeCreateError");
	
	MQTT_ROTAURL=xQueueCreate(2,sizeof(Ali_OTAinfo));//创建一个用于MQTT接收OTAURL和OTA线程的消息队列
	if(MQTT_ROTAURL==NULL)
		printf("\r\nMQTT_ROTAURLCreateError");
	
	MQTT_ROTASYN=xSemaphoreCreateBinary();//创建一个用于接收与OTA线程同步的信号量
	if(MQTT_ROTASYN==NULL)
		printf("\r\nMQTT_ROTASYNCreateError");
	
	MQTT_ROTADOW=xQueueCreate(1,sizeof(uint8_t*));//创建一个用于MQTT接收OTA分片包和OTA线程的消息队列
	if(MQTT_ROTADOW==NULL)
		printf("\r\nMQTT_ROTADOWCreateError");
	
	MQTT_SendTask_Init();//初始化MQTT发送任务
	
	MQTT_RecvTask_Init();//初始化MQTT接收任务
	
	OTA_Init();//初始化OTA任务
	
	vTaskDelete(NULL);//删除自己，空闲任务时候删除
	
	taskEXIT_CRITICAL();//退出临界区
}
