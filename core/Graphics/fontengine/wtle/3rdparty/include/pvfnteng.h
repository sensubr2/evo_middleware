/*****************************************************************************
 *
 *  pvfnteng.h  - private interface to the font engine class.
 *
 *  Copyright (C) 2003-2007, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVFNTENG_H
#define PVFNTENG_H

#include "tsmem.h"
#include "tseudata.h"
#include "tsfnteng.h"

TS_BEGIN_HEADER

struct TsFontEngine_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsMemMgr *memMgr;               /* memory manager */
    TsRefCount refCount;            /* reference count for this object */

    TS_CONST TsFontEngineFuncs *funcs; /* pointer to functions that implement this font engine */
#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsFontEngineFuncs funcTable;    /* function pointer table */
#endif

    void *data;                     /* pointer to private data needed by this particular object */
};

TS_END_HEADER

#endif /* PVFNTENG_H */
