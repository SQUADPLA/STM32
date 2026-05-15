#ifndef __KEY_H
#define __KEY_H

#include "stm32f10x.h"                  // Device header
#include "SysTick.h"


typedef enum 
{
    KEY_IDLE = 0,             //按键空闲
    KEY1_SHORT_PRESS = 1,    //按键1短按
    KEY2_SHORT_PRESS = 2,     
    KEY3_SHORT_PRESS = 3,       
    KEY1_LONG_PRESS = 4,     //按键1长按
    KEY2_LONG_PRESS = 5,
    KEY3_LONG_PRESS = 6
} Key_press;


void Key_Init(void);
Key_press Key_GetStatus(void);

#endif
