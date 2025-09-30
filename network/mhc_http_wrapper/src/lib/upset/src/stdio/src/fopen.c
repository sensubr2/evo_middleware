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
 * $FreeBSD: src/lib/libc/stdio/fopen.c,v 1.3.2.1 2001/03/05 10:53:51 obrien Exp $
 */
/* 
 * Porting done on the NDS posix subset
 * Done by J. Dubost 
 * March 2006
 */

#if defined(LIBC_SCCS) && !defined(lint)
static char sccsid[] = "@(#)fopen.c	8.1 (Berkeley) 6/4/93";
#endif                          /* LIBC_SCCS and not lint */

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include <upset/stdio.h>

#include "../inc/local_stdio.h"
#include "../inc/list.h"
#include "../../inc/upsetmemory.h"

static const pthread_mutex_t lMutexInitializer = PTHREAD_MUTEX_INITIALIZER;

/* GH */
NDS_FILE __sHTTP_LIBC_stdin = {
    NULL,
    0,
    0,
    __SRD,
    STDIN_FILENO,
    {NULL, 0},
    0,
    &__sHTTP_LIBC_stdin,
    __sNDSclose,
    __sNDSread,
    __sNDSseek,
    __sNDSwrite,
    {NULL, 0},
    NULL,
    0,
    {'\0', '\0', '\0'},
    {'\0'},
    {NULL, 0},
    0,
    0,
    PTHREAD_MUTEX_INITIALIZER
};

NDS_FILE __sHTTP_LIBC_stdout = {
    NULL,
    0,
    0,
    __SWR,
    STDOUT_FILENO,
    {NULL, 0},
    0,
    &__sHTTP_LIBC_stdout,
    __sNDSclose,
    __sNDSread,
    __sNDSseek,
    __sNDSwrite,
    {NULL, 0},
    NULL,
    0,
    {'\0', '\0', '\0'},
    {'\0'},
    {NULL, 0},
    0,
    0,
    PTHREAD_MUTEX_INITIALIZER
};

NDS_FILE __sHTTP_LIBC_stderr = {
    NULL,
    0,
    0,
    __SWR,
    STDERR_FILENO,
    {NULL, 0},
    0,
    &__sHTTP_LIBC_stderr,
    __sNDSclose,
    __sNDSread,
    __sNDSseek,
    __sNDSwrite,
    {NULL, 0},
    NULL,
    0,
    {'\0', '\0', '\0'},
    {'\0'},
    {NULL, 0},
    0,
    0,
    PTHREAD_MUTEX_INITIALIZER
};

FILE * get_stdin(void)
{
    return (FILE *)&__sHTTP_LIBC_stdin;
}

FILE * get_stdout(void)
{
    return (FILE *)&__sHTTP_LIBC_stdout;
}


FILE * get_stderr(void)
{
    return (FILE *)&__sHTTP_LIBC_stderr;
}



FILE *NDS_fopen(file, mode)
const char *file;
const char *mode;
{
    NDS_FILE *fp;
    int f;
    int flags, oflags;

    if ((flags = __sNDSflags(mode, &oflags)) == 0)
        return (NULL);

    /* Allocate the main structure */
    fp = malloc(sizeof(NDS_FILE));
    if (fp == NULL)
        return (NULL);

    /* Set information */
    fp->_p = NULL;              /* no current pointer */
    fp->_w = 0;                 /* nothing to read or write */
    fp->_r = 0;
    fp->_bf._base = NULL;       /* no buffer */
    fp->_bf._size = 0;
    fp->_lbfsize = 0;           /* not line buffered */
    fp->_file = -1;             /* no file */
    /*  fp->_cookie = <any>; *//* caller sets cookie, _read/_write etc */
    fp->_ub._base = NULL;       /* no ungetc buffer */
    fp->_ub._size = 0;
    fp->_lb._base = NULL;       /* no line buffer */
    fp->_lb._size = 0;

    /* Mutex initialization */
    memcpy(&fp->lock, &lMutexInitializer, sizeof(fp->lock));

    if ((f = open(file, oflags, 0666)) < 0)
    {
        fp->_flags = 0;         /* release */
        return (NULL);
    }

    fp->_file = f;
    fp->_flags = flags;
    fp->_cookie = fp;
    fp->_read = __sNDSread;
    fp->_write = __sNDSwrite;
    fp->_seek = __sNDSseek;
    fp->_close = __sNDSclose;

    /*
     * When opening in append mode, even though we use O_APPEND,
     * we need to seek to the end so that ftell() gets the right
     * answer.  If the user then alters the seek pointer, or
     * the file extends, this will fail, but there is not much
     * we can do about this.  (We could set __SAPP and check in
     * fseek and ftell.)
     */
    if (oflags & O_APPEND)
        (void)__sNDSseek((void *)fp, (NDSfpos_t) 0, SEEK_END);

    ListInsertItem((void*) fp);

    return ((FILE*)fp);
}
