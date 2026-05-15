#include "ds1302.h"
#include "SysTick.h"
#include <stdint.h>

// 全局变量声明（结构体定义在h文件）
struct TIMEData TimeData;
struct TIMERAM TimeRAM;
uint8_t read_time[7];

/*********************************************************************
 * 函数名：DS1302_GPIO_Init
 * 描述  ：CE、SCLK引脚初始化，初始化后启动时钟（清除CH位）
 ********************************************************************/
void DS1302_GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(DS1302_CLK, ENABLE);
    
    // SCLK引脚初始化
    GPIO_InitStructure.GPIO_Pin = DS1302_SCLK_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(DS1302_SCLK_PORT, &GPIO_InitStructure);
    SCLK_L;
	 
    // CE引脚初始化
    GPIO_InitStructure.GPIO_Pin = DS1302_CE_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(DS1302_CE_PORT, &GPIO_InitStructure);
    CE_L;
    
//    // 启动时钟：关闭写保护→清除CH位→开启写保护
//    DS1302_write_reg(DS1302_WP_WRITE, 0x00);
//    //DS1302_write_reg(DS1302_SEC_WRITE, 0x00);
//    DS1302_write_reg(DS1302_WP_WRITE, 0x80);
}

/*********************************************************************
 * 函数名：DS1302_DATAOUT_init
 * 描述  ：配置DATA引脚为推挽输出模式
 ********************************************************************/
void DS1302_DATAOUT_init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(DS1302_CLK, ENABLE);
	 
    GPIO_InitStructure.GPIO_Pin = DS1302_DATA_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_Init(DS1302_DATA_PORT, &GPIO_InitStructure);
    DATA_L;
}

/*********************************************************************
 * 函数名：DS1302_DATAINPUT_init
 * 描述  ：配置DATA引脚为浮空输入模式
 ********************************************************************/
void DS1302_DATAINPUT_init(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(DS1302_CLK, ENABLE);
    GPIO_InitStructure.GPIO_Pin = DS1302_DATA_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(DS1302_DATA_PORT, &GPIO_InitStructure);
}

/*********************************************************************
 * 函数名：DS1302_write_onebyte
 * 描述  ：向DS1302发送一字节数据（LSB先行），优化时序延迟
 ********************************************************************/
void DS1302_write_onebyte(uint8_t data) {
    uint8_t count = 0;
    SCLK_L;
    DS1302_DATAOUT_init();

    for(count = 0; count < 8; count++) {
        SCLK_L;
        data & 0x01 ? DATA_H : DATA_L;
        delay_us(5); // 延长时序提升稳定性
        SCLK_H;
        delay_us(5);
        data >>= 1;
    }
}

/*********************************************************************
 * 函数名：DS1302_write_reg
 * 描述  ：向指定寄存器写入数据
 ********************************************************************/
void DS1302_write_reg(uint8_t address, uint8_t data) {
    CE_L;
    SCLK_L;
    delay_us(5);
    CE_H;
    delay_us(5);
    DS1302_write_onebyte(address);
    DS1302_write_onebyte(data);
    CE_L;
    SCLK_L;
    delay_us(5);
}

/*********************************************************************
 * 函数名：DS1302_read_reg
 * 描述  ：从指定寄存器读取一字节数据（LSB先行）
 ********************************************************************/
uint8_t DS1302_read_reg(uint8_t address) {
    uint8_t count = 0;
    uint8_t return_data = 0x00;
	
    CE_L;
    SCLK_L;
    delay_us(5);
    CE_H;
    delay_us(5);
    DS1302_write_onebyte(address);
    DS1302_DATAINPUT_init();
    delay_us(5);
	
    for(count = 0; count < 8; count++) {
        return_data >>= 1;
        SCLK_H;
        delay_us(5);
        SCLK_L;
        delay_us(5);
        if(GPIO_ReadInputDataBit(DS1302_DATA_PORT, DS1302_DATA_PIN)) {
            return_data |= 0x80;
        }
        delay_us(5);
    }
	
    CE_L;
    DS1302_DATAOUT_init();
    DATA_L;
    return return_data;
}

/*********************************************************************
 * 函数名：DS1302_read_time
 * 描述  ：读取所有时间寄存器（BCD码）存入read_time数组
 ********************************************************************/
void DS1302_read_time(void) {
    read_time[0] = DS1302_read_reg(DS1302_SEC_READ);
    read_time[1] = DS1302_read_reg(DS1302_MIN_READ);
    read_time[2] = DS1302_read_reg(DS1302_HOUR_READ);
    read_time[3] = DS1302_read_reg(DS1302_DATE_READ);
    read_time[4] = DS1302_read_reg(DS1302_MONTH_READ);
    read_time[5] = DS1302_read_reg(DS1302_WEEK_READ);
    read_time[6] = DS1302_read_reg(DS1302_YEAR_READ);
}

/*********************************************************************
 * 函数名：DS1302_read_realTime
 * 描述  ：BCD码转十进制，处理CH位，修正非法值
 ********************************************************************/
