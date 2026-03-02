#include "server/Server.hpp"
#include "server/HttpSession.hpp"

#include <stdexcept>
#include <utility>

namespace server {

Server::Server(std::uint16_t port, std::size_t threadCount)
    : port_(port)
    , workers_(threadCount) {
    if (port_ == 0) {
        throw std::invalid_argument("Port must be greater than 0");
    }
}

Server::~Server() {
    Stop();
}

void Server::Start() {
    if (running_.exchange(true)) {
        return;
    }

    AcceptLoop();
}

void Server::Stop() {
    if (!running_.exchange(false)) {
        return;
    }

    listener_.Close();
}

void Server::AcceptLoop() {
    while (running_) {
        // TODO: accept incoming connections and create a Socket client.
        // Example skeleton:
        // Socket client(/*accepted fd*/);
        // workers_.Enqueue([session = HttpSession(std::move(client))]() mutable {
        //     session.Handle();
        // });
        break;
    }
}

} // namespace server
