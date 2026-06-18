#include "bsp_sram.h"

static void bsp_fsmc_gpiocfg(void)
{
	/* 配置GPIOF/G/D/E的时钟 */
	RCC->AHB1ENR|=(0x01<<3)|(0x01<<4)|
	              (0x01<<5)|(0x01<<6);
	
	/* 配置地址线A0-A18并且复用到具体外设上 */
	
 /*------------ 配置 GPIOF A0-A9 ------------*/
	// A0 - PF0
	GPIOF->MODER |= (0x01 << 1);
	GPIOF->MODER &= ~(0x01 << 0);
	GPIOF->OSPEEDR |= (0x01 << 1);
	GPIOF->OSPEEDR &= ~(0x01 << 0);
	GPIOF->PUPDR &= ~((0x03 << 0));
	GPIOF->AFR[0] &= ~(0xF << (0 * 4));
	GPIOF->AFR[0] |= (0xC << (0 * 4)); // AF12

	// A1 - PF1
	GPIOF->MODER |= (0x01 << 3);
	GPIOF->MODER &= ~(0x01 << 2);
	GPIOF->OSPEEDR |= (0x01 << 3);
	GPIOF->OSPEEDR &= ~(0x01 << 2);
	GPIOF->PUPDR &= ~((0x03 << 2));
	GPIOF->AFR[0] &= ~(0xF << (1 * 4));
	GPIOF->AFR[0] |= (0xC << (1 * 4));

	// A2 - PF2
	GPIOF->MODER |= (0x01 << 5);
	GPIOF->MODER &= ~(0x01 << 4);
	GPIOF->OSPEEDR |= (0x01 << 5);
	GPIOF->OSPEEDR &= ~(0x01 << 4);
	GPIOF->PUPDR &= ~((0x03 << 4));
	GPIOF->AFR[0] &= ~(0xF << (2 * 4));
	GPIOF->AFR[0] |= (0xC << (2 * 4));

	// A3 - PF3
	GPIOF->MODER |= (0x01 << 7);
	GPIOF->MODER &= ~(0x01 << 6);
	GPIOF->OSPEEDR |= (0x01 << 7);
	GPIOF->OSPEEDR &= ~(0x01 << 6);
	GPIOF->PUPDR &= ~((0x03 << 6));
	GPIOF->AFR[0] &= ~(0xF << (3 * 4));
	GPIOF->AFR[0] |= (0xC << (3 * 4));

	// A4 - PF4
	GPIOF->MODER |= (0x01 << 9);
	GPIOF->MODER &= ~(0x01 << 8);
	GPIOF->OSPEEDR |= (0x01 << 9);
	GPIOF->OSPEEDR &= ~(0x01 << 8);
	GPIOF->PUPDR &= ~((0x03 << 8));
	GPIOF->AFR[0] &= ~(0xF << (4 * 4));
	GPIOF->AFR[0] |= (0xC << (4 * 4));

	// A5 - PF5
	GPIOF->MODER |= (0x01 << 11);
	GPIOF->MODER &= ~(0x01 << 10);
	GPIOF->OSPEEDR |= (0x01 << 11);
	GPIOF->OSPEEDR &= ~(0x01 << 10);
	GPIOF->PUPDR &= ~((0x03 << 10));
	GPIOF->AFR[0] &= ~(0xF << (5 * 4));
	GPIOF->AFR[0] |= (0xC << (5 * 4));

	// A6 - PF12
	GPIOF->MODER |= (0x01 << 25);
	GPIOF->MODER &= ~(0x01 << 24);
	GPIOF->OSPEEDR |= (0x01 << 25);
	GPIOF->OSPEEDR &= ~(0x01 << 24);
	GPIOF->PUPDR &= ~((0x03 << 24));
	GPIOF->AFR[1] &= ~(0xF << (4 * 4));
	GPIOF->AFR[1] |= (0xC << (4 * 4));

	// A7 - PF13
	GPIOF->MODER |= (0x01 << 27);
	GPIOF->MODER &= ~(0x01 << 26);
	GPIOF->OSPEEDR |= (0x01 << 27);
	GPIOF->OSPEEDR &= ~(0x01 << 26);
	GPIOF->PUPDR &= ~((0x03 << 26));
	GPIOF->AFR[1] &= ~(0xF << (5 * 4));
	GPIOF->AFR[1] |= (0xC << (5 * 4));

	// A8 - PF14
	GPIOF->MODER |= (0x01 << 29);
	GPIOF->MODER &= ~(0x01 << 28);
	GPIOF->OSPEEDR |= (0x01 << 29);
	GPIOF->OSPEEDR &= ~(0x01 << 28);
	GPIOF->PUPDR &= ~((0x03 << 28));
	GPIOF->AFR[1] &= ~(0xF << (6 * 4));
	GPIOF->AFR[1] |= (0xC << (6 * 4));

	// A9 - PF15
	GPIOF->MODER |= (0x01U << 31);
	GPIOF->MODER &= ~(0x01U << 30);
	GPIOF->OSPEEDR |= (0x01U << 31);
	GPIOF->OSPEEDR &= ~(0x01U << 30);
	GPIOF->PUPDR &= ~((0x03U << 30));
	GPIOF->AFR[1] &= ~(0xFU << (7 * 4));
	GPIOF->AFR[1] |= (0xCU << (7 * 4));

	/*------------ 配置 GPIOG A10-A15 ------------*/
	// A10 - PG0
	GPIOG->MODER |= (0x01 << 1);
	GPIOG->MODER &= ~(0x01 << 0);
	GPIOG->OSPEEDR |= (0x01 << 1);
	GPIOG->OSPEEDR &= ~(0x01 << 0);
	GPIOG->PUPDR &= ~((0x03 << 0));
	GPIOG->AFR[0] &= ~(0xF << (0 * 4));
	GPIOG->AFR[0] |= (0xC << (0 * 4));

	// A11 - PG1
	GPIOG->MODER |= (0x01 << 3);
	GPIOG->MODER &= ~(0x01 << 2);
	GPIOG->OSPEEDR |= (0x01 << 3);
	GPIOG->OSPEEDR &= ~(0x01 << 2);
	GPIOG->PUPDR &= ~((0x03 << 2));
	GPIOG->AFR[0] &= ~(0xF << (1 * 4));
	GPIOG->AFR[0] |= (0xC << (1 * 4));

	// A12 - PG2
	GPIOG->MODER |= (0x01 << 5);
	GPIOG->MODER &= ~(0x01 << 4);
	GPIOG->OSPEEDR |= (0x01 << 5);
	GPIOG->OSPEEDR &= ~(0x01 << 4);
	GPIOG->PUPDR &= ~((0x03 << 4));
	GPIOG->AFR[0] &= ~(0xF << (2 * 4));
	GPIOG->AFR[0] |= (0xC << (2 * 4));

	// A13 - PG3
	GPIOG->MODER |= (0x01 << 7);
	GPIOG->MODER &= ~(0x01 << 6);
	GPIOG->OSPEEDR |= (0x01 << 7);
	GPIOG->OSPEEDR &= ~(0x01 << 6);
	GPIOG->PUPDR &= ~((0x03 << 6));
	GPIOG->AFR[0] &= ~(0xF << (3 * 4));
	GPIOG->AFR[0] |= (0xC << (3 * 4));

	// A14 - PG4
	GPIOG->MODER |= (0x01 << 9);
	GPIOG->MODER &= ~(0x01 << 8);
	GPIOG->OSPEEDR |= (0x01 << 9);
	GPIOG->OSPEEDR &= ~(0x01 << 8);
	GPIOG->PUPDR &= ~((0x03 << 8));
	GPIOG->AFR[0] &= ~(0xF << (4 * 4));
	GPIOG->AFR[0] |= (0xC << (4 * 4));

	// A15 - PG5
	GPIOG->MODER |= (0x01 << 11);
	GPIOG->MODER &= ~(0x01 << 10);
	GPIOG->OSPEEDR |= (0x01 << 11);
	GPIOG->OSPEEDR &= ~(0x01 << 10);
	GPIOG->PUPDR &= ~((0x03 << 10));
	GPIOG->AFR[0] &= ~(0xF << (5 * 4));
	GPIOG->AFR[0] |= (0xC << (5 * 4));

	/*------------ 配置 GPIOD A16-A18 ------------*/
	// A16 - PD11
	GPIOD->MODER |= (0x01 << 23);
	GPIOD->MODER &= ~(0x01 << 22);
	GPIOD->OSPEEDR |= (0x01 << 23);
	GPIOD->OSPEEDR &= ~(0x01 << 22);
	GPIOD->PUPDR &= ~((0x03 << 22));
	GPIOD->AFR[1] &= ~(0xF << (3 * 4));
	GPIOD->AFR[1] |= (0xC << (3 * 4));

	// A17 - PD12
	GPIOD->MODER |= (0x01 << 25);
	GPIOD->MODER &= ~(0x01 << 24);
	GPIOD->OSPEEDR |= (0x01 << 25);
	GPIOD->OSPEEDR &= ~(0x01 << 24);
	GPIOD->PUPDR &= ~((0x03 << 24));
	GPIOD->AFR[1] &= ~(0xF << (4 * 4));
	GPIOD->AFR[1] |= (0xC << (4 * 4));

	// A18 - PD13
	GPIOD->MODER |= (0x01 << 27);
	GPIOD->MODER &= ~(0x01 << 26);
	GPIOD->OSPEEDR |= (0x01 << 27);
	GPIOD->OSPEEDR &= ~(0x01 << 26);
	GPIOD->PUPDR &= ~((0x03 << 26));
	GPIOD->AFR[1] &= ~(0xF << (5 * 4));
	GPIOD->AFR[1] |= (0xC << (5 * 4));
	
 /*------------ 配置 FSMC 控制线 ------------*/

	// CS - PG12
	GPIOG->MODER |= (0x01 << 25);
	GPIOG->MODER &= ~(0x01 << 24);
	GPIOG->OSPEEDR |= (0x01 << 25);
	GPIOG->OSPEEDR &= ~(0x01 << 24);
	GPIOG->PUPDR &= ~((0x03 << 24));
	GPIOG->AFR[1] &= ~(0xF << (4 * 4));
	GPIOG->AFR[1] |= (0xC << (4 * 4)); // AF12

	// WE - PD5
	GPIOD->MODER |= (0x01 << 11);
	GPIOD->MODER &= ~(0x01 << 10);
	GPIOD->OSPEEDR |= (0x01 << 11);
	GPIOD->OSPEEDR &= ~(0x01 << 10);
	GPIOD->PUPDR &= ~((0x03 << 10));
	GPIOD->AFR[0] &= ~(0xF << (5 * 4));
	GPIOD->AFR[0] |= (0xC << (5 * 4));

	// OE - PD4
	GPIOD->MODER |= (0x01 << 9);
	GPIOD->MODER &= ~(0x01 << 8);
	GPIOD->OSPEEDR |= (0x01 << 9);
	GPIOD->OSPEEDR &= ~(0x01 << 8);
	GPIOD->PUPDR &= ~((0x03 << 8));
	GPIOD->AFR[0] &= ~(0xF << (4 * 4));
	GPIOD->AFR[0] |= (0xC << (4 * 4));

	// UB - PE1
	GPIOE->MODER |= (0x01 << 3);
	GPIOE->MODER &= ~(0x01 << 2);
	GPIOE->OSPEEDR |= (0x01 << 3);
	GPIOE->OSPEEDR &= ~(0x01 << 2);
	GPIOE->PUPDR &= ~((0x03 << 2));
	GPIOE->AFR[0] &= ~(0xF << (1 * 4));
	GPIOE->AFR[0] |= (0xC << (1 * 4));

	// LB - PE0
	GPIOE->MODER |= (0x01 << 1);
	GPIOE->MODER &= ~(0x01 << 0);
	GPIOE->OSPEEDR |= (0x01 << 1);
	GPIOE->OSPEEDR &= ~(0x01 << 0);
	GPIOE->PUPDR &= ~((0x03 << 0));
	GPIOE->AFR[0] &= ~(0xF << (0 * 4));
	GPIOE->AFR[0] |= (0xC << (0 * 4));

  /*------------ 配置 FSMC 数据线 D0~D3（PD0, PD1, PD14, PD15） ------------*/

    // D0 - PD14
    GPIOD->MODER |= (0x01 << 29);
    GPIOD->MODER &= ~(0x01 << 28);
    GPIOD->OSPEEDR |= (0x01 << 29);
    GPIOD->OSPEEDR &= ~(0x01 << 28);
    GPIOD->PUPDR &= ~(0x03 << 28);
    GPIOD->AFR[1] &= ~(0xF << ((14 - 8) * 4));
    GPIOD->AFR[1] |= (0xC << ((14 - 8) * 4));

    // D1 - PD15
    GPIOD->MODER |= (0x01U << 31);
    GPIOD->MODER &= ~(0x01U << 30);
    GPIOD->OSPEEDR |= (0x01U << 31);
    GPIOD->OSPEEDR &= ~(0x01U << 30);
    GPIOD->PUPDR &= ~(0x03U << 30);
    GPIOD->AFR[1] &= ~(0xFU << ((15 - 8) * 4));
    GPIOD->AFR[1] |= (0xCU << ((15 - 8) * 4));

    // D2 - PD0
    GPIOD->MODER |= (0x01 << 1);
    GPIOD->MODER &= ~(0x01 << 0);
    GPIOD->OSPEEDR |= (0x01 << 1);
    GPIOD->OSPEEDR &= ~(0x01 << 0);
    GPIOD->PUPDR &= ~(0x03 << 0);
    GPIOD->AFR[0] &= ~(0xF << (0 * 4));
    GPIOD->AFR[0] |= (0xC << (0 * 4));

    // D3 - PD1
    GPIOD->MODER |= (0x01 << 3);
    GPIOD->MODER &= ~(0x01 << 2);
    GPIOD->OSPEEDR |= (0x01 << 3);
    GPIOD->OSPEEDR &= ~(0x01 << 2);
    GPIOD->PUPDR &= ~(0x03 << 2);
    GPIOD->AFR[0] &= ~(0xF << (1 * 4));
    GPIOD->AFR[0] |= (0xC << (1 * 4));

    /*------------ 配置 FSMC 数据线 D4~D12（PE7~PE15） ------------*/
    for (int pin = 7; pin <= 15; pin++) {
        GPIOE->MODER |= (0x01 << (pin * 2 + 1));
        GPIOE->MODER &= ~(0x01 << (pin * 2));
        GPIOE->OSPEEDR |= (0x01 << (pin * 2 + 1));
        GPIOE->OSPEEDR &= ~(0x01 << (pin * 2));
        GPIOE->PUPDR &= ~(0x03 << (pin * 2));
        GPIOE->AFR[pin / 8] &= ~(0xF << ((pin % 8) * 4));
        GPIOE->AFR[pin / 8] |= (0xC << ((pin % 8) * 4));
    }

  /*------------ 配置 FSMC 数据线 D13~D15（PD8~PD10） ------------*/
    for (int pin = 8; pin <= 10; pin++) {
        GPIOD->MODER |= (0x01 << (pin * 2 + 1));
        GPIOD->MODER &= ~(0x01 << (pin * 2));
        GPIOD->OSPEEDR |= (0x01 << (pin * 2 + 1));
        GPIOD->OSPEEDR &= ~(0x01 << (pin * 2));
        GPIOD->PUPDR &= ~(0x03 << (pin * 2));
        GPIOD->AFR[pin / 8] &= ~(0xF << ((pin % 8) * 4));
        GPIOD->AFR[pin / 8] |= (0xC << ((pin % 8) * 4));
    }
}

