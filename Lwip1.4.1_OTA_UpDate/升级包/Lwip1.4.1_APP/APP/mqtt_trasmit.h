#ifndef _MQTT_TRASMIT_H_
#define _MQTT_TRASMIT_H_

#include "lwip/sockets.h"     // socket API，例如 socket(), connect(), recv(), send() 等
#include "lwip/inet.h"        // 提供 inet_addr(), inet_ntoa() 等函数


void Mqtt_SendData(const void *data, size_t size);
void Mqtt_RecvData(void *mem, size_t len);

#endif
