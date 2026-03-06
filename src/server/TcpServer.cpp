#include "server/TcpServer.hpp"
#include "server/HttpConnection.hpp"

#include <exception>
#include <cstddef>
#include <stdexcept>
#include <system_error>
#include <utility>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <cerrno>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

namespace server {

namespace {

#if defined(_WIN32)
using SocketApiHandle = SOCKET;
#else
using SocketApiHandle = int;
#endif

[[noreturn]] void ThrowSocketError(const char* operation) {
#if defined(_WIN32)
    throw std::system_error(WSAGetLastError(), std::system_category(), operation);
#else
    throw std::system_error(errno, std::generic_category(), operation);
#endif
}

#if defined(_WIN32)
void EnsureWinsockInitialized() {
    static const bool initialized = []() {
        WSADATA data {};
        const int result = WSAStartup(MAKEWORD(2, 2), &data);
        if (result != 0) {
            throw std::system_error(result, std::system_category(), "WSAStartup");
        }
        return true;
    }();
    (void)initialized;
}
#endif

} // namespace

TcpServer::TcpServer(std::uint16_t port, int backlog, std::size_t threadCount)
    : port_(port)
    , backlog_(backlog)
    , workers_(threadCount) {
    if (port_ == 0) {
        throw std::invalid_argument("Port must be greater than 0");
    }
    if (backlog_ <= 0) {
        throw std::invalid_argument("Backlog must be greater than 0");
    }

    router_.setStaticDirectory("public");

    addRoute("GET", "/", [](const HTTPRequest&) {
        HTTPResponse response;
        response.setStatus(200, "OK");
        response.setHeader("Content-Type", "text/plain; charset=utf-8");
        response.setBody("Hello World");
        return response;
    });

    addRoute("GET", "/health", [](const HTTPRequest&) {
        HTTPResponse response;
        response.setStatus(200, "OK");
        response.setHeader("Content-Type", "application/json; charset=utf-8");
        response.setBody("{\"status\":\"ok\"}");
        return response;
    });
}

TcpServer::~TcpServer() {
    Stop();
}

void TcpServer::StartListening() {
    if (isListening_.load()) {
        return;
    }

#if defined(_WIN32)
    EnsureWinsockInitialized();
    const SocketApiHandle fd = ::socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (fd == INVALID_SOCKET) {
#else
    const SocketApiHandle fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
#endif
        ThrowSocketError("socket");
    }
    listenSocket_ = Socket(static_cast<SocketHandle>(fd));

    int reuse = 1;
#if defined(_WIN32)
    if (::setsockopt(
            static_cast<SOCKET>(listenSocket_.NativeHandle()),
            SOL_SOCKET,
            SO_REUSEADDR,
            reinterpret_cast<const char*>(&reuse),
            sizeof(reuse)
        ) < 0) {
#else
    if (::setsockopt(
            static_cast<int>(listenSocket_.NativeHandle()),
            SOL_SOCKET,
            SO_REUSEADDR,
            &reuse,
            sizeof(reuse)
        ) < 0) {
#endif
        ThrowSocketError("setsockopt(SO_REUSEADDR)");
    }

    sockaddr_in addr {};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port_);

    if (::bind(
            static_cast<SocketApiHandle>(listenSocket_.NativeHandle()),
            reinterpret_cast<sockaddr*>(&addr),
            sizeof(addr)
        ) < 0) {
        ThrowSocketError("bind");
    }

    if (::listen(static_cast<SocketApiHandle>(listenSocket_.NativeHandle()), backlog_) < 0) {
        ThrowSocketError("listen");
    }

    isListening_.store(true);
}

Socket TcpServer::AcceptClient() const {
    if (!isListening_.load()) {
        throw std::logic_error("Server is not listening");
    }

    sockaddr_in clientAddr {};
    socklen_t clientLen = sizeof(clientAddr);
    const SocketApiHandle clientFd = ::accept(
        static_cast<SocketApiHandle>(listenSocket_.NativeHandle()),
        reinterpret_cast<sockaddr*>(&clientAddr),
        &clientLen
    );

#if defined(_WIN32)
    if (clientFd == INVALID_SOCKET) {
#else
    if (clientFd < 0) {
#endif
        ThrowSocketError("accept");
    }

    return Socket(static_cast<SocketHandle>(clientFd));
}

void TcpServer::Serve() {
    StartListening();
    running_.store(true);

    try {
        while (running_.load()) {
            try {
                Socket client = AcceptClient();
                const SocketHandle clientHandle = client.Release();

                workers_.Enqueue([this, clientHandle]() mutable {
                    try {
                        Socket clientSocket(clientHandle);
                        HttpConnection connection(std::move(clientSocket), router_);
                        connection.Handle();
                    } catch (...) {
                        // Prevent exceptions escaping task execution context.
                    }
                });
            } catch (const std::runtime_error&) {
                if (!running_.load()) {
                    break;
                }
                throw;
            } catch (const std::exception&) {
                if (!running_.load()) {
                    break;
                }
                throw;
            } catch (...) {
                if (!running_.load()) {
                    break;
                }
                throw;
            }
        }
    } catch (...) {
        Stop();
        workers_.Join();
        throw;
    }

    workers_.Shutdown();
    workers_.Join();
}

void TcpServer::addRoute(const std::string& method, const std::string& path, Router::RouteHandler handler) {
    router_.addRoute(method, path, std::move(handler));
}

const Router& TcpServer::router() const noexcept {
    return router_;
}

void TcpServer::Stop() {
    running_.store(false);
    if (isListening_.load()) {
        listenSocket_.Close();
        isListening_.store(false);
    }
    workers_.Shutdown();
}

std::uint16_t TcpServer::Port() const noexcept {
    return port_;
}

SocketHandle TcpServer::NativeHandle() const noexcept {
    return listenSocket_.NativeHandle();
}

} // namespace server
