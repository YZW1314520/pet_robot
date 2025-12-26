# Drogon PubSubService 技术文档

## 文档版本
- 版本：1.0
- 日期：2025-12-13
- 适用框架：Drogon Web Framework

---

## 1. 概述

### 1.1 背景问题

在 WebSocket 应用中，经常需要实现"服务器主动向指定用户推送消息"的功能。Drogon 框架**没有**提供 `getWebSocketConnectionSet()` 这样的 API 来获取所有 WebSocket 连接。

### 1.2 解决方案

Drogon 提供了 `PubSubService`（发布-订阅服务）来解决这个问题。通过为每个用户分配独立的频道，实现精准推送。

### 1.3 核心原理

```
用户A连接 → 订阅频道"user:A" → 服务器发布消息到"user:A" → 只有用户A收到
用户B连接 → 订阅频道"user:B" → 服务器发布消息到"user:B" → 只有用户B收到
```

**关键点**：不同频道之间完全隔离，互不干扰。

---

## 2. 核心概念

### 2.1 PubSubService 是什么

`PubSubService` 是一个发布-订阅模式的消息分发系统，定义在 `<drogon/PubSubService.h>` 中。

**三个核心操作**：
- **subscribe(频道名, 回调函数)**：订阅一个频道
- **publish(频道名, 消息)**：向频道发布消息
- **unsubscribe(频道名, 订阅ID)**：取消订阅

### 2.2 频道（Topic）

频道是一个字符串标识符，用于区分不同的消息接收者。

**命名规范建议**：
- 用户频道：`"user:{userId}"`
- 设备频道：`"device:{deviceId}"`
- 群组频道：`"group:{groupId}"`
- 广播频道：`"broadcast"`

### 2.3 订阅者（Subscriber）

每个 WebSocket 连接可以订阅一个或多个频道。订阅时会返回一个 `SubscriberID`，用于后续取消订阅。

---

## 3. 基础实现

### 3.1 头文件定义

```cpp
// UserPushController.h
#pragma once
#include <drogon/WebSocketController.h>
#include <drogon/PubSubService.h>

class UserPushController : public drogon::WebSocketController<UserPushController>
{
  public:
    // WebSocket 生命周期回调
    void handleNewConnection(const HttpRequestPtr &req,
                           const WebSocketConnectionPtr &conn) override;

    void handleConnectionClosed(const WebSocketConnectionPtr &conn) override;

    void handleNewMessage(const WebSocketConnectionPtr &conn,
                         std::string &&message,
                         const WebSocketMessageType &type) override;

    // 静态方法：向指定用户推送消息
    static void pushMessageToUser(const std::string &userId,
                                  const std::string &message);

    // 路径注册
    WS_PATH_LIST_BEGIN
    WS_PATH_ADD("/ws", Get);
    WS_PATH_LIST_END

  private:
    // 用户上下文信息
    struct UserContext
    {
        std::string userId;
        drogon::SubscriberID subscriberId;
    };

    // 静态 PubSubService 实例（所有连接共享）
    static drogon::PubSubService<std::string> pubsubService_;
};
```

### 3.2 实现文件

```cpp
// UserPushController.cc
#include "UserPushController.h"

// 定义静态成员变量
drogon::PubSubService<std::string> UserPushController::pubsubService_;

// 新连接建立时调用
void UserPushController::handleNewConnection(const HttpRequestPtr &req,
                                             const WebSocketConnectionPtr &conn)
{
    // 步骤1：从请求中获取用户ID
    std::string userId = req->getParameter("userId");

    if (userId.empty())
    {
        LOG_ERROR << "连接缺少 userId 参数";
        conn->send("错误：缺少 userId 参数");
        conn->forceClose();
        return;
    }

    LOG_INFO << "用户 [" << userId << "] 建立 WebSocket 连接";

    // 步骤2：订阅该用户的专属频道
    auto subscriberId = pubsubService_.subscribe(
        "user:" + userId,  // 频道名称
        [conn](const std::string &topic, const std::string &message) {
            // 当有消息发布到该频道时，此回调被触发
            // 通过 WebSocket 连接将消息推送给客户端
            conn->send(message);
            LOG_DEBUG << "推送消息到频道 [" << topic << "]: " << message;
        }
    );

    // 步骤3：将用户信息保存到连接上下文中
    auto context = std::make_shared<UserContext>();
    context->userId = userId;
    context->subscriberId = subscriberId;
    conn->setContext(context);

    // 步骤4：发送欢迎消息
    conn->send("连接成功，欢迎用户 " + userId);
}

// 连接关闭时调用
void UserPushController::handleConnectionClosed(const WebSocketConnectionPtr &conn)
{
    // 步骤1：从连接上下文获取用户信息
    auto context = conn->getContext<UserContext>();

    if (context)
    {
        LOG_INFO << "用户 [" << context->userId << "] 断开连接";

        // 步骤2：取消订阅该用户的频道
        pubsubService_.unsubscribe("user:" + context->userId,
                                   context->subscriberId);
    }
}

// 收到客户端消息时调用
void UserPushController::handleNewMessage(const WebSocketConnectionPtr &conn,
                                         std::string &&message,
                                         const WebSocketMessageType &type)
{
    if (type == WebSocketMessageType::Text)
    {
        LOG_DEBUG << "收到客户端消息: " << message;

        // 可以在这里处理客户端发来的消息
        conn->send("服务器已收到: " + message);
    }
}

// 静态方法：向指定用户推送消息
void UserPushController::pushMessageToUser(const std::string &userId,
                                          const std::string &message)
{
    // 发布消息到该用户的频道
    // 只有订阅了 "user:{userId}" 的连接会收到此消息
    pubsubService_.publish("user:" + userId, message);

    LOG_INFO << "向用户 [" << userId << "] 推送消息: " << message;
}
```

