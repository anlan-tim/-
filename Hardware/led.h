#ifndef __LED_H
#define __LED_H

#include <stm32f10x_gpio.h>

/******************
LEDµÆÒý½Åºê¶¨Òå
******************/

#define LED_GPIO  GPIOC
#define LED_PIN   GPIO_Pin_13
#define LED_ON    GPIO_WriteBit(LED_GPIO,LED_PIN,Bit_RESET)
#define LED_OFF   GPIO_WriteBit(LED_GPIO,LED_PIN,Bit_SET)
#define LED(x)  do{\
                    (x == 1) ? (LED_ON) : (LED_OFF);\
                } while (0);

void led_Config(void);

#endif
