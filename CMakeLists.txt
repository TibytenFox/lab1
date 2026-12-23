cmake_minimum_required(VERSION 3.16)
project(lab1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(main_tree main_tree.cpp)
add_executable(main_set main_set.cpp)
add_executable(main_vfs main_vfs.cpp)

include(CTest)
if(BUILD_TESTING)
    foreach(target IN ITEMS test_tree test_set)
        add_executable(${target} tests/${target}.cpp)
        target_include_directories(${target} PRIVATE src)
        add_test(NAME ${target} COMMAND ${target})
    endforeach()
endif()
