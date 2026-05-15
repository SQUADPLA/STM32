#ifndef __DS1302_H 
#define __DS1302_H  

#include "stm32f10x.h"  
#include <stdint.h>

//---------------DS1302端口定义----------------- 
/***************根据硬件修改****************/
#define DS1302_CLK                  RCC_APB2Periph_GPIOA  // 时钟端口时钟
#define DS1302_CE_PORT              GPIOA                 // CE端口
#define DS1302_CE_PIN               GPIO_Pin_5           // CE引脚
#define DS1302_DATA_PORT            GPIOA                 // 数据端口
#define DS1302_DATA_PIN             GPIO_Pin_6            // 数据引脚
#define DS1302_SCLK_PORT            GPIOA                 // 时钟端口
#define DS1302_SCLK_PIN             GPIO_Pin_7            // 时钟引脚
/*********************END**********************/

// 引脚控制宏定义
#define CE_L         GPIO_ResetBits(DS1302_CE_PORT, DS1302_CE_PIN)
#define CE_H         GPIO_SetBits(DS1302_CE_PORT, DS1302_CE_PIN)
#define DATA_L       GPIO_ResetBits(DS1302_DATA_PORT, DS1302_DATA_PIN)
#define DATA_H       GPIO_SetBits(DS1302_DATA_PORT, DS1302_DATA_PIN)
#define SCLK_L       GPIO_ResetBits(DS1302_SCLK_PORT, DS1302_SCLK_PIN)
#define SCLK_H       GPIO_SetBits(DS1302_SCLK_PORT, DS1302_SCLK_PIN)

// DS1302寄存器地址（读地址：奇数，写地址：偶数）
#define DS1302_SEC_READ       0x81    // 秒读取地址
#define DS1302_SEC_WRITE      0x80    // 秒写入地址
#define DS1302_MIN_READ       0x83    // 分读取地址
#define DS1302_MIN_WRITE      0x82    // 分写入地址
#define DS1302_HOUR_READ      0x85    // 时读取地址
#define DS1302_HOUR_WRITE     0x84    // 时写入地址（24小时制）
#define DS1302_DATE_READ      0x87    // 日读取地址
#define DS1302_DATE_WRITE     0x86    // 日写入地址
#define DS1302_MONTH_READ     0x89    // 月读取地址（0x88+1）
#define DS1302_MONTH_WRITE    0x88    // 月写入地址（标准地址）
#define DS1302_WEEK_READ      0x8B    // 星期读取地址（0x8A+1）
#define DS1302_WEEK_WRITE     0x8A    // 星期写入地址（标准地址）
#define DS1302_YEAR_READ      0x8D    // 年读取地址
#define DS1302_YEAR_WRITE     0x8C    // 年写入地址
#define DS1302_WP_WRITE       0x8E    // 写保护寄存器（无读地址）

// RAM寄存器地址（DS1302内置31字节RAM，地址0x00-0x1F）
#define DS1302_RAM_HOUR_KAI_READ    0xC1    // 开时读取（对应RAM地址0x00）
#define DS1302_RAM_HOUR_KAI_WRITE   0xC0    // 开时写入
#define DS1302_RAM_MIN_KAI_READ     0xC3    // 开分读取（对应RAM地址0x01）
#define DS1302_RAM_MIN_KAI_WRITE    0xC2    // 开分写入
#define DS1302_RAM_HOUR_GUAN_READ   0xC5    // 关时读取（对应RAM地址0x02）
#define DS1302_RAM_HOUR_GUAN_WRITE  0xC4    // 关时写入
#define DS1302_RAM_MIN_GUAN_READ    0xC7    // 关分读取（对应RAM地址0x03）
#define DS1302_RAM_MIN_GUAN_WRITE   0xC6    // 关分写入
#define DS1302_RAM_KAI_READ         0xC9    // 开控制位读取（对应RAM地址0x04）
#define DS1302_RAM_KAI_WRITE        0xC8    // 开控制位写入
#define DS1302_RAM_GUAN_READ        0xCB    // 关控制位读取（对应RAM地址0x05）
#define DS1302_RAM_GUAN_WRITE       0xCA    // 关控制位写入

// 星期定义（DS1302规范：1=周日，2=周一，...，7=周六）
#define DS1302_SUNDAY        1   // 周日
#define DS1302_MONDAY        2   // 周一
#define DS1302_TUESDAY       3   // 周二
#define DS1302_WEDNESDAY     4   // 周三
#define DS1302_THURSDAY      5   // 周四
#define DS1302_FRIDAY        6   // 周五
#define DS1302_SATURDAY      7   // 周六

// 时间数据结构体（十进制）
struct TIMEData
{
    int16_t year;    // 年（2000-2099）
    int8_t  month;   // 月（1-12）
    int8_t  day;     // 日（1-31）
    int8_t  hour;    // 时（0-23）
    int8_t  minute;  // 分（0-59）
    int8_t  second;  // 秒（0-59）
    int8_t  week;    // 星期（1-7，对应周日到周六）
};

// RAM数据结构体（存储自定义参数，如定时开关时间）
struct TIMERAM
{
    uint8_t  hour_kai;    // 开启时间-时（0-23）
    uint8_t  minute_kai;  // 开启时间-分（0-59）
    uint8_t  hour_guan;   // 关闭时间-时（0-23）
    uint8_t  minute_guan; // 关闭时间-分（0-59）
    uint8_t  kai;         // 开启控制位（自定义用途，如0=关闭，1=开启）
    uint8_t  guan;        // 关闭控制位（自定义用途）
};

// 全局变量声明
extern struct TIMERAM TimeRAM;
extern struct TIMEData TimeData;

// 函数声明
void DS1302_GPIO_Init(void);                    // 初始化CE和SCLK引脚
void DS1302_DATAOUT_init(void);                 // 配置DATA为输出
void DS1302_DATAINPUT_init(void);               // 配置DATA为输入
void DS1302_write_onebyte(uint8_t data);        // 发送一个字节
void DS1302_write_reg(uint8_t address, uint8_t data); // 写寄存器
uint8_t DS1302_read_reg(uint8_t address);       // 读寄存器
void DS1302_read_time(void);                    // 读取BCD码时间到read_time数组
void DS1302_read_realTime(void);                // BCD码转十进制到TimeData
void DS1302_set_time(struct TIMEData set_time); // 设置时间（含范围校验）
void DS1302_wirteRAM(void);                     // 写RAM数据到TimeRAM
void DS1302_readRAM(void);                      // 从RAM读数据到TimeRAM

#endif

