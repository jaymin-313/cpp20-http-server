#pragma once

#include "server/Socket.hpp"
#include "server/ThreadPool.hpp"

#include <atomic>
#include <cstdint>
#include <memory>

namespace server {

class HttpSession;

class Server {
public:
    Server(std::uint16_t port, std::size_t threadCount);
    ~Server();

    Server(const Server&) = delete;
    Server& operator=(const Server&) = delete;

    void Start();
    void Stop();

private:
    void AcceptLoop();

    std::uint16_t port_;
    std::atomic<bool> running_{false};
    Socket listener_;
    ThreadPool workers_;
};

} // namespace server
