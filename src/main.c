#include "opendrop/metadata.h"
#include <stdio.h>
#include <string.h>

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
    puts("OpenDrop 0.1.0");
    puts("Usage: opendrop --version | --self-test");
    puts("Wireless discovery and transfers are not implemented yet.");
    return 0;
}
