#include "esp8266.h"
#include "stdio.h" 
#include "esp8266_uart.h"
#include "string.h" 
#include "MQTTConnect.h" 
#include "transport.h"
#include "cJSON.h"
#include "SysTick.h"
#include <stdlib.h>

state_t state = STATE_IDLE;
subscribe_t subscribe = SUBSCRIBE_IDLE;

static uint8_t copy_buffdata[ESP8266_RX_BUFFER_SIZE];
static uint16_t copy_rxlen = 0; 

//CONNACK
unsigned char sessionPresent = 0;    //当前会话
unsigned char connack_rc = 0;     //连接返回码

/*
**返回：9  TCP连接成功
*/
uint8_t esp8266_connect(void)
{
    static uint8_t step = 0;       //记录状态
    static uint8_t rep_flag = 0;  //防止重复发送AT指令   1:已经发送过AT指令
    
    static uint32_t timeout_counter = 0;  //超时重发    
    if((SysTick_GetMs() - timeout_counter > 6000) && (step != 9))   //6s
    {
        rep_flag = 0;
    }
    
    // ================== 新增：开机强踢透传模式 ==================
    // 利用静态变量，保证单片机每次复位后，只在第一次执行这段抢救代码
    static uint8_t force_exit_flag = 0;
    if(force_exit_flag == 0)
    {
        printf("+++");       // 发送退出透传指令（绝对不能加 \r\n）
        delay_ms(1000);      // 强制等待1秒钟，这是退出透传的硬件要求
        force_exit_flag = 1; // 标记完毕，以后都不再发了
    }
    // ============================================================
    
    switch(step)
    {
        case 0:                                 /*0、重启*/
            if(esp8266_GetRxFlag == 1)
            {
                if(strstr((char *)esp8266_rxbuffer,"ready") != NULL)
                {
                    step = 1;
                }
                rep_flag = 0;
                esp8266_GetRxFlag = 0;
                memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);
            }
            else if (rep_flag == 0)
            {
                printf("AT+RST\r\n");
                rep_flag = 1;               
                timeout_counter = SysTick_GetMs();
            }
            break;

        case 1:                                    /*1、关闭 AT 回显功能*/
            if(esp8266_GetRxFlag == 1)
            {
                if(strstr((char *)esp8266_rxbuffer,"OK") != NULL)
                {
                    step = 2;  
                }
                rep_flag = 0;
                esp8266_GetRxFlag = 0;
                memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);
            }
            else if (rep_flag == 0)
            {
                printf("ATE0\r\n");
                rep_flag = 1;
                timeout_counter = SysTick_GetMs();
            }
            break;            
        
        case 2:                                  /*2、配置WIFI模式  Station 模式*/
            if(esp8266_GetRxFlag == 1)
            {
                if(strstr((char *)esp8266_rxbuffer,"OK") != NULL)
                {
                    step = 3;                   
                }
                rep_flag = 0;
                esp8266_GetRxFlag = 0;
                memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);
            }
            else if (rep_flag == 0)
            {
                printf("AT+CWMODE=1\r\n");
                rep_flag = 1;
                timeout_counter = SysTick_GetMs();
            }
            break;
                                   
        case 3:                              /*3、取消自动连接 上电不自动连接 AP*/	
            if(esp8266_GetRxFlag == 1)
            {
                if(strstr((char *)esp8266_rxbuffer,"OK") != NULL)
                {
                    step = 4;                   
                }
                rep_flag = 0;
                esp8266_GetRxFlag = 0;
                memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);
            }
            else if (rep_flag == 0)
            {
                printf("AT+CWAUTOCONN=0\r\n");
                rep_flag = 1;
                timeout_counter = SysTick_GetMs();
            }
            break;
 
        case 4:                             /*4、连接路由器*/	
            if(esp8266_GetRxFlag == 1)
            {
                if(strstr((char *)esp8266_rxbuffer,"OK") != NULL)
                {
                    step = 5;        
                    rep_flag = 0;
                }
                else if(strstr((char *)esp8266_rxbuffer,"ERROR") != NULL)
                {
                    rep_flag = 0;
                }              
                esp8266_GetRxFlag = 0;
                memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);
            }
            else if (rep_flag == 0)
            {
                printf("AT+CWJAP=\"%s\",\"%s\"\r\n",ID,PASSWORD);
                rep_flag = 1;
                timeout_counter = SysTick_GetMs();
            } 
            break;
            
        case 5:                                    /*5、配置单路连接模式*/	
            if(esp8266_GetRxFlag == 1)
            {
                if(strstr((char *)esp8266_rxbuffer,"OK") != NULL)
                {
                    step = 6;                   
                }
                rep_flag = 0;
                esp8266_GetRxFlag = 0;
                memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);
            }
            else if (rep_flag == 0)
            {
                printf("AT+CIPMUX=0\r\n");
                rep_flag = 1;
                timeout_counter = SysTick_GetMs();
            }
            break;
        
        case 6:                                    /*6、开启透传模式*/	
            if(esp8266_GetRxFlag == 1)
            {
                if(strstr((char *)esp8266_rxbuffer,"OK") != NULL)
                {
                    step = 7;                   
                }
                rep_flag = 0;
                esp8266_GetRxFlag = 0;
                memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);
            }
            else if (rep_flag == 0)
            {
                printf("AT+CIPMODE=1\r\n");
                rep_flag = 1;
                timeout_counter = SysTick_GetMs();
            }
            break;
            
        case 7:                              /*7、建立TCP连接*/	
            if(esp8266_GetRxFlag == 1)
            {
                if(strstr((char *)esp8266_rxbuffer,"OK") != NULL)
                {
                    step = 8;                   
                }
                else if(strstr((char *)esp8266_rxbuffer,"ERROR") != NULL)
                {
                    rep_flag = 0;
                }                  
                esp8266_GetRxFlag = 0;
                memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);
            }
            else if (rep_flag == 0)
            {
                printf("AT+CIPSTART=\"TCP\",\"%s\",%d\r\n",SERVER_IP,SERVER_PORT);
                rep_flag = 1;
                timeout_counter = SysTick_GetMs();
            }
            break;

        case 8:                                 /*8、进入透传模式，ESP8266 设备每次最大接收 2048 字节，最大发送 1460 字节；*/          
            if(esp8266_GetRxFlag == 1)
            {
                if(strstr((char *)esp8266_rxbuffer,">") != NULL)
                {
                    step = 9;                   
                }
                rep_flag = 0;
                esp8266_GetRxFlag = 0;
                memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);
            }
            else if (rep_flag == 0)
            {
                printf("AT+CIPSEND\r\n");
                rep_flag = 1;
                timeout_counter = SysTick_GetMs();
            }
            break;
            
        default: break;
    }
    
    return step;
}


