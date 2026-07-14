/*
 * @Author: anlan
 * @Date: 2026-05-06 21:59:33
 * @LastEditors: anlan
 * @LastEditTime: 2026-07-14 14:44:27
 * @FilePath: \00 - FreeRTOS工程模板\User\freertos_demo.c
 * @Description:
 * @cutom_string_obkrol:
 * Copyright (C) 2024 anlan. All rights reserved.
 */

#include "freertos_demo.h"

/* 由于 driver_wireless.c 未暴露此宏，在此重新定义（需与驱动中的值完全一致） */
#ifndef ONENET_MQTT_PUB_SET
#define ONENET_MQTT_PUB_SET "AT+MQTTPUB=0,\"$sys/r6h7l7uB5G/dev1/thing/property/set_reply\""
#endif

/* 报警阈值判断 */
volatile float TEMP_TH = 30;//温度高低阈值变量
volatile float SMOKE_TH = 20;//MQ2阈值变量
volatile float CO_TH = 20;//MMQ7一氧化碳阈值

/* 传感器数值全局变量 */
volatile float g_Temp = 0.0f;//温度变量
volatile float g_Smoke = 0.0f;//烟雾变量
volatile float g_Co = 0.0f;//一氧化碳变量
volatile uint8_t g_Fire = 0;//火焰状态变量

/* ==================== 系统状态标志 ==================== */
volatile uint8_t g_alarm_active = 0;  // 0=正常, 1=报警中（Sensor_Task 写入，Alarm/Display 读取）

/* 用于缓冲区数据访问控制的互斥量句柄 */
SemaphoreHandle_t sensor_mutex; // 保护传感器数据g_Temp...
SemaphoreHandle_t threshold_mutex; // 保护阈值 TEMP_TH/SMOKE_TH/CO_TH
SemaphoreHandle_t oled_mutex; // 保护 OLED I2C 总线
SemaphoreHandle_t printf_mutex; // 保护 串口1输出
SemaphoreHandle_t wireless_rx_sem;    // 二值信号量：USART2 ISR → Wireless_Rx_Task
SemaphoreHandle_t uart2_mutex; //防止Cloud_Task 和 Command_Task 竞争使用串口2
QueueHandle_t     command_queue;      // 队列：Wireless_Rx → Command_Task 指令传递

/* ---- OneNET 数据结构体（定义在 driver_wireless.c）---- */
/* 注：temp/smoke/CO/flame/temp_scope/smoke_scope/co_scope
    *     是 driver_wireless.c 中定义的 OneNET_MQTT_Data 全局变量 */
extern OneNET_MQTT_Data temp, smoke, CO, flame;
extern OneNET_MQTT_Data temp_scope, smoke_scope, co_scope;

/* 开始任务句柄定义 */
#define START_TASK_STACK 128
#define START_TASK_PRIORITY 1
TaskHandle_t Start_Task_Handle;
void Start_Task(void *pvParameters);

/* 报警判断任务句柄定义 ************************/
#define ALARM_TASK_STACK 128
#define ALARM_TASK_PRIORITY 5
TaskHandle_t Alarm_Task_Handle;
void Alarm_Task(void *pvParameters);
/**********************************************/

/* 传感器读取任务句柄定义 ***********************/
#define SENSOR_TASK_STACK 128
#define SENSOR_TASK_PRIORITY 4
TaskHandle_t Sensor_Task_Handle;
void Sensor_Task(void *pvParameters);
/**********************************************/

/* OLED显示任务句柄定义 ************************/
#define DISPLAY_TASK_STACK 128
#define DISPLAY_TASK_PRIORITY 3
TaskHandle_t Display_Task_Handle;
void Display_Task(void *pvParameters);
/**********************************************/

/* 云端数据上报任务句柄定义 *********************/
#define CLOUD_TASK_STACK 256
#define CLOUD_TASK_PRIORITY 3
TaskHandle_t Cloud_Task_Handle;
void Cloud_Task(void *pvParameters);
/**********************************************/

