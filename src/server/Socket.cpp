#include "server/Socket.hpp"

#if defined(_WIN32)
#include <winsock2.h>
#else
#include <unistd.h>
#endif

#include <utility>

namespace server {

Socket::Socket() = default;

Socket::Socket(SocketHandle nativeHandle)
    : handle_(nativeHandle) {
}

Socket::~Socket() {
    Close();
}

Socket::Socket(Socket&& other) noexcept
    : handle_(other.handle_) {
    other.handle_ = -1;
}

Socket& Socket::operator=(Socket&& other) noexcept {
    if (this != &other) {
        Close();
        handle_ = other.handle_;
        other.handle_ = -1;
    }

    return *this;
}

bool Socket::IsValid() const noexcept {
    return handle_ >= 0;
}

SocketHandle Socket::NativeHandle() const noexcept {
    return handle_;
}

void Socket::Close() noexcept {
    if (!IsValid()) {
        return;
    }

#if defined(_WIN32)
    ::closesocket(static_cast<SOCKET>(handle_));
#else
    ::close(static_cast<int>(handle_));
#endif
    handle_ = -1;
}

SocketHandle Socket::Release() noexcept {
    const SocketHandle releasedHandle = handle_;
    handle_ = -1;
    return releasedHandle;
}

} // namespace server
