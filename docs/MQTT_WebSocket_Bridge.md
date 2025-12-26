# MQTT转WebSocket桥接测试文档

## 项目概述

本项目实现了一个MQTT到WebSocket的消息桥接系统，用于将ESP32通过MQTT发送的消息转发到WebSocket客户端。

## 系统架构

```
ESP32/MQTT客户端
    ↓ (MQTT协议, 端口1884)
MQTT服务端 (mqtt_server_test)
    ↓ (Redis PUBLISH)
Redis (消息队列)
    ↓ (Redis订阅)
WebSocket服务端 (Drogon)
    ↓ (WebSocket协议, 端口8080)
Web客户端/移动端
```

## 核心组件

### 1. MQTT服务端类 (MQTTServerTest)

**文件位置：**
- 头文件：`Software/Server/test/mqtt_server_test.h`
- 实现文件：`Software/Server/test/mqtt_server_test.cpp`

**主要功能：**
- 监听MQTT客户端连接（默认端口1884）
- 接收MQTT消息
- 将消息通过Redis PUBLISH转发到指定topic
- 支持后台线程运行（非阻塞）

**关键方法：**
```cpp
// 构造函数，指定监听端口
MQTTServerTest(uint16_t port = 1884);

// 启动服务端（非阻塞，后台线程运行）
void start();

// 停止服务端
void stop();

// 启动服务端并运行（阻塞式，用于单独测试）
void run();
```

**工作流程：**
1. 监听指定端口，等待MQTT客户端连接
2. 接收客户端发送的CONNECT包，返回CONNACK确认
3. 接收客户端发布的消息（PUBLISH）
4. 将消息内容通过Redis PUBLISH转发到topic "test"
5. 根据QoS级别发送相应的确认包（PUBACK/PUBREC）

### 2. MQTT客户端测试程序

**文件位置：** `Software/Server/test/mqtt_client_test.cpp`

**主要功能：**
- 模拟ESP32连接到MQTT服务端
- 每秒发送一次"hello"消息到topic "esp32/test"
- 自动计数消息编号

**使用方法：**
```bash
cd Software/Server/test/build
./mqtt_client_test
```

### 3. WebSocket服务端 (test_MQTT_To_WS)

**文件位置：** `Software/Server/test/test_MQTT_To_WS.cpp`

**主要功能：**
- 处理WebSocket客户端连接
- 订阅Redis的"test" topic
- 将Redis消息转发给WebSocket客户端

**连接URL：**
```
ws://localhost:8080/test_mqtt?userId=<用户ID>
```

**工作流程：**
1. WebSocket客户端连接时，创建Redis订阅器
2. 订阅Redis的"test" topic
3. 收到Redis消息后，通过WebSocket发送给客户端
4. 连接关闭时，自动取消订阅

### 4. 主程序 (test_mqtt_ws_main)

**文件位置：** `Software/Server/test/test_mqtt_ws_main.cpp`

**主要功能：**
- 启动MQTT服务端（后台线程）
- 启动Drogon WebSocket服务端（主线程）
- 配置Redis连接

**使用方法：**
```bash
cd Software/Server/test/build
./test_mqtt_ws_main
```

## 编译说明

### 依赖库

- **Boost** (>= 1.74.0)：用于异步IO和网络通信
- **Drogon**：Web框架，提供WebSocket和Redis支持
- **mqtt_cpp**：MQTT协议实现库
- **hiredis**：Redis客户端库（Drogon依赖）

### 编译步骤

```bash
# 1. 进入测试目录
cd /home/xinge/warehouse/pet_robot/Software/Server/test

# 2. 创建并进入build目录
mkdir -p build
cd build

# 3. 运行CMake配置
cmake ..

# 4. 编译
make

# 生成的可执行文件：
# - mqtt_client_test: MQTT客户端测试程序
# - test_mqtt_ws_main: MQTT转WebSocket主程序
```

### CMakeLists.txt配置

```cmake
# 设置C++标准
set(CMAKE_CXX_STANDARD 17)

# 查找依赖库
find_package(Boost 1.74.0 REQUIRED COMPONENTS system)
find_package(Drogon REQUIRED)

# 设置mqtt_cpp的include路径
set(MQTT_CPP_INCLUDE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../Thirdparty/third_party/mqtt_cpp/include)

# 编译MQTT客户端测试程序
add_executable(mqtt_client_test mqtt_client_test.cpp)
target_link_libraries(mqtt_client_test ${Boost_LIBRARIES} pthread)

# 编译MQTT转WebSocket测试主程序
add_executable(test_mqtt_ws_main test_mqtt_ws_main.cpp mqtt_server_test.cpp)
target_link_libraries(test_mqtt_ws_main ${Boost_LIBRARIES} ${DROGON_LIBRARIES} pthread)
```

