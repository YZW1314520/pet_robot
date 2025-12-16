#include "MqttBridge.h"
#include <drogon/drogon.h>
#include <iostream>

using namespace drogon;

// 当收到 MQTT 消息时，这个函数会被触发
void MqttBridge::on_message(struct mosquitto *mosq, void *obj, const struct mosquitto_message *msg)
{
    // 1. 把收到的 MQTT 消息转成字符串
    std::string topic(static_cast<char*>(msg->topic)); // 主题
    std::string payload(static_cast<char*>(msg->payload)); // 内容
    
    std::cout << "[MQTT] 收到: " << topic << " -> " << payload << std::endl;

    // 2. 【关键一步】把消息通过 Drogon 的 Pub/Sub 广播给浏览器！
    // 这里的 "chatroom" 就是你刚才 WebSocket 里订阅的那个频道
    app().publish("chatroom", "MQTT消息: " + payload);
}

void MqttBridge::initAndStart(const Json::Value &config)
{
    // 初始化 mosquitto 库
    mosquitto_lib_init();

    // 创建一个新的 MQTT 客户端
    mosq_ = mosquitto_new("DrogonServer", true, nullptr);

    // 设置收到消息时的回调函数
    mosquitto_message_callback_set(mosq_, on_message);

    // 连接到本地的 Mosquitto 服务器 (localhost, 1883端口, 60秒心跳)
    int ret = mosquitto_connect(mosq_, "127.0.0.1", 1883, 60);

    if(ret != MOSQ_ERR_SUCCESS) {
        std::cerr << "MQTT 连接失败！" << std::endl;
        return;
    }

    // 订阅 ESP32 发消息的主题，比如 "sensor/data"
    mosquitto_subscribe(mosq_, nullptr, "sensor/data", 0);

    // 开启后台线程处理网络消息
    mosquitto_loop_start(mosq_);
    
    std::cout << "✅ MQTT 插件启动成功！正在监听 sensor/data..." << std::endl;
}

void MqttBridge::shutdown()
{
    // 清理工作
    if(mosq_) {
        mosquitto_disconnect(mosq_);
        mosquitto_loop_stop(mosq_, true);
        mosquitto_destroy(mosq_);
    }
    mosquitto_lib_cleanup();
}
