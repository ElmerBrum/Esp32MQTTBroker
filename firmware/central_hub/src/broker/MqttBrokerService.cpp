#include "MqttBrokerService.h"

#include <utility>

#include "../../config.h"

MqttBrokerService::AuthPicoServer::AuthPicoServer(uint16_t port,
                                                  const BrokerCredentials& creds)
    : PicoMQTT::Server(port),
      username_(creds.username != nullptr ? creds.username : ""),
      password_(creds.password != nullptr ? creds.password : "") {}

PicoMQTT::ConnectReturnCode MqttBrokerService::AuthPicoServer::auth(const char* client_id,
                                                                    const char* username,
                                                                    const char* password) {
    (void)client_id;

    if (username_.isEmpty() && password_.isEmpty()) {
        return PicoMQTT::CRC_ACCEPTED;
    }

    if (!username_.isEmpty() && username == nullptr) {
        return PicoMQTT::CRC_BAD_USERNAME_OR_PASSWORD;
    }

    if (!password_.isEmpty() && password == nullptr) {
        return PicoMQTT::CRC_BAD_USERNAME_OR_PASSWORD;
    }

    const char* providedUser = (username != nullptr) ? username : "";
    const char* providedPass = (password != nullptr) ? password : "";

    if (username_ == providedUser && password_ == providedPass) {
        return PicoMQTT::CRC_ACCEPTED;
    }

    return PicoMQTT::CRC_BAD_USERNAME_OR_PASSWORD;
}

MqttBrokerService::MqttBrokerService(SensorRegistry& registry,
                                     HubNetworkManager& network,
                                     const BrokerCredentials& creds)
    : registry_(registry),
      network_(network),
      server_(HubLimits::MQTT_BROKER_PORT, creds) {}

void MqttBrokerService::begin() {
    if (started_) {
        return;
    }

    server_.subscribe("#", [this](const char* topic, const char* payload) {
        handleIncomingMessage(topic, payload);
    });
    server_.begin();
    started_ = true;
}

void MqttBrokerService::loop() {
    server_.loop();
}

void MqttBrokerService::setOnMessageCallback(MessageCallback callback) {
    onMessageCallback_ = std::move(callback);
}

void MqttBrokerService::handleIncomingMessage(const char* topic, const char* payload) {
    if (topic == nullptr || topic[0] == '\0') {
        return;
    }

    const String topicStr(topic);
    const String payloadStr(payload != nullptr ? payload : "");
    const uint32_t epochSec = network_.getCurrentEpoch();

    registry_.recordMessage(topicStr, payloadStr, epochSec);

    if (onMessageCallback_) {
        onMessageCallback_(topicStr, payloadStr, epochSec);
    }
}
