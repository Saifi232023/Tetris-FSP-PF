cmake_minimum_required(VERSION 3.16)

project(TetrisChallenge LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(TetrisChallenge WIN32
    src/main.cpp
)

if (MINGW)
    target_link_libraries(TetrisChallenge PRIVATE gdi32 user32)
endif()
