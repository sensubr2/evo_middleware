/*****************************************************************************
 *
 *  pvfont.h - private interface to TsFont class.
 *
 *  Copyright (C) 2003-2007, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVFONT_H
#define PVFONT_H

#include "tsmem.h"
#include "tseudata.h"
#include "tsfont.h"
#include "tstag.h"
#include "otreqtab.h"
#include "tsdynarr.h"
#ifndef TS_NO_OPENTYPE
#include "otlaymgr.h"
#endif


TS_BEGIN_HEADER


typedef struct TsCmapEntry_
{
    TsUInt16 charID;
    TsUInt16 glyphID;
} TsCmapEntry;


typedef struct TsTableList_
{
    struct TsTableList_ *next;
    TsIndex refCount;
    TsTag tag;
    void *table;
} TsTableList;

struct TsFont_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsMemMgr *memMgr;
    TsRefCount refCount;

#ifdef TS_USE_CMAP_CACHE
    TsCmapEntry cmapCache[256];     /* character map cache */
#endif

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsFontFuncs funcTable;          /* function pointer table */
#endif

#ifndef TS_NO_OPENTYPE
    TsOtLayoutManager *layoutManager;
#endif /* TS_NO_OPENTYPE */

    TsTableList *tables;            /* cache certain font tables */

    TS_CONST TsFontFuncs *funcs;       /* pointer to functions that implement this font */
    void *data;                     /* pointer to private data needed by this particular object */

    TsUInt32 cfcCount;              /* Number of components in CFR font */
    TsDynamicArray   **cfrFonts;    /* pointer to array of pointers to dynamic array */
};

/******************************************************************************
 *
 *  Gets a component from CFR font at the specified index.
 *
 *  Parameters:
 *      font           - [in] pointer to TsFont object
 *      componentIndex - [in] Index of the component
 *      language       - [in] language set for the text
 *
 *  Return value:
 *      Returns component font at specified index for a CFR font.
 *
 *  <GROUP font>
 */
TsFont *
TsFont_getCfeElement(TS_CONST TsFont *font, TsIndex componentIndex, TsTag language);

TS_END_HEADER

#endif /* PVFONT_H */
