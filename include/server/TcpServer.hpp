#pragma once

#include "server/ThreadPool.hpp"
#include "server/Socket.hpp"
#include "server/Router.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>

namespace server {

class TcpServer {
public:
    explicit TcpServer(std::uint16_t port, int backlog = 128, std::size_t threadCount = 4);
    ~TcpServer();

    TcpServer(const TcpServer&) = delete;
    TcpServer& operator=(const TcpServer&) = delete;
    TcpServer(TcpServer&&) = delete;
    TcpServer& operator=(TcpServer&&) = delete;

    void StartListening();
    [[nodiscard]] Socket AcceptClient() const;
    void Serve();
    void addRoute(const std::string& method, const std::string& path, Router::RouteHandler handler);
    [[nodiscard]] const Router& router() const noexcept;
    void Stop();

    [[nodiscard]] std::uint16_t Port() const noexcept;
    [[nodiscard]] SocketHandle NativeHandle() const noexcept;

private:
    std::uint16_t port_;
    int backlog_;
    Socket listenSocket_;
    std::atomic<bool> isListening_{false};
    std::atomic<bool> running_{false};
    ThreadPool workers_;
    Router router_;
};

} // namespace server
