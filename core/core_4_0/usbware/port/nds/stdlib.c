/* Jungo Confidential, Copyright (c) 2009 Jungo Ltd.  http://www.jungo.com */
#include "includes.h"

int_t os_memcmp(const void *s1, const void *s2, uint32_t n)
{
    return memcmp(s1, s2, n);
}

void *os_memcpy(void *out, const void *in, uint32_t n)
{
    return (void*)memcpy(out, in, n);
}

void *os_memset(void *b, int c, uint32_t len)
{
    return (void*)memset(b, c, len);
}

uint32_t os_strlen(const char *str)
{
    return strlen(str);
}

int_t os_strcmp(const char *s1, const char *s2)
{
    return strcmp(s1, s2);
}

int_t os_strncmp(const char *s1, const char *s2, const uint32_t n)
{
    return strncmp(s1, s2, n);
}

char *os_strcpy (char *dst, const char *src)
{
    return strcpy(dst, src);
}

char *os_strncpy(char *dst, const char *src, uint32_t n)
{
    return strncpy(dst, src, n);
}

uint32_t os_strlcpy(char *dst, const char *src, uint32_t n)
{
    if (n)
    {
	uint32_t size;
	size = MIN(n, strlen(src)+1);
	memcpy(dst, src, size-1);
	dst[size-1] = 0;
    }
    return strlen(src);
}

int32_t os_sprintf(char *buf, const char *fmt, ...)
{
    va_list args;
    int32_t rc;
    
    va_start(args, fmt);
    rc = vsprintf(buf, fmt, args);
    va_end(args);
    return rc;
}

int32_t os_snprintf(char *buf, uint32_t size, const char *fmt, ...)
{
    va_list args;
    int32_t rc;
   
    if (!size)
	return size;

    va_start(args, fmt);
    rc = vsnprintf(buf, size, fmt, args);
    buf[size - 1] = 0;
    va_end(args);
    
    return rc;
}

