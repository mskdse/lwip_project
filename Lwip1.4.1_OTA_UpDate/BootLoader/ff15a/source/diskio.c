/*-----------------------------------------------------------------------*/
/* Low level disk I/O module SKELETON for FatFs     (C)ChaN, 2019        */
/*-----------------------------------------------------------------------*/
/* If a working storage control module is available, it should be        */
/* attached to the FatFs via a glue function rather than modifying it.   */
/* This is an example of glue functions to attach various exsisting      */
/* storage control modules to the FatFs module with a defined API.       */
/*-----------------------------------------------------------------------*/

#include "ff.h"			/* Obtains integer types */
#include "diskio.h"		/* Declarations of disk functions */
#include "sdio_test.h"


#define DEV_NorFlash		0	
#define DEV_SDCard		  1

/*-----------------------------------------------------------------------*/
/* Get Drive Status                                                      */
/*-----------------------------------------------------------------------*/

DSTATUS disk_status (
	BYTE pdrv		/* Physical drive nmuber to identify the drive */
)
{
	DSTATUS stat=STA_NOINIT;
  //NFID_Type FID;
	
	switch (pdrv) {
		
//	case DEV_NorFlash :

//		bsp_norflash_GID(&FID);
//	  if(FID.MID==0xef && FID.ID==0x17)
//		{
//			stat&=~STA_NOINIT;
//			printf("\nNorFlash状态正确");
//		}
//		return stat;
		
	case DEV_SDCard :		
		
	stat&=~STA_NOINIT;
	usart1_myprintf("\r\nSDCard-StateOK\r\n");
	
	return stat;

	}
	return STA_NOINIT;
}



/*-----------------------------------------------------------------------*/
/* Inidialize a Drive                                                    */
/*-----------------------------------------------------------------------*/

DSTATUS disk_initialize (
	BYTE pdrv				/* Physical drive nmuber to identify the drive */
)
{
	DSTATUS stat;

	switch (pdrv) {
		
//	case DEV_NorFlash :
//		
//	  bsp_norflash_init();
//	  stat=disk_status(DEV_NorFlash);
//    if(!(stat&STA_NOINIT))
//	   printf("\nNorFlash初始化成功");  
//		
//		return stat;
  
		case DEV_SDCard :		
		
    SDCard_Init();		
		stat=disk_status(DEV_SDCard);
		
		return stat;
	
	}
	return STA_NOINIT;
}



/*-----------------------------------------------------------------------*/
/* Read Sector(s)                                                        */
/*-----------------------------------------------------------------------*/

DRESULT disk_read (
	BYTE pdrv,		/* Physical drive nmuber to identify the drive */
	BYTE *buff,		/* Data buffer to store read data */
	LBA_t sector,	/* Start sector in LBA */
	UINT count		/* Number of sectors to read */
)
{
	DRESULT res;
	
	switch (pdrv) {
		
//	case DEV_NorFlash :
//		
//	  bsp_norflash_ReadData((uint32_t)(sector*W25Q_Sector_SIZE),
//																							 (uint8_t*)buff,
//													  (uint32_t)count*W25Q_Sector_SIZE);
//    res=RES_OK;  
//	
//		return res;
	
	case DEV_SDCard :		
		
	  SD_ReadMultiBlocks(buff,sector*BLOCK_SIZE,BLOCK_SIZE,count);
    /* Check if the Transfer is finished */
    SD_WaitReadOperation();
    /* Wait until end of DMA transfer */
    while(SD_GetStatus() != SD_TRANSFER_OK);
	  
		res=RES_OK;
	
		return res;
	
	}

	return RES_PARERR;
}



/*-----------------------------------------------------------------------*/
/* Write Sector(s)                                                       */
/*-----------------------------------------------------------------------*/

#if FF_FS_READONLY == 0

DRESULT disk_write (
	BYTE pdrv,			/* Physical drive nmuber to identify the drive */
	const BYTE *buff,	/* Data to be written */
	LBA_t sector,		/* Start sector in LBA */
	UINT count			/* Number of sectors to write */
)
{
	DRESULT res;
//  uint16_t i;
	
	switch (pdrv) {
		
//	case DEV_NorFlash :
//    
//	  for(i=0;i<count;i++)
//	 {
//	  bsp_norflash_SectorErase((sector+i)*W25Q_Sector_SIZE);
//	 }
//	  bsp_norflash_WriteData((uint32_t)(sector*W25Q_Sector_SIZE),
//																							  (uint8_t*)buff,
//													   (uint32_t)count*W25Q_Sector_SIZE);
//    res=RES_OK;
//	  
//		return res;
   
	 case DEV_SDCard :		
		
	  SD_WriteMultiBlocks((uint8_t*)buff,sector*BLOCK_SIZE,BLOCK_SIZE,count);
    /* Check if the Transfer is finished */
    SD_WaitWriteOperation();
    while(SD_GetStatus() != SD_TRANSFER_OK);
	  
		res=RES_OK;
	
		return res;
	 
	}

	return RES_PARERR;
}

#endif


/*-----------------------------------------------------------------------*/
/* Miscellaneous Functions                                               */
/*-----------------------------------------------------------------------*/

DRESULT disk_ioctl (
	BYTE pdrv,		/* Physical drive nmuber (0..) */
	BYTE cmd,		/* Control code */
	void *buff		/* Buffer to send/receive control data */
)
{
	DRESULT res;
  SD_CardInfo SDCard_Infor;
	
	switch (pdrv) {
		
//	case DEV_NorFlash :
//     
//	  switch(cmd)
//		{
//			case CTRL_SYNC:
//				res=RES_OK;
//				break;
//			
//			case GET_SECTOR_COUNT:
//				*((LBA_t*)buff)=W25Q_MAXCAP/W25Q_Sector_SIZE;
//			  res=RES_OK;
//				break;
//			
//			case GET_SECTOR_SIZE:
//				*((WORD*)buff)=W25Q_Sector_SIZE;
//			  res=RES_OK;
//				break;
//			
//			case GET_BLOCK_SIZE:
//				*((DWORD*)buff)=1;
//			  res=RES_OK;
//				break;
//			
//			case CTRL_TRIM:
//				res=RES_OK;
//				break;
//			
//			default:
//				res=RES_OK;
//				break;
//		}
//     
//		return res;
    
		
	 	case DEV_SDCard :
     
	  switch(cmd)
		{
			case CTRL_SYNC:
				res=RES_OK;
				break;
			
			case GET_SECTOR_COUNT:
				SD_GetCardInfo(&SDCard_Infor);
				*((LBA_t*)buff)=SDCard_Infor.CardCapacity/SDCard_Infor.CardBlockSize;
			  res=RES_OK;
				break;
			
			case GET_SECTOR_SIZE:
				*((WORD*)buff)=BLOCK_SIZE;
			  res=RES_OK;
				break;
			
			case GET_BLOCK_SIZE:
				*((DWORD*)buff)=1;
			  res=RES_OK;
				break;
			
			case CTRL_TRIM:
				res=RES_OK;
				break;
			
			default:
				res=RES_OK;
				break;
		}
     
		return res;
		
	}
	return RES_PARERR;
}

DWORD get_fattime(void)
{
    // 返回固定时间：2025年4月7日 12:34:56
    return ((DWORD)(2025 - 1980) << 25)  // 年
         | ((DWORD)4 << 21)              // 月
         | ((DWORD)7 << 16)              // 日
         | ((DWORD)12 << 11)             // 时
         | ((DWORD)34 << 5)              // 分
         | ((DWORD)(56 / 2));            // 秒 /2
}
