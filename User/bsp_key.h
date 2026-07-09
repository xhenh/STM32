#ifndef __KEY_H
#define	__KEY_H


#include "stm32f10x.h"


#define               macKEY2_GPIO_CLK                      RCC_APB2Periph_GPIOA
#define               macKEY2_GPIO_PORT    	                GPIOA			   
#define               macKEY2_GPIO_PIN		                  GPIO_Pin_4

#define               macKEY1_GPIO_CLK                      RCC_APB2Periph_GPIOA
#define               macKEY1_GPIO_PORT    	                GPIOA		   
#define               macKEY1_GPIO_PIN		                  GPIO_Pin_5


 /*******
 *按键按下标置，按键K1和K2默认是低电平，按键按下的时候是高电平
 KEY_ON 0
 KEY_OFF 1
 ********/
#define KEY_ON	1
#define KEY_OFF	0

extern char Temperature;


void Index_Static(void);
void Key_GPIO_Config(void);
uint8_t Key_Scan(GPIO_TypeDef* GPIOx,uint16_t GPIO_Pin);
void WIFI_Config(void);
void WIFI_Config_Show(void);

#endif /* __LED_H */

