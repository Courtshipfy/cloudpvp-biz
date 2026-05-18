add_library(cpp_core STATIC
    src/version.cpp
)

target_include_directories(cpp_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)
