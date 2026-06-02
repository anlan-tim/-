/*
 * @Author: anlan
 * @Date: 2026-05-18 12:56:55
 * @LastEditors: anlan
 * @LastEditTime: 2026-05-19 15:24:33
 * @FilePath: \00 - FreeRTOS工程模板\System\Delay.c
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright © 2024 anlan. All rights reserved.
 */
#include "stm32f10x.h"
#include "Delay.h"

// 初始化延时用的定时器（TIM2，1µs精度）
void Delay_Init(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_TimeBaseStructure.TIM_Period = 65535;           // 16位最大
    TIM_TimeBaseStructure.TIM_Prescaler = 72 - 1;       // 72MHz / 72 = 1MHz → 1µs
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

    TIM_Cmd(TIM2, ENABLE);  // 启动定时器
}

/**
  * @brief  微秒级延时
  * @param  xus 延时时长，范围：0~233015
  * @retval 无
  */
// void Delay_us(uint32_t xus)
// {
//     uint32_t saved_load = SysTick->LOAD;
//     uint32_t saved_val  = SysTick->VAL;
//     uint32_t saved_ctrl = SysTick->CTRL;

// 	SysTick->LOAD = 72 * xus;				//设置定时器重装值
// 	SysTick->VAL = 0x00;					//清空当前计数值
// 	SysTick->CTRL = 0x00000005;				//设置时钟源为HCLK，启动定时器
// 	while(!(SysTick->CTRL & 0x00010000));	//等待计数到0
// 	SysTick->CTRL = 0x00000004;				//关闭定时器

//     SysTick->LOAD = saved_load;
//     SysTick->VAL  = saved_val;
//     SysTick->CTRL = saved_ctrl;
// }

// 微秒延时（轮询TIM2计数器）
void Delay_us(uint32_t xus)
{
    uint32_t start = TIM2->CNT;
    uint32_t target = start + xus;

    if (target > 65535)
    {
        // 处理计数器溢出绕回
        while ((uint16_t)(TIM2->CNT - start) < xus);
    }
    else
    {
        while (TIM2->CNT < target);
    }
}

/**
  * @brief  毫秒级延时
  * @param  xms 延时时长，范围：0~4294967295
  * @retval 无
  */
// void Delay_ms(uint32_t xms)
// {
// 	while(xms--)
// 	{
// 		Delay_us(1000);
// 	}
// }
 
void Delay_ms(uint32_t xms)
{
    while (xms--)
    {
        Delay_us(1000);
    }
}

/**
  * @brief  秒级延时
  * @param  xs 延时时长，范围：0~4294967295
  * @retval 无
  */
// void Delay_s(uint32_t xs)
// {
// 	while(xs--)
// 	{
// 		Delay_ms(1000);
// 	}
// } 

void Delay_s(uint32_t xs)
{
    while (xs--)
    {
        Delay_ms(1000);
    }
}
