include(FetchContent)

add_library(http_server_core
    server/Config.cpp
    server/Server.cpp
    server/TcpServer.cpp
    server/ThreadPool.cpp
    server/Socket.cpp
    server/HttpSession.cpp
    server/HttpConnection.cpp
    server/HttpRequest.cpp
    server/HttpRequestParser.cpp
    server/HttpResponse.cpp
    server/Logger.cpp
    server/Router.cpp
)

target_include_directories(http_server_core
    PUBLIC
        ${PROJECT_SOURCE_DIR}/include
)

target_compile_features(http_server_core PUBLIC cxx_std_20)

find_package(Threads REQUIRED)

find_package(nlohmann_json CONFIG QUIET)
if(NOT nlohmann_json_FOUND)
    FetchContent_Declare(
        nlohmann_json
        URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

target_link_libraries(http_server_core PUBLIC Threads::Threads nlohmann_json::nlohmann_json)

if(WIN32)
    target_link_libraries(http_server_core PUBLIC ws2_32)
endif()

if(MSVC)
    target_compile_options(http_server_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(http_server_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_executable(http_server main.cpp)
target_link_libraries(http_server PRIVATE http_server_core)