---

## 4. 使用方式

### 4.1 客户端连接

**JavaScript 示例**：
```javascript
// 连接时传入 userId 参数
const ws = new WebSocket('ws://localhost:8080/ws?userId=123');

ws.onopen = () => {
    console.log('WebSocket 连接已建立');
};

ws.onmessage = (event) => {
    console.log('收到服务器推送:', event.data);
};

ws.onerror = (error) => {
    console.error('WebSocket 错误:', error);
};

ws.onclose = () => {
    console.log('WebSocket 连接已关闭');
};
```

### 4.2 服务器推送消息

#### 4.2.1 在 HTTP 接口中推送

```cpp
// 创建一个 HTTP 接口用于触发推送
void AdminController::sendNotification(const HttpRequestPtr &req,
                                       std::function<void(const HttpResponsePtr &)> &&callback)
{
    std::string userId = req->getParameter("userId");
    std::string message = req->getParameter("message");

    // 调用静态方法推送消息
    UserPushController::pushMessageToUser(userId, message);

    Json::Value json;
    json["status"] = "success";
    json["message"] = "消息已推送";

    auto resp = HttpResponse::newHttpJsonResponse(json);
    callback(resp);
}
```

**测试命令**：
```bash
curl "http://localhost:8080/admin/send?userId=123&message=你好"
```

#### 4.2.2 在定时器中推送

```cpp
// 在 main 函数中设置定时器
int main()
{
    // 每隔 30 秒向用户 123 推送一次消息
    drogon::app().getLoop()->runEvery(30.0, []() {
        UserPushController::pushMessageToUser("123", "定时推送：系统运行正常");
    });

    drogon::app().addListener("0.0.0.0", 8080).run();
}
```

#### 4.2.3 在后台任务中推送

```cpp
// 在其他线程中执行耗时任务后推送结果
void processUserTask(const std::string &userId)
{
    std::thread([userId]() {
        // 模拟耗时操作
        std::this_thread::sleep_for(std::chrono::seconds(5));

        // 任务完成后推送通知
        UserPushController::pushMessageToUser(userId, "任务处理完成");
    }).detach();
}
```

---

## 5. 进阶功能

### 5.1 一个用户多个设备同时在线

```cpp
void handleNewConnection(const HttpRequestPtr &req,
                        const WebSocketConnectionPtr &conn)
{
    std::string userId = req->getParameter("userId");
    std::string deviceId = req->getParameter("deviceId");

    // 订阅用户级别频道（所有设备共享）
    auto userSubId = pubsubService_.subscribe(
        "user:" + userId,
        [conn](const std::string &, const std::string &msg) {
            conn->send(msg);
        }
    );

    // 订阅设备级别频道（单个设备专属）
    auto deviceSubId = pubsubService_.subscribe(
        "device:" + deviceId,
        [conn](const std::string &, const std::string &msg) {
            conn->send(msg);
        }
    );

    // 保存两个订阅ID到上下文
    struct MultiDeviceContext {
        std::string userId;
        std::string deviceId;
        drogon::SubscriberID userSubId;
        drogon::SubscriberID deviceSubId;
    };

    auto context = std::make_shared<MultiDeviceContext>();
    context->userId = userId;
    context->deviceId = deviceId;
    context->userSubId = userSubId;
    context->deviceSubId = deviceSubId;
    conn->setContext(context);
}

// 推送给用户的所有设备
pubsubService_.publish("user:123", "所有设备都会收到");

// 推送给特定设备
pubsubService_.publish("device:abc123", "只有这个设备收到");
```

### 5.2 群组消息

