#include "esp8266_uart.h"
#include "stdio.h" 

volatile uint8_t esp8266_GetRxFlag = 0;              //接收到数据：1    未接收到：0
uint8_t esp8266_rxbuffer[ESP8266_RX_BUFFER_SIZE];  //接收缓冲区
volatile uint16_t esp8266_rxlen = 0;                 //接收到数据的长度

uint8_t esp8266_txbuffer[ESP8266_TX_BUFFER_SIZE];  //发送缓冲区
volatile uint8_t dma_transfer_complete = 1;         // 传输完成标志  传输完成：1     未完成：0

/**
  * 函    数：串口初始化
  * 参    数：无
  * 返 回 值：无
  */
void esp8266_uart_Init(uint32_t BaudRate)
{
	/*开启时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);	//开启USART1的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	//开启GPIOA的时钟
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);       // 使能 DMA1 时钟
	
	/*GPIO初始化*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);					//将PA9引脚初始化为复用推挽输出
	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
	GPIO_Init(GPIOA, &GPIO_InitStructure);					//将PA10引脚初始化为上拉输入
//————————————————————————————————————————————————————————————————————	
	/*USART初始化*/
	USART_InitTypeDef USART_InitStructure;					                            //定义结构体变量
	USART_InitStructure.USART_BaudRate = BaudRate;				                        //波特率
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;	//硬件流控制，不需要
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;	                    //模式，发送模式和接收模式均选择
	USART_InitStructure.USART_Parity = USART_Parity_No;		                            //奇偶校验，不需要
	USART_InitStructure.USART_StopBits = USART_StopBits_1;	                            //停止位，选择1位
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;		                    //字长，选择8位
	USART_Init(ESP8266_UART, &USART_InitStructure);				                        //将结构体变量交给USART_Init，配置USART1
	
	/*中断输出配置*/
	USART_ITConfig(ESP8266_UART, USART_IT_IDLE, ENABLE);			//开启串口空闲中断
    
    /*NVIC配置*/
	NVIC_InitTypeDef NVIC_InitStructure;					        //定义结构体变量
	NVIC_InitStructure.NVIC_IRQChannel = ESP8266_UART_IRQn;		//选择配置NVIC的USART1线
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			    //指定NVIC线路使能
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;   //指定NVIC线路的抢占优先级为0
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		    //指定NVIC线路的响应优先级为0
	NVIC_Init(&NVIC_InitStructure);							    //将结构体变量交给NVIC_Init，配置NVIC外设
    
    // RX DMA1 通道5
    DMA_DeInit(ESP8266_DMA_RXCHANNEL);
	DMA_InitTypeDef DMA_InitStructure;											 //定义结构体变量
	DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&ESP8266_UART->DR;		 //外设基地址，给定形参AddrA
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;	 //外设数据宽度，选择字节，对应8为的USART数据寄存器
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;			 //外设地址自增，选择失能，始终以USART数据寄存器为源
	DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)esp8266_rxbuffer;		     //存储器基地址，给定存放USART数据寄存器的全局数组
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;			     //存储器数据宽度，选择字节，与源数据宽度对应
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;						 //存储器地址自增，选择使能，每次转运后，数组移到下一个位置
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;							 //数据传输方向，选择由外设到存储器
	DMA_InitStructure.DMA_BufferSize = ESP8266_RX_BUFFER_SIZE;		             //转运的数据大小（转运次数）
	DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;								 //模式，选择正常模式（非循环）
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;								     //非存储器到存储器模式
	DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;						 //优先级，选择中等
	DMA_Init(ESP8266_DMA_RXCHANNEL, &DMA_InitStructure);						     //将结构体变量交给DMA_Init，配置DMA1的通道5
    
    /*使能USART1的DMA接收*/
    USART_DMACmd(ESP8266_UART, USART_DMAReq_Rx, ENABLE);
    
     /*启动DMA接收*/
    DMA_Cmd(ESP8266_DMA_RXCHANNEL, ENABLE);
    		
        
    //TX DMA1 通道4
    DMA_DeInit(ESP8266_DMA_TXCHANNEL);
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&ESP8266_UART->DR;		 //外设基地址，给定形参AddrA
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;	 //外设数据宽度，选择字节，对应8为的USART数据寄存器
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;			 //外设地址自增，选择失能，始终以USART数据寄存器为源
	DMA_InitStructure.DMA_MemoryBaseAddr = (uint32_t)esp8266_txbuffer;		     //存储器基地址，给定存放USART数据寄存器的全局数组
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;			     //存储器数据宽度，选择字节，与源数据宽度对应
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;						 //存储器地址自增，选择使能，每次转运后，数组移到下一个位置
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;							 //数据传输方向，选择由存储器到外设
	DMA_InitStructure.DMA_BufferSize = 0;		                                     //转运的数据大小（转运次数）
	DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;								 //模式，选择正常模式（非循环）
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;								     //非存储器到存储器模式
	DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;						 //优先级，选择中等
	DMA_Init(ESP8266_DMA_TXCHANNEL, &DMA_InitStructure);						     //将结构体变量交给DMA_Init，配置DMA1的通道4
    
    // 使能DMA传输完成中断
    DMA_ITConfig(ESP8266_DMA_TXCHANNEL, DMA_IT_TC, ENABLE);
    
    NVIC_InitStructure.NVIC_IRQChannel = ESP8266_DMA_IRQn;		 //选择配置NVIC的DMA1线
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			     //指定NVIC线路使能
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;    //指定NVIC线路的抢占优先级为0
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		     //指定NVIC线路的响应优先级为1
	NVIC_Init(&NVIC_InitStructure);							     //将结构体变量交给NVIC_Init，配置NVIC外设
    
    // 使能USART1 DMA发送请求
    USART_DMACmd(ESP8266_UART, USART_DMAReq_Tx, ENABLE);
    
    // 禁用DMA通道
    DMA_Cmd(ESP8266_DMA_TXCHANNEL, DISABLE);
	
	/*USART使能*/
	USART_Cmd(ESP8266_UART, ENABLE);								//使能USART1，串口开始运行
}