## 使用指南

### 前置条件

1. **启动Redis服务器**
```bash
redis-server
```

2. **确保端口未被占用**
- MQTT端口：1884
- WebSocket端口：8080
- Redis端口：6379

### 测试步骤

#### 步骤1：启动主程序

```bash
cd /home/xinge/warehouse/pet_robot/Software/Server/test/build
./test_mqtt_ws_main
```

**预期输出：**
```
========================================
MQTT转WebSocket测试程序
========================================

[1] 启动MQTT服务端...
=== MQTT服务端测试程序 ===
启动MQTT Broker，监听端口: 1884
等待客户端连接...
----------------------------------------
MQTT服务端启动成功!

[2] 配置Drogon...
Drogon配置完成
  - HTTP/WebSocket端口: 8080
  - Redis地址: 127.0.0.1:6379
  - WebSocket路径: /test_mqtt?userId=test

[3] 启动Drogon服务...
```

#### 步骤2：运行MQTT客户端

在另一个终端运行：
```bash
cd /home/xinge/warehouse/pet_robot/Software/Server/test/build
./mqtt_client_test
```

**预期输出：**
```
=== MQTT客户端测试程序 ===
模拟ESP32连接服务器
连接地址: localhost:1884
发送Topic: esp32/test
按 Ctrl+C 退出
----------------------------------------
正在连接服务器...
连接成功!
开始发送消息...
----------------------------------------
发送消息 #1: hello 1
发送消息 #2: hello 2
发送消息 #3: hello 3
...
```

**服务端输出：**
```
新客户端连接!
客户端ID: esp32_test_client
保持连接时间: 60秒

收到消息:
  Topic: esp32/test
  内容: hello 1
  QoS: 0
----------------------------------------
Published to Redis
```

#### 步骤3：连接WebSocket客户端

使用WebSocket测试工具或浏览器连接：
```
ws://localhost:8080/test_mqtt?userId=test
```

**预期行为：**
1. 连接成功后收到欢迎消息：`Connected to room: test`
2. 持续接收MQTT客户端发送的消息：`hello 1`, `hello 2`, `hello 3`...

**服务端输出：**
```
Redis消息: hello 1
Redis消息: hello 2
Redis消息: hello 3
```

## 消息流转详解

### 完整流程

```
1. MQTT客户端发送消息
   ↓
2. MQTT服务端接收 (mqtt_server_test.cpp:154-196)
   - 打印消息内容
   - 转换为string格式
   ↓
3. 通过Redis PUBLISH转发 (mqtt_server_test.cpp:172-182)
   - Topic: "test"
   - Payload: 消息内容
   ↓
4. WebSocket服务端订阅Redis (test_MQTT_To_WS.cpp:14-19)
   - 收到Redis消息
   - 打印到控制台
   ↓
5. 转发给WebSocket客户端 (test_MQTT_To_WS.cpp:18)
   - 通过conn->send()发送
```

### 关键代码片段

**MQTT消息接收与转发：**
```cpp
// mqtt_server_test.cpp:154-196
ep.set_publish_handler(
    [wp](MQTT_NS::optional<std::uint16_t> packet_id,
          MQTT_NS::publish_options pubopts,
          MQTT_NS::buffer topic_name,
          MQTT_NS::buffer contents) {

        // 转换为string
        std::string payload_str(contents.data(), contents.size());

        // 通过Redis PUBLISH转发
        drogon::app().getRedisClient()->execCommandAsync(
            [](const drogon::nosql::RedisResult &) {
                LOG_INFO << "Published to Redis";
            },
            [](const drogon::nosql::RedisException &ex) {
                LOG_ERROR << "Redis publish failed: " << ex.what();
            },
            "PUBLISH %s %s",
            "test",
            payload_str.c_str()
        );

        return true;
    }
);
```

**WebSocket订阅Redis：**
```cpp
// test_MQTT_To_WS.cpp:14-19
context->subscribe(
    "test",  // Redis topic
    [conn](const std::string &, const std::string &msg) {
        std::cout << "Redis消息: " << msg << std::endl;
        conn->send(msg);  // 转发给WebSocket客户端
    }
);
```

## 配置说明

### 端口配置

| 服务 | 端口 | 配置位置 |
|------|------|----------|
| MQTT服务端 | 1884 | `test_mqtt_ws_main.cpp:32` |
| MQTT客户端 | 1884 | `mqtt_client_test.cpp:41` |
| WebSocket | 8080 | `test_mqtt_ws_main.cpp:40` |
| Redis | 6379 | `test_mqtt_ws_main.cpp:47` |

### Topic配置

