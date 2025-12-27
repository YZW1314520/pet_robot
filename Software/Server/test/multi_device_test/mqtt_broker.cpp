/**
 * @file mqtt_broker.cpp
 * @brief 简单的MQTT Broker服务端
 *
 * 使用mqtt_cpp库实现一个简单的MQTT broker
 * 监听1883端口，接收客户端连接和消息转发
 */

#include <iostream>
#include <set>
#include <mutex>

#include <mqtt/config.hpp>
#include <mqtt/broker/broker.hpp>
#include <mqtt/setup_log.hpp>

namespace as = boost::asio;

// MQTT服务端endpoint类型定义
using con_t = MQTT_NS::server<>::endpoint_t;
using con_sp_t = std::shared_ptr<con_t>;

/**
 * @class SimpleMqttBroker
 * @brief 简单的无TLS MQTT服务器封装类
 *
 * 这个类封装了mqtt_cpp的server功能
 * 负责接受客户端连接并交给broker处理
 */
class SimpleMqttBroker {
public:
    /**
     * @brief 构造函数
     * @param ioc_accept 用于接受连接的io_context
     * @param ioc_con_getter 获取处理连接的io_context的函数
     * @param b broker实例引用
     * @param port 监听端口
     */
    SimpleMqttBroker(
        as::io_context& ioc_accept,
        std::function<as::io_context&()> ioc_con_getter,
        MQTT_NS::broker::broker_t& b,
        uint16_t port
    ) : server_(
            as::ip::tcp::endpoint(as::ip::tcp::v4(), port),
            ioc_accept,
            std::move(ioc_con_getter),
            [](auto& acceptor) {
                // 设置地址重用，避免"Address already in use"错误
                acceptor.set_option(as::ip::tcp::acceptor::reuse_address(true));
            }
        ),
        broker_(b)
    {
        // 设置错误处理器
        server_.set_error_handler([](MQTT_NS::error_code ec) {
            std::cerr << "[Broker] 错误: " << ec.message() << std::endl;
        });

        // 设置连接接受处理器
        // 当有新客户端连接时，交给broker处理
        server_.set_accept_handler([this](con_sp_t spep) {
            std::cout << "[Broker] 新客户端连接" << std::endl;
            broker_.handle_accept(std::move(spep));
        });
    }

    // 开始监听
    void listen() {
        server_.listen();
    }

    // 关闭服务器
    void close() {
        server_.close();
    }

private:
    MQTT_NS::server<> server_;
    MQTT_NS::broker::broker_t& broker_;
};

/**
 * @brief 主函数
 *
 * 启动MQTT Broker，监听1883端口
 */
int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "  MQTT Broker 启动中..." << std::endl;
    std::cout << "  监听端口: 1884" << std::endl;
    std::cout << "========================================" << std::endl;

    try {
        // 初始化日志
        MQTT_NS::setup_log();

        // 创建io_context
        // timer_ioc: 用于broker内部定时器
        // accept_ioc: 用于接受新连接
        // con_ioc: 用于处理已建立的连接
        as::io_context timer_ioc;
        as::io_context accept_ioc;
        as::io_context con_ioc;

        // 创建broker实例
        MQTT_NS::broker::broker_t broker(timer_ioc);

        // io_context获取器，这里简单返回同一个con_ioc
        auto con_ioc_getter = [&con_ioc]() -> as::io_context& {
            return con_ioc;
        };

        // 创建服务器实例，监听1884端口
        SimpleMqttBroker server(accept_ioc, con_ioc_getter, broker, 1884);
        server.listen();

        std::cout << "[Broker] 服务器已启动，等待连接..." << std::endl;

        // 保持io_context运行的work guard
        auto guard_con = as::make_work_guard(con_ioc);
        auto guard_timer = as::make_work_guard(timer_ioc);

        // 启动工作线程
        std::thread th_timer([&timer_ioc]() {
            timer_ioc.run();
        });

        std::thread th_con([&con_ioc]() {
            con_ioc.run();
        });

        // 主线程运行accept_ioc
        accept_ioc.run();

        // 清理
        guard_con.reset();
        guard_timer.reset();
        th_timer.join();
        th_con.join();

    } catch (const std::exception& e) {
        std::cerr << "[Broker] 异常: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
