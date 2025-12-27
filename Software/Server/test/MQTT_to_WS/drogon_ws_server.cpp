/**
 * @file drogon_ws_server.cpp
 * @brief Drogon WebSocket服务器 + MQTT客户端桥接
 *
 * 当手机通过WebSocket连接时，服务器会:
 * 1. 创建MQTT客户端连接到broker
 * 2. 订阅 device/data 话题
 * 3. 将收到的MQTT消息转发给WebSocket客户端
 */

#include <drogon/drogon.h>
#include <drogon/WebSocketController.h>
#include <mqtt_client_cpp.hpp>
#include <iostream>
#include <mutex>
#include <map>
#include <memory>

using namespace drogon;
namespace as = boost::asio;

// MQTT客户端类型定义
using MqttClient = decltype(MQTT_NS::make_async_client(std::declval<as::io_context&>(), "", ""));

// 全局io_context用于MQTT客户端
static std::shared_ptr<as::io_context> g_mqtt_ioc;
static std::unique_ptr<as::executor_work_guard<as::io_context::executor_type>> g_mqtt_work;
static std::thread g_mqtt_thread;

// 存储WebSocket连接和对应的MQTT客户端及设备ID
static std::mutex g_connections_mutex;
struct ConnectionInfo {
    MqttClient mqttClient;
    std::string deviceId;
};
static std::map<WebSocketConnectionPtr, ConnectionInfo> g_connections;

/**
 * @brief 初始化MQTT io_context线程
 * 在Drogon启动前调用
 */
void initMqttIoContext() {
    g_mqtt_ioc = std::make_shared<as::io_context>();
    g_mqtt_work = std::make_unique<as::executor_work_guard<as::io_context::executor_type>>(
        g_mqtt_ioc->get_executor()
    );
    g_mqtt_thread = std::thread([]() {
        std::cout << "[MQTT] io_context线程启动" << std::endl;
        g_mqtt_ioc->run();
        std::cout << "[MQTT] io_context线程结束" << std::endl;
    });
}

/**
 * @brief 停止MQTT io_context线程
 */
void stopMqttIoContext() {
    g_mqtt_work.reset();
    if (g_mqtt_thread.joinable()) {
        g_mqtt_thread.join();
    }
}

/**
 * @class DeviceWebSocket
 * @brief WebSocket控制器，桥接MQTT和WebSocket
 *
 * 当手机连接时，创建MQTT客户端订阅设备数据
 * 收到MQTT消息后转发给WebSocket客户端
 */
class DeviceWebSocket : public WebSocketController<DeviceWebSocket> {
public:
    // 注册WebSocket路径，支持设备ID参数
    WS_PATH_LIST_BEGIN
    WS_PATH_ADD("/device/{device_id}", Get);
    WS_PATH_LIST_END

