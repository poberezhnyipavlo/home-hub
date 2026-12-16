#include "MqttClient.h"

#include <mqtt/async_client.h>

#include <chrono>
#include <condition_variable>
#include <iostream>
#include <mutex>
#include <string>
#include <utility>

MqttClient::MqttClient(std::string address, std::string topic, std::chrono::milliseconds poll_timeout)
    : server_address_(std::move(address)), topic_(std::move(topic)), poll_timeout_(poll_timeout) {}

void MqttClient::run(const std::stop_token& token) {
    mqtt::async_client client(server_address_, std::string{kClientId});

    mqtt::connect_options connect_options;
    connect_options.set_clean_session(true);
    client.start_consuming();

    while (!token.stop_requested()) {
        try {
            std::cout << "Connecting to messaging server...\n";
            client.connect(connect_options)->wait();

            client.subscribe(topic_, 1)->wait();
            std::cout << "Subscribing to topic " << topic_ << "...\n";

            while (!token.stop_requested()) {
                mqtt::const_message_ptr msg;

                if (client.try_consume_message_for(&msg, poll_timeout_)) {
                    if (!msg) {
                        std::cerr << "Disconnected from broker.\n";
                        sleepFor(token);
                        break;
                    }
                    std::cout << "Topic: " << msg->get_topic() << " | "
                              << "Payload: " << msg->get_payload() << '\n';
                }
            }
        } catch (const mqtt::exception& e) {
            std::cerr << "messaging error: " << e.what() << '\n';
            sleepFor(token);
        }
    }

    client.stop_consuming();

    if (client.is_connected()) {
        client.disconnect()->wait();
    }
}

void MqttClient::sleepFor(std::stop_token token) {
    std::mutex mutex;
    std::condition_variable_any cv;
    std::unique_lock<std::mutex> lock(mutex);

    cv.wait_for(lock, std::move(token), kReconnectDelay, [] {
        return false;
    });
}
