#include "opendrop/airdrop_endpoint.h"
#include "opendrop/http.h"

#include <stdio.h>
#include <string.h>

static int reply(uint8_t *out, size_t capacity, size_t *used, int code,
                 const char *reason, const char *content_type,
                 const uint8_t *body, size_t body_length)
{
    int header_length;

    if (out == NULL || used == NULL || body_length > capacity)
        return -1;
    header_length = snprintf((char *)out, capacity,
        "HTTP/1.1 %d %s\r\nContent-Type: %s\r\nContent-Length: %lu\r\n"
        "Connection: close\r\n\r\n",
        code, reason, content_type, (unsigned long)body_length);
    if (header_length < 0 || (size_t)header_length >= capacity ||
        (size_t)header_length + body_length > capacity)
        return -1;
    if (body_length != 0u)
        memcpy(out + (size_t)header_length, body, body_length);
    *used = (size_t)header_length + body_length;
    return 0;
}

int od_airdrop_dispatch_http(const uint8_t *request, size_t request_length,
                             uint8_t *out, size_t capacity, size_t *used,
                             od_airdrop_endpoint_callback callback, void *context)
{
    od_http_request_t parsed;
    od_airdrop_endpoint_t endpoint;
    uint8_t response_body[OD_HTTP_MAX_BODY];
    size_t response_length = 0u;
    int status;

    if (used == NULL || out == NULL)
        return -1;
    *used = 0u;

    if (od_http_parse_request(request, request_length, &parsed) != OD_HTTP_OK)
        return reply(out, capacity, used, 400, "Bad Request",
                     "text/plain", NULL, 0u);
    if (strcmp(parsed.method, "POST") != 0)
        return reply(out, capacity, used, 405, "Method Not Allowed",
                     "text/plain", NULL, 0u);

    if (strcmp(parsed.path, "/Discover") == 0)
        endpoint = OD_ENDPOINT_DISCOVER;
    else if (strcmp(parsed.path, "/Ask") == 0)
        endpoint = OD_ENDPOINT_ASK;
    else if (strcmp(parsed.path, "/Upload") == 0)
        endpoint = OD_ENDPOINT_UPLOAD;
    else
        return reply(out, capacity, used, 404, "Not Found",
                     "text/plain", NULL, 0u);

    if (endpoint != OD_ENDPOINT_UPLOAD &&
        strcmp(parsed.content_type, "application/x-apple-binary-plist") != 0)
        return reply(out, capacity, used, 415, "Unsupported Media Type",
                     "text/plain", NULL, 0u);
    if (callback == NULL)
        return reply(out, capacity, used, 501, "Not Implemented",
                     "text/plain", NULL, 0u);

    status = callback(endpoint, parsed.body, parsed.body_length,
                      response_body, sizeof(response_body),
                      &response_length, context);
    if (status < 200 || status > 599 || response_length > sizeof(response_body))
        return reply(out, capacity, used, 500, "Internal Server Error",
                     "text/plain", NULL, 0u);

    return reply(out, capacity, used, status,
                 status == 200 ? "OK" :
                 status == 403 ? "Forbidden" :
                 status == 400 ? "Bad Request" : "Service Unavailable",
                 endpoint == OD_ENDPOINT_UPLOAD ? "application/octet-stream" :
                 "application/x-apple-binary-plist",
                 response_body, response_length);
}
