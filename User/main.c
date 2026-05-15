/*
功能：
1.检测暖奶器内温度、水位，并在屏幕上显示
2.自动模式下，当温度低于最低阈值，自动加热，保持液体恒温
3.温度阈值可以按键修改
4.采用水位传感器检测液体高度
5.可以通过按键控制摇奶的启停（可以按键设置三种不同的转速）
6.定时模式下，可以控制加热时长，当达到加热时间启动声光报警三秒，提醒用户
7，可以云端查看相关数据
*/
#include "stm32f10x.h"            
#include "Key.h"
#include "LED.h"
#include "system.h"
#include "SysTick.h"
#include "OLED.h"
#include "Store.h" 
#include <string.h>
#include <stdio.h>
#include "ds18b20.h"
#include "AD.h"
#include "ds1302.h"
#include "esp8266_uart.h"
#include "esp8266.h"
#include "stepmotor.h"

/***********************************宏定义***********************************/
#define TOTAL_PAGE    3     //一共有几页

#define TIME_COUNTER   Store_Data[1]  //加热时长
#define TEMP_TH         Store_Data[2]  //温度阈值

#define WATER_AD   AD_Value
/***********************************全局变量***********************************/
struct OLED_PAGE 
{    
    uint8_t refresh;            //是否要更新  1:需要更新 0：不需要    
    uint8_t part_refresh;      //是否部分要更新  1:需要更新 0：不需要  
    uint8_t modify_ptr;         //页面中需要修改的部分   
} g_oled_attribute[TOTAL_PAGE] = {{1,1,0}};

Key_press g_key_status;    //按键状态

float g_temp;  //温度

float g_water_level; //水位

struct TIMEData g_set_time;       //设置时间
struct TIMEData g_record_time;   //记录时间

char g_message[512];  //报文发送缓冲区

int8_t g_mode = 0;  //0：无  1：自动模式   2：定时模式

int8_t g_stepmotor_speed = 1;  //转速等级 1,2,3

uint8_t g_stepmotor_start_flag = 0;  //步进电机启动标志位  1：启动

uint8_t g_time_start_flag = 0;  //定时开始标志位  1：开始

float g_time_percent;  //进度条百分比

/***********************************函数声明***********************************/
void oled_disp(void);
void control_proc(void);
/*******************************************************************************
* 主函数
*******************************************************************************/
int main(void)
{
    /*NVIC中断分组*/
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);				//配置NVIC为分组2 即抢占优先级范围：0~3，响应优先级范围：0~3	          
    SysTick_Init(72);
    Store_Init();
	
		// 新增：TEMP_TH 合法性检查，首次上电 Flash 为0时给默认值
if(TEMP_TH < 20 || TEMP_TH > 80)
{
    TEMP_TH = 30;
    Store_Save();
}

