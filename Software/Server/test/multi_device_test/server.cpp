/**
 * @file server.cpp
 * @brief 测试：一个用户(WS连接)订阅多个设备(MQTT话题)
 *
 * 验证一个MQTT客户端订阅多个设备话题，数据是否能正确区分
 */

#include <drogon/drogon.h>
#include <drogon/WebSocketController.h>
#include <mqtt_client_cpp.hpp>
#include <iostream>
#include <mutex>
#include <map>
#include <vector>

using namespace drogon;
namespace as = boost::asio;

using MqttClient = decltype(MQTT_NS::make_async_client(std::declval<as::io_context&>(), "", ""));

// 全局MQTT io_context
static std::shared_ptr<as::io_context> g_mqtt_ioc;
static std::unique_ptr<as::executor_work_guard<as::io_context::executor_type>> g_mqtt_work;
static std::thread g_mqtt_thread;

// 连接管理
static std::mutex g_mutex;
static std::map<WebSocketConnectionPtr, MqttClient> g_connections;

// ========== 模拟数据库：获取用户绑定的设备列表 ==========
std::vector<std::string> getUserDevices(const std::string& user_id) {
    // 测试预设：用户绑定设备 0, 1, 2, 3
    return {"0", "1", "2", "3"};
}

void initMqttIoContext() {
    g_mqtt_ioc = std::make_shared<as::io_context>();
    g_mqtt_work = std::make_unique<as::executor_work_guard<as::io_context::executor_type>>(
        g_mqtt_ioc->get_executor()
    );
    g_mqtt_thread = std::thread([]() {
        std::cout << "[MQTT] io_context线程启动" << std::endl;
        g_mqtt_ioc->run();
    });
}

void stopMqttIoContext() {
    g_mqtt_work.reset();
    if (g_mqtt_thread.joinable()) {
        g_mqtt_thread.join();
    }
}

/**
 * @class MultiDeviceWS
 * @brief 一个WS连接订阅多个设备
 */
class MultiDeviceWS : public WebSocketController<MultiDeviceWS> {
public:
    WS_PATH_LIST_BEGIN
    WS_ADD_PATH_VIA_REGEX("/ws/([^/]+)", Get);
    WS_PATH_LIST_END

    void handleNewConnection(const HttpRequestPtr& req,
                            const WebSocketConnectionPtr& wsConn) override {
        std::string user_id = req->getParameter("user_id");
        if (user_id.empty()) user_id = "test";

        std::cout << "\n[WS] 用户连接: " << user_id << std::endl;

        // 获取用户绑定的设备列表（模拟数据库查询）
        auto devices = getUserDevices(user_id);
        std::cout << "[WS] 用户绑定设备: ";
        for (const auto& d : devices) std::cout << d << " ";
        std::cout << std::endl;

        // 创建一个MQTT客户端
        auto mqttClient = MQTT_NS::make_async_client(*g_mqtt_ioc, "localhost", "1884");
        mqttClient->set_client_id("user_" + user_id);
        mqttClient->set_clean_session(true);

        {
            std::lock_guard<std::mutex> lock(g_mutex);
            g_connections[wsConn] = mqttClient;
        }

        std::weak_ptr<WebSocketConnection> weakWs = wsConn;

        // MQTT连接成功后，订阅所有设备话题
        mqttClient->set_connack_handler(
            [weakWs, mqttClient, devices](bool sp, MQTT_NS::connect_return_code rc) mutable {
                std::cout << "[MQTT] 连接: " << MQTT_NS::connect_return_code_to_str(rc) << std::endl;
                if (rc == MQTT_NS::connect_return_code::accepted) {
                    // 订阅所有设备的话题
                    for (const auto& dev_id : devices) {
                        std::string topic = "device/" + dev_id + "/data";
                        mqttClient->async_subscribe(topic, MQTT_NS::qos::at_most_once);
                        std::cout << "[MQTT] 订阅: " << topic << std::endl;
                    }
                }
                return true;
            }
        );

        // 收到MQTT消息，转发给WS客户端
        mqttClient->set_publish_handler(
            [weakWs](MQTT_NS::optional<std::uint16_t> packet_id,
                     MQTT_NS::publish_options pubopts,
                     MQTT_NS::buffer topic_name,
                     MQTT_NS::buffer contents) {

                std::cout << "[MQTT] 收到 topic=" << topic_name << " data=" << contents << std::endl;

                auto ws = weakWs.lock();
                if (ws && ws->connected()) {
                    // 转发时带上话题信息，方便客户端区分来源
                    std::string msg = "[" + std::string(topic_name) + "] " + std::string(contents);
                    ws->send(msg);
                }
                return true;
            }
        );

        mqttClient->set_close_handler([]() {
            std::cout << "[MQTT] 连接关闭" << std::endl;
        });

        mqttClient->set_error_handler([](MQTT_NS::error_code ec) {
            std::cerr << "[MQTT] 错误: " << ec.message() << std::endl;
        });

        mqttClient->async_connect();
        wsConn->send("Connected, subscribing to devices: 0,1,2,3");
    }

    void handleNewMessage(const WebSocketConnectionPtr& wsConn,
                         std::string&& message,
                         const WebSocketMessageType& msgType) override {
        std::cout << "[WS] 收到消息: " << message << std::endl;
    }

    void handleConnectionClosed(const WebSocketConnectionPtr& wsConn) override {
        std::cout << "[WS] 连接关闭" << std::endl;
        std::lock_guard<std::mutex> lock(g_mutex);
        auto it = g_connections.find(wsConn);
        if (it != g_connections.end()) {
            it->second->async_disconnect();
            g_connections.erase(it);
        }
    }
};

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "  多设备测试服务器" << std::endl;
    std::cout << "  WS路径: /user/{user_id}" << std::endl;
    std::cout << "  MQTT Broker: localhost:1884" << std::endl;
    std::cout << "==========================================" << std::endl;

    initMqttIoContext();

    drogon::app()
        .setLogLevel(trantor::Logger::kInfo)
        .addListener("0.0.0.0", 8080)
        .setThreadNum(2);

    drogon::app().run();
    stopMqttIoContext();
    return 0;
}
