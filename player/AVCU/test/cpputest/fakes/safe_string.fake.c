#include "safe_lib.h"
#include "safec_str_lib.h"

errno_t
strcmp_s (const char *s1, rsize_t s1max,
                  const char *s2, int *indicator)
{
    *indicator = strcmp(s1, s2);
    return (EOK);
}

errno_t
strncmp_s (const char *s1, rsize_t s1max,
          const char *s2, rsize_t n, int *indicator)
{
    *indicator = strncmp(s1, s2, n);
    return (EOK);

}

errno_t
strcpy_s (char *__restrict__ dest, rsize_t dmax,
          const char * __restrict__ src)
{
    strcpy(dest, src);
    return (EOK);
}

errno_t
strncpy_s (char *  __restrict__ dest, rsize_t dmax,
                    const char *  __restrict__ src, rsize_t n)
{
    strncpy(dest, src, n);
    return (EOK);
}

size_t
strnlen_s (const char *s, size_t maxsize)
{
    if (s == NULL) {
        return (0);
    }
    return strlen(s);
}

errno_t
strlastchar_s(char *s, rsize_t smax, char c, char **last)
{
    *last = strrchr(s, c);
    return (EOK);
}

errno_t
strncat_s( char *  __restrict__ dest, rsize_t dmax,
            const char *  __restrict__ src, rsize_t n)
{
    strncat(dest, src, n);
    return (EOK);
}

errno_t
memmove_s (void *dest, rsize_t dmax, const void *src, rsize_t n)
{
    memmove(dest, src, n);
    return (EOK);
}

errno_t
memcpy_s (void * __restrict__ dest, rsize_t dmax,
          const void * __restrict__ src, rsize_t n)
{
    memcpy(dest, src, n);
    return (EOK);
}

errno_t
memset_s(void *s, rsize_t smax, int c, rsize_t n)
{
    memset(s, c, n);
    return(EOK);
}

errno_t
memcmp_s (const void * s1, rsize_t s1max,
          const void * s2,  rsize_t n, int * diff)
{
    *diff = memcmp(s1, s2, n);
    return (EOK);
}