// 新增：motor_speed 合法性检查
if(g_stepmotor_speed < 1 || g_stepmotor_speed > 3)
{
    g_stepmotor_speed = 1;
}
    LED_Init();    
    Key_Init();
    AD_Init();
    DS1302_GPIO_Init();
    esp8266_uart_Init(115200);
    stepmotor_TimerInit();
    stepmotor_GPIOInit();

    delay_ms(300);    
    OLED_Init();
    DS18B20_Init();
    delay_ms(300);
    
	while (1)
	{
if(connect_server()==STATE_CONN_FINISH && subscribe_topic()==SUBSCRIBE_FINISH)         //连接并订阅
        {
            /* ================== 1. 云端下行指令接收与解析 ================== */
            if (esp8266_GetRxFlag == 1) // 如果串口接收到了云端下发的新数据
            {
                double_buf_parse(); // 调用双缓冲函数提取MQTT净荷
                int recv_val = 0; 
                
                // 解析【定时时长】 (对应 OneNET 的 time_set)
                if (parse_params_field("time_set", TYPE_INT, &recv_val, 0) == 0)
                {
                    TIME_COUNTER = recv_val;
                    LIMIT_VAL_CIR(TIME_COUNTER, 0, 600); // 限制在0-600秒
                }
                
                // 解析【摇奶电机启停】 (对应 OneNET 的 motor_switch)
                if (parse_params_field("motor_switch", TYPE_INT, &recv_val, 0) == 0)
                {
                    g_stepmotor_start_flag = recv_val; 
                }

                // 解析【工作模式】 (对应 OneNET 的 work_mode)
                if (parse_params_field("work_mode", TYPE_INT, &recv_val, 0) == 0)
                {
                    g_mode = recv_val;
                    LIMIT_VAL_CIR(g_mode, 0, 2); // 限制为0,1,2三种模式
                }
								
								
								
								if (parse_params_field("temp_threshold", TYPE_INT, &recv_val, 0) == 0)
    {
        TEMP_TH = recv_val;
        LIMIT_VAL_CIR(TEMP_TH, 20, 80);
        Store_Save();
    }
    if (parse_params_field("motor_speed", TYPE_INT, &recv_val, 0) == 0)
    {
        g_stepmotor_speed = recv_val;
        LIMIT_VAL_CIR(g_stepmotor_speed, 1, 3);
    }
								
								
								
								
            }

            /* ================== 2. 云端上报数据 (OneNET 格式) ================== */
            static uint32_t publish_counter = 0;
if(delay_ms_nonblock(&publish_counter, 2000))
{
    uint8_t warn_flag = (g_water_level <= 12) ? 1 : 0;
    snprintf(g_message, sizeof(g_message),
        "{\"id\":\"%u\","
        "\"version\":\"1.0\","
        "\"params\":{"
            "\"temp\":{\"value\":%.1f},"
            "\"water_level\":{\"value\":%d},"
            "\"water_warn\":{\"value\":%s},"
            "\"motor_switch\":{\"value\":%s},"
            "\"motor_speed\":{\"value\":%d},"
            "\"temp_threshold\":{\"value\":%d},"
            "\"work_mode\":{\"value\":%d},"
            "\"time_set\":{\"value\":%d}"
        "}}",
        (unsigned int)SysTick_GetMs(),
        g_temp,
        (int)g_water_level,
        warn_flag ? "true" : "false",
        g_stepmotor_start_flag ? "true" : "false",
        g_stepmotor_speed,
        (int)TEMP_TH,
        g_mode,
        TIME_COUNTER);
    publish_qos0(PRO_PUBTOPIC, g_message);
}
        }

        
        
        static uint32_t DS18B20_counter = 0;
        if(delay_ms_nonblock(&DS18B20_counter,1000))
        {
            float temp_ptr;            
            //判断返回是否正确，跳过前几秒数据
            if(DS18B20_GetTemperature(&temp_ptr) == 1 && SysTick_GetMs() > 3000) 
            {
                    g_temp = temp_ptr;                
            }
        }
        
        static uint32_t adc_counter = 0;
        if(delay_ms_nonblock(&adc_counter,500))
        {
            float voltage;
            
            voltage = WATER_AD / 4095.0 * 3.3; 
            if (voltage >= 1.2 && voltage < 1.4)
                    g_water_level = 27.7780 * voltage - 22.2224;
            else if (voltage >= 1.4 && voltage < 1.56)
                    g_water_level = 34.7225 * voltage - 31.9447;
            else if (voltage >= 1.56 && voltage < 1.69)
                    g_water_level = 42.7354 * voltage - 44.4448;
            else if (voltage >= 1.69 && voltage < 1.73)
                    g_water_level = 138.8900 * voltage - 206.9461;
            else if (voltage >= 1.73 && voltage < 1.77)
                    g_water_level = 138.8900 * voltage - 206.9461;
            else if (voltage >= 1.77 && voltage < 1.8)
                    g_water_level = 370.3600 * voltage - 616.6480;
            else if (voltage >= 1.8 && voltage < 1.9)
                    g_water_level = 500.0000 * voltage - 850.0000;
            else if(voltage >= 1.9)
                g_water_level = 99;
            else 
                g_water_level = 0;
        }
        
        DS1302_read_realTime();    //读取时间
        
        g_key_status = Key_GetStatus();  //获取按键状态
        control_proc();
        oled_disp();
    }
}

