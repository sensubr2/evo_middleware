/*****************************************************************************
 *
 *  tsfontst.c - Implementation of TsFontStyle class.
 *
 *  Copyright (C) 2003-2007, 2011-2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsfontst.h"
#include "pvfontst.h"
#include "tsglypos.h"
#include "pvotlayout.h"

/*
    The following is a first pass at caching GPOS anchor point data.
    It works but may be too slow.  This needs to be evaluated.
    One idea is to create a TsDynamicDictionary instead of using the ...Array,
    which could help with memory and/or cache access.
    - JRC  12/17/03
*/
typedef struct
{
    TsUInt16 pIndex;
    TsFixed26_6 x;
    TsFixed26_6 y;
} TsPointCoords;

static TsInt32
TsPointCoords_compare(void *v1, void *v2)
{
    TsPointCoords *objectOne, *objectTwo;

    objectOne = (TsPointCoords *)v1;
    objectTwo = (TsPointCoords *)v2;
    return((TsInt32)objectOne->pIndex - (TsInt32)objectTwo->pIndex);
}

typedef struct
{
    TsUInt16 gIndex;
    TsDynamicArray /* <TsPointCoords> */ pCoords;
} TsGlyphPoints;

static TsResult
TsGlyphPoints_copy(void *v1, void *v2)
{
    TsGlyphPoints *objectDest, *objectSrc;

    objectDest = (TsGlyphPoints *)v1;
    objectSrc = (TsGlyphPoints *)v2;

    /*TS_MEMSET(objectDest, 0, sizeof(TsGlyphPoints));*/
    objectDest->pCoords.done = NULL;
    objectDest->pCoords.memMgr = NULL;
    objectDest->pCoords.array = NULL;

    objectDest->gIndex = objectSrc->gIndex;
    return TsDynamicArray_copy(&objectDest->pCoords, &objectSrc->pCoords);
}

static TsInt32
TsGlyphPoints_compare(void *v1, void *v2)
{
    TsGlyphPoints *objectOne, *objectTwo;

    objectOne = (TsGlyphPoints *)v1;
    objectTwo = (TsGlyphPoints *)v2;
    return((TsInt32)objectOne->gIndex - (TsInt32)objectTwo->gIndex);
}

static void
TsGlyphPoints_done(void *v)
{
    TsGlyphPoints *object;

    object = (TsGlyphPoints *)v;

    TS_STORE_MEMSTR(object->pCoords.memMgr);
    TS_SET_MEMSTR(object->pCoords.memMgr, "TsGlyphPoints_done");
    TsDynamicArray_done(&object->pCoords);
    TS_RESTORE_MEMSTR(object->pCoords.memMgr)
}
/*
    All of the above was added for caching GPOS anchor point data.
    - JRC  12/17/03
*/


/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */


TsFontStyle *
TsFontStyle_newex(TsMemMgr *memMgr, TsFont *font, TS_CONST TsFontParam *fontParam,
                TS_CONST TsFontStyleFuncs *funcs, void *data)
{
    TsResult result;
    TsFontStyle *style;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(font);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fontParam);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(funcs);
    /* data can be NULL in case of CFR fonts */

    TS_SET_MEMSTR(memMgr, "TsFontStyle_newex");
    style = TsMemMgr_calloc(memMgr, 1, sizeof(TsFontStyle));
    TS_CLEAR_MEMSTR(memMgr);
    if (style == NULL)
        funcs->deleteIt(data);
    TS_RETURN_NULL_IF_NULL(style);

    style->memMgr = TsMemMgr_copyHandle(memMgr);
    style->baseFont = TsFont_copyHandle(font);
    style->fontParam = *fontParam;
    style->data = data;

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    style->funcTable = *funcs;
    style->funcs = &style->funcTable;
#else
    style->funcs = funcs;
#endif

#ifdef TS_USE_GLYPH_METRICS_CACHE
    /* Construct metrics cache...unless we think that metrics may not fit in cache due to
     * non-=zero orientation or large size (the metrics cache limits bit depth) */
    if (fontParam->orientation == 0 && fontParam->size < TsFixed_init(200))
    {
        TS_SET_MEMSTR(memMgr, "TsFontStyle_newex (metrics cache)");
        style->glyphMetrics = TsMemMgr_calloc(memMgr, TS_GLYPH_METRICS_CACHE_LENGTH, sizeof(TsGlyphMetricsEntry));
        TS_CLEAR_MEMSTR(memMgr);
        if (style->glyphMetrics == NULL)
        {
            TsFontStyle_delete(style);
            return(NULL);
        }
    }
#endif

    /* Initialize the glyph points cache */
    TS_SET_MEMSTR(memMgr, "TsFontStyle_newex (glpyh points cache)");

    result = TsDynamicArray_initex(&style->glyphPts, memMgr, sizeof(TsGlyphPoints),
                        NULL,
                        TsGlyphPoints_copy,
                        TsGlyphPoints_compare,
                        TsGlyphPoints_done);
    if (TS_IS_ERROR(result))
    {
        TsFontStyle_delete(style); /* Klocwork reports 'unreachable code' here. The error check will be
                                      left in place in case TsDynamicArray_initex is changed such that it
                                      returns an error code. */
        return (NULL);
    }

