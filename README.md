# Modern C++ HTTP Server (C++20)

A beginner-friendly, class-based HTTP server project written in modern C++20.

This project demonstrates:
- socket programming
- multi-threaded request handling with a fixed thread pool
- HTTP request parsing and response serialization
- routing and static file serving
- graceful shutdown
- unit testing with Catch2

## What This Project Solves

If you want to learn how a web server works internally (without a heavy framework), this project gives a clean, practical base:
- Accept TCP connections on a port
- Parse raw HTTP requests
- Route requests to handlers (`GET /`, `GET /health`, etc.)
- Return proper HTTP responses
- Handle multiple clients concurrently
- Keep connections alive (HTTP/1.1 keep-alive)
- Shut down safely on `Ctrl+C`

## Tech Stack

- C++20
- CMake
- Catch2 (unit tests)
- nlohmann/json (config parsing utility class)

## Project Structure

```text
.
├── CMakeLists.txt
├── include/
│   └── server/
│       ├── Config.hpp
│       ├── HttpConnection.hpp
│       ├── HttpRequest.hpp
│       ├── HttpRequestParser.hpp
│       ├── HttpResponse.hpp
│       ├── Logger.hpp
│       ├── Router.hpp
│       ├── Socket.hpp
│       ├── TcpServer.hpp
│       └── ThreadPool.hpp
├── src/
│   ├── CMakeLists.txt
│   ├── main.cpp
│   └── server/
│       ├── Config.cpp
│       ├── HttpConnection.cpp
│       ├── HttpRequestParser.cpp
│       ├── HttpResponse.cpp
│       ├── Logger.cpp
│       ├── Router.cpp
│       ├── Socket.cpp
│       ├── TcpServer.cpp
│       └── ThreadPool.cpp
└── tests/
    ├── CMakeLists.txt
    └── unit_tests.cpp
```

## Key Components (Simple Explanation)

- `TcpServer`
  - Opens a listening socket on a port
  - Accepts client connections
  - Pushes client work into `ThreadPool`
  - Owns shared `Router`
  - Handles shutdown behavior

- `ThreadPool`
  - Fixed number of worker threads
  - Task queue using `std::queue<std::function<void()>>`
  - Uses `std::mutex` + `std::condition_variable` (no busy waiting)
  - Graceful shutdown + join

- `HttpConnection`
  - Owns one client socket (RAII)
  - Reads request bytes (blocking IO)
  - Parses request using `HttpRequestParser`
  - Routes request through `Router`
  - Sends serialized response
  - Supports HTTP/1.1 keep-alive and idle timeout

- `Router`
  - Stores dynamic routes in `std::unordered_map`
  - Thread-safe route lookup (shared mutex)
  - Returns `404` if no match
  - Can serve static files from configured directory (path-safe)

- `HttpRequestParser`
  - Parses request line + headers
  - Extracts `method`, `path`, `httpVersion`, headers

- `HttpResponse`
  - Stores status code/message, headers, body
  - Auto-updates `Content-Length`
  - `serialize()` returns full HTTP response text

- `Config`
  - Loads `port` + `static_directory` from `config.json`
  - Validates values and fails fast on invalid config

## Default Routes

Currently configured in `TcpServer`:
- `GET /` -> `Hello World`
- `GET /health` -> `{"status":"ok"}`

## Prerequisites

- CMake 3.20+
- A C++20 compiler
- Ninja (optional, but recommended)

Dependencies are fetched automatically by CMake if not found:
- Catch2
- nlohmann/json

## Build and Run

### Windows (PowerShell)

```powershell
cd "d:\C++\C++ Project"
cmake -S . -B build -G Ninja -DHTTP_SERVER_BUILD_TESTS=ON
cmake --build build
```

Run the server:

```powershell
.\build\src\http_server.exe
```

Stop server:
- Press `Ctrl + C`

### Linux/macOS

```bash
cd /path/to/project
cmake -S . -B build -DHTTP_SERVER_BUILD_TESTS=ON
cmake --build build
./build/src/http_server
```

## Test the Endpoints

In another terminal:

```bash
curl http://127.0.0.1:8080/
curl http://127.0.0.1:8080/health
```

Expected:
- `/` -> `Hello World`
- `/health` -> `{"status":"ok"}`

## Run Unit Tests

```bash
ctest --test-dir build --output-on-failure
```

Current tests cover:
- HTTP request parser
- HTTP response serialization
- Router matching + 404 fallback

## Configuration (`config.json`)

Example:

```json
{
  "port": 8080,
  "static_directory": "./public"
}
```

Notes:
- `Config` class is implemented and validated.
- Current `main.cpp` uses fixed values directly.
- You can wire `Config::LoadFromFile("config.json")` into `main.cpp` to drive runtime settings from file.

## Static File Serving

`Router` supports static files when you call:

```cpp
router.setStaticDirectory("public");
```

Features:
- URL path -> filesystem path mapping
- directory traversal protection (prevents `../` escapes)
- basic MIME detection
- returns `404` when file not found

## Graceful Shutdown

On `Ctrl+C`:
- server stops accepting new connections
- in-flight tasks are allowed to finish
- worker threads are joined
- sockets and resources are released by RAII wrappers

## Why This Is a Good Intermediate C++ Project

This project gives practical exposure to:
- modern C++ class design
- RAII resource management
- concurrent programming primitives
- network programming
- error handling strategy
- unit testing + CMake integration

## Suggested Next Improvements

If you want to push this toward advanced level:
- integrate `Config` into `main.cpp` (port/static dir/thread count)
- add request body parsing (`Content-Length`, chunked encoding)
- add structured logging in server flow
- add route parameters (`/users/:id`)
- add integration tests (real socket-level tests)
- add optional TLS support
- add benchmark and load test scripts
