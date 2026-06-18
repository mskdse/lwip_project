#ifndef _FILESYS_H_
#define _FILESYS_H_

#include "ff.h"
#include "sram_memctrl.h"

/* 如果格式化过则将该标志位置0，如果没有格式化则置1 */
#define  Formatting   0

void SdCardFs_Init(void);
void SdCard_Moument(void);
void SdCard_UnMoument(void);
FIL* SdCard_CreateFp(void);
void SdCard_CreateFile(FIL* fp,const TCHAR* path);
void SdCard_OpenFile(FIL* fp,const TCHAR* path);
void SdCard_CloseFile(FIL** fp);
uint32_t SdCard_WriteFile(FIL* fp,
													const void* buff,
													UINT btw);
uint32_t SdCard_ReadFile(FIL* fp,
												 void* buff,
												 UINT btw);
void SdCard_FileLseek(FIL* fp,FSIZE_t ofs);
void SdCard_ClearFile(FIL* fp);
uint8_t SdCard_CheckFile(const TCHAR* path);
												 
#endif
