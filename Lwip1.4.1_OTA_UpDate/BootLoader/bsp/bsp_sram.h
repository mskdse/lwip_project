#ifndef _BSP_SRAM_H_
#define _BSP_SRAM_H_

#include "stm32f4xx.h"

//BANK4总共64MB，但是我们的SRAM只有1MB，所以last地址等于start地址加1MB然后减1；
#define SRAM_ADDR_START  ((uint32_t)(0x6C000000))
#define SRAM_ADDR_STOP   ((uint32_t)(0x6C0FFFFF))

void bsp_sram_init(void);


#endif
