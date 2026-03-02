#pragma once

#include "server/HttpRequest.hpp"
#include "server/HttpResponse.hpp"

#include <filesystem>
#include <functional>
#include <shared_mutex>
#include <string>
#include <unordered_map>

namespace server {

class Router {
public:
    using RouteHandler = std::function<HTTPResponse(const HTTPRequest&)>;

    void addRoute(const std::string& method, const std::string& path, RouteHandler handler);
    void setStaticDirectory(std::filesystem::path directory);
    [[nodiscard]] HTTPResponse route(const HTTPRequest& request) const;

private:
    [[nodiscard]] std::string MakeRouteKey(const std::string& method, const std::string& path) const;
    [[nodiscard]] HTTPResponse TryServeStaticFile(const HTTPRequest& request) const;
    [[nodiscard]] HTTPResponse BuildFileResponse(const std::filesystem::path& filePath) const;
    [[nodiscard]] std::filesystem::path ResolveFilePath(const std::string& urlPath) const;
    [[nodiscard]] std::string StripQueryAndFragment(const std::string& urlPath) const;
    [[nodiscard]] std::string DetectMimeType(const std::filesystem::path& filePath) const;
    [[nodiscard]] HTTPResponse NotFoundResponse() const;

    mutable std::shared_mutex mutex_;
    std::unordered_map<std::string, RouteHandler> routes_;
    std::filesystem::path staticDirectory_;
    bool staticServingEnabled_{false};
};

} // namespace server
