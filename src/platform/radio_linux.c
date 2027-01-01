#define _POSIX_C_SOURCE 200809L
#include "opendrop/radio.h"

#include <dirent.h>
#include <stdio.h>
#include <sys/stat.h>
#include <string.h>

static int enumerate_root(const char *root, od_radio_kind_t kind,
                          od_radio_callback_t callback, void *context)
{
    DIR *dir = opendir(root);
    struct dirent *entry;
    if (dir == NULL) return -1;

    while ((entry = readdir(dir)) != NULL) {
        od_radio_info_t info;
        char path[512];
        int n;

        if (entry->d_name[0] == '.') continue;
        if (strchr(entry->d_name, '/') != NULL) continue;

        if (kind == OD_RADIO_WIFI) {
            struct stat st;
            n = snprintf(path, sizeof(path), "%s/%s/wireless", root, entry->d_name);
            if (n < 0 || (size_t)n >= sizeof(path) ||
                stat(path, &st) != 0 || !S_ISDIR(st.st_mode))
                continue;
        }

        memset(&info, 0, sizeof(info));
        info.kind = kind;
        (void)snprintf(info.name, sizeof(info.name), "%.*s", (int)sizeof(info.name) - 1, entry->d_name);
        info.present = 1;
        info.powered = -1;

        if (kind == OD_RADIO_WIFI) {
            FILE *state_file;
            char state[32];
            n = snprintf(path, sizeof(path), "%s/%s/operstate", root, entry->d_name);
            if (n >= 0 && (size_t)n < sizeof(path)) {
                state_file = fopen(path, "r");
                if (state_file != NULL) {
                    if (fgets(state, sizeof(state), state_file) != NULL)
                        info.powered = (strncmp(state, "up", 2u) == 0) ? 1 : 0;
                    (void)fclose(state_file);
                }
            }
        }

        if (callback(&info, context) != 0) {
            (void)closedir(dir);
            return 0;
        }
    }

    (void)closedir(dir);
    return 0;
}

int od_radio_enumerate(od_radio_callback_t callback, void *context)
{
    if (callback == NULL) return -1;
    if (enumerate_root("/sys/class/net", OD_RADIO_WIFI, callback, context) != 0)
        return -1;
    return enumerate_root("/sys/class/bluetooth", OD_RADIO_BLUETOOTH,
                          callback, context);
}

const char *od_radio_kind_name(od_radio_kind_t kind)
{
    switch (kind) {
    case OD_RADIO_WIFI: return "Wi-Fi";
    case OD_RADIO_BLUETOOTH: return "Bluetooth";
    default: return "Unknown";
    }
}
