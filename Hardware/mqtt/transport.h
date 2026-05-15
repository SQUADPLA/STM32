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

#ifndef TRANSPORT_H
#define TRANSPORT_H

#include "MQTTPacket.h"
#include "stm32f10x.h"


// 定义变量接收解析结果    Deserialize_publish
extern unsigned char getdup;          // dup标志（0或1）
extern int getqos;                    // QoS等级（0、1、2）
extern unsigned char getretained;     // 保留标志（0或1）
extern unsigned short getpacketid;    // 消息ID（QoS>0时有效）
extern MQTTString gettopicName;       // 主题名称
extern unsigned char* getpayload;     // 有效载荷指针（指向buf中的位置）
extern int getpayloadlen;             // 有效载荷长度


void transport_sendPacketBuffer(int buflen);
int parse_getdata(unsigned char* buf, int count);



#endif

