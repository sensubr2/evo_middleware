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
#include <errno.h>

int tst_xstat(void);

int tst_xstat(void)
{
    int fd;
    int ret;
    XStoreFileInfo buffer;

    fd = open("/tmp/toto.txt", O_CREAT|O_RDWR);
    if (fd < 0)
    {
        printf("open failed, fd = %d, errno = %d\n", fd, errno);
        return(-1);
    }

    ret = xstat("/tmp/toto.txt", &buffer);
    if (ret < 0)
    {
        printf("xstat failed, ret = %d, errno = %d\n", ret, errno);
        return(-1);
    }
    printf("st_size (xstat) = %d\n", buffer.st_size);

    ret = xfstat(fd, &buffer);
    if (ret < 0)
    {
        printf("xfstat failed, ret = %d, errno = %d\n", ret, errno);
        return(-1);
    }
    printf("st_size (xfstat) = %d\n", buffer.st_size);

    return(0);
}