/* 串口解析和云端指令处理任务句柄定义 ************/
#define COMMAND_TASK_STACK 256
#define COMMAND_TASK_PRIORITY 4
TaskHandle_t Command_Task_Handle;
void Command_Task(void *pvParameters);
/**********************************************/

/* ESP8266接收数据任务句柄定义 ******************/
#define WRIELESS_RX_TASK_STACK 192
#define WRIELESS_RX_TASK_PRIORITY 1
TaskHandle_t Wrieless_Rx_Task_Handle;
void Wrieless_Rx_Task(void *pvParameters);
/**********************************************/

void freertos_start(void)
{
/***** 创建互斥信号量,创建成功会主动释放一次信号量 ********************************/
    /* 保护 g_temp/g_smoke/g_co/g_fire */
    sensor_mutex = xSemaphoreCreateMutex();
    if (sensor_mutex == NULL)
    {
        printf("sensor_mutex互斥信号量创建失败...\r\n");
    }

    /* 保护阈值 TEMP_TH/SMOKE_TH/CO_TH */
    threshold_mutex = xSemaphoreCreateMutex();
    if (threshold_mutex == NULL)
    {
        printf("threshold_mutex互斥信号量创建失败...\r\n");
    }

    /* 保护 OLED（I2C 不能并发） */
    oled_mutex = xSemaphoreCreateMutex();
    if (oled_mutex == NULL)
    {
        printf("oled_mutex互斥信号量创建失败...\r\n");
    }

    /* 保护 USART1 输出 */
    printf_mutex = xSemaphoreCreateMutex();
    if (printf_mutex == NULL)
    {
        printf("printf_mutex互斥信号量创建失败...\r\n");
    }

    /* 串口2保护 */
    uart2_mutex = xSemaphoreCreateMutex();
    if (uart2_mutex == NULL)
    {
        printf("uart2_mutex互斥信号量创建失败...\r\n");
    }

/* ========== 创建二进制信号量（USART2 ISR → Wireless_Rx_Task）========== */
    wireless_rx_sem = xSemaphoreCreateBinary();
    if (wireless_rx_sem == NULL) {
        printf("wireless_rx_sem 信号量创建失败...\r\n");
    }

/* ========== 创建指令队列（Wireless_Rx → Command_Task）========== */
    /* 队列深度 4，每项最大 256 字节（JSON 指令数据） */
    command_queue = xQueueCreate(4, 256);
    if (command_queue == NULL) {
        printf("command_queue 队列创建失败...\r\n");
    }

    /* 创建起始任务 */
    xTaskCreate((TaskFunction_t)Start_Task,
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

    /* 创建报警判断任务 */
    xTaskCreate((TaskFunction_t) Alarm_Task,
                (char*) "Alarm_Task",
                (configSTACK_DEPTH_TYPE) ALARM_TASK_STACK,
                (void *) NULL,
                (UBaseType_t) ALARM_TASK_PRIORITY,
                (TaskHandle_t *) &Alarm_Task_Handle
    );

    /* 创建传感器采集任务 */
    xTaskCreate((TaskFunction_t) Sensor_Task,
                (char*) "Sensor_Task",
                (configSTACK_DEPTH_TYPE) SENSOR_TASK_STACK,
                (void *) NULL,
                (UBaseType_t) SENSOR_TASK_PRIORITY,
                (TaskHandle_t *) &Sensor_Task_Handle
    );

    /* 创建OLED显示任务 */
    xTaskCreate((TaskFunction_t) Display_Task,
                (char*) "Display_Task",
                (configSTACK_DEPTH_TYPE) DISPLAY_TASK_STACK,
                (void *) NULL,
                (UBaseType_t) DISPLAY_TASK_PRIORITY,
                (TaskHandle_t *) &Display_Task_Handle
    );

    /* 创建数据上报任务 */
    xTaskCreate((TaskFunction_t) Cloud_Task,
                (char*) "Cloud_Task",
                (configSTACK_DEPTH_TYPE) CLOUD_TASK_STACK,
                (void *) NULL,
                (UBaseType_t) CLOUD_TASK_PRIORITY,
                (TaskHandle_t *) &Cloud_Task_Handle
    );

    /* 创建串口与云端指令处理任务 */
    xTaskCreate((TaskFunction_t) Command_Task,
                (char*) "Command_Task",
                (configSTACK_DEPTH_TYPE) COMMAND_TASK_STACK,
                (void *) NULL,
                (UBaseType_t) COMMAND_TASK_PRIORITY,
                (TaskHandle_t *) &Command_Task_Handle
    );

    /* 创建ESP8266接收数据处理任务 */
    xTaskCreate((TaskFunction_t) Wrieless_Rx_Task,
                (char*) "Wrieless_Rx_Task",
                (configSTACK_DEPTH_TYPE) WRIELESS_RX_TASK_STACK,
                (void *) NULL,
                (UBaseType_t) WRIELESS_RX_TASK_PRIORITY,
                (TaskHandle_t *) &Wrieless_Rx_Task_Handle
    );

    /* ========== 绘制 OLED 初始静态布局（仅一次）========== */
    /* 第一行：温度 */
    OLED_ShowChinese_14(0, 0, "温度");
    OLED_ShowString(30, 0, ": ", OLED_8X16);
    OLED_ShowString(40, 0, "00.0", OLED_8X16);
    OLED_ShowChinese_14(82, 0, "℃");

    /* 第二行：烟雾 */
    OLED_ShowChinese_14(0, 17, "烟雾");
    OLED_ShowString(30, 17, ": ", OLED_8X16);
    OLED_ShowString(40, 17, "000", OLED_8X16);
    OLED_ShowString(88, 14, "ppm", OLED_8X16);

    /* 第三行：一氧化碳 */
    OLED_ShowString(0, 32, "C O", OLED_8X16);
    OLED_ShowString(30, 32, ": ", OLED_8X16);
    OLED_ShowString(40, 32, "000 ", OLED_8X16);
    OLED_ShowString(88, 30, "ppm", OLED_8X16);

    /* 第四行：火焰状态 */
    OLED_ShowChinese_14(0, 50, "火焰");
    OLED_ShowString(30, 50, ": ", OLED_8X16);
    OLED_ShowChinese_14(40, 50, "正常");

    /* 更新屏幕 */
    OLED_Update();

    /* 退出临界区 */
    taskEXIT_CRITICAL();

    /* 任务创建完毕，删除自身 */
    vTaskDelete(NULL);
}

/**
 * @brief 报警任务
 * @param pvParameters 任务参数（未使用）
 * @note 事件驱动：用ulTaskNotifyTake()等待 Sensor_Task 的通知 → 100ms 周期翻转 LED/蜂鸣器
 *       报警持续直到 g_alarm_active 被 Sensor_Task 清零
 */
void Alarm_Task(void *pvParameters)
{
    uint8_t toggle = 0;
    while(1)
    {
        /* 阻塞等待报警通知(Sensor_Task 检测到超阈值时发送任务通知) */
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);// pdTRUE表示获取通知值后清零

        /* 进入报警循环 */
        while(g_alarm_active)
        {
            toggle = !toggle;
            LED(toggle);
            BEEP(toggle);
            vTaskDelay(pdMS_TO_TICKS(100));
        }

        /* 报警解除, 关闭led和蜂鸣器 */
        LED_OFF;
        BEEP_OFF;
    }
}

