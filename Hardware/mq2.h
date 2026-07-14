#ifndef __MQ2_H
#define __MQ2_H

#include "stm32f10x.h"
#include "misc.h"
#include "AD.h"
#include "math.h"
#include "Delay.h"

// extern float smoke_value;

#define MQ2_READ_TIMES	10  //MQ-2传感器ADC循环读取次数
// MQ2 GPIO宏定义
#define MQ2_A0_GPIO_CLK  RCC_APB2Periph_GPIOA
#define MQ2_A0_GPIO_PORT GPIOA
#define MQ2_A0_GPIO_PIN  GPIO_Pin_0
#define ADC_CHANNEL_0      ADC_Channel_0 // ADC通道数

void MQ2_Init(void);
float MQ2_GetData_PPM(void);

#endif 