static void bsp_fsmc_cfg(void)
{
	/* 使能FSMC时钟 */
	RCC->AHB3ENR|=(0x01<<0);

	/* 配置FSMC的SRAM,我们的引脚在NE4，所以选择bank1的第四片区域 */
	//FSMC_BCR4ADDR---------- 0xA0000018
	//FSMC_BTR4ADDR---------- 0xA000001C
	//FSMC_BWTR4ADDR--------- 0xA000011C
	#define FSMC_BCR4REG   (*((uint32_t*)0xA0000018))
	#define FSMC_BTR4REG   (*((uint32_t*)0xA000001C))
	#define FSMC_BWTR4REG  (*((uint32_t*)0xA000011C))//如果不需要扩展模式BWTR4无效
	
	FSMC_BCR4REG&=~(0x01<<19);//PSRAM突发写入功能，我们不要
	FSMC_BCR4REG&=~(0x01<<15);//不需要等待信号
	FSMC_BCR4REG&=~(0x01<<14);//我们让它读写一致不需要扩展模式，所以BWTR4无效
	FSMC_BCR4REG&=~(0x01<<13);//FLASH的等待位，不需要
	FSMC_BCR4REG|=(0x01<<12);//使能写入
	FSMC_BCR4REG&=~(0x01<<11);//FLASH的等待时序配置，不需要
	FSMC_BCR4REG&=~(0x01<<10);//AHB环回突发，不需要
	FSMC_BCR4REG&=~(0x01<<9);//等待信号极性，突发模式下才有效，不需要
	FSMC_BCR4REG&=~(0x01<<8);//同步突发，我们是异步，不需要
	FSMC_BCR4REG&=~(0x01<<6);//使能NorFLASH访问，不需要
	FSMC_BCR4REG&=~(0x01<<5);
	FSMC_BCR4REG|=(0x01<<4);//存储器宽度16位
	FSMC_BCR4REG&=~(0x01<<3);
	FSMC_BCR4REG&=~(0x01<<2);//存储器类型SRAM
	FSMC_BCR4REG&=~(0x01<<1);//地址数据线复用，仅仅NOR和PSARAM有效，不需要
	
	FSMC_BTR4REG&=~(0x01<<29);
	FSMC_BTR4REG&=~(0x01<<28);//模式A访问SRAM/PSRAM的模式
	FSMC_BTR4REG&=~(0x01<<27);
	FSMC_BTR4REG&=~(0x01<<26);
	FSMC_BTR4REG&=~(0x01<<25);
	FSMC_BTR4REG&=~(0x01<<24);//同步突发NorFLASH的数据延迟，不需要
	FSMC_BTR4REG&=~(0x01<<23);
	FSMC_BTR4REG&=~(0x01<<22);
	FSMC_BTR4REG&=~(0x01<<21);
	FSMC_BTR4REG&=~(0x01<<20);//时钟HCLK，我们是异步，不需要
	
	/* HCLK=168000000，time=1/168000000=5.9523ns约等于6ns */
	FSMC_BTR4REG&=~(0x01<<19);
	FSMC_BTR4REG&=~(0x01<<18);
	FSMC_BTR4REG&=~(0x01<<17);
	FSMC_BTR4REG|=(0x01<<16);//总线周转持续时间，相当于每次读写完的延迟，我们随便给个1个
	FSMC_BTR4REG&=~(0x01<<15);
	FSMC_BTR4REG&=~(0x01<<14);
	FSMC_BTR4REG&=~(0x01<<13);
	FSMC_BTR4REG&=~(0x01<<12);
	FSMC_BTR4REG|=(0x01<<11);
	FSMC_BTR4REG&=~(0x01<<10);
	FSMC_BTR4REG&=~(0x01<<9);
	FSMC_BTR4REG&=~(0x01<<8);//数据保持时间,该SRAM是45ns约等于7.5个，我们保险给8
	FSMC_BTR4REG|=(0x01<<7);
	FSMC_BTR4REG&=~(0x01<<6);
	FSMC_BTR4REG|=(0x01<<5);
	FSMC_BTR4REG&=~(0x01<<4);//地址保持时间,该SRAM是55ns约等于9个,我们保险给10个
	FSMC_BTR4REG&=~(0x01<<3);
	FSMC_BTR4REG&=~(0x01<<2);
	FSMC_BTR4REG|=(0x01<<1);
	FSMC_BTR4REG&=~(0x01<<0);//地址建立时间,该SRAM是10ns约等于1个，我们保险给2个
	
	FSMC_BCR4REG|=(0x01<<0);//使能存储区域
}

void bsp_sram_init(void)
{
	bsp_fsmc_gpiocfg();
	bsp_fsmc_cfg();
}
