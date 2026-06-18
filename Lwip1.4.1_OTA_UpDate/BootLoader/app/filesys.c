#include "filesys.h"

static FATFS* SDcardFS=NULL;//文件系统指针
/* 
   FATFS的空间太大了我们不能这么直接给栈上(函数内部)，给个
   指针然后用sram分配
*/
void SdCardFs_Init(void)
{
	SDcardFS=(FATFS*)sram_malloc(sizeof(FATFS));//按字节分配内存
	sram_heap_dump();
}

/* 挂载SD卡 */
void SdCard_Moument(void)
{
	FRESULT fstate;
	
	#if  Formatting
	
	/* 格式化卷 */
	MKFS_PARM fsopt;
	fsopt.align=0;
	fsopt.au_size=0;
	fsopt.fmt=FM_FAT32;
	fsopt.n_fat=0;
	fsopt.n_root=0;
	void* work=(void*)sram_malloc(4096);
	sram_heap_dump();
	fstate=f_mkfs("1:",&fsopt,work,4096);
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nSdCardFormattingError,num=%d\r\n",fstate);
	else
		usart1_myprintf("\r\nSdCardFormattingOK\r\n");
	sram_free(work);
	work=NULL;
	sram_heap_dump();
	
	/* 格式化完毕再挂载 */
	fstate=f_mount(SDcardFS,"1:",1);
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nSdCardmountError,num=%d\r\n",fstate);
	else
		usart1_myprintf("\r\nSdCardmountOK\r\n");
	
	#else
	
	/* 直接挂载 */
	fstate=f_mount(SDcardFS,"1:",1);
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nSdCardmountError,num=%d\r\n",fstate);
	else
		usart1_myprintf("\r\nSdCardmountOK\r\n");
	
	#endif
}

/* 取消挂载 */
void SdCard_UnMoument(void)
{
	FRESULT fstate;
	/* 取消挂载 */
	fstate=f_mount(SDcardFS,"1:",0);
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nSdCardUnmountError,num=%d\r\n",fstate);
	else
		usart1_myprintf("\r\nSdCardUnmountOK\r\n");
}

/* 创建一个文件指针 */
FIL* SdCard_CreateFp(void)
{
	FIL* fp=(FIL*)sram_malloc(sizeof(FIL));//给文件操作指针分配内存
	if(fp==NULL)
		usart1_myprintf("\r\n FIL_MemMallocError");
	sram_heap_dump();
	return fp;
}
/* 创建一个文件,绑定文件指针 */
void SdCard_CreateFile(FIL* fp,const TCHAR* path)
{
	FRESULT fstate;
	fstate=f_open(fp,path,FA_CREATE_ALWAYS);//创建新文件，文件如果存在直接截断清空
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nFile%sCreateError,num=%d\r\n",path,fstate);
	else
		usart1_myprintf("\r\nFile%sCreateOK\r\n",path);
}

/* 打开文件，默认赋予它读写权限 */
void SdCard_OpenFile(FIL* fp,const TCHAR* path)
{
	FRESULT fstate;
	fstate=f_open(fp,path,FA_OPEN_ALWAYS|FA_WRITE|FA_READ);//打开文件并且赋予读写权限
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nFile%sOpenError,num=%d\r\n",path,fstate);
	else
		usart1_myprintf("\r\nFile%sOpenOK\r\n",path);
}

/* 关闭文件并且清空分配的存储空间 */
void SdCard_CloseFile(FIL** fp)
{
	FRESULT fstate;
	fstate=f_close(*fp);//关闭文件
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nFileCloseError,num=%d\r\n",fstate);
	else
		usart1_myprintf("\r\nFileCloseOK\r\n");
	sram_free((void*)*fp);//取消挂载后释放空间
	*fp=NULL;//二维指针才能修改一维指针的指向
	sram_heap_dump();
}

/* 写文件,返回写入字节数量 */
uint32_t SdCard_WriteFile(FIL* fp,
													const void* buff,
													UINT btw)
{
	uint32_t wlen;
	FRESULT fstate;
	fstate=f_write(fp,buff,btw,&wlen);
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nFileWriteError,num=%d\r\n",fstate);
	else
		usart1_myprintf("\r\nFileWriteLen=%d\r\n",wlen);
	return wlen;
}

/* 读文件,返回读取数量 */
uint32_t SdCard_ReadFile(FIL* fp,
												 void* buff,
												 UINT btw)
{
	uint32_t rlen;
	FRESULT fstate;
	fstate=f_read(fp,buff,btw,&rlen);
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nFileReadError,num=%d\r\n",fstate);
	else
		usart1_myprintf("\r\nFileReadLen=%d\r\n",rlen);
	return rlen;
}

/* 将文件指针偏移到指定位置 */
void SdCard_FileLseek(FIL* fp,FSIZE_t ofs)
{
	FRESULT fstate;
	fstate=f_lseek(fp,ofs);
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nFileSeekError%d\r\n",fstate);
	else
		usart1_myprintf("\r\nFileSeekOK\r\n");
}

/* 清空文件全部内容，需要先打开文件 */
void SdCard_ClearFile(FIL* fp)
{
	FRESULT fstate;
	fstate=f_lseek(fp,0);
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nFileSeekFirstError%d\r\n",fstate);
	else
		usart1_myprintf("\r\nFileSeekFirstOK\r\n");
	fstate=f_truncate(fp);
	if(fstate!=FR_OK)
		usart1_myprintf("\r\nFileClearError%d\r\n",fstate);
	else
		usart1_myprintf("\r\nFileClearOK\r\n");
}

/* 检查是否存在指定文件 */
uint8_t SdCard_CheckFile(const TCHAR* path)
{
	if(f_stat(path,NULL)!=FR_OK)
	   return 1;//没找到
	return 0;//找到
}
