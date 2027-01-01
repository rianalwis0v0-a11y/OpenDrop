#include "opendrop/tls_server.h"
int od_tls_server_serve_once(const od_tls_server_config_t *c,od_tls_request_handler h,void *ctx){(void)c;(void)h;(void)ctx;return -1;}
const char *od_tls_server_unavailable_reason(void){return "TLS server backend not built for this platform or OpenSSL unavailable";}
