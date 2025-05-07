/*****************************************************************************
 *
 *  otfont.c - OpenType cache implementation.
 *
 *  Copyright (C) 2010 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/


#include "otfont.h"

TsOtCache *
TsOtCache_new(TsMemMgr *memMgr)
{
    TsOtCache *otCache;

    TS_SET_MEMSTR(memMgr, "TsOtCache_new");
    otCache = TsMemMgr_malloc(memMgr, sizeof(TsOtCache));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(otCache);
    TS_MEMSET(otCache, 0, sizeof(TsOtCache));

    otCache->memMgr = TsMemMgr_copyHandle(memMgr);

    otCache->ot1GlyphCache = TsMemMgr_calloc(memMgr, TS_OT_1GLYPH_CACHE_SIZE, sizeof(TsOtCacheEntry));
    if (otCache->ot1GlyphCache == NULL)
    {
        TsMemMgr_releaseHandle(otCache->memMgr);
        TsMemMgr_free(memMgr, otCache);
        return NULL;
    }

    otCache->ot2GlyphCache = TsMemMgr_calloc(memMgr, (TS_OT_2GLYPH_CACHE_SIZE * 2), sizeof(TsOtCacheEntry));
    if (otCache->ot2GlyphCache == NULL)
    {
        TsMemMgr_free(memMgr, otCache->ot1GlyphCache);
        TsMemMgr_releaseHandle(otCache->memMgr);
        TsMemMgr_free(memMgr, otCache);
        return NULL;
    }

    return otCache;
}

void TsOtCache_delete(TsOtCache *otCache)
{
    TsMemMgr *memMgr;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(otCache);

    memMgr = otCache->memMgr;

    if (otCache->ot1GlyphCache != NULL)
        TsMemMgr_free(memMgr, otCache->ot1GlyphCache);
    if (otCache->ot2GlyphCache != NULL)
        TsMemMgr_free(memMgr, otCache->ot2GlyphCache);

    TS_SET_MEMSTR(memMgr, "TsOtCache_delete");
    TsMemMgr_free(memMgr, otCache);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
}

