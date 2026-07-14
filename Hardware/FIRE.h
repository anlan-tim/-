#ifndef __FIRE_H
#define __FIRE_H

#include "stm32f10x_gpio.h"
#include "Delay.h"

// extern uint8_t  fire_status;

/******************
�?焰模块引脚宏定义
******************/
#define FIRE_RCC   RCC_APB2Periph_GPIOB
#define FIRE_GPIO  GPIOB
#define FIRE_PIN   GPIO_Pin_15
#define FIRE       GPIO_ReadInputDataBit(FIRE_GPIO,FIRE_PIN)

void fire_Config(void);
uint8_t IR_FireData_Debounce(void);

#endif
