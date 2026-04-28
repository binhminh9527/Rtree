add_library(rtree STATIC
    RTree.cpp
    Node.cpp
    Rect.cpp
)

target_include_directories(rtree
    PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}
)
