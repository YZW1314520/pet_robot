/**
 * MQTT服务端测试类头文件
 *
 * 功能说明：
 * 将MQTT服务端封装成一个类，方便在其他程序中使用
 * 支持后台线程运行，可以与Drogon同时使用
 * 收到MQTT消息后，通过Redis PUBLISH转发
 */

#ifndef MQTT_SERVER_TEST_H
#define MQTT_SERVER_TEST_H

#include <mqtt_server_cpp.hpp>
#include <drogon/drogon.h>
#include <iostream>
#include <string>
#include <set>
#include <memory>
#include <thread>

// 定义连接类型别名，方便使用
using con_t = MQTT_NS::server<>::endpoint_t;
using con_sp_t = std::shared_ptr<con_t>;

/**
 * MQTT服务端测试类
 *
 * 这个类封装了MQTT服务端的基本功能：
 * - 启动服务端，监听指定端口
 * - 接收客户端连接
 * - 接收并打印客户端发送的消息
 * - 支持后台线程运行（非阻塞）
 * - 收到MQTT消息后通过Redis转发
 */
class MQTTServerTest {
private:
    // io_context对象，用于异步IO操作
    boost::asio::io_context ioc_;

    // MQTT服务端对象
    MQTT_NS::server<> server_;

    // 存储所有活跃的客户端连接
    std::set<con_sp_t> connections_;

    // 监听端口
    uint16_t port_;

    // 后台运行线程
    std::unique_ptr<std::thread> thread_;

    // 运行标志
    bool running_;

public:
    /**
     * 构造函数
     * @param port 监听端口，默认1884
     */
    MQTTServerTest(uint16_t port = 1884);

    /**
     * 析构函数
     * 确保线程正确停止
     */
    ~MQTTServerTest();

    /**
     * 启动服务端（非阻塞，后台线程运行）
     * 这个函数会立即返回，MQTT服务端在后台线程中运行
     */
    void start();

    /**
     * 停止服务端
     * 停止io_context并等待线程结束
     */
    void stop();

    /**
     * 启动服务端并运行（阻塞式）
     * 这个函数会一直运行，直到程序退出
     * 用于单独测试MQTT服务端
     */
    void run();

private:
    /**
     * 初始化服务端
     * 设置各种回调函数，处理客户端的连接、消息等
     */
    void init_server();
};

#endif // MQTT_SERVER_TEST_H
