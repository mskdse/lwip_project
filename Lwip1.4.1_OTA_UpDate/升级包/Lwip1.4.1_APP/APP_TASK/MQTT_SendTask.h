#ifndef _MQTT_SENDTASK_H_
#define _MQTT_SENDTASK_H_

#include "bsp_debug_usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "AliBaBa.h"
#include <errno.h>
#include "lwip/err.h"         // 提供 err_t 类型定义
#include "bsp_beep.h"


void MQTT_SendTask_Init(void);


#endif
