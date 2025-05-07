/*****************************************************************************
 *
 *  pvshaperfont.h - TsShaperFont object private interface
 *
 *  Copyright (C) 2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#include "tseudata.h"
#ifndef TS_NO_OPENTYPE
#include "otlaymgr.h"
#endif

#ifndef PVSHAPERFONT_H
#define PVSHAPERFONT_H

TS_BEGIN_HEADER


struct TsShaperFont_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsMemMgr *memMgr;
    TsRefCount refCount;

    TS_CONST TsShaperFontFuncs *funcs;  /* pointer to functions that implement this font */
#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsShaperFontFuncs funcTable;     /* function pointer table */
#endif

    TsOtCache *openTypeCache;

    void *data;                     /* pointer to private data needed by this particular object */
};

TS_END_HEADER

#endif /* PVSHAPERFONT_H */
