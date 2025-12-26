#ifndef _DeviceAuthService_h
#define _DeviceAuthService_h

#include "../../tool/OpenSSL/OpenSSL.h"

// 设备认证服务
class DeviceAuthService {
private:
    OpenSSL openssl; // 密码加密工具
    
public:
    DeviceAuthService();
    ~DeviceAuthService();
    // 认证设备 
};

#endif// 设备认证服务