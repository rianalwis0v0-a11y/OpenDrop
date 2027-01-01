cmake_minimum_required(VERSION 3.20)
project(OpenDrop VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(OPENDROP_BUILD_TESTS "Build OpenDrop unit tests" ON)

add_library(opendrop_core src/core/metadata.c)
target_include_directories(opendrop_core PUBLIC
    $<BUILD_INTERFACE:\${CMAKE_CURRENT_SOURCE_DIR}/include>
)
if(MSVC)
    target_compile_options(opendrop_core PRIVATE /W4 /WX)
else()
    target_compile_options(opendrop_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()

add_executable(opendrop src/main.c)
target_link_libraries(opendrop PRIVATE opendrop_core)

if(OPENDROP_BUILD_TESTS)
    enable_testing()
    add_executable(opendrop_tests tests/test_metadata.c)
    target_link_libraries(opendrop_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_core_tests COMMAND opendrop_tests)
endif()
