#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#define RX1_BUFFER_SIZE 256

typedef struct {
	uint8_t RxBuffer[RX1_BUFFER_SIZE];//接收数据缓冲区
	uint16_t RxDataCnt;//记录当前已接受到的字节数
	uint8_t RxData;//最新接收到的单字节数据
	uint8_t RxComplete;  //一帧接收完成标志
}UART_TypeDef;

void Usart1_Init(void);
void Serial_SendByte(uint8_t Byte);
void usart1_receive_callback(uint8_t Byte);

void Usart2_Init(void);
void uart2_send_byte(uint8_t byte);
void uart2_send_string(char *str);
#endif
