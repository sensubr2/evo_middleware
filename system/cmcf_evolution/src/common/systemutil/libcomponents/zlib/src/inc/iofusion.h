/* iofusion.h -- IO base function header for compress/uncompress .zip
   files using zlib + zip or unzip API
   This IO API version uses the fusion posix subset

   Version 1.01e, February 12th, 2005

   Copyright (C) 2008 NDS
*/


#ifdef __cplusplus
extern "C" {
#endif

#include "../../inc/ioapi.h"

typedef struct
{
    int fd;
    int error;
} FILE_IOFUSION;

void fill_fusion_filefunc OF((zlib_filefunc_def* pzlib_filefunc_def));

voidpf ZCALLBACK fusion_open_file_func OF((
   voidpf opaque,
   const char* filename,
   int mode));

uLong ZCALLBACK fusion_read_file_func OF((
   voidpf opaque,
   voidpf stream,
   void* buf,
   uLong size));

uLong ZCALLBACK fusion_write_file_func OF((
   voidpf opaque,
   voidpf stream,
   const void* buf,
   uLong size));

long ZCALLBACK fusion_tell_file_func OF((
   voidpf opaque,
   voidpf stream));

long ZCALLBACK fusion_seek_file_func OF((
   voidpf opaque,
   voidpf stream,
   uLong offset,
   int origin));

int ZCALLBACK fusion_close_file_func OF((
   voidpf opaque,
   voidpf stream));

int ZCALLBACK fusion_error_file_func OF((
   voidpf opaque,
   voidpf stream));

int ZCALLBACK fusion_sync_file_func OF((
   voidpf opaque,
   voidpf stream));


#ifdef __cplusplus
}
#endif
