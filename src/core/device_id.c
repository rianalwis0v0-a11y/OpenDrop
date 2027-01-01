#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif
#include "opendrop/device_id.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <bcrypt.h>
#include <direct.h>
#define OD_PATH_SEP "\\"
static int make_directory(const char *path) { return _mkdir(path) == 0 || errno == EEXIST; }
static int random_bytes(unsigned char *out, size_t count)
{
    return BCryptGenRandom(NULL, out, (ULONG)count, BCRYPT_USE_SYSTEM_PREFERRED_RNG) == 0 ? 0 : -1;
}
#else
#include <errno.h>
#include <sys/stat.h>
#include <unistd.h>
#define OD_PATH_SEP "/"
static int make_directory(const char *path) { return mkdir(path, 0700) == 0 || errno == EEXIST; }
static int random_bytes(unsigned char *out, size_t count)
{
    FILE *file = fopen("/dev/urandom", "rb");
    if (file == NULL) return -1;
    const size_t got = fread(out, 1, count, file);
    fclose(file);
    return got == count ? 0 : -1;
}
#endif

static int read_id(const char *path, char *buffer)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL) return -1;
    char value[34] = {0};
    if (fgets(value, sizeof(value), file) == NULL) {
        fclose(file);
        return -1;
    }
    fclose(file);
    size_t length = strlen(value);
    if (length == 33 && value[32] == '\n') value[32] = '\0';
    else if (length != 32) return -1;
    for (size_t i = 0; i < 32; ++i) {
        const char c = value[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return -1;
    }
    memcpy(buffer, value, 33);
    return 0;
}

int od_device_id_get(char *buffer, size_t buffer_size)
{
    if (buffer == NULL || buffer_size < 33) return -1;
    const char *base = NULL;
#ifdef _WIN32
    {\n        static char appdata[4096];\n        size_t required = 0;\n        if (getenv_s(&required, appdata, sizeof(appdata), "APPDATA") != 0 || required == 0 || required > sizeof(appdata)) return -1;\n        base = appdata;\n    }
#else
    base = getenv("XDG_CONFIG_HOME");
    if (base == NULL || base[0] == '\0') {
        const char *home = getenv("HOME");
        if (home == NULL || home[0] == '\0') return -1;
        static char home_config[4096];
        if (snprintf(home_config, sizeof(home_config), "%s/.config", home) >= (int)sizeof(home_config)) return -1;
        base = home_config;
    }
#endif
    if (base == NULL || base[0] == '\0') return -1;
    char directory[4096];
    char path[4096];
    if (snprintf(directory, sizeof(directory), "%s%sOpenDrop", base, OD_PATH_SEP) >= (int)sizeof(directory)) return -1;
    if (snprintf(path, sizeof(path), "%s%sdevice.id", directory, OD_PATH_SEP) >= (int)sizeof(path)) return -1;
    if (read_id(path, buffer) == 0) return 0;
    if (!make_directory(directory)) return -1;

    unsigned char bytes[16];
    if (random_bytes(bytes, sizeof(bytes)) != 0) return -1;
    static const char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < sizeof(bytes); ++i) {
        buffer[i * 2] = hex[bytes[i] >> 4];
        buffer[i * 2 + 1] = hex[bytes[i] & 15];
    }
    buffer[32] = '\0';

    FILE *file = fopen(path, "wb");
    if (file == NULL) return -1;
    const int ok = fprintf(file, "%s\n", buffer) > 0 && fclose(file) == 0;
    if (!ok) {
        remove(path);
        return -1;
    }
#ifndef _WIN32
    (void)chmod(path, 0600);
#endif
    return 0;
}
