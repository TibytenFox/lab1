cmake_minimum_required(VERSION 3.16)
project(lab1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Shared headers for all applications and tests.
add_library(lab1_core INTERFACE)
target_include_directories(lab1_core INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src")

foreach(target IN ITEMS main_tree main_set main_vfs)
    add_executable(${target} apps/console/${target}.cpp)
    target_link_libraries(${target} PRIVATE lab1_core)
endforeach()

if(APPLE)
    enable_language(OBJCXX)
    add_executable(main_vfs_gui apps/gui/main_vfs_gui.cpp src/GUI/MacWindow.mm)
    set_target_properties(main_vfs_gui PROPERTIES
        OBJCXX_STANDARD 20
        OBJCXX_STANDARD_REQUIRED ON
        OBJCXX_EXTENSIONS OFF)
    target_compile_options(main_vfs_gui PRIVATE $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-arc>)
    target_link_libraries(main_vfs_gui PRIVATE lab1_core "-framework AppKit")
endif()

include(CTest)
if(BUILD_TESTING)
    foreach(target IN ITEMS test_tree test_set test_browser)
        add_executable(${target} tests/${target}.cpp)
        target_link_libraries(${target} PRIVATE lab1_core)
        add_test(NAME ${target} COMMAND ${target})
    endforeach()
endif()