/*发送mqtt连接报文
**return < 0 失败
**return > 0 成功  返回发送字节长度
*/
int transport_mqtt_connectmessage(void)
{
    // 初始化连接选项
    MQTTPacket_connectData options = MQTTPacket_connectData_initializer;

    // 设置连接参数
    options.MQTTVersion = 4;                       // MQTT 3.1.1
    options.cleansession = 1;                      // 清理会话
    options.keepAliveInterval = KEEPALIVE_TIME;   // 保持连接时长  
    options.clientID.cstring = CLIENTID;          //客户端标识符
    options.username.cstring = USERNAME;          // 用户名
    options.password.cstring = MQTTPASSWORD;      // 密码
    
    while(dma_transfer_complete == 0);
        
    // 序列化
    memset(esp8266_txbuffer,0,ESP8266_TX_BUFFER_SIZE);
    int serialized_len = MQTTSerialize_connect(esp8266_txbuffer, ESP8266_TX_BUFFER_SIZE, &options);

    if (serialized_len > 0) 
    {        
        // 这里可以发送到MQTT代理服务器
        transport_sendPacketBuffer(serialized_len);               
    }
    
	return serialized_len;
}


/*
**与服务端建立连接
**return STATE_CONN_FINISH 连接完成
*/
state_t connect_server(void)
{
    switch(state)
    {
        case STATE_IDLE: 
            if(esp8266_connect() == 9)      //进行WIFI、TCP连接
            {
                state = STATE_BASE_CONN_OK;
            }
            break;
            
        case STATE_BASE_CONN_OK:
            if(transport_mqtt_connectmessage() > 0)    //连接服务端
            {
                state = STATE_SEND_CONN_OK;
            }
            break;
            
        case STATE_SEND_CONN_OK:
            if(esp8266_GetRxFlag == 1)                //确认连接
            {
                if(MQTTDeserialize_connack(&sessionPresent,&connack_rc,esp8266_rxbuffer,esp8266_rxlen)==1)
                {
                    state = STATE_CONN_FINISH;
                }
                else
                {
                    state = STATE_BASE_CONN_OK;
                }
                memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);  
                esp8266_GetRxFlag = 0;
            }
            break;
            
         case STATE_CONN_FINISH: break;                                     
    }
    
    return state;
}

