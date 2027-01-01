#ifndef OPENDROP_METADATA_H
#define OPENDROP_METADATA_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define OD_DEVICE_NAME_MAX 64u
#define OD_FILENAME_MAX 255u
#define OD_TRANSFER_ID_SIZE 16u

typedef struct od_transfer_metadata {
    char sender_name[OD_DEVICE_NAME_MAX + 1u];
    char filename[OD_FILENAME_MAX + 1u];
    uint64_t file_size;
    uint8_t transfer_id[OD_TRANSFER_ID_SIZE];
} od_transfer_metadata_t;

typedef enum od_status {
    OD_STATUS_OK = 0,
    OD_STATUS_INVALID_ARGUMENT = 1,
    OD_STATUS_INVALID_METADATA = 2
} od_status_t;

/* Basic bounds/presence validation; authentication and path policy are separate. */
od_status_t od_metadata_validate(const od_transfer_metadata_t *metadata);

#ifdef __cplusplus
}
#endif
#endif
