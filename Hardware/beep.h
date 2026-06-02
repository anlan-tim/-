#ifndef __BEEP_H
#define __BEEP_H

/******************
·äÃùÆ÷Òý½Åºê¶¨Òå
******************/
#include "stm32f10x_gpio.h"

#define BEEP_GPIO  GPIOC
#define BEEP_PIN   GPIO_Pin_14
#define BEEP_ON    GPIO_WriteBit(BEEP_GPIO,BEEP_PIN,Bit_RESET)
#define BEEP_OFF   GPIO_WriteBit(BEEP_GPIO,BEEP_PIN,Bit_SET)
#define BEEP(x)  do{\
                    (x == 1) ? (BEEP_ON) : (BEEP_OFF);\
                } while (0);

void beep_Config(void);

#endif
