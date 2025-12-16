/**
 * MQTT客户端测试程序
 *
 * 功能说明：
 * 这是一个最简单的MQTT客户端测试程序，模拟ESP32连接服务器并发送消息
 *
 * 工作流程：
 * 1. 连接到MQTT服务器（localhost:1884）
 * 2. 每秒向topic "esp32/test" 发送一次"hello"消息
 * 3. 持续运行，直到用户按Ctrl+C退出
 *
 * 使用方法：
 * 1. 先启动mqtt_server_test
 * 2. 编译: g++ mqtt_client_test.cpp -o mqtt_client_test -std=c++17 -pthread
 * 3. 运行: ./mqtt_client_test
 * 4. 按Ctrl+C退出
 */

#include <mqtt_client_cpp.hpp>
#include <iostream>
#include <string>
#include <thread>
#include <chrono>

int main() {
    // 创建boost的io_context，这是异步IO的核心
    boost::asio::io_context ioc;

    std::cout << "=== MQTT客户端测试程序 ===" << std::endl;
    std::cout << "模拟ESP32连接服务器" << std::endl;
    std::cout << "连接地址: localhost:1884" << std::endl;
    std::cout << "发送Topic: esp32/test" << std::endl;
    std::cout << "按 Ctrl+C 退出" << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    // 创建MQTT客户端
    // 参数说明：
    // - localhost: 服务器地址
    // - 1884: MQTT标准端口
    // - ioc: io_context对象
    auto client = MQTT_NS::make_sync_client(ioc, "localhost", 1884);

    // 设置错误处理函数
    // 当发生错误时，打印错误信息
    client->set_error_handler(
        [](MQTT_NS::error_code ec) {
            std::cout << "错误: " << ec.message() << std::endl;
        }
    );

    // 设置连接确认处理函数
    // 当收到服务器的CONNACK包时调用
    client->set_connack_handler(
        [&client](bool sp, MQTT_NS::connect_return_code connack_return_code) {
            std::cout << "连接成功!" << std::endl;
            std::cout << "开始发送消息..." << std::endl;
            std::cout << "----------------------------------------" << std::endl;

            // 连接成功后，启动一个定时器，每秒发送一次消息
            static int count = 0;
            auto timer = std::make_shared<boost::asio::steady_timer>(
                client->get_executor()
            );

            // 定义发送消息的递归函数
            // 这个函数会每秒调用一次自己，实现循环发送
            std::function<void()> send_message;
            send_message = [&client, timer, &send_message]() {
                static int msg_count = 0;
                msg_count++;

                // 构造消息内容
                std::string message = "hello " + std::to_string(msg_count);

                // 发布消息到topic "esp32/test"
                // 参数说明：
                // - "esp32/test": topic名称
                // - message: 消息内容
                // - MQTT_NS::qos::at_most_once: QoS级别0（最多一次，不保证送达）
                client->publish(
                    "esp32/test",
                    message,
                    MQTT_NS::qos::at_most_once
                );

                std::cout << "发送消息 #" << msg_count << ": " << message << std::endl;

                // 设置定时器，1秒后再次发送
                timer->expires_after(std::chrono::seconds(1));
                timer->async_wait(
                    [&send_message](boost::system::error_code const& ec) {
                        if (!ec) {
                            send_message();  // 递归调用，继续发送
                        }
                    }
                );
            };

            // 首次调用，开始发送消息
            send_message();

            return true;
        }
    );

    // 设置关闭连接处理函数
    client->set_close_handler(
        []() {
            std::cout << "\n连接已关闭" << std::endl;
        }
    );

    try {
        std::cout << "正在连接服务器..." << std::endl;

        // 设置客户端ID、用户名、密码等信息
        // 然后发送CONNECT包到服务器
        // 参数说明：
        // - "esp32_test_client": 客户端ID
        // - boost::none: 不使用用户名
        // - boost::none: 不使用密码
        // - boost::none: 不使用遗嘱消息
        // - 60: 保持连接时间（秒）
        // - true: 清除会话
        client->set_client_id("esp32_test_client");
        client->set_clean_session(true);

        // 连接到服务器（底层TCP连接）
        client->connect();

        // 运行io_context，开始处理异步事件
        // 这个函数会阻塞，直到程序退出
        ioc.run();

    } catch (std::exception const& e) {
        std::cout << "异常: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
