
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
#endif         /* LIBC_SCCS and not lint */
#include <pthread.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

#include <limits.h>

#include "http_libc_stdio.h"
#include "http_libc_local.h"
#include "http_libc_list.h"
#include "http_libc_fvwrite.h"

/*
 * Small standard I/O/seek/close functions.
 * These maintain the `known seek offset' for seek optimisation.
 */
int
__sHTTP_LIBC_read(cookie, buf, n)
	void *cookie;
	char *buf;
	int n;
{
	HTTP_LIBC_FILE *fp = cookie;
	int ret;

	ret = read(fp->_file, buf, (size_t)n);
	/* if the read succeeded, update the current offset */
	if (ret >= 0)
		fp->_offset += ret;
	else
		fp->_flags &= ~__SOFF;	/* paranoia */
	return (ret);
}

int
__sHTTP_LIBC_write(cookie, buf, n)
	void *cookie;
	char const *buf;
	int n;
{
	HTTP_LIBC_FILE *fp = cookie;

	if (fp->_flags & __SAPP)
		(void) lseek(fp->_file, (off_t)0, SEEK_END);
	fp->_flags &= ~__SOFF;	/* in case FAPPEND mode is set */
	return (write(fp->_file, buf, (size_t)n));
}

HTTP_LIBC_fpos_t
__sHTTP_LIBC_seek(cookie, offset, whence)
	void *cookie;
	HTTP_LIBC_fpos_t offset;
	int whence;
{
	HTTP_LIBC_FILE *fp = cookie;
	off_t ret;

	ret = lseek(fp->_file, (off_t)offset, whence);
	if (ret == -1)
		fp->_flags &= ~__SOFF;
	else {
		fp->_flags |= __SOFF;
		fp->_offset = ret;
	}
	return ((HTTP_LIBC_fpos_t) ret);
}

int
__sHTTP_LIBC_close(cookie)
	void *cookie;
{

	return (close(((HTTP_LIBC_FILE *)cookie)->_file));
}


