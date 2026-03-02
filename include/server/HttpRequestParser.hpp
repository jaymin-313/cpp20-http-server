#pragma once

#include "server/HttpRequest.hpp"

#include <string_view>

namespace server {

class HttpRequestParser {
public:
    [[nodiscard]] HttpRequest Parse(std::string_view rawRequest) const;
};

using HTTPRequestParser = HttpRequestParser;

} // namespace server
