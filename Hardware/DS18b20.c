#include "DS18b20.h"

// float temp_value = 0;


// GPIO输入模式配置
void DQ_IN1(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(DS18B20_1_GPIO_RCC, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = DS18B20_1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode   = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed  = GPIO_Speed_2MHz;
    GPIO_Init(DS18B20_1_GPIO, &GPIO_InitStructure);
}

// GPIO输出模式配置（开漏输出）
void DQ_OUT1(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(DS18B20_1_GPIO_RCC, ENABLE);
    GPIO_InitStructure.GPIO_Pin   = DS18B20_1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode   = GPIO_Mode_Out_OD;
    GPIO_InitStructure.GPIO_Speed  = GPIO_Speed_2MHz;
    GPIO_Init(DS18B20_1_GPIO, &GPIO_InitStructure);
}

// 复位DS18B20
void DS18B20_Rst1(void)
{
    DQ_OUT1();          // 设置为输出
    DQ_CLR1;            // 拉低总线
    Delay_us(750);       // 维持750us
    DQ_SET1;            // 释放总线
    Delay_us(15);        // 等待15us
}

// 检查DS18B20是否存在
// 返回0：存在，1：不存在
uint8_t DS18B20_Check1(void)
{
    uint8_t retry = 0;
    DQ_IN1();           // 设置为输入
    while (DQ_R1 && retry < 200)  // 等待总线被拉低（存在脉冲）
    {
        retry++;
        Delay_us(1);
    }
    if (retry >= 200) return 1;

    retry = 0;
    while (!DQ_R1 && retry < 240) // 等待总线被释放（存在脉冲结束）
    {
        retry++;
        Delay_us(1);
    }
    if (retry >= 240) return 1;
    return 0;
}

// 读取一位数据
uint8_t DS18B20_Read_Bit1(void)
{
    uint8_t data;
    DQ_OUT1();
    DQ_SET1;
    Delay_us(2);
    DQ_CLR1;
    DQ_IN1();
    Delay_us(12);
    if (DQ_R1) data = 1;
    else data = 0;
    Delay_us(50);
    return data;
}

// 读取一个字节
uint8_t DS18B20_Read_Byte1(void)
{
    uint8_t i, j, dat = 0;
    for (i = 1; i <= 8; i++)
    {
        j = DS18B20_Read_Bit1();
        dat = (j << 7) | (dat >> 1);  // 低位在前
    }
    return dat;
}

// 写入一个字节
void DS18B20_Write_Byte1(uint8_t dat)
{
    uint8_t j;
    uint8_t testb;
    DQ_OUT1();
    for (j = 1; j <= 8; j++)
    {
        testb = dat & 0x01;
        dat = dat >> 1;
        if (testb)  // 写1
        {
            DQ_CLR1;
            Delay_us(2);
            DQ_SET1;
            Delay_us(60);
        }
        else        // 写0
        {
            DQ_CLR1;
            Delay_us(60);
            DQ_SET1;
            Delay_us(2);
        }
    }
}

// 启动温度转换
void DS18B20_Start1(void)
{
    DS18B20_Rst1();
    DS18B20_Check1();
    DS18B20_Write_Byte1(0xCC);   // 跳过ROM
    DS18B20_Write_Byte1(0x44);   // 启动转换
}

// 初始化DS18B20
// 返回0：成功，1：失败
uint8_t DS18B20_Init1(void)
{
    uint8_t res = 0;
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(DS18B20_1_GPIO_RCC, ENABLE);
    GPIO_InitStructure.GPIO_Pin = DS18B20_1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DS18B20_1_GPIO, &GPIO_InitStructure);
    GPIO_SetBits(DS18B20_1_GPIO, DS18B20_1_GPIO_PIN);

    DS18B20_Rst1();
    res = DS18B20_Check1();

    // 可选的初次读取（可保留或删除，此处保留原逻辑）
    DS18B20_Get_Temp1();

    return res;
}

// 获取温度值（返回温度*10，例如235表示23.5℃）
float DS18B20_Get_Temp1(void)
{
    uint8_t TL, TH;
    short tem;
    uint8_t temp_flag;   // 1为正，0为负

    DS18B20_Start1();                       // 启动转换
    Delay_ms(750);
    DS18B20_Rst1();                         // 复位
    DS18B20_Check1();                        // 检查存在
    DS18B20_Write_Byte1(0xCC);                // 跳过ROM
    DS18B20_Write_Byte1(0xBE);                // 读取暂存器

    TL = DS18B20_Read_Byte1();                 // 读低字节
    TH = DS18B20_Read_Byte1();                 // 读高字节

    if (TH > 7)   // 温度为负
    {
        TH = ~TH;
        TL = ~TL;
        temp_flag = 0;
    }
    else
    {
        temp_flag = 1;
    }

    tem = TH;               // 高8位
    tem <<= 8;
    tem += TL;              // 合并为16位整数

    // 转换为实际温度（0.625 = 1/1.6，原代码中加了5，可能是为了校准，保留原逻辑）
    tem = (double)tem * 0.625;
     // 转换为实际温度（除以10）
    float temperature;
    if (temp_flag)
        temperature = tem / 10.0f;
    else
        temperature = -tem / 10.0f;
    // temp_value = roundf(temperature * 100) / 100;
    return roundf(temperature * 100) / 100;
}

/* 将 DS18B20_Get_Temp1 拆分成两部分, 中间的延时在实际调用处添加, 使用vtaskdelay */

/**
 * @brief  触发 DS18B20 温度转换（仅启动转换）
 * @note   
 *         内部仅包含 ~1ms 的 OneWire 位操作，调用时需 vTaskSuspendAll() 保护。
 * @param  无
 * @retval 无
 */
void DS18B20_Trigger_Conversion1(void)
{
    DS18B20_Start1();   // 复位 → 检查存在 → 发 Skip ROM(0xCC) → 发 Convert T(0x44)
}

/**
 * @brief  读取 DS18B20 温度值（不含启动转换和等待）
 * @note   内部仅包含 ~2ms 的 OneWire 位操作，调用时需 vTaskSuspendAll() 保护。
 * @param  无
 * @retval float 温度值（℃）
 */
float DS18B20_Read_Temperature1(void)
{
    uint8_t TL, TH;
    short tem;
    uint8_t temp_flag;   // 1 为正，0 为负

    /* ---- OneWire 读时序（~2ms，不可被打断）---- */
    DS18B20_Rst1();                         // 复位
    DS18B20_Check1();                       // 检查存在
    DS18B20_Write_Byte1(0xCC);              // 跳过 ROM
    DS18B20_Write_Byte1(0xBE);              // 读取暂存器

    TL = DS18B20_Read_Byte1();              // 读低字节
    TH = DS18B20_Read_Byte1();              // 读高字节

    /* ---- 温度计算（纯 CPU 运算，可被打断）---- */
    if (TH > 7)   // 温度为负
    {
        TH = ~TH;
        TL = ~TL;
        temp_flag = 0;
    }
    else
    {
        temp_flag = 1;
    }

    tem = TH;
    tem <<= 8;
    tem += TL;

    tem = (double)tem * 0.625;

     /*
     * DS18B20 12位分辨率，LSB = 0.0625°C
     * 温度值 = 原始16位有符号值 × 0.0625
     */
    float temperature;
    if (temp_flag)
        temperature = (float)tem * 0.0625f;
    else
        temperature = -(float)tem * 0.0625f;
    // float temperature;
    // if (temp_flag)
    //     temperature = tem / 10.0f;
    // else
    //     temperature = -tem / 10.0f;

    return roundf(temperature * 100) / 100;
}
/* ***************************************************************************** */

