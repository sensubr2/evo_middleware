
/*-
 * Copyright (c) 1990, 1993
 *	The Regents of the University of California.  All rights reserved.
 *
 * This code is derived from software contributed to Berkeley by
 * Chris Torek.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *	This product includes software developed by the University of
 *	California, Berkeley and its contributors.
 * 4. Neither the name of the University nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE REGENTS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL THE REGENTS OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 *	@(#)stdio.h	8.5 (Berkeley) 4/29/95
 * $FreeBSD: src/include/stdio.h,v 1.24.2.5 2002/11/09 08:07:20 imp Exp $
 */
/* 
 * Porting done on the NDS posix subset
 * Done by J. Dubost 
 * March 2006
 */

#ifndef	_HTTP_LIBC_STDIO_H_
#define	_HTTP_LIBC_STDIO_H_

#include <stdint.h>
#include <sys/types.h>
#include <stdio.h>
#include <pthread.h>

#ifdef _REMOVED_JD_
#ifdef	_BSD_SIZE_T_
typedef _BSD_SIZE_T_ size_t;
#undef	_BSD_SIZE_T_
#endif
typedef _BSD_OFF_T_ HTTP_LIBC_fpos_t;
#else
/* Note : Put int64_t instead of int32_t ??? NO ! We keep int32_t */
typedef int32_t _BSD_OFF_T_;
typedef _BSD_OFF_T_ HTTP_LIBC_fpos_t;
#endif

typedef void *(*HTTP_LIBC_StdioMallocCallback_t)(size_t size);
typedef void (*HTTP_LIBC_StdioFreeCallback_t)(void *ptr);
typedef void *(*HTTP_LIBC_StdioReallocCallback_t)(void *ptr, size_t size);

extern int HTTP_LIBC_StdioInit (HTTP_LIBC_StdioMallocCallback_t mymalloc,
				   HTTP_LIBC_StdioFreeCallback_t myfree,
				   HTTP_LIBC_StdioReallocCallback_t myrealloc);

#define	_FSTDIO                 /* Define for new stdio with functions. */

/*
 * NB: to fit things in six character monocase externals, the stdio
 * code uses the prefix `__sDIAGCTL_LIBC_' for stdio objects, typically followed
 * by a three-character attempt at a mnemonic.
 */

/* stdio buffers */
struct __sHTTP_LIBC_buf
{
  unsigned char *_base;
  int _size;
};

/*
 * stdio state variables.
 *
 * The following always hold:
 *
 *	if (_flags&(__SLBF|__SWR)) == (__SLBF|__SWR),
 *		_lbfsize is -_bf._size, else _lbfsize is 0
 *	if _flags&__SRD, _w is 0
 *	if _flags&__SWR, _r is 0
 *
 * This ensures that the getc and putc macros (or inline functions) never
 * try to write or read from a file that is in `read' or `write' mode.
 * (Moreover, they can, and do, automatically switch from read mode to
 * write mode, and back, on "r+" and "w+" files.)
 *
 * _lbfsize is used only to make the inline line-buffered output stream
 * code as compact as possible.
 *
 * _ub, _up, and _ur are used when ungetc() pushes back more characters
 * than fit in the current _bf, or when ungetc() pushes back a character
 * that does not match the previous one in _bf.  When this happens,
 * _ub._base becomes non-nil (i.e., a stream has ungetc() data iff
 * _ub._base!=NULL) and _up and _ur save the current values of _p and _r.
 *
 * NB: see WARNING above before changing the layout of this structure!
 */
