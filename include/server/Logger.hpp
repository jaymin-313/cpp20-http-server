#pragma once

#include <chrono>
#include <mutex>
#include <ostream>
#include <string>
#include <string_view>

namespace server {

class Logger {
public:
    enum class Level {
        INFO,
        WARN,
        ERROR
    };

    Logger();
    explicit Logger(std::ostream& output);
    ~Logger() = default;

    Logger(const Logger&) = delete;
    Logger& operator=(const Logger&) = delete;
    Logger(Logger&&) = delete;
    Logger& operator=(Logger&&) = delete;

    void Log(Level level, std::string_view message);
    void Info(std::string_view message);
    void Warn(std::string_view message);
    void Error(std::string_view message);

private:
    [[nodiscard]] std::string FormatTimestamp(std::chrono::system_clock::time_point timePoint) const;
    [[nodiscard]] const char* ToString(Level level) const noexcept;

    std::ostream& output_;
    mutable std::mutex mutex_;
};

} // namespace server
