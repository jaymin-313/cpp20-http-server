#include "server/HttpRequestParser.hpp"

#include <stdexcept>
#include <string>

namespace server {

namespace {

std::string Trim(std::string_view value) {
    std::size_t begin = 0;
    while (begin < value.size() && (value[begin] == ' ' || value[begin] == '\t')) {
        ++begin;
    }

    std::size_t end = value.size();
    while (end > begin && (value[end - 1] == ' ' || value[end - 1] == '\t')) {
        --end;
    }

    return std::string(value.substr(begin, end - begin));
}

} // namespace

HttpRequest HttpRequestParser::Parse(std::string_view rawRequest) const {
    HttpRequest request;

    const std::size_t requestLineEnd = rawRequest.find("\r\n");
    if (requestLineEnd == std::string_view::npos) {
        throw std::invalid_argument("Malformed HTTP request: missing request line");
    }

    const std::string_view requestLine = rawRequest.substr(0, requestLineEnd);
    const std::size_t firstSpace = requestLine.find(' ');
    const std::size_t secondSpace = firstSpace == std::string_view::npos
        ? std::string_view::npos
        : requestLine.find(' ', firstSpace + 1);

    if (firstSpace == std::string_view::npos || secondSpace == std::string_view::npos) {
        throw std::invalid_argument("Malformed HTTP request line");
    }

    request.method = std::string(requestLine.substr(0, firstSpace));
    request.path = std::string(requestLine.substr(firstSpace + 1, secondSpace - firstSpace - 1));
    request.httpVersion = std::string(requestLine.substr(secondSpace + 1));

    std::size_t cursor = requestLineEnd + 2;
    while (cursor < rawRequest.size()) {
        const std::size_t lineEnd = rawRequest.find("\r\n", cursor);
        if (lineEnd == std::string_view::npos) {
            throw std::invalid_argument("Malformed HTTP headers: missing CRLF");
        }

        if (lineEnd == cursor) {
            break;
        }

        const std::string_view headerLine = rawRequest.substr(cursor, lineEnd - cursor);
        const std::size_t colonPos = headerLine.find(':');
        if (colonPos == std::string_view::npos || colonPos == 0) {
            throw std::invalid_argument("Malformed HTTP header line");
        }

        const std::string key = std::string(headerLine.substr(0, colonPos));
        const std::string value = Trim(headerLine.substr(colonPos + 1));
        request.headers[key] = value;
        cursor = lineEnd + 2;
    }

    return request;
}

} // namespace server
