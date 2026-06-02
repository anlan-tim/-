/*
 * @Author: anlan
 * @Date: 2026-05-18 12:56:55
 * @LastEditors: anlan
 * @LastEditTime: 2026-05-20 22:56:39
 * @FilePath: \00 - FreeRTOS工程模板\User\main.c
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright © 2024 anlan. All rights reserved.
 */
#include "stm32f10x.h"                  // Device header
#include "freertos_demo.h"
#include "led.h"
#include "OLED.h"
#include "usart.h"
#include "DS18B20.h"
#include "Delay.h"
#include "timer.h"

/*******************************************************************************
* 函 数 名         : main
* 函数功能		   : 主函数
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
int main()
{
    NVIC_Configuration();// 中断分组
    Delay_Init();
    Usart1_Init();
    DS18B20_Init1();// PB8 初始化温度传感器
    led_Config();// PC13 初始化LED
    OLED_Init();// PB10/PB11 I2C 初始化OLED屏幕
	freertos_start();// 创建任务并启动调度器 (永不返回)
}


