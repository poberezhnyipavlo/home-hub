#include <csignal>
#include <iostream>
#include <thread>
#include <atomic>

std::atomic<bool> stop_requested{false};

void signalHandler(int) {
    stop_requested.store(true);
}

int main() {
    std::signal(SIGINT, signalHandler);
    std::signal(SIGTERM, signalHandler);

    std::cout << "Starting..." << std::endl;

    while (!stop_requested.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    std::cout << "Stopping..." << std::endl;

    return 0;
}