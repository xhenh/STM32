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
u8 key_mode=0,key_mode2=0,xianshi_flag=0;
u8 caiji=0,key_bit=0;
u8 moden=0;
u8 set_s_numA_L=20,set_s_numA_H=90;
u8 set_w_numA_L=10,set_w_numA_H=38;

#define KEY0  PAin(5)   	
#define KEY1  PAin(6)	 
#define KEY2  PAin(7)	 
#define KEY3  PAin(8)	 

void KEY_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
 	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);//使能PORTA时钟
	GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7|GPIO_Pin_8;//
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; //设置成上拉输入
 	GPIO_Init(GPIOA, &GPIO_InitStructure);//初始化GPIOA0
	
}
//按键扫描设置湿度的上下限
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
						/////////////设置温度的上限////////////////////////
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
			 /////////////设置温度的下限////////////////////////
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
			
			
			/////////////设置湿度的上限////////////////////////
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
			 /////////////设置湿度的下限////////////////////////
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
void key()  //切换页面模式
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
void jiemian()
{
	uint8_t join_retry = 0;
	
  printf ( "\r\n正在配置 ESP8266 ......\r\n" );
	macESP8266_CH_ENABLE();	
	ESP8266_AT_Test ();
	ESP8266_Net_Mode_Choose ( STA );
	while ( ! ESP8266_JoinAP ( macUser_ESP8266_ApSsid, macUser_ESP8266_ApPwd ) )
	{
		if (++join_retry >= 3) break;
	}
	ESP8266_Enable_MultipleId ( DISABLE );
	if (join_retry >= 3)
	{
		printf ( "\r\nWiFi连接失败，跳过网络功能\r\n" );
		OLED_ShowCHinese(0,6,54);
		OLED_ShowCHinese(16,6,55);
		OLED_ShowCHinese(32,6,56);
		OLED_ShowCHinese(48,6,57);
	}
	else
	printf ( "\r\n配置 ESP8266 完毕\r\n" );
	OLED_Clear();								         	    //清屏
	Index_Static();                           //静态内容显示
	GetWeather();
	if (join_retry < 3)
	{
		GetTime();				//开机自动同步一次网络时间
		DS1302_Write_Time_8266();	//写入DS1302
	}
	LED1 = 1;
}
void ESP8266_StaTcpClient_UnvarnishTest ( void )
{		

	jiemian();
	while (1)
	{					
		  key();//页面切换
	   if(moden==0){	
			if(Key_Scan(macKEY2_GPIO_PORT,macKEY2_GPIO_PIN) == KEY_ON  )//KEY按键按下
			{ 
				GetWeather();//获取天气信息
				GetTime();//获取网络时间后 给DS1302
				DS1302_Write_Time_8266();//获得时间后写入给DS1302		
			}
			DS1302_Get_Time(time1);
			nian=time1[2]*10+time1[3];
			yue=time1[4]*10+time1[5];
			ri=time1[6]*10+time1[7];
			shi=time1[9]*10+time1[10];
			fen=time1[11]*10+time1[12];
			miao=time1[13]*10+time1[14];	
			GetTime_ds1302();//获取星期		
			OLED_ShowNum(5,0,20,2,16);//获取DS1302时间
			OLED_ShowNum(21,0,nian,2,16);
			OLED_ShowNum(62,0,yue,2,16);
			OLED_ShowNum(99,0,ri,2,16);
			OLED_ShowNum(30,6,shi,2,16);
			OLED_ShowNum(59,6,fen,2,16);
			OLED_ShowNum(86,6,miao,2,16);
				
			DHT11_Read_Data(&temperature,&humidity);	//读取温湿度值				
			if((temperature>set_w_numA_H||temperature<set_w_numA_L)||(humidity>set_s_numA_H||humidity<set_s_numA_L)){    //说明温湿度过高过低  
			
			 		 LED1=~LED1; // 蜂鸣器报警
			}
			else{  
				
				   LED1=0;		//关闭蜂鸣器	
			 }
		  }			
		 if(moden==1){	      //切换页面 按键设置温湿度上下限
	    scant();
			if(caiji==0){ 
			DHT11_Read_Data(&temperature,&humidity);	//读取温湿度值				
			OLED_ShowCHinese(0,0,76);			//温度
		  OLED_ShowCHinese(16,0,78);		   
			OLED_ShowString(32,0,":",16);//：
			OLED_ShowNum(48,0,temperature,2,16);	
      OLED_ShowCHinese(64,0,14);
			 
			OLED_ShowCHinese(0,2,77);			//湿度
		  OLED_ShowCHinese(16,2,78);		   
			OLED_ShowString(32,2,":",16);//：	 
			OLED_ShowNum(48,2,humidity,2,16);
			OLED_ShowCHinese(64,2,15);
			 
		  if((temperature>set_w_numA_H||temperature<set_w_numA_L)||(humidity>set_s_numA_H||humidity<set_s_numA_L)){    //说明温湿度过高过低  
			
			 		 LED1=~LED1; // 蜂鸣器报警
			}
			else{  
				
				   LED1=0;		//关闭蜂鸣器	
			 }
			}		 				
		}
		Delay_ms(200);	//加延时，稳定显示，防止秒钟乱跳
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
  week=time1[8];//读取ds1302的星期
	switch(week)
	{
		case 0: OLED_ShowCHinese(112,4,13);
						OLED_ShowString(95,2,"Sun",16);
		break;
		case 1: OLED_ShowCHinese(112,4,7);
						OLED_ShowString(95,2,"Mon",16);
		break;
		case 2: OLED_ShowCHinese(112,4,8);
						OLED_ShowString(95,2,"Tue",16);
		break;
		case 3: OLED_ShowCHinese(112,4,9);
						OLED_ShowString(95,2,"Wed",16);		
		break;
		case 4: OLED_ShowCHinese(112,4,10);
						OLED_ShowString(95,2,"Thu",16);		
		break;
		case 5: OLED_ShowCHinese(112,4,11);
						OLED_ShowString(95,2,"Fri",16);	
		break;
		case 6: OLED_ShowCHinese(112,4,12);
						OLED_ShowString(95,2,"Sat",16);	
		break;
		case 7: OLED_ShowCHinese(112,4,13);
						OLED_ShowString(95,2,"Sun",16);	
		break;
		default:OLED_ShowCHinese(112,4,23);
						OLED_ShowString(95,2,"Nul",16);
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
		printf ( "\r\n网络时间服务器连接失败\r\n" );
		return;
	}
	
	while ( ! ESP8266_UnvarnishSend () )//进入透传
	{
		if (++us_retry >= 5) break;
		Delay_ms(500);
	}
	if (us_retry >= 5)
	{
		printf ( "\r\n透传模式进入失败\r\n" );
		ESP8266_Cmd ( "AT+CIPCLOSE", "OK", 0, 50 );
		return;
	}
	
	time_flag=1;
	while(time_flag)
	{
		sprintf ( cStr,"GET http://api.nowapi.com/?app=life.time&appkey=66949&sign=be1afb945065491a16ca30e41cee2a2f&format=json\n" );
		ESP8266_SendString ( ENABLE, cStr, 0, Single_ID_0 );               //发送数据
		Delay_ms ( 200 );
		printf ( "\r\n%s\r\n", strEsp8266_Fram_Record .Data_RX_BUF );
		if(strstr(strEsp8266_Fram_Record .Data_RX_BUF,"week_4"))
		{
			time_flag=0;
		}
		if (++http_retry >= 15)	//约3秒超时
		{
			printf ( "\r\n获取网络时间超时\r\n" );
			break;
		}
	}
	if (time_flag == 0)	//只有成功获取到时间才解析
	{
		char *resp = strEsp8266_Fram_Record .Data_RX_BUF;
		char *pdt, *pw;
		uint8_t w;
		
		// 找 "datetime_1":" ，后面跟 "2026-07-10 01:40:04"
		pdt = strstr(resp, "\"datetime_1\":\"");
		if (pdt)
		{
			pdt += 14;	// 跳过 "datetime_1":" 共14个字符
			
			// 年份取后两位，如 "26" -> BCD 0x26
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
			
			printf("\r\n网络时间: %c%c%c%c-%c%c-%c%c %c%c:%c%c:%c%c\r\n",
				pdt[0],pdt[1],pdt[2],pdt[3],pdt[5],pdt[6],pdt[8],pdt[9],
				pdt[11],pdt[12],pdt[14],pdt[15],pdt[17],pdt[18]);
		}
		
		// 找 "week_1":" 获取星期 (1=周一 ... 7=周日)
		pw = strstr(resp, "\"week_1\":\"");
		if (pw)
		{
			pw += 9;	// 跳过 "week_1":"
			w = pw[0] - '0';
			if (w >= 7) w = 0;	// DS1302: 0=周日
			setTime[6] = w;
		}
	}

	strEsp8266_Fram_Record .InfBit .FramLength=0;
	memset(strEsp8266_Fram_Record .Data_RX_BUF,0,sizeof(strEsp8266_Fram_Record .Data_RX_BUF));
	memset(cStr,0,sizeof(cStr));
	ESP8266_ExitUnvarnishSend ();
	ESP8266_Cmd ( "AT+CIPCLOSE", "OK", 0, 50 ) ;
	
}
//知心天气api接口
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
		printf ( "\r\n天气服务器连接失败\r\n" );
		return;
	}
	
	while ( ! ESP8266_UnvarnishSend () )
	{
		if (++us_retry >= 5) break;
		Delay_ms(500);
	}
	if (us_retry >= 5)
	{
		printf ( "\r\n天气透传模式进入失败\r\n" );
		ESP8266_Cmd ( "AT+CIPCLOSE", "OK", 0, 50 );
		return;
	}
	
	weather_flag=1;
	while(weather_flag)
	{
		sprintf ( cStr,"GET https://api.seniverse.com/v3/weather/now.json?key=S7eUt5NTJNBL6Dupq&location=shenzhen&language=zh-Hans&unit=c\n" );
		ESP8266_SendString ( ENABLE, cStr, 0, Single_ID_0 );               //发送数据
		Delay_ms ( 200 );
		printf ( "\r\n%s\r\n", strEsp8266_Fram_Record .Data_RX_BUF );
		if(strstr(strEsp8266_Fram_Record .Data_RX_BUF,"last_update"))
		{
			weather_flag=0;
		}
		if (++http_retry >= 15)	//约3秒超时
		{
			printf ( "\r\n获取天气数据超时\r\n" );
			break;
		}
	}
		
		
	if (weather_flag == 0)	//只有成功获取到天气才解析
	{
		p2=strtok(strEsp8266_Fram_Record .Data_RX_BUF,"_");
		
		p2=strtok(NULL,",");
		
		p2=strtok(NULL,",");
		
		p2=strtok(NULL,"d");	
		p2=strtok(NULL,"\"");
		
		p2=strtok(NULL,"\"");
		p2=strtok(NULL,"\"");
		
		printf ( "\r\n%s\r\n", p2 );

		weather=atoi16(p2,10);
		
		switch(weather)
	{
		case 0:	OLED_ShowCHinese(2,4,22);//晴
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
		       
		break;
		case 1: OLED_ShowCHinese(2,4,22);//晴
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
           
		break;
		case 2: OLED_ShowCHinese(2,4,22);//晴
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
            	
		break;
		case 3: OLED_ShowCHinese(2,4,22);//晴
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
           						
		break;
		case 4: OLED_ShowCHinese(2,4,19);//多
						OLED_ShowCHinese(18,4,20);//云
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
           					
		break;
		case 5: OLED_ShowCHinese(2,4,22);//晴
						OLED_ShowCHinese(18,4,24);//间
						OLED_ShowCHinese(34,4,19);//多
						OLED_ShowCHinese(50,4,20);//云	
						//OLED_ShowCHinese(66,4,23);//
           					
		break;
		case 6: OLED_ShowCHinese(2,4,22);//晴
						OLED_ShowCHinese(18,4,24);//间
						OLED_ShowCHinese(34,4,19);//多
						OLED_ShowCHinese(50,4,20);//云	
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 7:	OLED_ShowCHinese(2,4,25);//大
						OLED_ShowCHinese(18,4,26);//部
						OLED_ShowCHinese(34,4,19);//多
						OLED_ShowCHinese(50,4,20);//云	
						//OLED_ShowCHinese(66,4,23);//	
					
		break;
		case 8: OLED_ShowCHinese(2,4,25);//大
						OLED_ShowCHinese(18,4,26);//部
						OLED_ShowCHinese(34,4,19);//多
						OLED_ShowCHinese(50,4,20);//云
						//OLED_ShowCHinese(66,4,23);//
            
		break;
		case 9: OLED_ShowCHinese(2,4,27);//阴
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 10:OLED_ShowCHinese(2,4,28);//阵
						OLED_ShowCHinese(18,4,29);//雨
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
            				
		break;
		case 11:OLED_ShowCHinese(2,4,30);//雷
						OLED_ShowCHinese(18,4,28);//阵
						OLED_ShowCHinese(34,4,29);//雨
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
            						
		break;
		case 12:OLED_ShowCHinese(2,4,30);//雷
						OLED_ShowCHinese(18,4,28);//阵
						OLED_ShowCHinese(34,4,29);//雨
						OLED_ShowCHinese(50,4,31);//冰	
						//OLED_ShowCHinese(66,4,32);//雹	
						
		break;
		case 13:OLED_ShowCHinese(2,4,33);//小
						OLED_ShowCHinese(18,4,29);//雨
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
            							
		break;
		case 14:OLED_ShowCHinese(2,4,34);//中
						OLED_ShowCHinese(18,4,29);//雨
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
							
		break;
		case 15:OLED_ShowCHinese(2,4,25);//大
						OLED_ShowCHinese(18,4,29);//雨
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 16:OLED_ShowCHinese(2,4,35);//暴
						OLED_ShowCHinese(18,4,29);//雨
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 17:OLED_ShowCHinese(2,4,25);//大
						OLED_ShowCHinese(18,4,35);//暴
						OLED_ShowCHinese(34,4,29);//雨
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 18:OLED_ShowCHinese(2,4,36);//特
						OLED_ShowCHinese(18,4,25);//大
						OLED_ShowCHinese(34,4,35);//暴
						OLED_ShowCHinese(50,4,29);//雨
						//OLED_ShowCHinese(66,4,23);//
					
		break;
		case 19:OLED_ShowCHinese(2,4,37);//冻
						OLED_ShowCHinese(18,4,29);//雨		
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
							
		break;
		case 20:OLED_ShowCHinese(2,4,29);//雨	
						OLED_ShowCHinese(18,4,38);//夹
						OLED_ShowCHinese(34,4,39);//雪	
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
							
		break;
		case 21:OLED_ShowCHinese(2,4,28);//阵
						OLED_ShowCHinese(18,4,39);//雪		
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 22:OLED_ShowCHinese(2,4,33);//小
						OLED_ShowCHinese(18,4,39);//雪	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 23:OLED_ShowCHinese(2,4,34);//中
						OLED_ShowCHinese(18,4,39);//雪	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
							
		break;
		case 24:OLED_ShowCHinese(2,4,25);//大
						OLED_ShowCHinese(18,4,39);//雪	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 25:OLED_ShowCHinese(2,4,35);//暴
						OLED_ShowCHinese(18,4,39);//雪	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
          							
		break;
		case 26:OLED_ShowCHinese(2,4,40);//浮
						OLED_ShowCHinese(18,4,41);//尘	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 27:OLED_ShowCHinese(2,4,42);//扬
						OLED_ShowCHinese(18,4,43);//沙	
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
							
		break;
		case 28:OLED_ShowCHinese(2,4,43);//沙	
						OLED_ShowCHinese(18,4,41);//尘			
						OLED_ShowCHinese(34,4,35);//暴
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 29:OLED_ShowCHinese(2,4,44);//强
						OLED_ShowCHinese(18,4,43);//沙	
						OLED_ShowCHinese(34,4,41);//尘	
						//OLED_ShowCHinese(50,4,35);//暴
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 30:OLED_ShowCHinese(2,4,45);//雾
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 31:OLED_ShowCHinese(2,4,46);//霾
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 32:OLED_ShowCHinese(2,4,47);//风
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 33:OLED_ShowCHinese(2,4,25);//大
						OLED_ShowCHinese(18,4,47);//风
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 34:OLED_ShowCHinese(2,4,48);//飓
						OLED_ShowCHinese(18,4,47);//风
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
							
		break;
		case 35:OLED_ShowCHinese(2,4,49);//热
						OLED_ShowCHinese(18,4,50);//带
						OLED_ShowCHinese(34,4,47);//风		
						OLED_ShowCHinese(50,4,35);//暴
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 36:OLED_ShowCHinese(2,4,51);//龙
						OLED_ShowCHinese(18,4,52);//卷
						OLED_ShowCHinese(34,4,47);//风		
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//	
						
		break;
		case 37:OLED_ShowCHinese(2,4,53);//冷
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		case 38:OLED_ShowCHinese(2,4,49);//热
						OLED_ShowCHinese(18,4,23);//
						OLED_ShowCHinese(34,4,23);//
						//OLED_ShowCHinese(50,4,23);//
						//OLED_ShowCHinese(66,4,23);//
						
		break;
		default:OLED_ShowCHinese(2,4,54);//未
						OLED_ShowCHinese(18,4,55);//知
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



