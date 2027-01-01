#ifndef OPENDROP_DEVICE_ID_H
#define OPENDROP_DEVICE_ID_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Returns 0 and writes a stable, locally-persisted 32-hex-character ID. */
int od_device_id_get(char *buffer, size_t buffer_size);

#ifdef __cplusplus
}
#endif
#endif