/**
 * @brief  传感器采集任务
 * @note   周期 3s：采集温度/烟雾/CO/火焰 → 写入全局变量 → 报警判断
 * @warning DS18B20_Get_Temp1() 内部有 750ms 忙等待,
 *          使用 vTaskSuspendAll() 挂起调度器防止 OneWire 时序被打断,
 *          但不禁用中断（SysTick 继续运行）
 */
void Sensor_Task(void *pvParameters)
{
    float temp_local;
    float smoke_local;
    float co_local;
    uint8_t fire_local = 0;
    uint8_t alarm_now = 0;

    while(1)
    {
        /* 获取温度值, 防止时序被打乱, 先挂起调度器, 执行完成后再恢复 */
        /* ---- 触发 DS18B20 温度转换（位操作 ~1ms，需保护）---- */
        vTaskSuspendAll();
        DS18B20_Trigger_Conversion1();
        xTaskResumeAll();

        /* ---- 等待转换完成（≥750ms），同时让出 CPU ---- */
        vTaskDelay(pdMS_TO_TICKS(750));

        /* ---- 读回温度值（位操作 ~2ms，需保护）---- */
        vTaskSuspendAll();
        temp_local = DS18B20_Read_Temperature1();
        xTaskResumeAll();

        /* 获取烟雾浓度 */
        smoke_local = MQ2_GetData_PPM();

        /* 获取一氧化碳浓度 */
        co_local = MQ7_GetData_PPM();

        /* 获取火焰状态 */
        fire_local = IR_FireData_Debounce();

        /* ---- 更新全局变量（互斥量保护）---- */
        if (xSemaphoreTake(sensor_mutex, pdMS_TO_TICKS(100)) == pdTRUE)
        {
            g_Temp    = temp_local;
            g_Smoke   = smoke_local;
            g_Co      = co_local;
            g_Fire    = fire_local;
            xSemaphoreGive(sensor_mutex);// 释放互斥量
        }

        /* ---- 报警判断 ---- */
        /* 读取阈值（threshold_mutex 保护，因为云端可能修改） */
        float t_th, s_th, c_th;
        if (xSemaphoreTake(threshold_mutex, pdMS_TO_TICKS(50)) == pdTRUE)
        {
            t_th  = TEMP_TH;
            s_th  = SMOKE_TH;
            c_th  = CO_TH;
            xSemaphoreGive(threshold_mutex);// 释放互斥量
        }
        else
        {
            /* 获取失败则使用默认值*/
            t_th = 30; s_th = 20; c_th = 20;
        }

        alarm_now = (temp_local > t_th)
                 || (smoke_local > s_th)
                 || (co_local > c_th)
                 || (fire_local == 1);

        /* ---- 更新报警状态 & 通知 Alarm_Task ---- */
        if (alarm_now && !g_alarm_active)
        {
            /* 正常 → 报警 的跳变沿：通知报警任务 */
            g_alarm_active = 1;
            xTaskNotifyGive(Alarm_Task_Handle);
        }
        else if (!alarm_now && g_alarm_active)
        {
            /* 报警 → 正常：清除标志 */
            g_alarm_active = 0;
        }
        /* alarm_now == g_alarm_active 时无需操作 */

        /* ---- 等待下一个采集周期 ---- */
        vTaskDelay(pdMS_TO_TICKS(3000));  // 每 3 秒采集一次
    }
}

