#pragma once

#include "server/Socket.hpp"

namespace server {

class HttpSession {
public:
    explicit HttpSession(Socket clientSocket);
    void Handle();

private:
    Socket clientSocket_;
};

} // namespace server
