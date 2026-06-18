#ifndef _SRAM_MEMCTRL_H_
#define _SRAM_MEMCTRL_H_

#include "bsp_sram.h"
#include "bsp_debug_usart.h"

/* 内存管理ChatGPT4o写的 */
#define SRAM_HEAP_START  ((uint32_t)(SRAM_ADDR_START))
#define SRAM_HEAP_END    ((uint32_t)(SRAM_ADDR_STOP))
#define SRAM_HEAP_SIZE   (SRAM_HEAP_END - SRAM_HEAP_START + 1)

typedef struct mem_block {
    uint32_t size;              // 当前块的大小（不含头部）
    struct mem_block *next;     // 下一空闲块
} mem_block_t;

void sram_heap_init(void);
void *sram_malloc(uint32_t size);
void sram_free(void *ptr);
void sram_heap_dump(void);


#endif
