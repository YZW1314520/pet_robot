#ifndef MQTTBROKER_H
#define MQTTBROKER_H

#include <mqtt_client_cpp.hpp>
#include <mqtt/config.hpp>
#include <mqtt/broker/broker.hpp>
#include <mqtt/setup_log.hpp>

// MQTT Broker 服务器端
class MQTTBroker {
public:
    MQTTBroker();
    ~MQTTBroker();
};

#endif