/*
** 返回发送的字符串长度
**return <= 0 失败
*/

int publish_qos0(char* topic,char* message) 
{    
    MQTTString topicName = MQTTString_initializer;
    topicName.cstring = topic;
    
    int payloadlen = strlen(message);
    
    while(dma_transfer_complete == 0);
    // 序列化
    memset(esp8266_txbuffer,0,ESP8266_TX_BUFFER_SIZE);
    int serialized_len = MQTTSerialize_publish(esp8266_txbuffer, ESP8266_TX_BUFFER_SIZE, 
                                      0,           // dup
                                      0,           // qos
                                      0,           // retained
                                      0,           // packetid (忽略)
                                      topicName, 
                                      (unsigned char*)message, 
                                      payloadlen);
                                      
    if (serialized_len > 0) 
    {        
        // 发送到MQTT代理服务器
        transport_sendPacketBuffer(serialized_len);               
    }
    
    return serialized_len;
}



// 订阅主题，使用QoS 0
int subscribe_qos0(void)
{
    static unsigned short packet_id = 1;
    
    // 准备主题过滤器
    MQTTString topicFilter = MQTTString_initializer;
    topicFilter.cstring = PRO_SUBTOPIC;
    
    int requestedQoS = 0;  // QoS 0
    
    while(dma_transfer_complete == 0);
    
    // 序列化SUBSCRIBE包
    memset(esp8266_txbuffer,0,ESP8266_TX_BUFFER_SIZE);
    int serialized_len = MQTTSerialize_subscribe(esp8266_txbuffer, ESP8266_TX_BUFFER_SIZE, 
                                                0,           // dup
                                                packet_id++, // 包ID (订阅需要包ID)
                                                1,           // 主题数量
                                                &topicFilter, // 主题列表
                                                &requestedQoS); // QoS=0
    
    if (serialized_len > 0)
    {
        // 发送订阅请求
        transport_sendPacketBuffer(serialized_len);       
    }
    
    return serialized_len;
}



// 处理SUBACK确认包
int process_suback(unsigned char* buffer, int buflen)
{
    unsigned short packetid;
    int count;
    int grantedQoSs[5]; // 5个主题的响应
    
    // 反序列化SUBACK包
    int rc = MQTTDeserialize_suback(&packetid, 5, &count, grantedQoSs, buffer, buflen);
    
    if (rc == 1) // 成功解析
    {                      
        for (int i = 0; i < count; i++)
        {
            if (grantedQoSs[i] == 0x80) // 0x80 表示订阅失败
            {
                rc = 0;
            }       
        }       
    }
    return rc;
}


/*
** 订阅topic
**成功 return SUBSCRIBE_FINISH
*/
subscribe_t subscribe_topic(void)
{   
    switch(subscribe)
    {
        case SUBSCRIBE_IDLE:
            if(subscribe_qos0() > 0)
            {
                subscribe = SUBSCRIBE_SEND_OK;
            }
            break;
            
        case SUBSCRIBE_SEND_OK:
            if(esp8266_GetRxFlag == 1)
            {
                if(process_suback(esp8266_rxbuffer,esp8266_rxlen) == 1)
                {
                    memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);  
                    esp8266_GetRxFlag = 0;
                    subscribe = SUBSCRIBE_FINISH;
                }
                else
                {
                    memset(esp8266_rxbuffer,0,ESP8266_RX_BUFFER_SIZE);  
                    esp8266_GetRxFlag = 0;
                    subscribe = SUBSCRIBE_IDLE;
                }                       
            }
            break;
            
        case SUBSCRIBE_FINISH: break;                                        
    }
    return subscribe;
}



