#include "test_MQTT_To_WS.h"

using namespace drogon;

// 新连接：创建订阅器，订阅房间
void test_MQTT_To_WS::handleNewConnection(const HttpRequestPtr &req,const WebSocketConnectionPtr &conn)  {
    // 从请求参数获取用户ID作为房间号
    std::string roomId = req->getParameter("userId");
    
    // 创建上下文
    auto context =  app().getRedisClient()->newSubscriber();
    
    // 订阅房间
    context->subscribe(
        "test",  // 房间号
        [conn](const std::string &, const std::string &msg) {
            std::cout<< "Redis消息: " << msg << std::endl;
            conn->send(msg);  // 收到消息就转发
        });
    
    conn->setContext(context); // 保存上下文到连接

    conn->send("Connected to room: " + roomId); // 发送欢迎消息
}

// 收到消息：发布到 Redis
void test_MQTT_To_WS::handleNewMessage(const WebSocketConnectionPtr &conn,
                        std::string &&message,
                        const WebSocketMessageType &type)  {
    if (type != WebSocketMessageType::Text) return;
    
    // 发布消息到 Redis（需要知道房间号）
    // 这里简化：假设发到固定房间，实际应该保存用户的房间号
    app().getRedisClient()->execCommandAsync(
        [](const nosql::RedisResult &) {},
        [](const nosql::RedisException &) {},
        "PUBLISH room1 %s",
        message.c_str());
}

// 连接关闭：自动清理
void test_MQTT_To_WS::handleConnectionClosed(const WebSocketConnectionPtr &conn)  {
    // subscriber_ 析构时会自动取消订阅
}
