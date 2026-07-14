#include "MQ7.h"

// float co_value = 0;

void MQ7_Init(void)
{
	{
		GPIO_InitTypeDef GPIO_InitStructure;

		RCC_APB2PeriphClockCmd (MQ7_AO_GPIO_CLK, ENABLE );	// 打开 ADC IO端口时钟
		GPIO_InitStructure.GPIO_Pin = MQ7_AO_GPIO_PIN;		// 配置 ADC IO 引脚模式
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;		// 设置为模拟输入
		
		GPIO_Init(MQ7_AO_GPIO_PORT, &GPIO_InitStructure);	// 初始化 ADC IO

		// ADCx_Init();
	}	
}


uint16_t MQ7_ADC_Read(void)
{
	//设置指定ADC的规则组通道，采样时间
	return ADC_GetValue(ADC_Channel_1, ADC_SampleTime_55Cycles5);
}

// 对 MQ7 一氧化碳传感器的模拟输出进行多次采样并取平均值，得到一个 ADC 原始值
uint16_t MQ7_GetData(void)
{
	uint32_t  tempData = 0;
	for (uint8_t i = 0; i < MQ7_READ_TIMES; i++)
	{
		tempData += MQ7_ADC_Read();
		Delay_ms(5);
	}

	tempData /= MQ7_READ_TIMES;
	return tempData;
}

// 将ADC原始值转换为ppm浓度
float MQ7_GetData_PPM(void)
{
	float  tempData = 0;
	

	for (uint8_t i = 0; i < MQ7_READ_TIMES; i++)
	{
		tempData += MQ7_ADC_Read();
		Delay_ms(5);
	}
	tempData /= MQ7_READ_TIMES;// 取ADC平均值
	float Vol = (tempData*5/4096);// 将ADC值转换为电压
	float RS = (5-Vol)/(Vol*0.5);// 计算传感器电阻Rs
	float R0=6.64;// 设置传感器在清洁空气中的基准电阻R0
	// float ppm = pow(11.5428*R0/RS, 0.6549f);// 计算一氧化碳浓度（PPM）
	float ppm = pow(98.5*R0/RS, -1.52f);// 计算一氧化碳浓度（PPM）
	
	// co_value = roundf(ppm * 100) / 100;
	return roundf(ppm * 100) / 100;
}
