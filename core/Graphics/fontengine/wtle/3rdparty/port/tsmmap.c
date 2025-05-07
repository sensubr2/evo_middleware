/*****************************************************************************
 *
 *  tsmmap.c - file memory-mapping support
 *
 *  Copyright (C) 2010 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential
 *
 ****************************************************************************/

#include "tsmmap.h"

#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

TsMappedFile *TsMappedFile_new(TsMemMgr *memMgr, TsChar *path)
{
    int fd;

    fd = open(path, O_RDONLY);
    if (fd < 0)
    {
        TS_PRINTF_DEBUG(("could not open() file %s\n", path));
        return NULL;
    }
    else
    {
        struct stat statbuf;
        if (fstat(fd, &statbuf) < 0)
        {
            TS_PRINTF_DEBUG(("could not fstat() file %s\n", path));
            close(fd);
            return NULL;
        }
        else
        {
            void *addr = mmap(0, statbuf.st_size, PROT_READ, MAP_SHARED, fd, 0);
            if (addr == MAP_FAILED)
            {
                TS_PRINTF_DEBUG(("could not mmap() file %s\n", path));
                close(fd);
                return NULL;
            }
            else
            {
                TsMappedFile *mf;
                TS_SET_MEMSTR(memMgr, "TsMappedFile_new");
                mf = TsMemMgr_malloc(memMgr, sizeof(TsMappedFile));
                TS_CLEAR_MEMSTR(memMgr);
                if (mf == NULL)
                {
                    TS_PRINTF_DEBUG(("could not allocate TsMappedFile\n"));
                    munmap(addr, statbuf.st_size);
                    close(fd);
                    return NULL;
                }
                mf->memMgr = TsMemMgr_copyHandle(memMgr);
                /* mf->path = path; */
                mf->memptr = addr;
                mf->length = statbuf.st_size;
                mf->handle = (void *)fd;
                return mf;
            }
        }
    }
}

void TsMappedFile_delete(TsMappedFile *mf)
{
    struct stat statbuf;
    TsMemMgr *memMgr = mf->memMgr;

    fstat((int)mf->handle, &statbuf);

    munmap(mf->memptr, statbuf.st_size);
    close((int)mf->handle);

    TS_SET_MEMSTR(memMgr, "TsMappedFile_delete");
    TsMemMgr_free(memMgr, mf);
    TS_CLEAR_MEMSTR(memMgr);

    TsMemMgr_releaseHandle(memMgr);
}
