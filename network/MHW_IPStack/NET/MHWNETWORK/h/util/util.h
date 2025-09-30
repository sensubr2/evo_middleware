/*
 * Copyright (c) CANAL+ Technologies  All rights Reserved.
 *
 * All Rights Reserved. No part of this software and its documentation may
 * be used, copied, modified, distributed or transmitted, in any form or
 * by any means, without the prior written permission of CANAL+ Technologies.
 */

/*
**  PROJET       : MHW+
**  PACKAGE      : util
**
**  COMPOSANT    : util.h
**  VERSION      : 
**
**  IDENTIFIER   : $Id: util.h,v 1.8 2006/09/05 13:59:16 lelalem Exp $
**
**  CREATION     :
**  AUTEUR       :
**
**  MODIFICATION : 31 Aout 2006 (16:08) 
**  PAR          : Lahcen ELALEM (lelalem)
**
**  EVOLUTION    : 
**  $No-Log: $
**
**  REMARQUE     :
**
*/
#ifndef _NET_UTIL_H_
#define _NET_UTIL_H_

#include <port/types.h>

/*  struct timezone { */
/*    int x; */
/*  }; */
int mhw_exit(int status);
long  net_random(void);
void  net_srandom(unsigned long x);
char* net_initstate(
				unsigned long seed,		/* seed for R.N.G. */
				char *arg_state,		/* pointer to state array */
				long n);				/* # bytes of state info */
char* net_setstate(char *arg_state /* pointer to state array */);

char* net_crypt(const char *key, const char *setting);
unsigned int net_arc4random (void);
unsigned int net_read_random_unlimited(void *buf, unsigned int size);

/**
 * copy de mémoire
 */
void ByteCopy (const void *src, void *dest, net_size_t n);

/**
 * string
 */
extern void net_bcopy(const void *src0, void *dst0, register net_size_t length);
extern int net_bcmp(const void *b1, const void *b2, net_size_t length);
extern void   net_bzero(void *dst0, net_size_t length);
extern int	  net_memcmp   (const void *, const void *, net_size_t s);
extern int	  net_strcmp   (const char *, const char *);
extern int    net_strncmp  (const char *, const char *, net_size_t);
extern net_size_t net_strlen   (const char *);
extern void   *net_memmove (void *, const void *, net_size_t);
extern void   *net_memset  (void *, int, net_size_t);
extern void   *net_memcpy  (void *, const void *, net_size_t);
extern char   *net_strcpy  (char *, const char *);
extern char   *net_strncpy (char *, const char *, net_size_t);
extern char   *net_strcat  (char *s, const char *append);
extern int    net_strcasecmp(const char *s1, const char *s2);
extern int    net_strncasecmp(const char *s1, const char *s2, register net_size_t n);

extern char          *net_strpbrk(register const char *s1, register const char *s2);
extern char          *net_strsep(register char **stringp, register const char *delim);
extern char          *net_strchr(const char *p, const char ch);
extern int            net_strncmp(const char *s1, const char *s2, net_size_t n);
extern char          *net_strncat(char *dst, const char *src, net_size_t n);
extern char          *net_strdup(const char *str);
extern long           net_strtol( const char *nptr, char **endptr, int base);
extern unsigned long  net_strtoul( const char *nptr, char **endptr, int base);
extern int            net_atoi(const char *str);
extern char          *net_strrchr(const char *p, int ch);
extern char          *net_rindex (const char *p, int ch);
extern void          *net_memchr(const void *s, unsigned char c, unsigned long n);
struct tm;
extern net_size_t         net_strftime(char *const s, const net_size_t maxsize, const char *const format, const struct tm *const t);


extern int net_isalnum (int c);
extern int net_isalpha (int c);
extern int net_isascii (int c);
extern int net_isdigit (int c);
extern int net_islower (int c);
extern int net_isspace (int c);
extern int net_isupper (int c);
extern int net_isxdigit (int c);
extern int net_isprint (int c);

int net_tolower(char c);
int net_toupper(char c);

#ifndef NET_ULONG_MAX
#define NET_ULONG_MAX 0xffffffffUL
#endif

#ifndef NET_LONG_MAX
#define NET_LONG_MAX  0x7fffffffL
#endif

#ifndef NET_LONG_MIN
#define NET_LONG_MIN  (~0x7fffffffL)
#endif


#ifdef NO_EXTERNAL_LIBS
/* des stubs vides */
int printf (const char* format, ...);
int sprintf(char *str, char const *fmt, ...);
int vprintf (const char* format, va_list ap);
int gettimeofday(struct net_timeval *tv, struct timezone *tz);
int snprintf (char *str, net_size_t size, const char* format, ...);
void *malloc(net_size_t size);
void *realloc(void*, net_size_t size);
void free (void *ptr);
#endif /* NO_EXTERNAL_LIBS */

/* #ifdef NET_DEBUG */
/* #define IO_DATA_LENGTH 4096 */
/* extern char dump_io_data_area[IO_DATA_LENGTH]; */
/* #define DUMP_IO(p,l,msg) {\ */
/*   char *buff = dump_io_data_area;\ */
/*   char* susp = "...";\ */
/*   int ii = 0, len = l;\ */
/*   if (len > (IO_DATA_LENGTH/4)) len = (IO_DATA_LENGTH/4);\ */
/*   sprintf (buff, "\n<%s> ", msg);\ */
/*   while (ii < len) {\ */
/*     if (ii == len-1) \ */
/* 	sprintf (&buff[net_strlen(buff)], "%02x %s", (p[ii++] & 0x000000FF), susp);\ */
/*     else \ */
/* 	sprintf (&buff[net_strlen(buff)], "%02x.", (p[ii++] & 0x000000FF));\ */
/*   }\ */
/*   MhwTraces (1, "{%s} [len:%d/%d]\n", buff, len, net_strlen(buff));\ */
/* } */
/* #else */  /*!NET_DEBUG */
/* #define DUMP_IO(p,len,msg) */
/* #endif */ /* NET_DEBUG */

#endif /* _NET_UTIL_H_ */