//实现双缓冲区解析数据
int double_buf_parse(void)
{
    int temp = 0;
        
    if(esp8266_GetRxFlag == 1)
    {
        __disable_irq();
        copy_rxlen = esp8266_rxlen;
        memcpy(copy_buffdata,esp8266_rxbuffer,copy_rxlen);
        esp8266_GetRxFlag = 0;
        __enable_irq();
        temp = parse_getdata(copy_buffdata, copy_rxlen);
    }
    
    return temp;
}

/**
 * @brief 从接收到的数据中提取指定名称和类型的字段值
 * @param field_name 要提取的字段名（如"light"、"IndoorTemperature"）
 * @param field_type 要提取的字段类型（ TYPE_INT   TYPE_FLOAT   TYPE_STRING ）
 * @param out_val 输出参数：提取到的值（需根据类型传对应指针）
 *                - 整型：传int*
 *                - 浮点型：传double*
 *                - 字符串型：传char*（需提前分配足够空间）
 * @param out_len 输出缓冲区长度（仅字符串型需要，其他类型传0即可）
 * @return 0-成功，-1-失败（入参错误/字段不存在/类型不匹配）
 * @note 字符串型需保证out_val指向的缓冲区足够大，避免溢出
 */
int parse_params_field(const char* field_name, FieldType field_type, void* out_val, uint16_t out_len)
{
    // 1. 入参合法性检查（避免空指针/无效参数）
    if (field_name == NULL || *field_name == '\0' || out_val == NULL)
    {
        return -1;
    }
    // 字符串类型额外检查：输出缓冲区长度需大于0
    if (field_type == TYPE_STRING && out_len == 0)
    {
        return -1;
    }

    // 2. 解析JSON根节点    
    cJSON* root = cJSON_ParseWithLength((const char*)getpayload, getpayloadlen);
    if (root == NULL)
    {
        return -1;
    }

    // 3. 提取params字段
    cJSON* params = cJSON_GetObjectItem(root, "params");
    if (params == NULL || !cJSON_IsObject(params))
    {
        cJSON_Delete(root); // 释放内存，避免泄漏
        return -1;
    }

    // 4. 提取目标字段，并按指定类型校验+取值
    cJSON* target_field = cJSON_GetObjectItem(params, field_name);
    int ret = -1; // 默认失败
    if (target_field != NULL)
    {
        switch (field_type)
        {
            case TYPE_INT:
    if (cJSON_IsNumber(target_field))
    {
        *(int*)out_val = target_field->valueint;
        ret = 0;
    }
    else if (cJSON_IsBool(target_field))
    {
        *(int*)out_val = cJSON_IsTrue(target_field) ? 1 : 0;
        ret = 0;
    }
    else if (cJSON_IsString(target_field))  // 新增：兼容 enum 下发为字符串的情况
    {
        *(int*)out_val = atoi(cJSON_GetStringValue(target_field));
        ret = 0;
    }
    break;

            case TYPE_FLOAT:
                // 校验字段类型为数字，提取浮点值
                if (cJSON_IsNumber(target_field))
                {
                    *(double*)out_val = target_field->valuedouble;
                    ret = 0; // 成功
                }
                break;

            case TYPE_STRING:
                // 校验字段类型为字符串，安全拷贝（避免溢出）
                if (cJSON_IsString(target_field))
                {
                    const char* str_val = cJSON_GetStringValue(target_field);
                    strncpy((char*)out_val, str_val, out_len - 1);
                    ((char*)out_val)[out_len - 1] = '\0'; // 确保字符串结束符
                    ret = 0; // 成功
                }
                break;

            default:
                ret = -1; // 不支持的类型
                break;
        }
    }

    // 5. 释放JSON内存
    cJSON_Delete(root);

    return ret;
}

















