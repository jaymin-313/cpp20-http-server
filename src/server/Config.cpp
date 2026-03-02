#include "server/Config.hpp"

#include <fstream>
#include <stdexcept>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>

namespace server {

namespace {

std::uint16_t ValidatePort(const nlohmann::json& json) {
    if (!json.contains("port")) {
        throw std::invalid_argument("Missing required config field: port");
    }
    if (!json["port"].is_number_integer()) {
        throw std::invalid_argument("Config field 'port' must be an integer");
    }

    const int port = json["port"].get<int>();
    if (port <= 0 || port > 65535) {
        throw std::invalid_argument("Config field 'port' must be in range 1..65535");
    }

    return static_cast<std::uint16_t>(port);
}

std::filesystem::path ValidateStaticDirectory(
    const nlohmann::json& json,
    const std::filesystem::path& configPath
) {
    if (!json.contains("static_directory")) {
        throw std::invalid_argument("Missing required config field: static_directory");
    }
    if (!json["static_directory"].is_string()) {
        throw std::invalid_argument("Config field 'static_directory' must be a string");
    }

    const std::string directoryString = json["static_directory"].get<std::string>();
    if (directoryString.empty()) {
        throw std::invalid_argument("Config field 'static_directory' must not be empty");
    }

    std::filesystem::path directoryPath(directoryString);
    if (directoryPath.is_relative()) {
        directoryPath = configPath.parent_path() / directoryPath;
    }

    std::error_code ec;
    const std::filesystem::path canonicalDirectory = std::filesystem::weakly_canonical(directoryPath, ec);
    if (ec) {
        throw std::invalid_argument("Failed to resolve static_directory path");
    }
    if (!std::filesystem::exists(canonicalDirectory) || !std::filesystem::is_directory(canonicalDirectory)) {
        throw std::invalid_argument("Configured static_directory does not exist or is not a directory");
    }

    return canonicalDirectory;
}

} // namespace

Config Config::LoadFromFile(const std::filesystem::path& configPath) {
    if (configPath.empty()) {
        throw std::invalid_argument("Config path must not be empty");
    }

    std::ifstream input(configPath);
    if (!input) {
        throw std::runtime_error("Failed to open config file: " + configPath.string());
    }

    nlohmann::json json;
    try {
        input >> json;
    } catch (const nlohmann::json::exception& ex) {
        throw std::invalid_argument(std::string("Invalid JSON in config file: ") + ex.what());
    }

    const std::uint16_t port = ValidatePort(json);
    const std::filesystem::path staticDirectory = ValidateStaticDirectory(json, configPath);
    return Config(port, staticDirectory);
}

Config::Config(std::uint16_t port, std::filesystem::path staticDirectory)
    : port_(port)
    , staticDirectory_(std::move(staticDirectory)) {
}

std::uint16_t Config::Port() const noexcept {
    return port_;
}

const std::filesystem::path& Config::StaticDirectory() const noexcept {
    return staticDirectory_;
}

} // namespace server
