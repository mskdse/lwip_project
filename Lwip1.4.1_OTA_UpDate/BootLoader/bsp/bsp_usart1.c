#include "bsp_usart1.h"

static void bsp_dma2_usart_rxcfg(uint8_t* rbufaddr,uint16_t rbufsize);
static void bsp_dma2_usart_txcfg(uint8_t* wbufaddr,uint16_t wbufsize);

void bsp_usart1_init(uint32_t batue,
										 uint8_t* rbufaddr,
                     uint16_t rbufsize,
										 uint8_t* wbufaddr,
                     uint16_t wbufsize)
{
   RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);
   RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);

   GPIO_InitTypeDef gpio_cfg;
   gpio_cfg.GPIO_Mode=GPIO_Mode_AF;
   gpio_cfg.GPIO_Pin=GPIO_Pin_9;
   gpio_cfg.GPIO_PuPd=GPIO_PuPd_NOPULL;
   gpio_cfg.GPIO_Speed=GPIO_Speed_50MHz;
   GPIO_Init(GPIOA,&gpio_cfg);
   gpio_cfg.GPIO_Pin=GPIO_Pin_10;
	 GPIO_Init(GPIOA,&gpio_cfg);
	 
	 GPIO_PinAFConfig(GPIOA,GPIO_PinSource9,GPIO_AF_USART1);
	 GPIO_PinAFConfig(GPIOA,GPIO_PinSource10,GPIO_AF_USART1);
   
   USART_InitTypeDef usart1_cfg;
	 usart1_cfg.USART_BaudRate=batue;
	 usart1_cfg.USART_HardwareFlowControl=USART_HardwareFlowControl_None;	
	 usart1_cfg.USART_Mode=USART_Mode_Tx|USART_Mode_Rx;
	 usart1_cfg.USART_Parity=USART_Parity_No;	
	 usart1_cfg.USART_StopBits=USART_StopBits_1;
	 usart1_cfg.USART_WordLength=USART_WordLength_8b;	
   USART_Init(USART1,&usart1_cfg);

   USART_ITConfig(USART1,USART_IT_IDLE,ENABLE);
	 NVIC_InitTypeDef nvic_cfg;
	 nvic_cfg.NVIC_IRQChannel=USART1_IRQn;
	 nvic_cfg.NVIC_IRQChannelCmd=ENABLE;
	 nvic_cfg.NVIC_IRQChannelPreemptionPriority=5;
	 nvic_cfg.NVIC_IRQChannelSubPriority=0;
	 NVIC_Init(&nvic_cfg);
	 
   USART_DMACmd(USART1,USART_DMAReq_Tx,ENABLE);
	 USART_DMACmd(USART1,USART_DMAReq_Rx,ENABLE);
	 
	 bsp_dma2_usart_rxcfg(rbufaddr,rbufsize);
	 bsp_dma2_usart_txcfg(wbufaddr,wbufsize);
	 
	 USART_Cmd(USART1,ENABLE);
}

static void bsp_dma2_usart_rxcfg(uint8_t* rbufaddr,uint16_t rbufsize)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2,ENABLE);
	
	DMA_InitTypeDef dma2_rxcfg;
	dma2_rxcfg.DMA_BufferSize=rbufsize;
	dma2_rxcfg.DMA_Channel=DMA_Channel_4;
	dma2_rxcfg.DMA_DIR=DMA_DIR_PeripheralToMemory;
	dma2_rxcfg.DMA_FIFOMode=DMA_FIFOMode_Disable;
	dma2_rxcfg.DMA_FIFOThreshold=DMA_FIFOThreshold_1QuarterFull;
	dma2_rxcfg.DMA_Memory0BaseAddr=(uint32_t)rbufaddr;
	dma2_rxcfg.DMA_MemoryBurst=DMA_MemoryBurst_Single;
	dma2_rxcfg.DMA_MemoryDataSize=DMA_MemoryDataSize_Byte;
	dma2_rxcfg.DMA_MemoryInc=DMA_MemoryInc_Enable;
	dma2_rxcfg.DMA_Mode=DMA_Mode_Circular;
	dma2_rxcfg.DMA_PeripheralBaseAddr=(uint32_t)(&USART1->DR);
	dma2_rxcfg.DMA_PeripheralBurst=DMA_PeripheralBurst_Single;
	dma2_rxcfg.DMA_PeripheralDataSize=DMA_PeripheralDataSize_Byte;
	dma2_rxcfg.DMA_PeripheralInc=DMA_PeripheralInc_Disable;
	dma2_rxcfg.DMA_Priority=DMA_Priority_High;
	DMA_Init(DMA2_Stream2,&dma2_rxcfg);
	
	DMA_Cmd(DMA2_Stream2,ENABLE);
}

static void bsp_dma2_usart_txcfg(uint8_t* wbufaddr,uint16_t wbufsize)
{
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA2,ENABLE);
	
	DMA_InitTypeDef dma2_rxcfg;
	dma2_rxcfg.DMA_BufferSize=wbufsize;
	dma2_rxcfg.DMA_Channel=DMA_Channel_4;
	dma2_rxcfg.DMA_DIR=DMA_DIR_MemoryToPeripheral;
	dma2_rxcfg.DMA_FIFOMode=DMA_FIFOMode_Enable;
	dma2_rxcfg.DMA_FIFOThreshold=DMA_FIFOThreshold_1QuarterFull;
	dma2_rxcfg.DMA_Memory0BaseAddr=(uint32_t)wbufaddr;
	dma2_rxcfg.DMA_MemoryBurst=DMA_MemoryBurst_Single;
	dma2_rxcfg.DMA_MemoryDataSize=DMA_MemoryDataSize_Byte;
	dma2_rxcfg.DMA_MemoryInc=DMA_MemoryInc_Enable;
	dma2_rxcfg.DMA_Mode=DMA_Mode_Normal;
	dma2_rxcfg.DMA_PeripheralBaseAddr=(uint32_t)(&USART1->DR);
	dma2_rxcfg.DMA_PeripheralBurst=DMA_PeripheralBurst_Single;
	dma2_rxcfg.DMA_PeripheralDataSize=DMA_PeripheralDataSize_Byte;
	dma2_rxcfg.DMA_PeripheralInc=DMA_PeripheralInc_Disable;
	dma2_rxcfg.DMA_Priority=DMA_Priority_High;
	DMA_Init(DMA2_Stream7,&dma2_rxcfg);
	
	DMA_ClearITPendingBit(DMA2_Stream7,DMA_IT_TCIF7);
	DMA_ITConfig(DMA2_Stream7,DMA_IT_TC,ENABLE);
	NVIC_InitTypeDef nvic_cfg;
  nvic_cfg.NVIC_IRQChannel=DMA2_Stream7_IRQn;
  nvic_cfg.NVIC_IRQChannelCmd=ENABLE;
  nvic_cfg.NVIC_IRQChannelPreemptionPriority=6;
  nvic_cfg.NVIC_IRQChannelSubPriority=0;
  NVIC_Init(&nvic_cfg);
	
	DMA_Cmd(DMA2_Stream7,DISABLE);
}
