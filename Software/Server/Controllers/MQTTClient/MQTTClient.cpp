#include "MQTTClient.h"

MQTTClient::MQTTClient(const std::string& broker_url, const std::string& port):
  broker_url(broker_url),
  port(port)
{
  try{
    
    // 创建io_context ioc 实例
    ioc = std::make_shared<boost::asio::io_context>();//
    // 创建work_guard 防止io_context在没有任务时退出
    work_guard = std::make_unique<as::executor_work_guard<as::io_context::executor_type>>(ioc->get_executor());
    // 创建线程运行io_context
    mqtt_thread = std::thread([this]() {
      std::cout << "[MQTT] io_context线程启动" << std::endl;
      ioc->run();
      std::cout << "[MQTT] io_context线程结束" << std::endl;
    });

    // 创建发送MQTT客户端
    send_client = MQTT_NS::make_async_client(ioc, broker_url, port);
    if (send_client == nullptr) {
      throw std::runtime_error("[MQTT] 创建发送MQTT客户端失败");
    }
    send_client_id = SnowflakeIdGenerator::getInstance().nextIdStr();
    send_client->set_client_id(send_client_id);

    // 设置发送客户端状态为 Connecting
    {
      std::lock_guard<std::mutex> lock(client_mutex);
      m_client_states[send_client_id] = MQTTClientTypes::Connecting;
    }
    send_client->set_connack_handler([this, send_client_id](bool sp, MQTT_NS::connect_return_code connack_return_code) {
      std::cout << "[MQTT] 发送MQTT客户端连接成功！" << std::endl;
      // 设置发送客户端状态为 Connected
      std::lock_guard<std::mutex> lock(client_mutex);
      m_client_states[send_client_id] = MQTTClientTypes::Connected;
    });
    send_client->set_close_handler([this, send_client_id](MQTT_NS::close_reason reason) {
      std::cout << "[MQTT] 发送MQTT客户端连接关闭！" << std::endl;
      // 设置发送客户端状态为 Disconnected
      std::lock_guard<std::mutex> lock(client_mutex);
      m_client_states[send_client_id] = MQTTClientTypes::Disconnected;
    });
    send_client->set_error_handler([this, send_client_id](MQTT_NS::error_code ec) {
      std::cerr << "[MQTT] 发送MQTT客户端连接错误: " << ec.message() << std::endl;
      // 设置发送客户端状态为 Error
      std::lock_guard<std::mutex> lock(client_mutex);
      m_client_states[send_client_id] = MQTTClientTypes::Error;
    });

    send_client->async_connect();
    

  }
  catch(const std::exception& e)
  {
    std::cerr << "[MQTT] 错误: " << e.what() << std::endl;
  }
}

MQTTClient::~MQTTClient()
{
  try {
    // 1. 断开所有 m_clients 中的 MQTT 客户端连接
    {
      std::lock_guard<std::mutex> lock1(m_mutex);
      std::lock_guard<std::mutex> lock2(client_mutex);
      for (auto& pair : m_clients) {
        if (pair.second) {
          pair.second->async_disconnect();
        }
      }
      m_clients.clear();
    }

    // 2. 断开发送用的 MQTT 客户端
    if (send_client) {
      send_client->async_disconnect();
    }

    // 2.5 等待所有客户端断开连接完成
    while (true) {
      std::vector<std::string> to_remove;
      {
        std::lock_guard<std::mutex> lock(client_mutex);
        for (auto& pair : m_client_states) {
          // 移除所有断开连接或错误的客户端
          if (pair.second == MQTTClientTypes::Disconnected || pair.second == MQTTClientTypes::Error) {
            to_remove.push_back(pair.first);
          }
        }
        for (const auto& key : to_remove) {
          m_client_states.erase(key);
        }
        if (m_client_states.empty()) break;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(10));//等待10毫秒
    }

    // 3. 释放 work_guard，让 io_context 可以退出
    if (work_guard) {
      work_guard.reset();
    }

    // 4. 停止 io_context
    if (ioc) {
      ioc->stop();
    }

    // 5. 等待 mqtt_thread 结束
    if (mqtt_thread.joinable()) {
      mqtt_thread.join();
    }

    std::cout << "[MQTT] MQTTClient 析构完成" << std::endl;
  }
  catch (const std::exception& e) {
    std::cerr << "[MQTT] 析构错误: " << e.what() << std::endl;
  }
}

