/**
 * @file device_simulator.cpp
 * @brief 多设备模拟器，模拟4个设备同时发送数据
 */

#include <iostream>
#include <thread>
#include <vector>
#include <chrono>
#include <mqtt_client_cpp.hpp>

namespace as = boost::asio;

int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "  多设备模拟器 (设备ID: 0,1,2,3)" << std::endl;
    std::cout << "  MQTT Broker: localhost:1884" << std::endl;
    std::cout << "==========================================" << std::endl;

    as::io_context ioc;
    std::vector<decltype(MQTT_NS::make_sync_client(ioc, "", ""))> clients;

    // 创建4个设备客户端
    for (int i = 0; i < 4; i++) {
        auto client = MQTT_NS::make_sync_client(ioc, "localhost", "1884");
        client->set_client_id("device_" + std::to_string(i));
        client->set_clean_session(true);

        int dev_id = i;
        client->set_connack_handler([dev_id](bool sp, MQTT_NS::connect_return_code rc) {
            std::cout << "[设备" << dev_id << "] 连接: " << MQTT_NS::connect_return_code_to_str(rc) << std::endl;
            return true;
        });

        client->connect();
        clients.push_back(client);
    }

    // 启动io线程
    std::thread io_thread([&ioc]() { ioc.run(); });
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // 循环发送数据
    int seq = 0;
    while (true) {
        seq++;
        for (int i = 0; i < 4; i++) {
            std::string topic = "device/" + std::to_string(i) + "/data";
            std::string data = "{\"dev\":" + std::to_string(i) + ",\"seq\":" + std::to_string(seq) + "}";
            clients[i]->publish(topic, data, MQTT_NS::qos::at_most_once);
            std::cout << "[设备" << i << "] 发送: " << data << std::endl;
        }
        std::cout << "--------------------" << std::endl;
        std::this_thread::sleep_for(std::chrono::seconds(2));
    }

    io_thread.join();
    return 0;
}
