#include "opendrop/radio.h"
int od_radio_enumerate(od_radio_callback_t callback, void *context)
{
    (void)callback;
    (void)context;
    return -1;
}
const char *od_radio_kind_name(od_radio_kind_t kind)
{
    switch (kind) {
    case OD_RADIO_WIFI: return "Wi-Fi";
    case OD_RADIO_BLUETOOTH: return "Bluetooth";
    default: return "Unknown";
    }
}
