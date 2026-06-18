#ifndef _FIFO_H_
#define _FIFO_H_

#include "bsp_usart1.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* DMA发送缓冲区大小 */
#define MyPrintfMax    1024

/* 循环队列相关信息 */
#define  FIFO_RxSize    512
typedef struct{
	uint16_t size;
 __IO uint16_t windex;
 __IO uint16_t rindex;
 __IO uint8_t  compflag;//数据完成标志位
	uint8_t FIFO[FIFO_RxSize];
}FIFO_Type;

void usart1_fifo_init(uint32_t batue);
void usart1_myprintf(const char *format, ...);
uint8_t* fifo_MatchString(FIFO_Type* fifo, const char* target);
void fifo_Out(FIFO_Type* fifo,uint8_t* data,uint16_t* length);
extern FIFO_Type  cirfifo;//循环队列

#endif
