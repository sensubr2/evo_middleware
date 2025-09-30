#if defined (_HAVE_LONG_LONG)
#include <nds/xstd_native64bit.h>
#else
#include <nds/xstd_noNative64bit.h>
#endif

#include <unistd.h>
#include <fcntl.h>
#if defined (_STORAGE_LINUX)
#include <linux/unistd.h>
#endif
#include <stdio.h>
#include <errno.h>
#include <string.h>

#define BREAK

int tst_xseek(void);
int tst_xstat(void);
int tst_xtruncate(void);
#ifdef BREAK
#if defined (_STORAGE_WIN32)
void __stdcall DebugBreak(void);
#endif
#endif

int main(int argc, char *argv[])
{
    int ret;

    printf("**** TEST STORAGE HELPER ****\n");
#ifdef BREAK
#if defined (_STORAGE_WIN32)
    DebugBreak();
#endif 
#endif

#if (defined (_STORAGE_BSD) || defined (_STORAGE_WIN32))
    argc = 2;
#endif

    if (argc < 2)
    {
        printf("storage_helper_test: trop peu de arguments\n");
        return(-1);
    }

#if (defined (_STORAGE_BSD) || defined (_STORAGE_WIN32))
    argv[1] = "xmount";
#endif

    if (!(strcmp(argv[1], "xseek")))
    {
        ret = tst_xseek();
        if (ret < 0)
            return(-1);
    }

    if (!(strcmp(argv[1], "xstat")))
    {
        ret = tst_xstat();
        if (ret < 0)
            return(-1);
    }

    if (!(strcmp(argv[1], "xftruncate")))
    {
        ret = tst_xftruncate();
        if (ret < 0)
            return(-1);
    }

    if (!(strcmp(argv[1], "mount")))
    {
        ret = tst_mount();
        if (ret < 0)
            return(-1);
    }
    return(0);
}
