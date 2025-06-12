/* iowin32.c -- IO base function header for compress/uncompress .zip
   files using zlib + zip or unzip API
   This IO API version uses the Win32 API (for Microsoft Windows)

   Version 1.01e, February 12th, 2005

   Copyright (C) 1998-2005 Gilles Vollant
*/

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>


#include "zlib.h"
#include "ioapi.h"
#include "iofusion.h"

#ifndef INVALID_HANDLE_VALUE
#define INVALID_HANDLE_VALUE (0xFFFFFFFF)
#endif

#ifndef INVALID_SET_FILE_POINTER
#define INVALID_SET_FILE_POINTER ((DWORD)-1)
#endif


#define ZLIB_FILE_PERMISSIONS (S_IRWXU)
#define ZLIB_FILE_PERMISSIONS_660 ((S_IRUSR) | (S_IWUSR) | (S_IRGRP) | (S_IWGRP))

voidpf ZCALLBACK fusion_open_file_func (opaque, filename, mode)
   voidpf opaque;
   const char* filename;
   int mode;
{
    voidpf ret=NULL;
    int oflag;
    int rv=(-1);

    if(opaque!=NULL)
    {
      rv=*((int *)opaque);
    }
    if((-1)==rv)
    {
        if ((mode & ZLIB_FILEFUNC_MODE_READWRITEFILTER)==ZLIB_FILEFUNC_MODE_READ)
          oflag = O_RDONLY;
        else
        if (mode & ZLIB_FILEFUNC_MODE_EXISTING)
          oflag = O_RDWR;
        else
        if (mode & ZLIB_FILEFUNC_MODE_CREATE)
          oflag = O_CREAT+O_WRONLY+O_TRUNC;

        rv = open(filename, oflag, ZLIB_FILE_PERMISSIONS);

        if(mode & ZLIB_FILEFUNC_MODE_CREATE)
        {
            if((-1) == chmod (filename, ZLIB_FILE_PERMISSIONS_660))
            {
                rv = (-1);
            }
        }
    }

    if (rv!=-1)
    {
        FILE_IOFUSION l_file;
        l_file.fd = rv;
        l_file.error = 0;
        ret = malloc(sizeof(FILE_IOFUSION));
        if (ret==NULL)
            close(rv);
        else
            *((FILE_IOFUSION*)ret) = l_file;
    }

    return ret;
}

uLong ZCALLBACK fusion_read_file_func (opaque, stream, buf, size)
   voidpf opaque;
   voidpf stream;
   void* buf;
   uLong size;
{
    uLong ret=0;
    int fd=0;
    int rv;
    if (stream!=NULL)
        fd = ((FILE_IOFUSION*)stream)->fd;
    if (fd!=-1)
    {
        rv = read(fd,buf,size);
        if (rv != -1)
            ret=rv;
        else
            ((FILE_IOFUSION*)stream)->error = errno;
    }
    return ret;
}

uLong ZCALLBACK fusion_write_file_func (opaque, stream, buf, size)
   voidpf opaque;
   voidpf stream;
   const void* buf;
   uLong size;
{
    uLong ret=-1;
    int fd=0;
    int rv;
    if (stream!=NULL)
        fd = ((FILE_IOFUSION*)stream)->fd;
    if (fd!=-1)
    {
        rv = write(fd,buf,size);
        if (rv != -1)
            ret=rv;
        else
            ((FILE_IOFUSION*)stream)->error = errno;
    }
    return ret;
}

long ZCALLBACK fusion_tell_file_func (opaque, stream)
   voidpf opaque;
   voidpf stream;
{
    long ret=-1;
    int fd = 0;
    int rv;
    if (stream!=NULL)
        fd = ((FILE_IOFUSION*)stream)->fd;
    if (fd!=-1)
    {
        rv=lseek(fd,0,SEEK_CUR);
        if (rv!=-1)
            ret=rv;
        else
            ((FILE_IOFUSION*)stream)->error=errno;
    }
    return ret;
}

long ZCALLBACK fusion_seek_file_func (opaque, stream, offset, origin)
   voidpf opaque;
   voidpf stream;
   uLong offset;
   int origin;
{
    int whence=0;
    int fd=0;
    long ret=-1;
    int rv;
    if (stream!=NULL)
        fd = ((FILE_IOFUSION*)stream)->fd;
    switch (origin)
    {
        case ZLIB_FILEFUNC_SEEK_CUR:
            whence = SEEK_CUR;
            break;
        case ZLIB_FILEFUNC_SEEK_END:
            whence = SEEK_END;
            break;
        case ZLIB_FILEFUNC_SEEK_SET:
            whence = SEEK_SET;
            break;
        default:
            return -1;
    }
    if (fd != -1)
    {
        rv=lseek(fd,offset,whence);
        if (rv!=-1)
            ret=0;
        else
            ((FILE_IOFUSION*)stream)->error=errno;
    }
    return ret;
}

int ZCALLBACK fusion_close_file_func (opaque, stream)
   voidpf opaque;
   voidpf stream;
{
    int ret=-1;
    int fd=0;
    if (stream!=NULL)
    {
        fd = ((FILE_IOFUSION*)stream)->fd;
        if (fd != -1)
        {
            close(fd);
            ret=0;
        }
        free(stream);
    }
    return ret;
}

int ZCALLBACK fusion_error_file_func (opaque, stream)
   voidpf opaque;
   voidpf stream;
{
    int ret=-1;
    if (stream!=NULL)
    {
        ret = ((FILE_IOFUSION*)stream)->error;
    }
    return ret;
}

int ZCALLBACK fusion_sync_file_func (opaque, stream)
   voidpf opaque;
   voidpf stream;
{
    int ret=-1;
    int fd=0;
    if (stream!=NULL)
    {
        fd = ((FILE_IOFUSION*)stream)->fd;
        if (fd != -1)
        {
            ret=fsync(fd);
        }
    }
    return ret;
}

void fill_fusion_filefunc (zlib_filefunc64_32_def* pzlib_filefunc_def)
{
    pzlib_filefunc_def->zopen32_file = fusion_open_file_func;
    pzlib_filefunc_def->ztell32_file = fusion_tell_file_func;
    pzlib_filefunc_def->zseek32_file = fusion_seek_file_func;
    pzlib_filefunc_def->zfile_func64.zread_file = fusion_read_file_func;
    pzlib_filefunc_def->zfile_func64.zwrite_file = fusion_write_file_func;
    pzlib_filefunc_def->zfile_func64.zclose_file = fusion_close_file_func;
    pzlib_filefunc_def->zfile_func64.zerror_file = fusion_error_file_func;
    pzlib_filefunc_def->zfile_func64.zopen64_file = NULL;
    pzlib_filefunc_def->zfile_func64.ztell64_file = NULL;
    pzlib_filefunc_def->zfile_func64.zseek64_file = NULL;
    pzlib_filefunc_def->zfile_func64.opaque = NULL;
}

void fill_fopen_filefunc (pzlib_filefunc_def)
  zlib_filefunc_def* pzlib_filefunc_def;
{
}

