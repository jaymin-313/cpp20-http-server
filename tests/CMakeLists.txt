include(FetchContent)

find_package(Catch2 3 CONFIG QUIET)
if(NOT Catch2_FOUND)
    FetchContent_Declare(
        Catch2
        URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.6.0.tar.gz
    )
    FetchContent_MakeAvailable(Catch2)
endif()

add_executable(http_server_tests
    unit_tests.cpp
)

target_link_libraries(http_server_tests
    PRIVATE
        http_server_core
        Catch2::Catch2WithMain
)

include(Catch)
catch_discover_tests(http_server_tests)
