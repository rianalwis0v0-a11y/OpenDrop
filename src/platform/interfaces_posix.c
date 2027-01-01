#define _POSIX_C_SOURCE 200112L
#include "opendrop/interfaces.h"
#include <ifaddrs.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>

int od_interfaces_enumerate(od_interface_callback_t callback, void *context)
{
    struct ifaddrs *addresses = NULL;
    struct ifaddrs *entry;
    if (callback == NULL || getifaddrs(&addresses) != 0) return -1;
    for (entry = addresses; entry != NULL; entry = entry->ifa_next) {
        od_interface_info_t info;
        int family;
        if (entry->ifa_addr == NULL) continue;
        family = entry->ifa_addr->sa_family;
        if (family != AF_INET && family != AF_INET6) continue;
        memset(&info, 0, sizeof(info));
        (void)snprintf(info.name, sizeof(info.name), "%s", entry->ifa_name);
        info.flags = (unsigned int)entry->ifa_flags;
        info.is_ipv6 = (family == AF_INET6);
        if (getnameinfo(entry->ifa_addr,
                (socklen_t)(family == AF_INET ? sizeof(struct sockaddr_in)
                                               : sizeof(struct sockaddr_in6)),
                info.address, (socklen_t)sizeof(info.address),
                NULL, 0, NI_NUMERICHOST) != 0) continue;
        if (callback(&info, context) != 0) break;
    }
    freeifaddrs(addresses);
    return 0;
}
