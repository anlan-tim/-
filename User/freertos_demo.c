/*
 * @Author: anlan
 * @Date: 2026-05-06 21:59:33
 * @LastEditors: anlan
 * @LastEditTime: 2026-06-18 00:09:52
 * @FilePath: \00 - FreeRTOS工程模板\User\freertos_demo.c
 * @Description:
 * @cutom_string_obkrol:
 * Copyright (C) 2024 anlan. All rights reserved.
 */

#include "freertos_demo.h"
#include "stm32f10x.h"
#include "led.h"
#include "OLED.h"
#include "usart.h"
#include "DS18B20.h"

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"


/* 传感器数值全局变量 */
// volatile float g_temp = 0.0f;

/* 开始任务句柄定义 */
#define START_TASK_STACK 256
#define START_TASK_PRIORITY 1
TaskHandle_t Start_Task_Handle;
void Start_Task(void *pvParameters);

/* OLED显示任务句柄定义 */
#define DISPLAY_TASK_STACK 256
#define DISPLAY_TASK_PRIORITY 3
TaskHandle_t Display_Task_Handle;
void Display_Task(void *pvParameters);

/* 传感器读取任务句柄定义 */
#define SENSOR_TASK_STACK 256
#define SENSOR_TASK_PRIORITY 2
TaskHandle_t Sensor_Task_Handle;
void Sensor_Task(void *pvParameters);

/* LED闪烁任务句柄定义 */
// #define LEDFLASHING_TASK_STACK 256
// #define LEDFLASHING_TASK_PRIORITY 4
// TaskHandle_t LedFlashing_Task_Handle;
// void LedFlashing_Task(void *pvParameters);

QueueHandle_t uart_queue;// 队列句柄
volatile extern UART_TypeDef Uart1;
/* 独立的数据副本缓冲区，避免 ISR 和任务之间竞争共享 buffer */
static uint8_t uart_data_copy[RX1_BUFFER_SIZE];

void freertos_start(void)
{
    /* 动态创建队列 */
    uart_queue = xQueueCreate(1, sizeof(char *));
    if(uart_queue == NULL)
    {
        printf("uart_queue队列创建失败\r\n");
        // printf("uart_queue_0000\r\n");
    }else{
        printf("uart_queue队列创建成功!!!!\r\n");
        // printf("uart_queue_1111!!!!\r\n");
    }

    /* 创建起始任务 */
    xTaskCreate(
                (TaskFunction_t)Start_Task,
                (char *)"Start_Task",
                (uint32_t)START_TASK_STACK,
                (void *)NULL,
                (UBaseType_t)START_TASK_PRIORITY,
                (TaskHandle_t *) &Start_Task_Handle
                );
    /* 启动调度器, 其内部会创建一个空闲任务, 任务优先级为0 */
    vTaskStartScheduler();
}


void Start_Task(void *pvParameters)
{
    taskENTER_CRITICAL();
    /* 创建OLED显示任务 */
    xTaskCreate((TaskFunction_t) Display_Task,
                (char*) "Display_Task",
                (configSTACK_DEPTH_TYPE) DISPLAY_TASK_STACK,
                (void *) NULL,
                (UBaseType_t) DISPLAY_TASK_PRIORITY,
                (TaskHandle_t *) &Display_Task_Handle
        );
//    printf("Display_Task run...\r\n");
    /* 创建传感器采集任务 */
    xTaskCreate((TaskFunction_t) Sensor_Task,
                (char*) "Sensor_Task",
                (configSTACK_DEPTH_TYPE) SENSOR_TASK_STACK,
                (void *) NULL,
                (UBaseType_t) SENSOR_TASK_PRIORITY,
                (TaskHandle_t *) &Sensor_Task_Handle
        );
    /* 创建LED闪烁任务 */
    // xTaskCreate((TaskFunction_t) LedFlashing_Task,
    //             (char*) "LedFlashing_Task",
    //             (configSTACK_DEPTH_TYPE) LEDFLASHING_TASK_STACK,
    //             (void *) NULL,
    //             (UBaseType_t) LEDFLASHING_TASK_PRIORITY,
    //             (TaskHandle_t *) &LedFlashing_Task_Handle
    //     );
    taskEXIT_CRITICAL();
    /* 任务创建完毕，删除自身 */
    vTaskDelete(NULL);
}

/* 实现数据入队 */
void Display_Task(void *pvParameters)
{
    BaseType_t err;
    char *p = (char *)uart_data_copy;
    while(1)
    {
        if(Uart1.RxComplete == 1)
        {
            //先把数据拷贝到独立 buffer，再发送副本的指针
            memcpy(uart_data_copy, (const void *)Uart1.RxBuffer, RX1_BUFFER_SIZE);
            
            // 拷贝完成后立即清理接收缓冲区，准备接收下一帧
            Uart1.RxDataCnt = 0;// 重置计数
            Uart1.RxComplete = 0;// 清除完成标志
            memset((void *)Uart1.RxBuffer, 0x00, RX1_BUFFER_SIZE);

            // 发送【副本】指针，不是原始 buffer 指针

            err = xQueueSend(uart_queue, &p, portMAX_DELAY);
            if(err == pdTRUE)
            {
                printf("uart_queue数据入队成功!!\r\n");
                
            }
        }
       vTaskDelay(100);
    }
}

/* 实现数据出队 */
void Sensor_Task(void *pvParameters)
{
    uint8_t * buff;
    BaseType_t err;
    while(1)
    {
        err = xQueueReceive(uart_queue, &buff, portMAX_DELAY);
        if(err == pdFALSE)
        {
            printf("uart_queue读取失败!!\r\n");
        }
        printf("数据: %s\r\n", (char *)buff);
    }
}

/* 实现大数据出队 */
// void LedFlashing_Task(void *pvParameters)
// {

//     while(1)
//     {

//     }
// }


