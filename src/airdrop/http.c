#include "opendrop/http.h"
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static int ci_equal(const char *a, const char *b)
{
    while (*a && *b) {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        ++a; ++b;
    }
    return *a == '\0' && *b == '\0';
}

static size_t find_crlf(const uint8_t *p, size_t n, size_t from)
{
    size_t i;
    for (i = from; i + 1u < n; ++i)
        if (p[i] == '\r' && p[i + 1u] == '\n') return i;
    return n;
}

od_http_status_t od_http_parse_request(const uint8_t *d, size_t n,
                                       od_http_request_t *o)
{
    size_t line, end, pos, header_end = 0, body_len = 0;
    char linebuf[256];
    int have_len = 0;

    if (!d || !o) return OD_HTTP_INVALID;
    if (n > OD_HTTP_MAX_HEADER + OD_HTTP_MAX_BODY) return OD_HTTP_LIMIT;
    memset(o, 0, sizeof(*o));

    line = find_crlf(d, n, 0);
    if (line == n) return OD_HTTP_INCOMPLETE;
    if (line >= sizeof(linebuf)) return OD_HTTP_LIMIT;
    memcpy(linebuf, d, line);
    linebuf[line] = '\0';

    {
        char *a = strchr(linebuf, ' ');
        char *b;
        if (!a) return OD_HTTP_BAD_REQUEST;
        *a++ = '\0';
        b = strchr(a, ' ');
        if (!b) return OD_HTTP_BAD_REQUEST;
        *b++ = '\0';
        if (strlen(linebuf) >= sizeof(o->method) ||
            strlen(a) >= sizeof(o->path) || strcmp(b, "HTTP/1.1") != 0)
            return OD_HTTP_BAD_REQUEST;
        strcpy(o->method, linebuf);
        strcpy(o->path, a);
    }

    pos = line + 2u;
    while ((end = find_crlf(d, n, pos)) != n) {
        size_t len = end - pos;
        const uint8_t *colon;
        if (len == 0) {
            header_end = end + 2u;
            break;
        }
        if (len > 255u || pos > OD_HTTP_MAX_HEADER) return OD_HTTP_LIMIT;
        colon = (const uint8_t *)memchr(d + pos, ':', len);
        if (!colon) return OD_HTTP_BAD_REQUEST;
        {
            size_t kn = (size_t)(colon - (d + pos));
            size_t vn = len - kn - 1u;
            char key[64], val[128];
            size_t i = 0, j = 0;
            while (i < kn && i < sizeof(key) - 1u) {
                key[i] = (char)d[pos + i];
                ++i;
            }
            if (i != kn) return OD_HTTP_LIMIT;
            key[i] = '\0';
            while (j < vn && isspace((unsigned char)colon[1u + j])) ++j;
            vn -= j;
            if (vn >= sizeof(val)) return OD_HTTP_LIMIT;
            memcpy(val, colon + 1u + j, vn);
            val[vn] = '\0';

            if (ci_equal(key, "Content-Length")) {
                char *tail;
                unsigned long x;
                if (have_len) return OD_HTTP_BAD_REQUEST;
                x = strtoul(val, &tail, 10);
                if (*val == '\0' || *tail != '\0' || x > OD_HTTP_MAX_BODY)
                    return OD_HTTP_LIMIT;
                body_len = (size_t)x;
                have_len = 1;
            } else if (ci_equal(key, "Content-Type")) {
                if (strlen(val) >= sizeof(o->content_type)) return OD_HTTP_LIMIT;
                strcpy(o->content_type, val);
            } else if (ci_equal(key, "Transfer-Encoding")) {
                return OD_HTTP_UNSUPPORTED;
            }
        }
        pos = end + 2u;
    }

    if (!header_end) return OD_HTTP_INCOMPLETE;
    if (header_end > OD_HTTP_MAX_HEADER) return OD_HTTP_LIMIT;
    if (n < header_end + body_len) return OD_HTTP_INCOMPLETE;
    if (n != header_end + body_len) return OD_HTTP_BAD_REQUEST;
    o->body = d + header_end;
    o->body_length = body_len;
    return OD_HTTP_OK;
}
