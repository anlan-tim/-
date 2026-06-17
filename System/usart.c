/*
 * @Author: anlan
 * @Date: 2026-06-03 17:52:55
 * @LastEditors: anlan
 * @LastEditTime: 2026-06-17 23:58:29
 * @FilePath: \00 - FreeRTOS工程模板\System\usart.c
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright ? 2024 anlan. All rights reserved.
 */
#include "usart.h"

volatile UART_TypeDef Uart1 = {{0}, 0, 0, 0};

/*
 *PA9(TX) --> RX
 *PA10(RX) --> TX
*/
void Usart1_Init(void)
{
  //使能时钟
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1, ENABLE);//使能时钟A和USART1
  
  /********** PA9_TX *************************************************/
  GPIO_InitTypeDef GPIO_InitStructure;//定义结构体
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;//设置PA9引脚
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP ;//设置输出模式为复用推挽输出
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz ;//设置输出速度为50MHZ
  //初始化函数PIN9↓
  GPIO_Init(GPIOA,&GPIO_InitStructure);//初始化

  /********** PA10_RX *************************************************/
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;//设置PA10引脚
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU ;//设置输出模式为上拉输入
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz ;//设置输出速度为50MHZ
  //初始化函数PIN10↓
  GPIO_Init(GPIOA,&GPIO_InitStructure);//初始化

  /********** USART1 *************************************************/
  USART_InitTypeDef USART_InitStructure; //定义串口结构体
  USART_InitStructure.USART_BaudRate = 115200; //波特率 单位:bit/s
  USART_InitStructure.USART_WordLength = USART_WordLength_8b;//数字帧长度
  USART_InitStructure.USART_Parity = USART_Parity_No; //不使用校验位 
  USART_InitStructure.USART_StopBits = USART_StopBits_1; //停止位
  USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//不使用硬件流控制
  USART_InitStructure.USART_Mode = USART_Mode_Tx|USART_Mode_Rx; //模式为发送+接收
  //初始化串口1
  USART_Init(USART1, &USART_InitStructure); 

  /********** 串口接收中断 *************************************************/
  USART_ITConfig(USART1, USART_IT_RXNE, ENABLE); //使能接收中断
  NVIC_InitTypeDef NVIC_InitStructure; //定义结构体
  NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn; //根据上面的我们所选取的USART1
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 3;//这里选择的是抢占 1
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1; //这里选择的是响应1
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; //使能指定的中断通道
  //初始化函数↓
  NVIC_Init(&NVIC_InitStructure);

  //使能串口1
  USART_Cmd(USART1, ENABLE);
}

/**
  * 函    数：串口1发送一个字节
  * 参    数：Byte 要发送的一个字节
  * 返 回 值：无
  */
void Serial_SendByte(uint8_t Byte)
{
	USART_SendData(USART1, Byte);		//将字节数据写入数据寄存器，写入后USART自动生成时序波形
	while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);	//等待发送完成
	/*下次写入数据寄存器会自动清除发送完成标志位，故此循环后，无需清除标志位*/
}

/**
  * 函    数：串口1发送一个字符串
  * 参    数：String 要发送字符串的首地址
  * 返 回 值：无
  */
void Serial_SendString(char *String)
{
	uint8_t i;
	for (i = 0; String[i] != '\0'; i ++)//遍历字符数组（字符串），遇到字符串结束标志位后停止
	{
		Serial_SendByte(String[i]);		//依次调用Serial_SendByte发送每个字节数据
	}
}

/**
  * 函    数：使用printf需要重定向的底层函数
  * 参    数：保持原始格式即可，无需变动
  * 返 回 值：保持原始格式即可，无需变动
  */
int fputc(int ch, FILE *f)
{
	Serial_SendByte(ch);			//将printf的底层重定向到自己的发送字节函数
	return ch;
}

/**
  * 函    数：串口1接收回调函数
  * 参    数：uint8_t Byte:接收的一个字节
  * 返 回 值：无
  */
