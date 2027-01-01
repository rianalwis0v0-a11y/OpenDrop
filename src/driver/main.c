#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "opendrop/metadata.h"
#include "opendrop/notifications.h"
#include "opendrop/radio.h"
#ifdef OPENDROP_HAS_NATIVE_NOTIFICATIONS
#include "opendrop/platform_notifications.h"
#endif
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
static void print_help(void)
{
    puts("OpenDrop Driver - user-space backend host");
    puts("Usage: opendrop-driver [COMMAND]");
    puts("  --help              Show this help");
    puts("  --version           Show version");
    puts("  --service           Run foreground driver host");
    puts("  --list-radios       Enumerate OS Wi-Fi and Bluetooth adapters");
    puts("  --self-test         Test portable metadata core");
#ifdef OPENDROP_HAS_NATIVE_NOTIFICATIONS
    puts("  --notify-test       Show a native desktop notification");
#endif
#ifndef _WIN32
    puts("  --list-interfaces   List configured network interfaces");
#endif
#ifdef OPENDROP_HAVE_OWL_CORE
    puts("  --owl-version       Show linked OWL protocol version");
#endif
    puts("The driver is user-space software, not a kernel driver.");
    puts("Radio discovery and file transfer are not yet implemented.");
}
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
        fputs("OpenDrop Driver: interface enumeration failed.\n", stderr);
        return 1;
    }
    printf("Found %u configured interface address(es).\n", count);
    puts("This does not verify AWDL, monitor mode, or frame injection.");
    return 0;
}
#endif

static int print_radio(const od_radio_info_t *info, void *context)
{
    unsigned int *count = (unsigned int *)context;
    const char *state = info->powered < 0 ? "unknown" :
                        (info->powered != 0 ? "up" : "down");
    printf("%-11s %-16s present=%s state=%s\\n",
           od_radio_kind_name(info->kind), info->name,
           info->present ? "yes" : "no", state);
    ++(*count);
    return 0;
}
static int list_radios(void)
{
    unsigned int count = 0;
    if (od_radio_enumerate(print_radio, &count) != 0) {
        fputs("OpenDrop: radio enumeration is unavailable on this platform/build.\\n", stderr);
        return 1;
    }
    printf("Found %u OS-exposed radio adapter(s).\\n", count);
    puts("The OS owns the hardware drivers; this command only enumerates adapters.");
    return 0;
}

static int run_service(void)
{
    if (signal(SIGINT, request_stop) == SIG_ERR ||
        signal(SIGTERM, request_stop) == SIG_ERR) {
        fputs("OpenDrop Driver: cannot install shutdown handlers.\n", stderr);
        return 1;
    }
    puts("OpenDrop user-space driver host started.");
#ifdef OPENDROP_HAVE_OWL_CORE
    puts("OWL protocol core linked; radio I/O is not configured.");
#else
    puts("OWL protocol core unavailable in this build.");
#endif
    puts("No discovery or transfer workers are active.");
    fflush(stdout);
    while (g_stop_requested == 0) wait_one_second();
    puts("OpenDrop user-space driver host stopping.");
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
#ifdef OPENDROP_HAS_NATIVE_NOTIFICATIONS
static int run_notification_test(void)
{
    const od_notification_event_t event = {
        OD_NOTIFY_DEVICE_NEARBY, NULL, "OpenDrop test", NULL, NULL,
        "Native desktop notifications are connected.", 0u, 0,
        OD_NOTIFICATION_PRIVACY_PUBLIC
    };
    if (od_notifications_emit(&event, od_platform_notification_sink, NULL) != 0) {
        fputs("OpenDrop: native notification submission failed.\n", stderr);
        return 1;
    }
    puts("OpenDrop: native notification submitted.");
    return 0;
}
#endif
int main(int argc, char **argv)
{
    if (argc == 1 || (argc == 2 && (strcmp(argv[1], "--help") == 0 ||
                                      strcmp(argv[1], "-h") == 0 ||
                                      strcmp(argv[1], "help") == 0))) {
        print_help(); return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("OpenDrop Driver 0.1.0 (C11 user-space)"); return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0) return run_self_test();
    if (argc == 2 && strcmp(argv[1], "--list-radios") == 0) return list_radios();
#ifdef OPENDROP_HAS_NATIVE_NOTIFICATIONS
    if (argc == 2 && strcmp(argv[1], "--notify-test") == 0) return run_notification_test();
#endif
#ifndef _WIN32
    if (argc == 2 && strcmp(argv[1], "--list-interfaces") == 0) return list_interfaces();
#endif
#ifdef OPENDROP_HAVE_OWL_CORE
    if (argc == 2 && strcmp(argv[1], "--owl-version") == 0) {
        const uint8_t version = awdl_version(3, 4);
        printf("OWL protocol version %s.\n", awdl_version_to_str(version)); return 0;
    }
#endif
    if (argc == 2 && strcmp(argv[1], "--service") == 0) return run_service();
    fprintf(stderr, "Unknown command: %s\n", argv[1]);
    fputs("Run 'opendrop-driver --help' for usage.\n", stderr);
    return 2;
}
