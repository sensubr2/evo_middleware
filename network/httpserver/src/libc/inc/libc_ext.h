#ifndef LIBC_EXT_H
#define LIBC_EXT_H

#include <stdio.h>

char *NDS_HTTPSERVER_strerror(int num);

void *NDS_HTTPSERVER_memchr(const void *s, unsigned char c, size_t n);

int NDS_HTTPSERVER_putc(int c, FILE * stream);

char * NDS_HTTPSERVER_strdup(const char *str);

#endif /* LIBC_EXT_H */
