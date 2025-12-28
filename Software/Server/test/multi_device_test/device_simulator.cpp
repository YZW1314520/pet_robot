/**
 * @file device_simulator.cpp
 * @brief 多设备模拟器：模拟4个物联网设备同时向MQTT Broker发送数据
 *
 * 这个程序模拟4个设备（ID: 0, 1, 2, 3），每个设备：
 * 1. 连接到MQTT Broker
 * 2. 每隔2秒发送一条JSON格式的数据到自己的话题
 *
 * 话题格式：device/{设备ID}/data
 * 数据格式：{"dev":设备ID, "seq":序列号}
 *
 * 用于测试服务器能否正确区分不同设备的数据
 */

#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <mqtt_client_cpp.hpp>

namespace as = boost::asio;

/**
 * @brief 主函数：创建4个设备客户端并循环发送数据
 */
int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "  多设备模拟器 (设备ID: 0,1,2,3)" << std::endl;
    std::cout << "  MQTT Broker: localhost:1884" << std::endl;
    std::cout << "==========================================" << std::endl;

    // 创建io_context，所有MQTT客户端共用一个
    // io_context是Boost.Asio的事件循环，负责处理异步IO事件
    as::io_context ioc;

    // 存储4个设备客户端的容器
    // 使用decltype自动推导客户端类型，因为mqtt_cpp的类型名很长
    std::vector<decltype(MQTT_NS::make_sync_client(ioc, "", ""))> clients;

    // 创建4个设备客户端（ID: 0, 1, 2, 3）
    for (int i = 0; i < 4; i++) {
        // 创建同步MQTT客户端，连接到本地Broker的1884端口
        auto client = MQTT_NS::make_sync_client(ioc, "localhost", "1884");

        // 设置客户端ID，格式：device_0, device_1, ...
        // 客户端ID在Broker中必须唯一，否则会踢掉旧连接
        client->set_client_id("device_" + std::to_string(i));

        // 设置为干净会话，每次连接都是全新的，不保留之前的订阅和消息
        client->set_clean_session(true);

        // 捕获设备ID到局部变量，用于回调中打印日志
        // 不能直接捕获i，因为循环结束后i的值会变
        int dev_id = i;

        // 设置连接成功的回调函数
        // sp: session present，表示Broker是否有该客户端的旧会话
        // rc: return code，连接结果码
        client->set_connack_handler([dev_id](bool sp, MQTT_NS::connect_return_code rc) {
            std::cout << "[设备" << dev_id << "] 连接: " << MQTT_NS::connect_return_code_to_str(rc) << std::endl;
            return true;  // 返回true表示继续处理后续事件
        });

        // 同步连接到Broker
        client->connect();

        // 保存客户端到容器
        clients.push_back(client);
    }

    // 启动io_context线程
    // io_context.run()会阻塞，所以需要在单独的线程中运行
    // 这个线程负责处理所有MQTT客户端的异步事件（虽然我们用的是同步客户端，但底层还是异步的）
    std::thread io_thread([&ioc]() { ioc.run(); });

    // 等待1秒，确保所有客户端都连接成功
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // 消息序列号，每轮发送递增
    int seq = 0;

    // 无限循环发送数据
    while (true) {
        seq++;  // 序列号递增

        // 遍历4个设备，每个设备发送一条消息
        for (int i = 0; i < 4; i++) {
            // 构造话题：device/0/data, device/1/data, ...
            std::string topic = "device/" + std::to_string(i) + "/data";

            // 构造JSON格式的数据
            // dev: 设备ID，用于验证数据来源
            // seq: 序列号，用于验证数据顺序和丢失情况
            std::string data = "{\"dev\":" + std::to_string(i) + ",\"seq\":" + std::to_string(seq) + "}";

            // 发布消息到Broker
            // QoS 0 (at_most_once): 最多发送一次，不保证送达，但性能最好
            clients[i]->publish(topic, data, MQTT_NS::qos::at_most_once);

            std::cout << "[设备" << i << "] 发送: " << data << std::endl;
        }

        // 打印分隔线，方便观察每轮发送
        std::cout << "--------------------" << std::endl;

        // 等待2秒后发送下一轮
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    // 等待io线程结束（实际上不会执行到这里，因为上面是无限循环）
    io_thread.join();
    return 0;
}
