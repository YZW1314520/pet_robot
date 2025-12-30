#ifndef _Types_H_
#define _Types_H_

#include <mqtt/qos.hpp>

// =================== 枚举 ===================
enum MQTTClientTypes
{
    Connecting = 0,   //连接中
    Connected = 1,    //连接成功
    Disconnecting = 2,//断开连接中
    Disconnected = 3, //断开连接
    Error = 4         //错误
};


// =================== 结构体 ===================

struct MQTT_send_info {
    std::string topic;     //话题（必须）
    std::string message;   //消息内容（必须）
    MQTT_NS::qos qos;     //等级（必须）
  };

#endif