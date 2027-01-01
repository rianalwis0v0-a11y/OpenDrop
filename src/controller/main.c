#include "opendrop/device_id.h"
#include <stdio.h>
#include <string.h>

static void print_help(void)
{
    puts("OpenDrop Controller - command-line front end");
    puts("Usage: opendrop-controller [COMMAND]");
    puts("  --help, -h       Show this help");
    puts("  --version        Show controller version");
    puts("  --id             Print this installation's persistent device ID");
    puts("  --status         Show driver connection status");
    puts("  --start          Start the driver service");
    puts("  --stop           Stop the driver service");
    puts("  --devices        List discovered OpenDrop peers");
    puts("  --send PATH      Send a file after peer selection");
    puts("");
    puts("Driver IPC, discovery, and transfer commands are not implemented yet.");
}
int main(int argc, char **argv)
{
    if (argc == 1 || (argc == 2 &&
        (strcmp(argv[1], "--help") == 0 || strcmp(argv[1], "-h") == 0 ||
         strcmp(argv[1], "help") == 0))) {
        print_help(); return 0;
    }
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        puts("OpenDrop Controller 0.1.0"); return 0;
    }
    if (argc == 2 && (strcmp(argv[1], "--id") == 0 || strcmp(argv[1], "id") == 0)) {
        char id[33];
        if (od_device_id_get(id, sizeof(id)) != 0) {
            fputs("OpenDrop: could not create or read the persistent device ID.\n", stderr);
            return 1;
        }
        puts(id);
        return 0;
    }
    fprintf(stderr, "Controller command '%s' is not connected to the driver yet.\n",
            argv[1]);
    fputs("Run 'opendrop-controller --help' for available commands.\n", stderr);
    return 3;
}
