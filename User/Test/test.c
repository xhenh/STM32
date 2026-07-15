#include "test.h"
#include "bsp_esp8266.h"
#include "bsp_SysTick.h"
#include "stdio.h"  
#include "string.h"  
#include "stdbool.h"
#include "bsp_pcf8563.h"
#include "stdlib.h"
#include "stm32f10x_it.h"
#include "oled.h"
#include "bsp_key.h" 
#include "ds1302.h"
#include "LED.h"
#include "dht11.h"
volatile uint8_t ucTcpClosedFlag = 0;
char cStr [ 1500 ] = { 0 };
char *p=NULL;
char tmp[3]={0};
char *p1=NULL;
char *p2=NULL;
char week=99;
char tmp1[3]={0};
char weather=99;
char time_flag=1;
char weather_flag=1;
uint8_t ucStatus;
char i=0;
u8 time1[15];
int nian,yue,ri,shi,fen,miao;
char nn,yy,rr,ss,ff,mm;	
void GetTime_ds1302(void);
u8 temperature,humidity;
u16 pm;
extern u8 time_buf[8];	//??????ds1302.c
u8 key_mode=0,key_mode2=0,xianshi_flag=0;
u8 caiji=0,key_bit=0;
u8 moden=0;

/* SoftRTC 已迁移至 app/app.c，此处引用其全局变量 */
extern uint8_t g_rtc_week;
u8 set_s_numA_L=20,set_s_numA_H=90;
u8 set_w_numA_L=10,set_w_numA_H=38;

/* Dump_Display 已迁移至 app/app.c */

#define KEY0  PAin(5)   	
#define KEY1  PAin(6)	 
#define KEY2  PAin(7)	 
#define KEY3  PAin(8)	 

void KEY_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
 	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);//???PORTA???
	GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7|GPIO_Pin_8;//
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; //??????????????
 	GPIO_Init(GPIOA, &GPIO_InitStructure);//?????GPIOA0
	
}
//?????????????????????
void scant()
  {

  		if(!KEY0){
					while(!KEY0);
				  
					if(key_mode<4){
							key_mode++;					
					}
					else{ 					       
							 key_mode=0;
				       caiji=0;	key_bit=0;	 				
					}				
			switch(key_mode){
					case 0: OLED_ShowString(112,2," ",16); 				      				     
          				break;				       
					case 1: 
				          caiji=1;key_bit=1;LED1=1;OLED_ShowString(112,0,"H",16);      		
				          break;			
				  case 2: OLED_ShowString(112,0,"L",16);  
				           break;
				  case 3: OLED_ShowString(112,2,"H",16);  OLED_ShowString(112,0," ",16); 
      						break;
					
					case 4: OLED_ShowString(112,2,"L",16); 
      						break;
					default :break;
			     }
			}
						/////////////????????????////////////////////////
       if(key_mode==1&&key_bit==1){
				 if(!KEY1){
					Delay_us(100000);
					if(!KEY1){			
							if(set_w_numA_H<99) {

									set_w_numA_H++;
							}
							else {
									set_w_numA_H=0;
							}		
					}					
				}
				 if(!KEY2){
					 Delay_us(100000);
					if(!KEY2){		
							if(set_w_numA_H>0) {

									set_w_numA_H--;
							}
							else {
									set_w_numA_H=99;
							}					
					}
					
				}
				 
				OLED_ShowNum(48,0,set_w_numA_H,2,16);
		}
			 /////////////????????????////////////////////////
			if(key_mode==2&&key_bit==1){
				 if(!KEY1){
					 Delay_us(100000);
					if(!KEY1){			
							if(set_w_numA_L<99) {

									set_w_numA_L++;
							}
							else {
									set_w_numA_L=0;
							}		
					}					
				}
				 if(!KEY2){
					 Delay_us(100000);
					if(!KEY2){		
							if(set_w_numA_L>0) {

									set_w_numA_L--;
							}
							else {
									set_w_numA_L=99;
							}					
					}
					
				}
				 
				OLED_ShowNum(48,0,set_w_numA_L,2,16);
		}
			
			
			/////////////????????????////////////////////////
       if(key_mode==3&&key_bit==1){
				 if(!KEY1){
					Delay_us(100000);
					if(!KEY1){			
							if(set_s_numA_H<99) {

									set_s_numA_H++;
							}
							else {
									set_s_numA_H=0;
							}		
					}					
				}
				 if(!KEY2){
					 Delay_us(100000);
					if(!KEY2){		
							if(set_s_numA_H>0) {

									set_s_numA_H--;
							}
							else {
									set_s_numA_H=99;
							}					
					}
					
				}
				 
				OLED_ShowNum(48,2,set_s_numA_H,2,16);
		}
			 /////////////????????????////////////////////////
			if(key_mode==4&&key_bit==1){
				 if(!KEY1){
					 Delay_us(100000);
					if(!KEY1){			
							if(set_s_numA_L<99) {

									set_s_numA_L++;
							}
							else {
									set_s_numA_L=0;
							}		
					}					
				}
				 if(!KEY2){
					 Delay_us(100000);
					if(!KEY2){		
							if(set_s_numA_L>0) {

									set_s_numA_L--;
							}
							else {
									set_s_numA_L=99;
							}					
					}
					
				}
				 
				OLED_ShowNum(48,2,set_s_numA_L,2,16);
		}

		
			
}
void key()  //?????????
{

		if(!KEY3){
				while(!KEY3);

				if(key_mode2<1){
						key_mode2++;					
				}
				else{ 					       
						 key_mode2=0;	 		
		
				}
			
		switch(key_mode2){
				case 0: moden=0;OLED_Clear();Index_Static();/* GetWeather migrated to app_weather */	LED1=1;				      				     
								break;				       
				case 1: moden=1;OLED_Clear();	                		
								break;			

				default :break;
				}
	
			
	}	

}	
/* DS1302_Diagnostic / jiemian / ESP8266_StaTcpClient_UnvarnishTest 已迁移至 app/app.c */
uint16_t atoi16(char* str,uint16_t base )
{
  unsigned int num = 0;
  while (*str !=0)
          num = num * base + c2d(*str++);
  return num;
}

