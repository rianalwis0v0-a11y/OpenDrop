#ifndef OPENDROP_INTERFACES_H
#define OPENDROP_INTERFACES_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct od_interface_info {
    char name[128];
    char address[64];
    unsigned int flags;
    int is_ipv6;
} od_interface_info_t;

typedef int (*od_interface_callback_t)(const od_interface_info_t *info,
                                       void *context);

/*
 * Enumerate configured network addresses on POSIX systems.
 * Returns 0 on success, -1 if the operating-system query fails.
 * The callback may return nonzero to stop enumeration early.
 */
int od_interfaces_enumerate(od_interface_callback_t callback, void *context);

#ifdef __cplusplus
}
#endif

#endif
