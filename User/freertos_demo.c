/*
 * @Author: anlan
 * @Date: 2026-05-06 21:59:33
 * @LastEditors: anlan
 * @LastEditTime: 2026-05-30 14:20:44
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


/* 传感器数值全局变量 */
volatile float g_temp = 0.0f;

/* 开始任务句柄定义 */
#define START_TASK_STACK 256
#define START_TASK_PRIORITY 1
TaskHandle_t Start_Task_Handle;
void Start_Task(void *pvParameters);

/* OLED显示任务句柄定义 */
#define DISPLAY_TASK_STACK 256
#define DISPLAY_TASK_PRIORITY 2
TaskHandle_t Display_Task_Handle;
void Display_Task(void *pvParameters);

/* 传感器读取任务句柄定义 */
#define SENSOR_TASK_STACK 256
#define SENSOR_TASK_PRIORITY 3
TaskHandle_t Sensor_Task_Handle;
void Sensor_Task(void *pvParameters);

/* LED闪烁任务句柄定义 */
#define LEDFLASHING_TASK_STACK 256
#define LEDFLASHING_TASK_PRIORITY 4
TaskHandle_t LedFlashing_Task_Handle;
void LedFlashing_Task(void *pvParameters);

List_t test_list;       //定义测试列表
ListItem_t ListItem1;   //定义测试列表项1
ListItem_t ListItem2;   //定义测试列表项2
ListItem_t ListItem3;   //定义测试列表项3

void freertos_start(void)
{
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
    xTaskCreate((TaskFunction_t) LedFlashing_Task,
                (char*) "LedFlashing_Task",
                (configSTACK_DEPTH_TYPE) LEDFLASHING_TASK_STACK,
                (void *) NULL,
                (UBaseType_t) LEDFLASHING_TASK_PRIORITY,
                (TaskHandle_t *) &LedFlashing_Task_Handle
        );
    taskEXIT_CRITICAL();
    /* 任务创建完毕，删除自身 */
    vTaskDelete(NULL);
}

/* OLED屏幕显示任务函数 */
void Display_Task(void *pvParameters)
{

    while(1)
    {

        LED_ON;
        vTaskDelay(500);
        LED_OFF;
        vTaskDelay(500);

         /******** 第一行：温度 *******************************************************/
//          OLED_ShowChinese_14(0, 0, "温度");
//          OLED_ShowString(30, 0, ": ", OLED_8X16);
//          OLED_ShowFloatNum(40, 0, g_temp, 2, 1, OLED_8X16);
//          OLED_ShowChinese_14(82, 0, "℃");
//          /******** 第二行：烟雾 *******************************************************/
//          OLED_ShowChinese_14(0, 17, "烟雾");
//          OLED_ShowString(30, 17, ": ", OLED_8X16);
//          OLED_ShowString(40, 17, "000", OLED_8X16);
//          OLED_ShowString(88, 14, "ppm", OLED_8X16);
//          /******** 第三行：一氧化碳 ****************************************************/
//          OLED_ShowString(0, 32, "C O", OLED_8X16);
//          OLED_ShowString(30, 32, ": ", OLED_8X16);
//          OLED_ShowString(40, 32, "000 ", OLED_8X16);
//          OLED_ShowString(88, 30, "ppm", OLED_8X16);
//          /******** 第四行：火焰状态 ****************************************************/
//          OLED_ShowChinese_14(0, 50, "火焰");
//          OLED_ShowString(30, 50, ": ", OLED_8X16);
//          OLED_ShowChinese_14(40, 50, "正常");
//  //        g_temp++;
//          OLED_Update();
//          vTaskDelay(3000);

    }
}

void Sensor_Task(void *pvParameters)
{
    vListInitialise(&test_list);        //初始化列表
    vListInitialiseItem(&ListItem1);    //初始化列表项1
    vListInitialiseItem(&ListItem2);    //初始化列表项2
    vListInitialiseItem(&ListItem3);    //初始化列表项3

    ListItem1.xItemValue = 40;
    ListItem2.xItemValue = 60;
    ListItem3.xItemValue = 50;

    /* 打印列表和其他列表项的地址 */
    printf("/******************* 开始打印 ********************/\r\n");
    printf("项目\t\t\t地址\r\n");
    printf("test_list\t\t0x%p\t\r\n", &test_list);
    printf("test_list.pxIndex\t0x%p\t\r\n", test_list.pxIndex);
    printf("test_list.xListEnd\t0x%p\t\r\n", (&test_list.xListEnd));
    printf("ListItem1\t\t0x%p\t\r\n", &ListItem1);
    printf("ListItem2\t\t0x%p\t\r\n", &ListItem2);
    printf("ListItem3\t\t0x%p\t\r\n", &ListItem3);
    printf("/******************* 结束 ********************/\r\n");
    
    /* 打印列表和其他列表项的地址 */
    printf("\r\n/******************* 列表项1插入到列表 ********************/\r\n");
    vListInsert((List_t *    )&test_list, //列表
                (ListItem_t *)&ListItem1  //列表项
    );
    printf("项目\t\t\t\t地址\r\n");
    printf("test_list.xListEnd.pxNext\t0x%p\t\r\n", (test_list.xListEnd.pxNext));
    printf("ListItem1.pxNext\t\t0x%p\t\r\n", (ListItem1.pxNext));
    printf("test_list.xListEnd.pxPrevious\t0x%p\t\r\n", (test_list.xListEnd.pxPrevious));
    printf("ListItem1.pxPrevious\t\t0x%p\t\r\n", (ListItem1.pxPrevious));
    printf("/******************* 结束 ********************/\r\n");

    while(1)
    {

        vTaskDelay(2000);

        // g_temp = DS18B20_Get_Temp1();
        // vTaskDelay(3000);

    }
}

void LedFlashing_Task(void *pvParameters)
{
    // TickType_t time = xTaskGetTickCount();
    while(1)
    {
        vTaskDelay(5000);

    //     LED(1);
    //     vTaskDelay(100);
    //     LED(0);
    //     vTaskDelay(100);

    }
}


