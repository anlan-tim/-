/*
 * @Author: anlan
 * @Date: 2026-06-03 17:52:55
 * @LastEditors: anlan
 * @LastEditTime: 2026-07-15 10:21:32
 * @FilePath: \Home-Fire-Alarm-Design\System\timer.c
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright ? 2024 anlan. All rights reserved.
 */
#include "timer.h"
#include "stm32f10x.h" 


//系统中断分组设置化
void NVIC_Configuration(void)
{
	// 配置NVIC中断优先级分组
    // 选择分组4：抢占优先级占4位（0-15），子优先级占0位
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);	
}

// 初始化延时用的定时器（TIM4，1?s精度）
/**
  * @brief  初始化TIM4定时器，用于实现延时功能
  * @param  无
  * @retval 无
  */
void Delay_Init(void)
{
    // 使能TIM4的时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE);

    // 定义定时器基本初始化结构体变量
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    TIM_TimeBaseStructure.TIM_Period = 65535;           // 16位最大重装载值
    TIM_TimeBaseStructure.TIM_Prescaler = 72 - 1;       // 72MHz / 72 = 1MHz → 1?s
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure);

    TIM_Cmd(TIM4, ENABLE);  // 启动定时器
}
