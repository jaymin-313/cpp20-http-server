#include "server/Logger.hpp"

#include <iostream>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace server {

namespace {

std::tm ToLocalTime(std::time_t timeValue) {
    std::tm localTime {};
#if defined(_WIN32)
    if (localtime_s(&localTime, &timeValue) != 0) {
        throw std::runtime_error("Failed to convert timestamp to local time");
    }
#else
    if (localtime_r(&timeValue, &localTime) == nullptr) {
        throw std::runtime_error("Failed to convert timestamp to local time");
    }
#endif
    return localTime;
}

} // namespace

Logger::Logger()
    : output_(std::cout) {
}

Logger::Logger(std::ostream& output)
    : output_(output) {
}

void Logger::Log(Level level, std::string_view message) {
    const auto now = std::chrono::system_clock::now();
    const std::string timestamp = FormatTimestamp(now);

    std::lock_guard<std::mutex> lock(mutex_);
    output_ << '[' << timestamp << "] [" << ToString(level) << "] " << message << '\n';
    output_.flush();
}

void Logger::Info(std::string_view message) {
    Log(Level::INFO, message);
}

void Logger::Warn(std::string_view message) {
    Log(Level::WARN, message);
}

void Logger::Error(std::string_view message) {
    Log(Level::ERROR, message);
}

std::string Logger::FormatTimestamp(std::chrono::system_clock::time_point timePoint) const {
    const std::time_t timeValue = std::chrono::system_clock::to_time_t(timePoint);
    const std::tm localTime = ToLocalTime(timeValue);
    const auto milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(
        timePoint.time_since_epoch()
    ) % 1000;

    std::ostringstream stream;
    stream << std::put_time(&localTime, "%Y-%m-%d %H:%M:%S")
           << '.'
           << std::setw(3)
           << std::setfill('0')
           << milliseconds.count();
    return stream.str();
}

const char* Logger::ToString(Level level) const noexcept {
    switch (level) {
        case Level::INFO:
            return "INFO";
        case Level::WARN:
            return "WARN";
        case Level::ERROR:
            return "ERROR";
    }
    return "UNKNOWN";
}

} // namespace server
