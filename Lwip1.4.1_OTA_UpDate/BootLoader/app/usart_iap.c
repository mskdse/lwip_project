#include "usart_iap.h"

static volatile uint8_t IAP_State=0;
static volatile uint8_t IAP_SendCFlag=0;//Xmodem协议每3s钟发一个字符C
static uint8_t  IAP_WRBuf[256];//读写缓冲区，用于写入或者读取SD的程序的媒介
volatile uint32_t IAP_DelayMs=0;
volatile uint32_t IAP_WaitTime=0;

static void IAP_DelayFcn(uint32_t xms)
{
	IAP_DelayMs=xms;
	while(IAP_DelayMs!=0);
}	

static void IAP_SystemDeInit(void)
{
	__disable_irq();  // 先关中断

    RCC_DeInit();//时钟系统

    // GPIO
    GPIO_DeInit(GPIOA); 
	  GPIO_DeInit(GPIOB); 
	  GPIO_DeInit(GPIOC); 
	  GPIO_DeInit(GPIOD);
    GPIO_DeInit(GPIOE); 
	  GPIO_DeInit(GPIOF); 
	  GPIO_DeInit(GPIOG); 
	  GPIO_DeInit(GPIOH);
    GPIO_DeInit(GPIOI); 
	  GPIO_DeInit(GPIOJ); 
	  GPIO_DeInit(GPIOK);

    // 外设
    USART_DeInit(USART1);
    SDIO_DeInit();
    FSMC_NORSRAMDeInit(FSMC_Bank1_NORSRAM4);

    // DMA
    DMA_DeInit(DMA1_Stream0); 
		DMA_DeInit(DMA1_Stream1); 
		DMA_DeInit(DMA1_Stream2);
    DMA_DeInit(DMA1_Stream3); 
		DMA_DeInit(DMA1_Stream4); 
		DMA_DeInit(DMA1_Stream5);
    DMA_DeInit(DMA1_Stream6); 
		DMA_DeInit(DMA1_Stream7);
    DMA_DeInit(DMA2_Stream0); 
		DMA_DeInit(DMA2_Stream1); 
		DMA_DeInit(DMA2_Stream2);
    DMA_DeInit(DMA2_Stream3); 
		DMA_DeInit(DMA2_Stream4); 
		DMA_DeInit(DMA2_Stream5);
    DMA_DeInit(DMA2_Stream6); 
		DMA_DeInit(DMA2_Stream7);

    // 清除 SysTick
    SysTick->CTRL = 0;
    SysTick->LOAD = 0;
    SysTick->VAL  = 0;

    // 关闭中断、清挂起
    for(uint8_t i = 0; i < 8; i++) {
        NVIC->ICER[i] = 0xFFFFFFFF;
        NVIC->ICPR[i] = 0xFFFFFFFF;
    }

    // 重定向中断向量表到APP
    SCB->VTOR = NVIC_VectTab_FLASH | (NVIC_FLASHB_OFFSET & (uint32_t)0x1FFFFF80);
}

