#include "bsp_iapflash.h"

static const uint16_t flash_sector_table[] = {
    FLASH_Sector_0, FLASH_Sector_1, FLASH_Sector_2, FLASH_Sector_3,
    FLASH_Sector_4, FLASH_Sector_5, FLASH_Sector_6, FLASH_Sector_7,
    FLASH_Sector_8, FLASH_Sector_9, FLASH_Sector_10, FLASH_Sector_11,
    FLASH_Sector_12, FLASH_Sector_13, FLASH_Sector_14, FLASH_Sector_15,
    FLASH_Sector_16, FLASH_Sector_17, FLASH_Sector_18, FLASH_Sector_19,
    FLASH_Sector_20, FLASH_Sector_21, FLASH_Sector_22, FLASH_Sector_23
};

/* 从起始扇区开始擦除多少个扇区 */
void bsp_iapfalsh_Erase(uint8_t statsetornum,uint8_t numofsetor)
{
	__disable_irq();
  FLASH_Unlock(); // 解锁
	for(uint8_t i = statsetornum; i < statsetornum + numofsetor; i++)
	{
		FLASH_ClearFlag(FLASH_FLAG_EOP     |
										FLASH_FLAG_OPERR   |
										FLASH_FLAG_WRPERR  |
										FLASH_FLAG_PGAERR  |
										FLASH_FLAG_PGPERR  |
										FLASH_FLAG_PGSERR); // ★ 清除所有错误

		FLASH_Status status = FLASH_WaitForLastOperation();
		if (status != FLASH_COMPLETE)
		{
				usart1_myprintf("\r\nWaitError=%d\r\n", status);
				break;
		}

		status = FLASH_EraseSector(flash_sector_table[i], VoltageRange_3);
		usart1_myprintf("\r\nErase sector %d, result = %d\r\n", i, status);

		if (status != FLASH_COMPLETE)
		{
				break; // 停止擦除后续扇区，避免进入死循环
		}
	}
	FLASH_Lock(); // 加锁
	__enable_irq();
}

/* 写入操作,每次操作的位数都是8位 */
void bsp_iapflash_WriteByte(uint32_t startaddr,
														uint8_t* Data,
														uint32_t Size)
{
	 __disable_irq();
    FLASH_Unlock(); // 解锁

    FLASH_Status status = FLASH_COMPLETE;
    uint32_t waddr = startaddr;

    for (uint32_t i = 0; i < Size; i++)
    {
			// 清除所有可能的错误标志
			FLASH_ClearFlag(FLASH_FLAG_EOP     |
											FLASH_FLAG_OPERR   |
											FLASH_FLAG_WRPERR  |
											FLASH_FLAG_PGAERR  |
											FLASH_FLAG_PGPERR  |
											FLASH_FLAG_PGSERR);

			status = FLASH_WaitForLastOperation();
			if(status != FLASH_COMPLETE)
			{
				usart1_myprintf("\r\nFlash wait error at addr 0x%08X, code=%d\r\n", waddr, status);
				break;
			}

			status = FLASH_ProgramByte(waddr, Data[i]);
			if(status != FLASH_COMPLETE)
			{
				usart1_myprintf("\r\nFlash write error at addr 0x%08X, code=%d\r\n", waddr, status);
				break;
			}

			waddr++;
    }

    FLASH_Lock(); // 加锁
    __enable_irq();
}
