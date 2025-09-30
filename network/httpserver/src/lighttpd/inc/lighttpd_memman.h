#ifndef _LIGHTTPD_MEMMAN_H_
#define _LIGHTTPD_MEMMAN_H_

#include <string.h>
#include <stdio.h>
#include <stdint.h>

void * lighttpd_malloc(size_t size);
void * lighttpd_calloc(size_t nbelement, size_t size);
void * lighttpd_realloc(void * ptr, size_t size);
void lighttpd_free(void * ptr);

void * lighttpd_malloc_ext(size_t size,const char *file, int32_t line);
void * lighttpd_calloc_ext(size_t nbelement, size_t size,const char *file, int32_t line);
void * lighttpd_realloc_ext(void * ptr, size_t size,const char *file, int32_t line);
void lighttpd_free_ext(void * ptr,const char *file, int32_t line);

#define lighttpd_malloc(x) lighttpd_malloc_ext(x,__FILE__, __LINE__)
#define lighttpd_calloc(x,y) lighttpd_calloc_ext(x,y,__FILE__, __LINE__)
#define lighttpd_realloc(x,y) lighttpd_realloc_ext(x,y,__FILE__, __LINE__)
#define lighttpd_free(x) lighttpd_free_ext(x,__FILE__, __LINE__)

#endif
