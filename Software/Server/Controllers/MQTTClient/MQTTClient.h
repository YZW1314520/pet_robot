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
    /**
    * @brief 客户端信息结构体
    * 包含发送回调函数和MQTT客户端
    */
    struct ClientInfo {
        std::function<void(const std::string&)> sendFunc;  // WS发送数据回调函数
        MqttClient client;                                  // MQTT客户端
    };

    std::shared_ptr<as::io_context> ioc; // MQTT的事件循环上下文
    std::unique_ptr<as::executor_work_guard<as::io_context::executor_type>> work_guard; // 防止io_context在没有任务时退出
    std::thread mqtt_thread; // 运行io_context的线程

    std::mutex m_mutex;                                    // 保护 m_clients
    std::map<std::string, ClientInfo> m_clients;           // ID -> 客户端信息


    const std::string broker_url; // 服务器地址
    const std::string port; // 端口号

    MqttClient send_client; // 发送MQTT客户端
    std::string send_client_id; // 发送MQTT客户端ID

public:
  std::mutex m_state_mutex;                              // 保护 m_client_states
  std::map<std::string, MQTTClientTypes> m_client_states; // ID -> 客户端状态

    MQTTClient(const std::string& broker_url, const std::string& port);//手动配置
    ~MQTTClient();

    /**
    * @brief 创建MQTT客户端并建立连接
    *
    * @param sendFunc 发送数据的回调函数
    * @param topics 需要订阅的MQTT话题列表
    * @return std::string 成功返回生成的客户端ID，失败返回空字符串
    */
    std::string add(std::function<void(const std::string&)> sendFunc, const std::vector<std::string>& topics);

    /**
    * @brief 断开指定ID的MQTT客户端
    *
    * @param clientId 客户端唯一标识
    * @return true  断开请求已成功发起
    * @return false 参数无效或连接不存在
    */
    bool del(const std::string& clientId);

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