#ifndef _USART_IAP_H_
#define _USART_IAP_H_

#include "fifo.h"
#include "bsp_iapflash.h"
#include "filesys.h"
#include "crc16.h"
#include "F407FLASH.h"

#define IAP_FilePath   "1:IAPBootloader.bin"

void IAP_PathStateMath(void);


#endif
