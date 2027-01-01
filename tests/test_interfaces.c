#include "opendrop/interfaces.h"

#include <stdio.h>

static int count_interface(const od_interface_info_t *info, void *context)
{
    unsigned int *count = (unsigned int *)context;
    if (info == NULL || info->name[0] == '\0' || info->address[0] == '\0') {
        return 1;
    }
    ++(*count);
    return 0;
}

int main(void)
{
    unsigned int count = 0;
    if (od_interfaces_enumerate(count_interface, &count) != 0) {
        fputs("Interface enumeration failed.\n", stderr);
        return 1;
    }
    printf("Enumerated %u configured interface address(es).\n", count);
    return 0;
}
