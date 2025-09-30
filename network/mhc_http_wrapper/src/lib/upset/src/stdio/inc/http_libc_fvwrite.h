
#ifndef _HTTP_LIBC_FVWRITE_H_
#define _HTTP_LIBC_FVWRITE_H_

/*
 * I/O descriptors for __sHTTP_LIBC_fvwrite().
 */
struct __sHTTP_LIBC_iov
{
    void *iov_base;
    size_t iov_len;
};
struct __sHTTP_LIBC_uio
{
    struct __sHTTP_LIBC_iov *uio_iov;
    int uio_iovcnt;
    int uio_resid;
};

extern int __sHTTP_LIBC_fvwrite(HTTP_LIBC_FILE *, struct __sHTTP_LIBC_uio *);

#endif /* _HTTP_LIBC_FVWRITE_H_ */