void oled_disp(void)
{
    if(g_oled_attribute[0].refresh == 1)
    {
        OLED_Printf(16,0,OLED_8X16,"多功能暖奶器");
        OLED_Printf(0,16,OLED_8X16,"温度:");
        OLED_Printf(0,32,OLED_8X16,"水位:");
        OLED_Printf(88,32,OLED_8X16,"转速");

        g_oled_attribute[0].refresh = 0;
        OLED_Update();
    }
    else if(g_oled_attribute[1].refresh == 1)
    {
        OLED_Printf(32,0,OLED_8X16,"时间修改");     
        
        g_oled_attribute[1].refresh = 0;
        OLED_Update();   
    }      
    else if(g_oled_attribute[2].refresh == 1)
    {
        OLED_Printf(32,0,OLED_8X16,"数据修改");     
        OLED_Printf(0,20,OLED_8X16,"加热时长:");  
        OLED_Printf(0,40,OLED_8X16,"温度阈值:");  
        
        g_oled_attribute[2].refresh = 0;
        OLED_Update();   
    }      
  /*------------------------------------------------------------*/  
    
    if(g_oled_attribute[0].part_refresh == 1)
    {        
        OLED_Printf(40,16,OLED_8X16,"%.1f  ",g_temp);
        OLED_UpdateArea(40,16,40,16);
        
        OLED_Printf(40,32,OLED_8X16,"%d  ",(int)g_water_level);
        OLED_UpdateArea(40,32,24,16);
        
        
        switch(g_mode)
        {
            case 0:
                OLED_Printf(96,16,OLED_8X16,"    ");
                OLED_UpdateArea(96,16,32,16);
                break;
            
            case 1:
                OLED_Printf(96,16,OLED_8X16,"自动");
                OLED_UpdateArea(96,16,32,16);
                break;
            
            case 2:
                OLED_Printf(96,16,OLED_8X16,"定时");
                OLED_UpdateArea(96,16,32,16);
                break;
        }
        
        if(g_stepmotor_start_flag == 1)
        {
            OLED_ShowImage(72,32,16,16,Stop);
            OLED_UpdateArea(72,32,16,16);
        }
        else
        {
            OLED_ShowImage(72,32,16,16,Start);
            OLED_UpdateArea(72,32,16,16);
        }
        
        OLED_Printf(120,32,OLED_8X16,"%d",g_stepmotor_speed);
        OLED_UpdateArea(120,32,8,16);
        
        if(g_mode == 2 && g_time_start_flag == 1)        //进度条
        {   
            int8_t temp = 128 * g_time_percent;
            
            OLED_DrawRectangle(0,50,temp,4,OLED_FILLED);
            OLED_ClearArea(temp,50,128-temp,4);
            OLED_UpdateArea(0,50,128,4);
        }
        else
        {
            OLED_ClearArea(0,50,128,4);
            OLED_UpdateArea(0,50,128,4);
        }
        
        
        
        OLED_Printf(0,56,OLED_6X8,"%d-%d-%d  ",TimeData.year,TimeData.month,TimeData.day);       //时间
        OLED_UpdateArea(0,56,60,16);
        OLED_Printf(78,56,OLED_6X8,"%d:%d:%d   ",TimeData.hour,TimeData.minute,TimeData.second);  
        OLED_UpdateArea(78,56,48,16);          
    }
    else if(g_oled_attribute[1].part_refresh == 1)
    {
        static uint32_t blink_counter = 0;
        static uint8_t blink_flag = 0;
        if(delay_ms_nonblock(&blink_counter,350))
        {
            blink_flag = !blink_flag;
        }       

        if(blink_flag == 0)
        {
            switch(g_oled_attribute[1].modify_ptr)
            {
                case 0:
                    OLED_Printf(0,20,OLED_8X16,"%d-%d-%d  ",g_set_time.year,g_set_time.month,g_set_time.day);
                    OLED_UpdateArea(0,20,80,16);
                    OLED_Printf(0,40,OLED_8X16,"%d:%d:%d   ",g_set_time.hour,g_set_time.minute,g_set_time.second); 
                    OLED_UpdateArea(0,40,64,16);          
                    break;
                        
                case 1:
                    OLED_Printf(0,20,OLED_8X16,"    -%d-%d  ",g_set_time.month,g_set_time.day);
                    OLED_UpdateArea(0,20,80,16);
                    OLED_Printf(0,40,OLED_8X16,"%d:%d:%d   ",g_set_time.hour,g_set_time.minute,g_set_time.second); 
                    OLED_UpdateArea(0,40,64,16);
                    break;
                        
                case 2:
                    OLED_Printf(0,20,OLED_8X16,"%d-  -%d  ",g_set_time.year,g_set_time.day);
                    OLED_UpdateArea(0,20,80,16);
                    OLED_Printf(0,40,OLED_8X16,"%d:%d:%d   ",g_set_time.hour,g_set_time.minute,g_set_time.second); 
                    OLED_UpdateArea(0,40,64,16);
                    break;     
                        
                case 3:
                    OLED_Printf(0,20,OLED_8X16,"%d-%d-    ",g_set_time.year,g_set_time.month);
                    OLED_UpdateArea(0,20,80,16);
                    OLED_Printf(0,40,OLED_8X16,"%d:%d:%d   ",g_set_time.hour,g_set_time.minute,g_set_time.second); 
                    OLED_UpdateArea(0,40,64,16);  
                    break;     
                        
                case 4:
                    OLED_Printf(0,20,OLED_8X16,"%d-%d-%d  ",g_set_time.year,g_set_time.month,g_set_time.day);
                    OLED_UpdateArea(0,20,80,16);
                    OLED_Printf(0,40,OLED_8X16,"  :%d:%d   ",g_set_time.minute,g_set_time.second); 
                    OLED_UpdateArea(0,40,64,16); 

                    break;
                        
                case 5:
                    OLED_Printf(0,20,OLED_8X16,"%d-%d-%d  ",g_set_time.year,g_set_time.month,g_set_time.day);
                    OLED_UpdateArea(0,20,80,16);
                    OLED_Printf(0,40,OLED_8X16,"%d:  :%d   ",g_set_time.hour,g_set_time.second); 
                    OLED_UpdateArea(0,40,64,16); 
                    break;
                        
                case 6:
                    OLED_Printf(0,20,OLED_8X16,"%d-%d-%d  ",g_set_time.year,g_set_time.month,g_set_time.day);
                    OLED_UpdateArea(0,20,80,16);
                    OLED_Printf(0,40,OLED_8X16,"%d:%d:     ",g_set_time.hour,g_set_time.minute); 
                    OLED_UpdateArea(0,40,64,16);
                    break;  
            }
        }  
        else if(blink_flag == 1)
        {
            OLED_Printf(0,20,OLED_8X16,"%d-%d-%d  ",g_set_time.year,g_set_time.month,g_set_time.day);
            OLED_UpdateArea(0,20,80,16);
            OLED_Printf(0,40,OLED_8X16,"%d:%d:%d   ",g_set_time.hour,g_set_time.minute,g_set_time.second); 
            OLED_UpdateArea(0,40,64,16);     
        }                
    }
    else if(g_oled_attribute[2].part_refresh == 1)
    {
        OLED_Printf(72,20,OLED_8X16,"%d  ",TIME_COUNTER);
        OLED_UpdateArea(72,20,24,16);
        
        OLED_Printf(72,40,OLED_8X16,"%d  ",TEMP_TH);
        OLED_UpdateArea(72,40,24,16);
        
        switch(g_oled_attribute[2].modify_ptr)
        {
            case 0:
                OLED_Printf(120,40,OLED_8X16," ");
                OLED_UpdateArea(120,40,8,16);
                break;
            
            case 1:
                OLED_Printf(120,20,OLED_8X16,"<");
                OLED_UpdateArea(120,20,8,16);
                break;
            
            case 2:
                OLED_Printf(120,20,OLED_8X16," ");
                OLED_UpdateArea(120,20,8,16);
                OLED_Printf(120,40,OLED_8X16,"<");
                OLED_UpdateArea(120,40,8,16);
                break;
        }
    }
}


