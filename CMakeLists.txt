cmake_minimum_required(VERSION 3.20)
project(RouteCore VERSION 1.0.0 LANGUAGES CXX)

option(ROUTECORE_BUILD_TESTS "Build unit tests" OFF)

include(FetchContent)
set(CMAKE_CXX_EXTENSIONS OFF)
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
set(CLI11_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FMT_TEST OFF CACHE BOOL "" FORCE)
if(EMSCRIPTEN)
    add_compile_options(-fwasm-exceptions)
    add_link_options(-fwasm-exceptions)
endif()
FetchContent_Declare(CLI11 GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git GIT_TAG v2.4.2 GIT_SHALLOW TRUE)
FetchContent_Declare(json GIT_REPOSITORY https://github.com/nlohmann/json.git GIT_TAG v3.11.3 GIT_SHALLOW TRUE)
FetchContent_Declare(fmt GIT_REPOSITORY https://github.com/fmtlib/fmt.git GIT_TAG 11.0.2 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(CLI11 json fmt)
if(NOT EMSCRIPTEN)
    find_package(Threads REQUIRED)
    FetchContent_Declare(httplib URL https://github.com/yhirose/cpp-httplib/archive/refs/tags/v0.72.0.tar.gz)
    FetchContent_MakeAvailable(httplib)
endif()

add_library(routecore_lib
    src/graph/graph.cpp
    src/graph/scenario.cpp
    src/import/network_import.cpp
    src/routing/cost.cpp
    src/routing/nearest.cpp
    src/routing/router.cpp
    src/algorithms/search.cpp
    src/algorithms/yen.cpp
    src/export/route_export.cpp
    src/presentation/output.cpp
    src/api/network_view.cpp
    src/api/requests.cpp
    src/api/route_view.cpp
    src/api/routing_service.cpp
)
target_compile_features(routecore_lib PUBLIC cxx_std_20)
target_include_directories(routecore_lib PUBLIC include)
target_link_libraries(routecore_lib PUBLIC nlohmann_json::nlohmann_json fmt::fmt)
set(routecore_targets routecore_lib)

if(EMSCRIPTEN)
    add_executable(routecore_wasm src/wasm/bindings.cpp)
    target_link_libraries(routecore_wasm PRIVATE routecore_lib)
    target_link_options(routecore_wasm PRIVATE
        -lembind
        -sMODULARIZE=1
        -sEXPORT_ES6=1
        -sENVIRONMENT=web,worker
        -sALLOW_MEMORY_GROWTH=1
        -sFILESYSTEM=0
    )
    set_target_properties(routecore_wasm PROPERTIES OUTPUT_NAME routecore)
    list(APPEND routecore_targets routecore_wasm)
else()
    add_executable(routecore
        src/main.cpp
        src/application/application.cpp
        src/server/http_server.cpp
        src/server/serve_command.cpp
    )
    target_link_libraries(routecore PRIVATE routecore_lib CLI11::CLI11 httplib::httplib Threads::Threads)
    list(APPEND routecore_targets routecore)
    install(TARGETS routecore RUNTIME DESTINATION bin)
endif()

if(ROUTECORE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

foreach(target ${routecore_targets})
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endforeach()
