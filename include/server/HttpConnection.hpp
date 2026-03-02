#pragma once

#include "server/HttpRequest.hpp"
#include "server/HttpRequestParser.hpp"
#include "server/HttpResponse.hpp"
#include "server/Router.hpp"
#include "server/Socket.hpp"

#include <chrono>
#include <string>

namespace server {

class HttpConnection {
public:
    explicit HttpConnection(
        Socket clientSocket,
        const Router& router,
        std::chrono::milliseconds idleTimeout = std::chrono::seconds(30)
    );
    ~HttpConnection() = default;

    HttpConnection(const HttpConnection&) = delete;
    HttpConnection& operator=(const HttpConnection&) = delete;
    HttpConnection(HttpConnection&&) noexcept = delete;
    HttpConnection& operator=(HttpConnection&&) noexcept = delete;

    void Handle();
    void Close() noexcept;

private:
    [[nodiscard]] std::string ReadRawRequest();
    void SendResponse(const HttpResponse& response);
    void SendAll(const std::string& data);
    [[nodiscard]] bool ShouldKeepAlive(const HttpRequest& request) const;
    [[nodiscard]] std::string GetHeaderValueCaseInsensitive(const HttpRequest& request, const std::string& key) const;
    void ConfigureReceiveTimeout();
    [[nodiscard]] HttpResponse BuildErrorResponse(int statusCode, std::string statusMessage, std::string body) const;

    Socket clientSocket_;
    HttpRequestParser parser_;
    const Router& router_;
    std::chrono::milliseconds idleTimeout_;
    std::string readBuffer_;
};

} // namespace server
