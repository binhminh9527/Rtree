cmake_minimum_required(VERSION 3.16)
project(RTreeProject VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_COVERAGE "Enable coverage instrumentation" OFF)

if(ENABLE_COVERAGE)
	if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
		add_compile_options(-O0 -g --coverage)
		add_link_options(--coverage)
	else()
		message(WARNING "Coverage is only configured for GNU/Clang compilers")
	endif()
endif()

enable_testing()

add_subdirectory(lib)
add_subdirectory(test)
