#include <stdint.h>

void *memcpy(void *dst, const void *src, unsigned long n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (unsigned long i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

void *memset(void *dst, int c, unsigned long n)
{
    uint8_t *d = (uint8_t *)dst;
    for (unsigned long i = 0; i < n; i++) d[i] = (uint8_t)c;
    return dst;
}
