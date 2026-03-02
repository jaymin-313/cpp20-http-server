#pragma once

#include <map>
#include <string>

namespace server {

class HttpRequest {
public:
    std::string method;
    std::string path;
    std::string httpVersion;
    std::map<std::string, std::string> headers;
    std::string body;
};

using HTTPRequest = HttpRequest;

} // namespace server
