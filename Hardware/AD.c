/*
 * @Author: anlan
 * @Date: 2026-03-06 11:44:58
 * @LastEditors: anlan
 * @LastEditTime: 2026-04-05 17:11:18
 * @FilePath: \火灾报警源码\Hardware\AD\AD.c
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright ? 2024 anlan. All rights reserved.
 */
#include "AD.h"
#include "math.h"

void Delay(u32 Delayms);
/**********************************
***********************************
ADC初始化  
***********************************
**********************************/
void ADCx_Init(void)
{
	//开启ADC时钟
	RCC_APB2PeriphClockCmd(ADC_CLK, ENABLE);
	//ADC频率进行分频
	RCC_ADCCLKConfig(RCC_PCLK2_Div6);	// ADC 时钟 = 12MHz

	// ADC初始化结构体（STM32标准库封装）
	ADC_InitTypeDef ADC_InitStructure;  
	// 配置ADC1外设
	ADC_InitStructure.ADC_Mode=ADC_Mode_Independent;     //独立模式（ADC1单独工作，不与其他ADC联动）
	ADC_InitStructure.ADC_DataAlign=ADC_DataAlign_Right; // 数据右对齐（ADC采样值是12位，右对齐符合常规使用习惯）
	ADC_InitStructure.ADC_ScanConvMode=DISABLE;           // 扫描模式
	ADC_InitStructure.ADC_ContinuousConvMode=DISABLE;    // 关闭连续转换模式（单次转换）
	ADC_InitStructure.ADC_ExternalTrigConv=ADC_ExternalTrigConv_None; // 外部触发无（软件触发）
	ADC_InitStructure.ADC_NbrOfChannel=1;                // 转换通道数：1个
	ADC_Init(ADCx,&ADC_InitStructure);                   // 应用配置到ADC1
   
	//开启ADCx
	ADC_Cmd(ADCx, ENABLE);

	// ADC校准
	ADC_ResetCalibration(ADCx);
	while(ADC_GetResetCalibrationStatus(ADCx) == SET);
	ADC_StartCalibration(ADCx);
	while(ADC_GetCalibrationStatus(ADCx) == SET);
}

/**
  * @brief  获取ADC转换后的数据
  * @param  ADC_Channel 	选择需要采集的ADC通道
  * @param  ADC_SampleTime  选择需要采样时间
  * @retval 返回转换后的模拟信号数值
  */
uint16_t ADC_GetValue(uint8_t ADC_Channel,uint8_t ADC_SampleTime)
{
	//配置ADC通道
	ADC_RegularChannelConfig(ADC1, ADC_Channel, 1, ADC_SampleTime);
	
	ADC_SoftwareStartConvCmd(ADC1, ENABLE); //软件触发ADC转换
	while(ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET); //读取ADC转换完成标志位
	// 获取转换数值并返回
	return ADC_GetConversionValue(ADC1);
}
