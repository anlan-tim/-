/*
 * @Author: anlan
 * @Date: 2026-06-03 17:52:54
 * @LastEditors: anlan
 * @LastEditTime: 2026-07-10 20:30:34
 * @FilePath: \00 - FreeRTOS工程模板\Hardware\DS18b20.h
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright © 2024 anlan. All rights reserved.
 */
#ifndef __DS18B20_H
#define __DS18B20_H

#include "stm32f10x.h"
#include "Delay.h"
#include <math.h>

// extern float temp_value;

// 温度传感器1相关引脚定义
#define DS18B20_1_GPIO_RCC RCC_APB2Periph_GPIOB
#define DS18B20_1_GPIO      GPIOB
#define DS18B20_1_GPIO_PIN  GPIO_Pin_8

// IO操作宏
#define DQ_CLR1     GPIO_ResetBits(DS18B20_1_GPIO, DS18B20_1_GPIO_PIN)
#define DQ_SET1     GPIO_SetBits(DS18B20_1_GPIO, DS18B20_1_GPIO_PIN)
#define DQ_R1       GPIO_ReadInputDataBit(DS18B20_1_GPIO, DS18B20_1_GPIO_PIN)

// 传感器内部操作函数（传感器1相关）
void DQ_IN1(void);
void DQ_OUT1(void);
void DS18B20_Rst1(void);
u8   DS18B20_Check1(void);
u8   DS18B20_Read_Bit1(void);
u8   DS18B20_Read_Byte1(void);
void DS18B20_Write_Byte1(uint8_t dat);
void DS18B20_Start1(void);
u8   DS18B20_Init1(void);
float DS18B20_Get_Temp1(void);

void  DS18B20_Trigger_Conversion1(void);   // 仅启动转换
float DS18B20_Read_Temperature1(void);     // 读回温度值

#endif
