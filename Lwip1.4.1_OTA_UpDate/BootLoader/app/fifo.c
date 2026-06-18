#include "fifo.h"

/* 定义我们的循环队列和DMA发送的缓冲区 */
static uint8_t   DMA_WBuffer[MyPrintfMax];
FIFO_Type        cirfifo;

/* 初始化我的串口和循环队列以及收发相关的缓冲区 */
void usart1_fifo_init(uint32_t batue)
{
	cirfifo.rindex=0;
	cirfifo.windex=0;
	cirfifo.compflag=0;
	cirfifo.size=FIFO_RxSize;
	bsp_usart1_init(batue,
									cirfifo.FIFO,
									cirfifo.size,
									DMA_WBuffer,
									0);
}

/* 队列出队操作，数据入队由DMA实现 */
void fifo_Out(FIFO_Type* fifo,uint8_t* data,uint16_t* length)
{
	/* 我们一次性接收的字节不得高于511个字节，因为循环队列固定空一个字节 */
	uint16_t len=(fifo->windex+fifo->size-fifo->rindex)%fifo->size;//计算循环队列实际字节长度
	 if(length!=NULL)//如果需要具体的长度信息
	    *length=len;
	 
	if(data!=NULL)//如果需要队列的具体内容
	{
		if(fifo->windex!=fifo->rindex)
		{
			for(uint16_t i=0;i<len;i++)
			{
				data[i]=fifo->FIFO[fifo->rindex];
				fifo->rindex=(fifo->rindex+1)%fifo->size;
			}
	  }
	}
	else
		  fifo->rindex=(fifo->rindex+len)%fifo->size;//不需要内容直接偏移读指针
}

/* 队列匹配字符串 */
uint8_t* fifo_MatchString(FIFO_Type* fifo, const char* target)
{
    uint16_t len = strlen(target);
    uint16_t available = (fifo->windex + fifo->size - fifo->rindex) % fifo->size;

    if (len == 0 || available < len)
        return NULL;  // 数据不足或非法长度

    for (uint16_t i = 0; i <= available - len; i++) {
        uint8_t matched = 1;
        for (uint16_t j = 0; j < len; j++) {
            uint16_t idx = (fifo->rindex + i + j) % fifo->size;
            if (fifo->FIFO[idx] != (uint8_t)target[j]) {
                matched = 0;
                break;
            }
        }
        if (matched) {
            uint16_t start_idx = (fifo->rindex + i) % fifo->size;
            return &fifo->FIFO[start_idx];
        }
    }

    return NULL;  // 没有找到
}

/* 利用C语言可变参完成发送自己的printf功能,缓冲区最大限制死512字节大小 */
void usart1_myprintf(const char *format, ...)
{
	 va_list args;
	 va_start(args, format);

	// 使用 vsnprintf 写入格式化字符串，最大长度限制为 MyPrintfMax
	int16_t len = vsnprintf((char*)DMA_WBuffer, MyPrintfMax, format, args);
	va_end(args);

	// 越界处理：vsnprintf返回值可能 > MyPrintfMax（表示应写入的长度）
	if (len >= MyPrintfMax) {
			len = MyPrintfMax - 1; // 最大只传输 MyPrintfMax-1 个字符（保留结尾 \0）
	} else if (len < 0) {
			len = 0; // 如果格式化失败，长度为0
	}
	
	DMA2_Stream7->M0AR=(uint32_t)DMA_WBuffer;//设置内存地址
	DMA2_Stream7->NDTR=len;//设置数据项，传输实际长度
	DMA2_Stream7->CR|=(0x01<<0);//启动DMA
	while(DMA2_Stream7->CR&(0x01<<0));//等待传输完毕
}

/* DMA发送完成中断 */
void DMA2_Stream7_IRQHandler(void)
{
	if(DMA2->HISR&(0x01<<27))
	{
		DMA2_Stream7->CR&=~(0x01<<0);//失能DMA
		DMA2->HIFCR|=(0x01<<27);//写1清空全满中断
	}
}

/* 串口的IDLE中断 */
void USART1_IRQHandler(void)
{
	if(USART1->SR&(0x01<<4))
	{
		USART1->SR;
		USART1->DR;
		cirfifo.windex=FIFO_RxSize-DMA2_Stream2->NDTR;//挪动写指针
		cirfifo.compflag=1;//完成标志位置1
	}
}
