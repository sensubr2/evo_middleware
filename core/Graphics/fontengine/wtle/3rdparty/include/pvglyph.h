/*****************************************************************************
 *
 *  pvglyph.h - private interface to TsGlyph class.
 *
 *  Copyright (C) 2003-2005, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVGLYPH_H
#define PVGLYPH_H

#include "tsglyph.h"

TS_BEGIN_HEADER

struct TsGlyph_
{
    void *data;

    TS_CONST TsGlyphFuncs *funcs;
#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsGlyphFuncs funcTable;          /* function pointer table */
#endif

    TsRefCount refCount;
    TsMemMgr *memMgr;
};

TS_END_HEADER

#endif /* PVGLYPH_H */
