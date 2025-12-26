#ifndef AuthWebSocketClient_h
#define AuthWebSocketClient_h

#include <drogon/WebSocketController.h>
using namespace drogon;

// 登陆和注册的逻辑
class AuthWebSocketClient : public WebSocketController<AuthWebSocketClient> {
    
private:
  WebSocketConnectionPtr m_conn; // 当前连接的WebSocket连接
  // 密码加密工具
  OpenSSL m_openssl;

public:
    METHOD_LIST_BEGIN
    WS_PATH_ADD(AuthWebSocketClient::handleLogin,"/auth/login", Get); // 将路径 “/test” 绑定到当前处理函数
    METHOD_LIST_END
    // =========== 链接 =============
    void handleNewConnection(const HttpRequestPtr& req, const WebSocketConnectionPtr& conn) override;
    // =========== 发送信息 =============
    void handleConnectionClosed(const HttpRequestPtr& req, const WebSocketConnectionPtr& conn) override;
    // =========== 断开连接 =============
    void handleNewMessage(const WebSocketConnectionPtr& conn) override;
};


#endif