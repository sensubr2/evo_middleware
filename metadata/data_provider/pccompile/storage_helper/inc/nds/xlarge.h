/**
 * @file       xdirect.h
 *
 * 
 *
 * Copyright (c) NDS Limited 2005
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project             $project $
 * @component           $component $
 * @interface           $filename$
 * @identifier          $id   $
 * @creation            $date $
 * @author              $author $
 * @version             $revision $
 * @modification        $author:$$date:$$modtime:$
 *
 * @brief       STORAGE HELPER LIB internal interface
 */

#ifndef _X_LARGE_H
#define _X_LARGE_H

/* glibc defines these values in bits/stat.h header file for Nano seconds granularity support.
This is causing compilation errors. Hence this work around as we are currently not supporting nano seconds in stat */
#include <sys/stat.h>

#ifdef st_mtime
#define GLIBC_WORKAROUND 
#endif


/* XStoreFileInfo structure */
typedef struct 
{
    mode_t      st_mode;        /* Mode of file.                                        */
    uid_t       st_uid;         /* User ID of file.                                     */
    gid_t       st_gid;         /* Group ID of file.                                    */
    dev_t       st_rdev;        /* Device ID (if file is character or block special).   */
/*  dev_t       st_dev;*/       /* Device ID of device containing file.                 */
    xoff_t      st_size;        /* For regular files, the file size in bytes.           */
                                /* For symbolic links, the length in bytes of the       */
                                /* pathname contained in the symbolic link.             */
                                /* For a shared memory object, the length in bytes.     */
                                /* For a typed memory object, the length in bytes.      */
                                /* For other file types, the use of this field is       */
                                /* unspecified.                                         */
#ifdef GLIBC_WORKAROUND
    struct timespec st_ctim;
    struct timespec st_atim;
    struct timespec st_mtim;	
#else
    time_t      st_ctime;       /* Time of last status change.                          */
    time_t      st_atime;       /* Time of last access.                                 */
    time_t      st_mtime;       /* Time of last data modification.                          */	
#endif
    blksize_t   st_blksize;     /* A file system-specific preferred I/O block size for  */
                                /* this object. In some file system types, this may     */
                                /* vary from file to file.                              */
/*  xblkcnt_t   st_blocks;*/    /* Number of blocks allocated for this object.          */
    blkcnt_t    st_blocks;      /* Number of blocks allocated for this object.          */
} XStoreFileInfo;

/* Large file handling functions */
extern int xseek(const int fd, const xoff_t offset, xoff_t * result, const unsigned int whence);
extern int xftruncate(const int fd, const xoff_t length);
extern int xstat(const char * path, XStoreFileInfo * fileInfo);
extern int xfstat(const int fd, XStoreFileInfo * fileInfo);

#endif
