#include "memctrl.h"

/* 以下是内存管理 */
static mem_block_t *free_list = NULL;

void sram_heap_init(void) {
	  bsp_sram_init();
    free_list = (mem_block_t *)SRAM_HEAP_START;
    free_list->size = SRAM_HEAP_SIZE - sizeof(mem_block_t);
    free_list->next = NULL;
}

void *sram_malloc(uint32_t size) {
    if (size == 0 || size > SRAM_HEAP_SIZE - sizeof(mem_block_t)) return NULL;

    // 8字节对齐
    size = (size + 7) & ~7;

    mem_block_t *prev = NULL;
    mem_block_t *curr = free_list;

    while (curr) {
        if (curr->size >= size) {
            // 如果剩余空间足够分出一个新的块，才切割
            if (curr->size >= size + sizeof(mem_block_t) + 8) {
                mem_block_t *new_block = (mem_block_t *)((uint8_t *)curr + sizeof(mem_block_t) + size);
                new_block->size = curr->size - size - sizeof(mem_block_t);
                new_block->next = curr->next;

                curr->size = size;

                if (prev) prev->next = new_block;
                else free_list = new_block;
            } else {
                // 否则直接分配整块
                if (prev) prev->next = curr->next;
                else free_list = curr->next;
            }

            return (void *)((uint8_t *)curr + sizeof(mem_block_t));
        }

        prev = curr;
        curr = curr->next;
    }

    return NULL; // 没有足够空间
}

void sram_free(void *ptr) {
    if (!ptr) return;

    mem_block_t *block = (mem_block_t *)((uint8_t *)ptr - sizeof(mem_block_t));
    mem_block_t *curr = free_list;
    mem_block_t *prev = NULL;

    // 空链表或插入到头部
    while (curr && curr < block) {
        prev = curr;
        curr = curr->next;
    }

    // 插入
    block->next = curr;
    if (prev) prev->next = block;
    else free_list = block;

    // 合并相邻的前一个
    if (prev && ((uint8_t *)prev + sizeof(mem_block_t) + prev->size == (uint8_t *)block)) {
        prev->size += sizeof(mem_block_t) + block->size;
        prev->next = block->next;
        block = prev;
    }

    // 合并相邻的后一个
    if (curr && ((uint8_t *)block + sizeof(mem_block_t) + block->size == (uint8_t *)curr)) {
        block->size += sizeof(mem_block_t) + curr->size;
        block->next = curr->next;
    }
}

void sram_heap_dump(void) {
    mem_block_t *curr = free_list;
    uint32_t total_free = 0;
    int block_count = 0;

    usart1_myprintf("\r\n===== FSMC SRAM Heap Dump =====\r\n");
    while (curr) {
    usart1_myprintf("\r\nBlock %d: Addr=0x%08X  Size=%6lu bytes\r\n", block_count,
               (uint32_t)curr, curr->size);
        total_free += curr->size;
        curr = curr->next;
        block_count++;
    }
    usart1_myprintf("\r\nTotal Free Space: %lu bytes\r\n", total_free);
    usart1_myprintf("\r\nFree Blocks     : %d\r\n", block_count);
    usart1_myprintf("\r\n================================\r\n");
}
