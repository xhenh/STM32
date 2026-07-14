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

//========== ????RTC?????DS1302????TIM2??10ms???????? ==========
static uint32_t g_rtc_last_tick = 0;
static uint16_t g_rtc_year = 2026;
static uint8_t g_rtc_mon = 1;
static uint8_t g_rtc_day = 1;
static uint8_t g_rtc_hour = 0;
static uint8_t g_rtc_min = 0;
static uint8_t g_rtc_sec = 0;
static uint8_t g_rtc_week = 0;	// 0=????, 1=??? ... 6=????

static uint8_t is_leap_year(uint16_t year)
{
	return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

static uint8_t days_in_month(uint16_t year, uint8_t month)
{
	const uint8_t days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
	if (month == 2 && is_leap_year(year)) return 29;
	return days[month - 1];
}

// ????????????????RTC
void SoftRTC_Sync(uint16_t year, uint8_t mon, uint8_t day,
                  uint8_t hour, uint8_t min, uint8_t sec, uint8_t week)
{
	g_rtc_year = year;
	g_rtc_mon = mon;
	g_rtc_day = day;
	g_rtc_hour = hour;
	g_rtc_min = min;
	g_rtc_sec = sec;
	g_rtc_week = week;
	g_rtc_last_tick = time_i;
	printf("SoftRTC???: %04d-%02d-%02d %02d:%02d:%02d ????%d\r\n",
		year, mon, day, hour, min, sec, week);
}

// ???????????????????????????
void SoftRTC_Tick(void)
{
	uint32_t now = time_i;
	
	while ((now - g_rtc_last_tick) >= 100) {	// 100??10ms = 1??
		g_rtc_last_tick += 100;
		g_rtc_sec++;
		if (g_rtc_sec < 60) continue;
		g_rtc_sec = 0;
		g_rtc_min++;
		if (g_rtc_min < 60) continue;
		g_rtc_min = 0;
		g_rtc_hour++;
		if (g_rtc_hour < 24) continue;
		g_rtc_hour = 0;
		g_rtc_week++;
		if (g_rtc_week >= 7) g_rtc_week = 0;
		g_rtc_day++;
		if (g_rtc_day <= days_in_month(g_rtc_year, g_rtc_mon)) continue;
		g_rtc_day = 1;
		g_rtc_mon++;
		if (g_rtc_mon <= 12) continue;
		g_rtc_mon = 1;
		g_rtc_year++;
	}
}
u8 set_s_numA_L=20,set_s_numA_H=90;
u8 set_w_numA_L=10,set_w_numA_H=38;

// ??OLED????????????????????????
void Dump_Display(void)
{
	printf("[???] %04d-%02d-%02d %02d:%02d:%02d | ????%d | ??????:%d | ???:%dC ???:%d%% | ???:???[%d-%d] ???[%d-%d]\r\n",
		g_rtc_year, g_rtc_mon, g_rtc_day, g_rtc_hour, g_rtc_min, g_rtc_sec,
		g_rtc_week, weather, temperature, humidity,
		set_w_numA_L, set_w_numA_H, set_s_numA_L, set_s_numA_H);
}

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
				case 0: moden=0;OLED_Clear();Index_Static();GetWeather();	LED1=1;				      				     
								break;				       
				case 1: moden=1;OLED_Clear();	                		
								break;			

				default :break;
				}
	
			
	}	

}	
// ===== DS1302?????? =====
void DS1302_Diagnostic(void)
{
	u8 regs[8];
	u8 sec1, sec2;
	u8 old_val, test_val, restore_val;

	printf("\r\n========== DS1302 ?????? ==========\r\n");

	// 1. ???????????????????
	printf("[1] ????????????:\r\n");
	regs[0] = DS1302_Read_Byte(ds1302_sec_add);		// ?? (??CH??)
	regs[1] = DS1302_Read_Byte(ds1302_min_add);		// ??
	regs[2] = DS1302_Read_Byte(ds1302_hr_add);		// ?
	regs[3] = DS1302_Read_Byte(ds1302_date_add);		// ??
	regs[4] = DS1302_Read_Byte(ds1302_month_add);		// ??
	regs[5] = DS1302_Read_Byte(ds1302_day_add);		// ??
	regs[6] = DS1302_Read_Byte(ds1302_year_add);		// ??
	regs[7] = DS1302_Read_Byte(ds1302_control_add);	// ????????(??????)
	printf("   ??=0x%02x ??=0x%02x ?=0x%02x ??=0x%02x ??=0x%02x ??=0x%02x ??=0x%02x ????=0x%02x\r\n",
		regs[0], regs[1], regs[2], regs[3], regs[4], regs[5], regs[6], regs[7]);

	// 2. ???????????? (CH?? = ????????bit7)
	printf("[2] ?????????(CH): ");
	if (regs[0] & 0x80)
		printf("?????(CH=1) ?? ????????\r\n");
	else
		printf("????????(CH=0) ?\r\n");

	// 3. ????????????????? ?? ???????? ?? ???
	printf("[3] ???????(?????? 0x%02x):\r\n", ds1302_year_add);
	DS1302_Write_Byte(ds1302_control_add, 0x00);	// ?????????
	printf("   ?????????? ?\r\n");

	old_val = DS1302_Read_Byte(ds1302_year_add);
	printf("   ??????????? = 0x%02x (BCD %02x)\r\n", old_val, old_val);

	DS1302_Write_Byte(ds1302_year_add, 0x99);		// ???????? 0x99
	test_val = DS1302_Read_Byte(ds1302_year_add);
	printf("   ????0x99???? = 0x%02x", test_val);
	if (test_val == 0x99)
		printf(" ?? ?????? ?\r\n");
	else
		printf(" ?? ??????? ? (??????)\r\n");

	DS1302_Write_Byte(ds1302_year_add, old_val);	// ?????
	restore_val = DS1302_Read_Byte(ds1302_year_add);
	printf("   ?????0x%02x???? = 0x%02x", old_val, restore_val);
	if (restore_val == old_val)
		printf(" ?? ?????? ?\r\n");
	else
		printf(" ?? ?????? ?\r\n");

	DS1302_Write_Byte(ds1302_control_add, 0x80);	// ???????????

	// 4. ????????????????????????1??
	printf("[4] ???????????:\r\n");
	sec1 = DS1302_Read_Byte(ds1302_sec_add) & 0x7f;
	printf("   ??1?????? = 0x%02x (BCD %02d)\r\n", sec1, (sec1>>4)*10 + (sec1&0x0f));
	Delay_ms(1000);
	sec2 = DS1302_Read_Byte(ds1302_sec_add) & 0x7f;
	printf("   ??2?????? = 0x%02x (BCD %02d)\r\n", sec2, (sec2>>4)*10 + (sec2&0x0f));
	if (sec1 != sec2)
		printf("   ????????? ?? ??????? ?\r\n");
	else
		printf("   ??????? ?? ?????? ?\r\n");

	printf("========== DS1302 ?????? ==========\r\n\r\n");
}

