cmake_minimum_required(VERSION 3.20)
project(OpenDrop VERSION 0.1.0 LANGUAGES C)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
option(OPENDROP_BUILD_TESTS "Build OpenDrop unit tests" ON)
option(OPENDROP_ENABLE_OWL_CORE "Build the pinned OWL protocol core on Linux" ON)
option(OPENDROP_ENABLE_TLS_SERVER "Build OpenSSL TLS server when available" ON)
if(OPENDROP_ENABLE_TLS_SERVER)
    find_package(OpenSSL QUIET)
endif()

add_library(opendrop_core
    src/core/metadata.c
    src/core/device_id.c
    src/core/notifications.c
    src/core/transfer.c
    src/core/protocol.c
    src/core/share.c
    src/core/share_flow.c
    src/airdrop/discovery.c
    src/airdrop/bplist.c
    src/airdrop/dns_sd.c
    src/airdrop/mdns.c
    src/airdrop/awdl_backend.c
    src/airdrop/http.c
    src/airdrop/requests.c
    src/airdrop/session.c
    src/airdrop/cpio.c
    src/airdrop/endpoint.c)
target_include_directories(opendrop_core PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)
if(WIN32)
    target_sources(opendrop_core PRIVATE src/core/receive_file_stub.c)
else()
    target_sources(opendrop_core PRIVATE src/core/receive_file_posix.c)
endif()
if(OpenSSL_FOUND AND NOT WIN32)
    target_sources(opendrop_core PRIVATE src/airdrop/tls_server_posix.c)
    target_link_libraries(opendrop_core PUBLIC OpenSSL::SSL OpenSSL::Crypto)
    target_compile_definitions(opendrop_core PUBLIC OPENDROP_HAVE_TLS_SERVER=1)
else()
    target_sources(opendrop_core PRIVATE src/airdrop/tls_server_stub.c)
endif()
if(MSVC)
    target_compile_options(opendrop_core PRIVATE /W4 /WX)
else()
    target_compile_options(opendrop_core PRIVATE -Wall -Wextra -Wpedantic -Werror)
endif()
if(WIN32)
    target_link_libraries(opendrop_core PUBLIC bcrypt)
endif()

add_executable(opendrop-driver src/driver/main.c)
target_link_libraries(opendrop-driver PRIVATE opendrop_core)
add_executable(opendrop-controller src/controller/main.c)
target_link_libraries(opendrop-controller PRIVATE opendrop_core)

if(WIN32)
    target_sources(opendrop_core PRIVATE src/platform/radio_stub.c)
    target_sources(opendrop-driver PRIVATE src/platform/notifications_windows.c)
    target_compile_definitions(opendrop-driver PRIVATE OPENDROP_HAS_NATIVE_NOTIFICATIONS=1)
    target_link_libraries(opendrop-driver PRIVATE shell32 user32)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_sources(opendrop_core PRIVATE src/platform/radio_linux.c)
    target_sources(opendrop-driver PRIVATE src/platform/notifications_linux.c src/platform/interfaces_posix.c)
    target_sources(opendrop_core PRIVATE src/airdrop/mdns_posix.c)
    target_compile_definitions(opendrop_core PRIVATE _DEFAULT_SOURCE)
    target_compile_definitions(opendrop-driver PRIVATE OPENDROP_HAS_NATIVE_NOTIFICATIONS=1)
elseif(UNIX)
    target_sources(opendrop_core PRIVATE src/platform/radio_stub.c)
    target_sources(opendrop-driver PRIVATE src/platform/interfaces_posix.c)
else()
    target_sources(opendrop_core PRIVATE src/platform/radio_stub.c)
endif()

if(ANDROID)
    add_library(opendrop_android SHARED src/platform/android_jni.c)
    target_link_libraries(opendrop_android PRIVATE opendrop_core)
    target_include_directories(opendrop_android PRIVATE include)
