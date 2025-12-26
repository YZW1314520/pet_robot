#ifndef _test_MQTT_To_WS_h
#define _test_MQTT_To_WS_h

#include <drogon/WebSocketController.h>
using namespace drogon;
// ============ 极简版 WebSocket 聊天室示例 ============
// 需要包含 PubSubService.h 才能使用 Topic 和 SubscriberID
#include <drogon/drogon.h>
#include <drogon/PubSubService.h>  // 必须包含这个头文件


class test_MQTT_To_WS : public WebSocketController<test_MQTT_To_WS> {
public:
    // 新连接：创建订阅器，订阅房间
    void handleNewConnection(const HttpRequestPtr &req,const WebSocketConnectionPtr &conn) override ;

    // 收到消息：发布到 Redis
    void handleNewMessage(const WebSocketConnectionPtr &conn,
                         std::string &&message,
                         const WebSocketMessageType &type) override ;

    // 连接关闭：自动清理
    void handleConnectionClosed(const WebSocketConnectionPtr &conn) override ;

    WS_PATH_LIST_BEGIN
    WS_PATH_ADD("/chat");
    WS_PATH_LIST_END
};


#endif /* _test_MQTT_To_WS_h */