#ifdef TS_USE_OPENTYPE_CACHE

    /* Construct OpenType layout cache. If text is rotated then don't construct a cache */
    if (fontParam->orientation == 0)
    {
        style->openTypeCache = TsOtCache_new(style->memMgr);
        if(style->openTypeCache == NULL)
        {
            TsFontStyle_delete(style);
            return(NULL);
        }
    }
    else
    {
        style->openTypeCache = NULL;
    }

#endif  /* TS_USE_OPENTYPE_CACHE */

#ifdef TS_USE_EXTERNAL_USERDATA
    style->externalUserData.deleteIt = NULL;
    style->externalUserData.pRefCount = NULL;

    result = TsExternalUserData_init(TsObjectId_TsFontStyle, (void*)style, &style->externalUserData);
    if (TS_IS_ERROR(result))
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        TsFontStyle_delete(style);
        return (NULL);
    }
#endif /* TS_USE_EXTERNAL_USERDATA */

    return (TsFontStyle_copyHandle(style));
}

TsFontStyle *
TsFontStyle_new(TsFont *font, TS_CONST TsFontParam *fontParam, TS_CONST TsFontStyleFuncs *funcs, void *data)
{
    return(TsFontStyle_newex(NULL, font, fontParam, funcs, data));
}

void
TsFontStyle_delete(TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(style);

    if (style->refCount <= 1)
    {
        TsMemMgr *memMgr;

        memMgr = style->memMgr;

        TS_DELETE_EXTERNAL_USERDATA(style);

        TS_STORE_MEMSTR(memMgr);

        TS_SET_MEMSTR(memMgr, "TsFontStyle_delete (glyph points array)");
        TsDynamicArray_done(&style->glyphPts);

#ifdef TS_USE_GLYPH_METRICS_CACHE
        TS_SET_MEMSTR(memMgr, "TsFontStyle_delete (glyph metrics)");
        TsMemMgr_free(memMgr, style->glyphMetrics);
#endif

#ifdef TS_USE_OPENTYPE_CACHE
        if (style->openTypeCache != NULL)
            TsOtCache_delete(style->openTypeCache);
#endif

        if (style->cachedGlyph != NULL)
        {
            TsGlyph_delete(style->cachedGlyph);
            style->cachedGlyph = NULL;
        }

        style->funcs->deleteIt(style->data);

        TsFont_releaseHandle(style->baseFont);
        TS_SET_MEMSTR(memMgr, "TsFontStyle_delete");
        TsMemMgr_free(memMgr, style);
        TS_RESTORE_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
    }
    else
    {
        style->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(style);
    }
}


#ifndef TS_NO_OPENTYPE


#ifdef TS_USE_OPENTYPE_CACHE

TsOtCache *
TsFontStyle_getOpenTypeCache(TS_CONST TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(style);

    return (style->openTypeCache);
}

#endif /* TS_USE_OPENTYPE_CACHE */


TsOtLayout *
TsFontStyle_findOtLayout(TS_CONST TsFontStyle *style, TsTag script, TsTag langSys)
{
    TsOtLayout *otLayout;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(style);
    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), NULL);

    /*
    TS_PRINTF(("script: %c%c%c%c\n", (script  & 0xFF000000)>>24, (script  & 0x00FF0000)>>16, (script  & 0x0000FF00)>> 8, (script  & 0x000000FF)));
    TS_PRINTF(("lang: %c%c%c%c\n",   (langSys & 0xFF000000)>>24, (langSys & 0x00FF0000)>>16, (langSys & 0x0000FF00)>> 8, (langSys & 0x000000FF)));
    */
    otLayout = TsFont_findOtLayout(style->baseFont, script, langSys);

#ifdef TS_USE_OPENTYPE_CACHE
    if((otLayout != NULL) && (style->openTypeCache != NULL)) 
    {
        TsOtLayout_getGSUBScript(otLayout, &script);
        if((script != style->openTypeCache->script) || (langSys != style->openTypeCache->langSys))
        {
            if(style->openTypeCache->script != 0) /* don't clear cache if we haven't seen any real script yet */
            {
                /* TS_PRINTF(("clearing cache due to script and/or language change\n")); */
                TS_MEMSET(style->openTypeCache->ot1GlyphCache, 0, (TS_OT_1GLYPH_CACHE_SIZE * sizeof(TsOtCacheEntry)));
                TS_MEMSET(style->openTypeCache->ot2GlyphCache, 0, (TS_OT_2GLYPH_CACHE_SIZE * 2 * sizeof(TsOtCacheEntry)));
                style->openTypeCache->otSpaceGlyphID = TsGlyphID_MissingGlyph;
            }
            style->openTypeCache->script = script;
            style->openTypeCache->langSys = langSys;
        }
    }