/**
 * @brief 显示任务函数
 * @param pvParameters 任务参数（未使用）
 * @note 该任务只从全局变量读取数据，负责显示传感器数据和报警状态
 * 报警判断由 Sensor_Task 负责
 * 云端上报由 Cloud_Task 负责
 * 根据 g_alarm_active 决定显示"正常"还是"报警"
 * oled_mutex 保护所有 OLED 操作
 * sensor_mutex 保护传感器数据读取
 */
void Display_Task(void *pvParameters)
{
    float   temp_disp;
    float   smoke_disp;
    float   co_disp;
    uint8_t fire_disp;
    uint8_t alarm_disp;
    while(1) // 无限循环任务
    {
        /* 读取传感器数据(sensor_mutex互斥量保护) */
        /* 最大延时300个TICK */
        if(xSemaphoreTake(sensor_mutex, pdMS_TO_TICKS(300)) == pdTRUE)
        {
            temp_disp  = g_Temp;
            smoke_disp = g_Smoke;
            co_disp    = g_Co;
            fire_disp  = g_Fire;
            xSemaphoreGive(sensor_mutex); /* 释放互斥量 */
        }
        else
        {
            /* 获取失败则跳出本次刷新, 等待下一周期 */
            vTaskDelay(pdMS_TO_TICKS(500));
            /* 延时结束后从这一行开始执行, 会跳过数据读取
             * 使用continue可以立马结束后续代码, 从while处重新开始执行 
             */
            continue;
        }

        /* 读取报警状态 */
        alarm_disp = g_alarm_active;

        /* 更新 OLED */
		if (xSemaphoreTake(oled_mutex, pdMS_TO_TICKS(100)) == pdTRUE)
		{
			/********* 温度值显示 **************************************************/
			OLED_ClearArea(40, 0, 42, 16);//清空特定区域
			OLED_ShowFloatNum(40, 0, temp_disp, 2, 1, OLED_8X16);//显示温度
            /* 温度状态显示判断 */
            if(alarm_disp && (temp_disp > TEMP_TH))
            {
                // 清除原"℃"区域
                OLED_ClearArea(82, 0, 28, 16);
                OLED_ShowChinese_14(82, 0, "报警");
            }
            else
            {
                OLED_ClearArea(82, 0, 28, 16);
                OLED_ShowChinese_14(82, 0, "℃");
            }

			/********* 烟雾浓度值显示 **************************************************/
			OLED_ClearArea(40, 17, 56, 16);//清空特定区域
			OLED_ShowFloatNum(40, 17, smoke_disp, 2, 2, OLED_8X16);//显示烟雾浓度
            /* 烟雾状态显示判断 */
            if(alarm_disp && (smoke_disp > SMOKE_TH))
            {
                // 清除原“ppm”区域
                OLED_ClearArea(88, 17, 28, 16); 
                OLED_ShowChinese_14(88, 17, "报警");
            }
            else
            {
                OLED_ClearArea(88, 17, 28, 16); 
                OLED_ShowString(88, 14, "ppm", OLED_8X16);
            }

			/********* 一氧化碳浓度值显示 **************************************************/
			OLED_ClearArea(40, 32, 56, 16);//清空特定区域
			OLED_ShowFloatNum(40, 32, co_disp, 2, 2, OLED_8X16);//显示CO浓度
            /* 一氧化碳状态显示判断 */
            if(alarm_disp && (co_disp > CO_TH))
            {
                // 清除原“ppm”区域
                OLED_ClearArea(88, 30, 28, 16);
                OLED_ShowChinese_14(88, 32, "报警");
            }
            else
            {
                OLED_ClearArea(88, 32, 28, 16);
                OLED_ShowString(88, 30, "ppm", OLED_8X16);
            }

			/********* 火焰状态显示 **************************************************/
			if(alarm_disp && (fire_disp == 1))//检测到高电平
			{
				OLED_ClearArea(40, 50, 28, 16);
                OLED_ShowChinese_14(40, 50, "报警");
			}
			else
			{
				OLED_ClearArea(40, 50, 28, 16);
                OLED_ShowChinese_14(40, 50, "正常");
			}

			OLED_Update();// 更新屏幕

            /* 释放oled_mutex互斥量 */
            xSemaphoreGive(oled_mutex);
        }
		
        /* 每500毫秒刷新一次 */
        vTaskDelay(pdMS_TO_TICKS(500));
    }
}

