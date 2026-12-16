#pragma once

#include <charconv>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <chrono>
#include <system_error>
#include <string_view>

namespace config {

inline constexpr const char* kMqttServerAddressKey = "HUB_MQTT_URL";
inline constexpr const char* kMqttTopicKey = "HUB_MQTT_TOPIC";
inline constexpr const char* kDbUrlKey = "HUB_DB_URL";
inline constexpr const char* kMqttPollTimeoutKey = "HUB_MQTT_POLL_TIMEOUT_MS";

inline constexpr int kDefaultMqttPollTimeoutMs = 200;

struct Config {
    std::string mqtt_server_address;
    std::string mqtt_topic;
    std::chrono::milliseconds mqtt_poll_timeout{kDefaultMqttPollTimeoutMs};
    std::string db_url;
};

template <typename T>
T parseValue(const char* key, std::string_view text) {
    static_assert(
        std::is_same_v<T, std::string> || std::is_integral_v<T>,
        "config: unsupported env value type"
    );

    if constexpr (std::is_same_v<T, std::string>) {
        return std::string(text);
    } else {
        T value{};

        const auto [ptr, ec] = std::from_chars(text.data(), text.data() + text.size(), value);
        if (ec != std::errc{} || ptr != text.data() + text.size()) {
            throw std::runtime_error(std::string("invalid number in ") + key);
        }
        return value;
    }
}

template<typename T>
T requireEnv(const char* key) {
    const auto* value = std::getenv(key);
    if (value != nullptr) {
        return parseValue<T>(key, value);
    }

    throw std::runtime_error(std::string("missing env ") + key);
}

template<typename T>
T getEnvOr(const char* key, T default_value) {
    const auto* value = std::getenv(key);
    if (value != nullptr) {
        return parseValue<T>(key, value);
    }

    return default_value;
}

inline Config get() {
    const std::chrono::milliseconds mqtt_poll_timeout = std::chrono::milliseconds(getEnvOr<int>(kMqttPollTimeoutKey, kDefaultMqttPollTimeoutMs));

    if (mqtt_poll_timeout <= std::chrono::milliseconds::zero()) {
        throw std::runtime_error(std::string("must be positive: ") + kMqttPollTimeoutKey);
    }

    Config config;

    config.mqtt_server_address = requireEnv<std::string>(kMqttServerAddressKey);
    config.mqtt_topic = requireEnv<std::string>(kMqttTopicKey);
    config.db_url = requireEnv<std::string>(kDbUrlKey);
    config.mqtt_poll_timeout = mqtt_poll_timeout;

    return config;
}

}  // namespace config