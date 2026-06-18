#include "bootloader.h"

/* bootloader初始化 */
void bootloader_Init(void)
{
	/* 区分是从B区跳回A区还是直接上电复位造成的跳转 */
	uint32_t* flag = BOOT_JUMP_FLAG_ADDR;
	if (*flag == BOOT_JUMP_MAGIC)
	{
		*flag = 0;  // ✅ 清除跳转标志
		usart1_myprintf("\r\n APP----->Bootloader \r\n");
	}
	else
		usart1_myprintf("\r\n Power-on or reset----->Bootloader \r\n");

	/* 使能中断 */
	__enable_irq();
	
	/* 初始化向量表的偏移 */
	NVIC_SetVectorTable(NVIC_VectTab_FLASH,NVIC_FLASHA_OFFSET);
	
	/* 初始化中断分组 */
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
	
	/* 初始化systick时钟 */
	SysTick_Config(168000000/1000);
	
	/* 初始化串口收发和fifo */
	usart1_fifo_init(115200);
	
	/* 初始化外扩的SRAM */
	sram_heap_init();
	
	/* 初始化SD卡的操作指针 */
	SdCardFs_Init();
	
	/* 挂载文件系统 */
	SdCard_Moument();
}

/* bootloader路径选择 */
BootPath_Type bootloader_SwitchPath(void)
{
	  uint8_t ckrbuf[128] = {0};
    FIL* checkfp = SdCard_CreateFp();
    SdCard_OpenFile(checkfp, OTAFLAG_Path);
    SdCard_ReadFile(checkfp, ckrbuf, sizeof(ckrbuf));  // 假设整个文件可以放入该缓冲区
    SdCard_CloseFile(&checkfp);

    char* line = strtok((char*)ckrbuf, "\r\n");  // 按行解析
    while (line != NULL)
    {
        if (strncmp(line, "OTAFlag=", 8) == 0)
        {
            char* value = line + 8; // 指向等号后内容
            if (strcmp(value, "True") == 0)
                return OTA_Happen_EnterOTA;
            else if (strcmp(value, "False") == 0)
                return OTA_DisHappen_EnterIAP;
        }
        line = strtok(NULL, "\r\n");
    }

    return OTA_DisHappen_EnterIAP; // 默认回IAP，防止出错
}
