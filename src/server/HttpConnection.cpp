#include "server/HttpConnection.hpp"

#include <algorithm>
#include <cerrno>
#include <cctype>
#include <stdexcept>
#include <system_error>
#include <utility>

#if defined(_WIN32)
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#endif

namespace server {

namespace {

#if defined(_WIN32)
using SocketApiHandle = SOCKET;
#else
using SocketApiHandle = int;
#endif

constexpr std::size_t kReadChunkSize = 4096;
constexpr std::size_t kMaxHeaderBytes = 64 * 1024;

[[noreturn]] void ThrowSocketError(const char* operation) {
#if defined(_WIN32)
    throw std::system_error(WSAGetLastError(), std::system_category(), operation);
#else
    throw std::system_error(errno, std::generic_category(), operation);
#endif
}

} // namespace

HttpConnection::HttpConnection(
    Socket clientSocket,
    const Router& router,
    std::chrono::milliseconds idleTimeout
)
    : clientSocket_(std::move(clientSocket))
    , router_(router)
    , idleTimeout_(idleTimeout) {
    if (!clientSocket_.IsValid()) {
        throw std::invalid_argument("Client socket must be valid");
    }
    if (idleTimeout_ <= std::chrono::milliseconds::zero()) {
        throw std::invalid_argument("Idle timeout must be greater than 0");
    }

    ConfigureReceiveTimeout();
}

void HttpConnection::Handle() {
    bool keepAlive = true;
    while (keepAlive) {
        try {
            const std::string rawRequest = ReadRawRequest();
            const HttpRequest request = parser_.Parse(rawRequest);
            keepAlive = ShouldKeepAlive(request);

            HttpResponse response = router_.route(request);
            response.setHeader("Connection", keepAlive ? "keep-alive" : "close");
            SendResponse(response);
        } catch (const std::invalid_argument& ex) {
            HttpResponse response = BuildErrorResponse(400, "Bad Request", ex.what());
            response.setHeader("Connection", "close");
            SendResponse(response);
            break;
        } catch (const std::runtime_error&) {
            // Timeout or normal remote close: end the connection quietly.
            break;
        } catch (const std::exception& ex) {
            HttpResponse response = BuildErrorResponse(500, "Internal Server Error", ex.what());
            response.setHeader("Connection", "close");
            SendResponse(response);
            break;
        } catch (...) {
            break;
        }
    }

    Close();
}

void HttpConnection::Close() noexcept {
    if (!clientSocket_.IsValid()) {
        return;
    }

#if defined(_WIN32)
    ::shutdown(static_cast<SOCKET>(clientSocket_.NativeHandle()), SD_BOTH);
#else
    ::shutdown(static_cast<int>(clientSocket_.NativeHandle()), SHUT_RDWR);
#endif
    clientSocket_.Close();
}

std::string HttpConnection::ReadRawRequest() {
    auto headerEnd = readBuffer_.find("\r\n\r\n");
    while (headerEnd == std::string::npos) {
        if (readBuffer_.size() > kMaxHeaderBytes) {
            throw std::runtime_error("HTTP request headers exceed maximum allowed size");
        }

        char buffer[kReadChunkSize];
        const int received = ::recv(
            static_cast<SocketApiHandle>(clientSocket_.NativeHandle()),
            buffer,
            static_cast<int>(sizeof(buffer)),
            0
        );
        if (received == 0) {
            throw std::runtime_error("Client closed connection");
        }
        if (received < 0) {
#if defined(_WIN32)
            const int socketError = WSAGetLastError();
            if (socketError == WSAETIMEDOUT) {
                throw std::runtime_error("Connection idle timeout reached");
            }
#else
            if (errno == EAGAIN || errno == EWOULDBLOCK || errno == ETIMEDOUT) {
                throw std::runtime_error("Connection idle timeout reached");
            }
#endif
            ThrowSocketError("recv");
        }

        readBuffer_.append(buffer, static_cast<std::size_t>(received));
        headerEnd = readBuffer_.find("\r\n\r\n");
    }

    const std::size_t requestEnd = headerEnd + 4;
    std::string request = readBuffer_.substr(0, requestEnd);
    readBuffer_.erase(0, requestEnd);
    return request;
}

void HttpConnection::SendResponse(const HttpResponse& response) {
    SendAll(response.serialize());
}

void HttpConnection::SendAll(const std::string& data) {
    std::size_t totalSent = 0;
    while (totalSent < data.size()) {
        const int sent = ::send(
            static_cast<SocketApiHandle>(clientSocket_.NativeHandle()),
            data.data() + totalSent,
            static_cast<int>(data.size() - totalSent),
            0
        );

        if (sent < 0) {
            ThrowSocketError("send");
        }
        if (sent == 0) {
            throw std::runtime_error("send returned 0 bytes");
        }

        totalSent += static_cast<std::size_t>(sent);
    }
}

HttpResponse HttpConnection::BuildErrorResponse(int statusCode, std::string statusMessage, std::string body) const {
    HttpResponse response;
    response.setStatus(statusCode, std::move(statusMessage));
    response.setHeader("Content-Type", "text/plain; charset=utf-8");
    response.setBody(std::move(body));
    return response;
}

bool HttpConnection::ShouldKeepAlive(const HttpRequest& request) const {
    const std::string connection = GetHeaderValueCaseInsensitive(request, "Connection");
    std::string loweredConnection = connection;
    std::transform(
        loweredConnection.begin(),
        loweredConnection.end(),
        loweredConnection.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); }
    );

    if (loweredConnection.find("close") != std::string::npos) {
        return false;
    }
    if (loweredConnection.find("keep-alive") != std::string::npos) {
        return true;
    }

    return request.httpVersion == "HTTP/1.1";
}

std::string HttpConnection::GetHeaderValueCaseInsensitive(
    const HttpRequest& request,
    const std::string& key
) const {
    for (const auto& [headerKey, headerValue] : request.headers) {
        if (headerKey.size() != key.size()) {
            continue;
        }

        const bool same = std::equal(
            headerKey.begin(),
            headerKey.end(),
            key.begin(),
            [](unsigned char a, unsigned char b) {
                return std::tolower(a) == std::tolower(b);
            }
        );
        if (same) {
            return headerValue;
        }
    }

    return "";
}

void HttpConnection::ConfigureReceiveTimeout() {
#if defined(_WIN32)
    const DWORD timeoutMs = static_cast<DWORD>(idleTimeout_.count());
    if (::setsockopt(
            static_cast<SOCKET>(clientSocket_.NativeHandle()),
            SOL_SOCKET,
            SO_RCVTIMEO,
            reinterpret_cast<const char*>(&timeoutMs),
            sizeof(timeoutMs)
        ) < 0) {
        ThrowSocketError("setsockopt(SO_RCVTIMEO)");
    }
#else
    const auto secondsPart = std::chrono::duration_cast<std::chrono::seconds>(idleTimeout_);
    const auto microsecondsPart = std::chrono::duration_cast<std::chrono::microseconds>(idleTimeout_ - secondsPart);

    timeval timeout {};
    timeout.tv_sec = static_cast<decltype(timeout.tv_sec)>(secondsPart.count());
    timeout.tv_usec = static_cast<decltype(timeout.tv_usec)>(microsecondsPart.count());

    if (::setsockopt(
            clientSocket_.NativeHandle(),
            SOL_SOCKET,
            SO_RCVTIMEO,
            &timeout,
            sizeof(timeout)
        ) < 0) {
        ThrowSocketError("setsockopt(SO_RCVTIMEO)");
    }
#endif
}

} // namespace server
