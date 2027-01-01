#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include "opendrop/metadata.h"

#include <signal.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <errno.h>
#include <time.h>
#endif

static volatile sig_atomic_t g_stop_requested = 0;

static void request_stop(int signal_number)
{
    (void)signal_number;
    g_stop_requested = 1;
}

static void wait_one_second(void)
{
#ifdef _WIN32
    Sleep(1000);
#else
    struct timespec delay = {1, 0};
    while (nanosleep(&delay, &delay) != 0 && errno == EINTR) {
        if (g_stop_requested != 0) {
            break;
        }
    }
#endif
}

static int run_service(void)
{
    if (signal(SIGINT, request_stop) == SIG_ERR ||
        signal(SIGTERM, request_stop) == SIG_ERR) {
        fputs("OpenDrop: could not install shutdown handlers.\n", stderr);
        return 1;
    }

    puts("OpenDrop user-space service started.");
    puts("Radio discovery and transfers are not enabled in this build.");
    fflush(stdout);

    while (g_stop_requested == 0) {
        /* Platform discovery and transfer workers will be started here. */
        wait_one_second();
    }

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
        puts("OpenDrop 0.1.0 (C11 foundation)");
        return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0) {
        return run_self_test();
    }
    if (argc == 2 && strcmp(argv[1], "--service") == 0) {
        return run_service();
    }
    puts("OpenDrop 0.1.0");
    puts("Usage: opendrop --version | --self-test | --service");
    puts("The service mode is currently an idle lifecycle host; wireless discovery and transfers are not implemented.");
    return 0;
}
