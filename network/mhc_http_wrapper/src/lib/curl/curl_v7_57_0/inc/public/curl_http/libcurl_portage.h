#ifndef _LIBCURL_PORTAGE_H
#define _LIBCURL_PORTAGE_H
#include <sys/types.h>
#include <stdint.h>

#include <sys/socket.h>

#ifndef PF_INET
#define PF_INET     AF_INET
#endif
#ifndef PF_INET6
#define PF_INET6    AF_INET6
#endif
#ifndef PF_UNSPEC
#define PF_UNSPEC   0
#endif
#ifndef NI_MAXSERV
#define NI_MAXSERV 32
#endif
#ifdef HOST_STBS
typedef unsigned long   u_long;
#endif


#ifdef HTTP_ENABLE_LIBCURL_LOGS
char *NDS_HTTP_strdup_DEBUG( const char *str, const char *file, int line);
#endif
char *NDS_HTTP_strdup( const char *str);
char *NDS_HTTP_strrchr (const char *s, int c);
char *NDS_HTTP_getenv (const char *name);
void *NDS_HTTP_memchr (const void *s, int c, size_t n);
int   NDS_HTTP_strncasecmp (const char *s1, const char *s2, size_t n);
void *NDS_HTTP_memmem(const void *haystack, size_t n, const void *needle, size_t m);

#undef strrchr
#define strrchr NDS_HTTP_strrchr
#undef memchr
#define memchr NDS_HTTP_memchr
#undef getenv
#define getenv NDS_HTTP_getenv
#undef time
#define time NDS_time

#undef qsort
#define qsort LIBC_qSort

#if defined(SSL_USE_DIAG_LIBC)
#include <stdio.h>
#include <sys/select.h>

size_t HTTP_fwrite(
        const  void  *ptr,  size_t  size,  size_t nmemb, FILE *stream);
size_t HTTP_fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
int HTTP_fputc (int c, FILE *stream);
#define fopen  HTTP_fopen
#define fclose HTTP_fclose
#define fread  HTTP_fread
#define fwrite HTTP_fwrite
#define fputc  HTTP_fputc
#define fputs  HTTP_fputs
#define fgets  HTTP_fgets
#define fseek  HTTP_fseek
#define fflush HTTP_fflush

#undef stdin
FILE * HTTP_get_stdin(void);
#define stdin HTTP_get_stdin()

#undef stderr
FILE * HTTP_get_stderr(void);
#define stderr HTTP_get_stderr()


#undef stdout
FILE * HTTP_get_stdout(void);
#define stdout HTTP_get_stdout()


#endif

#if 0
#include <upset/stdio.h>
#include <upset/time.h>
#include <upset/stdlib.h>
#include <upset/string.h>
#include <upset/net/if.h>

/* Stub */
char *getenv (const char *name);
time_t time(time_t *t);
char *strdup (const char *s);


/********************************/
/**  WRAP STDIO in our STDIO   **/
/********************************/
#undef fopen
#undef fclose
#undef fopen  
#undef fclose 
#undef fread  
#undef fwrite 
#undef fputc  
#undef fputs  
#undef fgets  
#undef fseek  
#undef fflush 

#undef memchr      
#undef strcasecmp  
#undef strncasecmp 
#undef strrchr     

#undef gmtime_r 
#undef gmtime   
#undef mktime   
#undef tm       

#define fopen  NDS_fopen
#define fclose NDS_fclose
#define fread  NDS_fread
#define fwrite NDS_fwrite
#define fputc  NDS_fputc
#define fputs  NDS_fputs
#define fgets  NDS_fgets
#define fseek  NDS_fseek
#define fflush NDS_fflush

#define memchr      NDS_memchr
#define strcasecmp  NDS_strcasecmp
#define strncasecmp NDS_strncasecmp
#define strrchr     NDS_strrchr

#define gmtime_r NDS_gmtime_r
#define gmtime   NDS_gmtime
#define mktime   NDS_mktime
#define tm       NDS_tm
#define time     NDS_time

#endif
#endif
