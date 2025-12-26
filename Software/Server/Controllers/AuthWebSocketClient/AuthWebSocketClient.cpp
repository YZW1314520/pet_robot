
 #include "AuthWebSocketClient.h"

using namespace drogon;

// =============== 链接 ===============
// 参数 ：req：请求对象，conn：连接对象
void AuthWebSocketClient::handleNewConnection(const HttpRequestPtr& req, const WebSocketConnectionPtr& conn)
{
  // 获取请求参数
  auto username = req->getParameter("username");
  auto password = req->getParameter("password");

  // 验证请求参数
  if (username.empty() || password.empty()) {
    req->send(HttpResponse::newHttpResponse());
    return;
  }


}

// =============== 发送信息 ===============
void AuthWebSocketClient::handleConnectionClosed(const WebSocketConnectionPtr& conn) 
{
  // 获取请求参数
  auto message = conn->getHttpRequest()->getBody();

  // 验证请求参数
  if (message.empty()) {
    conn->send(HttpResponse::newHttpResponse());
    return;
  }

}

// =============== 断开链接 ===============
void AuthWebSocketClient::handleNewMessage(const WebSocketConnectionPtr& conn)
{

}