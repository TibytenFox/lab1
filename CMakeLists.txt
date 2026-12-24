cmake_minimum_required(VERSION 3.16)
project(lab1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(main_tree main_tree.cpp)
add_executable(main_set main_set.cpp)
add_executable(main_vfs main_vfs.cpp)

if(APPLE)
    enable_language(OBJCXX)
    add_executable(main_vfs_gui main_vfs_gui.cpp src/GUI/MacWindow.mm)
    set_target_properties(main_vfs_gui PROPERTIES
        OBJCXX_STANDARD 20
        OBJCXX_STANDARD_REQUIRED ON
        OBJCXX_EXTENSIONS OFF)
    target_compile_options(main_vfs_gui PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
    target_link_libraries(main_vfs_gui PRIVATE "-framework AppKit")
endif()

include(CTest)
if(BUILD_TESTING)
    foreach(target IN ITEMS test_tree test_set test_browser)
        add_executable(${target} tests/${target}.cpp)
        target_include_directories(${target} PRIVATE src)
        add_test(NAME ${target} COMMAND ${target})
    endforeach()
endif()
