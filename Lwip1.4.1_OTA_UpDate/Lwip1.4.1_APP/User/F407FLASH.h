#ifndef _F407FLASH_H_
#define _F407FLASH_H_

/* F407的bootloader的AB区定义 */
#define F407_FLASH_START        (0x08000000)

#define FLASHA_START            (0x08000000)
#define FLASHA_SIZE             (0x20000)
#define NVIC_FLASHA_OFFSET      (0)
#define FLASHA_STARTSETOR       (0)
#define FLASHA_STOPSETOR        (4)
#define RAMA_START              (0x20000000)
#define RAMA_SIZE               (0x20000)

#define FLASHB_START            (FLASHA_START+FLASHA_SIZE)
#define FLASHB_SIZE             (0xE0000)
#define NVIC_FLASHB_OFFSET      (FLASHA_SIZE)
#define FLASHB_STARTSETOR       (5)
#define FLASHB_STOPSETOR        (11)
#define RAMB_START              (0x20000000)
#define RAMB_SIZE               (0x20000)

/* B区跳转回A区的软复位标志 */
#define BOOT_JUMP_FLAG_ADDR  ((uint32_t*)0x2001FFF0)  // SRAM 尾部保留标志位地址
#define BOOT_JUMP_MAGIC      (0xA5A5A5A5)

typedef void(*FlashJump_Tpye)(void);

#endif
