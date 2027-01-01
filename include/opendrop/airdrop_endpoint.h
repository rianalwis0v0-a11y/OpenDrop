#ifndef OPENDROP_AIRDROP_ENDPOINT_H
#define OPENDROP_AIRDROP_ENDPOINT_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef enum od_airdrop_endpoint { OD_ENDPOINT_DISCOVER=1,OD_ENDPOINT_ASK=2,OD_ENDPOINT_UPLOAD=3 } od_airdrop_endpoint_t;
typedef int (*od_airdrop_endpoint_callback)(od_airdrop_endpoint_t endpoint,const uint8_t *body,size_t body_size,uint8_t *response,size_t response_capacity,size_t *response_size,void *context);
/* Dispatches the exact endpoint path after bounded HTTP parsing. The callback
 * must implement and validate the matching Apple schema. Returns HTTP status
 * codes 200, 400, 404, 405, 415 or 501; it never invents protocol replies. */
int od_airdrop_dispatch_http(const uint8_t *request,size_t request_size,
 uint8_t *response,size_t response_capacity,size_t *response_size,
 od_airdrop_endpoint_callback callback,void *context);
#ifdef __cplusplus
}
#endif
#endif
