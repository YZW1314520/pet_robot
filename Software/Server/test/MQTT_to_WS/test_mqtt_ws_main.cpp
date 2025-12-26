/**
 * MQTT转WebSocket测试主程序
 *
 * 功能说明：
 * 1. 启动MQTT服务端（后台线程），监听1884端口
 * 2. 启动Drogon WebSocket服务端，监听8080端口
 * 3. MQTT收到消息后，通过Redis PUBLISH转发
 * 4. WebSocket客户端订阅Redis，接收MQTT消息
 *
 * 测试流程：
 * 1. 运行此程序
 * 2. 运行MQTT客户端测试程序，发送消息到MQTT服务端
 * 3. WebSocket客户端连接到 ws://localhost:8080/test_mqtt?userId=test
 * 4. WebSocket客户端应该能收到MQTT客户端发送的消息
 *
 * 编译命令：
 * cd build && cmake .. && make
 */

#include "./mqtt_server_test.h"  // 包含MQTT服务端类头文件
#include <drogon/drogon.h>

using namespace drogon;

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "MQTT转WebSocket测试程序" << std::endl;
    std::cout << "========================================" << std::endl;

    // 1. 创建并启动MQTT服务端（后台线程运行）
    std::cout << "\n[1] 启动MQTT服务端..." << std::endl;
    MQTTServerTest mqtt_server(1884);
    mqtt_server.start();  // 非阻塞启动，在后台线程运行

    // 2. 配置Drogon
    std::cout << "\n[2] 配置Drogon..." << std::endl;

    // 设置监听地址和端口
    app().addListener("0.0.0.0", 8080);

    // 设置线程数
    app().setThreadNum(4);

    // 配置Redis客户端
    // 注意：需要确保Redis服务器正在运行
    app().createRedisClient("127.0.0.1", 6379);

    std::cout << "Drogon配置完成" << std::endl;
    std::cout << "  - HTTP/WebSocket端口: 8080" << std::endl;
    std::cout << "  - Redis地址: 127.0.0.1:6379" << std::endl;
    std::cout << "  - WebSocket路径: /test_mqtt?userId=test" << std::endl;

    // 3. 启动Drogon（阻塞运行）
    std::cout << "\n[3] 启动Drogon服务..." << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "服务已启动，按Ctrl+C退出" << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "\n测试步骤：" << std::endl;
    std::cout << "1. 运行MQTT客户端: ./mqtt_client_test" << std::endl;
    std::cout << "2. 连接WebSocket: ws://localhost:8080/test_mqtt?userId=test" << std::endl;
    std::cout << "3. 观察WebSocket是否收到MQTT消息" << std::endl;
    std::cout << "\n" << std::endl;

    // 运行Drogon（主线程阻塞在这里）
    app().run();

    // 程序退出时，MQTT服务端会在析构函数中自动停止
    return 0;
}
