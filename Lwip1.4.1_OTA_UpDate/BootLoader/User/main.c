#include "main.h"

int main(void)
{
	BootPath_Type BootPath;
	bootloader_Init();
  BootPath=bootloader_SwitchPath();
	if(BootPath==OTA_Happen_EnterOTA)//进入OTA状态机
	{
		usart1_myprintf("\r\n --------------------EnterOTA---------------------------- \r\n");
		OTA_PathStateMath();
	}
	else if(BootPath==OTA_DisHappen_EnterIAP)//进入串口IAP状态机
	{
		usart1_myprintf("\r\n --------------------EnterIAP---------------------------- \r\n");
		IAP_PathStateMath();
	}
	for(;;)
	{

	}
}
