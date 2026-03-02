#include "server/Router.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <mutex>
#include <stdexcept>
#include <system_error>
#include <utility>

namespace server {

void Router::addRoute(const std::string& method, const std::string& path, RouteHandler handler) {
    if (method.empty()) {
        throw std::invalid_argument("HTTP method must not be empty");
    }
    if (path.empty()) {
        throw std::invalid_argument("Route path must not be empty");
    }
    if (!handler) {
        throw std::invalid_argument("Route handler must be valid");
    }

    const std::string key = MakeRouteKey(method, path);
    std::unique_lock lock(mutex_);
    routes_[key] = std::move(handler);
}

void Router::setStaticDirectory(std::filesystem::path directory) {
    if (directory.empty()) {
        throw std::invalid_argument("Static directory must not be empty");
    }

    std::error_code ec;
    const std::filesystem::path canonicalDirectory = std::filesystem::weakly_canonical(directory, ec);
    if (ec) {
        throw std::invalid_argument("Failed to resolve static directory");
    }
    if (!std::filesystem::exists(canonicalDirectory) || !std::filesystem::is_directory(canonicalDirectory)) {
        throw std::invalid_argument("Static directory does not exist or is not a directory");
    }

    std::unique_lock lock(mutex_);
    staticDirectory_ = canonicalDirectory;
    staticServingEnabled_ = true;
}

HTTPResponse Router::route(const HTTPRequest& request) const {
    const std::string key = MakeRouteKey(request.method, request.path);

    RouteHandler handler;
    bool staticEnabled = false;
    {
        std::shared_lock lock(mutex_);
        const auto it = routes_.find(key);
        if (it != routes_.end()) {
            handler = it->second;
        }
        staticEnabled = staticServingEnabled_;
    }

    if (handler) {
        return handler(request);
    }

    if (staticEnabled) {
        HTTPResponse staticResponse = TryServeStaticFile(request);
        if (staticResponse.statusCode() != 404) {
            return staticResponse;
        }
    }

    return NotFoundResponse();
}

std::string Router::MakeRouteKey(const std::string& method, const std::string& path) const {
    return method + " " + path;
}

HTTPResponse Router::TryServeStaticFile(const HTTPRequest& request) const {
    if (request.method != "GET") {
        return NotFoundResponse();
    }

    std::filesystem::path filePath;
    try {
        filePath = ResolveFilePath(request.path);
    } catch (const std::invalid_argument&) {
        return NotFoundResponse();
    }

    if (filePath.empty() || !std::filesystem::exists(filePath) || !std::filesystem::is_regular_file(filePath)) {
        return NotFoundResponse();
    }

    return BuildFileResponse(filePath);
}

HTTPResponse Router::BuildFileResponse(const std::filesystem::path& filePath) const {
    std::ifstream input(filePath, std::ios::binary);
    if (!input) {
        return NotFoundResponse();
    }

    std::error_code ec;
    const auto fileSize = std::filesystem::file_size(filePath, ec);
    std::string body;
    if (!ec) {
        body.reserve(static_cast<std::size_t>(fileSize));
    }

    body.assign(
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()
    );

    if (!input.good() && !input.eof()) {
        return NotFoundResponse();
    }

    HTTPResponse response;
    response.setStatus(200, "OK");
    response.setHeader("Content-Type", DetectMimeType(filePath));
    response.setBody(std::move(body));
    return response;
}

std::filesystem::path Router::ResolveFilePath(const std::string& urlPath) const {
    const std::string cleanPath = StripQueryAndFragment(urlPath);
    if (cleanPath.empty() || cleanPath.front() != '/') {
        throw std::invalid_argument("Invalid URL path");
    }

    std::filesystem::path staticDirectory;
    {
        std::shared_lock lock(mutex_);
        if (!staticServingEnabled_) {
            return {};
        }
        staticDirectory = staticDirectory_;
    }

    std::string relativePath = cleanPath.substr(1);
    if (relativePath.empty()) {
        relativePath = "index.html";
    }

    std::filesystem::path requestedPath(relativePath);

    std::error_code ec;
    const std::filesystem::path canonicalRoot = std::filesystem::weakly_canonical(staticDirectory, ec);
    if (ec) {
        throw std::invalid_argument("Failed to resolve static root");
    }

    const std::filesystem::path candidatePath = std::filesystem::weakly_canonical(canonicalRoot / requestedPath, ec);
    if (ec) {
        throw std::invalid_argument("Failed to resolve requested static file");
    }

    const auto rootEnd = canonicalRoot.end();
    const auto mismatch = std::mismatch(canonicalRoot.begin(), rootEnd, candidatePath.begin(), candidatePath.end());
    if (mismatch.first != rootEnd) {
        throw std::invalid_argument("Directory traversal detected");
    }

    return candidatePath;
}

std::string Router::StripQueryAndFragment(const std::string& urlPath) const {
    const std::size_t queryPos = urlPath.find('?');
    const std::size_t fragmentPos = urlPath.find('#');
    const std::size_t endPos = std::min(
        queryPos == std::string::npos ? urlPath.size() : queryPos,
        fragmentPos == std::string::npos ? urlPath.size() : fragmentPos
    );
    return urlPath.substr(0, endPos);
}

std::string Router::DetectMimeType(const std::filesystem::path& filePath) const {
    const std::string ext = filePath.extension().string();

    if (ext == ".html" || ext == ".htm") {
        return "text/html; charset=utf-8";
    }
    if (ext == ".css") {
        return "text/css; charset=utf-8";
    }
    if (ext == ".js") {
        return "application/javascript; charset=utf-8";
    }
    if (ext == ".json") {
        return "application/json; charset=utf-8";
    }
    if (ext == ".txt") {
        return "text/plain; charset=utf-8";
    }
    if (ext == ".png") {
        return "image/png";
    }
    if (ext == ".jpg" || ext == ".jpeg") {
        return "image/jpeg";
    }
    if (ext == ".gif") {
        return "image/gif";
    }
    if (ext == ".svg") {
        return "image/svg+xml";
    }

    return "application/octet-stream";
}

HTTPResponse Router::NotFoundResponse() const {
    HTTPResponse response;
    response.setStatus(404, "Not Found");
    response.setHeader("Content-Type", "text/plain; charset=utf-8");
    response.setBody("404 Not Found");
    return response;
}

} // namespace server