| 类型 | Topic | 配置位置 |
|------|-------|----------|
| MQTT发布 | esp32/test | `mqtt_client_test.cpp:81` |
| Redis转发 | test | `mqtt_server_test.cpp:180` |
| Redis订阅 | test | `test_MQTT_To_WS.cpp:15` |

## 常见问题

### 1. 端口被占用

**错误信息：**
```
bind: Address already in use [system:98]
```

**解决方法：**
```bash
# 查找占用端口的进程
lsof -i :1884
# 或
netstat -tulnp | grep 1884

# 杀死进程
kill -9 <PID>
```

### 2. Redis连接失败

**错误信息：**
```
Redis publish failed: Connection refused
```

**解决方法：**
```bash
# 启动Redis服务器
redis-server

# 检查Redis是否运行
redis-cli ping
# 应该返回: PONG
```

### 3. Drogon没有Redis支持

**错误信息：**
```
undefined reference to `drogon::app()::getRedisClient()'
```

**解决方法：**
```bash
# 安装hiredis
sudo apt-get install libhiredis-dev

# 重新编译Drogon
cd drogon源码目录
mkdir build && cd build
cmake -DCMAKE_BUILD_TYPE=Release ..
make && sudo make install
```

### 4. MQTT客户端连接失败

**错误信息：**
```
Connection refused
```

**解决方法：**
1. 确保MQTT服务端已启动
2. 检查端口配置是否一致
3. 检查防火墙设置

## 性能优化建议

### 1. 线程配置

```cpp
// test_mqtt_ws_main.cpp:43
app().setThreadNum(4);  // 根据CPU核心数调整
```

### 2. Redis连接池

```cpp
// 配置Redis连接池大小
app().createRedisClient("127.0.0.1", 6379, 1, "", 10);
//                                              ↑ 连接池大小
```

### 3. MQTT QoS级别

```cpp
// mqtt_client_test.cpp:80-84
// QoS 0: 最多一次（不保证送达）- 性能最好
// QoS 1: 至少一次（保证送达）- 平衡
// QoS 2: 恰好一次（严格保证）- 性能最差
client->publish("esp32/test", message, MQTT_NS::qos::at_most_once);
```

## 扩展功能建议

### 1. 支持多个Topic

修改MQTT服务端，根据MQTT topic动态选择Redis topic：
```cpp
// 使用MQTT的topic作为Redis的topic
drogon::app().getRedisClient()->execCommandAsync(
    // ...
    "PUBLISH %s %s",
    topic_str.c_str(),  // 使用MQTT topic
    payload_str.c_str()
);
```

### 2. 添加认证

```cpp
// MQTT认证
ep.set_connect_handler(
    [](MQTT_NS::buffer client_id,
       MQTT_NS::optional<MQTT_NS::buffer> username,
       MQTT_NS::optional<MQTT_NS::buffer> password,
       // ...
    ) {
        // 验证用户名和密码
        if (username && password) {
            // 验证逻辑
        }
        return true;
    }
);
```

### 3. 消息持久化

使用Redis的持久化功能或数据库存储消息历史。

### 4. 消息格式化

将消息封装为JSON格式：
```cpp
Json::Value json;
json["topic"] = topic_str;
json["payload"] = payload_str;
json["timestamp"] = time(nullptr);
std::string json_str = json.toStyledString();
```

## 项目文件结构

```
Software/Server/test/
├── mqtt_server_test.h          # MQTT服务端类头文件
├── mqtt_server_test.cpp        # MQTT服务端类实现
├── mqtt_client_test.cpp        # MQTT客户端测试程序
├── test_MQTT_To_WS.h          # WebSocket控制器头文件
├── test_MQTT_To_WS.cpp        # WebSocket控制器实现
├── test_mqtt_ws_main.cpp      # 主程序
├── CMakeLists.txt             # CMake配置文件
└── build/                     # 编译输出目录
    ├── mqtt_client_test       # MQTT客户端可执行文件
    └── test_mqtt_ws_main      # 主程序可执行文件
```

## 总结

本项目成功实现了MQTT到WebSocket的消息桥接功能，主要特点：

1. **简单易用**：只需启动主程序即可同时运行MQTT和WebSocket服务
2. **非阻塞设计**：MQTT服务端在后台线程运行，不影响Drogon主循环
3. **松耦合架构**：通过Redis解耦MQTT和WebSocket，易于扩展
4. **详细注释**：代码中包含详细的中文注释，便于理解和维护

适用场景：
- IoT设备数据实时推送到Web端
- ESP32传感器数据可视化
- 移动端实时监控设备状态
- 多客户端消息广播

---

**文档版本：** 1.0
**最后更新：** 2025-12-16
**作者：** Claude Code Assistant
