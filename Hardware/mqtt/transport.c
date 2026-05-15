/*******************************************************************************
 * Copyright (c) 2014 IBM Corp.
 *
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v1.0
 * and Eclipse Distribution License v1.0 which accompany this distribution.
 *
 * The Eclipse Public License is available at
 *    http://www.eclipse.org/legal/epl-v10.html
 * and the Eclipse Distribution License is available at
 *   http://www.eclipse.org/org/documents/edl-v10.php.
 *
 * Contributors:
 *    Ian Craggs - initial API and implementation and/or initial documentation
 *    Sergio R. Caprile - "commonalization" from prior samples and/or documentation extension
 *******************************************************************************/
#include "stm32f10x.h"
#include "esp8266.h"
#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "transport.h"
#include "esp8266_uart.h"

/**
This simple low-level implementation assumes a single connection for a single thread. Thus, a static
variable is used for that connection.
On other scenarios, the user must solve this by taking into account that the current implementation of
MQTTPacket_read() has a function pointer for a function call to get the data to a buffer, but no provisions
to know the caller or other indicator (the socket id): int (*getfn)(unsigned char*, int)
*/


void transport_sendPacketBuffer(int buflen)
{
    //设置传输完成标志位 0 未完成
    dma_transfer_complete = 0;
    // 禁用DMA通道
    DMA_Cmd(ESP8266_DMA_TXCHANNEL, DISABLE);
    // 配置DMA参数
    DMA_SetCurrDataCounter(ESP8266_DMA_TXCHANNEL, buflen);
    // 启用DMA通道
    DMA_Cmd(ESP8266_DMA_TXCHANNEL, ENABLE);            
}


// 定义变量接收解析结果    Deserialize_publish
unsigned char getdup;          // dup标志（0或1）
int getqos;                    // QoS等级（0、1、2）
unsigned char getretained;     // 保留标志（0或1）
unsigned short getpacketid;    // 消息ID（QoS>0时有效）
MQTTString gettopicName;       // 主题名称
unsigned char* getpayload;     // 有效载荷指针（指向buf中的位置）
int getpayloadlen;             // 有效载荷长度


/*
**反序列化收到的报文
** return 1 成功
*/
int parse_getdata(unsigned char* buf, int count)
{
    //调用反序列化函数
    int rc = MQTTDeserialize_publish(
        &getdup,       // 输出：dup标志
        &getqos,       // 输出：QoS等级
        &getretained,  // 输出：保留标志
        &getpacketid,  // 输出：消息ID
        &gettopicName, // 输出：主题
        &getpayload,   // 输出：载荷指针
        &getpayloadlen,// 输出：载荷长度
        buf,// 输入：原始报文缓冲区
        count      // 输入：缓冲区长度
    );
    
    return rc;
}


