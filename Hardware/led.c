#include "led.h"


/**********************************
***********************************
GPIO初始化   
***********************************
**********************************/
void led_Config(void)
{		
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
	// LED灯 PC13
	GPIO_InitStructure.GPIO_Pin=LED_PIN;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_10MHz;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_Out_PP;
	GPIO_Init(LED_GPIO,&GPIO_InitStructure);
	LED_OFF;//初始化关LED灯	
}
