#ifndef __MQ7_H
#define __MQ7_H
#include "stm32f10x.h"
#include "AD.h"
#include <math.h>

// extern float co_value;

#define MQ7_READ_TIMES	10  //MQ-7传感器ADC循环读取次数

/***************根据自己需求更改****************/
// MQ-7 GPIO宏定义
#define	MQ7_AO_GPIO_CLK		RCC_APB2Periph_GPIOA
#define MQ7_AO_GPIO_PORT	GPIOA
#define MQ7_AO_GPIO_PIN		GPIO_Pin_1
#define ADC_CHANNEL_1		ADC_Channel_1// ADC 通道1宏定义
/*********************END**********************/


void MQ7_Init(void);
uint16_t MQ7_GetData(void);
float MQ7_GetData_PPM(void);

#endif
