#pragma once

#include <cstdint>

namespace server {

using SocketHandle = std::intptr_t;

class Socket {
public:
    Socket();
    explicit Socket(SocketHandle nativeHandle);
    ~Socket();

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    Socket(Socket&& other) noexcept;
    Socket& operator=(Socket&& other) noexcept;

    [[nodiscard]] bool IsValid() const noexcept;
    [[nodiscard]] SocketHandle NativeHandle() const noexcept;

    void Close() noexcept;
    [[nodiscard]] SocketHandle Release() noexcept;

private:
    SocketHandle handle_{-1};
};

} // namespace server
