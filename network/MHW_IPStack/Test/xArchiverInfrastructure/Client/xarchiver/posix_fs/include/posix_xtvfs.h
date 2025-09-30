#pragma once

#include <posix_errno.h>
#include <posix_file_control.h>

#ifdef  __cplusplus
extern "C" {
#endif

#define MAX_FILE_NAME_LENGTH 255

#define XTV_FUN(fname)	xar_##fname

int XTV_FUN(open)(const char *filename, int oflag);
int XTV_FUN(close)(int handle);

int XTV_FUN(read)(int handle, void *buffer, unsigned int count);
int XTV_FUN(write)(int handle, const void *buffer, unsigned int count);

//TODO: temporary hack
#undef __int64
#define __int64    long
#undef _atoi64
#define _atoi64(s)    strtol((s), 0, 10)

__int64 XTV_FUN(lseek)(int handle, __int64 offset, int origin);
__int64 XTV_FUN(tell)(int handle);
int XTV_FUN(eof)(int handle);

#ifdef OVERRIDE_STD_CALLS

#define open         XTV_FUN(open)
#define close        XTV_FUN(close)
#define read         XTV_FUN(read)
#define write        XTV_FUN(write)
#define lseek        XTV_FUN(lseek)
#define tell         XTV_FUN(tell)
#define eof          XTV_FUN(eof)

#endif /* OVERRIDE_STD_CALLS */

#ifdef  __cplusplus
}
#endif