#endif /* TS_USE_OPENTYPE_CACHE */

    return(otLayout);
}

TsResult
TsFontStyle_otShape(TsFontStyle *style, TsOtWordBlock *word, TS_CONST TsOtLayout *layout)
{
    TsOtScaledFont otScaledFont;
    TsResult result;
#ifdef TS_USE_OPENTYPE_CACHE
    TsUInt16 cacheGlyphID1, cacheGlyphID2;
    TsInt32 cacheLength;
    TsUInt32 index;
    TsPositionAdjust *posAdj;
    TsOtCacheEntry *cachedGlyph;
    TsInt32 otWordBlockLength;
    /* FOR DEBUG USE ONLY: static TsInt32 cache1Hits = 0, cache2Hits = 0, tries = 0; */
#endif

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(style);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(word);

    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), TS_ERR_FUNCTION_NOT_SUPPORTED);

    result = TS_OK;

#ifdef TS_USE_OPENTYPE_CACHE

    cacheLength = 0;
    cacheGlyphID1 = 0;
    cacheGlyphID2 = 0;
    /* tries += 1; */
    otWordBlockLength = TsOtWordBlock_length(word);

    if(style->openTypeCache->ot1GlyphCache != NULL && otWordBlockLength == 1)
    {
        cacheLength = 1;
        cacheGlyphID1 = TsOtWordBlock_getGlyphID(word, 0);
        index = cacheGlyphID1 & TS_OT_1GLYPH_CACHE_MASK;
        cachedGlyph = &style->openTypeCache->ot1GlyphCache[index];
        if ((cachedGlyph->inputGlyphID == cacheGlyphID1)
         && (cachedGlyph->context == TsOtWordBlock_getContext(word, 0)))
        {
            TsOtWordBlock_setGlyphID(word, 0, cachedGlyph->outputGlyphID);
            posAdj = TsOtWordBlock_positionAdjust(word, 0);
            *posAdj = cachedGlyph->posDelta;
            /* cache1Hits += 1; */
            /* TS_PRINTF(("cache1Hits: %3d, cache2Hits: %3d, tries: %3d\n", cache1Hits, cache2Hits, tries)); */
            return result;
        }
    } else if (style->openTypeCache->ot2GlyphCache != NULL && otWordBlockLength == 2)
    {
        cacheLength = 2;
        cacheGlyphID1 = TsOtWordBlock_getGlyphID(word, 0);
        cacheGlyphID2 = TsOtWordBlock_getGlyphID(word, 1);
        index = ((((TsUInt32)(cacheGlyphID1 & TS_OT_2GLYPH_CACHE_MASK) << TS_OT_2GLYPH_CACHE_SHIFT)
                |  (TsUInt32)(cacheGlyphID2 & TS_OT_2GLYPH_CACHE_MASK)) << 1);
        cachedGlyph = &style->openTypeCache->ot2GlyphCache[index];
        if ((cachedGlyph[0].inputGlyphID == cacheGlyphID1)
         && (cachedGlyph[1].inputGlyphID == cacheGlyphID2)
         && (cachedGlyph[0].context == TsOtWordBlock_getContext(word, 0))
         && (cachedGlyph[1].context == TsOtWordBlock_getContext(word, 1)))
        {
            TsOtWordBlock_setGlyphID(word, 0, cachedGlyph[0].outputGlyphID);
            TsOtWordBlock_setGlyphID(word, 1, cachedGlyph[1].outputGlyphID);
            posAdj = TsOtWordBlock_positionAdjust(word, 0);
            *posAdj = cachedGlyph[0].posDelta;
            posAdj = TsOtWordBlock_positionAdjust(word, 1);
            *posAdj = cachedGlyph[1].posDelta;
            /* cache2Hits += 1;
            TS_PRINTF(("cache1Hits: %3d, cache2Hits: %3d, tries: %3d\n", cache1Hits, cache2Hits, tries)); */
            return result;
        }
    }

#endif /* TS_USE_OPENTYPE_CACHE */

    otScaledFont.scaledFontData = style;
    otScaledFont.designUnits2Pixels = (void (*)(void *, TsFixed, TsMatrix *, TsInt16, TsInt16, TsFixed *, TsFixed *))TsFontStyle_designUnits2pixels;
    otScaledFont.getGPOSpoint = (TsBool (*)(void *, TsUInt16, TsUInt16, TsFixed26_6 *, TsFixed26_6 *))TsFontStyle_getGPOSpoint;
    otScaledFont.getGPOSscale = (TsBool (*)(void *, TsUInt16, TsUInt16 *, TsMatrix *, TsFixed *, TsFixed *))TsFontStyle_getGPOSscale;

    result = TsOtLayout_shape(layout, word, otScaledFont);

