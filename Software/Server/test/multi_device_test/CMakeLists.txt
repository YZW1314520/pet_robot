cmake_minimum_required(VERSION 3.10)
project(multi_device_test)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# mqtt_cpp路径
set(MQTT_CPP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../Thirdparty/third_party/mqtt_cpp")

# 查找依赖
find_package(Boost REQUIRED COMPONENTS system program_options)
find_package(Threads REQUIRED)
find_package(Drogon CONFIG REQUIRED)

# 包含目录
include_directories(
    ${MQTT_CPP_DIR}/include
    ${Boost_INCLUDE_DIRS}
)

# 1. 服务器：一个WS连接订阅多个设备
add_executable(server server.cpp)
target_link_libraries(server
    Drogon::Drogon
    ${Boost_LIBRARIES}
    Threads::Threads
)

# 2. 多设备模拟器
add_executable(device_simulator device_simulator.cpp)
target_link_libraries(device_simulator
    ${Boost_LIBRARIES}
    Threads::Threads
)
# 3. MQTT Broker
add_executable(mqtt_broker mqtt_broker.cpp)
target_link_libraries(mqtt_broker
    ${Boost_LIBRARIES}
    Threads::Threads
)
