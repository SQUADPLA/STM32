#include "stepmotor.h"


/************************* 步进电机参数定义 *************************/
// 半步驱动序列（8拍）
const uint8_t step_sequence[8][4] = 
{
    {1,0,0,0}, {1,1,0,0}, {0,1,0,0}, {0,1,1,0},
    {0,0,1,0}, {0,0,1,1}, {0,0,0,1}, {1,0,0,1}
};


//电机实例
volatile Stepper_Motor motor = 
{
    .state = MOTOR_STOP,
    .remain_steps = 0,
    .current_step = 0
};


void stepmotor_TimerInit(void)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStruct;
    NVIC_InitTypeDef NVIC_InitStruct;
    
    // 使能TIM4时钟
    RCC_APB1PeriphClockCmd(STEP_MOTOR_TIMER_CLOCK, ENABLE);
    
    // 配置TIM4基本参数
    TIM_TimeBaseStruct.TIM_Period = 10 - 1;          // 自动重装值     1ms
    TIM_TimeBaseStruct.TIM_Prescaler = 7200 - 1;       // 预分频值
    TIM_TimeBaseStruct.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseStruct.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(STEP_MOTOR_TIMER, &TIM_TimeBaseStruct);
    
    // 清除更新中断标志
    TIM_ClearITPendingBit(STEP_MOTOR_TIMER, TIM_IT_Update);
    // 使能TIM4更新中断
    TIM_ITConfig(STEP_MOTOR_TIMER, TIM_IT_Update, ENABLE);
    
    // 配置NVIC：TIM4中断优先级
    NVIC_InitStruct.NVIC_IRQChannel = STEP_MOTOR_IRQ;
    NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority = 3; // 抢占优先级3
    NVIC_InitStruct.NVIC_IRQChannelSubPriority = 3;        // 子优先级3
    NVIC_InitStruct.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStruct);
    
    // 关闭TIM4（初始不启动）
    TIM_Cmd(STEP_MOTOR_TIMER,DISABLE);
}


void stepmotor_GPIOInit(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    
    // 使能GPIOX时钟
    RCC_APB2PeriphClockCmd(STEP_MOTOR_ORANGE_CLOCK, ENABLE);
    RCC_APB2PeriphClockCmd(STEP_MOTOR_YELLOW_CLOCK, ENABLE);
    RCC_APB2PeriphClockCmd(STEP_MOTOR_PINK_CLOCK, ENABLE);
    RCC_APB2PeriphClockCmd(STEP_MOTOR_BLUE_CLOCK, ENABLE);
    
    // 配置PINX为推挽输出
    GPIO_InitStruct.GPIO_Pin = STEP_MOTOR_ORANGE_PINX;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(STEP_MOTOR_ORANGE_GPIOX, &GPIO_InitStruct);
    
    GPIO_InitStruct.GPIO_Pin = STEP_MOTOR_YELLOW_PINX;
    GPIO_Init(STEP_MOTOR_YELLOW_GPIOX, &GPIO_InitStruct);
    
    GPIO_InitStruct.GPIO_Pin = STEP_MOTOR_PINK_PINX;
    GPIO_Init(STEP_MOTOR_PINK_GPIOX, &GPIO_InitStruct);  

    GPIO_InitStruct.GPIO_Pin = STEP_MOTOR_BLUE_PINX;
    GPIO_Init(STEP_MOTOR_BLUE_GPIOX, &GPIO_InitStruct);    
    
    
    // 初始电平清零
    GPIO_ResetBits(STEP_MOTOR_ORANGE_GPIOX, STEP_MOTOR_ORANGE_PINX);    
    GPIO_ResetBits(STEP_MOTOR_YELLOW_GPIOX, STEP_MOTOR_YELLOW_PINX);  
    GPIO_ResetBits(STEP_MOTOR_PINK_GPIOX, STEP_MOTOR_PINK_PINX);  
    GPIO_ResetBits(STEP_MOTOR_BLUE_GPIOX, STEP_MOTOR_BLUE_PINX);  
}

/**
 * @brief  步进电机非阻塞启动函数
 * @param  dir: 电机运行方向（枚举类型）
 *         @arg MOTOR_CW: 顺时针正转
 *         @arg MOTOR_CCW: 逆时针反转
 * @param  steps: 目标运行步数（uint32_t类型）
 *         半步模式（8拍）：转子64步/圈 + 1:64减速 → 4096步/圈
 */
void Motor_Start(Motor_State dir, uint32_t steps) 
{
    // 安全防护：启动前先停止（避免重复启动导致状态混乱）
    Motor_Stop();
    motor.state = dir;
    motor.remain_steps = steps;
    TIM_SetCounter(STEP_MOTOR_TIMER, 0); // 重置定时器计数器，避免残留计数值
    TIM_Cmd(STEP_MOTOR_TIMER, ENABLE); // 启动定时器
}


// 停止电机
void Motor_Stop(void) 
{
    motor.state = MOTOR_STOP;
    TIM_Cmd(STEP_MOTOR_TIMER, DISABLE); // 关闭定时器
    // 清零引脚电平
    GPIO_ResetBits(STEP_MOTOR_ORANGE_GPIOX, STEP_MOTOR_ORANGE_PINX);    
    GPIO_ResetBits(STEP_MOTOR_YELLOW_GPIOX, STEP_MOTOR_YELLOW_PINX);  
    GPIO_ResetBits(STEP_MOTOR_PINK_GPIOX, STEP_MOTOR_PINK_PINX);  
    GPIO_ResetBits(STEP_MOTOR_BLUE_GPIOX, STEP_MOTOR_BLUE_PINX);  
}


// 执行单步（中断中调用，非阻塞）
static void Motor_Step(void) 
{
    // 停止状态直接返回
    if (motor.state == MOTOR_STOP) return;

    // 1. 更新步序索引
    if (motor.state == MOTOR_CW) 
    {
        motor.current_step = (motor.current_step - 1 + 8) % 8; 
    } 
    else if (motor.state == MOTOR_CCW) 
    {
        motor.current_step = (motor.current_step + 1) % 8; 
    }

    // 2. 输出当前步序电平
    GPIO_WriteBit(STEP_MOTOR_ORANGE_GPIOX, STEP_MOTOR_ORANGE_PINX, 
                  step_sequence[motor.current_step][0] ? Bit_SET : Bit_RESET);
    GPIO_WriteBit(STEP_MOTOR_YELLOW_GPIOX, STEP_MOTOR_YELLOW_PINX, 
                  step_sequence[motor.current_step][1] ? Bit_SET : Bit_RESET);
    GPIO_WriteBit(STEP_MOTOR_PINK_GPIOX, STEP_MOTOR_PINK_PINX, 
                  step_sequence[motor.current_step][2] ? Bit_SET : Bit_RESET);
    GPIO_WriteBit(STEP_MOTOR_BLUE_GPIOX, STEP_MOTOR_BLUE_PINX, 
                  step_sequence[motor.current_step][3] ? Bit_SET : Bit_RESET);

    // 3. 剩余步数递减（非持续运行时）
    if (motor.remain_steps > 0) 
    {
        motor.remain_steps--;
        // 步数完成，停止电机
        if (motor.remain_steps == 0) 
        {
            Motor_Stop();
        }
    }
}



/************************* TIM4中断服务函数 *************************/
void TIM4_IRQHandler(void) 
{
    if (TIM_GetITStatus(STEP_MOTOR_TIMER, TIM_IT_Update) != RESET) 
    {
        Motor_Step(); // 执行单步
        TIM_ClearITPendingBit(STEP_MOTOR_TIMER, TIM_IT_Update); // 清除中断标志        
    }
}








