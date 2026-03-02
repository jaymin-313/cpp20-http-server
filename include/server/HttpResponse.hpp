#pragma once

#include <map>
#include <string>

namespace server {

class HttpResponse {
public:
    HttpResponse() = default;
    ~HttpResponse() = default;

    HttpResponse(const HttpResponse&) = default;
    HttpResponse& operator=(const HttpResponse&) = default;
    HttpResponse(HttpResponse&&) noexcept = default;
    HttpResponse& operator=(HttpResponse&&) noexcept = default;

    void setStatus(int statusCode, std::string statusMessage);
    void setHeader(std::string key, std::string value);
    void setBody(std::string body);

    [[nodiscard]] int statusCode() const noexcept;
    [[nodiscard]] const std::string& statusMessage() const noexcept;
    [[nodiscard]] const std::map<std::string, std::string>& headers() const noexcept;
    [[nodiscard]] const std::string& body() const noexcept;

    [[nodiscard]] std::string serialize() const;

private:
    void updateContentLength();

    int statusCode_{200};
    std::string statusMessage_{"OK"};
    std::map<std::string, std::string> headers_;
    std::string body_;
};

using HTTPResponse = HttpResponse;

} // namespace server
