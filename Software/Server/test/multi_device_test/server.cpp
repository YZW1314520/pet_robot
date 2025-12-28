/**
 * @file server.cpp
 * @brief 测试：一个用户(WS连接)订阅多个设备(MQTT话题)
 *
 * 这个测试验证的核心问题：
 * 当一个用户通过WebSocket连接到服务器后，服务器为该用户创建一个MQTT客户端，
 * 这个MQTT客户端订阅多个设备的话题（比如设备0、1、2、3），
 * 然后把收到的MQTT消息转发给WebSocket客户端。
 *
 * 数据流向：
 * 设备(MQTT发布) -> MQTT Broker -> 服务器(MQTT订阅) -> 服务器(WS转发) -> 用户(WS接收)
 *
 * 测试目的：验证一个MQTT客户端订阅多个设备话题时，数据是否能正确区分来源
 */

#include <drogon/drogon.h>
#include <drogon/WebSocketController.h>
#include <mqtt_client_cpp.hpp>
#include <iostream>
#include <mutex>
#include <map>
#include <vector>

using namespace drogon;
namespace as = boost::asio;

/**
 * @brief MQTT客户端类型别名
 *
 * 这里用 decltype 自动推导 make_async_client 返回的类型
 * 因为 mqtt_cpp 库的客户端类型名很长很复杂，用别名简化代码
 * 实际类型类似于 std::shared_ptr<mqtt::async_client<...>>
 */
using MqttClient = decltype(MQTT_NS::make_async_client(std::declval<as::io_context&>(), "", ""));

/**
 * @brief 全局MQTT io_context 相关变量
 *
 * MQTT客户端需要一个 io_context 来处理异步事件（收发消息等）
 * 这个 io_context 必须在单独的线程中运行，否则会阻塞 Drogon 的主线程
 *
 * 为什么需要 work_guard？
 * 因为 io_context.run() 在没有待处理任务时会自动退出
 * work_guard 相当于一个"假任务"，让 io_context 保持运行状态
 */
static std::shared_ptr<as::io_context> g_mqtt_ioc;      // MQTT的事件循环上下文
static std::unique_ptr<as::executor_work_guard<as::io_context::executor_type>> g_mqtt_work;  // 防止io_context在没有任务时退出
static std::thread g_mqtt_thread;                        // 运行io_context的线程

/**
 * @brief 连接管理相关变量
 *
 * 每个WebSocket连接对应一个MQTT客户端
 * 需要用map存储这个对应关系，方便在WS断开时清理MQTT客户端
 * 因为多个线程可能同时访问这个map，所以需要互斥锁保护
 *
 * 为什么需要锁？
 * Drogon是多线程的，多个用户可能同时连接/断开，会同时操作这个map
 * 不加锁会导致数据竞争，程序崩溃
 */
static std::mutex g_mutex;                               // 保护 g_connections 的互斥锁
static std::map<WebSocketConnectionPtr, MqttClient> g_connections;  // WS连接 -> MQTT客户端 的映射

/**
 * @brief 模拟数据库查询：获取用户绑定的设备列表
 *
 * 在实际业务中，这里应该查询数据库获取用户绑定了哪些设备
 * 测试阶段直接返回固定值，模拟用户绑定了4个设备
 *
 * @param user_id 用户ID（当前测试未使用，实际业务中用于查询数据库）
 * @return 设备ID列表，如 {"0", "1", "2", "3"}
 */
std::vector<std::string> getUserDevices(const std::string& user_id) {
    // 测试预设：用户绑定设备 0, 1, 2, 3
    return {"0", "1", "2", "3"};
}

/**
 * @brief 初始化MQTT的io_context和工作线程
 *
 * 这个函数做三件事：
 * 1. 创建 io_context（事件循环）
 * 2. 创建 work_guard（防止io_context退出）
 * 3. 启动一个线程运行 io_context.run()
 *
 * 必须在 Drogon 启动前调用
 */
void initMqttIoContext() {
    // 创建io_context，用shared_ptr管理生命周期
    g_mqtt_ioc = std::make_shared<as::io_context>();

    // 创建work_guard，防止io_context在没有任务时退出
    g_mqtt_work = std::make_unique<as::executor_work_guard<as::io_context::executor_type>>(
        g_mqtt_ioc->get_executor()
    );

    // 启动线程运行io_context
    // 这个线程会一直运行，直到 work_guard 被销毁
    g_mqtt_thread = std::thread([]() {
        std::cout << "[MQTT] io_context线程启动" << std::endl;
        g_mqtt_ioc->run();  // 阻塞在这里，处理所有MQTT异步事件
    });
}

