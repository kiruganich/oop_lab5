cmake_minimum_required(VERSION 3.20)
project(oop_lab5 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_SANITIZERS "Enable ASan, LSan and UBSan on Linux" OFF)
if(ENABLE_SANITIZERS)
    if(WIN32 OR MSVC)
        message(FATAL_ERROR "Use Linux/WSL for ASan/LSan/UBSan")
    endif()
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer -g)
    add_link_options(-fsanitize=address,undefined)
endif()

add_library(oop_lab5_lib
    src/smartphone.cpp
    src/criterion.cpp
    src/selection.cpp
    src/smartphone_tree.cpp
)
target_include_directories(oop_lab5_lib PUBLIC src)
add_executable(oop_lab5_main main.cpp)
target_link_libraries(oop_lab5_main PRIVATE oop_lab5_lib)

set(lab_targets oop_lab5_lib oop_lab5_main)
include(CTest)
if(BUILD_TESTING)
    find_package(GTest QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
            URL_HASH SHA256=1f357c27ca988c3f7c6b4bf68a9395005ac6761f034046e9dde0896e3aba00e4
            TIMEOUT 30
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()
    add_executable(oop_lab5_tests tests/test.cpp)
    target_link_libraries(oop_lab5_tests PRIVATE oop_lab5_lib GTest::gtest_main)
    list(APPEND lab_targets oop_lab5_tests)
    include(GoogleTest)
    gtest_discover_tests(oop_lab5_tests DISCOVERY_MODE PRE_TEST)
endif()

foreach(target IN LISTS lab_targets)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /WX /utf-8)
    else()
        target_compile_options(${target} PRIVATE
            -Wall -Wextra -Wpedantic -Wfloat-equal -Wnon-virtual-dtor -Werror)
    endif()
endforeach()