#ifdef TS_USE_OPENTYPE_CACHE

    if ((cacheLength == 1)
     && (TsOtWordBlock_length(word) == 1)
     && (style->openTypeCache->ot1GlyphCache != NULL))
    {
        index = cacheGlyphID1 & TS_OT_1GLYPH_CACHE_MASK;
        cachedGlyph = &style->openTypeCache->ot1GlyphCache[index];
        posAdj = TsOtWordBlock_positionAdjust(word, 0);
        cachedGlyph->inputGlyphID  = cacheGlyphID1;
        cachedGlyph->context       = TsOtWordBlock_getContext(word, 0);
        cachedGlyph->outputGlyphID = TsOtWordBlock_getGlyphID(word, 0);
        cachedGlyph->posDelta      = *posAdj;
    } else if ((cacheLength == 2)
     && (TsOtWordBlock_length(word) == 2)
     && (style->openTypeCache->ot2GlyphCache != NULL))
    {
        index = (((cacheGlyphID1 & TS_OT_2GLYPH_CACHE_MASK) << TS_OT_2GLYPH_CACHE_SHIFT)
                | (cacheGlyphID2 & TS_OT_2GLYPH_CACHE_MASK));
        cachedGlyph = &style->openTypeCache->ot2GlyphCache[index << 1];

        posAdj = TsOtWordBlock_positionAdjust(word, 0);
        cachedGlyph[0].inputGlyphID  = cacheGlyphID1;
        cachedGlyph[0].context       = TsOtWordBlock_getContext(word, 0);
        cachedGlyph[0].outputGlyphID = TsOtWordBlock_getGlyphID(word, 0);
        cachedGlyph[0].posDelta      = *posAdj;

        posAdj = TsOtWordBlock_positionAdjust(word, 1);
        cachedGlyph[1].inputGlyphID  = cacheGlyphID2;
        cachedGlyph[1].context       = TsOtWordBlock_getContext(word, 1);
        cachedGlyph[1].outputGlyphID = TsOtWordBlock_getGlyphID(word, 1);
        cachedGlyph[1].posDelta      = *posAdj;
    }
    /* TS_PRINTF(("cache1Hits: %3d, cache2Hits: %3d, tries: %3d\n", cache1Hits, cache2Hits, tries)); */

#endif /* TS_USE_OPENTYPE_CACHE */

    return result;
}

#endif /* TS_NO_OPENTYPE */

TsFontStyle *
TsFontStyle_copyHandle(TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(style);

    style->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(style);

    return (style);
}

void
TsFontStyle_releaseHandle(TsFontStyle *style)
{
    TsFontStyle_delete(style);
}

TsResult
TsFontStyle_mapChar(TS_CONST TsFontStyle *style, TsInt32 charID, TsInt32 *glyphID)
{
    TsResult result;
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(style);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(glyphID);

    if(TsFontStyle_isCFRfontStyle(style))
    {
        *glyphID = 0;
        return TS_ERR_FUNCTION_NOT_SUPPORTED;
    }
    /* If the derived class mapChar function is NULL then the mapChar value
     * is not a function of style, just the font, so just call TsFont_mapChar,
     * otherwise call the derived style's mapChar function.
     */
    if(charID == TsUnicode_NOP)
    {
        *glyphID = TsGlyphID_NOP;
        result = TS_OK;
    }
    else
    {
        if (style->funcs->mapChar == NULL)
            result = TsFont_mapChar(style->baseFont, charID, glyphID);
        else
            result = style->funcs->mapChar(style->data, charID, glyphID);

        if(result != TS_OK)
        {
            *glyphID = TsGlyphID_MissingGlyph;
        }
    }
    return(result);
}

TsResult
TsFontStyle_mapCharVariant(TS_CONST TsFontStyle *style, TsInt32 charID, TsInt32 varSelector, TsInt32 *glyphID)
{
    TsResult result;
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(style);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(glyphID);

    if(TsFontStyle_isCFRfontStyle(style))
    {
        *glyphID = 0;
        return TS_ERR_FUNCTION_NOT_SUPPORTED;
    }

    /* If the derived class mapChar function is NULL then the mapChar value
     * is not a function of style, just the font, so just call TsFont_mapChar,
     * otherwise call the derived style's mapChar function.
     */
    if(charID == TsUnicode_NOP)
    {
        *glyphID = TsGlyphID_NOP;
        result = TS_OK;
    }
    else
    {
        if (style->funcs->mapCharVariant == NULL)
            result = TsFont_mapCharVariant(style->baseFont, charID, varSelector, glyphID);
        else
            result = style->funcs->mapCharVariant(style->data, charID, varSelector, glyphID);

        if(result != TS_OK)
        {
            *glyphID = TsGlyphID_MissingGlyph;
        }
    }
    return(result);
}

void
TsFontStyle_designUnits2pixels(TS_CONST TsFontStyle *style,
                               TsFixed dupem, TS_CONST TsMatrix *m,
                               TsInt16 xdu, TsInt16 ydu,
                               TsFixed *xp, TsFixed *yp)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(style);

    style->funcs->designUnits2pixels(dupem, m, xdu, ydu, xp, yp);
}