/**
 * @brief 为WebSocket连接创建对应的MQTT客户端并建立连接
 *
 * @param wsConn WebSocket连接的智能指针，用于后续将MQTT消息转发给对应的客户端
 * @param topics 需要订阅的MQTT话题列表
 * @return true  连接请求已成功发起（注意：这是异步操作，返回true不代表连接已成功）
 * @return false 参数无效、连接已存在、或创建客户端失败
 *
 * @note 这是一个异步操作，实际连接结果通过回调函数处理：
 *       - connack_handler: 连接成功时触发，会将client保存到m_clients
 *       - error_handler: 连接失败时触发，会清理资源
 *       - close_handler: 连接关闭时触发，会从m_clients移除
 */
bool MQTTClient::add(const drogon::WebSocketConnectionPtr& wsConn, const std::vector<std::string>& topics)
{
  // ========= 参数校验 =========
  if (topics.empty()) {
    return false;  // 话题列表为空，无需创建连接
  }
  if (wsConn == nullptr) {
    return false;  // WebSocket连接无效
  }

  // ========= 检查是否已存在连接 =========
  {
    std::lock_guard<std::mutex> lock(m_mutex);  // 加锁防止并发检查时的竞态条件
    if(m_clients.find(wsConn) != m_clients.end())return false;  // 该WS连接已有对应的MQTT客户端
  }

  try{
    
    // 创建MQTT客户端
    auto client = MQTT_NS::make_async_client(
      ioc, // io_context
      broker_url, // 服务器地址
      port // 端口号
    );

    if (client == nullptr) { // 创建失败，则返回false
      return false;
    }
    // 设置客户端ID
    std::string client_id = SnowflakeIdGenerator::getInstance().nextIdStr(); // 客户端ID (雪花算法生成)
    client->set_client_id(client_id);

    // 设置客户端状态为 Connecting
    {
      std::lock_guard<std::mutex> lock(client_mutex);
      m_client_states[client_id] = MQTTClientTypes::Connecting;
    }

    /**
     * 使用weak_ptr保存WS连接，避免循环引用导致内存泄漏
     * 因为lambda会被MQTT客户端持有，如果用shared_ptr会导致WS连接无法释放
     */
    std::weak_ptr<WebSocketConnection> weakWs = wsConn;

    /**
     * 连接成功回调 (connack_handler)
     * 当MQTT服务器返回CONNACK包时触发，表示TCP连接已建立且MQTT握手完成
     *
     * @param sp Session Present标志，表示服务器是否恢复了之前的会话
     * @param connack_return_code 连接返回码，accepted表示成功
     *
     * 捕获说明：
     * - this: 访问成员变量m_clients和m_mutex
     * - wsConn: 作为m_clients的key（shared_ptr）
     * - client: 按值捕获智能指针，保证client在回调期间不被销毁
     * - topics: 连接成功后需要订阅的话题列表
     */
    client->set_connack_handler([this, wsConn, client, topics, client_id](bool sp, MQTT_NS::connect_return_code connack_return_code) {
        std::cout << "连接成功！" << std::endl;
        // 设置客户端状态为 Connected
        {
          std::lock_guard<std::mutex> lock(client_mutex);
          m_client_states[client_id] = MQTTClientTypes::Connected;
        }
        // 保存WS连接和MQTT客户端的对应关系
        // 加锁保护，因为可能有多个用户同时连接
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_clients[wsConn] = client;
        }
        // 订阅所有话题
        // topics 是话题列表
        if (!topics.empty()) {
          for (const auto& topic : topics) {
            client->async_subscribe(topic, MQTT_NS::qos::at_most_once);
          }
        }
        return true;
      }
    );

    /**
     * 连接关闭回调 (close_handler)
     * 当MQTT连接正常关闭时触发（如服务器主动断开、客户端调用disconnect等）
     * 需要清理m_clients中的映射关系，释放资源
     */
    client->set_close_handler([this, wsConn, client_id](MQTT_NS::close_reason reason) {
        std::cout << "连接关闭！" << std::endl;
        // 设置客户端状态为 Disconnected
        {
          std::lock_guard<std::mutex> lock(client_mutex);
          m_client_states[client_id] = MQTTClientTypes::Disconnected;
        }
        // 从m_clients中移除客户端
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_clients.erase(wsConn);
        }
        return true;
    });

    /**
     * 连接错误回调 (error_handler)
     * 当发生网络错误、连接超时等异常情况时触发
     * 需要清理m_clients中的映射关系，防止资源泄漏
     */
    client->set_error_handler([this, wsConn, client_id](MQTT_NS::error_code ec) {
        std::cerr << "[MQTT] 连接错误: " << ec.message() << std::endl;
        // 设置客户端状态为 Error
        {
          std::lock_guard<std::mutex> lock(client_mutex);
          m_client_states[client_id] = MQTTClientTypes::Error;
        }
        // 从 m_clients 中移除（如果存在）
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            m_clients.erase(wsConn);
        }
    });

    /**
     * 消息接收回调 (publish_handler)
     * 当收到订阅话题的消息时触发，将消息转发给对应的WebSocket客户端
     *
     * @param packet_id 消息包ID（QoS > 0时有效）
     * @param pubopts 发布选项（包含QoS、retain等信息）
     * @param topic_name 消息所属的话题名称
     * @param contents 消息内容
     */
    client->set_publish_handler([weakWs](MQTT_NS::optional<std::uint16_t> packet_id,
                                  MQTT_NS::publish_options pubopts,
                                  MQTT_NS::buffer topic_name,
                                  MQTT_NS::buffer contents) {
        // 获取WS连接的强引用
        auto ws = weakWs.lock();
        if (ws && ws->connected()) {
          // 转发消息到WebSocket客户端
          ws->send(contents);
        }
        return true;
    });

    /**
     * 发起异步连接请求
     * async_connect() 是非阻塞的，会立即返回
     * 连接结果通过上面设置的回调函数异步通知：
     * - 成功: connack_handler 被调用
     * - 失败: error_handler 被调用
     * - 关闭: close_handler 被调用
     *
     * 因此这里返回 true 表示"连接请求已成功发起"，而非"连接已成功建立"
     */
    client->async_connect();
    return true;
  }
  catch(const std::exception& e)
  {
    std::cerr << "[MQTT] 错误: " << e.what() << std::endl;
    return false;
  }
}


