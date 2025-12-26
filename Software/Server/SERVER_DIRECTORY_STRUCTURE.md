# Server模块目录结构说明

## 目录概览

```
Server/
├── main.cpp                    # 主程序入口文件
├── common/                     # 公共定义模块
├── Controllers/                # 控制器模块
├── Models/                     # 数据模型模块
├── Services/                   # 业务服务模块
├── Storage/                    # 存储模块
├── plugins/                    # 插件模块
├── tool/                       # 工具类模块
├── test/                       # 测试文件模块
├── data/                       # 运行时数据目录
├── Thirdparty/                 # 第三方库
└── build/                      # 构建输出目录
```

---

## 一、核心源代码模块

### 1. main.cpp
- **功能**: 服务器主程序入口
- **说明**: 当前为简单的Hello World程序，需要后续完善

### 2. common/ - 公共定义
```
common/
├── constant.h      # 常量定义
├── error.h         # 错误码定义
└── variable.h      # 全局变量定义
```
- **功能**: 存放项目中通用的常量、错误码、全局变量等定义

### 3. Controllers/ - 控制器
```
Controllers/
├── AuthWebSocketClient/        # WebSocket认证客户端控制器
│   ├── AuthWebSocketClient.h
│   └── AuthWebSocketClient.cpp
└─  DeviceTcpController/        # 设备TCP连接控制器
    ── DeviceTcpController.h
    └── DeviceTcpController.cpp

```
- **功能**: 处理各类客户端请求的控制器
- **子模块**:
  - `AuthWebSocketClient`: 处理WebSocket认证相关逻辑
  - `DeviceTcpController`: 处理设备端TCP连接
  - `MobileHttpController`: 处理移动端HTTP请求

### 4. plugins/ - 插件模块
```
plugins/

```
- **功能**: 可扩展的插件系统
- **当前插件**: MQTT桥接功能，用于MQTT协议转换

### 5. tool/ - 工具类
```
tool/
└── OpenSSL/                    # OpenSSL加密工具
    ├── OpenSSL.h
    └── OpenSSL.cpp
```
- **功能**: 提供通用工具类
- **当前工具**: OpenSSL加密相关功能封装

---

## 二、预留模块（待开发）

### 6. Models/ - 数据模型
- **功能**: 存放数据库模型、数据结构定义
- **用途**: 后续用于定义用户、设备等数据模型

### 7. Services/ - 业务服务
- **功能**: 存放业务逻辑服务层代码
- **用途**: 后续用于实现具体业务逻辑

### 8. Storage/ - 存储层
- **功能**: 存放数据持久化相关代码
- **状态**: 空目录（仅有.gitkeep）
- **用途**: 后续用于实现数据库访问、文件存储等

---

## 三、测试模块

### 9. test/ - 测试文件
```
test/
├── mqtt_client_test.cpp        # MQTT客户端测试
├── mqtt_server_test.cpp        # MQTT服务器测试
├── mqtt_server_test.h          # MQTT服务器测试头文件
├── test_MQTT_To_WS.cpp         # MQTT到WebSocket转换测试
├── test_MQTT_To_WS.h           # MQTT到WebSocket转换测试头文件
├── test_mqtt_ws_main.cpp       # MQTT-WebSocket主测试程序
├── test_websocket_client.py    # WebSocket客户端测试脚本（Python）
└── build/                      # 测试构建输出目录
```
- **功能**: 各模块的单元测试和集成测试
- **测试类型**:
  - MQTT客户端/服务器测试
  - MQTT与WebSocket互转测试
  - WebSocket客户端测试脚本

---

## 四、运行时数据

### 10. data/ - 运行时数据
```
data/
├── log/                        # 日志文件目录
│   └── .gitkeep
└── model/                      # 模型文件目录
    └── .gitkeep
```
- **功能**: 存放程序运行时产生的数据
- **子目录**:
  - `log/`: 日志文件存储
  - `model/`: 模型文件存储（如AI模型等）

---

## 五、第三方依赖

### 11. Thirdparty/ - 第三方库
```
Thirdparty/
└── third_party/
    └── mqtt_cpp/               # MQTT C++库
        ├── include/            # 头文件（包含大量MQTT相关头文件）
        ├── example/            # 示例代码（30+个示例）
        ├── test/               # 库自带测试
        ├── cmake/              # CMake配置
        ├── CMakeLists.txt
        ├── README.md
        └── LICENSE_1_0.txt
```
- **功能**: 存放第三方依赖库
- **当前依赖**: mqtt_cpp - 一个header-only的MQTT C++库
- **库特点**:
  - 支持MQTT v3.1.1和v5.0协议
  - 支持TLS加密连接
  - 支持WebSocket传输
  - 包含broker和client实现

---

## 六、构建输出

### 12. build/ - 构建目录
- **功能**: CMake构建产物输出目录
- **内容**: 编译生成的目标文件、可执行文件、CMake缓存等
- **说明**: 此目录内容可以随时删除并重新生成

---