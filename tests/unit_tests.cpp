#include "server/HttpRequestParser.hpp"
#include "server/HttpResponse.hpp"
#include "server/Router.hpp"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("HTTPRequestParser parses request line and headers", "[http][parser]") {
    server::HttpRequestParser parser;

    const std::string rawRequest =
        "GET /health HTTP/1.1\r\n"
        "Host: localhost:8080\r\n"
        "Connection: keep-alive\r\n"
        "\r\n";

    const server::HttpRequest request = parser.Parse(rawRequest);

    REQUIRE(request.method == "GET");
    REQUIRE(request.path == "/health");
    REQUIRE(request.httpVersion == "HTTP/1.1");
    REQUIRE(request.headers.at("Host") == "localhost:8080");
    REQUIRE(request.headers.at("Connection") == "keep-alive");
}

TEST_CASE("HTTPResponse serialize includes status line headers and body", "[http][response]") {
    server::HttpResponse response;
    response.setStatus(201, "Created");
    response.setHeader("Content-Type", "application/json; charset=utf-8");
    response.setBody("{\"ok\":true}");

    const std::string serialized = response.serialize();

    REQUIRE(serialized.find("HTTP/1.1 201 Created\r\n") == 0);
    REQUIRE(serialized.find("Content-Type: application/json; charset=utf-8\r\n") != std::string::npos);
    REQUIRE(serialized.find("Content-Length: 11\r\n") != std::string::npos);
    REQUIRE(serialized.ends_with("\r\n\r\n{\"ok\":true}"));
}

TEST_CASE("Router matches method and path and returns 404 when missing", "[http][router]") {
    server::Router router;

    router.addRoute("GET", "/hello", [](const server::HTTPRequest&) {
        server::HTTPResponse response;
        response.setStatus(200, "OK");
        response.setHeader("Content-Type", "text/plain; charset=utf-8");
        response.setBody("hello");
        return response;
    });

    server::HTTPRequest matchRequest;
    matchRequest.method = "GET";
    matchRequest.path = "/hello";
    matchRequest.httpVersion = "HTTP/1.1";

    const server::HTTPResponse matched = router.route(matchRequest);
    REQUIRE(matched.statusCode() == 200);
    REQUIRE(matched.body() == "hello");

    server::HTTPRequest missRequest;
    missRequest.method = "GET";
    missRequest.path = "/missing";
    missRequest.httpVersion = "HTTP/1.1";

    const server::HTTPResponse missing = router.route(missRequest);
    REQUIRE(missing.statusCode() == 404);
    REQUIRE(missing.statusMessage() == "Not Found");
}
