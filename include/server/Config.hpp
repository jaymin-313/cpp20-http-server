#pragma once

#include <cstdint>
#include <filesystem>

namespace server {

class Config {
public:
    static Config LoadFromFile(const std::filesystem::path& configPath);

    [[nodiscard]] std::uint16_t Port() const noexcept;
    [[nodiscard]] const std::filesystem::path& StaticDirectory() const noexcept;

private:
    Config(std::uint16_t port, std::filesystem::path staticDirectory);

    std::uint16_t port_;
    std::filesystem::path staticDirectory_;
};

} // namespace server
