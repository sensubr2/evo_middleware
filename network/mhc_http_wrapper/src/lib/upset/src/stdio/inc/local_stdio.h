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
#include <upset/stdio.h>

/* GH */
#if !defined(SSL_USE_DIAG_LIBC)

#error "should not pass here for linux"
#ifndef _STDIO_LOCAL_H
#define _STDIO_LOCAL_H


#ifdef _REMOVED_JD_
#ifdef	_BSD_SIZE_T_
typedef _BSD_SIZE_T_ size_t;
#undef	_BSD_SIZE_T_
#endif

typedef _BSD_OFF_T_ NDSfpos_t;
#else
/* TODO : Put int64_t instead of int32_t ??? NO ! We keep int32_t */
#if 0
#ifdef	_BSD_SIZE_T_
typedef _BSD_SIZE_T_ size_t;
#undef	_BSD_SIZE_T_
#endif
#endif
                                           /* typedef	__int64_t	NDSfpos_t; *//* SHOULD BE THAT */
typedef int32_t _BSD_OFF_T_;
typedef _BSD_OFF_T_ NDSfpos_t;
#endif


/*
 * NB: to fit things in six character monocase externals, the stdio
 * code uses the prefix `__sNDS' for stdio objects, typically followed
 * by a three-character attempt at a mnemonic.
 */

/* stdio buffers */
struct __sNDSbuf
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
typedef struct __sNDSFILE
{
    unsigned char *_p;          /* current position in (some) buffer */
    int _r;                     /* read space left for getc() */
    int _w;                     /* write space left for putc() */
    short _flags;               /* flags, below; this FILE is free if 0 */
    short _file;                /* fileno, if Unix descriptor, else -1 */
    struct __sNDSbuf _bf;       /* the buffer (at least 1 byte, if !NULL) */
    int _lbfsize;               /* 0 or -_bf._size, for inline putc */

    /* operations */
    void *_cookie;              /* cookie passed to io functions */
    int (*_close) (void *);
    int (*_read) (void *, char *, int);
    NDSfpos_t(*_seek) (void *, NDSfpos_t, int);
    int (*_write) (void *, const char *, int);

    /* separate buffer for long sequences of ungetc() */
    struct __sNDSbuf _ub;       /* ungetc buffer */
    unsigned char *_up;         /* saved _p when _p is doing ungetc data */
    int _ur;                    /* saved _r when _r is counting ungetc data */

    /* tricks to meet minimum requirements even when malloc() fails */
    unsigned char _ubuf[3];     /* guarantee an ungetc() buffer */
    unsigned char _nbuf[1];     /* guarantee a getc() buffer */

    /* separate buffer for fgetln() when line crosses buffer boundary */
    struct __sNDSbuf _lb;       /* buffer for fgetln() */

    /* Unix stdio files get aligned to block boundaries on fseek() */
    int _blksize;               /* stat.st_blksize (may be != _bf._size) */
    NDSfpos_t _offset;          /* current lseek offset (see WARNING) */

    pthread_mutex_t lock;       /* Lock file access            */

} NDS_FILE;

/*
 * The following three definitions are for ANSI C, which took them
 * from System V, which brilliantly took internal interface macros and
 * made them official arguments to setvbuf(), without renaming them.
 * Hence, these ugly _IOxxx names are *supposed* to appear in user code.
 *
 * Although numbered as their counterparts above, the implementation
 * does not rely on this.
 */
#if 0
#define	_IOFBF	0               /* setvbuf should set fully buffered */
#define	_IOLBF	1               /* setvbuf should set line buffered */
#define	_IONBF	2               /* setvbuf should set unbuffered */

#define	stdin	(__stdinp)
#define	stdout	(__stdoutp)
#define	stderr	(__stderrp)
#endif

#define	NDS_BUFSIZ	 (1024)            /* size of buffer used by setbuf */
#define	EOF	(-1)


extern int __sNDSflush(NDS_FILE *);
extern int __sNDSrefill(NDS_FILE *);
extern int __sNDSread(void *, char *, int);
extern int __sNDSwrite(void *, char const *, int);
extern NDSfpos_t __sNDSseek(void *, NDSfpos_t, int);
extern int __sNDSclose(void *);
extern void __sNDSmakebuf(NDS_FILE *);
extern int __sNDSwhatbuf(NDS_FILE *, size_t *, int *);
extern int __sNDSwsetup(NDS_FILE *);
extern int __sNDSflags(const char *, int *);
extern int __sNDSrget(NDS_FILE * fp);
extern int __sNDSwbuf(int, NDS_FILE *);
extern int NDS_fseeko(FILE *, off_t, int);
extern void *NDS_reallocf(void *ptr, size_t size);

#if 0
extern NDS_FILE *__sNDSfp(void);
extern int _NDSfwalk(int (*)(NDS_FILE *));
extern void (*__NDScleanup) (void);
extern void _NDScleanup(void);
extern void __sNDSinit(void);

extern int __sdidinit;
#endif

/*
 * Return true iff the given NDS_FILE cannot be written now.
 */
#define	cantwrite(fp) \
	((((fp)->_flags & __SWR) == 0 || (fp)->_bf._base == NULL) && __sNDSwsetup(fp))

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
#define	__SSTR	0x0200          /* this is an sprintf/snprintf string */
#define	__SOPT	0x0400          /* do fseek() optimization */
#define	__SNPT	0x0800          /* do not do fseek() optimization */
#define	__SOFF	0x1000          /* set iff _offset is in fact correct */
#define	__SMOD	0x2000          /* true => fgetln modified _p text */
#define	__SALC	0x4000          /* allocate string space dynamically */

/* To lock/unlock file access */
#define FLOCKFILE(pfile)     pthread_mutex_lock(&pfile->lock)
#define FUNLOCKFILE(pfile)   pthread_mutex_unlock(&pfile->lock)

#endif
#endif
