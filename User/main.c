#include "stm32f10x.h"
#include "bsp_usart1.h"
#include "bsp_SysTick.h"
#include "bsp_esp8266.h"
#include "app/app.h"
#include "test.h"
#include "oled.h"
#include "bsp_pcf8563.h"
#include "bsp_key.h" 
#include "bsp_TiMbase.h" 
#include "ds1302.h" 
#include "sys.h"
#include "LED.h"
#include "dht11.h"

int main ( void )
{
	SysTick_Init();
	Delay_us(100000);
	USARTx_Config();
	ESP8266_Init();
	DS1302_Init();
	Init_LEDpin();
	Key_GPIO_Config();
	KEY_Init();
	DHT11_Init();
	OLED_Init();
	OLED_Clear();
	BASIC_TIM_Init();
	WIFI_Config_Show();
	printf ( "\r\nWelcome!\r\n" );

	LED1 = 0;
	App_Init();
	App_Run();        /* 内部 while(1)，永不返回 */
	LED1 = 1;
}