typedef struct __sHTTP_LIBC_FILE
{
  unsigned char *_p;          /* current position in (some) buffer */
  int _r;                     /* read space left for getc() */
  int _w;                     /* write space left for putc() */
  short _flags;               /* flags, below; this FILE is free if 0 */
  short _file;                /* fileno, if Unix descriptor, else -1 */
  struct __sHTTP_LIBC_buf _bf;       /* the buffer (at least 1 byte, if !NULL) */
  int _lbfsize;               /* 0 or -_bf._size, for inline putc */

  /* operations */
  void *_cookie;              /* cookie passed to io functions */
  int (*_close) (void *);
  int (*_read) (void *, char *, int);
  HTTP_LIBC_fpos_t(*_seek) (void *, HTTP_LIBC_fpos_t, int);
  int (*_write) (void *, const char *, int);

  /* separate buffer for long sequences of ungetc() */
  struct __sHTTP_LIBC_buf _ub;       /* ungetc buffer */
  unsigned char *_up;         /* saved _p when _p is doing ungetc data */
  int _ur;                    /* saved _r when _r is counting ungetc data */

  /* tricks to meet minimum requirements even when malloc() fails */
  unsigned char _ubuf[3];     /* guarantee an ungetc() buffer */
  unsigned char _nbuf[1];     /* guarantee a getc() buffer */

  /* separate buffer for fgetln() when line crosses buffer boundary */
  struct __sHTTP_LIBC_buf _lb;       /* buffer for fgetln() */

  /* Unix stdio files get aligned to block boundaries on fseek() */
  int _blksize;               /* stat.st_blksize (may be != _bf._size) */
  HTTP_LIBC_fpos_t _offset;             /* current lseek offset (see WARNING) */

  pthread_mutex_t lock;       /* Lock file access            */

} HTTP_LIBC_FILE;

/*
 * The following three definitions are for ANSI C, which took them
 * from System V, which brilliantly took internal interface macros and
 * made them official arguments to setvbuf(), without renaming them.
 * Hence, these ugly _IOxxx names are *supposed* to appear in user code.
 *
 * Although numbered as their counterparts above, the implementation
 * does not rely on this.
 */
#ifdef _IOFBF
#undef _IOFBF
#endif
#define	_IOFBF	0               /* setvbuf should set fully buffered */

#ifdef _IOLBF
#undef _IOLBF
#endif
#define	_IOLBF	1               /* setvbuf should set line buffered */

#ifdef _IONBF
#undef _IONBF
#endif
#define	_IONBF	2               /* setvbuf should set unbuffered */
#undef  BUFSIZ
#define	BUFSIZ	1024            /* size of buffer used by setbuf */
#define	EOF	(-1)

#ifndef O_APPEND
#define	O_APPEND	0x0008  /* set append mode */
#endif


#ifdef __cplusplus
extern "C"
{
#endif
  FILE *HTTP_LIBC_fopen(const char *, const char *);
  int HTTP_LIBC_fclose(FILE *);
  size_t HTTP_LIBC_fread(void *, size_t, size_t, FILE *);
  size_t HTTP_LIBC_fwrite(const void *, size_t, size_t, FILE *);

  int HTTP_LIBC_fputc(int, FILE *);
  int HTTP_LIBC_fputs(const char *, FILE *);
  char *HTTP_LIBC_fgets(char *, int, FILE *);
  int HTTP_LIBC_fseek(FILE *, long, int);

  int HTTP_LIBC_fflush(FILE *);

  int HTTP_LIBC_getc(FILE *);
  int HTTP_LIBC_ferror(FILE *);
  int HTTP_LIBC_fileno(FILE *);
  int HTTP_LIBC_feof(FILE *);

  void HTTP_LIBC_setbuf(FILE *, char *);
  int HTTP_LIBC_setvbuf(FILE *, char *, register int, register size_t);
  void HTTP_LIBC_rewind(FILE *);
  long HTTP_LIBC_ftell(FILE *);
  off_t HTTP_LIBC_ftello(FILE *);
  FILE * HTTP_LIBC_fdopen(int, const char *);

#define HTTP_LIBC_fgetc HTTP_LIBC_getc


  void *HTTP_LIBC_memchr(const void *s, int c, size_t n);
  void *HTTP_LIBC_reallocf(void *ptr, size_t size);

#ifdef __cplusplus
}
#endif

#include "http_libc_local.h"

extern HTTP_LIBC_FILE __sHTTP_LIBC_stdin;
extern HTTP_LIBC_FILE __sHTTP_LIBC_stdout;
extern HTTP_LIBC_FILE __sHTTP_LIBC_stderr;

#ifdef stdin
#undef stdin
#endif
#define	stdin		((FILE *) &__sHTTP_LIBC_stdin)

#ifdef stdout
#undef stdout
#endif
#define	stdout	((FILE *) &__sHTTP_LIBC_stdout)

#ifdef stderr
#undef stderr
#endif
#define	stderr	((FILE *) &__sHTTP_LIBC_stderr)

#endif                          /* !_STDIO_H_ */