HTTP_LIBC_FILE __sHTTP_LIBC_stdin = {
    NULL,
    0,
    0,
    __SRD,
    STDIN_FILENO,
    {NULL, 0},
    0,
    &__sHTTP_LIBC_stdin,
    __sHTTP_LIBC_close,
    __sHTTP_LIBC_read,
    __sHTTP_LIBC_seek,
    __sHTTP_LIBC_write,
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

HTTP_LIBC_FILE __sHTTP_LIBC_stdout = {
    NULL,
    0,
    0,
    __SWR,
    STDOUT_FILENO,
    {NULL, 0},
    0,
    &__sHTTP_LIBC_stdout,
    __sHTTP_LIBC_close,
    __sHTTP_LIBC_read,
    __sHTTP_LIBC_seek,
    __sHTTP_LIBC_write,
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

HTTP_LIBC_FILE __sHTTP_LIBC_stderr = {
    NULL,
    0,
    0,
    __SWR,
    STDERR_FILENO,
    {NULL, 0},
    0,
    &__sHTTP_LIBC_stderr,
    __sHTTP_LIBC_close,
    __sHTTP_LIBC_read,
    __sHTTP_LIBC_seek,
    __sHTTP_LIBC_write,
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

/*extern size_t HTTP_LIBC_fread(void *buf, size_t size, size_t count, FILE * fpi);
extern size_t HTTP_LIBC_fwrite(const void *buf, size_t size, size_t count, FILE *fpi);
*/


FILE   *HTTP_LIBC_fopen(file, mode)
const char *file;
const char *mode;
{
    HTTP_LIBC_FILE *fp;
    int     f;
    int     flags, oflags;

    if ((flags = __sHTTP_LIBC_flags(mode, &oflags)) == 0)
        return (NULL);

    /* Allocate the main structure */
    fp = malloc(sizeof(HTTP_LIBC_FILE));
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
    /* fp->_cookie = <any>; *//* caller sets cookie, _read/_write etc */
    fp->_ub._base = NULL;       /* no ungetc buffer */
    fp->_ub._size = 0;
    fp->_lb._base = NULL;       /* no line buffer */
    fp->_lb._size = 0;

    /* Mutex initialization */
    (void) pthread_mutex_init(&fp->lock, NULL);

    if ((f = open(file, oflags, 0666)) < 0)
    {
        fp->_flags = 0;         /* release */
        return (NULL);
    }

    fp->_file = f;
    fp->_flags = flags;
    fp->_cookie = fp;
    fp->_read = __sHTTP_LIBC_read;
    fp->_write = __sHTTP_LIBC_write;
    fp->_seek = __sHTTP_LIBC_seek;
    fp->_close = __sHTTP_LIBC_close;

    /* 
     * When opening in append mode, even though we use O_APPEND,
     * we need to seek to the end so that ftell() gets the right
     * answer.  If the user then alters the seek pointer, or
     * the file extends, this will fail, but there is not much
     * we can do about this.  (We could set __SAPP and check in
     * fseek and ftell.)
     */
    if (oflags & O_APPEND)
        (void) __sHTTP_LIBC_seek((void *) fp, (HTTP_LIBC_fpos_t) 0, SEEK_END);

    HTTP_LIBC_ListInsertItem((void *) fp);

    return ((FILE *) fp);
}


size_t HTTP_LIBC_fread(buf, size, count, fpi)
void *buf;
size_t size, count;
FILE *fpi;
{
    size_t resid;
    char *p;
    int r;
    size_t total;
    HTTP_LIBC_FILE *fp;

    fp = (HTTP_LIBC_FILE *) fpi;
    if (fp == NULL)
    {
        return (0);
    }

    /*
     * The ANSI standard requires a return value of 0 for a count
     * or a size of 0.  Peculiarily, it imposes no such requirements
     * on fwrite; it only requires fread to be broken.
     */
    if ((resid = count * size) == 0)
        return (0);

    FLOCKFILE(fp);

    if (fp->_r < 0)
        fp->_r = 0;

    total = resid;
    p = buf;

    while (resid > (r = fp->_r))
    {
        (void)memcpy((void *)p, (void *)fp->_p, (size_t) r);
        fp->_p += r;
        /* fp->_r = 0 ... done in __sHTTP_LIBC_refill */
        p += r;
        resid -= r;
        if (__sHTTP_LIBC_refill(fp))
        {
            /* no more input: return partial result */
            FUNLOCKFILE(fp);
            return ((total - resid) / size);
        }
    }

    (void)memcpy((void *)p, (void *)fp->_p, resid);
    fp->_r -= resid;
    fp->_p += resid;

    FUNLOCKFILE(fp);

    return (count);
}
/*
 * Write `count' objects (each size `size') from memory to the given file.
 * Return the number of whole objects written.
 */
size_t HTTP_LIBC_fwrite(buf, size, count, fpi)
const void *buf;
size_t size, count;
FILE *fpi;
{
    size_t n;
    struct __sHTTP_LIBC_uio uio;
    struct __sHTTP_LIBC_iov iov;
    HTTP_LIBC_FILE *fp;

    fp = (HTTP_LIBC_FILE *) fpi;
    if (fp == NULL)
    {
        return (0);
    }

    iov.iov_base = (void *)buf;
    uio.uio_resid = iov.iov_len = n = count * size;
    uio.uio_iov = &iov;
    uio.uio_iovcnt = 1;

    FLOCKFILE(fp);

    /*
     * The usual case is success (__sHTTP_LIBC_fvwrite returns 0);
     * skip the divide if this happens, since divides are
     * generally slow and since this occurs whenever size==0.
     */
    if (__sHTTP_LIBC_fvwrite(fp, &uio) != 0)
        count = (n - uio.uio_resid) / size;

    FUNLOCKFILE(fp);

    return (count);
}


int HTTP_LIBC_fclose(fpi)
FILE *fpi;
{
    int     r;
    HTTP_LIBC_FILE *fp;

    fp = (HTTP_LIBC_FILE *) fpi;
    if (fp == NULL)
    {
        errno = EBADF;
        return (EOF);
    }

    if (fp->_flags == 0)
    {                           /* not open! */
        errno = EBADF;
        return (EOF);
    }

    FLOCKFILE(fp);

#if 0
    r = fp->_flags & __SWR ? __sHTTP_LIBC_flush(fp) : 0;
#else
    r = 0;
#endif    

    if (fp->_close != NULL && (*fp->_close) (fp->_cookie) < 0)
        r = EOF;

    if (fp->_flags & __SMBF)
    {
        if (fp->_bf._base != NULL)
            free(fp->_bf._base);
    }

    if (HASUB(fp))
        FREEUB(fp);

    if (HASLB(fp))
        FREELB(fp);

    fp->_r = fp->_w = 0;        /* Mess up if reaccessed. */
    fp->_flags = 0;             /* Release this FILE for reuse. */

    FUNLOCKFILE(fp);

    if ((fp->_file != STDIN_FILENO) && (fp->_file != STDOUT_FILENO) && (fp->_file != STDERR_FILENO))
    {
        (void) pthread_mutex_destroy(&fp->lock);
    }

    fp->_file = -1;

    /* Deallocate the FILE structure */
    HTTP_LIBC_ListRemoveItem((void *) fp);

    /* TODO : Deallocate the read/write buffer ??? */

    return (r);
}


/*
 * Read at most n-1 characters from the given file.
 * Stop when a newline has been read, or the count runs out.
 * Return first argument, or NULL if no characters were read.
 */
char *HTTP_LIBC_fgets(buf, n, fpi)
char *buf;
int n;
FILE *fpi;
{
    size_t len;
    char *s;
    unsigned char *p, *t;
    HTTP_LIBC_FILE *fp;

    fp = (HTTP_LIBC_FILE *) fpi;
    if (fp == NULL)
        return (NULL);

    if (n <= 0)                 /* sanity check */
        return (NULL);

    FLOCKFILE(fp);

    s = buf;
    n--;                        /* leave space for NUL */

    while (n != 0)
    {
        /*
         * If the buffer is empty, refill it.
         */
        if ((len = fp->_r) == 0)
        {
            if (__sHTTP_LIBC_refill(fp))
            {
                /* EOF/error: stop with partial or no line */
                if (s == buf)
                {
                    FUNLOCKFILE(fp);
                    return (NULL);
                }
                break;
            }
            len = fp->_r;
        }
        p = fp->_p;

        /*
         * Scan through at most n bytes of the current buffer,
         * looking for '\n'.  If found, copy up to and including
         * newline, and stop.  Otherwise, copy entire chunk
         * and loop.
         */
        if (len > n)
            len = n;
        t = (void *)NDS_HTTP_memchr((void *)p, '\n', len);
        if (t != NULL)
        {
            len = ++t - p;
            fp->_r -= len;
            fp->_p = t;
            (void)memcpy((void *)s, (void *)p, len);
            s[len] = 0;
            FUNLOCKFILE(fp);
            return (buf);
        }
        fp->_r -= len;
        fp->_p += len;
        (void)memcpy((void *)s, (void *)p, len);
        s += len;
        n -= len;
    }
    *s = 0;
    FUNLOCKFILE(fp);
    return (buf);
}


void *HTTP_LIBC_reallocf(void *ptr, size_t size)
{
    void *nptr;

    nptr = realloc(ptr, size);
    if (!nptr && ptr)
        free(ptr);
    return (nptr);
}
/*
 * Write the given string to the given file.
 */
int HTTP_LIBC_fputs(s, fpi)
const char *s;
FILE *fpi;
{
    int retval;
    struct __sHTTP_LIBC_uio uio;
    struct __sHTTP_LIBC_iov iov;
    HTTP_LIBC_FILE *fp;

    fp = (HTTP_LIBC_FILE *) fpi;
    if (fp == NULL)
    {
        return (EOF);
    }

    iov.iov_base = (void *)s;
    iov.iov_len = uio.uio_resid = strlen(s);
    uio.uio_iov = &iov;
    uio.uio_iovcnt = 1;

    FLOCKFILE(fp);

    retval = __sHTTP_LIBC_fvwrite(fp, &uio);

    FUNLOCKFILE(fp);

    return (retval);
}
int HTTP_LIBC_fputc(c, fpi)
int c;
FILE *fpi;
{
    int retval;
    HTTP_LIBC_FILE *fp;

    fp = (HTTP_LIBC_FILE *) fpi;
    if (fp == NULL)
    {
        return (EOF);
    }

    FLOCKFILE(fp);

    if (--fp->_w >= 0 || (fp->_w >= fp->_lbfsize && (char)c != '\n'))
      retval = (*fp->_p++ = c);
    else
      retval = (__sHTTP_LIBC_wbuf(c, fp));

    FUNLOCKFILE(fp);

    return (retval);
}


int HTTP_LIBC_ferror(fpi)
FILE *fpi;
{
  HTTP_LIBC_FILE *fp;

    fp = (HTTP_LIBC_FILE *) fpi;
    if (fp == NULL)
    {
        errno = EBADF;
        return (EOF);
    }
    
    return (((fp)->_flags & __SERR) != 0);
}

int HTTP_LIBC_feof(fpi)
FILE *fpi;
{
    HTTP_LIBC_FILE *fp;

    fp = (HTTP_LIBC_FILE *) fpi;
    if (fp == NULL)
    {
        errno = EBADF;
        return (EOF);
    }

    return ((fp->_flags & __SEOF) != 0);
}


#define	POS_ERR	(-(HTTP_LIBC_fpos_t)1)

int HTTP_LIBC_fseek(fpi, offset, whence)
FILE *fpi;
long offset;
int whence;
{
  return (HTTP_LIBC_fseeko(fpi, (off_t) offset, whence));
}

/*
 * Seek the given file to the given offset.
 * `Whence' must be one of the three SEEK_* macros.
 */
int HTTP_LIBC_fseeko(fpi, offset, whence)
FILE *fpi;
off_t offset;
int whence;
{
    HTTP_LIBC_fpos_t(*seekfn) (void *, HTTP_LIBC_fpos_t, int);
    HTTP_LIBC_fpos_t target, curoff;
    size_t n;
    struct stat st;
    int havepos;
    HTTP_LIBC_FILE *fp;

    fp = (HTTP_LIBC_FILE *) fpi;
    if (fp == NULL)
    {
        errno = EBADF;
        return (EOF);
    }

#ifdef _REMOVED_JD_
    /* make sure stdio is set up */
    if (!__sdidinit)
        __sinit();
#endif

    FLOCKFILE(fp);
    /*
     * Have to be able to seek.
     */
    if ((seekfn = fp->_seek) == NULL)
    {
        errno = ESPIPE;         /* historic practice */
        FUNLOCKFILE(fp);
        return (EOF);
    }

    /*
     * Change any SEEK_CUR to SEEK_SET, and check `whence' argument.
     * After this, whence is either SEEK_SET or SEEK_END.
     */
    switch (whence)
    {

    case SEEK_CUR:
        /*
         * In order to seek relative to the current stream offset,
         * we have to first find the current stream offset a la
         * ftell (see ftell for details).
         */
        if (fp->_flags & __SOFF)
            curoff = fp->_offset;
        else
        {
            curoff = (*seekfn) (fp->_cookie, (HTTP_LIBC_fpos_t) 0, SEEK_CUR);
            if (curoff == -1)
            {
                FUNLOCKFILE(fp);
                return (EOF);
            }
        }
        if (fp->_flags & __SRD)
        {
            curoff -= fp->_r;
            if (HASUB(fp))
                curoff -= fp->_ur;
        }
        else if (fp->_flags & __SWR && fp->_p != NULL)
            curoff += fp->_p - fp->_bf._base;

        offset += curoff;
        whence = SEEK_SET;
        havepos = 1;
        break;

    case SEEK_SET:
    case SEEK_END:
        curoff = 0;             /* XXX just to keep gcc quiet */
        havepos = 0;
        break;

    default:
        errno = EINVAL;
        FUNLOCKFILE(fp);
        return (EOF);
    }

    /*
     * Can only optimise if:
     *      reading (and not reading-and-writing);
     *      not unbuffered; and
     *      this is a `regular' Unix file (and hence seekfn==__sHTTP_LIBC_seek).
     * We must check __NBF first, because it is possible to have __NBF
     * and __SOPT both set.
     */
    if (fp->_bf._base == NULL)
        __sHTTP_LIBC_makebuf(fp);
    if (fp->_flags & (__SWR | __SRW | __SNBF | __SNPT))
        goto dumb;
    if ((fp->_flags & __SOPT) == 0)
    {
        if (seekfn != __sHTTP_LIBC_seek || fp->_file < 0 || fstat(fp->_file, &st) || (st.st_mode & S_IFMT) != S_IFREG)
        {
            fp->_flags |= __SNPT;
            goto dumb;
        }
        fp->_blksize = (int) st.st_blksize;
        fp->_flags |= __SOPT;
    }

    /*
     * We are reading; we can try to optimise.
     * Figure out where we are going and where we are now.
     */
    if (whence == SEEK_SET)
        target = offset;
    else
    {
        if (fstat(fp->_file, &st))
            goto dumb;
        target = st.st_size + offset;
    }

    if (!havepos)
    {
        if (fp->_flags & __SOFF)
            curoff = fp->_offset;
        else
        {
            curoff = (*seekfn) (fp->_cookie, (HTTP_LIBC_fpos_t) 0, SEEK_CUR);
            if (curoff == POS_ERR)
                goto dumb;
        }
        curoff -= fp->_r;
        if (HASUB(fp))
            curoff -= fp->_ur;
    }

    /*
     * Compute the number of bytes in the input buffer (pretending
     * that any ungetc() input has been discarded).  Adjust current
     * offset backwards by this count so that it represents the
     * file offset for the first byte in the current input buffer.
     */
    if (HASUB(fp))
    {
        curoff += fp->_r;       /* kill off ungetc */
        n = fp->_up - fp->_bf._base;
        curoff -= n;
        n += fp->_ur;
    }
    else
    {
        n = fp->_p - fp->_bf._base;
        curoff -= n;
        n += fp->_r;
    }

    /*
     * If the target offset is within the current buffer,
     * simply adjust the pointers, clear EOF, undo ungetc(),
     * and return.  (If the buffer was modified, we have to
     * skip this; see fgetln.c.)
     */
    if ((fp->_flags & __SMOD) == 0 && target >= curoff && target < curoff + n)
    {
        int o = target - curoff;

        fp->_p = fp->_bf._base + o;
        fp->_r = n - o;
        if (HASUB(fp))
            FREEUB(fp);
        fp->_flags &= ~__SEOF;
        FUNLOCKFILE(fp);
        return (0);
    }

    /*
     * The place we want to get to is not within the current buffer,
     * but we can still be kind to the kernel copyout mechanism.
     * By aligning the file offset to a block boundary, we can let
     * the kernel use the VM hardware to map pages instead of
     * copying bytes laboriously.  Using a block boundary also
     * ensures that we only read one block, rather than two.
     */
    curoff = target & ~(fp->_blksize - 1);
    if ((*seekfn) (fp->_cookie, curoff, SEEK_SET) == POS_ERR)
        goto dumb;
    fp->_r = 0;
    fp->_p = fp->_bf._base;
    if (HASUB(fp))
        FREEUB(fp);
    fp->_flags &= ~__SEOF;
    n = target - curoff;
    if (n)
    {
        if (__sHTTP_LIBC_refill(fp) || fp->_r < n)
            goto dumb;
        fp->_p += n;
        fp->_r -= n;
    }
    FUNLOCKFILE(fp);
    return (0);

    /*
     * We get here if we cannot optimise the seek ... just
     * do it.  Allow the seek function to change fp->_bf._base.
     */
  dumb:
    if (__sHTTP_LIBC_flush(fp) || (*seekfn) (fp->_cookie, (HTTP_LIBC_fpos_t) offset, whence) == POS_ERR)
    {
        FUNLOCKFILE(fp);
        return (EOF);
    }
    /* success: clear EOF indicator and discard ungetc() data */
    if (HASUB(fp))
        FREEUB(fp);
    fp->_p = fp->_bf._base;
    fp->_r = 0;
    /* fp->_w = 0; *//* unnecessary (I think...) */
    fp->_flags &= ~__SEOF;
    FUNLOCKFILE(fp);
    return (0);
}


/* Flush a single file, or (if fp is NULL) all files.  */
int HTTP_LIBC_fflush(fpi)
FILE *fpi;
{
    int retval;
    HTTP_LIBC_FILE *fp;

    fp = (HTTP_LIBC_FILE *) fpi;
    if (fp == NULL)
    {
        return (EOF);
    }

#ifdef _REMOVED_JD_
    if (fp == NULL)
        return (_HTTP_LIBC_fwalk(__sHTTP_LIBC_flush));
#else
    __sHTTP_LIBC_flush(fp);
#endif

    FLOCKFILE(fp);

    if ((fp->_flags & (__SWR | __SRW)) == 0)
    {
        errno = EBADF;
        retval = EOF;
    }
    else
    {
        retval = __sHTTP_LIBC_flush(fp);
    }

    FUNLOCKFILE(fp);

    return (retval);
}

int __sHTTP_LIBC_flush(fp)
HTTP_LIBC_FILE *fp;
{
    unsigned char *p;
    int n, t;

    t = fp->_flags;
    if ((t & __SWR) == 0)
        return (0);

    if ((p = fp->_bf._base) == NULL)
        return (0);

    n = fp->_p - p;             /* write this much */

    /*
     * Set these immediately to avoid problems with longjmp and to allow
     * exchange buffering (via setvbuf) in user write function.
     */
    fp->_p = p;
    fp->_w = t & (__SLBF | __SNBF) ? 0 : fp->_bf._size;

    for (; n > 0; n -= t, p += t)
    {
        t = (*fp->_write) (fp->_cookie, (char *)p, n);
        if (t <= 0)
        {
            fp->_flags |= __SERR;
            return (EOF);
        }
    }
    return (0);
}


/*
 * standard ftell function.
 */
long HTTP_LIBC_ftell(fp)
register FILE *fp;
{
    register off_t rv;

    rv = HTTP_LIBC_ftello(fp);
    if ((long) rv != rv)
    {
        errno = EOVERFLOW;
        return (-1);
    }
    return (rv);
}

/*
 * ftello: return current offset.
 */
off_t HTTP_LIBC_ftello(fpi)
register FILE *fpi;
{
    register HTTP_LIBC_FILE * fp = (HTTP_LIBC_FILE *) fpi;
    register HTTP_LIBC_fpos_t pos;

    if (fp->_seek == NULL)
    {
        errno = ESPIPE;         /* historic practice */
        return (off_t)(-1L);
    }

    FLOCKFILE(fp);
    /* 
     * Find offset of underlying I/O object, then
     * adjust for buffered bytes.
     */
    if (fp->_flags & __SOFF)
        pos = fp->_offset;
    else
    {
        pos = (*fp->_seek) (fp->_cookie, (HTTP_LIBC_fpos_t) 0, SEEK_CUR);
        if (pos == -1)
        {
            FUNLOCKFILE(fp);
            return (pos);
        }
    }
    if (fp->_flags & __SRD)
    {
        /* 
         * Reading.  Any unread characters (including
         * those from ungetc) cause the position to be
         * smaller than that in the underlying object.
         */
        pos -= fp->_r;
        if (HASUB(fp))
            pos -= fp->_ur;
    }
    else if (fp->_flags & __SWR && fp->_p != NULL)
    {
        /* 
         * Writing.  Any buffered characters cause the
         * position to be greater than that in the
         * underlying object.
         */
        pos += fp->_p - fp->_bf._base;
    }
    FUNLOCKFILE(fp);
    return (pos);
}


FILE *HTTP_fopen(const char *path, const char *mode)
{
    /* printf("fopen called: path=%s\n",path); */
    return HTTP_LIBC_fopen(path,mode);
}
int HTTP_fread(void *ptr, int size, int nmemb, FILE *stream)
{
    /* printf("fread called\n"); */
    return HTTP_LIBC_fread(ptr,size,nmemb,stream);
}

int HTTP_fwrite(const void  *ptr, int size, int nmemb, FILE *stream)
{
    int l_size=size;
    
    /*printf("fwrite called (fd=%d,size=%d,val='%s')\n---\n",(int)g_fd,size,ptr);*/
    l_size= HTTP_LIBC_fwrite(ptr,size,nmemb,stream);
    HTTP_LIBC_fflush(stream);
    /*printf("---\n");*/
    return l_size;
#if 0
    char    *l_ptr=(char *)ptr;
    printf("fwrite called (fd=%d,size=%d)\n",(int)g_fd,size);
    for( ;l_size>0; l_size--)
    {
        if (isprint(*l_ptr))
        {
            printf("%c",*l_ptr);
        }
        else
        {
            printf(".");
        }
        l_ptr++;
    }
    printf("\n");
    return size;
#endif
}

extern int HTTP_LIBC_fclose(FILE *fpi);
int HTTP_fclose (FILE *stream)
{
    /*printf("fclose called\n");
    return 0;*/
    return HTTP_LIBC_fclose(stream);
}

extern int HTTP_LIBC_ferror(FILE *fpi);
int HTTP_ferror (FILE *stream)
{
    /*printf("ferror called\n");
    return 0;*/
    return HTTP_LIBC_ferror(stream);
}

extern int HTTP_LIBC_fseek(FILE *fpi, long offset, int whence);
int HTTP_fseek (FILE *stream, long offset, int whence)
{
    /*printf("fseek called\n");
    return 0;*/
    return HTTP_LIBC_fseek(stream,offset,whence);

}
extern int HTTP_LIBC_feof(FILE *fpi);
int HTTP_feof (FILE *stream)
{
    /*printf("feof called\n");
    return 0;*/
    return HTTP_LIBC_feof(stream);
}

extern long HTTP_LIBC_ftell(register FILE *fp);
long HTTP_ftell (FILE *stream)
{
    /*printf("ftell called\n");
    return 0;*/
    return HTTP_LIBC_ftell(stream);
}

extern int HTTP_LIBC_fflush(FILE *fpi);
int HTTP_fflush (FILE *flux)
{
    /*printf("fflush called\n");
    return 0;*/
    return HTTP_LIBC_fflush(flux);
}

extern char *HTTP_LIBC_fgets(char *buf, int n, FILE *fpi);
char * HTTP_fgets (char * s, int size, FILE * stream)
{
    /*printf("fgets called\n");
    return "GH !!!";*/
    return HTTP_LIBC_fgets(s,size,stream);
}
extern int HTTP_LIBC_fputs (const char *s, FILE *stream);
int HTTP_fputs (const char *s, FILE *stream)
{
    /*printf("fputs called\n");
    return "GH !!!";*/
    return HTTP_LIBC_fputs(s,stream);
}
extern int HTTP_LIBC_fputc (int c, FILE *stream);
int HTTP_fputc (int c, FILE *stream){
    /*printf("fputc called\n");
    return "GH !!!";*/
    return HTTP_LIBC_fputc(c,stream);
}
FILE * HTTP_get_stdin(void)
{
    return (FILE *)&__sHTTP_LIBC_stdin;
}

FILE * HTTP_get_stdout(void)
{
    return (FILE *)&__sHTTP_LIBC_stdout;
}

FILE * HTTP_get_stderr(void)
{
    return (FILE *)&__sHTTP_LIBC_stderr;
}



/*
 * Return the (stdio) flags for a given mode.  Store the flags
 * to be passed to an open() syscall through *optr.
 * Return 0 on error.
 */
int __sHTTP_LIBC_flags(mode, optr)
const char *mode;
int *optr;
{
    int ret, m, o;

    switch (*mode++)
    {

    case 'r':                  /* open for reading */
        ret = __SRD;
        m = O_RDONLY;
        o = 0;
        break;

    case 'w':                  /* open for writing */
        ret = __SWR;
        m = O_WRONLY;
        o = O_CREAT | O_TRUNC;
        break;

    case 'a':                  /* open for appending */
        ret = __SWR;
        m = O_WRONLY;
        o = O_CREAT;  /* | O_APPEND;*/   /* _REMOVED_JD_ : Not supported by our open() */
        break;

    default:                   /* illegal mode */
        errno = EINVAL;
        return (0);
    }

    /* [rwa]\+ or [rwa]b\+ means read and write */
    if (*mode == '+' || (*mode == 'b' && mode[1] == '+'))
    {
        ret = __SRW;
        m = O_RDWR;
    }
    *optr = m | o;
    return (ret);
}


static int HTTP_LIBC_lflush(HTTP_LIBC_FILE *);

static int HTTP_LIBC_lflush(HTTP_LIBC_FILE * fp)
{
    if ((fp->_flags & (__SLBF | __SWR)) == (__SLBF | __SWR))
        return (__sHTTP_LIBC_flush(fp));
    return (0);
}

/*
 * Refill a stdio buffer.
 * Return EOF on eof or error, 0 otherwise.
 */
int __sHTTP_LIBC_refill(fp)
HTTP_LIBC_FILE *fp;
{
#ifdef _REMOVED_JD_
    /* make sure stdio is set up */
    if (!__sdidinit)
        __sinit();
#endif

    fp->_r = 0;                 /* largely a convenience for callers */

    /* SysV does not make this test; take it out for compatibility */
    if (fp->_flags & __SEOF)
        return (EOF);

    /* if not already reading, have to be reading and writing */
    if ((fp->_flags & __SRD) == 0)
    {
        if ((fp->_flags & __SRW) == 0)
        {
            errno = EBADF;
            fp->_flags |= __SERR;
            return (EOF);
        }
        /* switch to reading */
        if (fp->_flags & __SWR)
        {
            if (__sHTTP_LIBC_flush(fp))
                return (EOF);
            fp->_flags &= ~__SWR;
            fp->_w = 0;
            fp->_lbfsize = 0;
        }
        fp->_flags |= __SRD;
    }
    else
    {
        /*
         * We were reading.  If there is an ungetc buffer,
         * we must have been reading from that.  Drop it,
         * restoring the previous buffer (if any).  If there
         * is anything in that buffer, return.
         */
        if (HASUB(fp))
        {
            FREEUB(fp);
            if ((fp->_r = fp->_ur) != 0)
            {
                fp->_p = fp->_up;
                return (0);
            }
        }
    }

    if (fp->_bf._base == NULL)
        __sHTTP_LIBC_makebuf(fp);

    /*
     * Before reading from a line buffered or unbuffered file,
     * flush all line buffered output files, per the ANSI C
     * standard.
     */
#ifdef _REMOVED_JD_
    if (fp->_flags & (__SLBF | __SNBF))
        (void)_HTTP_LIBC_fwalk(HTTP_LIBC_lflush);
#else
    HTTP_LIBC_lflush(fp);
#endif

    fp->_p = fp->_bf._base;
    fp->_r = (*fp->_read) (fp->_cookie, (char *)fp->_p, fp->_bf._size);
    fp->_flags &= ~__SMOD;      /* buffer contents are again pristine */

    if (fp->_r <= 0)
    {
        if (fp->_r == 0)
            fp->_flags |= __SEOF;
        else
        {
            fp->_r = 0;
            fp->_flags |= __SERR;
        }
        return (EOF);
    }

    return (0);
}
/*
 * Write some memory regions.  Return zero on success, EOF on error.
 *
 * This routine is large and unsightly, but most of the ugliness due
 * to the three different kinds of output buffering is handled here.
 */
int __sHTTP_LIBC_fvwrite(fp, uio)
HTTP_LIBC_FILE *fp;
struct __sHTTP_LIBC_uio *uio;
{
    size_t len;
    char *p;
    struct __sHTTP_LIBC_iov *iov;
    int w, s;
    char *nl;
    int nlknown, nldist;

    if ((len = uio->uio_resid) == 0)
        return (0);
    /* make sure we can write */
    if (cantwrite(fp))
        return (EOF);

#define	MIN(a, b) ((a) < (b) ? (a) : (b))
#define	COPY(n)	  (void)memcpy((void *)fp->_p, (void *)p, (size_t)(n))

    iov = uio->uio_iov;
    p = iov->iov_base;
    len = iov->iov_len;
    iov++;
#define GETIOV(extra_work) \
	while (len == 0) { \
		extra_work; \
		p = iov->iov_base; \
		len = iov->iov_len; \
		iov++; \
	}
    if (fp->_flags & __SNBF)
    {
        /*
         * Unbuffered: write up to BUFSIZ bytes at a time.
         */
        do
        {
            GETIOV(;
                );
            w = (*fp->_write) (fp->_cookie, p, MIN(len, BUFSIZ));
            if (w <= 0)
                goto err;
            p += w;
            len -= w;
        }
        while ((uio->uio_resid -= w) != 0);
    }
    else if ((fp->_flags & __SLBF) == 0)
    {
        /*
         * Fully buffered: fill partially full buffer, if any,
         * and then flush.  If there is no partial buffer, write
         * one _bf._size byte chunk directly (without copying).
         *
         * String output is a special case: write as many bytes
         * as fit, but pretend we wrote everything.  This makes
         * (void) snprintf() return the number of bytes needed, rather
         * than the number used, and avoids its write function
         * (so that the write function can be invalid).
         */
        do
        {
            GETIOV(;
                );
            if ((fp->_flags & (__SALC | __SSTR)) == (__SALC | __SSTR) && fp->_w < len)
            {
                size_t blen = fp->_p - fp->_bf._base;

                /*
                 * Alloc an extra 128 bytes (+ 1 for NULL)
                 * so we don't call DIAG_CMN_Realloc(3) so often.
                 */
                fp->_w = len + 128;
                fp->_bf._size = blen + len + 128;
                fp->_bf._base = HTTP_LIBC_reallocf(fp->_bf._base, fp->_bf._size + 1);
                if (fp->_bf._base == NULL)
                    goto err;
                fp->_p = fp->_bf._base + blen;
            }
            w = fp->_w;
            if (fp->_flags & __SSTR)
            {
                if (len < w)
                    w = len;
                if (w > 0)
                {
                    COPY(w);    /* copy MIN(fp->_w,len), */
                    fp->_w -= w;
                    fp->_p += w;
                }
                w = len;        /* but pretend copied all */
            }
            else if (fp->_p > fp->_bf._base && len > w)
            {
                /* fill and flush */
                COPY(w);
                /* fp->_w -= w; *//* unneeded */
                fp->_p += w;
                if (HTTP_LIBC_fflush((FILE *) fp))
                    goto err;
            }
            else if (len >= (w = fp->_bf._size))
            {
                /* write directly */
                w = (*fp->_write) (fp->_cookie, p, w);
                if (w <= 0)
                    goto err;
            }
            else
            {
                /* fill and done */
                w = len;
                COPY(w);
                fp->_w -= w;
                fp->_p += w;
            }
            p += w;
            len -= w;
        }
        while ((uio->uio_resid -= w) != 0);
    }
    else
    {
        /*
         * Line buffered: like fully buffered, but we
         * must check for newlines.  Compute the distance
         * to the first newline (including the newline),
         * or `infinity' if there is none, then pretend
         * that the amount to write is MIN(len,nldist).
         */
        nlknown = 0;
        nldist = 0;             /* XXX just to keep gcc happy */
        do
        {
            GETIOV(nlknown = 0);
            if (!nlknown)
            {
                nl = (void *)NDS_HTTP_memchr((void *)p, '\n', len);
                nldist = nl ? nl + 1 - p : len + 1;
                nlknown = 1;
            }
            s = MIN(len, nldist);
            w = fp->_w + fp->_bf._size;
            if (fp->_p > fp->_bf._base && s > w)
            {
                COPY(w);
                /* fp->_w -= w; */
                fp->_p += w;
                if (HTTP_LIBC_fflush((FILE *) fp))
                    goto err;
            }
            else if (s >= (w = fp->_bf._size))
            {
                w = (*fp->_write) (fp->_cookie, p, w);
                if (w <= 0)
                    goto err;
            }
            else
            {
                w = s;
                COPY(w);
                fp->_w -= w;
                fp->_p += w;
            }
            if ((nldist -= w) == 0)
            {
                /* copied the newline: flush and forget */
                if (HTTP_LIBC_fflush((FILE *) fp))
                    goto err;
                nlknown = 0;
            }
            p += w;
            len -= w;
        }
        while ((uio->uio_resid -= w) != 0);
    }
    return (0);

  err:
    fp->_flags |= __SERR;
    return (EOF);
}


/*
 * Write the given character into the (probably full) buffer for
 * the given file.  Flush the buffer out if it is or becomes full,
 * or if c=='\n' and the file is line buffered.
 */
int __sHTTP_LIBC_wbuf(c, fp)
int c;
HTTP_LIBC_FILE *fp;
{
    int n;

    /*
     * In case we cannot write, or longjmp takes us out early,
     * make sure _w is 0 (if fully- or un-buffered) or -_bf._size
     * (if line buffered) so that we will get called again.
     * If we did not do this, a sufficient number of putc()
     * calls might wrap _w from negative to positive.
     */
    fp->_w = fp->_lbfsize;
    if (cantwrite(fp))
        return (EOF);
    c = (unsigned char)c;

    /*
     * If it is completely full, flush it out.  Then, in any case,
     * stuff c into the buffer.  If this causes the buffer to fill
     * completely, or if c is '\n' and the file is line buffered,
     * flush it (perhaps a second time).  The second flush will always
     * happen on unbuffered streams, where _bf._size==1; fflush()
     * guarantees that putc() will always call wbuf() by setting _w
     * to 0, so we need not do anything else.
     */
    n = fp->_p - fp->_bf._base;

    if (n >= fp->_bf._size)
    {
        if (HTTP_LIBC_fflush((FILE *) fp))
            return (EOF);
        n = 0;
    }

    fp->_w--;
    *fp->_p++ = c;

    if (++n == fp->_bf._size || (fp->_flags & __SLBF && c == '\n'))
        if (HTTP_LIBC_fflush((FILE *) fp))
            return (EOF);

    return (c);
}


/*
 * Allocate a file buffer, or switch to unbuffered I/O.
 * Per the ANSI C standard, ALL tty devices default to line buffered.
 *
 * As a side effect, we set __SOPT or __SNPT (en/dis-able fseek
 * optimisation) right after the fstat() that finds the buffer size.
 */
void __sHTTP_LIBC_makebuf(fp)
HTTP_LIBC_FILE *fp;
{
    void *p;
    int flags;
    size_t size;
    int couldbetty;

    if (fp->_flags & __SNBF)
    {
        fp->_bf._base = fp->_p = fp->_nbuf;
        fp->_bf._size = 1;
        return;
    }
    flags = __sHTTP_LIBC_whatbuf(fp, &size, &couldbetty);
    if ((p = malloc(size)) == NULL)
    {
        fp->_flags |= __SNBF;
        fp->_bf._base = fp->_p = fp->_nbuf;
        fp->_bf._size = 1;
        return;
    }
#ifdef _REMOVED_JD_   /* JD : Function to clean all created FILE - attached to a process */
    __cleanup = _cleanup;
#endif

    flags |= __SMBF;
    fp->_bf._base = fp->_p = p;
    fp->_bf._size = size;

#ifdef _REMOVED_JD_     /* JD : it is NOT a tty */
    if (couldbetty && isatty(fp->_file))
        flags |= __SLBF;
#endif

    fp->_flags |= flags;
}

/*
 * Internal routine to determine `proper' buffering for a file.
 */
int __sHTTP_LIBC_whatbuf(fp, bufsize, couldbetty)
HTTP_LIBC_FILE *fp;
size_t *bufsize;
int *couldbetty;
{
    struct stat st;

    if (fp->_file < 0 || fstat(fp->_file, &st) < 0)
    {
        *couldbetty = 0;
        *bufsize = BUFSIZ;
        return (__SNPT);
    }

    /* could be a tty if it is a character device */
    *couldbetty = (st.st_mode & S_IFMT) == S_IFCHR;
    if (st.st_blksize == 0)
    {
        *bufsize = BUFSIZ;
        return (__SNPT);
    }

    /*
     * Optimise fseek() only if it is a regular file.  (The test for
     * __sHTTP_LIBC_seek is mainly paranoia.)  It is safe to set _blksize
     * unconditionally; it will only be used if __SOPT is also set.
     */
    *bufsize = (size_t) st.st_blksize;
    fp->_blksize = (int) st.st_blksize;
    return ((st.st_mode & S_IFMT) == S_IFREG && fp->_seek == __sHTTP_LIBC_seek ? __SOPT : __SNPT);
}
int __sHTTP_LIBC_wsetup(fp)
HTTP_LIBC_FILE *fp;
{
#ifdef _REMOVED_JD_
    /* make sure stdio is set up */
    if (!__sdidinit)
        __sinit();
#endif

    /*
     * If we are not writing, we had better be reading and writing.
     */
    if ((fp->_flags & __SWR) == 0)
    {
        if ((fp->_flags & __SRW) == 0)
            return (EOF);
        if (fp->_flags & __SRD)
        {
            /* clobber any ungetc data */
            if (HASUB(fp))
                FREEUB(fp);
            fp->_flags &= ~(__SRD | __SEOF);
            fp->_r = 0;
            fp->_p = fp->_bf._base;
        }
        fp->_flags |= __SWR;
    }

    /*
     * Make a buffer if necessary, then set _w.
     */
    if (fp->_bf._base == NULL)
        __sHTTP_LIBC_makebuf(fp);
    if (fp->_flags & __SLBF)
    {
        /*
         * It is line buffered, so make _lbfsize be -_bufsize
         * for the putc() macro.  We will change _lbfsize back
         * to 0 whenever we turn off __SWR.
         */
        fp->_w = 0;
        fp->_lbfsize = -fp->_bf._size;
    }
    else
        fp->_w = fp->_flags & __SNBF ? 0 : fp->_bf._size;

    return (0);
}



static pthread_mutex_t goLockList = PTHREAD_MUTEX_INITIALIZER;
static uint8_t guiListInitialized = 0;

/*****************************************************************************/
/*** LOCAL FUNCTIONS                                                         */
/*****************************************************************************/

static void HTTP_LIBC_ListInit(void);
static void HTTP_LIBC_ListCleanAllItems(void);

/*****************************************************************************/

struct tListItem;

struct tListItem
{
    void *item;
    struct tListItem *next;
};

static struct tListItem * ptHeadList = NULL;

/*****************************************************************************/

static void HTTP_LIBC_ListCleanAllItems(void)
{
  struct tListItem *ptr, *DIAG_CMN_Freeit;
  
  HTTP_LIBC_ListInit();
  
  (void) pthread_mutex_lock(&goLockList);
  
  ptr = ptHeadList;
  while (ptr)
    {
      DIAG_CMN_Freeit = ptr;
      ptr = ptr->next;
      
      free(DIAG_CMN_Freeit->item);
      free(DIAG_CMN_Freeit);
    }
  
  (void) pthread_mutex_unlock(&goLockList);
}

/*****************************************************************************/

static void HTTP_LIBC_ListInit(void)
{
  if (guiListInitialized) return;

  guiListInitialized = 1;

  (void) pthread_mutex_init(&goLockList, NULL);  

  atexit(HTTP_LIBC_ListCleanAllItems);
}

/*****************************************************************************/
/*** PUBLIC FUNCTIONS                                                        */
/*****************************************************************************/

void HTTP_LIBC_ListRemoveItem(void *item)
{
    struct tListItem *ptr, *ptr2;
    
    HTTP_LIBC_ListInit();

    (void) pthread_mutex_lock(&goLockList);

    /* Case First item list */
    if (ptHeadList->item == item)
    {
        ptr = ptHeadList;
        ptHeadList = ptr->next;
        free(ptr->item);
        free(ptr);
        (void) pthread_mutex_unlock(&goLockList);
        return;
    }

    /* Look for the item */
    ptr = ptHeadList;
    while (ptr->next)
    {
        if (ptr->next->item == item)
        {
            ptr2 = ptr->next;
            ptr->next = ptr2->next;
            free(ptr2->item);
            free(ptr2);
            (void) pthread_mutex_unlock(&goLockList);
            return;
        }

        ptr = ptr->next;
    }

    (void) pthread_mutex_unlock(&goLockList);
}

/*****************************************************************************/

void * HTTP_LIBC_ListGetItem(void * item, int (*cmp)(void *, void *))
{
    struct tListItem *ptr = ptHeadList;

    HTTP_LIBC_ListInit();

    (void) pthread_mutex_lock(&goLockList);

    while (ptr->next)
    {
        if (cmp(item, ptr))
        {
            (void) pthread_mutex_unlock(&goLockList);
            return ptr;
        }
        else
	{
            ptr = ptr->next;
	}
    }

    (void) pthread_mutex_unlock(&goLockList);

    return NULL;

}
	

int8_t HTTP_LIBC_ListInsertItem(void *item)
{
    struct tListItem *ptr;

    HTTP_LIBC_ListInit();

    if ((ptr = malloc(sizeof(struct tListItem))) == NULL)
    {
        /* (void) fprintf(stderr, "DIAG_CMN_Malloc failed !\n"); */
        return (-1);
    }

    (void) pthread_mutex_lock(&goLockList);

    ptr->item = item;
    ptr->next = ptHeadList;
    ptHeadList = ptr;

    (void) pthread_mutex_unlock(&goLockList);

    return 0;
}

