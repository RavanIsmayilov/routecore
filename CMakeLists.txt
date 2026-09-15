cmake_minimum_required(VERSION 3.20)
project(RouteCore VERSION 1.0.0 LANGUAGES CXX)

include(FetchContent)
set(CMAKE_CXX_EXTENSIONS OFF)
set(JSON_BuildTests OFF CACHE BOOL "" FORCE)
set(CLI11_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(FMT_TEST OFF CACHE BOOL "" FORCE)
FetchContent_Declare(CLI11 GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git GIT_TAG v2.4.2 GIT_SHALLOW TRUE)
FetchContent_Declare(json GIT_REPOSITORY https://github.com/nlohmann/json.git GIT_TAG v3.11.3 GIT_SHALLOW TRUE)
FetchContent_Declare(fmt GIT_REPOSITORY https://github.com/fmtlib/fmt.git GIT_TAG 11.0.2 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(CLI11 json fmt)

add_library(routecore_lib
    src/graph/graph.cpp
    src/graph/scenario.cpp
    src/import/network_import.cpp
    src/routing/cost.cpp
    src/routing/router.cpp
    src/algorithms/search.cpp
    src/algorithms/yen.cpp
    src/export/route_export.cpp
    src/presentation/output.cpp
    src/application/application.cpp
)
target_compile_features(routecore_lib PUBLIC cxx_std_20)
target_include_directories(routecore_lib PUBLIC include)
target_link_libraries(routecore_lib PUBLIC nlohmann_json::nlohmann_json fmt::fmt PRIVATE CLI11::CLI11)
add_executable(routecore src/main.cpp)
target_link_libraries(routecore PRIVATE routecore_lib)
foreach(target routecore_lib routecore)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Wconversion -Wshadow)
    endif()
endforeach()
install(TARGETS routecore RUNTIME DESTINATION bin)
