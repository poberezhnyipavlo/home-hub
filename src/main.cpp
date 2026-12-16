#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <functional>
#include <iostream>
#include <string>
#include <thread>

#include "messaging//MqttClient.h"
#include "config/Config.h"

namespace {
std::atomic<bool> stop_requested{false}; // NOLINT(cppcoreguidelines-avoid-non-const-global-variables)

void signalHandler(int /*signal*/) { stop_requested.store(true); }

bool installSignalHandlers() {
    return std::signal(SIGINT, signalHandler) != SIG_ERR &&
           std::signal(SIGTERM, signalHandler) != SIG_ERR;
}

void mqttLoop(const std::stop_token& token, MqttClient& client) {
    try {
        client.run(token);
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        stop_requested.store(true);
    }
}
}  // namespace

int main() {
    if (std::setvbuf(stdout, nullptr, _IOLBF, 0) != 0) {
        std::cerr << "Failed to set line buffering for stdout\n";
    }

    if (!installSignalHandlers()) {
        std::cerr << "Failed to install signal handlers\n";
        return 1;
    }

    std::cout << "Starting...\n";

    config::Config config;
    try {
        config = config::get();
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }

    MqttClient mqtt_client(config.mqtt_server_address, config.mqtt_topic, config.mqtt_poll_timeout);

    std::jthread mqtt_thread(mqttLoop, std::ref(mqtt_client));

    while (!stop_requested.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::cout << "Stopping...\n";
    mqtt_thread.request_stop();

    return 0;
}