char c2d(uint8_t c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return 10 + c -'a';
	if (c >= 'A' && c <= 'F')
		return 10 + c -'A';

	return (char)c;
}
void GetTime_ds1302(void)
{
  week=g_rtc_week;
	switch(week)
	{
		case 0: OLED_ShowCHinese(112,4,13);
						OLED_ShowNum(95,2,temperature,2,16);
						OLED_ShowCHinese(112,2,14);
		break;
		case 1: OLED_ShowCHinese(112,4,7);
						OLED_ShowNum(95,2,temperature,2,16);
						OLED_ShowCHinese(112,2,14);
		break;
		case 2: OLED_ShowCHinese(112,4,8);
						OLED_ShowNum(95,2,temperature,2,16);
						OLED_ShowCHinese(112,2,14);
		break;
		case 3: OLED_ShowCHinese(112,4,9);
						OLED_ShowNum(95,2,temperature,2,16);
						OLED_ShowCHinese(112,2,14);		
		break;
		case 4: OLED_ShowCHinese(112,4,10);
						OLED_ShowNum(95,2,temperature,2,16);
						OLED_ShowCHinese(112,2,14);		
		break;
		case 5: OLED_ShowCHinese(112,4,11);
						OLED_ShowNum(95,2,temperature,2,16);
						OLED_ShowCHinese(112,2,14);	
		break;
		case 6: OLED_ShowCHinese(112,4,12);
						OLED_ShowNum(95,2,temperature,2,16);
						OLED_ShowCHinese(112,2,14);	
		break;
		case 7: OLED_ShowCHinese(112,4,13);
						OLED_ShowNum(95,2,temperature,2,16);
						OLED_ShowCHinese(112,2,14);	
		break;
		default:OLED_ShowCHinese(112,4,23);
						OLED_ShowNum(95,2,temperature,2,16);
						OLED_ShowCHinese(112,2,14);
		break;
	}

}
void GetTime(void)
{
	uint8_t link_retry = 0;
	uint8_t us_retry = 0;
	uint8_t http_retry = 0;
	
	while ( ! ESP8266_Link_Server ( enumTCP, BEIJING_TIME_IP, BEIJING_TIME_Port, Single_ID_0 ) )
	{
		if (++link_retry >= 5) break;
		Delay_ms(1000);
	}
	if (link_retry >= 5)
	{
		printf ( "\r\n???????????????????\r\n" );
		return;
	}
	
	while ( ! ESP8266_UnvarnishSend () )//???????
	{
		if (++us_retry >= 5) break;
		Delay_ms(500);
	}
	if (us_retry >= 5)
	{
		printf ( "\r\n????????????\r\n" );
		ESP8266_Cmd ( "AT+CIPCLOSE", "OK", 0, 50 );
		return;
	}
	
	time_flag=1;
	while(time_flag)
	{
		sprintf ( cStr,"GET http://api.nowapi.com/?app=life.time&appkey=66949&sign=be1afb945065491a16ca30e41cee2a2f&format=json\n" );
		ESP8266_SendString ( ENABLE, cStr, 0, Single_ID_0 );               //????????
		Delay_ms ( 200 );
		printf ( "\r\n%s\r\n", strEsp8266_Fram_Record .Data_RX_BUF );
		if(strstr(strEsp8266_Fram_Record .Data_RX_BUF,"week_4"))
		{
			time_flag=0;
		}
		if (++http_retry >= 15)	//?3???
		{
			printf ( "\r\n???????????\r\n" );
			break;
		}
	}
	if (time_flag == 0)	//??????????????????
	{
		char *resp = strEsp8266_Fram_Record .Data_RX_BUF;
		char *pdt, *pw;
		uint8_t w;
		
		// ?? "datetime_1":" ??????? "2026-07-10 01:40:04"
		pdt = strstr(resp, "\"datetime_1\":\"");
		if (pdt)
		{
			pdt += 14;	// ???? "datetime_1":" ??14?????
			
			// ?????????????? "26" -> BCD 0x26
			tmp[0] = pdt[2]; tmp[1] = pdt[3]; tmp[2] = 0;
			setTime[0] = atoi16(tmp, 16);
			
			tmp[0] = pdt[5]; tmp[1] = pdt[6]; tmp[2] = 0;
			setTime[1] = atoi16(tmp, 16);
			
			tmp[0] = pdt[8]; tmp[1] = pdt[9]; tmp[2] = 0;
			setTime[2] = atoi16(tmp, 16);
			
			tmp[0] = pdt[11]; tmp[1] = pdt[12]; tmp[2] = 0;
			setTime[3] = atoi16(tmp, 16);
			
			tmp[0] = pdt[14]; tmp[1] = pdt[15]; tmp[2] = 0;
			setTime[4] = atoi16(tmp, 16);
			
			tmp[0] = pdt[17]; tmp[1] = pdt[18]; tmp[2] = 0;
			setTime[5] = atoi16(tmp, 16);
			
			printf("\r\n???????: %c%c%c%c-%c%c-%c%c %c%c:%c%c:%c%c\r\n",
				pdt[0],pdt[1],pdt[2],pdt[3],pdt[5],pdt[6],pdt[8],pdt[9],
				pdt[11],pdt[12],pdt[14],pdt[15],pdt[17],pdt[18]);
		}
		
		// ?? "week_1":" ??????? (1=??? ... 7=????)
		pw = strstr(resp, "\"week_1\":\"");
		if (pw)
		{
			pw += 10;	// ???? "week_1":" ??10?????
			w = pw[0] - '0';
			if (w >= 7) w = 0;	// DS1302: 0=????
			setTime[6] = w;
		}
	}

	strEsp8266_Fram_Record .InfBit .FramLength=0;
	memset(strEsp8266_Fram_Record .Data_RX_BUF,0,sizeof(strEsp8266_Fram_Record .Data_RX_BUF));
	memset(cStr,0,sizeof(cStr));
	ESP8266_ExitUnvarnishSend ();
	ESP8266_Cmd ( "AT+CIPCLOSE", "OK", 0, 50 ) ;
	
}
/* GetWeather 已迁移至 app/app_weather.c */



