#include "MQTTClient.h"

MQTTClient::MQTTClient(const std::string& broker_url, const std::string& port):
  broker_url(broker_url),
  port(port)
{
  try{
    // 创建io_context ioc 实例
    ioc = std::make_shared<boost::asio::io_context>();
    // 创建work_guard 防止io_context在没有任务时退出
    work_guard = std::make_unique<as::executor_work_guard<as::io_context::executor_type>>(ioc->get_executor());
    // 创建线程运行io_context
    mqtt_thread = std::thread([this]() {
      std::cout << "[MQTT] io_context线程启动" << std::endl;
      ioc->run();
      std::cout << "[MQTT] io_context线程结束" << std::endl;
    });
  }
  catch(const std::exception& e)
  {
    std::cerr << "[MQTT] 错误: " << e.what() << std::endl;
  }
}

MQTTClient::~MQTTClient()
{

}

// 增加链接
bool MQTTClient::operator+=(const std::string& topic, const WebSocketConnectionPtr& wsConn)
{
  // 创建MQTT客户端
  auto client = MQTT_NS::make_async_client(
    ioc, // io_context
    broker_url, // 服务器地址
    port // 端口号
  );

  // 保存WS连接和MQTT客户端的对应关系
  // 加锁保护，因为可能有多个用户同时连接
  {
      std::lock_guard<std::mutex> lock(g_mutex);
      m_clients[wsConn] = client;
  }

  // 设置客户端ID
  client->set_client_id(topic); // 客户端ID
  std::weak_ptr<WebSocketConnection> weakWs = wsConn;

  // 设置连接回调
  client->set_connack_handler([this, weakWs, topic](bool sp, MQTT_NS::connect_return_code rc) {
    if(rc == MQTT_NS::connect_return_code::accepted)
    {
      std::cout << "[MQTT] 连接成功" << std::endl;
    }
  });
  // 设置关闭回调
  client->set_close_handler([this, topic](MQTT_NS::close_reason reason) {
    std::cout << "[MQTT] 连接关闭" << std::endl;
    // 从m_clients中移除客户端
    m_clients.erase(topic);
  });
  // 设置错误回调
  client->set_error_handler([this, topic](MQTT_NS::error_code ec) {
    std::cout << "[MQTT] 错误: " << ec.message() << std::endl;

    client->async_connect();
    // 将客户端添加到m_clients中
    m_clients[topic] = client;

    return true;

  }
}

// 减少链接
bool MQTTClient::operator-=(const std::string& topic)
{
}

// 设置订阅
bool MQTTClient::operator=(const std::string& topic)
{
}

// 发布消息
bool MQTTClient::operator<<(const std::string& topic)
{
}

// 接收消息
bool MQTTClient::operator>>(const std::string& topic)
{

}