```cpp
// 用户加入群组
void joinGroup(const WebSocketConnectionPtr &conn,
               const std::string &groupId)
{
    auto subId = pubsubService_.subscribe(
        "group:" + groupId,
        [conn](const std::string &, const std::string &msg) {
            conn->send(msg);
        }
    );

    // 保存订阅ID...
}

// 向群组发送消息
void sendToGroup(const std::string &groupId, const std::string &message)
{
    pubsubService_.publish("group:" + groupId, message);
}
```

### 5.3 全局广播

```cpp
// 所有用户连接时都订阅广播频道
void handleNewConnection(const HttpRequestPtr &req,
                        const WebSocketConnectionPtr &conn)
{
    // ... 其他订阅 ...

    // 订阅全局广播频道
    auto broadcastSubId = pubsubService_.subscribe(
        "broadcast",
        [conn](const std::string &, const std::string &msg) {
            conn->send(msg);
        }
    );

    // 保存订阅ID...
}

// 广播给所有在线用户
void broadcastToAll(const std::string &message)
{
    pubsubService_.publish("broadcast", message);
}
```

---

## 6. 常见问题

### 6.1 如何判断用户是否在线？

```cpp
bool isUserOnline(const std::string &userId)
{
    // 检查该用户的频道是否有订阅者
    return !pubsubService_.isTopicEmpty("user:" + userId);
}
```

### 6.2 如何获取在线用户列表？

`PubSubService` 不直接提供此功能，需要自己维护：

```cpp
class UserPushController : public drogon::WebSocketController<UserPushController>
{
  private:
    static std::unordered_set<std::string> onlineUsers_;
    static std::mutex onlineUsersMutex_;

  public:
    void handleNewConnection(...)
    {
        // ... 订阅逻辑 ...

        {
            std::lock_guard<std::mutex> lock(onlineUsersMutex_);
            onlineUsers_.insert(userId);
        }
    }

    void handleConnectionClosed(...)
    {
        // ... 取消订阅逻辑 ...

        {
            std::lock_guard<std::mutex> lock(onlineUsersMutex_);
            onlineUsers_.erase(context->userId);
        }
    }

    static std::vector<std::string> getOnlineUsers()
    {
        std::lock_guard<std::mutex> lock(onlineUsersMutex_);
        return std::vector<std::string>(onlineUsers_.begin(), onlineUsers_.end());
    }
};

// 定义静态成员
std::unordered_set<std::string> UserPushController::onlineUsers_;
std::mutex UserPushController::onlineUsersMutex_;
```

### 6.3 消息会丢失吗？

**在线用户**：消息立即推送，不会丢失。

**离线用户**：`PubSubService` 不会保存消息，需要自己实现离线消息存储：

```cpp
// 推送消息时检查用户是否在线
void pushMessageToUser(const std::string &userId, const std::string &message)
{
    if (pubsubService_.isTopicEmpty("user:" + userId))
    {
        // 用户离线，保存到数据库
        saveOfflineMessage(userId, message);
        LOG_INFO << "用户 [" << userId << "] 离线，消息已保存";
    }
    else
    {
        // 用户在线，直接推送
        pubsubService_.publish("user:" + userId, message);
        LOG_INFO << "向用户 [" << userId << "] 推送消息";
    }
}

// 用户上线时发送离线消息
void handleNewConnection(...)
{
    // ... 订阅逻辑 ...

    // 获取并发送离线消息
    auto offlineMessages = getOfflineMessages(userId);
    for (const auto &msg : offlineMessages)
    {
        conn->send(msg);
    }

    // 清除已发送的离线消息
    clearOfflineMessages(userId);
}
```

### 6.4 性能如何？

**PubSubService 性能特点**：
- 使用 `std::shared_mutex` 实现读写锁，读操作（publish）可以并发
- 适合中小规模应用（几千到几万个连接）
- 单机部署，不支持跨服务器

**大规模应用建议**：
- 使用 Redis 的 Pub/Sub 功能
- 参考示例：`examples/redis_chat/controllers/Chat.cc`

### 6.5 如何实现跨服务器推送？

使用 Redis 作为消息中间件：

```cpp
void handleNewConnection(const HttpRequestPtr &req,
                        const WebSocketConnectionPtr &conn)
{
    std::string userId = req->getParameter("userId");

    // 获取 Redis 客户端
    auto redisClient = drogon::app().getRedisClient();

    // 创建 Redis 订阅者
    auto subscriber = redisClient->newSubscriber();

    // 订阅 Redis 频道
    subscriber->subscribe(
        "user:" + userId,
        [conn](const std::string &channel, const std::string &message) {
            conn->send(message);
        }
    );

    // 保存订阅者到上下文
    conn->setContext(subscriber);
}

// 推送消息（会推送到所有服务器上该用户的连接）
void pushMessageToUser(const std::string &userId, const std::string &message)
{
    auto redisClient = drogon::app().getRedisClient();

    redisClient->execCommandAsync(
        [](const drogon::nosql::RedisResult &) {},
        [](const drogon::nosql::RedisException &e) {
            LOG_ERROR << "Redis publish 失败: " << e.what();
        },
        "PUBLISH user:%s %s",
        userId.c_str(),
        message.c_str()
    );
}
```

