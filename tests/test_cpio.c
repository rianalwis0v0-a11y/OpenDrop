#include "opendrop/cpio.h"
#include <assert.h>
#include <string.h>
static int count_entry(const od_cpio_entry_t *e, void *p)
{
    int *n = (int *)p;
    assert(strcmp(e->name, "hello.txt") == 0);
    assert(e->size == 3u);
    assert(memcmp(e->data, "abc", 3u) == 0);
    ++*n;
    return 0;
}
static void puthex(unsigned char *p, unsigned v)
{
    static const char h[] = "0123456789abcdef";
    int i;
    for (i = 7; i >= 0; --i) { p[i] = (unsigned char)h[v & 15u]; v >>= 4; }
}
int main(void)
{
    unsigned char a[256] = {0};
    int count = 0, i;
    memcpy(a, "070701", 6);
    for (i = 0; i < 13; ++i) puthex(a + 6 + i * 8, 0);
    puthex(a + 6 + 1 * 8, 0100644);
    puthex(a + 6 + 4 * 8, 1);
    puthex(a + 6 + 6 * 8, 3);
    puthex(a + 6 + 11 * 8, 10);
    memcpy(a + 110, "hello.txt", 10);
    memcpy(a + 120, "abc", 3);
    memcpy(a + 124, "070701", 6);
    for (i = 0; i < 13; ++i) puthex(a + 130 + i * 8, 0);
    puthex(a + 130 + 11 * 8, 11);
    memcpy(a + 234, "TRAILER!!!", 11);
    assert(od_cpio_visit_newc(a, 245, count_entry, &count) == OD_CPIO_OK);
    assert(count == 1);
    return 0;
}
