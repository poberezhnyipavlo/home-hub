cmake_minimum_required(VERSION 3.25)
project(home_hub LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)
FetchContent_Declare(
        libpqxx
        GIT_REPOSITORY https://github.com/jtv/libpqxx.git
        GIT_TAG 7.10.1
        GIT_SHALLOW TRUE
)
set(SKIP_BUILD_TEST ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(libpqxx)

find_package(PahoMqttCpp REQUIRED)
find_package(nlohmann_json REQUIRED)

add_executable(hub
        src/main.cpp
        src/messaging/MqttClient.cpp
        src/messaging/MqttClient.h
        src/config/Config.h
)

target_compile_options(hub PRIVATE -Wall -Wextra -Wpedantic)

target_link_libraries(hub PRIVATE
        pqxx
        PahoMqttCpp::paho-mqttpp3
        nlohmann_json::nlohmann_json
)
