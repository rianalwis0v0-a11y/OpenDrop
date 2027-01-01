#ifndef OPENDROP_TRANSFER_H
#define OPENDROP_TRANSFER_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define OD_TRANSFER_MAX_FILE_SIZE (UINT64_C(4)*1024u*1024u*1024u)
typedef enum od_transfer_status { OD_TRANSFER_OK=0,OD_TRANSFER_INVALID=-1,OD_TRANSFER_NOT_APPROVED=-2,OD_TRANSFER_LIMIT=-3,OD_TRANSFER_UNSAFE_NAME=-4 } od_transfer_status_t;
/* Validates metadata and explicit approval before any file is written. */
od_transfer_status_t od_transfer_validate_offer(int approved,const char *filename,uint64_t size);
#ifdef __cplusplus
}
#endif
#endif
