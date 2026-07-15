/*
 * @Author: anlan
 * @Date: 2026-05-18 12:56:55
 * @LastEditors: anlan
 * @LastEditTime: 2026-07-15 10:21:04
 * @FilePath: \Home-Fire-Alarm-Design\System\Delay.c
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright © 2024 anlan. All rights reserved.
 */
#include "stm32f10x.h"
#include "Delay.h"
#include "timer.h"



/**
 * @brief 微秒级延时函数
 * @param xus 需要延时的微秒数
 * @note 使用TIM4定时器实现微秒级延时，处理了计数器溢出情况
 */
void Delay_us(uint32_t xus)
{
    uint32_t start = TIM4->CNT;    // 记录定时器初始计数值
    uint32_t target = start + xus; // 计算目标计数值

    if (target > 65535)
    {
        // 处理计数器溢出绕回的情况
        // 当目标值超过定时器最大值(65535)时，使用减法比较避免溢出问题
        while ((uint16_t)(TIM4->CNT - start) < xus);
    }
    else
    {
        // 正常情况下的延时处理
        // 直接比较当前计数值是否达到目标值
        while (TIM4->CNT < target);
    }
}

/**
  * @brief  毫秒级延时
  * @param  xms 延时时长，范围：0~4294967295
  * @retval 无
  */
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
void Delay_s(uint32_t xs)
{
    while (xs--)
    {
        Delay_ms(1000);
    }
}
