#include "server/HttpSession.hpp"

#include <utility>

namespace server {

HttpSession::HttpSession(Socket clientSocket)
    : clientSocket_(std::move(clientSocket)) {
}

void HttpSession::Handle() {
    // TODO: read request, route, and write response.
}

} // namespace server
