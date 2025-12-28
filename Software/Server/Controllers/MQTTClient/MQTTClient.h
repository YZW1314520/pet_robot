#ifndef MQTTCLIENT_H
#define MQTTCLIENT_H

#include <mqtt_client_cpp.hpp>
#include <mqtt/config.hpp>
#include <mqtt/client.hpp>
#include <mqtt/setup_log.hpp>
#include <mqtt/broker/broker.hpp>
#include <mqtt/broker/broker_t.hpp>
#include <mqtt/broker/broker_options.hpp>
#include <mqtt/broker/broker_options_t.hpp>
#include <mqtt/broker/broker_options_t.hpp>
// MQTT 客户端
class MQTTClient {

  private:
    std::shared_ptr<as::io_context> ioc; // MQTT的事件循环上下文
    std::unique_ptr<as::executor_work_guard<as::io_context::executor_type>> work_guard; // 防止io_context在没有任务时退出
    std::thread mqtt_thread; // 运行io_context的线程

    std::mutex m_mutex; // 互斥锁
    std::map<std::string, std::shared_ptr<MQTT_NS::async_client>> m_clients; // 存储WebSocket连接和MQTT客户端的对应关系,方便在WS断开时清理MQTT客户端

    const std::string broker_url; // 服务器地址
    const std::string port; // 端口号

public:
    MQTTClient(const std::string& broker_url, const std::string& port);//手动配置
    MQTTClient(const std::string& config_path); // 从配置文件中读取配置
    ~MQTTClient();

    bool operator+=(const std::string& topic); // 增加链接
    bool operator-=(const std::string& topic); // 减少链接
    bool operator=(const std::string& topic);  // 设置订阅
    bool operator<<(const std::string& topic); // 发布消息
    bool operator>>(const std::string& topic); // 接收消息
};

#endif