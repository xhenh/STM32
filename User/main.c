#include "stm32f10x.h"
#include "bsp_usart1.h"
#include "bsp_SysTick.h"
#include "bsp_esp8266.h"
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
	SysTick_Init();         								  //配置 SysTick 为 1ms 中断一次 
	Delay_us(100000);                         //延时100ms等待电压稳定
  USARTx_Config();        								  //初始化串口1
	ESP8266_Init();        								    //初始化WiFi模块使用的接口和外设
	DS1302_Init();
	Init_LEDpin();
	Key_GPIO_Config();
	KEY_Init();
	DHT11_Init();	//温湿度初始化
	OLED_Init();															//初始化OLED  
	OLED_Clear();								         	    //清屏
	BASIC_TIM_Init();
	WIFI_Config_Show();
	printf ( "\r\nWecome!\r\n" );        	    //打印测试例程提示信息
  
  while (1){
	LED1 = 0;
	ESP8266_StaTcpClient_UnvarnishTest();     //建立TCP/IP连接
	LED1 = 1;
	}
		
	 
	
}
