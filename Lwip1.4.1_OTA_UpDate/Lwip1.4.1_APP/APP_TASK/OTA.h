#ifndef _OTA_H_
#define _OTA_H_

#include "bsp_debug_usart.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"
#include "AliBaBa.h"
#include <errno.h>
#include "lwip/err.h"         // 提供 err_t 类型定义
#include "F407FLASH.h"
#include "crc16_Modebus.h"
#include "stm32f4x7_eth.h"

void OTA_Init(void);

#endif