// ?????????????
// 0=????, 1=WiFi???, 2=WiFi?,??GET???, 3=GET???,??GET???, 4=?????
static uint8_t g_net_state = 0;

void jiemian()
{
	// ========== DS1302???? ==========
	DS1302_Diagnostic();
	DS1302_Write_Byte(ds1302_control_add, 0x00);
	DS1302_Write_Byte(ds1302_year_add, 0x27);
	DS1302_Write_Byte(ds1302_control_add, 0x80);
	DS1302_Get_Time(time1);
	{
		uint16_t y = 2000 + time1[2]*10 + time1[3];
		uint8_t mo = time1[4]*10 + time1[5];
		uint8_t d  = time1[6]*10 + time1[7];
		uint8_t h  = time1[9]*10 + time1[10];
		uint8_t mi = time1[11]*10 + time1[12];
		uint8_t s  = time1[13]*10 + time1[14];
		uint8_t w  = time1[8];
		SoftRTC_Sync(y, mo, d, h, mi, s, w);
		printf("DS1302??????: %04d-%02d-%02d %02d:%02d:%02d\r\n", y, mo, d, h, mi, s);
	}

	// ========== ?????????,?????? ==========
	OLED_Clear();
	Index_Static();
	printf("\r\n??DS1302??????,??????WiFi......\r\n");

	// ========== ????WiFi(??????,????????) ==========
	macESP8266_CH_ENABLE();	
	ESP8266_AT_Test ();
	ESP8266_Net_Mode_Choose ( STA );
	if (ESP8266_JoinAP(macUser_ESP8266_ApSsid, macUser_ESP8266_ApPwd))
	{
		ESP8266_Enable_MultipleId(DISABLE);
		g_net_state = 2;	// WiFi?,???????
		printf("\r\nESP8266??????\r\n");
	}
	else
	{
		g_net_state = 1;	// WiFi??,???????
		printf("\r\nWiFi??????,??????????\r\n");
	}
	LED1 = 1;
}
void ESP8266_StaTcpClient_UnvarnishTest ( void )
{		
	uint32_t net_retry_tick = 0;

	jiemian();
	while (1)
	{					
		key();
		if(moden==0){	
			// ===== ?????????? =====
			if (g_net_state == 1 && (time_i - net_retry_tick) >= 500)	// ??5????WiFi
			{
				net_retry_tick = time_i;
				printf("\r\n????WiFi......\r\n");
				if (ESP8266_JoinAP(macUser_ESP8266_ApSsid, macUser_ESP8266_ApPwd))
				{
					ESP8266_Enable_MultipleId(DISABLE);
					g_net_state = 2;
					printf("\r\nWiFi????,???????\r\n");
				}
			}
			if (g_net_state == 2)
			{
				g_net_state = 3;
				GetTime();
				if (time_flag == 0)	// ????????
				{
					uint16_t syear = 2000 + ((setTime[0] >> 4) * 10 + (setTime[0] & 0x0F));
					uint8_t smon   = ((setTime[1] >> 4) * 10 + (setTime[1] & 0x0F));
					uint8_t sday   = ((setTime[2] >> 4) * 10 + (setTime[2] & 0x0F));
					uint8_t shour  = ((setTime[3] >> 4) * 10 + (setTime[3] & 0x0F));
					uint8_t smin   = ((setTime[4] >> 4) * 10 + (setTime[4] & 0x0F));
					uint8_t ssec   = ((setTime[5] >> 4) * 10 + (setTime[5] & 0x0F));
					SoftRTC_Sync(syear, smon, sday, shour, smin, ssec, setTime[6]);
					DS1302_Write_Time_8266();
					printf("\r\n???????DS1302??OK\r\n");
				}
			}
			if (g_net_state == 3)
			{
				g_net_state = 4;
				GetWeather();
				printf("\r\n??????????\r\n");
			}
			
			// ===== ??????? =====
			if(Key_Scan(macKEY2_GPIO_PORT,macKEY2_GPIO_PIN) == KEY_ON)
			{ 
				GetTime();	// ????????
				{	// ???????????RTC
					uint16_t syear = 2000 + ((setTime[0] >> 4) * 10 + (setTime[0] & 0x0F));
					uint8_t smon   = ((setTime[1] >> 4) * 10 + (setTime[1] & 0x0F));
					uint8_t sday   = ((setTime[2] >> 4) * 10 + (setTime[2] & 0x0F));
					uint8_t shour  = ((setTime[3] >> 4) * 10 + (setTime[3] & 0x0F));
					uint8_t smin   = ((setTime[4] >> 4) * 10 + (setTime[4] & 0x0F));
					uint8_t ssec   = ((setTime[5] >> 4) * 10 + (setTime[5] & 0x0F));
					SoftRTC_Sync(syear, smon, sday, shour, smin, ssec, setTime[6]);
				}
				DS1302_Write_Time_8266();	// ?????DS1302????
				GetWeather();
			}
			// ???????RTC????????DS1302
			SoftRTC_Tick();
			nian = g_rtc_year;
			yue = g_rtc_mon;
			ri = g_rtc_day;
			shi = g_rtc_hour;
			fen = g_rtc_min;
			miao = g_rtc_sec;	
			DHT11_Read_Data(&temperature,&humidity);
			GetTime_ds1302();		
			printf("???: %04d-%02d-%02d %02d:%02d:%02d\r\n", nian,yue,ri,shi,fen,miao);
			Dump_Display();
			OLED_ShowNum(5,0,nian/100,2,16);
			OLED_ShowNum(21,0,nian%100,2,16);
			OLED_ShowNum(62,0,yue,2,16);
			OLED_ShowNum(99,0,ri,2,16);
			OLED_ShowNum(30,6,shi,2,16);
			OLED_ShowNum(59,6,fen,2,16);
			OLED_ShowNum(86,6,miao,2,16);				
			if((temperature>set_w_numA_H||temperature<set_w_numA_L)||(humidity>set_s_numA_H||humidity<set_s_numA_L)){    
			
			 		 LED1=~LED1;
			}
			else{  
				
				   LED1=0;
			 }
		  }			
		 if(moden==1){	      
	    scant();
			if(caiji==0){ 
			DHT11_Read_Data(&temperature,&humidity);				
			OLED_ShowCHinese(0,0,76);
		  OLED_ShowCHinese(16,0,78);		   
			OLED_ShowString(32,0,":",16);
			OLED_ShowNum(48,0,temperature,2,16);	
      OLED_ShowCHinese(64,0,14);
			 
			OLED_ShowCHinese(0,2,77);
		  OLED_ShowCHinese(16,2,78);		   
			OLED_ShowString(32,2,":",16);	 
			OLED_ShowNum(48,2,humidity,2,16);
			OLED_ShowCHinese(64,2,15);
			 
		  if((temperature>set_w_numA_H||temperature<set_w_numA_L)||(humidity>set_s_numA_H||humidity<set_s_numA_L)){    
			
			 		 LED1=~LED1;
			}
			else{  
				
				   LED1=0;
			 }
			}		 				
		}
		Delay_ms(200);
	}
}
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
//???????api???
void GetWeather(void)
{
	uint8_t link_retry = 0;
	uint8_t us_retry = 0;
	uint8_t http_retry = 0;
	
	while ( ! ESP8266_Link_Server ( enumTCP, GUANGZHOU_WEATHER_IP, GUANGZHOU_WEATHER_Port, Single_ID_0 ) )
	{
		if (++link_retry >= 5) break;
		Delay_ms(1000);
	}
	if (link_retry >= 5)
	{
		printf ( "\r\n?????????????????\r\n" );
		return;
	}
	
	while ( ! ESP8266_UnvarnishSend () )
	{
		if (++us_retry >= 5) break;
		Delay_ms(500);
	}
	if (us_retry >= 5)
	{
		printf ( "\r\n????????????????\r\n" );
		ESP8266_Cmd ( "AT+CIPCLOSE", "OK", 0, 50 );
		return;
	}
	
	weather_flag=1;
	while(weather_flag)
	{
		sprintf ( cStr,"GET https://api.seniverse.com/v3/weather/now.json?key=S1k56QqjcwA6xIx9A&location=guangzhou&language=zh-Hans&unit=c\n" );
		ESP8266_SendString ( ENABLE, cStr, 0, Single_ID_0 );               //????????
		Delay_ms ( 200 );
		printf ( "\r\n%s\r\n", strEsp8266_Fram_Record .Data_RX_BUF );
		if(strstr(strEsp8266_Fram_Record .Data_RX_BUF,"last_update"))
		{
			weather_flag=0;
		}
		if (++http_retry >= 15)	//?3???
		{
			printf ( "\r\n?????????????\r\n" );
			break;
		}
	}
		
		
	if (weather_flag == 0)	// ???????????????????JSON
	{
		char *resp = strEsp8266_Fram_Record .Data_RX_BUF;
		char *pc = strstr(resp, "\"code\":\"");
		if (pc)
		{
			pc += 8;	// ???? "code":" ??8?????
			weather = 0;
			while (*pc >= '0' && *pc <= '9')
			{
				weather = weather * 10 + (*pc - '0');
				pc++;
			}
			printf("\r\n??????: %d\r\n", weather);
		}
		else
		{
			printf("\r\n????????????\r\n");
		}
		
		switch(weather)
	{
		case 0:	OLED_ShowCHinese(2,4,22);//??
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
		       
		break;
		case 1: OLED_ShowCHinese(2,4,22);//??
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
           
		break;
		case 2: OLED_ShowCHinese(2,4,22);//??
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
            	
		break;
		case 3: OLED_ShowCHinese(2,4,22);//??
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
           						
		break;
		case 4: OLED_ShowCHinese(2,4,19);//??
						OLED_ShowCHinese(18,4,20);//??
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
           					
		break;
		case 5: OLED_ShowCHinese(2,4,22);//??
						OLED_ShowCHinese(18,4,24);//??
						OLED_ShowCHinese(34,4,19);//??
						OLED_ShowCHinese(50,4,20);//??	
						//OLED_ShowCHinese(66,4,23);//
           					
		break;
		case 6: OLED_ShowCHinese(2,4,22);//??
						OLED_ShowCHinese(18,4,24);//??
						OLED_ShowCHinese(34,4,19);//??
						OLED_ShowCHinese(50,4,20);//??	
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 7:	OLED_ShowCHinese(2,4,25);//??
						OLED_ShowCHinese(18,4,26);//??
						OLED_ShowCHinese(34,4,19);//??
						OLED_ShowCHinese(50,4,20);//??	
						//OLED_ShowCHinese(66,4,23);//	
					
		break;
		case 8: OLED_ShowCHinese(2,4,25);//??
						OLED_ShowCHinese(18,4,26);//??
						OLED_ShowCHinese(34,4,19);//??
						OLED_ShowCHinese(50,4,20);//??
						//OLED_ShowCHinese(66,4,23);//
            
		break;
		case 9: OLED_ShowCHinese(2,4,27);//??
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 10:OLED_ShowCHinese(2,4,28);//??
						OLED_ShowCHinese(18,4,29);//??
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
            				
		break;
		case 11:OLED_ShowCHinese(2,4,30);//??
						OLED_ShowCHinese(18,4,28);//??
						OLED_ShowCHinese(34,4,29);//??
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
            						
		break;
		case 12:OLED_ShowCHinese(2,4,30);//??
						OLED_ShowCHinese(18,4,28);//??
						OLED_ShowCHinese(34,4,29);//??
						OLED_ShowCHinese(50,4,31);//??	
						//OLED_ShowCHinese(66,4,32);//??	
						
		break;
		case 13:OLED_ShowCHinese(2,4,33);//??
						OLED_ShowCHinese(18,4,29);//??
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
            							
		break;
		case 14:OLED_ShowCHinese(2,4,34);//??
						OLED_ShowCHinese(18,4,29);//??
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
							
		break;
		case 15:OLED_ShowCHinese(2,4,25);//??
						OLED_ShowCHinese(18,4,29);//??
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 16:OLED_ShowCHinese(2,4,35);//??
						OLED_ShowCHinese(18,4,29);//??
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 17:OLED_ShowCHinese(2,4,25);//??
						OLED_ShowCHinese(18,4,35);//??
						OLED_ShowCHinese(34,4,29);//??
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 18:OLED_ShowCHinese(2,4,36);//??
						OLED_ShowCHinese(18,4,25);//??
						OLED_ShowCHinese(34,4,35);//??
						OLED_ShowCHinese(50,4,29);//??
						//OLED_ShowCHinese(66,4,23);//
					
		break;
		case 19:OLED_ShowCHinese(2,4,37);//??
						OLED_ShowCHinese(18,4,29);//??		
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
							
		break;
		case 20:OLED_ShowCHinese(2,4,29);//??	
						OLED_ShowCHinese(18,4,38);//??
						OLED_ShowCHinese(34,4,39);//?	
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
							
		break;
		case 21:OLED_ShowCHinese(2,4,28);//??
						OLED_ShowCHinese(18,4,39);//?		
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 22:OLED_ShowCHinese(2,4,33);//??
						OLED_ShowCHinese(18,4,39);//?	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 23:OLED_ShowCHinese(2,4,34);//??
						OLED_ShowCHinese(18,4,39);//?	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
							
		break;
		case 24:OLED_ShowCHinese(2,4,25);//??
						OLED_ShowCHinese(18,4,39);//?	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 25:OLED_ShowCHinese(2,4,35);//??
						OLED_ShowCHinese(18,4,39);//?	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
          							
		break;
		case 26:OLED_ShowCHinese(2,4,40);//??
						OLED_ShowCHinese(18,4,41);//??	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 27:OLED_ShowCHinese(2,4,42);//??
						OLED_ShowCHinese(18,4,43);//?	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
							
		break;
		case 28:OLED_ShowCHinese(2,4,43);//?	
						OLED_ShowCHinese(18,4,41);//??			
						OLED_ShowCHinese(34,4,35);//??
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 29:OLED_ShowCHinese(2,4,44);//?
						OLED_ShowCHinese(18,4,43);//?	
						OLED_ShowCHinese(34,4,41);//??	
						//OLED_ShowCHinese(50,4,35);//??
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 30:OLED_ShowCHinese(2,4,45);//??
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 31:OLED_ShowCHinese(2,4,46);//??
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 32:OLED_ShowCHinese(2,4,47);//??
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 33:OLED_ShowCHinese(2,4,25);//??
						OLED_ShowCHinese(18,4,47);//??
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 34:OLED_ShowCHinese(2,4,48);//?
						OLED_ShowCHinese(18,4,47);//??
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
							
		break;
		case 35:OLED_ShowCHinese(2,4,49);//??
						OLED_ShowCHinese(18,4,50);//??
						OLED_ShowCHinese(34,4,47);//??		
						OLED_ShowCHinese(50,4,35);//??
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 36:OLED_ShowCHinese(2,4,51);//??
						OLED_ShowCHinese(18,4,52);//??
						OLED_ShowCHinese(34,4,47);//??		
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 37:OLED_ShowCHinese(2,4,53);//??
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 38:OLED_ShowCHinese(2,4,49);//??
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		default:OLED_ShowCHinese(2,4,54);//??
						OLED_ShowCHinese(18,4,55);//?
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);	
		break;		
		}
	}

	strEsp8266_Fram_Record .InfBit .FramLength=0;

	memset(strEsp8266_Fram_Record .Data_RX_BUF,0,sizeof(strEsp8266_Fram_Record .Data_RX_BUF));
	
	memset(cStr,0,sizeof(cStr));
	
	ESP8266_ExitUnvarnishSend ();
	
	ESP8266_Cmd ( "AT+CIPCLOSE", "OK", 0, 50 ) ;
	
}



