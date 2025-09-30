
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
 *	@(#)local.h	8.3 (Berkeley) 7/3/94
 *
 * $FreeBSD: src/lib/libc/stdio/local.h,v 1.1.1.2.6.1 2001/03/05 11:27:49 obrien Exp $
 */
/* 
 * Porting done on the NDS posix subset
 * Done by J. Dubost 
 * March 2006
 */


/*
 * Information local to this implementation of stdio,
 * in particular, macros and private variables.
 */

#include <stdio.h>
#include "http_libc_stdio.h"
/*#include "diag_cmn_mem_management.h"*/

#ifndef _HTTP_LIBC_LOCAL_H
#define _HTTP_LIBC_LOCAL_H

extern int __sHTTP_LIBC_flush(HTTP_LIBC_FILE *);
extern int __sHTTP_LIBC_refill(HTTP_LIBC_FILE *);
extern int __sHTTP_LIBC_read(void *, char *, int);
extern int __sHTTP_LIBC_write(void *, char const *, int);
extern HTTP_LIBC_fpos_t __sHTTP_LIBC_seek(void *, HTTP_LIBC_fpos_t, int);
extern int __sHTTP_LIBC_close(void *);
extern void __sHTTP_LIBC_makebuf(HTTP_LIBC_FILE *);
extern int __sHTTP_LIBC_whatbuf(HTTP_LIBC_FILE *, size_t *, int *);
extern int __sHTTP_LIBC_wsetup(HTTP_LIBC_FILE *);
extern int __sHTTP_LIBC_flags(const char *, int *);
extern int __sHTTP_LIBC_rget(HTTP_LIBC_FILE * fp);
extern int __sHTTP_LIBC_wbuf(int, HTTP_LIBC_FILE *);
extern int HTTP_LIBC_fseeko(FILE *, off_t, int);

#if 0
extern DIAGCTL_LIBC_FILE *__sDIAGCTL_LIBC_fp(void);
extern int _DIAGCTL_LIBC_fwalk(int (*)(DIAGCTL_LIBC_FILE *));
extern void (*__DIAGCTL_LIBC_cleanup) (void);
extern void _DIAGCTL_LIBC_cleanup(void);
extern void __sDIAGCTL_LIBC_init(void);

extern int __sdidinit;
#endif

/*
 * Return true iff the given DIAGCTL_LIBC_FILE cannot be written now.
 */
#define	cantwrite(fp) \
	((((fp)->_flags & __SWR) == 0 || (fp)->_bf._base == NULL) && __sHTTP_LIBC_wsetup(fp))

/*
 * Test whether the given stdio file has an active ungetc buffer;
 * release such a buffer, without restoring ordinary unread data.
 */
#define	HASUB(fp) ((fp)->_ub._base != NULL)
#define	FREEUB(fp) { \
	if ((fp)->_ub._base != (fp)->_ubuf) \
		free((char *)(fp)->_ub._base); \
	(fp)->_ub._base = NULL; \
}

/*
 * test for an fgetln() buffer.
 */
#define	HASLB(fp) ((fp)->_lb._base != NULL)
#define	FREELB(fp) { \
	free((char *)(fp)->_lb._base); \
	(fp)->_lb._base = NULL; \
}

#define	__SLBF	0x0001          /* line buffered */
#define	__SNBF	0x0002          /* unbuffered */
#define	__SRD	0x0004          /* OK to read */
#define	__SWR	0x0008          /* OK to write */
        /* RD and WR are never simultaneously asserted */
#define	__SRW	0x0010          /* open for reading & writing */
#define	__SEOF	0x0020          /* found EOF */
#define	__SERR	0x0040          /* found error */
#define	__SMBF	0x0080          /* _buf is from malloc */
#define	__SAPP	0x0100          /* fdopen()ed in append mode */
#define	__SSTR	0x0200          /* this is an (void) sprintf/(void) snprintf string */
#define	__SOPT	0x0400          /* do fseek() optimization */
#define	__SNPT	0x0800          /* do not do fseek() optimization */
#define	__SOFF	0x1000          /* set iff _offset is in fact correct */
#define	__SMOD	0x2000          /* true => fgetln modified _p text */
#define	__SALC	0x4000          /* allocate string space dynamically */

/* To lock/unlock file access */
#define FLOCKFILE(pfile)     
/*
 * 	pthread_mutex_lock(&pfile->lock)
 */
#define FUNLOCKFILE(pfile)   
/*
 * 	pthread_mutex_unlock(&pfile->lock)
 */

#endif
