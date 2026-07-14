#include "FIRE.h"

// uint8_t  fire_status = 0;

/**********************************
***********************************
火焰传感器GPIO初始化   
***********************************
**********************************/
void fire_Config(void)
{		
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(FIRE_RCC, ENABLE);

	//火焰引脚 PB15 
	GPIO_InitStructure.GPIO_Pin=FIRE_PIN;
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_10MHz;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPU;
	GPIO_Init(FIRE_GPIO,&GPIO_InitStructure);
}

// // 获取火焰传感器的数值
// // 返回0和1
// // 正常为0 检测到火焰为1
// uint8_t IR_FireData_Debounce(void)
// {
//     uint8_t first, second;
//     first = !GPIO_ReadInputDataBit(FIRE_GPIO, FIRE_PIN);
//     Delay_ms(10);  // 延时10ms
//     second = !GPIO_ReadInputDataBit(FIRE_GPIO, FIRE_PIN);
//     if (first == second) {
//         // fire_status = second;
//         return first;             // 两次一致，返回结果
//     } else {
//         Delay_ms(10);  // 延时10ms
//         // fire_status = !GPIO_ReadInputDataBit(FIRE_GPIO, FIRE_PIN);
//         // 两次不一致，可能仍处于抖动
//         // 返回第二次读取值
//         return !GPIO_ReadInputDataBit(FIRE_GPIO, FIRE_PIN);
//     }
// }

/**
 * @brief  火焰传感器消抖读取（多数表决）
 * @note   采样5次间隔10ms，取多数值（≥3次一致才采信）
 * @retval 0=安全, 1=检测到火焰
 */
uint8_t IR_FireData_Debounce(void)
{
    uint8_t i, cnt = 0;
    for (i = 0; i < 5; i++)
    {
        if (!GPIO_ReadInputDataBit(FIRE_GPIO, FIRE_PIN))
            cnt++;
        Delay_ms(10);
    }
    return (cnt >= 3) ? 1 : 0;  /* 5次中≥3次为低电平 → 判定有火焰 */
}
