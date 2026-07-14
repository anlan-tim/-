/*
 * @Author: anlan
 * @Date: 2026-06-03 17:52:54
 * @LastEditors: anlan
 * @LastEditTime: 2026-07-11 16:14:10
 * @FilePath: \00 - FreeRTOS工程模板\Hardware\mq2.c
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright ? 2024 anlan. All rights reserved.
 */
#include "mq2.h"



// float smoke_value = 0;

void MQ2_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
		
	RCC_APB2PeriphClockCmd (MQ2_A0_GPIO_CLK, ENABLE );	// 打开 ADC IO端口时钟
	GPIO_InitStructure.GPIO_Pin = MQ2_A0_GPIO_PIN;		// 配置 ADC IO 引脚模式
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;		// 设置为模拟输入
	GPIO_Init(MQ2_A0_GPIO_PORT, &GPIO_InitStructure);	// 初始化 ADC IO

}

uint16_t MQ2_ADC_Read(void)
{
	//设置指定ADC的规则组通道，采样时间
	return ADC_GetValue(ADC_CHANNEL_0, ADC_SampleTime_55Cycles5);
}

/**
 * @brief 获取MQ2传感器的气体浓度值（单位：PPM）
 * 
 * 该函数通过多次读取ADC数值来获取稳定的MQ2传感器数据，
 * 然后根据电压转换公式和MQ2传感器特性曲线计算出对应的气体浓度值
 * 
 * @return float 返回计算得到的气体浓度值，单位为PPM（百万分之一）
 */
float MQ2_GetData_PPM(void)
{
	float  tempData = 0;
	for (uint8_t i = 0; i < MQ2_READ_TIMES; i++)
	{
		tempData += MQ2_ADC_Read();
		Delay_ms(5);
	}
	tempData /= MQ2_READ_TIMES;
	// 将ADC数值转换为电压值
	float Vol = (tempData*5.0f)/4096.0f;
	// 计算传感器电阻RS值
	float RS = (5.0f-Vol)/(Vol*0.5);
	// 获取洁净空气中的电阻值R0
	float R0 = 10.0;
//	float ppm = 613.9f * pow(RS/R0, -2.074f);// 烟雾灵敏度曲线
    // float ppm = 11.5428f * pow(RS/R0, 0.6549f);
    float ppm = pow(10, ((log10(RS/R0) - 1.35) / -0.47));
	// smoke_value = roundf(ppm * 100) / 100;
	return roundf(ppm * 100) / 100;
}
