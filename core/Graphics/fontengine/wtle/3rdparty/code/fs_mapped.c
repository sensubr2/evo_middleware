
/* Copyright (C) 2001-2012, 2015 Monotype Imaging Inc. All rights reserved. */

/* Confidential information of Monotype Imaging Inc. */

/* fs_mapped.c */


#include "fs_object.h"
#include "fs_function.h"

#ifdef FS_MAPPED_FONTS

FS_BYTE *MF_get_mapped_font(FS_STATE *sp, FILECHAR *path)
{
    MAPPEDFNT *mp;
    FS_STATE *psp;

    /* find root of state parent hierarchy */
    for (psp = sp; psp->parent; psp = psp->parent)
        ; /* NO OP */

    /* If font corresponding to "path" is already mapped, return memptr */
    for (mp = psp->mappedfnts; mp; mp = mp->next)
    {
        if (!SYS_STRCMP(path, mp->path))
        {
            return mp->memptr;
        }
    }
    /* If not found, map it and create and link an entry for it */
    {
        FS_ULONG len = SYS_STRLEN(path);

        /* make a new MAPPEDFNT node */
        mp = FS_malloc(sp, sizeof(MAPPEDFNT));
        if (!mp)
        {
            sp->error = ERR_MALLOC_FAIL;
            return NULL;
        }
        mp->path = FS_malloc(sp, len + 1);
        if (!mp->path)
        {
            FS_free(sp, mp);
            sp->error = ERR_MALLOC_FAIL;
            return NULL;
        }
        SYS_STRNCPY(mp->path, path, len);
        mp->path[len] = '\0';

        if (!MF_map_font(sp, mp)) /* sp used for process_num and error */
        {
            FS_free(sp, mp->path);
            FS_free(sp, mp);
            return NULL;
        }
        /* prepend to mapped fonts list */
        mp->next = psp->mappedfnts;
        psp->mappedfnts = mp;

        sp->error = SUCCESS;

        return mp->memptr;
    }
}

FS_VOID MF_delete_mapped_font(FS_STATE *sp, FILECHAR *path)
{
    MAPPEDFNT *mp, *prev;
    FS_STATE *psp;

    /* find root of state parent hierarchy */
    for (psp = sp; psp->parent; psp = psp->parent)
        ; /* NO OP */

    prev = NULL;

    for (mp = psp->mappedfnts; mp; mp = mp->next)
    {
        if (!SYS_STRCMP(path, mp->path))
        {
            if (!prev)
            {
                psp->mappedfnts = mp->next;
            }
            else
            {
                prev->next = mp->next;
            }
            mp->next = NULL;

            MF_unmap_font(mp);

            FS_free(sp, mp->path);
            FS_free(sp, mp);

            break;
        }
        prev = mp;
    }
}

#endif    /* FS_MAPPED_FONTS */
