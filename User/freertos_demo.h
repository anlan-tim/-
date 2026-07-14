/*
 * @Author: anlan
 * @Date: 2026-06-03 17:52:55
 * @LastEditors: anlan
 * @LastEditTime: 2026-07-08 20:44:21
 * @FilePath: \00 - FreeRTOS工程模板\User\freertos_demo.h
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright © 2024 anlan. All rights reserved.
 */
#ifndef __FREERTOS_DEMO_H
#define __FREERTOS_DEMO_H

#include "stm32f10x.h"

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

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h" // 队列相关头文件
#include "semphr.h" // 信号量相关头文件

/* 供中断服务函数使用 */
extern SemaphoreHandle_t wireless_rx_sem;

void freertos_start(void);
#endif
