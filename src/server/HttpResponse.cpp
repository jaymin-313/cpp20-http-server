#include "server/HttpResponse.hpp"

#include <sstream>
#include <utility>

namespace server {

void HttpResponse::setStatus(int statusCode, std::string statusMessage) {
    statusCode_ = statusCode;
    statusMessage_ = std::move(statusMessage);
}

void HttpResponse::setHeader(std::string key, std::string value) {
    headers_[std::move(key)] = std::move(value);
}

void HttpResponse::setBody(std::string body) {
    body_ = std::move(body);
    updateContentLength();
}

int HttpResponse::statusCode() const noexcept {
    return statusCode_;
}

const std::string& HttpResponse::statusMessage() const noexcept {
    return statusMessage_;
}

const std::map<std::string, std::string>& HttpResponse::headers() const noexcept {
    return headers_;
}

const std::string& HttpResponse::body() const noexcept {
    return body_;
}

std::string HttpResponse::serialize() const {
    HttpResponse copy = *this;
    copy.updateContentLength();

    std::ostringstream response;
    response << "HTTP/1.1 " << copy.statusCode_ << ' ' << copy.statusMessage_ << "\r\n";

    for (const auto& [key, value] : copy.headers_) {
        response << key << ": " << value << "\r\n";
    }

    response << "\r\n" << copy.body_;
    return response.str();
}

void HttpResponse::updateContentLength() {
    headers_["Content-Length"] = std::to_string(body_.size());
}

} // namespace server
