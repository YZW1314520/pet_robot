/**
 * @file mqtt_simulator.cpp
 * @brief 模拟单片机的MQTT客户端
 *
 * 每秒向broker发送一次模拟传感器数据
 * 话题: device/{device_id}/data
 * 用法: ./mqtt_simulator [device_id]
 */

#include <iostream>
#include <chrono>
#include <thread>
#include <string>

#include <mqtt_client_cpp.hpp>

namespace as = boost::asio;

int main(int argc, char* argv[]) {
    // 从命令行获取设备ID，默认为"dev001"
    std::string device_id = (argc > 1) ? argv[1] : "dev001";

    // 构造话题名
    std::string topic_data = "device/" + device_id + "/data";
    std::string topic_control = "device/" + device_id + "/control";

    std::cout << "========================================" << std::endl;
    std::cout << "  MQTT 模拟器 (单片机端)" << std::endl;
    std::cout << "  设备ID: " << device_id << std::endl;
    std::cout << "  连接到: localhost:1884" << std::endl;
    std::cout << "  发布话题: " << topic_data << std::endl;
    std::cout << "  订阅话题: " << topic_control << std::endl;
    std::cout << "========================================" << std::endl;

    try {
        MQTT_NS::setup_log();
        as::io_context ioc;

        // 创建MQTT客户端，连接到localhost:1883
        auto client = MQTT_NS::make_sync_client(ioc, "localhost", "1884");

        // 设置客户端ID
        client->set_client_id("simulator_" + device_id);
        client->set_clean_session(true);

        // 用于计数发送的消息
        int msg_count = 0;

        // 连接成功回调
        client->set_connack_handler(
            [&client, &topic_control](bool sp, MQTT_NS::connect_return_code rc) {
                std::cout << "[模拟器] 连接结果: "
                          << MQTT_NS::connect_return_code_to_str(rc) << std::endl;

                if (rc == MQTT_NS::connect_return_code::accepted) {
                    std::cout << "[模拟器] 连接成功，开始发送数据..." << std::endl;
                    // 订阅控制话题，接收手机发来的命令
                    client->subscribe(topic_control, MQTT_NS::qos::at_most_once);
                    std::cout << "[模拟器] 已订阅 " << topic_control << std::endl;
                }
                return true;
            }
        );

        // 关闭连接回调
        client->set_close_handler([]() {
            std::cout << "[模拟器] 连接已关闭" << std::endl;
        });

        // 错误回调
        client->set_error_handler([](MQTT_NS::error_code ec) {
            std::cerr << "[模拟器] 错误: " << ec.message() << std::endl;
        });

        // 发布确认回调
        client->set_puback_handler([](auto) {
            return true;
        });

        // 订阅确认回调
        client->set_suback_handler(
            [](std::uint16_t packet_id, std::vector<MQTT_NS::suback_return_code> results) {
                std::cout << "[模拟器] 订阅确认" << std::endl;
                return true;
            }
        );

        // 接收消息回调 - 处理手机发来的控制命令
        client->set_publish_handler(
            [](MQTT_NS::optional<std::uint16_t> packet_id,
               MQTT_NS::publish_options pubopts,
               MQTT_NS::buffer topic_name,
               MQTT_NS::buffer contents) {
                std::cout << "\n[模拟器] <<<< 收到控制命令 >>>>" << std::endl;
                std::cout << "  话题: " << topic_name << std::endl;
                std::cout << "  内容: " << contents << std::endl;
                std::cout << "  (单片机执行命令中...)" << std::endl;
                return true;
            }
        );

        // 连接到broker
        client->connect();

        // 启动一个线程运行io_context
        std::thread io_thread([&ioc]() {
            ioc.run();
        });

        // 等待连接建立
        std::this_thread::sleep_for(std::chrono::seconds(1));

        // 主循环：每秒发送一次数据
        while (true) {
            msg_count++;

            // 构造模拟数据 (JSON格式)
            std::string data = "{\"device_id\":\"" + device_id +
                              "\",\"seq\":" + std::to_string(msg_count) +
                              ",\"temp\":25." + std::to_string(msg_count % 10) +
                              ",\"humidity\":60." + std::to_string(msg_count % 10) +
                              ",\"time\":" + std::to_string(time(nullptr)) + "}";

            // 发布到 device/{device_id}/data 话题
            client->publish(topic_data, data, MQTT_NS::qos::at_most_once);

            std::cout << "[" << device_id << "] 发送 #" << msg_count << ": " << data << std::endl;

            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

        io_thread.join();

    } catch (const std::exception& e) {
        std::cerr << "[模拟器] 异常: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
