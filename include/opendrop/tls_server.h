#ifndef OPENDROP_TLS_SERVER_H
#define OPENDROP_TLS_SERVER_H
#include <stddef.h>
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
typedef struct od_tls_server_config {
 const char *bind_address;
 uint16_t port;
 const char *certificate_pem;
 const char *private_key_pem;
 unsigned timeout_ms;
} od_tls_server_config_t;
typedef int (*od_tls_request_handler)(const uint8_t *request,size_t request_size,
 uint8_t *response,size_t response_capacity,size_t *response_size,void *context);
/* Available only when built with OpenSSL on a supported POSIX platform.
 * The caller supplies a certificate/private key and a protocol handler.
 * This API never falls back to plaintext HTTP. */
int od_tls_server_serve_once(const od_tls_server_config_t *config,
 od_tls_request_handler handler,void *context);
const char *od_tls_server_unavailable_reason(void);
#ifdef __cplusplus
}
#endif
#endif