/**
 * @brief 停止MQTT的io_context和工作线程
 *
 * 这个函数做两件事：
 * 1. 销毁 work_guard，让 io_context.run() 可以退出
 * 2. 等待工作线程结束
 *
 * 必须在程序退出前调用，否则线程不会正常结束
 */
void stopMqttIoContext() {
    // 销毁work_guard，io_context.run()会在处理完当前任务后退出
    g_mqtt_work.reset();

    // 等待线程结束
    if (g_mqtt_thread.joinable()) {
        g_mqtt_thread.join();
    }
}

/**
 * @class MultiDeviceWS
 * @brief WebSocket控制器：一个用户连接订阅多个设备
 *
 * 这个类处理WebSocket连接的生命周期：
 * - handleNewConnection: 用户连接时，创建MQTT客户端并订阅设备话题
 * - handleNewMessage: 用户发送消息时的处理（当前只打印日志）
 * - handleConnectionClosed: 用户断开时，清理MQTT客户端
 */
class MultiDeviceWS : public WebSocketController<MultiDeviceWS> {
public:
    /**
     * @brief 注册WebSocket路径
     *
     * WS_ADD_PATH_VIA_REGEX 使用正则表达式匹配路径
     * "/ws/([^/]+)" 表示匹配 /ws/xxx 格式的路径
     * ([^/]+) 是捕获组，匹配除了斜杠以外的任意字符（即用户ID）
     *
     * 例如：/ws/user123 会匹配成功，user123 是用户ID
     */
    WS_PATH_LIST_BEGIN
    WS_ADD_PATH_VIA_REGEX("/ws/([^/]+)", Get);
    WS_PATH_LIST_END

    /**
     * @brief 处理新的WebSocket连接
     *
     * 当用户通过WebSocket连接到服务器时，这个函数被调用
     * 主要工作：
     * 1. 获取用户ID
     * 2. 查询用户绑定的设备列表
     * 3. 创建MQTT客户端
     * 4. 设置MQTT回调（连接成功、收到消息、错误等）
     * 5. 连接到MQTT Broker
     *
     * @param req HTTP请求对象，包含URL、参数等信息
     * @param wsConn WebSocket连接对象，用于发送消息给客户端
     */
    void handleNewConnection(const HttpRequestPtr& req,
                            const WebSocketConnectionPtr& wsConn) override {
        // 获取用户ID（当前从查询参数获取，实际可能从路径解析）
        std::string user_id = req->getParameter("user_id");
        if (user_id.empty()) user_id = "test";

        std::cout << "\n[WS] 用户连接: " << user_id << std::endl;

        // 获取用户绑定的设备列表（模拟数据库查询）
        auto devices = getUserDevices(user_id);
        std::cout << "[WS] 用户绑定设备: ";
        for (const auto& d : devices) std::cout << d << " ";
        std::cout << std::endl;

        // 创建MQTT客户端，连接到本地Broker的1884端口
        auto mqttClient = MQTT_NS::make_async_client(*g_mqtt_ioc, "localhost", "1884");
        mqttClient->set_client_id("user_" + user_id);  // 客户端ID必须唯一
        mqttClient->set_clean_session(true);           // 每次连接都是新会话

        // 保存WS连接和MQTT客户端的对应关系
        // 加锁保护，因为可能有多个用户同时连接
        {
            std::lock_guard<std::mutex> lock(g_mutex);
            g_connections[wsConn] = mqttClient;
        }

        // 创建WS连接的弱引用
        // 为什么用弱引用？因为MQTT回调是异步的，执行时WS连接可能已经断开
        // 如果用强引用，会阻止WS连接被销毁，导致内存泄漏
        // 用弱引用可以安全地检查连接是否还存在
        std::weak_ptr<WebSocketConnection> weakWs = wsConn;

        // 设置MQTT连接成功的回调
        // 连接成功后，订阅所有设备的话题
        mqttClient->set_connack_handler(
            [weakWs, mqttClient, devices](bool sp, MQTT_NS::connect_return_code rc) mutable {
                std::cout << "[MQTT] 连接: " << MQTT_NS::connect_return_code_to_str(rc) << std::endl;

                // 只有连接成功才订阅
                if (rc == MQTT_NS::connect_return_code::accepted) {
                    // 遍历设备列表，订阅每个设备的数据话题
                    for (const auto& dev_id : devices) {
                        std::string topic = "device/" + dev_id + "/data";
                        mqttClient->async_subscribe(topic, MQTT_NS::qos::at_most_once);
                        std::cout << "[MQTT] 订阅: " << topic << std::endl;
                    }
                }
                return true;  // 返回true表示继续处理
            }
        );

        // 设置收到MQTT消息的回调
        // 收到消息后，转发给WebSocket客户端
        mqttClient->set_publish_handler(
            [weakWs](MQTT_NS::optional<std::uint16_t> packet_id,
                     MQTT_NS::publish_options pubopts,
                     MQTT_NS::buffer topic_name,
                     MQTT_NS::buffer contents) {

                std::cout << "[MQTT] 收到 topic=" << topic_name << " data=" << contents << std::endl;

                // 尝试获取WS连接的强引用
                // 如果WS已断开，lock()返回空指针
                auto ws = weakWs.lock();
                if (ws && ws->connected()) {
                    // 转发时带上话题信息，方便客户端区分是哪个设备的数据
                    // 格式：[device/0/data] {"dev":0,"seq":1}
                    std::string msg = "[" + std::string(topic_name) + "] " + std::string(contents);
                    ws->send(msg);
                }
                return true;
            }
        );

        // 设置MQTT连接关闭的回调
        mqttClient->set_close_handler([]() {
            std::cout << "[MQTT] 连接关闭" << std::endl;
        });

        // 设置MQTT错误的回调
        mqttClient->set_error_handler([](MQTT_NS::error_code ec) {
            std::cerr << "[MQTT] 错误: " << ec.message() << std::endl;
        });

        // 异步连接到MQTT Broker
        // 连接成功后会触发 connack_handler
        mqttClient->async_connect();

        // 通知客户端连接成功
        wsConn->send("Connected, subscribing to devices: 0,1,2,3");
    }

