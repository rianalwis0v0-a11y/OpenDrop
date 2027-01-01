#ifndef OPENDROP_BPLIST_H
#define OPENDROP_BPLIST_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define OD_BPLIST_MAX_OBJECTS 65536u
#define OD_BPLIST_MAX_STRING 4096u
typedef enum od_bplist_status {
 OD_BPLIST_OK=0, OD_BPLIST_INVALID_ARGUMENT=-1, OD_BPLIST_BAD_HEADER=-2,
 OD_BPLIST_BAD_TRAILER=-3, OD_BPLIST_LIMIT=-4, OD_BPLIST_BAD_OFFSET=-5,
 OD_BPLIST_BAD_OBJECT=-6, OD_BPLIST_UNSUPPORTED=-7, OD_BPLIST_CALLBACK=-8
} od_bplist_status_t;
typedef enum od_bplist_value_type {
 OD_BPLIST_NULL=0, OD_BPLIST_BOOL=1, OD_BPLIST_INTEGER=2,
 OD_BPLIST_DATA=3, OD_BPLIST_STRING=4
} od_bplist_value_type_t;
typedef struct od_bplist_value {
 od_bplist_value_type_t type;
 int boolean;
 int64_t integer;
 const uint8_t *bytes;
 size_t length;
} od_bplist_value_t;
/* Visits scalar values in a root dictionary. Key strings are decoded as UTF-8.
 * Values may be null, bool, signed integer, data or string. Nested containers,
 * dates, reals and UID objects are rejected rather than silently misread.
 * All pointers are borrowed from input and valid only during the callback. */
typedef int (*od_bplist_dict_visitor)(const char *key,
 const od_bplist_value_t *value, void *context);
od_bplist_status_t od_bplist_visit_dictionary(const uint8_t *input,
 size_t input_size, od_bplist_dict_visitor visitor, void *context);
#ifdef __cplusplus
}
#endif
#endif
