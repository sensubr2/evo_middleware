#if defined (_HAVE_LONG_LONG)
#include <nds/xstd_native64bit.h>
#else
#include <nds/xstd_noNative64bit.h>
#endif
#include <nds/xstore.h>
#if defined (_STORAGE_WIN32)
#include <nds/private_xstd.h> /* a supprimer tres vite */
#endif

#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

#ifdef	_HAVE_LONG_LONG
#if !defined (_STORAGE_WIN32)
#define STORAGE_PRINTF_INT64(a) printf(" %lld\n", a); 
#define STORAGE_PRINTF_UINT64(a) printf(" %llu\n", a); 
#else
#define STORAGE_PRINTF_INT64(a) printf(" %d\n", a); 
#define STORAGE_PRINTF_UINT64(a) printf(" %u\n", a); 
#endif
#else
#define STORAGE_PRINTF_INT64(a) printf(" .high = %d, .low = %u\n", a.high, a.low);
#define STORAGE_PRINTF_UINT64(a) printf(" .high = %u, .low = %u\n", a.high, a.low);
#endif

int tst_xftruncate(void);

int tst_xftruncate(void)
{
    int fd;
    int ret;
    xoff_t length;
    XStoreFileInfo buffer;
    xint64_t a;
    char writeBuf[50];
    int i;

    fd = open("/tmp/toto.txt", O_CREAT|O_RDWR);
    if (fd < 0)
    {
        printf("open failed, fd = %d, errno = %d\n", fd, errno);
        return(-1);
    }
    for (i = 0 ; i < 50 ; i++)
    {
        writeBuf[i] = 0x41 + i%26;
    }
    ret = write(fd, writeBuf, strlen(writeBuf));
    if (ret < 0)
    {
        printf("write failed, ret = %d, errno = %d\n", ret, errno);
        return(-1);
    }

    ret = xstat("/tmp/toto.txt", &buffer);
    if (ret < 0)
    {
        printf("xstat failed, ret = %d, errno = %d\n", ret, errno);
        return(-1);
    }
    printf("file size (xstat) =");
    STORAGE_PRINTF_INT64(buffer.st_size);

#if defined(_HAVE_LONG_LONG)
    a = 5;
#else
    a = i32_to_xint64_t(0, 5);
#endif
    length = xint64_t_sub(&buffer.st_size, &a);

    ret = xftruncate(fd, length);
    if (ret < 0)
    {
        printf("xftruncate failed, ret = %d, errno = %d\n", ret, errno);
        return(-1);
    }

    ret = xfstat(fd, &buffer);
    if (ret < 0)
    {
        printf("xfstat failed, ret = %d, errno = %d\n", ret, errno);
        return(-1);
    }
    printf("file size (xfstat) =");
    STORAGE_PRINTF_INT64(buffer.st_size);

    return(0);
}
