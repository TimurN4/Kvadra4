#include "http_server.hpp"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cstring>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {

constexpr int kBacklog = 8;
constexpr size_t kReadBuffer = 4096;

}  // namespace

HttpServer::HttpServer(uint16_t port, std::string jsonPayload)
    : port_(port), payload_(std::move(jsonPayload)) {}

HttpServer::~HttpServer() {
    stop();
}

void HttpServer::updatePayload(std::string jsonPayload) {
    std::lock_guard<std::mutex> lock(payloadMutex_);
    payload_ = std::move(jsonPayload);
}

std::string HttpServer::currentPayload() const {
    std::lock_guard<std::mutex> lock(payloadMutex_);
    return payload_;
}

void HttpServer::start() {
    if (running_.exchange(true)) {
        return;
    }
    worker_ = std::thread([this] { run(); });
}

void HttpServer::stop() {
    if (!running_.exchange(false)) {
        return;
    }

    if (serverFd_ >= 0) {
        ::shutdown(serverFd_, SHUT_RDWR);
        ::close(serverFd_);
        serverFd_ = -1;
    }

    if (worker_.joinable()) {
        worker_.join();
    }
}

void HttpServer::run() {
    serverFd_ = ::socket(AF_INET, SOCK_STREAM, 0);
    if (serverFd_ < 0) {
        perror("socket");
        running_ = false;
        return;
    }

    int reuse = 1;
    setsockopt(serverFd_, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

    sockaddr_in address{};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    address.sin_port = htons(port_);

    if (bind(serverFd_, reinterpret_cast<sockaddr*>(&address), sizeof(address)) < 0) {
        perror("bind");
        ::close(serverFd_);
        serverFd_ = -1;
        running_ = false;
        return;
    }

    if (listen(serverFd_, kBacklog) < 0) {
        perror("listen");
        ::close(serverFd_);
        serverFd_ = -1;
        running_ = false;
        return;
    }

    std::cout << "HTTP server listening on http://localhost:" << port_ << "/media_files\n";

    while (running_) {
        const int clientFd = ::accept(serverFd_, nullptr, nullptr);
        if (clientFd < 0) {
            if (running_) {
                perror("accept");
            }
            break;
        }
        handleClient(clientFd);
    }

    if (serverFd_ >= 0) {
        ::close(serverFd_);
        serverFd_ = -1;
    }
}

void HttpServer::handleClient(int clientFd) {
    char buffer[kReadBuffer];
    const ssize_t received = ::recv(clientFd, buffer, sizeof(buffer) - 1, 0);
    if (received <= 0) {
        ::close(clientFd);
        return;
    }

    buffer[received] = '\0';
    const std::string request(buffer);
    const bool isGetMedia =
        request.rfind("GET /media_files", 0) == 0 ||
        request.rfind("GET /media_files/", 0) == 0;

    std::ostringstream response;
    if (isGetMedia) {
        const std::string body = currentPayload();
        response << "HTTP/1.1 200 OK\r\n"
                 << "Content-Type: application/json\r\n"
                 << "Content-Length: " << body.size() << "\r\n"
                 << "Connection: close\r\n"
                 << "\r\n"
                 << body;
    } else {
        const std::string body = "Not Found";
        response << "HTTP/1.1 404 Not Found\r\n"
                 << "Content-Type: text/plain\r\n"
                 << "Content-Length: " << body.size() << "\r\n"
                 << "Connection: close\r\n"
                 << "\r\n"
                 << body;
    }

    const std::string responseText = response.str();
    ::send(clientFd, responseText.data(), responseText.size(), 0);
    ::close(clientFd);
}
