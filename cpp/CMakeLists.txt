cmake_minimum_required(VERSION 3.20)

project(cloudpvp_cpp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CLOUDPVP_BUILD_TESTS "Build unit tests" ON)

add_subdirectory(cpp-core)
add_subdirectory(cpp-play)
