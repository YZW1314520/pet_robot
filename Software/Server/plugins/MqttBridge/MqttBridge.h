#pragma once
#include <drogon/plugins/Plugin.h>
#include <mosquitto.h> // 引入 MQTT 库

class MqttBridge : public drogon::Plugin<MqttBridge>
{
public:
    MqttBridge() {}
    ~MqttBridge() {}

    // 插件初始化
    void initAndStart(const Json::Value &config) override;

    // 插件关闭
    void shutdown() override;

private:
    struct mosquitto *mosq_ = nullptr; // MQTT 连接对象
    
    // 收到 MQTT 消息时的回调函数（静态函数）
    static void on_message(struct mosquitto *mosq, void *obj, const struct mosquitto_message *msg);
};
