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
#include <vector>
#include "../../../tool/SnowflakeIdGenerator/SnowflakeIdGenerator.h"
#include "../../../Software/Server/common/Types.h"

#include <drogon/WebSocketController.h>
#include <atomic>

namespace as = boost::asio;

/**
 * @brief MQTT客户端类型别名
 * 使用 decltype 自动推导 make_async_client 返回的类型
 * 因为 mqtt_cpp 库的客户端类型名很长很复杂，用别名简化代码
 */
using MqttClient = decltype(MQTT_NS::make_async_client(std::declval<as::io_context&>(), "", ""));



// MQTT 客户端
class MQTTClient {

private:

    std::shared_ptr<as::io_context> ioc; // MQTT的事件循环上下文
    std::unique_ptr<as::executor_work_guard<as::io_context::executor_type>> work_guard; // 防止io_context在没有任务时退出
    std::thread mqtt_thread; // 运行io_context的线程

    std::mutex m_mutex; // 互斥锁
    std::map<drogon::WebSocketConnectionPtr, MqttClient> m_clients; // WS连接 -> MQTT客户端 的映射

    const std::string broker_url; // 服务器地址
    const std::string port; // 端口号

    MqttClient send_client; // 发送MQTT客户端
    std::string send_client_id; // 发送MQTT客户端ID
    std::mutex client_mutex; // 互斥锁


public:
    std::map<std::string,std::atomic<MQTTClientTypes>> m_client_states; // 客户端状态

    MQTTClient(const std::string& broker_url, const std::string& port);//手动配置
    ~MQTTClient();

    /**
    * @brief 为WebSocket连接创建对应的MQTT客户端并建立连接
    *
    * @param wsConn WebSocket连接的智能指针，用于后续将MQTT消息转发给对应的客户端
    * @param topics 需要订阅的MQTT话题列表
    * @return true  连接请求已成功发起（注意：这是异步操作，返回true不代表连接已成功）
    * @return false 参数无效、连接已存在、或创建客户端失败
    *
    * @note 这是一个异步操作，实际连接结果通过回调函数处理：
    *       - connack_handler: 连接成功时触发，会将client保存到m_clients
    *       - error_handler: 连接失败时触发，会清理资源
    *       - close_handler: 连接关闭时触发，会从m_clients移除
    */
    bool add(const drogon::WebSocketConnectionPtr& wsConn, const std::vector<std::string>& topics); 

    /**
    * @brief 断开指定WebSocket连接对应的MQTT客户端
    *
    * @param wsConn 要断开的WebSocket连接
    * @return true  断开请求已成功发起
    * @return false 参数无效或连接不存在
    */
    bool del(const drogon::WebSocketConnectionPtr& wsConn);

    /**
    * @brief 发布消息
    *
    * @param MQTT_send_info 消息信息
    * @return true  发布成功
    * @return false 参数无效或发布失败
    */
    bool operator<<(const MQTT_send_info& MQTT_send_info); // 发布消息
};

#endif