    /**
     * @brief 新WebSocket连接建立时调用
     * @param req HTTP请求
     * @param wsConn WebSocket连接
     */
    void handleNewConnection(const HttpRequestPtr& req,
                            const WebSocketConnectionPtr& wsConn) override {
        // 从URL路径获取设备ID
        std::string device_id = req->getParameter("device_id");
        if (device_id.empty()) {
            device_id = "unknown";
        }

        std::cout << "[Drogon] 新WebSocket连接, 设备ID: " << device_id << std::endl;

        // 构造该设备的话题
        std::string topic_data = "device/" + device_id + "/data";
        std::string topic_control = "device/" + device_id + "/control";

        // 创建MQTT客户端
        auto mqttClient = MQTT_NS::make_async_client(*g_mqtt_ioc, "localhost", "1884");

        // 生成唯一客户端ID
        std::string clientId = "drogon_" + device_id + "_" +
                               std::to_string(reinterpret_cast<uintptr_t>(wsConn.get()));
        mqttClient->set_client_id(clientId);
        mqttClient->set_clean_session(true);

        // 保存连接映射
        {
            std::lock_guard<std::mutex> lock(g_connections_mutex);
            g_connections[wsConn] = {mqttClient, device_id};
        }

        // 捕获弱引用
        std::weak_ptr<WebSocketConnection> weakWsConn = wsConn;

        // MQTT连接成功回调
        mqttClient->set_connack_handler(
            [weakWsConn, mqttClient, topic_data, device_id](bool sp, MQTT_NS::connect_return_code rc) mutable {
                std::cout << "[MQTT] 连接结果: " << MQTT_NS::connect_return_code_to_str(rc) << std::endl;

                if (rc == MQTT_NS::connect_return_code::accepted) {
                    // 订阅该设备的数据话题
                    mqttClient->async_subscribe(topic_data, MQTT_NS::qos::at_most_once);
                    std::cout << "[MQTT] 已订阅 " << topic_data << std::endl;
                }
                return true;
            }
        );

        // MQTT收到消息回调 - 转发给WebSocket
        mqttClient->set_publish_handler(
            [weakWsConn](
                MQTT_NS::optional<std::uint16_t> packet_id,
                MQTT_NS::publish_options pubopts,
                MQTT_NS::buffer topic_name,
                MQTT_NS::buffer contents) {

                std::cout << "[MQTT] 收到消息 topic=" << topic_name
                          << " data=" << contents << std::endl;

                // 获取WebSocket连接
                auto wsConn = weakWsConn.lock();
                if (wsConn && wsConn->connected()) {
                    // 转发消息到WebSocket客户端
                    std::string msg(contents.data(), contents.size());
                    wsConn->send(msg);
                    std::cout << "[Drogon] 已转发到WebSocket" << std::endl;
                }
                return true;
            }
        );

        // MQTT关闭回调
        mqttClient->set_close_handler([]() {
            std::cout << "[MQTT] 连接已关闭" << std::endl;
        });

        // MQTT错误回调
        mqttClient->set_error_handler([](MQTT_NS::error_code ec) {
            std::cerr << "[MQTT] 错误: " << ec.message() << std::endl;
        });

        // 订阅确认回调
        mqttClient->set_suback_handler(
            [](std::uint16_t packet_id, std::vector<MQTT_NS::suback_return_code> results) {
                std::cout << "[MQTT] 订阅确认, packet_id=" << packet_id << std::endl;
                return true;
            }
        );

        // 连接到MQTT broker
        mqttClient->async_connect();

        // 通知客户端连接成功
        wsConn->send("Connected to device bridge");
    }

    /**
     * @brief 收到WebSocket消息时调用
     * @param message 消息内容
     * @param wsConn WebSocket连接
     * @param msgType 消息类型
     */
    void handleNewMessage(const WebSocketConnectionPtr& wsConn,
                         std::string&& message,
                         const WebSocketMessageType& msgType) override {
        std::cout << "[Drogon] 收到WebSocket消息: " << message << std::endl;

        // 如果需要，可以将消息发布到MQTT
        // 这里实现手机->单片机的反向通信
        std::lock_guard<std::mutex> lock(g_connections_mutex);
        auto it = g_connections.find(wsConn);
        if (it != g_connections.end()) {
            // 发布到该设备的控制话题
            std::string topic_control = "device/" + it->second.deviceId + "/control";
            it->second.mqttClient->async_publish(topic_control, message, MQTT_NS::qos::at_most_once);
            std::cout << "[MQTT] 已发布到 " << topic_control << std::endl;
        }
    }

    /**
     * @brief WebSocket连接关闭时调用
     * @param wsConn WebSocket连接
     */
    void handleConnectionClosed(const WebSocketConnectionPtr& wsConn) override {
        std::cout << "[Drogon] WebSocket连接关闭" << std::endl;

        // 清理MQTT客户端
        std::lock_guard<std::mutex> lock(g_connections_mutex);
        auto it = g_connections.find(wsConn);
        if (it != g_connections.end()) {
            it->second.mqttClient->async_disconnect();
            g_connections.erase(it);
        }
    }
};

/**
 * @brief 主函数
 */
int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "  Drogon WebSocket + MQTT Bridge" << std::endl;
    std::cout << "  WebSocket端口: 8080" << std::endl;
    std::cout << "  WebSocket路径: /device/{device_id}" << std::endl;
    std::cout << "  MQTT Broker: localhost:1884" << std::endl;
    std::cout << "========================================" << std::endl;

    // 初始化MQTT io_context
    initMqttIoContext();

    // 配置Drogon
    drogon::app()
        .setLogLevel(trantor::Logger::kInfo)
        .addListener("0.0.0.0", 8080)
        .setThreadNum(4);

    // 注册信号处理，用于优雅退出
    drogon::app().registerBeginningAdvice([]() {
        std::cout << "[Drogon] 服务已就绪" << std::endl;
    });

    std::cout << "[Drogon] 服务器启动中..." << std::endl;

    // 启动Drogon
    drogon::app().run();

    return 0;
}
