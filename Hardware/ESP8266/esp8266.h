#ifndef ESP8266_H
#define ESP8266_H

#include "stm32f10x.h"
#include "MQTTPacket.h"

// JSON字段数据类型枚举
typedef enum 
{
    TYPE_INT = 0,    // 整型
    TYPE_FLOAT = 1,  // 浮点型
    TYPE_STRING = 2  // 字符串型
}FieldType;


typedef enum 
{
    STATE_IDLE = 0,            //WIFI模块处于空闲
    STATE_BASE_CONN_OK = 1,    //WIFI、TCP连接完成
    STATE_SEND_CONN_OK = 2,   //发送连接报文完成
    STATE_CONN_FINISH = 3     //连接完成
} state_t;

typedef enum 
{
    SUBSCRIBE_IDLE = 0,        //订阅处于空闲
    SUBSCRIBE_SEND_OK = 1,     //订阅发送完成
    SUBSCRIBE_FINISH = 2       //订阅完成
} subscribe_t;


#define KEEPALIVE_TIME       30     //保持连接时长

#define ID          "vivo X200 Pro"      //wifi名称               
#define PASSWORD   "0d000721"      //wifi密码

#define SERVER_IP       "mqtts.heclouds.com"          //服务器IP地址          
#define SERVER_PORT     1883                                                    //端口号

#define CLIENTID        "d"       
#define USERNAME        "i084obJHEF"
#define MQTTPASSWORD    "version=2018-10-31&res=products%2Fi084obJHEF%2Fdevices%2Fd&et=1841675193&method=md5&sign=BTC%2FBg1ohYNVvshZOwIwYQ%3D%3D"

#define PRO_PUBTOPIC   "$sys/i084obJHEF/d/thing/property/post" // 发布主题
#define PRO_SUBTOPIC   "$sys/i084obJHEF/d/thing/property/set"  // 订阅主题     


//放在主循环中进行连接  连接后才能进行调用以下函数
state_t connect_server(void);    

//订阅主题
subscribe_t subscribe_topic(void);

//实现双缓冲区解析数据
int double_buf_parse(void);

//发布 return<=0失败   腾讯云模板{"method":"report","clientToken":"123", "params":{"temp":10,"temp":10}}
int publish_qos0(char* topic,char* message) ;

//从接收到的数据中提取指定名称和类型的字段值
int parse_params_field(const char* field_name, FieldType field_type, void* out_val, uint16_t out_len);  



#endif











