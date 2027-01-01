cmake_minimum_required(VERSION 3.20)
project(OpenDrop VERSION 0.1.0 LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
option(OPENDROP_BUILD_TESTS "Build OpenDrop unit tests" ON)
option(OPENDROP_ENABLE_OWL_CORE "Build the pinned OWL protocol core on Linux" ON)

add_library(opendrop_core src/core/metadata.c)
target_include_directories(opendrop_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
if(MSVC)
    target_compile_options(opendrop_core PRIVATE /W4 /WX)
else()
    target_compile_options(opendrop_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
add_executable(opendrop src/main.c)
target_link_libraries(opendrop PRIVATE opendrop_core)

# Read-only POSIX interface inventory; no elevated privileges are required.
if(NOT WIN32)
    target_sources(opendrop PRIVATE src/platform/interfaces_posix.c)
endif()

# OWL's portable protocol core is separate from privileged radio I/O.
if(OPENDROP_ENABLE_OWL_CORE AND CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(OWL_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/owl")
    if(EXISTS "${OWL_DIR}/src/state.c" AND EXISTS "${OWL_DIR}/radiotap/radiotap.c")
        add_library(opendrop_owl_core STATIC
            "${OWL_DIR}/radiotap/radiotap.c"
            "${OWL_DIR}/src/log.c" "${OWL_DIR}/src/state.c"
            "${OWL_DIR}/src/election.c" "${OWL_DIR}/src/sync.c"
            "${OWL_DIR}/src/channel.c" "${OWL_DIR}/src/schedule.c"
            "${OWL_DIR}/src/tx.c" "${OWL_DIR}/src/rx.c"
            "${OWL_DIR}/src/frame.c" "${OWL_DIR}/src/crc32.c"
            "${OWL_DIR}/src/wire.c" "${OWL_DIR}/src/peers.c"
            "${OWL_DIR}/src/version.c" "${OWL_DIR}/src/hashmap.c"
            "${OWL_DIR}/src/siphash24.c" "${OWL_DIR}/src/circular_buffer.c")
        target_include_directories(opendrop_owl_core PUBLIC "${OWL_DIR}/src" "${OWL_DIR}/radiotap")
        target_compile_definitions(opendrop_owl_core PRIVATE _DEFAULT_SOURCE _BSD_SOURCE RADIOTAP_SUPPORT_OVERRIDES)
        target_link_libraries(opendrop PRIVATE opendrop_owl_core)
        target_compile_definitions(opendrop PRIVATE OPENDROP_HAVE_OWL_CORE=1)
        message(STATUS "OpenDrop: pinned OWL AWDL protocol core enabled")
    else()
        message(WARNING "OpenDrop: OWL submodule is not initialized; run git submodule update --init --recursive")
    endif()
endif()

if(OPENDROP_BUILD_TESTS)
    enable_testing()
    add_executable(opendrop_tests tests/test_metadata.c)
    target_link_libraries(opendrop_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_core_tests COMMAND opendrop_tests)
    if(NOT WIN32)
        add_executable(opendrop_interface_tests tests/test_interfaces.c src/platform/interfaces_posix.c)
        target_include_directories(opendrop_interface_tests PRIVATE include)
        target_compile_options(opendrop_interface_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
        add_test(NAME opendrop_interface_tests COMMAND opendrop_interface_tests)
    endif()
endif()