/**
 * @brief  云端数据上报任务
 * @note   周期 3s：读取传感器数据 → 更新 OneNET 数据结构 → MQTT 发布
 * @warning wireless_publish_data() 内部有 AT 指令交互（含数百 ms Delay）,
 *          本任务优先级 3 与 Display_Task 同级，时间片轮转不会饿死 Display_Task
 */
void Cloud_Task(void *pvParameters)
{
    /* 等待无线模块初始化完成 */
    vTaskDelay(pdMS_TO_TICKS(5000));

    while(1)
    {
        /* 更新 OneNET 数据结构体（定义在 driver_wireless.c）*/
        if(xSemaphoreTake(sensor_mutex, pdMS_TO_TICKS(200)) == pdTRUE)
        {
            temp.value.float_value  = g_Temp;
            smoke.value.float_value = g_Smoke;
            CO.value.float_value    = g_Co;
            flame.value.bool_value  = g_Fire;
            xSemaphoreGive(sensor_mutex);
        }
        else
        {
            /* 读取失败则延时进入延时 */
            vTaskDelay(pdMS_TO_TICKS(3000));
            /* 延时结束后回到头部重新读取 */
            continue;
        }
        
        /* 同步阈值到 OneNet 结构体 */
        if(xSemaphoreTake(threshold_mutex, pdMS_TO_TICKS(50)) == pdTRUE)
        {
            temp_scope.value.int_value  = (int16_t)TEMP_TH;
            smoke_scope.value.int_value = (int16_t)SMOKE_TH;
            co_scope.value.int_value    = (int16_t)CO_TH;
            xSemaphoreGive(threshold_mutex);
        }

        /* ---- 错误状态检查（必要时打印日志）---- */
        if (WirelessStatus.error_code != 0)// 非0表示发生了错误
        {
            if (xSemaphoreTake(printf_mutex, pdMS_TO_TICKS(50)) == pdTRUE)
            {
                // 无线通信错误处理函数, 根据error_code的位判断是哪种错误
                wireless_system_handler();
                xSemaphoreGive(printf_mutex);
            }
        }

        /* ---- MQTT 发布 ---- */
        /* 判断连接是否出错 ==0 表示连接成功 */
        if ((WirelessStatus.error_code & ERROR_MQTT_CONNECT) == 0)
        {
            /* 开始数据上报云平台 */
            /* 使用互斥量保护 防止被Command_Task中的wireless_publish_data打断 */
            if (xSemaphoreTake(uart2_mutex, pdMS_TO_TICKS(3000)) == pdTRUE) {
                wireless_publish_data();
                xSemaphoreGive(uart2_mutex);
            }
        }

        /* ---- 等待下个上报周期 ---- */
        vTaskDelay(pdMS_TO_TICKS(3000));  // 每 3 秒上报一次
    }
}

