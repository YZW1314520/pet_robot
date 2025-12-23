/**
 * MQTT服务端测试程序实现文件
 *
 * 功能说明：
 * MQTTServerTest类的实现
 *
 * 使用方法：
 * 1. 编译: g++ mqtt_server_test.cpp -o mqtt_server_test -std=c++17 -pthread -I/usr/local/include -I../Thirdparty/third_party/mqtt_cpp/include -L/usr/local/lib -lboost_system
 * 2. 运行: ./mqtt_server_test
 * 3. 按Ctrl+C退出
 */

#include "mqtt_server_test.h"

// 构造函数实现
MQTTServerTest::MQTTServerTest(uint16_t port)
    : port_(port),
      server_(
          boost::asio::ip::tcp::endpoint(
              boost::asio::ip::tcp::v4(),
              port
          ),
          ioc_
      ),
      running_(false) {
    // 初始化服务端
    init_server();
}

// 析构函数实现
MQTTServerTest::~MQTTServerTest() {
    stop();
}

// 启动服务端（非阻塞）
void MQTTServerTest::start() {
    if (running_) {
        std::cout << "MQTT服务端已经在运行" << std::endl;
        return;
    }

    std::cout << "=== MQTT服务端测试程序 ===" << std::endl;
    std::cout << "启动MQTT Broker，监听端口: " << port_ << std::endl;
    std::cout << "等待客户端连接..." << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    // 启动服务端，开始监听
    server_.listen();

    std::cout << "MQTT服务端启动成功!" << std::endl;

    running_ = true;

    // 在独立线程中运行io_context
    thread_ = std::make_unique<std::thread>([this]() {
        ioc_.run();
    });
}

// 停止服务端
void MQTTServerTest::stop() {
    if (!running_) {
        return;
    }

    std::cout << "正在停止MQTT服务端..." << std::endl;

    // 停止io_context
    ioc_.stop();

    // 等待线程结束
    if (thread_ && thread_->joinable()) {
        thread_->join();
    }

    running_ = false;
    std::cout << "MQTT服务端已停止" << std::endl;
}

// 启动服务端并运行（阻塞式）
void MQTTServerTest::run() {
    std::cout << "=== MQTT服务端测试程序 ===" << std::endl;
    std::cout << "启动MQTT Broker，监听端口: " << port_ << std::endl;
    std::cout << "等待客户端连接..." << std::endl;
    std::cout << "按 Ctrl+C 退出" << std::endl;
    std::cout << "----------------------------------------" << std::endl;

    // 启动服务端，开始监听
    server_.listen();

    std::cout << "服务端启动成功!" << std::endl;

    running_ = true;

    // 运行io_context，开始处理异步事件
    // 这个函数会阻塞，直到程序退出
    ioc_.run();
}

// 初始化服务端
void MQTTServerTest::init_server() {
        // 设置错误处理函数
        // 当发生错误时，打印错误信息
        server_.set_error_handler(
            [](MQTT_NS::error_code ec) {
                std::cout << "错误: " << ec.message() << std::endl;
            }
        );

        // 设置客户端连接处理函数
        // 当有新客户端连接时，这个函数会被调用
        server_.set_accept_handler(
            [this](con_sp_t spep) {
                std::cout << "\n新客户端连接!" << std::endl;

                // 获取endpoint的引用，方便后续操作
                auto& ep = *spep;

                // 创建weak_ptr，避免循环引用
                std::weak_ptr<con_t> wp(spep);

                // 启动会话，传入shared_ptr以保持生命周期
                ep.start_session(std::move(spep));

                // 设置连接请求处理函数
                // 客户端发送CONNECT包时调用
                ep.set_connect_handler(
                    [this, wp](MQTT_NS::buffer client_id,
                          MQTT_NS::optional<MQTT_NS::buffer> username,
                          MQTT_NS::optional<MQTT_NS::buffer> password,
                          MQTT_NS::optional<MQTT_NS::will>,
                          bool clean_session,
                          std::uint16_t keep_alive) {

                        std::cout << "客户端ID: " << client_id << std::endl;
                        std::cout << "保持连接时间: " << keep_alive << "秒" << std::endl;

                        // 从weak_ptr获取shared_ptr
                        auto sp = wp.lock();
                        if (sp) {
                            // 将连接加入到连接集合中
                            connections_.insert(sp);

                            // 发送CONNACK包，告诉客户端连接成功
                            sp->connack(false, MQTT_NS::connect_return_code::accepted);
                        }

                        return true;
                    }
                );

                // 设置发布消息处理函数
                // 当客户端发布消息时调用
                ep.set_publish_handler(
                    [wp](MQTT_NS::optional<std::uint16_t> packet_id,
                          MQTT_NS::publish_options pubopts,
                          MQTT_NS::buffer topic_name,
                          MQTT_NS::buffer contents) {

                        std::cout << "\n收到消息:" << std::endl;
                        std::cout << "  Topic: " << topic_name << std::endl;
                        std::cout << "  内容: " << contents << std::endl;
                        std::cout << "  QoS: " << pubopts.get_qos() << std::endl;
                        std::cout << "----------------------------------------" << std::endl;

                        // 转换topic和内容为string
                        std::string topic_str(topic_name.data(), topic_name.size());
                        std::string payload_str(contents.data(), contents.size());

                        // 通过Redis PUBLISH转发消息
                        // 这样WebSocket客户端可以通过订阅Redis来接收MQTT消息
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

                        // 如果QoS > 0，需要发送确认
                        auto sp = wp.lock();
                        if (sp && packet_id) {
                            if (pubopts.get_qos() == MQTT_NS::qos::at_least_once) {
                                sp->puback(*packet_id);
                            } else if (pubopts.get_qos() == MQTT_NS::qos::exactly_once) {
                                sp->pubrec(*packet_id);
                            }
                        }

                        return true;
                    }
                );

                // 设置订阅处理函数
                // 当客户端订阅topic时调用
                ep.set_subscribe_handler(
                    [wp](std::uint16_t packet_id,
                          std::vector<MQTT_NS::subscribe_entry> entries) {

                        std::cout << "\n客户端订阅:" << std::endl;
                        for (auto const& e : entries) {
                            std::cout << "  Topic: " << e.topic_filter << std::endl;
                        }

                        // 发送SUBACK，确认订阅成功
                        std::vector<MQTT_NS::suback_return_code> res;
                        for (auto const& e : entries) {
                            res.push_back(MQTT_NS::qos_to_suback_return_code(e.subopts.get_qos()));
                        }

                        auto sp = wp.lock();
                        if (sp) {
                            sp->suback(packet_id, res);
                        }

                        return true;
                    }
                );

                // 设置断开连接处理函数
                ep.set_disconnect_handler(
                    [this, wp]() {
                        std::cout << "\n客户端断开连接" << std::endl;
                        auto sp = wp.lock();
                        if (sp) {
                            connections_.erase(sp);
                        }
                    }
                );

                // 设置关闭处理函数
                ep.set_close_handler(
                    [this, wp]() {
                        std::cout << "\n连接关闭" << std::endl;
                        auto sp = wp.lock();
                        if (sp) {
                            connections_.erase(sp);
                        }
                    }
                );
            }
        );
    }
