#ifndef  __TEST_H
#define	 __TEST_H



#include "stm32f10x.h"



/********************************** �û���Ҫ���õĲ���**********************************/
#define      macUser_ESP8266_ApSsid                       "CMCC-69af"                //Ҫ���ӵ��ȵ������
#define      macUser_ESP8266_ApPwd                        "v7Xmc5Vs"           //Ҫ���ӵ��ȵ����Կ


//����ʱ����������˿�
//#define      BEIJING_TIME_IP            "103.205.4.43"      //Ҫ���ӵķ������� IP
#define      BEIJING_TIME_IP            "api.nowapi.com"      //Ҫ���ӵķ������� IP
#define      BEIJING_TIME_Port         	 "80"               //Ҫ���ӵķ������Ķ˿�

//�������������˿�
//#define      GUANGZHOU_WEATHER_IP                 "116.62.81.138"      //Ҫ���ӵķ������� IP
#define      GUANGZHOU_WEATHER_IP                 "api.seniverse.com"      //Ҫ���ӵķ������� IP
#define      GUANGZHOU_WEATHER_Port            	   "80"               //Ҫ���ӵķ������Ķ˿�


/********************************** �ⲿȫ�ֱ��� ***************************************/
extern volatile uint8_t ucTcpClosedFlag;



/********************************** ?????????? ***************************************/
void                     ESP8266_StaTcpClient_UnvarnishTest  ( void );  /* ???app.c?? */
uint16_t atoi16(char* str,uint16_t base );
char c2d(uint8_t c);
void GetTime(void);
void GetWeather(void);
void KEY_Init(void);
void GetTime_ds1302(void);
void scant(void);

#endif