void IAP_PathStateMath(void)
{
	FIL* iapfp=SdCard_CreateFp();//创建一个文件指针
	uint32_t iapbfilelen;//计算初始文件长度
	/* 初始状态，挂载SD卡检查IAP文件是否存在 */
	if(IAP_State==0)
	{
		if(SdCard_CheckFile(IAP_FilePath))//检查一下有没有串口IAP的文件
		{
			usart1_myprintf("\r\nNoIAPBootfile,Wait......");//没有该文件说明是第一次需要传输必须死等
			SdCard_CreateFile(iapfp,IAP_FilePath);//没有该文件必须创建
			SdCard_OpenFile(iapfp,IAP_FilePath);//创建后打开
			IAP_State=1;
		}
		else
		{
			usart1_myprintf("\r\nIAPBootfileFind,WaitIAPEvent-5S");//有该文件则等5s钟看是不是有IAP更新
			SdCard_OpenFile(iapfp,IAP_FilePath);//直接打开
			iapbfilelen=f_size(iapfp);//得到文件初始长度
			IAP_WaitTime=0;//等待值归0
		  IAP_State=2;
		}
	}
 	for(;;)
	{
		/* 3S发一次直到开始通信将FLAG置位不再发送FLAG */
		if(IAP_SendCFlag==0)
		{
			usart1_myprintf("C");
			IAP_DelayFcn(3000);//这里就不用定时器了
		}
		
		/* 该状态下死等，接收完全部的IAP数据包 */
		if(IAP_State==1)
		{
			if(cirfifo.compflag==1)//有接收数据
			{
				/* 如果接收到1帧完整数据并且开头是SOH=0x01 */
				if( (((cirfifo.windex+cirfifo.size-cirfifo.rindex)%cirfifo.size)==(128+5))
					  && (cirfifo.FIFO[cirfifo.rindex]==0x01) )
				{
					IAP_SendCFlag=1;//接收到了第一帧数据，不需要再发C了。
					if( (xmodem_crc16(&cirfifo.FIFO[(cirfifo.rindex+3)%cirfifo.size],128))==
					    ((cirfifo.FIFO[(cirfifo.rindex+131)%cirfifo.size]<<8)|
					      cirfifo.FIFO[(cirfifo.rindex+132)%cirfifo.size]) )//CRC校验成功
					{
						fifo_Out(&cirfifo,IAP_WRBuf,NULL);//出队
						/* 我们千万要把调试相关的注释掉，否则与传输的不一致会错误，因为我们
               用的同一个串口调试与协议收发和SD卡读写。
						*/
						f_write(iapfp,(IAP_WRBuf+3),128,NULL);//提取载荷写入到文件当中,文件指针会自动偏移
						memset(IAP_WRBuf,'\0',sizeof(IAP_WRBuf));
					  usart1_myprintf("\x06");//应答
					}
					else
					{
						fifo_Out(&cirfifo,NULL,NULL);//直接出队，啥数据也不要
					  usart1_myprintf("\x15");//非应答
					}
				}
				
				/* 如果只接收到一个停止符号EOT=0x04 */
				if( (((cirfifo.windex+cirfifo.size-cirfifo.rindex)%cirfifo.size)==1)
					  && (cirfifo.FIFO[cirfifo.rindex]==0x04) )
				  {
						fifo_Out(&cirfifo,NULL,NULL);//直接出队，啥数据也不要
					  usart1_myprintf("\x06");//应答
						SdCard_FileLseek(iapfp,0);//将文件指针偏移到开头准备读取然后写入FLASH
						IAP_State=3;//进入状态3准备读取文件信息并且写入到FLASH中并且跳转
					}
			 					
				cirfifo.compflag=0;
			}
		}
		
		/* 该状态下等5s钟看一下是否有接收到串口数据包，如果
		   接收到则跳转到接收处理函数，否则直接跳转
		*/
		else if(IAP_State==2)
		{
			if(IAP_WaitTime<=5000 && cirfifo.compflag==1)//5s内收到
			{
				IAP_State=5;
			}
			else if(IAP_WaitTime>5000)//超过5s没收到
			{
				IAP_State=4;//进入直接跳转状态
			}
		}
		
		/* 该状态下把读取到SD卡中的数据包并且擦除写入到FLASH中最后跳转 */
		else if(IAP_State==3)
		{
			uint16_t SdRecvlen;
			uint32_t flashbstart=FLASHB_START;
			bsp_iapfalsh_Erase(FLASHB_STARTSETOR,
			                   (FLASHB_STOPSETOR-FLASHB_STARTSETOR+1));//擦除扇区
			usart1_myprintf("\r\nFlashErase-------");		
			while((SdRecvlen=SdCard_ReadFile(iapfp,IAP_WRBuf,sizeof(IAP_WRBuf)))!=0)
			{
				bsp_iapflash_WriteByte(flashbstart,IAP_WRBuf,SdRecvlen);
				flashbstart+=SdRecvlen;
        memset(IAP_WRBuf,'\0',sizeof(IAP_WRBuf));				
			}
			usart1_myprintf("\r\nFlashWrite-------");
			SdCard_CloseFile(&iapfp);//关闭文件
			SdCard_UnMoument();//取消挂载文件系统
			IAP_State=0;
			
			/* 接下来就是设置MSP和PC跳转的过程 */
			usart1_myprintf("\r\nFlashBJump-------\r\n");
			usart1_myprintf("\r\nFlashBStackTop=0x%x\r\n",*((uint32_t*)FLASHB_START));
			IAP_SystemDeInit();//复位全部外设
			__set_MSP(*((uint32_t*)FLASHB_START));
			((FlashJump_Tpye)(*((uint32_t*)(FLASHB_START+4))))();
       for(;;)//防止跑飞
			{
				usart1_myprintf("\r\nFlashBJump_Error-----------\r\n");
				IAP_DelayFcn(1000);
			}	
		}
		
		/* 直接跳转FLASH状态 */
		else if(IAP_State==4)
		{
			SdCard_CloseFile(&iapfp);//关闭文件
			SdCard_UnMoument();//取消挂载文件系统
			IAP_State=0;
			/* 接下来就是设置MSP和PC跳转的过程 */
			usart1_myprintf("\r\nFlashBJump-------\r\n");
			usart1_myprintf("\r\nFlashBStackTop=0x%x\r\n",*((uint32_t*)FLASHB_START));
			IAP_SystemDeInit();//复位全部外设
			__set_MSP(*((uint32_t*)FLASHB_START));
			((FlashJump_Tpye)(*((uint32_t*)(FLASHB_START+4))))();
			 for(;;)//防止跑飞
			{
				usart1_myprintf("\r\nFlashBJump_Error-----------\r\n");
				IAP_DelayFcn(1000);
			}	
		}
		
		/* 该状态接收完全部的数据包并且
		   计算长度那么就能对比两次接收
       的量是否一致，也就是文件是否一致
		*/
		else if(IAP_State==5)
		{
			static uint32_t reallen=0;//统计写入文件的长度值
			uint32_t tmplen=0;//每次实际写入文件的长度值
			
			if(cirfifo.compflag==1)//有接收数据
			{
				/* 如果接收到1帧完整数据并且开头是SOH=0x01 */
				if( (((cirfifo.windex+cirfifo.size-cirfifo.rindex)%cirfifo.size)==(128+5))
					  && (cirfifo.FIFO[cirfifo.rindex]==0x01) )
				{
					IAP_SendCFlag=1;//接收到了第一帧数据，不需要再发C了。
					if( (xmodem_crc16(&cirfifo.FIFO[(cirfifo.rindex+3)%cirfifo.size],128))==
					    ((cirfifo.FIFO[(cirfifo.rindex+131)%cirfifo.size]<<8)|
					      cirfifo.FIFO[(cirfifo.rindex+132)%cirfifo.size]) )//CRC校验成功
					{
						fifo_Out(&cirfifo,IAP_WRBuf,NULL);//出队
						/* 我们千万要把调试相关的注释掉，否则与传输的不一致会错误，因为我们
               用的同一个串口调试与协议收发和SD卡读写。
						*/
						f_write(iapfp,(IAP_WRBuf+3),128,&tmplen);//提取载荷写入到文件当中,文件指针会自动偏移
						reallen+=tmplen;//每次写完计算实际长度
						memset(IAP_WRBuf,'\0',sizeof(IAP_WRBuf));
					  usart1_myprintf("\x06");//应答
					}
					else
					{
						fifo_Out(&cirfifo,NULL,NULL);//直接出队，啥数据也不要
					  usart1_myprintf("\x15");//非应答
					}
				}
				
				/* 如果只接收到一个停止符号EOT=0x04 */
				if( (((cirfifo.windex+cirfifo.size-cirfifo.rindex)%cirfifo.size)==1)
					  && (cirfifo.FIFO[cirfifo.rindex]==0x04) )
				  {
						fifo_Out(&cirfifo,NULL,NULL);//直接出队，啥数据也不要
					  usart1_myprintf("\x06");//应答
						
						/* 
						  此时接收结束判断两个长度的大小是否一致，不过这种做法
						  非常粗糙因为假如两个文件内容不一样长度一样那就寄了。
						*/
						if(reallen==iapbfilelen)
						{
							IAP_State=4;//两次文件一致进入跳转态
						}
						else
						{
							/* 如果不一致则将文件拦腰截断在接收的实际值处
							   使得此时的文件是新的文件
							*/
							SdCard_FileLseek(iapfp,reallen);//先偏移
							f_truncate(iapfp);//截断
							SdCard_FileLseek(iapfp,0);//将文件指针偏移到开头准备读取然后写入FLASH
						  IAP_State=3;//进入状态3准备读取文件信息并且写入到FLASH中并且跳转
						}
					}
			 					
				cirfifo.compflag=0;
			}
		}
	}
}
