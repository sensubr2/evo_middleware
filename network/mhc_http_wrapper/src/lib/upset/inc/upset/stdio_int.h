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

#ifndef	_UPSET_STDIO_H_
#define	_UPSET_STDIO_H_

#include <stdint.h>
#include <sys/types.h>
#include <stdio.h>
#include <pthread.h>

#ifndef O_APPEND
#define	O_APPEND	0x0008  /* set append mode */
#endif


#ifdef __cplusplus
extern "C"
{
#endif

/* GH */
#ifdef stdin
#undef stdin
#endif
extern FILE * get_stdin(void);
#define	stdin		get_stdin()

#ifdef stdout
#undef stdout
#endif
extern FILE * get_stdout(void);
#define	stdout	    get_stdout()
/*((FILE *) &__sHTTP_LIBC_stdout)*/

#ifdef stderr
#undef stderr
#endif
extern FILE * get_stderr(void);
#define	stderr	    get_stderr()


FILE*  NDS_fopen(const char *, const char *);
int    NDS_fclose(FILE *);
size_t NDS_fread(void *, size_t, size_t, FILE *);
size_t NDS_fwrite(const void *, size_t, size_t, FILE *);
int    NDS_fputc(int, FILE *);
int    NDS_fputs(const char *, FILE *);
char*  NDS_fgets(char *, int, FILE *);
int    NDS_fseek(FILE *, long, int);
int    NDS_fflush(FILE *);
int    NDS_getc(FILE *);
int    NDS_ferror(FILE *);
int    NDS_fileno(FILE *);
int    NDS_feof(FILE *);

#define NDS_fgetc NDS_getc

#ifdef __cplusplus
}
#endif


#endif                          /* !_NDS_STDIO_H_ */
