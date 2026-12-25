FetchContent_Declare(doctest URL https://github.com/doctest/doctest/archive/refs/tags/v2.4.12.tar.gz)
FetchContent_MakeAvailable(doctest)

add_executable(routecore_tests
    main.cpp
    router_test.cpp
    routing_service_test.cpp
)
target_link_libraries(routecore_tests PRIVATE routecore_lib doctest::doctest)
target_compile_definitions(routecore_tests PRIVATE ROUTECORE_EXAMPLES="${PROJECT_SOURCE_DIR}/examples")
add_test(NAME routecore_tests COMMAND routecore_tests)
