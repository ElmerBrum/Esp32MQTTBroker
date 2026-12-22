#pragma once

#include <Arduino.h>
#include <PicoMQTT.h>
#include <cstdint>
#include <functional>

#include "HubNetworkManager.h"
#include "SensorRegistry.h"

struct BrokerCredentials {
    const char* username;
    const char* password;
};

class MqttBrokerService {
 public:
    using MessageCallback =
        std::function<void(const String& topic, const String& payload, uint32_t epochSec)>;

    MqttBrokerService(SensorRegistry& registry,
                      HubNetworkManager& network,
                      const BrokerCredentials& creds);

    void begin();
    void loop();
    void setOnMessageCallback(MessageCallback callback);

 private:
    class AuthPicoServer final : public PicoMQTT::Server {
     public:
        AuthPicoServer(uint16_t port, const BrokerCredentials& creds);

     protected:
        PicoMQTT::ConnectReturnCode auth(const char* client_id,
                                         const char* username,
                                         const char* password) override;

     private:
        String username_;
        String password_;
    };

    void handleIncomingMessage(const char* topic, const char* payload);

    SensorRegistry& registry_;
    HubNetworkManager& network_;
    AuthPicoServer server_;
    MessageCallback onMessageCallback_;
    bool started_ = false;
};
