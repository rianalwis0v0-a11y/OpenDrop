#ifndef OPENDROP_HTTP_H
#define OPENDROP_HTTP_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#define OD_HTTP_MAX_HEADER 8192u
#define OD_HTTP_MAX_BODY (1024u*1024u)
typedef enum od_http_status { OD_HTTP_OK=0,OD_HTTP_INVALID=-1,OD_HTTP_INCOMPLETE=-2,OD_HTTP_LIMIT=-3,OD_HTTP_BAD_REQUEST=-4,OD_HTTP_UNSUPPORTED=-5 } od_http_status_t;
typedef struct od_http_request { char method[8];char path[64];char content_type[64];const uint8_t *body;size_t body_length; } od_http_request_t;
/* Parses one complete HTTP/1.1 request from a caller-owned buffer. No sockets,
 * TLS, chunked transfer decoding, or persistent connections are implemented. */
od_http_status_t od_http_parse_request(const uint8_t *data,size_t length,od_http_request_t *out);
#ifdef __cplusplus
}
#endif
#endif