/**
 * @brief  云端指令处理任务
 * @note   从 command_queue 接收 JSON → 解析 → 更新阈值 → 回复云端 → 发布
 *
 *         处理链路：
 *           xQueueReceive()                       — 阻塞等待指令
 *             → wireless_receiver_command_extract() — cJSON 解析，填充 OneNET 结构体
 *             → 更新 Temp_TH / MQ2_TH / MQ7_TH     — threshold_mutex 保护
 *             → wireless_publish_data()            —上报
 *             → wireless_receive_command_respond()  — 向 OneNET 回复 200 OK
 */
void Command_Task(void *pvParameters)
{
    /* 数据缓冲区, 存放云端下发数据 */
    static char json_buffer[256];
    uint32_t    cmd_id;
    BaseType_t  ret;
    // static char reply_cmd[256];   // 用于构造回复AT指令
    while(1)
    {
        /* === 阻塞等待指令（队列为空时让出 CPU）=== */
        ret = xQueueReceive(command_queue, json_buffer, portMAX_DELAY);
        if (ret != pdTRUE)
            continue;

        /* === 提取指令 ID（用于回复）=== */
        cmd_id = wireless_get_command_id(json_buffer);
        if (cmd_id == 0xFFFFFFFF)
        {
            /* JSON 解析失败，跳过本条指令 */
            if (xSemaphoreTake(printf_mutex, pdMS_TO_TICKS(50)) == pdTRUE)
            {
                printf("[Command] ERROR: invalid JSON, skipping\r\n");
                xSemaphoreGive(printf_mutex);
            }
            continue;
        }

        /* === 解析 JSON → 更新 OneNET 结构体 === */
        /*
         * wireless_receiver_command_extract() 内部：
         *   cJSON_Parse(json_buffer)
         *     → 提取 params.temp        → temp.value.float_value
         *     → 提取 params.flame       → flame.value.bool_value
         *     → 提取 params.smoke       → smoke.value.float_value
         *     → 提取 params.CO          → CO.value.float_value
         *     → 提取 params.temp_scope  → temp_scope.value.int_value
         *     → 提取 params.smoke_scope → smoke_scope.value.int_value
         *     → 提取 params.co_scope    → co_scope.value.int_value
         */
        wireless_receiver_command_extract(json_buffer);

        /* === 更新全局阈值变量（互斥量保护）=== */
        if (xSemaphoreTake(threshold_mutex, pdMS_TO_TICKS(100)) == pdTRUE)
        {
            TEMP_TH   = (float)temp_scope.value.int_value;
            SMOKE_TH  = (float)smoke_scope.value.int_value;
            CO_TH     = (float)co_scope.value.int_value;

            if (xSemaphoreTake(printf_mutex, pdMS_TO_TICKS(50)) == pdTRUE)
            {
                printf("[Command] Thresholds updated: "
                       "Temp=%.0f Smoke=%.0f CO=%.0f\r\n",
                       (double)TEMP_TH, (double)SMOKE_TH, (double)CO_TH);
                xSemaphoreGive(printf_mutex);
            }

            xSemaphoreGive(threshold_mutex);
        }
        /* === 发送回复 + 上报最新阈值 === */
        if (xSemaphoreTake(uart2_mutex, pdMS_TO_TICKS(3000)) == pdTRUE)
        {
            wireless_receive_command_respond(cmd_id, 200, "success");  // 用原始函数, 50ms 即完成
            wireless_publish_data();                                    // 上报更新后的阈值
            xSemaphoreGive(uart2_mutex);
        }  
    }
}

