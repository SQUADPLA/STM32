#include "SysTick.h"

// 全局毫秒计数（核心时间基准）
volatile uint32_t g_SysTick_ms = 0;

/** 
 * @brief  SysTick初始化（配置1ms中断）
 * @param  SYSCLK: 系统时钟频率（STM32F103C8T6填72）
 * @retval 无
 */
void SysTick_Init(u8 SYSCLK)
{
    // 1. 配置SysTick时钟源为HCLK/8（72MHz→9MHz）
    SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK_Div8); 
    
    // 2. 配置1ms中断重载值：9MHz时钟下，9000个时钟=1ms
    SysTick->LOAD = (SYSCLK / 8) * 1000 - 1;  // 72/8*1000-1=8999
    SysTick->VAL = 0x00;                      // 清空计数器
    SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk; // 开启SysTick中断
    SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;  // 启动SysTick定时器
}

/**
 * @brief  SysTick中断服务函数
 * @param  无
 * @retval 无
 */
void SysTick_Handler(void)
{
    g_SysTick_ms++; // 每1ms累加一次，溢出后自动绕回0（无符号数特性）
}

/**
 * @brief  获取当前系统毫秒数（供超时判断/延时使用）
 * @param  无
 * @retval 当前毫秒数（从开机开始累计，49.7 天溢出）
 */
uint32_t SysTick_GetMs(void)
{
    return g_SysTick_ms;
}

/**
 * @brief  阻塞式毫秒延时（核心函数，精度±1ms）
 * @param  nms: 要延时的毫秒数（0~4294967295）
 * @retval 无
 * @note   延时期间CPU阻塞，适合简单场景；无符号减法自动兼容溢出
 */
void delay_ms(uint32_t nms)
{
    if(nms == 0) return; // 延时0ms直接返回
    uint32_t start_time = g_SysTick_ms;
    // 无符号减法特性：即使g_SysTick_ms溢出绕回，差值计算仍正确
    while((g_SysTick_ms - start_time) < nms);
}

/**
 * @brief  非阻塞式毫秒延时检查（进阶，不占用CPU）
 * @param  *delay_cnt: 延时状态变量（需定义为static/全局）
 * @param  nms: 目标延时毫秒数
 * @retval 1-延时完成，0-延时中
 * @note   适合多任务场景，自动兼容g_SysTick_ms溢出
 */
uint8_t delay_ms_nonblock(uint32_t *delay_cnt, uint32_t nms)
{
    if(*delay_cnt == 0)
    {
        *delay_cnt = g_SysTick_ms; // 首次调用，记录起始时间
        return 0;
    }
    
    // 延时完成：更新状态并返回1（无符号减法兼容溢出）
    if((g_SysTick_ms - *delay_cnt) >= nms)
    {
        *delay_cnt = g_SysTick_ms;
        return 1;
    }
    
    return 0; // 延时中
}



/**
 * @brief  基于变量自减的us级延时函数（适配72MHz）
 * @param  us: 要延时的微秒数（范围：1~65535）
 * @retval 无
 */
void delay_us(uint16_t us)
{
    uint32_t ticks;
    
    // 计算延时所需的自减次数：72MHz下，1us≈72个时钟周期，除以5是抵消函数/指令开销
    ticks = (uint32_t)us * 14;  // 14 = 72/5（实测适配值，可根据实际硬件微调）
    
    // 空循环自减，消耗CPU时钟周期
    while(ticks--)
    {
        __NOP();  // 空操作，避免编译器优化掉循环
    }
}
