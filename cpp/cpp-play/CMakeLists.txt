add_executable(cpp_play
    src/main.cpp
)

target_include_directories(cpp_play
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(cpp_play
    PRIVATE
        cpp_core
)
