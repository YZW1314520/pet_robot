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

    //  ================= 创建发送MQTT客户端 =================
    send_client = MQTT_NS::make_async_client(ioc, broker_url, port);
    if (send_client == nullptr) {
      throw std::runtime_error("[MQTT] 创建发送MQTT客户端失败");
    }
    send_client_id = SnowflakeIdGenerator::getInstance().nextIdStr();
    send_client->set_client_id(send_client_id);

    // 设置发送客户端状态为 Connecting
    {
      std::lock_guard<std::mutex> lock(m_state_mutex);
      m_client_states[send_client_id] = MQTTClientTypes::Connecting;
    }
    send_client->set_connack_handler([this, send_client_id](bool sp, MQTT_NS::connect_return_code connack_return_code) {
      // 设置发送客户端状态为 Connected
      std::lock_guard<std::mutex> lock(m_state_mutex);
      m_client_states[send_client_id] = MQTTClientTypes::Connected;
    });
    send_client->set_close_handler([this, send_client_id](MQTT_NS::close_reason reason) {
      // 设置发送客户端状态为 Disconnected
      std::lock_guard<std::mutex> lock(m_state_mutex);
      m_client_states[send_client_id] = MQTTClientTypes::Disconnected;
    });
    send_client->set_error_handler([this, send_client_id](MQTT_NS::error_code ec) {
      // 设置发送客户端状态为 Error
      std::lock_guard<std::mutex> lock(m_state_mutex);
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
      std::lock_guard<std::mutex> lock(m_mutex);
      for (auto& pair : m_clients) {
        if (pair.second.client) {
          pair.second.client->async_disconnect();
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
        
        std::lock_guard<std::mutex> lock(m_state_mutex);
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
 * @brief 创建MQTT客户端并建立连接
 *
 * @param sendFunc 发送数据的回调函数
 * @param topics 需要订阅的MQTT话题列表
 * @return std::string 成功返回生成的客户端ID，失败返回空字符串
 */
std::string MQTTClient::add(std::function<void(const std::string&)> sendFunc, const std::vector<std::string>& topics)
{
  if (topics.empty() || !sendFunc) {
    return "";
  }

  std::string clientId = SnowflakeIdGenerator::getInstance().nextIdStr();

  try {
    auto client = MQTT_NS::make_async_client(ioc, broker_url, port);
    if (client == nullptr) {
      return "";
    }
    client->set_client_id(clientId);

    {
      std::lock_guard<std::mutex> lock(m_state_mutex);
      m_client_states[clientId] = MQTTClientTypes::Connecting;
    }

    client->set_connack_handler([this, clientId, client, topics, sendFunc](bool sp, MQTT_NS::connect_return_code connack_return_code) {
        std::cout << "[MQTT] 客户端 " << clientId << " 连接成功！" << std::endl;
        {
          std::lock_guard<std::mutex> lock(m_state_mutex);
          m_client_states[clientId] = MQTTClientTypes::Connected;
        }
        {
          std::lock_guard<std::mutex> lock(m_mutex);
          m_clients[clientId] = MQTTClient::ClientInfo{sendFunc, client};
        }
        for (const auto& topic : topics) {
          client->async_subscribe(topic, MQTT_NS::qos::at_most_once);
        }
        return true;
    });

    client->set_close_handler([this, clientId](MQTT_NS::close_reason reason) {
        std::cout << "[MQTT] 客户端 " << clientId << " 连接关闭！" << std::endl;
        {
          std::lock_guard<std::mutex> lock(m_state_mutex);
          m_client_states[clientId] = MQTTClientTypes::Disconnected;
        }

        return true;
    });

    client->set_error_handler([this, clientId](MQTT_NS::error_code ec) {
        std::cerr << "[MQTT] 客户端 " << clientId << " 连接错误: " << ec.message() << std::endl;
        {
          std::lock_guard<std::mutex> lock(m_state_mutex);
          m_client_states[clientId] = MQTTClientTypes::Error;
        }

    });

    client->set_publish_handler([this, clientId](MQTT_NS::optional<std::uint16_t> packet_id,
                                  MQTT_NS::publish_options pubopts,
                                  MQTT_NS::buffer topic_name,
                                  MQTT_NS::buffer contents) {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_clients.find(clientId);
        if (it != m_clients.end() && it->second.sendFunc) {
          it->second.sendFunc(std::string(contents.data(), contents.size()));
        }
        return true;
    });

    client->async_connect();
    return clientId;
  }
  catch (const std::exception& e) {
    std::cerr << "[MQTT] 错误: " << e.what() << std::endl;
    return "";
  }
}

/**
 * @brief 断开指定ID的MQTT客户端
 *
 * @param clientId 客户端唯一标识
 * @return true  断开请求已成功发起
 * @return false 参数无效或连接不存在
 */
bool MQTTClient::del(const std::string& clientId)
{
  if (clientId.empty()) {
    return false;
  }

  MqttClient client = nullptr;

  {
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_clients.find(clientId);
    if (it == m_clients.end()) {
      return false;
    }
    client = it->second.client;
  }

  try {
    if (client) {
      client->async_disconnect();

      std::lock_guard<std::mutex> lock(m_state_mutex);
      while (true) {
        {
          std::lock_guard<std::mutex> lock(m_state_mutex);
            // 移除所有断开连接或错误的客户端
          if (client.second == MQTTClientTypes::Disconnected || client.second == MQTTClientTypes::Error) {
            m_client_states.erase(key);
            break;
          }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(10));//等待10毫秒
      }
      return true;
    }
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
    std::lock_guard<std::mutex> lock(m_state_mutex);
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

