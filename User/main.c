/*
 * @Author: anlan
 * @Date: 2026-05-18 12:56:55
 * @LastEditors: anlan
 * @LastEditTime: 2026-07-08 23:07:22
 * @FilePath: \00 - FreeRTOS工程模板\User\main.c
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright © 2024 anlan. All rights reserved.
 */
/******************************* freerto实现 ********************************************/
#include "stm32f10x.h"                  // Device header
#include "freertos_demo.h"

#include "Delay.h"
#include "usart.h"
#include "timer.h"
#include "OLED.h"
#include "led.h"
#include "beep.h"
#include "FIRE.h"
#include "DS18b20.h"
#include "mq2.h"
#include "MQ7.h"
#include "driver_wireless.h"

/*******************************************************************************
* 函 数 名         : main
* 函数功能		   : 主函数
* 输    入         : 无
* 输    出         : 无
*******************************************************************************/
int main()
{
    NVIC_Configuration();// 中断分组

	/* stm32片上外设初始化 */
    Delay_Init();//初始化定时器4 用于延时
	Usart2_Init();//初始化串口2 用于wiff模块的通信 
	Usart1_Init();//初始化串口2 用于调试 接收串口2的数据
	ADCx_Init();//初始化ADC 1  转换MQ2 MQ7采集到的模拟数据

	/* 硬件模块初始化 */
	DS18B20_Init1();// 初始化温度传感器 PB8 
	MQ7_Init();// 初始化MQ7气体传感器
	MQ2_Init();// 初始化MQ2气体传感器
	beep_Config();// 初始化蜂鸣器
	led_Config();// 初始化LED PC13 
	fire_Config();//初始化火焰传感器
   	OLED_Init();//初始化OLED  PB10/PB11 I2C 
	wireless_init();// 初始化无线模块

	/* 初始化freertos创建起始任务并且启动调度器 */
	freertos_start();
}
