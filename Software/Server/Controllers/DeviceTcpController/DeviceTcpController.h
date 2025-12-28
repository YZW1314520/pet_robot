#include <drogon/WebSocketController.h>
using namespace drogon;


class DeviceTcpController : public drogon::WebSocketController<DeviceTcpController> {
private:
public:
    WS_PATH_LIST_BEGIN
    WS_ADD_PATH_VIA_REGEX("/ws/([^/]+)", Get); 
    WS_PATH_LIST_END
    // ========== 链接 =============
    void handleNewConnection(const HttpRequestPtr& req,const WebSocketConnectionPtr& wsConn) override ;
    // ========= 接收信息 =============
    void handleNewMessage(const WebSocketConnectionPtr& wsConn,
                        std::string&& message,const WebSocketMessageType& msgType)override; 
    // ========= 断开连接 =============
    void handleConnectionClosed(const WebSocketConnectionPtr& wsConn) override

};