#ifndef __USART_H
#define __USART_H

#include "stm32f10x.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>

#define RX1_BUFFER_SIZE 256

typedef struct {
	uint8_t RxBuffer[RX1_BUFFER_SIZE];
	uint16_t RxDataCnt;
	uint8_t RxData;
}UART_TypeDef;

void Usart1_Init(void);
void Serial_SendByte(uint8_t Byte);
void usart1_receive_callback(uint8_t Byte);

void Usart2_Init(void);
void uart2_send_byte(uint8_t byte);
void uart2_send_string(char *str);
#endif