TsBool
TsFontStyle_getBoolMetric(TS_CONST TsFontStyle *style, TsFontMetric metric)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, FALSE);

    return(style->funcs->getBoolMetric(style->data, metric));
}

TsFixed
TsFontStyle_getFixedMetric(TS_CONST TsFontStyle *style, TsFontMetric metric)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, 0);

    return(style->funcs->getFixedMetric(style->data, metric));
}

TsInt32
TsFontStyle_getInt32Metric(TS_CONST TsFontStyle *style, TsFontMetric metric)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, -1);
    return(style->funcs->getInt32Metric(style->data, metric));
}

TsResult
TsFontStyle_getKerning(TS_CONST TsFontStyle *style, TsInt32 glyphID_1, TsInt32 glyphID_2, TsFixed *dx, TsFixed *dy)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(style);
    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), TS_ERR_FUNCTION_NOT_SUPPORTED);

    return(style->funcs->getKerning(style->data, glyphID_1, glyphID_2, dx, dy));
}

TsBool
TsFontStyle_isToRenderColorIcons(TS_CONST TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, FALSE);

    return(style->funcs->getBoolMetric(style->data, TS_FONT_IS_TO_RENDER_COLOR_ICONS));
}

TsFixed
TsFontStyle_getAscender(TS_CONST TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, 0);

    return(style->funcs->getFixedMetric(style->data, TS_FONT_ASCENDER));
}

TsFixed
TsFontStyle_getDescender(TS_CONST TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, 0);

    return(style->funcs->getFixedMetric(style->data, TS_FONT_DESCENDER));
}

TsFixed
TsFontStyle_getLeading(TS_CONST TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, 0);

    return(style->funcs->getFixedMetric(style->data, TS_FONT_LEADING));
}

TsFixed
TsFontStyle_getXSize(TS_CONST TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, 0);

    return(style->funcs->getFixedMetric(style->data, TS_FONT_X_SIZE));
}

TsFixed
TsFontStyle_getYSize(TS_CONST TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, 0);

    return(style->funcs->getFixedMetric(style->data, TS_FONT_Y_SIZE));
}

TsFixed
TsFontStyle_getXbaselineOffset(TS_CONST TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, 0);

    return(style->funcs->getFixedMetric(style->data, TS_FONT_X_BASELINE_OFFSET));
}

TsFixed
TsFontStyle_getYbaselineOffset(TS_CONST TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, 0);

    return(style->funcs->getFixedMetric(style->data, TS_FONT_Y_BASELINE_OFFSET));
}


TsFont *
TsFontStyle_getFont(TS_CONST TsFontStyle *style)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(style);

    return(TsFont_copyHandle(style->baseFont));
}

TsBool
TsFontStyle_isCFRfontStyle(TS_CONST TsFontStyle * style)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, FALSE);

    return (TsFont_isCFRFont(style->baseFont));
}

void *
TsFontStyle_getTable(TS_CONST TsFontStyle *style, TsTag tag)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(style);

    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), NULL);

    return(TsFont_getTable(style->baseFont, tag));
}


TsResult
TsFontStyle_releaseTable(TS_CONST TsFontStyle *style, TS_CONST void *table)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(style);

    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), TS_ERR_FUNCTION_NOT_SUPPORTED);

    return(TsFont_releaseTable(style->baseFont, table));
}


void
TsFontStyle_getFontParams(TS_CONST TsFontStyle *style, TsFontParam *fontParam)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(style);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(fontParam);

    *fontParam = style->fontParam;
}


TsBool
TsFontStyle_getGPOSpoint(TsFontStyle *style, TsUInt16 glyphID,
                         TsUInt16 pointIndex, TsFixed26_6 *x, TsFixed26_6 *y)
{
    TsGlyphPoints gpComp;
    TsGlyphPoints *pts;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(x, FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(y, FALSE);

    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), FALSE);

    gpComp.gIndex = glyphID;
    pts = TsDynamicArray_find(&style->glyphPts, &gpComp);
    if (pts == NULL)
    {
        TsResult res;
        TsUInt16 points[1];
        points[0] = pointIndex;
        res = TsFontStyle_addGPOSpoints(style, glyphID, 1, points);
        if (res == TS_OK) return(TsFontStyle_getGPOSpoint(style, glyphID,
                                                          pointIndex, x, y));
        else return(FALSE);
    }
    else
    {
        TsPointCoords pcComp;
        TsPointCoords *pcs;
        pcComp.pIndex = pointIndex;
        pcs = TsDynamicArray_find(&pts->pCoords, &pcComp);
        if (pcs == NULL)
        {
            TsResult res;
            TsUInt16 points[1];
            points[0] = pointIndex;
            res = TsFontStyle_addGPOSpoints(style, glyphID, 1, points);
            if (res == TS_OK) return(TsFontStyle_getGPOSpoint(style,
                                                              glyphID,
                                                              pointIndex,
                                                              x, y));
            else return(FALSE);
        }
        else
        {
            *x = (TsFixed26_6)pcs->x;
            *y = (TsFixed26_6)pcs->y;
            return(TRUE);
        }
    }
}

