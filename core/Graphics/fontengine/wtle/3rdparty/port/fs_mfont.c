
/* Copyright (C) 2001-2007 Monotype Imaging Inc. All rights reserved. */

/* Confidential information of Monotype Imaging Inc. */

/* fs_mfont.c */

#include "fs_object.h"
#include "fs_function.h"
#include "fs_err.h"

#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>

#ifdef FS_MAPPED_FONTS

FS_BYTE *MF_map_font(_DS_ MAPPEDFNT *mp)
{
#if (_POSIX_VERSION >= 199506L)

    FS_LONG shared_id;
    FS_VOID *shared_mem;
    struct stat st;

    shared_id = open(mp->path, O_RDONLY);
    if (shared_id < 0)
    {
#ifdef FS_MF_DEBUG
        FS_PRINTF(("MF_map_font: open() failed, errno = %d\n", errno));
#endif
        STATE.error = ERR_FILE_OPEN;
        return NULL;
    }

    fstat(shared_id, &st);
    shared_mem = mmap(0, st.st_size, PROT_READ, MAP_SHARED, shared_id, 0);
    if (shared_mem == (FS_VOID *)-1)
    {
#ifdef FS_MF_DEBUG
        switch (errno)
        {
            case EACCES:
                FS_PRINTF(("\n EACCES\n"));
                break;

            case EAGAIN:
                FS_PRINTF(("\n EAGAIN\n"));
                break;

            case EBADF:
                FS_PRINTF(("\n EBADF\n"));
                break;

            case EINVAL:
                FS_PRINTF(("\n EINVAL\n"));
                break;

            case EMFILE:
                FS_PRINTF(("\n EMFILE\n"));
                break;

            case ENODEV:
                FS_PRINTF(("\n ENODEV\n"));
                break;

            case ENOMEM:
                FS_PRINTF(("\n ENOMEM\n"));
                break;
 
            case ENOTSUP:
                FS_PRINTF(("\n ENOTSUP\n"));
                break;

            case ENXIO:
                FS_PRINTF(("\n ENXIO\n"));
                break;
 
#if 0    /* not recognized on ALPHA */
            case EOVERFLOW:
                FS_PRINTF(("\n EOVERFLOW\n"));
                break;
#endif    /* not recognized on ALPHA */

            default:
                FS_PRINTF(("\n UNKNOWN\n"));
                break;
        }
        FS_PRINTF(("MF_map_font: mmap() failed, errno = %d\n", errno));
#endif
        STATE.error = ERR_CREATE_FILE_MAPPING;
        return NULL;
    }


    /* complete the MAPPEDFNT node */
    mp->hfnt = shared_id;
    mp->memptr = shared_mem;

    return mp->memptr;

#else

#ifdef FS_DEBUG
    FS_PRINTF(("\n MF_map_font() error - POSIX threads not supported"));
#endif

    STATE.error = ERR_POSIX_THREADS_NOT_SUPP;
    return NULL;

#endif    /* (_POSIX_VERSION >= 199506L) */
}

FS_VOID MF_unmap_font(MAPPEDFNT *mappedfnt)
{
#if (_POSIX_VERSION >= 199506L)

    struct stat st;

    fstat((int)mappedfnt->hfnt, &st);

    if (munmap((FILECHAR *)mappedfnt->memptr, st.st_size) != 0)
    {
#ifdef FS_MF_DEBUG
        FS_PRINTF(("MF_delete_mappedfnt: munmap() failed, errno = %d\n", errno));
#endif
    }
    close((int)mappedfnt->hfnt);

#endif    /* (_POSIX_VERSION >= 199506L) */
}

#endif    /* FS_MAPPED_FONTS */
