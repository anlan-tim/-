/*
 * @Author: anlan
 * @Date: 2026-06-03 17:52:55
 * @LastEditors: anlan
 * @LastEditTime: 2026-07-12 13:14:38
 * @FilePath: \00 - FreeRTOS工程模板\User\stm32f10x_it.c
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright © 2024 anlan. All rights reserved.
 */
/**
  ******************************************************************************
  * @file    Project/STM32F10x_StdPeriph_Template/stm32f10x_it.c 
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    08-April-2011
  * @brief   Main Interrupt Service Routines.
  *          This file provides template for all exceptions handler and 
  *          peripherals interrupt service routine.
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x_it.h"

/*引入FreeRTOS文件*/
#include "FreeRTOS.h"//引入FreeRTOS文件
#include "task.h"//引入task.h文件
#include "semphr.h"

/* 硬件驱动头文件 */
#include "usart.h"
#include "driver_wireless.h"

extern void xPortSysTickHandler(void);  //函数声明
/* FreeRTOS 同步对象（定义在 freertos_demo.c） */
extern SemaphoreHandle_t wireless_rx_sem;

/** @addtogroup STM32F10x_StdPeriph_Template
  * @{
  */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* Private functions ---------------------------------------------------------*/

/******************************************************************************/
/*            Cortex-M3 Processor Exceptions Handlers                         */
/******************************************************************************/

/**
  * @brief  This function handles NMI exception.
  * @param  None
  * @retval None
  */
void NMI_Handler(void)
{
}

/**
  * @brief  This function handles Hard Fault exception.
  * @param  None
  * @retval None
  */
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Memory Manage exception.
  * @param  None
  * @retval None
  */
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Bus Fault exception.
  * @param  None
  * @retval None
  */
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles Usage Fault exception.
  * @param  None
  * @retval None
  */
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1)
  {
  }
}

/**
  * @brief  This function handles SVCall exception.
  * @param  None
  * @retval None
  */
//void SVC_Handler(void)
//{
//}

/**
  * @brief  This function handles Debug Monitor exception.
  * @param  None
  * @retval None
  */
void DebugMon_Handler(void)
{
}

/**
  * @brief  This function handles PendSVC exception.
  * @param  None
  * @retval None
  */
//void PendSV_Handler(void)
//{
//}

/**
  * @brief  This function handles SysTick Handler.
  * @param  None
  * @retval None
  */
void SysTick_Handler(void)
{
	if(xTaskGetSchedulerState()!=taskSCHEDULER_NOT_STARTED)//如果开启了调度
	{
		xPortSysTickHandler();
	}
}

/******************************************************************************/
/*                 STM32F10x Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f10x_xx.s).                                            */
/******************************************************************************/

/**
  * @brief  This function handles PPP interrupt request.
  * @param  None
  * @retval None
  */
/*void PPP_IRQHandler(void)
{
}*/

/**
  * @简要：USART1中断函数
  * @参数：无
  * @注意：此函数为中断函数，无需调用，中断触发后自动执行
  *        函数名为预留的指定名称，可以从启动文件复制
  *        请确保函数名正确，不能有任何差异，否则中断函数将不能进入
  *@返回值 无 
  */
void USART1_IRQHandler(void)
{
	uint8_t data = 0;
	if (USART_GetITStatus(USART1, USART_IT_RXNE) == SET)		
	{
		data = USART_ReceiveData(USART1);
		usart1_receive_callback(data);			
		USART_ClearITPendingBit(USART1, USART_IT_RXNE);																	
	}
}

/**
  * @brief  USART2 中断服务函数 — ESP8266 无线模块接收
  * @note   每收到一个字节触发一次。
  *         数据累积到 wireless_receive_callback() 的缓冲区，
  *         当检测到完整帧（\r\n 结尾），释放信号量通知 Wireless_Rx_Task。
  * @param  None
  * @retval None
  */
void USART2_IRQHandler(void)
{
	uint8_t data = 0;
	BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if (USART_GetITStatus(USART2, USART_IT_RXNE) == SET)
    { 
        data = USART_ReceiveData(USART2);

        /* 可选：将 ESP8266 原始数据通过串口1转发调试 */
        // Serial_SendByte(data);

        /* 喂入无线模块接收缓冲区 */
        wireless_receive_callback(data);

        /* 检测到完整帧 → 释放信号量唤醒 Wireless_Rx_Task */
        if (WirelessStatus.receiveDataFlag)
        {
            xSemaphoreGiveFromISR(wireless_rx_sem, &xHigherPriorityTaskWoken);
        }

        // 清除中断挂起位（如果前面没有读取DR，这里必须显式清除）
        USART_ClearITPendingBit(USART2, USART_IT_RXNE);

        /* 如有更高优先级任务就绪，触发上下文切换 */
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

/**
  * @}
  */ 


/******************* (C) COPYRIGHT 2011 STMicroelectronics *****END OF FILE****/
