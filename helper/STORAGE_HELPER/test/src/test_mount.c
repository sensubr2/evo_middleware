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
#include <stdlib.h>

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

int tst_mount(void);

#define BUFFERSIZE  512
#if defined (_STORAGE_LINUX)
#define TESTMOUNTPOINT  "/tmp/testmount"
#else
#define TESTMOUNTPOINT  "/testmount"
#endif

int tst_mount(void)
{
    int ret;
    XStorePartitionInfo myXStorePartitionInfo;
    XStoreMountPoint myXStoreMountPoint;
    char path[32];
    int fd;
    char * buffer_write = NULL;
    int i;
    int offset = 0;

    ret = mkdir(TESTMOUNTPOINT, 488);
    if (ret < 0)
    {
        return ret;
    }

    memset(&myXStorePartitionInfo, 0, sizeof(XStorePartitionInfo));
    memset(myXStoreMountPoint, 0, sizeof(XStoreMountPoint));

#if defined (_STORAGE_LINUX)
    myXStorePartitionInfo.device.name = "/dev/nds/nvram0";
    myXStorePartitionInfo.device.length = strlen("/dev/nds/nvram0");
    myXStorePartitionInfo.type = XSTORE_FS_MHNVRAMFS;
    sprintf(myXStoreMountPoint, TESTMOUNTPOINT);
#else
#if 0
    myXStorePartitionInfo.device.name = "/dev/nds/flash0";
    myXStorePartitionInfo.device.length = strlen("/dev/nds/flash0");
    myXStorePartitionInfo.type = XSTORE_FS_MHFFS;
    ptr = "/testmount";
    memcpy(myXStoreMountPoint, ptr, 255);
#else
    myXStorePartitionInfo.type = XSTORE_FS_MHPLUGFS;
    sprintf(myXStoreMountPoint, TESTMOUNTPOINT);
#endif
#endif

#if defined (_STORAGE_LINUX)
    ret = xstore_mount_partition(myXStoreMountPoint, &myXStorePartitionInfo, 0, &offset);
#else
    ret = xstore_mount_partition(myXStoreMountPoint, &myXStorePartitionInfo, 0, NULL);
#endif
    if (ret < 0)
    {
        rmdir(TESTMOUNTPOINT);
        return ret;
    }

    memset(path, 0, sizeof(path));
#if defined (_STORAGE_LINUX)
    /* File name for nvram do not exceed 2 characters */
    sprintf(path, TESTMOUNTPOINT);
    sprintf(path + strlen(TESTMOUNTPOINT), "/aa");
#else
    sprintf(path, TESTMOUNTPOINT);
    sprintf(path + strlen(TESTMOUNTPOINT), "/toto");
#endif

    fd = open(path, O_CREAT|O_RDWR);
    if (fd < 0)
    {
        return(fd);
    }

#if !defined (_STORAGE_LINUX)
    buffer_write = (char *)malloc(BUFFERSIZE);
    if (buffer_write == NULL)
    {
        printf("Error No more memory!\n");
        close(fd);
        return (-1);
    }

    memset(buffer_write, 0, BUFFERSIZE);
    for (i = 0 ; i < BUFFERSIZE ; i++)
    {
        buffer_write[i] = 33 + (i % 93);
    }

    ret = write(fd, buffer_write, BUFFERSIZE);
    if (ret != BUFFERSIZE)
    {
        printf("Error write!\n");
        close(fd);
        free(buffer_write);
        return (-1);
    }
#endif

    ret = close(fd);
    if (ret < 0)
    {
        free(buffer_write);
        return(ret);
    }
    free(buffer_write);

#if 0
    ret = unlink("/testmount/toto");
    if (ret < 0)
    {TESTMOUNTPOINT
        printf("Error unlink()! ret = %d, errno = %d\n", ret, errno);
    }
#endif

    ret = xstore_unmount_partition(myXStoreMountPoint, 0);
    if (ret < 0)
    {
        return ret;
    }
    rmdir(TESTMOUNTPOINT);
    return(0);
}