---

## 7. 完整示例项目

### 7.1 项目结构

```
project/
├── controllers/
│   ├── UserPushController.h
│   └── UserPushController.cc
├── main.cc
└── config.json
```

### 7.2 main.cc

```cpp
#include <drogon/HttpAppFramework.h>
#include "controllers/UserPushController.h"

int main()
{
    // 加载配置文件
    drogon::app().loadConfigFile("config.json");

    // 设置定时任务示例
    drogon::app().getLoop()->runEvery(60.0, []() {
        // 每分钟向所有在线用户广播系统时间
        auto now = trantor::Date::now().toFormattedString(false);
        UserPushController::pushMessageToUser("broadcast", "系统时间: " + now);
    });

    // 启动应用
    LOG_INFO << "服务器启动在 http://0.0.0.0:8080";
    drogon::app().run();

    return 0;
}
```

### 7.3 config.json

```json
{
    "listeners": [
        {
            "address": "0.0.0.0",
            "port": 8080,
            "https": false
        }
    ],
    "threads_num": 4,
    "log": {
        "log_path": "./logs",
        "logfile_base_name": "drogon",
        "log_size_limit": 100000000,
        "log_level": "DEBUG"
    }
}
```

---

## 8. 最佳实践

### 8.1 频道命名规范

```cpp
// 推荐的命名方式
"user:{userId}"           // 用户频道
"device:{deviceId}"       // 设备频道
"group:{groupId}"         // 群组频道
"room:{roomId}"           // 房间频道
"broadcast"               // 全局广播
"system:admin"            // 系统管理员频道
```

### 8.2 错误处理

```cpp
void handleNewConnection(const HttpRequestPtr &req,
                        const WebSocketConnectionPtr &conn)
{
    try
    {
        std::string userId = req->getParameter("userId");

        if (userId.empty())
        {
            throw std::runtime_error("缺少 userId 参数");
        }

        // 验证 userId 格式
        if (!isValidUserId(userId))
        {
            throw std::runtime_error("无效的 userId 格式");
        }

        // 订阅逻辑...
    }
    catch (const std::exception &e)
    {
        LOG_ERROR << "连接建立失败: " << e.what();
        conn->send("错误: " + std::string(e.what()));
        conn->forceClose();
    }
}
```

### 8.3 日志记录

```cpp
void pushMessageToUser(const std::string &userId, const std::string &message)
{
    LOG_INFO << "推送消息 [userId=" << userId << ", message=" << message << "]";

    if (pubsubService_.isTopicEmpty("user:" + userId))
    {
        LOG_WARN << "用户 [" << userId << "] 不在线，消息未推送";
        return;
    }

    pubsubService_.publish("user:" + userId, message);
    LOG_DEBUG << "消息推送成功";
}
```

### 8.4 线程安全

`PubSubService` 本身是线程安全的，可以在任何线程中调用 `publish` 方法：

```cpp
// 在 HTTP 线程中推送
void httpHandler(...)
{
    UserPushController::pushMessageToUser("123", "消息");
}

// 在定时器线程中推送
drogon::app().getLoop()->runEvery(10.0, []() {
    UserPushController::pushMessageToUser("123", "消息");
});

// 在自定义线程中推送
std::thread([]() {
    UserPushController::pushMessageToUser("123", "消息");
}).detach();
```

---

## 9. 总结

### 9.1 核心要点

1. **PubSubService 是 Drogon 推荐的 WebSocket 消息推送方案**
2. **每个用户订阅独立的频道，实现精准推送**
3. **不需要手动管理连接集合，框架自动处理**
4. **支持多频道订阅，灵活实现各种推送场景**

### 9.2 适用场景

- ✅ 即时通讯（IM）
- ✅ 消息通知推送
- ✅ 实时数据更新（股票、监控等）
- ✅ 在线协作（文档编辑、白板等）
- ✅ 游戏服务器

### 9.3 不适用场景

- ❌ 超大规模应用（百万级连接）→ 建议用 Redis Pub/Sub
- ❌ 需要消息持久化 → 需要自己实现离线消息存储
- ❌ 跨服务器推送 → 需要使用 Redis 作为消息中间件

---

## 10. 参考资料

- Drogon 官方文档：https://github.com/drogonframework/drogon/wiki
- PubSubService 头文件：`lib/inc/drogon/PubSubService.h`
- WebSocket 示例：`examples/websocket_server/WebSocketServer.cc`
- Redis 聊天示例：`examples/redis_chat/controllers/Chat.cc`

---

**文档结束**
