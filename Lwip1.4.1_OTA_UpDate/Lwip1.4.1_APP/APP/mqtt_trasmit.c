#include "mqtt_trasmit.h"
#include "MQTT_RecvTask.h"

extern volatile int ALi_Socket;//外部链接的套接字
extern QueueHandle_t     MQTT_RLib;//用于MQTT接收线程和MQTT库的消息传递的消息队列
static MQTT_LibType      MQTT_RLibMsg;//消息队列的实际内容

void Mqtt_SendData(const void *data, size_t size)
{
	write(ALi_Socket,data,size);
}

void Mqtt_RecvData(void *mem, size_t len)
{
	xQueueReceive(MQTT_RLib,&MQTT_RLibMsg,portMAX_DELAY);
	len=MQTT_RLibMsg.len;
	memcpy(mem,MQTT_RLibMsg.MQACK,len);
}
