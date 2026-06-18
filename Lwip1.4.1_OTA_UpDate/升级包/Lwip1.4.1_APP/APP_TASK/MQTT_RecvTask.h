#ifndef _MQTT_RECVTASK_H_
#define _MQTT_RECVTASK_H_

#include "bsp_debug_usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "lwip/opt.h"
#include "lwip/api.h"         // 提供 netconn 系列函数
#include "lwip/netdb.h"       // 提供 gethostbyname 和 netconn_gethostbyname
#include "lwip/ip_addr.h"     // 提供 ip_addr_t 类型和 ipaddr_ntoa 函数
#include "lwip/err.h"         // 提供 err_t 类型定义
#include "lwip/sockets.h"     // socket API，例如 socket(), connect(), recv(), send() 等
#include "lwip/inet.h"        // 提供 inet_addr(), inet_ntoa() 等函数

#include "AliBaBa.h"
#include "bsp_led.h"

typedef struct{
	uint8_t len;
	uint8_t MQACK[5];//MQTT库中最大长度是5字节
}MQTT_LibType;

void MQTT_RecvTask_Init(void);


#endif
