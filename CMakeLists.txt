cmake_minimum_required(VERSION 3.16)

project(Lab5 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(Lab5 WIN32
    Lab5.cpp
    Editor.cpp
    Shape.cpp
    ObjectTable.cpp
)

target_link_libraries(Lab5 PRIVATE
    comctl32
    gdi32
    user32
)
