#ifndef OPENDROP_CPIO_H
#define OPENDROP_CPIO_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define OD_CPIO_MAX_NAME 255u
#define OD_CPIO_MAX_ENTRIES 4096u
typedef enum od_cpio_status { OD_CPIO_OK=0,OD_CPIO_INVALID=-1,OD_CPIO_INCOMPLETE=-2,OD_CPIO_LIMIT=-3,OD_CPIO_UNSUPPORTED=-4,OD_CPIO_CALLBACK=-5 } od_cpio_status_t;
typedef struct od_cpio_entry { char name[OD_CPIO_MAX_NAME+1u];uint32_t mode,uid,gid,nlink,mtime,devmajor,devminor,rdevmajor,rdevminor;const uint8_t *data;uint32_t size; } od_cpio_entry_t;
typedef int (*od_cpio_visitor)(const od_cpio_entry_t *entry,void *context);
/* Parses the CPIO newc (070701) format. Data pointers are borrowed.
 * Absolute paths, dot components, symlinks, devices and hard links are rejected. */
od_cpio_status_t od_cpio_visit_newc(const uint8_t *archive,size_t length,od_cpio_visitor visitor,void *context);
#ifdef __cplusplus
}
#endif
#endif