TsBool
TsFontStyle_getGPOSscale(TS_CONST TsFontStyle *style, TsUInt16 glyphID,
                         TsUInt16 *du, TsMatrix *m, TsFixed *xppm, TsFixed *yppm)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(style, FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(du, FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(m, FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(xppm, FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(yppm, FALSE);

    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), FALSE);

    return style->funcs->getGlyphScale(style->data, glyphID, du, m, xppm, yppm) == TS_OK;
}

TsResult
TsFontStyle_addGPOSpoints(TsFontStyle *style, TsUInt16 glyphID,
                          TsInt16 numPts, TsUInt16 *pointIndices)
{
    TsGlyphPoints gpComp;
    TsGlyphPoints *pts;
    TsResult result;
    TsFixed26_6 *both, *x, *y;


    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(style);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(pointIndices);

    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), TS_ERR_FUNCTION_NOT_SUPPORTED);

    gpComp.gIndex = glyphID;

    pts = TsDynamicArray_find(&style->glyphPts, &gpComp);

    if (pts == NULL)
    {
        TsIndex i;

        result = TsDynamicArray_initex(&gpComp.pCoords, style->memMgr, sizeof(TsPointCoords),
                                       NULL, NULL, TsPointCoords_compare, NULL);
        TS_CHECK_RESULT(result)

        i = TsDynamicArray_insert(&style->glyphPts, &gpComp);

        pts = TsDynamicArray_element(&style->glyphPts, i);
        if (pts == NULL)
        {
            return (TS_ERR);
        }
    }
    TS_SET_MEMSTR(style->memMgr, "TsFontStyle_addGPOSpoints");
    both = TsMemMgr_malloc(style->memMgr, 2 * numPts * sizeof(TsFixed26_6));
    TS_CLEAR_MEMSTR(style->memMgr);
    if (both == NULL)
    {
        return (TS_ERR_MALLOC_FAIL);
    }
    x = both;
    y = both + numPts;
    result = style->funcs->getGlyphPts(style->data, glyphID, numPts, pointIndices, x, y);
    if (result == TS_OK)
    {
        TsIndex i;
        for (i = 0; i < numPts; i++)
        {
            TsPointCoords pcComp;
            pcComp.pIndex = pointIndices[i];
            pcComp.x = x[i];
            pcComp.y = y[i];
            TS_SET_MEMSTR(style->memMgr, "TsFontStyle_addGPOSpoints (growing pCoords array)");
            if (-1 == TsDynamicArray_insert(&pts->pCoords, &pcComp))
            {
                result = TS_ERR_REALLOC_FAIL;
                break;
            }
            TS_CLEAR_MEMSTR(style->memMgr);
        }
    }

    TS_SET_MEMSTR(style->memMgr, "TsFontStyle_addGPOSpoints");
    TsMemMgr_free(style->memMgr, both);
    TS_CLEAR_MEMSTR(style->memMgr);

    return(result);
}

TsGlyph *
TsFontStyle_getGlyphLayers(TsFontStyle *style, TsInt32 glyphID, TsGlyphLayer layers)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(style);

    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), NULL);

    style->cachedGlyph = style->funcs->getGlyph(style->data, glyphID, style->cachedGlyph, layers);

    if (style->cachedGlyph != NULL)
        TsGlyph_copyHandle(style->cachedGlyph);

    return(style->cachedGlyph);
}


TsGlyph *
TsFontStyle_getGlyph(TsFontStyle *style, TsInt32 glyphID)
{
    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), NULL);

    return(TsFontStyle_getGlyphLayers(style, glyphID, TS_GLYPH_ALL_LAYERS));
}



TsResult
TsFontStyle_getGlyphMetrics(TsFontStyle *style, TsInt32 glyphID, TsGlyphMetrics *metrics)
{
    TsResult result;
    TsGlyph *glyph;

#ifdef TS_USE_GLYPH_METRICS_CACHE
    TsGlyphMetricsEntry *entry;
#endif

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(style);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(metrics);

    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), TS_ERR_FUNCTION_NOT_SUPPORTED);

    result = TS_OK;

#ifdef TS_USE_GLYPH_METRICS_CACHE
    entry = NULL;

    /* Check cache first */
    if (style->glyphMetrics != NULL)
    {
        entry = style->glyphMetrics + (glyphID & TS_GLYPHID_MASK);
        if (glyphID == entry->glyphID)
        {
            if (TS_GET_FLAG(entry->valid, (TS_GLYPH_METRICS_PIXEL_ADVANCE | TS_GLYPH_METRICS_BOUNDING_BOX)) )
            {
                metrics->pixelAdvance.x = TsFixed_init(entry->xAdvance);
                metrics->pixelAdvance.y = 0;
                metrics->advance.x = metrics->pixelAdvance.x;
                metrics->advance.y = 0;

                metrics->boundingBox.x1 = entry->x1;
                metrics->boundingBox.y1 = entry->y1;
                metrics->boundingBox.x2 = entry->x2;
                metrics->boundingBox.y2 = entry->y2;

                return TS_OK;
            }
        }
    }