void DS1302_read_realTime(void) {
    DS1302_read_time();
	
    // 屏蔽CH位（0x7F），避免读取到暂停标识
    TimeData.second = ((read_time[0] & 0x7F) >> 4) * 10 + (read_time[0] & 0x0F);
    TimeData.second = (TimeData.second > 59) ? 0 : TimeData.second;
	
    TimeData.minute = (read_time[1] >> 4) * 10 + (read_time[1] & 0x0F);
    TimeData.minute = (TimeData.minute > 59) ? 0 : TimeData.minute;
	
    TimeData.hour = (read_time[2] >> 4) * 10 + (read_time[2] & 0x0F);
    TimeData.hour = (TimeData.hour > 23) ? 0 : TimeData.hour;
	
    TimeData.day = (read_time[3] >> 4) * 10 + (read_time[3] & 0x0F);
    TimeData.day = (TimeData.day > 31 || TimeData.day < 1) ? 1 : TimeData.day;
	
    TimeData.month = (read_time[4] >> 4) * 10 + (read_time[4] & 0x0F);
    TimeData.month = (TimeData.month > 12 || TimeData.month < 1) ? 1 : TimeData.month;
	
    TimeData.week = (read_time[5] & 0x07);
    TimeData.week = (TimeData.week < 1 || TimeData.week > 7) ? 1 : TimeData.week;
	
    TimeData.year = (read_time[6] >> 4) * 10 + (read_time[6] & 0x0F) + 2000;
    TimeData.year = (TimeData.year < 2000 || TimeData.year > 2099) ? 2024 : TimeData.year;
}

/*********************************************************************
 * 函数名：DS1302_set_time
 * 描述  ：设置时间，清除CH位（核心修复），校验非法值
 ********************************************************************/
void DS1302_set_time(struct TIMEData set_time) {
    // 非法值修正
    set_time.second = (set_time.second > 59) ? 0 : set_time.second;
    set_time.minute = (set_time.minute > 59) ? 0 : set_time.minute;
    set_time.hour = (set_time.hour > 23) ? 0 : set_time.hour;
    set_time.day = (set_time.day < 1 || set_time.day > 31) ? 1 : set_time.day;
    set_time.month = (set_time.month < 1 || set_time.month > 12) ? 1 : set_time.month;
    set_time.week = (set_time.week < 1 || set_time.week > 7) ? 1 : set_time.week;
    set_time.year = (set_time.year < 2000 || set_time.year > 2099) ? 2024 : set_time.year;
    
    // 关闭写保护
    DS1302_write_reg(DS1302_WP_WRITE, 0x00);
    
    // 写入时间：秒寄存器&0x7F清除CH位，确保时钟运行
    DS1302_write_reg(DS1302_SEC_WRITE, (((set_time.second/10)<<4) | (set_time.second%10)) & 0x7F);
    DS1302_write_reg(DS1302_MIN_WRITE, (set_time.minute/10)<<4 | (set_time.minute%10));
    DS1302_write_reg(DS1302_HOUR_WRITE, (set_time.hour/10)<<4 | (set_time.hour%10));
    DS1302_write_reg(DS1302_DATE_WRITE, (set_time.day/10)<<4 | (set_time.day%10));
    DS1302_write_reg(DS1302_MONTH_WRITE, (set_time.month/10)<<4 | (set_time.month%10));
    DS1302_write_reg(DS1302_WEEK_WRITE, set_time.week);
    DS1302_write_reg(DS1302_YEAR_WRITE, ((set_time.year-2000)/10)<<4 | ((set_time.year-2000)%10));
    
    // 开启写保护
    DS1302_write_reg(DS1302_WP_WRITE, 0x80);
}

/*********************************************************************
 * 函数名：DS1302_wirteRAM
 * 描述  ：写入RAM数据（保留原功能）
 ********************************************************************/
void DS1302_wirteRAM(void) {
    DS1302_write_reg(DS1302_WP_WRITE, 0x00);
    DS1302_write_reg(DS1302_RAM_HOUR_KAI_WRITE, TimeRAM.hour_kai);
    DS1302_write_reg(DS1302_RAM_MIN_KAI_WRITE, TimeRAM.minute_kai);
    DS1302_write_reg(DS1302_RAM_HOUR_GUAN_WRITE, TimeRAM.hour_guan);
    DS1302_write_reg(DS1302_RAM_MIN_GUAN_WRITE, TimeRAM.minute_guan);
    DS1302_write_reg(DS1302_RAM_KAI_WRITE, TimeRAM.kai);
    DS1302_write_reg(DS1302_RAM_GUAN_WRITE, TimeRAM.guan);
    DS1302_write_reg(DS1302_WP_WRITE, 0x80);
}

/*********************************************************************
 * 函数名：DS1302_readRAM
 * 描述  ：读取RAM数据（保留原功能）
 ********************************************************************/
void DS1302_readRAM(void) {
    TimeRAM.hour_kai    = DS1302_read_reg(DS1302_RAM_HOUR_KAI_READ);
    TimeRAM.minute_kai  = DS1302_read_reg(DS1302_RAM_MIN_KAI_READ);
    TimeRAM.hour_guan   = DS1302_read_reg(DS1302_RAM_HOUR_GUAN_READ);
    TimeRAM.minute_guan = DS1302_read_reg(DS1302_RAM_MIN_GUAN_READ);
    TimeRAM.kai         = DS1302_read_reg(DS1302_RAM_KAI_READ);
    TimeRAM.guan        = DS1302_read_reg(DS1302_RAM_GUAN_READ);
}
