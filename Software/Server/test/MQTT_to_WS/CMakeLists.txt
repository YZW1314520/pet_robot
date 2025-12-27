cmake_minimum_required(VERSION 3.10)
project(mqtt_ws_test)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# mqtt_cpp路径
set(MQTT_CPP_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../../Thirdparty/third_party/mqtt_cpp")

# 查找依赖
find_package(Boost REQUIRED COMPONENTS system program_options)
find_package(Threads REQUIRED)

# 包含目录
include_directories(
    ${MQTT_CPP_DIR}/include
    ${Boost_INCLUDE_DIRS}
)

# 1. MQTT Broker
add_executable(mqtt_broker mqtt_broker.cpp)
target_link_libraries(mqtt_broker
    ${Boost_LIBRARIES}
    Threads::Threads
)

# 2. MQTT模拟器(模拟单片机)
add_executable(mqtt_simulator mqtt_simulator.cpp)
target_link_libraries(mqtt_simulator
    ${Boost_LIBRARIES}
    Threads::Threads
)

# 3. Drogon WebSocket服务器 (桥接MQTT和WebSocket)
find_package(Drogon CONFIG REQUIRED)
add_executable(drogon_ws_server drogon_ws_server.cpp)
target_link_libraries(drogon_ws_server
    Drogon::Drogon
    ${Boost_LIBRARIES}
    Threads::Threads
)