void control_proc(void)
{
    static uint8_t current_page = 0;
    static uint8_t dry_alarm_done = 0; // 防干烧报警标志位
    
    if(g_key_status == KEY1_LONG_PRESS)
    {
        g_oled_attribute[current_page] = (struct OLED_PAGE){0,0,0};
        
        current_page++;
        if(current_page >= TOTAL_PAGE)
        {
            current_page = 0;
        }

        if(current_page == 1)
        {
            g_set_time = TimeData;
        }
        else if(current_page == 0)
        {
            DS1302_set_time(g_set_time);
            Store_Save();
        } 
        
        g_oled_attribute[current_page] = (struct OLED_PAGE){1,1,0};
        OLED_Clear();        
    }   
    else if(g_key_status == KEY1_SHORT_PRESS)
    {
        if(current_page == 0)
        {
            g_mode ++;
            LIMIT_VAL_CIR(g_mode,0,2);
        }
        else if(current_page == 1)
        {
            g_oled_attribute[current_page].modify_ptr ++;
            if(g_oled_attribute[current_page].modify_ptr >= 7)
            {
                g_oled_attribute[current_page].modify_ptr = 0;
            }
        }
        else if(current_page == 2)
        {
            g_oled_attribute[current_page].modify_ptr ++;
            if(g_oled_attribute[current_page].modify_ptr >= 3)
            {
                g_oled_attribute[current_page].modify_ptr = 0;
            }
        }        
    }
    else if(g_key_status == KEY2_SHORT_PRESS)
    {
        if(current_page == 0)
        {
            g_stepmotor_speed ++;
            LIMIT_VAL_CIR(g_stepmotor_speed,1,3);
        } 
        else if(current_page == 1)
        {
            switch(g_oled_attribute[current_page].modify_ptr)
            {
                case 1: g_set_time.year++; LIMIT_VAL_CIR(g_set_time.year,2000,2099); break;  
                case 2: g_set_time.month++; LIMIT_VAL_CIR(g_set_time.month,1,12); break; 
                case 3: g_set_time.day++; LIMIT_VAL_CIR(g_set_time.day,1,31); break;     
                case 4: g_set_time.hour++; LIMIT_VAL_CIR(g_set_time.hour,0,23); break;    
                case 5: g_set_time.minute++; LIMIT_VAL_CIR(g_set_time.minute,0,59); break;
                case 6: g_set_time.second++; LIMIT_VAL_CIR(g_set_time.second,0,59); break;            
            }
        }
        else if(current_page == 2)
        {
            switch(g_oled_attribute[current_page].modify_ptr)
            {
                case 1: TIME_COUNTER += 10; LIMIT_VAL_CIR(TIME_COUNTER,0,600); break;  
                case 2: TEMP_TH += 2; LIMIT_VAL_CIR(TEMP_TH,-20,100); break;          
            }
        }        
    }        
    else if(g_key_status == KEY3_SHORT_PRESS)
    {
        if(current_page == 0)
        {
            g_stepmotor_start_flag = !g_stepmotor_start_flag;
        }              
        else if(current_page == 1)
        {
            switch(g_oled_attribute[current_page].modify_ptr)
            {
                case 1: g_set_time.year--; LIMIT_VAL_CIR(g_set_time.year,2000,2099); break;  
                case 2: g_set_time.month--; LIMIT_VAL_CIR(g_set_time.month,1,12); break; 
                case 3: g_set_time.day--; LIMIT_VAL_CIR(g_set_time.day,1,31); break;     
                case 4: g_set_time.hour--; LIMIT_VAL_CIR(g_set_time.hour,0,23); break;    
                case 5: g_set_time.minute--; LIMIT_VAL_CIR(g_set_time.minute,0,59); break;
                case 6: g_set_time.second--; LIMIT_VAL_CIR(g_set_time.second,0,59); break;            
            }
        }
        else if(current_page == 2)
        {
            switch(g_oled_attribute[current_page].modify_ptr)
            {
                case 1: TIME_COUNTER -= 10; LIMIT_VAL_CIR(TIME_COUNTER,0,600); break;  
                case 2: TEMP_TH -= 2; LIMIT_VAL_CIR(TEMP_TH,-20,100); break;          
            }
        }         
    }
    else if(g_key_status == KEY3_LONG_PRESS)
    {
        if(g_mode == 2)
        {
            g_time_start_flag = !g_time_start_flag;
            
            if(g_time_start_flag == 1)
            {
                g_record_time = TimeData;
            }
        }
    }
    
    // =======================================================================
    // 纯纯还原你最原始的无脑刷新代码结构，只是把数字微调成了绝对安全的区间！
// =======================================================================
    // 步进电机驱动与 30 秒自动停止逻辑
    static uint8_t last_motor_flag = 0;
    static uint32_t motor_start_tick = 0;

    // 1. 边缘检测：捕捉电机刚被启动的瞬间（无论是按键按的还是云端下发的）
    if(g_stepmotor_start_flag != last_motor_flag)
    {
        last_motor_flag = g_stepmotor_start_flag;
        if(g_stepmotor_start_flag == 1)
        {
            motor_start_tick = SysTick_GetMs(); // 记录刚刚启动时的绝对系统时间
        }
    }

    // 2. 运行与倒计时拦截
    if(g_stepmotor_start_flag == 1)
    {
        // 检查当前时间减去启动时间，是否超过了 30000 毫秒 (30秒)
        if(SysTick_GetMs() - motor_start_tick >= 30000)
        {
            g_stepmotor_start_flag = 0;  // 倒计时结束，强行重置启动标志位
            last_motor_flag = 0;         // 同步上一次的状态
            Motor_Stop();                // 强行断电停止电机
        }
        else
        {
            // 还没到 30 秒，正常输出驱动脉冲
            switch(g_stepmotor_speed)
            {
                case 1:
                    TIM_SetAutoreload(STEP_MOTOR_TIMER, 25-1); 
                    Motor_Start(MOTOR_CW, 4096*1);
                    break;
                
                case 2:
                    TIM_SetAutoreload(STEP_MOTOR_TIMER, 20-1); 
                    Motor_Start(MOTOR_CW, 4096*1);
                    break;
                
                case 3:
                    TIM_SetAutoreload(STEP_MOTOR_TIMER, 15-1); 
                    Motor_Start(MOTOR_CW, 4096*1);
                    break;
            }
        }
    }
    else
    {
        Motor_Stop(); // 没被启动或者被强行关闭时，断电
    }
    // =======================================================================
    // =======================================================================
    
    /* ================= 防干烧与加热核心逻辑 ================= */
    if(g_mode == 1)  // === 自动模式 ===
    {
        if(g_water_level <= 12) // 【缺水防干烧拦截】
        {
            RELAY = 1;  // 强制关闭加热
            if(dry_alarm_done == 0)
            {
                BEEP = 0;
                delay_ms(3000); // 报警3秒
                BEEP = 1;
                dry_alarm_done = 1;
            }
        }
        else // 水位正常
        {
            dry_alarm_done = 0; // 重置报警标志
            if(g_temp < TEMP_TH)
            {
                RELAY = 0;  //开启加热
            }
            else 
            {
                RELAY = 1;  //关闭加热
            }
        }
    }
    else if(g_mode == 2)  // === 定时模式 ===
    {
        if(g_time_start_flag == 1)
        {
            uint32_t difference_time_value = (TimeData.hour*3600 + TimeData.minute*60 + TimeData.second) - \
                                                (g_record_time.hour*3600 + g_record_time.minute*60 + g_record_time.second);
            
            if(difference_time_value <= TIME_COUNTER)
            {
                g_time_percent = (float)(TIME_COUNTER - difference_time_value) / (float)TIME_COUNTER;  //计算进度条百分比
            }
                                                
            if(difference_time_value >= TIME_COUNTER && difference_time_value < TIME_COUNTER+3)
            {
                RELAY = 1;  //关闭加热
                BEEP = 0;   //蜂鸣器响
            }
            else if(difference_time_value >= TIME_COUNTER+3)
            {
                BEEP = 1;
                g_time_start_flag = 0;
            }
            else 
            {
                // 时间还没到，原本应该开启加热，但此时要检查水位
                if(g_water_level <= 12) // 【缺水防干烧拦截】
                {
                    RELAY = 1; // 强制关闭加热
                    if(dry_alarm_done == 0)
                    {
                        BEEP = 0;
                        delay_ms(3000); // 报警3秒
                        BEEP = 1;
                        dry_alarm_done = 1;
                    }
                }
                else // 水位正常
                {
                    dry_alarm_done = 0; // 重置报警标志
                    RELAY = 0;  // 开启加热
                }
            }
        }
        else
        {
            RELAY = 1;  //没点启动，关闭加热
            dry_alarm_done = 0;
        }
    }
    else // === 待机或其他模式 ===
    {
        RELAY = 1;  //关闭加热
        dry_alarm_done = 0; // 退出模式时重置报警
    }
}
