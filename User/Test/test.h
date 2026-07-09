#ifndef  __TEST_H
#define	 __TEST_H



#include "stm32f10x.h"



/********************************** 用户需要设置的参数**********************************/
#define      macUser_ESP8266_ApSsid                       "CMCC-69af"                //要连接的热点的名称
#define      macUser_ESP8266_ApPwd                        "v7Xmc5Vs"           //要连接的热点的密钥


//北京时间服务器及端口
//#define      BEIJING_TIME_IP            "103.205.4.43"      //要连接的服务器的 IP
#define      BEIJING_TIME_IP            "api.nowapi.com"      //要连接的服务器的 IP
#define      BEIJING_TIME_Port         	 "80"               //要连接的服务器的端口

//天气服务器及端口
//#define      GUANGZHOU_WEATHER_IP                 "116.62.81.138"      //要连接的服务器的 IP
#define      GUANGZHOU_WEATHER_IP                 "api.seniverse.com"      //要连接的服务器的 IP
#define      GUANGZHOU_WEATHER_Port            	   "80"               //要连接的服务器的端口


/********************************** 外部全局变量 ***************************************/
extern volatile uint8_t ucTcpClosedFlag;



/********************************** 测试函数声明 ***************************************/
void                     ESP8266_StaTcpClient_UnvarnishTest  ( void );
uint16_t atoi16(char* str,uint16_t base );
char c2d(uint8_t c);
void GetTime(void);
void GetWeather(void);
void KEY_Init(void);

#endif