#endif

    /* Not in cache so get glyph and extract metrics */

    if (style->funcs->getGlyphMetrics == NULL)
    {
        glyph = style->cachedGlyph = style->funcs->getGlyph(style->data, glyphID,
                                                        style->cachedGlyph, TS_GLYPH_ALL_LAYERS);
        if (glyph != NULL)
        {
            metrics->advance = TsGlyph_getAdvance(glyph);
            metrics->pixelAdvance = TsGlyph_getPixelAdvance(glyph);
            metrics->boundingBox = TsGlyph_getBoundingBox(glyph);
            TsGlyph_releaseExternalData(glyph);
        }
        else
        {
            TS_MEMSET(metrics, 0, sizeof(TsGlyphMetrics));
            result = TS_ERR;
        }
    }
    else
    {
        result = style->funcs->getGlyphMetrics(style->data, glyphID, metrics);
    }

    if (result == TS_OK)
    {
#ifdef TS_USE_GLYPH_METRICS_CACHE
        /* If this glyph is cachable then cache it */
        if (entry != NULL && glyphID < TS_GLYPHID_MAX && glyphID >= 0)
        {
            TsInt32 xAdvance;
            xAdvance = TsFixed_trunc(metrics->pixelAdvance.x);

            if (( (metrics->pixelAdvance.x & 0x0000FFFF) == 0) &&
                (ABS(xAdvance) < 128) &&
                (ABS(metrics->boundingBox.x1) < 128) &&
                (ABS(metrics->boundingBox.y1) < 128) &&
                (ABS(metrics->boundingBox.x2) < 128) &&
                (ABS(metrics->boundingBox.y2) < 128) &&
                (metrics->pixelAdvance.y == 0))
            {
                entry->glyphID = (TsUInt16)glyphID;
                entry->valid = TS_GLYPH_METRICS_PIXEL_ADVANCE |TS_GLYPH_METRICS_BOUNDING_BOX;
                entry->xAdvance = (TsInt8)xAdvance;
                entry->x1 = (TsInt8)metrics->boundingBox.x1;
                entry->y1 = (TsInt8)metrics->boundingBox.y1;
                entry->x2 = (TsInt8)metrics->boundingBox.x2;
                entry->y2 = (TsInt8)metrics->boundingBox.y2;
            }
        }
#endif
    }
    return result;
}


TsResult
TsFontStyle_getBoundingBox(TS_CONST TsFontStyle *style, TsRect *boundingBox)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(style);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(boundingBox);

    return(style->funcs->getBoundingBox(style->data, boundingBox));
}


TsResult
TsFontStyle_getGlyphAdvance(TsFontStyle *style, TsInt32 glyphID, TsPoint *advance)
{
#ifdef TS_USE_GLYPH_METRICS_CACHE
    TsGlyphMetricsEntry *entry;
#endif

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(style);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(advance);

    TS_RETURN_VALUE_IF_TRUE(TsFontStyle_isCFRfontStyle(style), TS_ERR_FUNCTION_NOT_SUPPORTED);

#ifdef TS_USE_GLYPH_METRICS_CACHE

    /* Check cache first */
    if (style->glyphMetrics != NULL)
    {
        entry = style->glyphMetrics + (glyphID & TS_GLYPHID_MASK);

        if (glyphID == entry->glyphID)
        {
            if (TS_GET_FLAG(entry->valid, TS_GLYPH_METRICS_PIXEL_ADVANCE))
            {
                advance->x = TsFixed_init(entry->xAdvance);
                advance->y = 0;
                return(TS_OK);
            }
        }
        else
        {
            TS_MEMSET(entry, 0, sizeof(TsGlyphMetricsEntry));
        }
    }
    else
        entry = NULL;
#endif


    /* Metric is not in cache so need to get it */
    if (style->funcs->getGlyphAdvance == NULL)
    {
        /* getGlyphAdvance is not defined so get the glyph, extract the metric and cache it if possible */
        style->cachedGlyph = style->funcs->getGlyph(style->data, glyphID, style->cachedGlyph, TS_GLYPH_ALL_LAYERS);
        if (style->cachedGlyph == NULL)
            return(TS_ERR);

        *advance = TsGlyph_getPixelAdvance(style->cachedGlyph);
        TsGlyph_releaseExternalData(style->cachedGlyph);
    }
    else
    {
        if (style->funcs->getGlyphAdvance(style->data, glyphID, advance) != TS_OK)
            return(TS_ERR);

        advance->y = -advance->y;
    }


#ifdef TS_USE_GLYPH_METRICS_CACHE
    /* If this metric is cachable then cache it */
    if (entry != NULL && glyphID < TS_GLYPHID_MAX && glyphID >= 0)
    {
        if ((advance->x & 0x0000FFFF) == 0 &&
            (advance->y == 0) &&
            (ABS(advance->x) < TS_FIXED_128))
        {
            entry->glyphID = (TsUInt16)glyphID;
            entry->valid |= TS_GLYPH_METRICS_PIXEL_ADVANCE;
            entry->xAdvance = (TsInt8)TsFixed_trunc(advance->x);
        }
    }
#endif

    return(TS_OK);
}


