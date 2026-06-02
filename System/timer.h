#ifndef __TIMER_H
#define __TIMER_H

#include "stm32f10x.h"
#include "stm32f10x_tim.h"
#include "misc.h"
#include "beep.h"
#include "led.h"

void TIM3_Int_Init(void);
void TIM3_Int_Init(void);
void NVIC_Configuration(void);//系统中断分组设置化
#endif
