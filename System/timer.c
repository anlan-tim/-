/*
 * @Author: anlan
 * @Date: 2026-06-03 17:52:55
 * @LastEditors: anlan
 * @LastEditTime: 2026-07-08 23:05:52
 * @FilePath: \00 - FreeRTOS工程模板\System\timer.c
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright ? 2024 anlan. All rights reserved.
 */
#include "timer.h"
#include "stm32f10x.h" 
#include "Delay.h"

//系统中断分组设置化
void NVIC_Configuration(void)
{
	// 配置NVIC中断优先级分组
    // 选择分组4：抢占优先级占4位（0-15），子优先级占0位
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);	
}
