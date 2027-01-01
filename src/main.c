#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "opendrop/metadata.h"
#ifndef _WIN32
#include "opendrop/interfaces.h"
#endif
#include <signal.h>
#include <stdio.h>
#include <string.h>
#ifdef OPENDROP_HAVE_OWL_CORE
#include "version.h"
#endif
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <errno.h>
#include <time.h>
#endif

static volatile sig_atomic_t g_stop_requested = 0;
static void request_stop(int signal_number) { (void)signal_number; g_stop_requested = 1; }

static void wait_one_second(void)
{
#ifdef _WIN32
    Sleep(1000);
#else
    struct timespec delay = {1, 0};
    while (nanosleep(&delay, &delay) != 0 && errno == EINTR)
        if (g_stop_requested != 0) break;
#endif
}

#ifndef _WIN32
static int print_interface(const od_interface_info_t *info, void *context)
{
    unsigned int *count = (unsigned int *)context;
    printf("%-16s %-5s %-40s flags=0x%X\n", info->name,
           info->is_ipv6 ? "IPv6" : "IPv4", info->address, info->flags);
    ++(*count);
    return 0;
}
static int list_interfaces(void)
{
    unsigned int count = 0;
    if (od_interfaces_enumerate(print_interface, &count) != 0) {
        fputs("OpenDrop: network interface enumeration failed.\n", stderr);
        return 1;
    }
    printf("Found %u configured interface address(es).\n", count);
    puts("This does not verify AWDL or monitor-mode capability.");
    return 0;
}
#endif

static int run_service(void)
{
    if (signal(SIGINT, request_stop) == SIG_ERR ||
        signal(SIGTERM, request_stop) == SIG_ERR) {
        fputs("OpenDrop: could not install shutdown handlers.\n", stderr);
        return 1;
    }
    puts("OpenDrop user-space service started.");
#ifdef OPENDROP_HAVE_OWL_CORE
    puts("OWL AWDL protocol core is linked; radio I/O is not configured.");
#else
    puts("OWL AWDL protocol core is unavailable in this build.");
#endif
    puts("Wireless discovery and transfers are not enabled.");
    fflush(stdout);
    while (g_stop_requested == 0) wait_one_second();
    puts("OpenDrop user-space service stopping.");
    return 0;
}

static int run_self_test(void)
{
    od_transfer_metadata_t metadata = {0};
    (void)strncpy(metadata.sender_name, "OpenDrop test", sizeof(metadata.sender_name) - 1u);
    (void)strncpy(metadata.filename, "hello.txt", sizeof(metadata.filename) - 1u);
    if (od_metadata_validate(&metadata) != OD_STATUS_OK) {
        fputs("OpenDrop core self-test failed.\n", stderr);
        return 1;
    }
    puts("OpenDrop core self-test passed.");
    return 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("OpenDrop 0.1.0 (C11 foundation)"); return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0) return run_self_test();
#ifndef _WIN32
    if (argc == 2 && strcmp(argv[1], "--list-interfaces") == 0) return list_interfaces();
#endif
#ifdef OPENDROP_HAVE_OWL_CORE
    if (argc == 2 && strcmp(argv[1], "--owl-version") == 0) {
        const uint8_t version = awdl_version(3, 4);
        printf("OWL AWDL protocol core linked (protocol version %s).\n",
               awdl_version_to_str(version));
        return 0;
    }
#endif
    if (argc == 2 && strcmp(argv[1], "--service") == 0) return run_service();
    puts("OpenDrop 0.1.0");
    puts("Usage: opendrop --version | --self-test | --service"
#ifndef _WIN32
         " | --list-interfaces"
#endif
#ifdef OPENDROP_HAVE_OWL_CORE
         " | --owl-version"
#endif
    );
    puts("The service mode does not yet perform wireless discovery or transfers.");
    return 0;
}
