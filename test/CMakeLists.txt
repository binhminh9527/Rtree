include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(rtree_tests
    main.cpp
)

target_link_libraries(rtree_tests
    PRIVATE
        rtree
        GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(rtree_tests)
