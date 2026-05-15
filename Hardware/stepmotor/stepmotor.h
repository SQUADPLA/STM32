#ifndef STEPMOTOR_H
#define STEPMOTOR_H

#include "stm32f10x.h" 


// 定时器配置
#define STEP_MOTOR_TIMER            TIM4
#define STEP_MOTOR_TIMER_CLOCK      RCC_APB1Periph_TIM4
#define STEP_MOTOR_IRQ              TIM4_IRQn

// GPIO配置
#define STEP_MOTOR_ORANGE_GPIOX     GPIOB
#define STEP_MOTOR_ORANGE_PINX      GPIO_Pin_12
#define STEP_MOTOR_ORANGE_CLOCK     RCC_APB2Periph_GPIOB

#define STEP_MOTOR_YELLOW_GPIOX     GPIOB
#define STEP_MOTOR_YELLOW_PINX      GPIO_Pin_13
#define STEP_MOTOR_YELLOW_CLOCK     RCC_APB2Periph_GPIOB

#define STEP_MOTOR_PINK_GPIOX       GPIOB
#define STEP_MOTOR_PINK_PINX        GPIO_Pin_14
#define STEP_MOTOR_PINK_CLOCK       RCC_APB2Periph_GPIOB

#define STEP_MOTOR_BLUE_GPIOX       GPIOB
#define STEP_MOTOR_BLUE_PINX        GPIO_Pin_15
#define STEP_MOTOR_BLUE_CLOCK       RCC_APB2Periph_GPIOB

//移植还要修改中断函数名

// 电机状态枚举
typedef enum 
{
    MOTOR_STOP = 0,  // 停止
    MOTOR_CW,        // 顺时针（正转）
    MOTOR_CCW        // 逆时针（反转）
} Motor_State;

// 电机控制结构体
typedef struct 
{
    Motor_State state;    // 当前运行状态
    uint32_t remain_steps;// 剩余步数
    uint8_t current_step; // 当前驱动序列索引
} Stepper_Motor;

extern volatile Stepper_Motor motor;


// 函数声明
void stepmotor_TimerInit(void);
void stepmotor_GPIOInit(void);
void Motor_Start(Motor_State dir, uint32_t steps);
void Motor_Stop(void);



#endif