/**
 * @brief  ESP8266 无线接收处理任务
 * @note   1. 信号量 wireless_rx_sem 阻塞等待 USART2 中断释放的信号量
 *         2. 调用 wireless_receive_data_handler() 处理 WIFI/MQTT 状态
 *         3. 检查是否收到 OneNET 属性设置指令
 *              → 是：提取 JSON 副本 → 发送到 command_queue
 *              → 否：跳过
 *         4. 清空接收缓冲区
 */
void Wrieless_Rx_Task(void *pvParameters)
{
    char *json_src;              /* 指向 W_RxBuffer 内部的 JSON 指针 */
    char  json_copy[256];        /* JSON 副本（队列传递用） */
    BaseType_t queue_ret;

    while(1)
    {
        /* 阻塞等待 ESP8266 收到完整一帧数据 */
        if(xSemaphoreTake(wireless_rx_sem, portMAX_DELAY) != pdTRUE)
        {
            continue;
        }

        /* === 处理 WIFI / MQTT 连接状态变更 === */
        wireless_receive_data_handler();

        /* === 检查是否为 OneNET 属性设置指令 === */
        json_src = wireless_get_command_json();

        if(json_src != NULL)
        {
            /* 复制 JSON 数据（必须在 wireless_clear_buffer() 之前） */
            strncpy(json_copy, json_src, sizeof(json_copy) - 1);
            json_copy[sizeof(json_copy)-1] = '\0';

            /* 投递到 Command_Task 处理 */
            queue_ret = xQueueSend(command_queue, json_copy, pdMS_TO_TICKS(100));

            if(queue_ret != pdTRUE)
            {
                /* 队列满（Command_Task 来不及处理），丢弃本条指令 */
                if (xSemaphoreTake(printf_mutex, pdMS_TO_TICKS(50)) == pdTRUE)
                {
                    printf("[WirelessRx] WARNING: command_queue full, "
                           "dropping command\r\n");
                    xSemaphoreGive(printf_mutex);
                }
            }
        }

        /* === 清空缓冲区以及标志位，准备接收下一帧 === */
        /* 在清空数组的时候 串口2中断可能会同时写入 所以增加临界区保护 */
        /* 要注意串口2的中断优先级必须在FreeRTOS的中断管理范围内 */
        taskENTER_CRITICAL();
        wireless_clear_buffer();
        WirelessStatus.receiveDataFlag = 0; 
        taskEXIT_CRITICAL();
    }
}

/**
 * @brief  栈溢出钩子函数（configCHECK_FOR_STACK_OVERFLOW = 1 时必须提供）
 */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    /* 栈溢出时进入死循环，调试器可在此设断点 */
    printf("!!! STACK OVERFLOW: %s !!!\r\n", pcTaskName);
    taskDISABLE_INTERRUPTS();
    while (1) { }
}