int fputc(int ch,FILE *p)  //函数默认的，在使用printf函数时自动调用，要勾选使用微库
{
	USART_SendData(ESP8266_UART,(u8)ch);	
	while(USART_GetFlagStatus(ESP8266_UART,USART_FLAG_TXE)==RESET);
	return ch;
}

void USART1_IRQHandler(void)
{
	if (USART_GetITStatus(ESP8266_UART, USART_IT_IDLE) == SET)		//判断是否是USART的接收事件触发的中断
	{
        /* 清除空闲中断标志 */
        volatile uint32_t temp;
        temp = ESP8266_UART->SR;   // 读取状态寄存器
        temp = ESP8266_UART->DR;   // 读取数据寄存器
        (void)temp;
        
        /* 计算接收到的数据长度 */
        esp8266_rxlen = ESP8266_RX_BUFFER_SIZE - DMA_GetCurrDataCounter(ESP8266_DMA_RXCHANNEL);
        
        /* 设置接收完成标志 */
        if (esp8266_rxlen > 0)
        {
            esp8266_GetRxFlag = 1;            
        }               
        
        /* 重新启动DMA接收 */
        DMA_Cmd(ESP8266_DMA_RXCHANNEL, DISABLE);                                  // 关闭DMA
        DMA_SetCurrDataCounter(ESP8266_DMA_RXCHANNEL, ESP8266_RX_BUFFER_SIZE);  // 重新设置传输数量
        DMA_Cmd(ESP8266_DMA_RXCHANNEL, ENABLE);                                   // 重新开启DMA
	}
}


// DMA1通道4中断服务函数
void DMA1_Channel4_IRQHandler(void)
{
    // 检查传输完成中断
    if(DMA_GetITStatus(ESP8266_DMA_TCFLAG))
    {
        // 设置传输完成标志
        dma_transfer_complete = 1;
        // 禁用DMA通道
        DMA_Cmd(ESP8266_DMA_TXCHANNEL, DISABLE);        
        // 清除中断标志
        DMA_ClearITPendingBit(ESP8266_DMA_TCFLAG);               
    }
}







