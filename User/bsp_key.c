#include "bsp_key.h" 
#include "oled.h"

char Temperature=99;


/**
  * @brief  配置按键用到的I/O口
  * @param  无
  * @retval 无
  */
void Key_GPIO_Config(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	RCC_APB2PeriphClockCmd(macKEY1_GPIO_CLK,ENABLE);
	
	GPIO_InitStructure.GPIO_Pin = macKEY1_GPIO_PIN|macKEY2_GPIO_PIN; 

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD; 
	
	GPIO_Init(macKEY1_GPIO_PORT, &GPIO_InitStructure);
}

 /*
 * 函数名：Key_Scan
 * 描述  ：检测是否有按键按下
 * 输入  ：GPIOx：x 可以是 A，B，C，D或者 E
 *		     GPIO_Pin：待读取的端口位 	
 * 输出  ：KEY_OFF(没按下按键)、KEY_ON（按下按键）
 */
uint8_t Key_Scan(GPIO_TypeDef* GPIOx,uint16_t GPIO_Pin)
{			
	/*检测是否有按键按下 */
	if(GPIO_ReadInputDataBit(GPIOx,GPIO_Pin) == KEY_ON )  
	{ 
		/*等待按键释放 */
		while(GPIO_ReadInputDataBit(GPIOx,GPIO_Pin) == KEY_ON);   
		return 	KEY_ON;	 
	}
	else
		return KEY_OFF;
}

void Index_Static(void)
{
//OLED第一行
		OLED_ShowCHinese(41,0,0);			//年
		OLED_ShowCHinese(80,0,1);			//月
		OLED_ShowCHinese(114,0,2);		//日
	
//OLED第二行
		OLED_ShowCHinese(0,2,74);			//修改地方名
		OLED_ShowCHinese(16,2,75);		
	//  OLED_ShowCHinese(32,2,76);			
	//	OLED_ShowCHinese(64,2,14);		//℃
   
//OLED第三行
		OLED_ShowCHinese(2,4,54);//未
		OLED_ShowCHinese(18,4,55);//知
		OLED_ShowCHinese(34,4,23);//
		OLED_ShowCHinese(50,4,23);//
		//OLED_ShowCHinese(66,4,23);//	
	 // OLED_ShowCHinese(64,4,15);	//%
	
		OLED_ShowCHinese(82,4,5);     //星
		OLED_ShowCHinese(98,4,6);     //期

//OLED第四行
		OLED_ShowCHinese(49,6,16);		//：
		OLED_ShowCHinese(77,6,16);		//：
}

void WIFI_Config_Show(void)
{
//OLED第一行
		OLED_ShowCHinese(0,0,67);	
		OLED_ShowCHinese(16,0,68);
		OLED_ShowCHinese(32,0,69);
		OLED_ShowCHinese(48,0,70);
		OLED_ShowCHinese(64,0,70);
		OLED_ShowCHinese(80,0,71);
		OLED_ShowCHinese(96,0,72);
		OLED_ShowCHinese(112,0,73);
//	  OLED_ShowCHinese(32,0,67);	
//		OLED_ShowCHinese(48,0,68);
//		OLED_ShowCHinese(64,0,69);
//		OLED_ShowCHinese(80,0,70);

//OLED第二行
		OLED_ShowCHinese(19,2,56);
		OLED_ShowCHinese(35,2,57);
		OLED_ShowCHinese(51,2,58);
		OLED_ShowCHinese(67,2,59);
		OLED_ShowCHinese(83,2,60);
		OLED_ShowCHinese(91,2,61);
		OLED_ShowCHinese(99,2,62);
		OLED_ShowCHinese(107,2,61);
	
//OLED第三行
		OLED_ShowCHinese(19,4,63);//
		OLED_ShowCHinese(35,4,64);//
		OLED_ShowCHinese(51,4,65);//
		OLED_ShowCHinese(67,4,66);//
		OLED_ShowCHinese(75,4,66);//	
		OLED_ShowCHinese(83,4,66);//		

//OLED第四行
}


/*********************************************END OF FILE**********************/
