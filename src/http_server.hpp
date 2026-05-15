#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <string>
#include <thread>

class HttpServer {
public:
    HttpServer(uint16_t port, std::string jsonPayload);
    ~HttpServer();

    HttpServer(const HttpServer&) = delete;
    HttpServer& operator=(const HttpServer&) = delete;

    void updatePayload(std::string jsonPayload);
    void start();
    void stop();

private:
    uint16_t port_;
    std::string payload_;
    std::mutex payloadMutex_;
    std::atomic<bool> running_{false};
    int serverFd_{-1};
    std::thread worker_;

    void run();
    void handleClient(int clientFd);
    std::string currentPayload() const;
};
