#include "Key.h"

/**
  * 函    数：按键初始化
  * 参    数：无
  * 返 回 值：无
  */
void Key_Init(void)
{
	/*开启时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);		//开启GPIOB的时钟
	
	/*GPIO初始化*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;
	GPIO_Init(GPIOB, &GPIO_InitStructure);						//将PB1和PB11引脚初始化为上拉输入
}

/**
  * 函    数：按键获取键码
  * 参    数：无
  * 返 回 值：按下按键的键码值：Key_press
  * 注意事项：此函数是阻塞式操作，当按键按住不放时，函数会卡住，直到按键松手
  */
Key_press Key_GetStatus(void)
{
	Key_press KeyNum = KEY_IDLE;		//定义变量，默认键码值为0
    static uint16_t KeyNum_counter = 0;
	
    if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_5) == 0)		    //  KEY3    
	{
		delay_ms(15);											    //延时消抖   
		while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_5) == 0)	//等待按键松手
        {
            KeyNum_counter++;
            delay_ms(10);
            
            if(KeyNum_counter % 80 == 0)                           //每隔800ms返回一次
                return KEY3_LONG_PRESS;
        }
		delay_ms(15);											    //延时消抖
        
        if(KeyNum_counter >= 80)
        {
            KeyNum_counter = 0;
        }
        else
        {
            KeyNum = KEY3_SHORT_PRESS;	          //置键码
            KeyNum_counter = 0;                         		        
        }										
	}
	
    if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_6) == 0)			//  KEY2
	{
		delay_ms(15);											    //延时消抖   
		while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_6) == 0)	//等待按键松手
        {
            KeyNum_counter++;
            delay_ms(10);
            
            if(KeyNum_counter % 80 == 0)                          //每隔800ms返回一次
                return KEY2_LONG_PRESS;
        }
		delay_ms(15);											    //延时消抖
        
        if(KeyNum_counter >= 80)
        {
            KeyNum_counter = 0;
        }
        else
        {
            KeyNum = KEY2_SHORT_PRESS;	          //置键码
            KeyNum_counter = 0;                         		        
        }										
	}
    
    if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_7) == 0)			//KEY1
	{
		delay_ms(15);											    //延时消抖   
		while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_7) == 0)	//等待按键松手
        {
            KeyNum_counter++;
            delay_ms(10);
            
            if(KeyNum_counter % 80 == 0)                           //每隔800ms返回一次
                return KEY1_LONG_PRESS;
        }
		delay_ms(15);											    //延时消抖
        
        if(KeyNum_counter >= 80)
        {
            KeyNum_counter = 0;
        }
        else
        {
            KeyNum = KEY1_SHORT_PRESS;	          //置键码
            KeyNum_counter = 0;                         		        
        }										
	}
        
    return KeyNum;
}


