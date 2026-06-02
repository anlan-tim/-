#include "beep.h"
/**********************************
***********************************
BEEP初始化   
***********************************
**********************************/
void beep_Config(void)
{		
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);

	//蜂鸣器 PC14
	GPIO_InitStructure.GPIO_Pin=BEEP_PIN;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_10MHz;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_Out_PP;
	GPIO_Init(BEEP_GPIO,&GPIO_InitStructure);
	BEEP_OFF;//初始化关蜂鸣器	
}
