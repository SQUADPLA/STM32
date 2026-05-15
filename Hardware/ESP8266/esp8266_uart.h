#ifndef ESP8266_UART_H
#define ESP8266_UART_H

#include "stm32f10x.h"

#define ESP8266_RX_BUFFER_SIZE      1024              //接收缓冲区大小
#define ESP8266_TX_BUFFER_SIZE      700              //发送缓冲区大小

#define ESP8266_DMA_RXCHANNEL       DMA1_Channel5    //串口接收DMA通道
#define ESP8266_DMA_TXCHANNEL       DMA1_Channel4    //串口发送DMA通道

#define ESP8266_UART                 USART1           //USARTx

#define ESP8266_UART_IRQn           USART1_IRQn            //USART空闲中断
#define ESP8266_DMA_IRQn            DMA1_Channel4_IRQn     //DMA传输完成中断   TX
#define ESP8266_DMA_TCFLAG          DMA1_IT_TC4            //DMA1 通道4 传输完成中断标志



/*还需要修改时钟使能、IO初始化、中断函数名
**串口DMA接收数据+串口空闲中断
**串口DMA发送数据+DMA传输完成中断
**
**  完成esp8266_uart_Init该函数初始化后，当接收到一次完整的数据时，标志位esp8266_GetRxFlag = 1
**  数据存放在esp8266_rxbuffer[ESP8266_RX_BUFFER_SIZE]，esp8266_rxlen为数据长度
**  要尽快处理完数据，处理完成后 esp8266_GetRxFlag = 0;
**  dma_transfer_complete = 1；表示这次DMA发送数据已经完成
*/ 

extern volatile uint8_t esp8266_GetRxFlag;    //接收到数据：1    未接收到：0
extern uint8_t esp8266_rxbuffer[ESP8266_RX_BUFFER_SIZE];    
extern volatile uint16_t esp8266_rxlen;    //接收到数据的长度

extern uint8_t esp8266_txbuffer[ESP8266_TX_BUFFER_SIZE];   
extern  volatile uint8_t dma_transfer_complete;   // 传输完成标志  =1 传输完成


void esp8266_uart_Init(uint32_t BaudRate);  //默认115200

#endif
