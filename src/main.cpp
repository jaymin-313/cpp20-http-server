#include "server/TcpServer.hpp"

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <exception>
#include <thread>

namespace {

volatile std::sig_atomic_t gShutdownRequested = 0;

void HandleSignal(int signal) {
    if (signal == SIGINT) {
        gShutdownRequested = 1;
    }
}

} // namespace

int main() {
    constexpr std::uint16_t kPort = 8080;
    constexpr std::size_t kThreads = 4;

    std::signal(SIGINT, HandleSignal);

    server::TcpServer server(kPort, 128, kThreads);
    std::atomic<bool> serveExited{false};
    std::exception_ptr serveError;

    std::thread serveThread([&server, &serveExited, &serveError] {
        try {
            server.Serve();
        } catch (...) {
            serveError = std::current_exception();
        }
        serveExited.store(true);
    });

    while (gShutdownRequested == 0 && !serveExited.load()) {
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }

    server.Stop();
    if (serveThread.joinable()) {
        serveThread.join();
    }
    if (serveError) {
        std::rethrow_exception(serveError);
    }

    return 0;
}