void
TsFontStyle_releaseGlyph(TS_CONST TsFontStyle *style, TsGlyph *glyph)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(style);

    if(TsFontStyle_isCFRfontStyle(style))
    {
        return;
    }
    if (glyph == style->cachedGlyph)
    {
        TsGlyph_releaseExternalData(glyph);
        TsGlyph_releaseHandle(glyph);
    }
    else
    {
        TsGlyph_delete(glyph);
    }
}


TsBool
TsFontStyle_compare(TS_CONST TsFontStyle *s1, TS_CONST TsFontStyle *s2)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(s1, FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(s2, FALSE);

    return (TsBool)((s1->baseFont == s2->baseFont) &&
        (s1->fontParam.size == s2->fontParam.size) &&
        (s1->fontParam.width == s2->fontParam.width) &&
        (s1->fontParam.skew == s2->fontParam.skew) &&
        (s1->fontParam.orientation == s2->fontParam.orientation) &&
        (s1->fontParam.bold_pct == s2->fontParam.bold_pct) &&
        (s1->fontParam.stroke_pct == s2->fontParam.stroke_pct) &&
        (s1->fontParam.edgeThickness == s2->fontParam.edgeThickness) &&
        (s1->fontParam.outlineOpacity == s2->fontParam.outlineOpacity) &&
        (s1->fontParam.shadowLength_x == s2->fontParam.shadowLength_x) &&
        (s1->fontParam.shadowLength_y == s2->fontParam.shadowLength_y) &&
        (s1->fontParam.emphasis == s2->fontParam.emphasis) &&
        (s1->fontParam.baseline == s2->fontParam.baseline) &&
        (s1->fontParam.edge == s2->fontParam.edge) &&
        (s1->fontParam.render == s2->fontParam.render) &&
        (s1->fontParam.renderFlags == s2->fontParam.renderFlags) &&
        ((s1->fontParam.useDefaultCSM == 0 && s2->fontParam.useDefaultCSM == 0) ||
         (s1->fontParam.useDefaultCSM != 0 && s2->fontParam.useDefaultCSM != 0)) &&
        (s1->fontParam.insideCutoff == s2->fontParam.insideCutoff) &&
        (s1->fontParam.outsideCutoff == s2->fontParam.outsideCutoff) &&
        (s1->fontParam.gamma == s2->fontParam.gamma) &&
        (s1->fontParam.sharpnessOffset == s2->fontParam.sharpnessOffset) &&
        (s1->fontParam.sharpnessSlope == s2->fontParam.sharpnessSlope) &&
        (s1->fontParam.thicknessOffset == s2->fontParam.thicknessOffset) &&
        (s1->fontParam.thicknessSlope == s2->fontParam.thicknessSlope)); 
}

#define TS_DEFAULT_FONT_SIZE    (TsFixed_init(20L))

void
TsFontParam_defaults(TsFontParam *fontParam)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(fontParam);

    fontParam->size = TS_DEFAULT_FONT_SIZE;
    fontParam->width = TS_FIXED_ZERO;
    fontParam->skew = TS_FIXED_ZERO;
    fontParam->orientation = TS_FIXED_ZERO;

    fontParam->bold_pct = TS_FIXED_ZERO;
    fontParam->stroke_pct = TS_FIXED_ZERO;
    fontParam->edgeThickness = TS_FIXED_ZERO;
    fontParam->outlineOpacity = TS_FIXED_ONE;
    fontParam->shadowLength_x = TS_FIXED_ZERO;
    fontParam->shadowLength_y = TS_FIXED_ZERO;

    fontParam->emphasis = TS_EMPHASIS_NORMAL;
    fontParam->baseline = TS_BASELINE_NORMAL;
    fontParam->edge = TS_EDGE_NORMAL;
    fontParam->render = TS_RENDER_DEFAULT;
    fontParam->renderFlags = 0;

    fontParam->useDefaultCSM = 0;
    fontParam->insideCutoff = 26214;    /* Ts_fixed value of 0.40 */
    fontParam->outsideCutoff = -36700;  /* Ts_fixed value of -0.56 */
    fontParam->gamma = 65536;

    fontParam->sharpnessOffset = TS_FIXED_ZERO;
    fontParam->sharpnessSlope  = TS_FIXED_ZERO;
    fontParam->thicknessOffset = TS_FIXED_ZERO;
    fontParam->thicknessSlope  = TS_FIXED_ZERO;
}

TsExternalUserData *
TsFontStyle_getExternalUserdata(TsFontStyle *style)
{
    TS_RETURN_EXTERNAL_USERDATA(style);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
