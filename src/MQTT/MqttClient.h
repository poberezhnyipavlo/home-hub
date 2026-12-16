#pragma once

#include <stop_token>
#include <string>
#include <string_view>
#include <chrono>

class MqttClient {
public:
    MqttClient(std::string address, std::string topic, std::chrono::milliseconds poll_timeout);
    void run(const std::stop_token& token);

private:
    static constexpr std::string_view kClientId = "hub";
    static constexpr std::chrono::milliseconds kReconnectDelay{200};

    std::string server_address_;
    std::string topic_;
    std::chrono::milliseconds poll_timeout_;

    static void sleepFor(std::stop_token token);
};
