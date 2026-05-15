#ifndef __SYSTICK_H
#define __SYSTICK_H

#include "stm32f10x.h"


// 函数声明
void SysTick_Init(u8 SYSCLK);       // SysTick初始化（1ms中断）
void delay_ms(uint32_t nms);        // 阻塞式毫秒延时
void delay_us(uint16_t us);          // 阻塞式微秒延时
uint8_t delay_ms_nonblock(uint32_t *delay_cnt, uint32_t nms); // 非阻塞毫秒延时
uint32_t SysTick_GetMs(void);       // 获取当前毫秒数

#endif

