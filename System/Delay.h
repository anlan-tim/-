/*
 * @Author: anlan
 * @Date: 2026-05-18 12:56:55
 * @LastEditors: anlan
 * @LastEditTime: 2026-05-19 15:24:51
 * @FilePath: \00 - FreeRTOS工程模板\System\Delay.h
 * @Description: 
 * @cutom_string_obkrol: 
 * Copyright © 2024 anlan. All rights reserved.
 */
#ifndef __DELAY_H
#define __DELAY_H

void Delay_Init(void);
void Delay_us(uint32_t xus);
void Delay_ms(uint32_t xms);
void Delay_s(uint32_t xs);

#endif
