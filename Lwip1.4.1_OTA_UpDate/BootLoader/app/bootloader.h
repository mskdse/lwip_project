#ifndef _BOOTLOADER_H_
#define _BOOTLOADER_H_

#include "F407FLASH.h"
#include "fifo.h"
#include "memctrl.h"
#include "filesys.h"

/* OTAFlag文件名及其文件内容标志位 */
#define OTAFLAG_Path       "1:OTAFlag.txt"
#define OTAFLAG_Happen     "OTAFlag=True"
#define OTAFLAG_DisHappen  "OTAFlag=False"

typedef enum{
	OTA_Happen_EnterOTA=0,//发生OTA进入OTA
	OTA_DisHappen_EnterIAP//没发生OTA进入IAP
}BootPath_Type;//路径枚举

void bootloader_Init(void);
BootPath_Type bootloader_SwitchPath(void);

#endif