/**
 * @brief 断开指定WebSocket连接对应的MQTT客户端
 *
 * @param wsConn 要断开的WebSocket连接
 * @return true  断开请求已成功发起
 * @return false 参数无效或连接不存在
 */
bool MQTTClient::del(const drogon::WebSocketConnectionPtr& wsConn)
{
  // ========= 参数校验 =========
  if (wsConn == nullptr) {
    return false;
  }

  MqttClient client = nullptr;

  // ========= 查找并移除客户端 =========
  {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_clients.find(wsConn);
    if (it == m_clients.end()) {
      return false;  // 该WS连接没有对应的MQTT客户端
    }
    client = it->second;
    m_clients.erase(it);  // 先从map中移除，防止重复删除
  }

  // ========= 断开MQTT连接 =========
  try {
    if (client) {
      client->async_disconnect();  // 异步断开连接
    }
    return true;
  }
  catch (const std::exception& e) {
    std::cerr << "[MQTT] 断开连接错误: " << e.what() << std::endl;
    return false;
  }
}


bool MQTTClient::operator<<(const MQTT_send_info& MQTT_send_info)
{
  if (send_client == nullptr) {
    return false;
  }
  {
    std::lock_guard<std::mutex> lock(client_mutex);
    if (m_client_states[send_client_id] != MQTTClientTypes::Connected) {
      return false;
    }
    try {
      send_client->async_publish(MQTT_send_info.topic, MQTT_send_info.message, MQTT_send_info.qos);
      return true;
    }
    catch (const std::exception& e) {
      std::cerr << "[MQTT] 发布消息错误: " << e.what() << std::endl;
      return false;
    }
  }

}

