/*****************************************************************************
 *
 *  tsmmap.h  - file memory-mapping support
 *
 *  Copyright (C) 2010 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef TSMMAP_H
#define TSMMAP_H

#include "tsmem.h"

TS_BEGIN_HEADER

typedef struct TsMappedFile_
{
    TsMemMgr *memMgr;
    /* TsChar   *path; */   /* the complete path name */
    void     *memptr; /* starting address of the mapped file */
    TsInt32   length;
    void     *handle; /* handle (use is platform-dependent) */
} TsMappedFile;

TsMappedFile *TsMappedFile_new(TsMemMgr *memMgr, TsChar *path);

void TsMappedFile_delete(TsMappedFile *mf);

TS_END_HEADER

#endif /* TSMMAP_H */
