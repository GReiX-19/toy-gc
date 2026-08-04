include(FetchContent)

FetchContent_Declare(
    Catch2
    URL https://github.com/catchorg/Catch2/archive/refs/tags/v3.15.3.zip
)

FetchContent_MakeAvailable(Catch2)

add_executable(test_mark_sweep test_mark_sweep.cpp)
target_link_libraries(test_mark_sweep PRIVATE toygc::toygc Catch2::Catch2WithMain)

list(APPEND CMAKE_MODULE_PATH ${catch2_SOURCE_DIR}/extras)
include(Catch)
catch_discover_tests(test_mark_sweep)