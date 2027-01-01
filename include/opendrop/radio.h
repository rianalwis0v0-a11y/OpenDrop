#ifndef OPENDROP_RADIO_H
#define OPENDROP_RADIO_H
#ifdef __cplusplus
extern "C" {
#endif

typedef enum od_radio_kind {
    OD_RADIO_WIFI = 1,
    OD_RADIO_BLUETOOTH = 2
} od_radio_kind_t;

typedef struct od_radio_info {
    od_radio_kind_t kind;
    char name[128];
    int present;
    /* 1 = OS reports interface up, 0 = down, -1 = unknown. */
    int powered;
} od_radio_info_t;

typedef int (*od_radio_callback_t)(const od_radio_info_t *info, void *context);

/* Enumerate adapters exposed by the host OS. The OS owns their drivers. */
int od_radio_enumerate(od_radio_callback_t callback, void *context);
const char *od_radio_kind_name(od_radio_kind_t kind);

#ifdef __cplusplus
}
#endif
#endif