void usart1_receive_callback(uint8_t Byte)
{
  //将接收到的字节存入缓冲区
	Uart1.RxBuffer[Uart1.RxDataCnt++] = Byte;   //接收数据转存

  // 检查是否溢出，若溢出则清空缓冲区
	if(Uart1.RxDataCnt >= RX1_BUFFER_SIZE) 	//判断接收数据是否溢出
	{
		memset(Uart1.RxBuffer,0x00,sizeof(Uart1.RxBuffer));	//清除缓存
		Uart1.RxDataCnt = 0;	//下标置0，重新开始接收
    Uart1.RxComplete = 0;
	}				

  //检测到"\r\n"结尾时，打印接收的数据并清空缓冲区
	if((Uart1.RxDataCnt >= 2 && Uart1.RxBuffer[Uart1.RxDataCnt - 2] == '\r' && Uart1.RxBuffer[Uart1.RxDataCnt - 1] == '\n')) //判断结束位
	{
		// Serial_SendString((char *)Uart1.RxBuffer);			//打印接收到的数据
		// memset(Uart1.RxBuffer,0x00,sizeof(Uart1.RxBuffer)); //清空数组
		// Uart1.RxDataCnt = 0;
    Uart1.RxBuffer[Uart1.RxDataCnt - 2] = '\0';  // 把 \r 替换成字符串结束符
    Uart1.RxComplete = 1;  // 标记一帧数据接收完成
	}	
}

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
  * @brief  ESP8266 usart2收发初始化  
            PA2(TX) --> RX
            PA3(RX) --> TX
  */

void Usart2_Init(void)
{
  //使能时钟
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);//使能时钟A
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);//使能时钟USART2
  
  /********** PA2(TX) --> RX *************************************************/
  GPIO_InitTypeDef GPIO_InitStructure;//定义结构体
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;//设置PA2引脚
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP ;//设置输出模式为复用推挽输出
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz ;//设置输出速度为50MHZ
  //初始化函数
  GPIO_Init(GPIOA,&GPIO_InitStructure);//初始化

  /********** PA3(RX) --> TX *************************************************/
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;//设置PA3引脚
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU ;//设置输出模式为上拉输入
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz ;//设置输出速度为50MHZ
  //初始化函数
  GPIO_Init(GPIOA,&GPIO_InitStructure);//初始化
  
  /********** USART2 *************************************************/
  USART_InitTypeDef USART_InitStructure; //定义串口结构体
  USART_InitStructure.USART_BaudRate = 115200; //波特率
  USART_InitStructure.USART_WordLength = USART_WordLength_8b;//数字帧长度
  USART_InitStructure.USART_StopBits = USART_StopBits_1; //停止位
  USART_InitStructure.USART_Parity = USART_Parity_No; //不使用校验位 
  USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//不使用硬件流控制
  USART_InitStructure.USART_Mode = USART_Mode_Tx|USART_Mode_Rx; //模式为发送+接收
  //初始化串口2
  USART_Init(USART2, &USART_InitStructure); 
  
  /********** NVIC *************************************************/
  USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);//使能接收中断
  NVIC_InitTypeDef NVIC_InitStructure; //定义结构体
  NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn; //根据上面的我们所选取的USART2
  NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;//抢占优先级
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0; //响应优先级
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE; //使能指定的中断通道
  //初始化函数
  NVIC_Init(&NVIC_InitStructure);
  //使能串口2
  USART_Cmd(USART2, ENABLE);
  printf("串口2初始化成功");
}
/**  
  * @简要  无线模块的串口发送一个字节
  * @参数  uint8_t byte：要发送的字节
  * @注意	无
  * @返回值 无  
  */
void uart2_send_byte(uint8_t byte)
{
	USART_SendData(USART2, byte);		//将字节数据写入数据寄存器，写入后USART自动生成时序波形
	while (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);	//等待发送完成
	/*下次写入数据寄存器会自动清除发送完成标志位，故此循环后，无需清除标志位*/
}

/**  
  * @简要  无线模块的串口发送字符串
  * @参数  char *str: 字符数组指针
  * @注意	这里使用了#define 同名替换了wireless_send_data
  * @返回值 无  
  */
void uart2_send_string(char *str)
{
	while(*str != '\0')
	{
		uart2_send_byte(*str++);
	}
}
