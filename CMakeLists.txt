cmake_minimum_required(VERSION 3.20)
project(toygc VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(toygc INTERFACE)
add_library(toygc::toygc ALIAS toygc)

target_include_directories(toygc INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_compile_features(toygc INTERFACE cxx_std_23)

option(TOYGC_BUILD_TESTS "Build toygc tests" OFF)
option(TOYGC_BUILD_EXAMPLES "Build toygc examples" OFF)

if (TOYGC_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if (TOYGC_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()