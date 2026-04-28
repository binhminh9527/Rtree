add_executable(rtree_tests
    main.cpp
)

target_link_libraries(rtree_tests
    PRIVATE rtree
)