endif()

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
        set_target_properties(opendrop_owl_core PROPERTIES C_EXTENSIONS ON)
        target_compile_definitions(opendrop_owl_core PRIVATE _DEFAULT_SOURCE _BSD_SOURCE RADIOTAP_SUPPORT_OVERRIDES)
        target_link_libraries(opendrop-driver PRIVATE opendrop_owl_core)
        target_link_libraries(opendrop_core PRIVATE opendrop_owl_core)
        target_compile_definitions(opendrop_core PRIVATE OPENDROP_HAVE_OWL_CORE=1)
        target_compile_definitions(opendrop-driver PRIVATE OPENDROP_HAVE_OWL_CORE=1)
        message(STATUS "OpenDrop: pinned OWL AWDL protocol core enabled")
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            pkg_check_modules(OWL_RUNTIME QUIET IMPORTED_TARGET libpcap libev libnl-3.0 libnl-genl-3.0 libnl-route-3.0)
        endif()
        if(OWL_RUNTIME_FOUND)
            add_executable(opendrop-awdl
                third_party/owl/daemon/owl.c
                third_party/owl/daemon/core.c
                third_party/owl/daemon/io.c
                third_party/owl/daemon/netutils.c)
            target_include_directories(opendrop-awdl PRIVATE
                third_party/owl/daemon third_party/owl/src third_party/owl/radiotap)
            target_compile_definitions(opendrop-awdl PRIVATE _DEFAULT_SOURCE _BSD_SOURCE RADIOTAP_SUPPORT_OVERRIDES)
            target_link_libraries(opendrop-awdl PRIVATE opendrop_owl_core PkgConfig::OWL_RUNTIME)
            message(STATUS "OpenDrop: operational OWL daemon target enabled as opendrop-awdl")
        else()
            message(WARNING "OpenDrop: OWL core is available but libpcap/libev/libnl runtime dependencies are missing; opendrop-awdl not built")
        endif()

    else()
        message(WARNING "OWL submodule missing; run git submodule update --init --recursive")
    endif()
endif()

if(OPENDROP_BUILD_TESTS)
    enable_testing()
    add_executable(opendrop_tests tests/test_metadata.c)
    target_link_libraries(opendrop_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_core_tests COMMAND opendrop_tests)

    add_executable(opendrop_bplist_tests tests/test_bplist.c)
    target_link_libraries(opendrop_bplist_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_bplist_tests COMMAND opendrop_bplist_tests)

    add_executable(opendrop_dns_sd_tests tests/test_dns_sd.c)
    target_link_libraries(opendrop_dns_sd_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_dns_sd_tests COMMAND opendrop_dns_sd_tests)

    add_executable(opendrop_mdns_tests tests/test_mdns.c)
    target_link_libraries(opendrop_mdns_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_mdns_tests COMMAND opendrop_mdns_tests)

    add_executable(opendrop_awdl_tests tests/test_awdl_backend.c)
    target_link_libraries(opendrop_awdl_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_awdl_tests COMMAND opendrop_awdl_tests)

    add_executable(opendrop_airdrop_discovery_tests tests/test_airdrop_discovery.c)
    target_link_libraries(opendrop_airdrop_discovery_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_airdrop_discovery_tests COMMAND opendrop_airdrop_discovery_tests)

    add_executable(opendrop_protocol_tests tests/test_protocol.c)
    target_link_libraries(opendrop_protocol_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_protocol_tests COMMAND opendrop_protocol_tests)

    add_executable(opendrop_notification_tests tests/test_notifications.c)
    target_link_libraries(opendrop_notification_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_notification_tests COMMAND opendrop_notification_tests)

    add_executable(opendrop_airdrop_endpoint_tests tests/test_airdrop_endpoint.c)
    target_link_libraries(opendrop_airdrop_endpoint_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_airdrop_endpoint_tests COMMAND opendrop_airdrop_endpoint_tests)

    add_executable(opendrop_http_tests tests/test_http.c)
    target_link_libraries(opendrop_http_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_http_tests COMMAND opendrop_http_tests)

    add_executable(opendrop_airdrop_session_tests tests/test_airdrop_session.c)
    target_link_libraries(opendrop_airdrop_session_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_airdrop_session_tests COMMAND opendrop_airdrop_session_tests)

    add_executable(opendrop_cpio_tests tests/test_cpio.c)
    target_link_libraries(opendrop_cpio_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_cpio_tests COMMAND opendrop_cpio_tests)

    add_executable(opendrop_transfer_tests tests/test_transfer.c)
    target_link_libraries(opendrop_transfer_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_transfer_tests COMMAND opendrop_transfer_tests)

    add_executable(opendrop_share_tests tests/test_share.c)
    target_link_libraries(opendrop_share_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_share_tests COMMAND opendrop_share_tests)

    add_executable(opendrop_share_flow_tests tests/test_share_flow.c)
    target_link_libraries(opendrop_share_flow_tests PRIVATE opendrop_core)
    add_test(NAME opendrop_share_flow_tests COMMAND opendrop_share_flow_tests)

    if(NOT WIN32)
        add_executable(opendrop_receive_file_tests tests/test_receive_file.c)
        target_link_libraries(opendrop_receive_file_tests PRIVATE opendrop_core)
        add_test(NAME opendrop_receive_file_tests COMMAND opendrop_receive_file_tests)

        add_executable(opendrop_interface_tests tests/test_interfaces.c src/platform/interfaces_posix.c)
        target_include_directories(opendrop_interface_tests PRIVATE include)
        target_compile_options(opendrop_interface_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
        add_test(NAME opendrop_interface_tests COMMAND opendrop_interface_tests)
    endif()
endif()