    /**
     * @brief 处理WebSocket消息
     *
     * 当客户端通过WebSocket发送消息时，这个函数被调用
     * 当前只打印日志，实际业务中可以用于接收用户命令
     *
     * @param wsConn WebSocket连接对象
     * @param message 收到的消息内容
     * @param msgType 消息类型（文本/二进制）
     */
    void handleNewMessage(const WebSocketConnectionPtr& wsConn,
                         std::string&& message,
                         const WebSocketMessageType& msgType) override {
        std::cout << "[WS] 收到消息: " << message << std::endl;
    }

    /**
     * @brief 处理WebSocket连接关闭
     *
     * 当客户端断开WebSocket连接时，这个函数被调用
     * 主要工作：清理对应的MQTT客户端，释放资源
     *
     * @param wsConn 断开的WebSocket连接对象
     */
    void handleConnectionClosed(const WebSocketConnectionPtr& wsConn) override {
        std::cout << "[WS] 连接关闭" << std::endl;

        // 加锁保护map操作
        std::lock_guard<std::mutex> lock(g_mutex);

        // 查找对应的MQTT客户端
        auto it = g_connections.find(wsConn);
        if (it != g_connections.end()) {
            // 断开MQTT连接
            it->second->async_disconnect();
            // 从map中移除
            g_connections.erase(it);
        }
    }
};

/**
 * @brief 主函数：启动服务器
 *
 * 启动流程：
 * 1. 初始化MQTT的io_context和工作线程
 * 2. 配置Drogon（日志级别、监听端口、线程数）
 * 3. 启动Drogon（阻塞在这里，直到服务器停止）
 * 4. 停止MQTT的io_context和工作线程
 */
int main() {
    std::cout << "==========================================" << std::endl;
    std::cout << "  多设备测试服务器" << std::endl;
    std::cout << "  WS路径: /ws/{user_id}" << std::endl;
    std::cout << "  MQTT Broker: localhost:1884" << std::endl;
    std::cout << "==========================================" << std::endl;

    // 初始化MQTT（必须在Drogon启动前）
    initMqttIoContext();

    // 配置Drogon
    drogon::app()
        .setLogLevel(trantor::Logger::kInfo)  // 日志级别
        .addListener("0.0.0.0", 8080)         // 监听所有网卡的8080端口
        .setThreadNum(2);                      // 使用2个工作线程

    // 启动Drogon（阻塞）
    drogon::app().run();

    // Drogon停止后，清理MQTT资源
    stopMqttIoContext();
    return 0;
}
