#include "sd_ota.h"

static void OTA_SystemDeInit(void)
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

#define  CRC_DownSize      256  //CRC分片包每个256字节
#define  ACtual_DownSize  (CRC_DownSize-2) //有效载荷254个字节
static uint8_t Ali_TBuf[CRC_DownSize];//操作的BUF
static char Ali_VerName[30];//版本号指针数组

void OTA_PathStateMath(void)
{
	/* 读取OTAFLAG文件中的版本号，然后将OTAFLAG中的FLAG归位 */
	FIL* otaflagfp=SdCard_CreateFp();
	SdCard_OpenFile(otaflagfp,"1:OTAFlag.txt");//打开FLAG文件
	memset(Ali_TBuf,'\0',sizeof(Ali_TBuf));
	SdCard_ReadFile(otaflagfp,Ali_TBuf,f_size(otaflagfp));
	
	//提取OTAFLAG中的版本号记录在字符数组Ali_VerName
	for (uint16_t i = 0; i < sizeof(Ali_TBuf) - 8; i++)
	{
		if (Ali_TBuf[i] == 'V' && Ali_TBuf[i+1] == 'e' && Ali_TBuf[i+2] == 'r' &&
				Ali_TBuf[i+3] == 's' && Ali_TBuf[i+4] == 'i' && Ali_TBuf[i+5] == 'o' &&
				Ali_TBuf[i+6] == 'n' && Ali_TBuf[i+7] == '=')
		{
			uint16_t j = 0;
			uint16_t k = i + 8; // version 起始位置
			while (k < sizeof(Ali_TBuf) && j < sizeof(Ali_VerName) - 1)
			{
					if (Ali_TBuf[k] == '\r' || Ali_TBuf[k] == '\n' || Ali_TBuf[k] == '\0')
							break;

					Ali_VerName[j++] = Ali_TBuf[k++];
			}
			Ali_VerName[j] = '\0'; // 补齐结尾
			break;
		}
	}
	
	/* 归位FLAG关闭对应的FALG文件 */
	memset(Ali_TBuf,'\0',sizeof(Ali_TBuf));
	sprintf((char*)Ali_TBuf,
								 "OTAFlag=False\r\nVersion=%s\r\nNeedWBytes=%d\r\nActualBytes=%d",
								 Ali_VerName,
								 0,
								 0);
	SdCard_ClearFile(otaflagfp);//先清空文件
	SdCard_WriteFile(otaflagfp,Ali_TBuf,strlen((char*)Ali_TBuf));//重新写入到这个文件
	SdCard_CloseFile(&otaflagfp);//关闭FLAG文件
	
	/* 接下来打开对应的版本号文件开始更新FLASH */
	FIL* otabinfp=SdCard_CreateFp();//创建操作bin文件的指针
	memset(Ali_TBuf,'\0',sizeof(Ali_TBuf));
	sprintf((char*)Ali_TBuf,"1:%s.bin",Ali_VerName);
	SdCard_OpenFile(otabinfp,(char*)Ali_TBuf);//打开对应的bin文件
	memset(Ali_TBuf,'\0',sizeof(Ali_TBuf));
	
	/* 擦除扇区 */
	bsp_iapfalsh_Erase(FLASHB_STARTSETOR,(FLASHB_STOPSETOR-FLASHB_STARTSETOR+1));
	
	/* 分片写入，每次读取256字节但是写入254字节，因为后两位是CRC校验位，我们不写 */
	uint32_t flashbstart=FLASHB_START;
	while(SdCard_ReadFile(otabinfp,Ali_TBuf,CRC_DownSize)!=0)//写入操作
	{
		bsp_iapflash_WriteByte(flashbstart,Ali_TBuf,ACtual_DownSize);
		flashbstart+=ACtual_DownSize;
		memset(Ali_TBuf,'\0',sizeof(Ali_TBuf));				
	}
	
	SdCard_CloseFile(&otabinfp);//关闭bin文件
	SdCard_UnMoument();//取消挂载文件系统
	
	/* 跳转操作 */
	usart1_myprintf("\r\nFlashBJump-------\r\n");
	usart1_myprintf("\r\nFlashBStackTop=0x%x\r\n",*((uint32_t*)FLASHB_START));
	OTA_SystemDeInit();//复位全部外设
	__set_MSP(*((uint32_t*)FLASHB_START));
	((FlashJump_Tpye)(*((uint32_t*)(FLASHB_START+4))))();
	for(;;)
	{
	}
}
