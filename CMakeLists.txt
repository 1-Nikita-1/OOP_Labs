
cmake_minimum_required(VERSION 3.20)

project(Lab6System LANGUAGES CXX RC)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(Lab6 WIN32
    Lab6.cpp
    Manager.cpp
    Params.rc
)

target_include_directories(Lab6 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

add_executable(Object2 WIN32
    Object2.cpp
)

target_include_directories(Object2 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(Object2 PRIVATE comctl32)

add_executable(Object3 WIN32
    Object3.cpp
)

target_include_directories(Object3 PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

foreach(target Lab6 Object2 Object3)
    target_compile_definitions(${target} PRIVATE UNICODE _UNICODE)

    set_target_properties(${target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
    )

    if(MINGW)
        target_link_options(${target} PRIVATE -municode)
    endif()
endforeach()
