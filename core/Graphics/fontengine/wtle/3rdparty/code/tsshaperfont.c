/*****************************************************************************
 *
 *  tsshaperfont.c  - Implementation of TsShaperFont interface
 *
 *  Copyright (C) 2010, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#include "tsshaperfont.h"
#include "pvshaperfont.h"
#include "pvshapertext.h"
#include "tsnfd.h"

/* #define TS_DEBUG_OPENTYPE_CACHE */

#define TS_IS_VARIATION_SELECTOR(c) (((c >= 0x180B) && (c <= 0x180D)) || ((c >= 0xFE00) && (c <= 0xFE0F)) || ((c >= 0xE0100) && (c <= 0xE01EF)))

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsShaperFont *
TsShaperFont_new(TsMemMgr *memMgr, TS_CONST TsShaperFontFuncs *funcs, void *data)
{
    TsShaperFont *shaperFont;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(funcs);

    TS_SET_MEMSTR(memMgr, "TsShaperFont_new");
    shaperFont = TsMemMgr_malloc(memMgr, sizeof(TsShaperFont));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(shaperFont);
    TS_MEMSET(shaperFont, 0, sizeof(TsShaperFont));

    shaperFont->memMgr = TsMemMgr_copyHandle(memMgr);


#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    shaperFont->funcTable = *funcs;
    shaperFont->funcs = &shaperFont->funcTable;
#else
    shaperFont->funcs = funcs;
#endif

    shaperFont->data = data;

    if ((data != NULL) && (shaperFont->funcs->getOpenTypeCache != NULL))
        shaperFont->openTypeCache = shaperFont->funcs->getOpenTypeCache(data);

#ifdef TS_USE_EXTERNAL_USERDATA
    shaperFont->externalUserData.deleteIt = NULL;
    shaperFont->externalUserData.pRefCount = NULL;

    if (TsExternalUserData_init(TsObjectId_TsShaperFont, (void*)shaperFont, &shaperFont->externalUserData) != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        TsShaperFont_delete(shaperFont);
        return (NULL);
    }
#endif /* TS_USE_EXTERNAL_USERDATA */

    return (TsShaperFont_copyHandle(shaperFont));
}


void
TsShaperFont_setData(TsShaperFont *shaperFont, void *data)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(shaperFont);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(data);

    TS_ASSERT(shaperFont->data == NULL);

    shaperFont->data = data;

    if (shaperFont->funcs->getOpenTypeCache != NULL)
        shaperFont->openTypeCache = shaperFont->funcs->getOpenTypeCache(data);
}

void
TsShaperFont_clearData(TsShaperFont *shaperFont)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(shaperFont);

    shaperFont->openTypeCache = NULL;
    shaperFont->data = NULL;
}

void
TsShaperFont_delete(TsShaperFont *shaperFont)
{
    if (shaperFont != NULL)
    {
        if (shaperFont->refCount <= 1)
        {
            TsMemMgr *memMgr;

            memMgr = shaperFont->memMgr;
            TS_DELETE_EXTERNAL_USERDATA(shaperFont);

            TS_SET_MEMSTR(memMgr, "TsShaperFont_delete");
            TsMemMgr_free(memMgr, shaperFont);
            TS_CLEAR_MEMSTR(memMgr);
            TsMemMgr_releaseHandle(memMgr);
        }
        else
        {
            shaperFont->refCount--;
            TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(shaperFont);
        }
    }
}


TsShaperFont *
TsShaperFont_copyHandle(TsShaperFont *shaperFont)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(shaperFont);

    shaperFont->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(shaperFont);

    return (shaperFont);
}


void
TsShaperFont_releaseHandle(TsShaperFont *shaperFont)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(shaperFont);

    if (shaperFont->refCount <= 1)
    {
        TsShaperFont_delete(shaperFont);
    }
    else
    {
        shaperFont->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(shaperFont);
    }
}


TsExternalUserData *
TsShaperFont_getExternalUserdata(TsShaperFont *shaperFont)
{
    TS_RETURN_EXTERNAL_USERDATA(shaperFont);
}


TsResult
TsShaperFont_mapChar(TS_CONST TsShaperFont *shaperFont, TsInt32 charID, TsInt32 *glyphID)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperFont);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(glyphID);

    return(shaperFont->funcs->mapChar(shaperFont->data, charID, glyphID));
}

TsResult
TsShaperFont_mapCharVariant(TS_CONST TsShaperFont *shaperFont, TsInt32 charID, TsInt32 varSelector, TsInt32 *glyphID)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperFont);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(glyphID);

    return(shaperFont->funcs->mapCharVariant(shaperFont->data, charID, varSelector, glyphID));
}


TsResult
TsShaperFont_mapChars(TS_CONST TsShaperFont *shaperFont, TsShaperText *shaperText,
              TsInt32 startIndex, TsInt32 endIndex,
              TsBool setContext,
              TsInt32 *arrayGrowth
)
{
    TsInt32 originalEndIndex;
    TsInt32 glyphID;
    TsTextProcessInfo *currChar;
    TsInt32 index;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(arrayGrowth);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperFont);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperText);

    result = TS_OK;

    originalEndIndex = endIndex;
    *arrayGrowth = 0;

    index = startIndex;
    while(index <= endIndex)
    {
        currChar = &shaperText->textInfoArray[index];

        if((shaperText->mappingRequired) || (currChar->glyphID == TsGlyphID_UnmappedGlyph))
        {
            if((index < endIndex) && TS_IS_VARIATION_SELECTOR((currChar+1)->character))
            {
                result = TsShaperFont_mapCharVariant(shaperFont, currChar->character, (currChar+1)->character, &glyphID);
                TS_CHECK_RESULT(result);

                if(glyphID == TsGlyphID_MissingGlyph)
                {
                    result = TsShaperFont_mapChar(shaperFont, currChar->character, &glyphID);
                    TS_CHECK_RESULT(result);
                } else
                {
                    (currChar+1)->glyphID = TsGlyphID_NOP;
                    index++; /* skip the variation selector character the next time around */
                }
            } else
            {
                result = TsShaperFont_mapChar(shaperFont, currChar->character, &glyphID);
                TS_CHECK_RESULT(result);
            }

            if((glyphID == TsGlyphID_MissingGlyph) && TS_IS_VARIATION_SELECTOR(currChar->character))
            {
                glyphID = TsGlyphID_NOP; /* hide the variation selector if it doesn't map to a real glyph */
            }
                
#ifndef TS_NO_NORMALIZATION
            if(glyphID == TsGlyphID_MissingGlyph)
            {
                if ((currChar->character != TS_CHAR_CR) && (currChar->character != TS_CHAR_LF)) /* ignore common "missing glyphs" for CR/LF */
                {
                    TsUInt32 decompChar1, decompChar2;

                    if(TsNorm_decomposeChar(currChar->character, &decompChar1, &decompChar2))
                    {
                        shaperText->decompositionOccurred = TRUE;
                        if(decompChar2 != 0)
                        {
                            result = TsShaperText_splitCharacter(shaperText, index, decompChar1, decompChar2);
                            TS_CHECK_RESULT(result);
                            endIndex += 1;
                        }
                        else
                        {
                            shaperText->textInfoArray[index].character = decompChar1;
                            shaperText->textInfoArray[index].glyphID = TsGlyphID_UnmappedGlyph;
                        }
                        continue;
                    }
                }
            }
#endif
            currChar->glyphID = (TsUInt16)glyphID;

            if(setContext)
                currChar->context = TS_CONTEXT_NONE;

            TsPositionAdjust_defaultPos(&currChar->posDelta);
        }
        index++;
    }

    *arrayGrowth = (endIndex - originalEndIndex);

    return result;
}


TsBool
TsShaperFont_getBoolMetric(TS_CONST TsShaperFont *shaperFont, TsShaperFontMetric metric)
{

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(shaperFont, FALSE);

    return(shaperFont->funcs->getBoolMetric(shaperFont->data, metric));
}

void *
TsShaperFont_getTable(TS_CONST TsShaperFont *shaperFont, TsTag tag)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(shaperFont);

    return(shaperFont->funcs->getTable(shaperFont->data, tag));
}

TsResult
TsShaperFont_releaseTable(TS_CONST TsShaperFont *shaperFont, void *table)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperFont);

    return(shaperFont->funcs->releaseTable(shaperFont->data, table));
}


TsResult
TsShaperFont_getKerning(TS_CONST TsShaperFont *shaperFont, TsInt32 glyphID_1, TsInt32 glyphID_2, TsFixed *dx, TsFixed *dy)
{

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperFont);

    return(shaperFont->funcs->getKerning(shaperFont->data, glyphID_1, glyphID_2, dx, dy));
}

#ifndef TS_NO_OPENTYPE

static void
designUnits2pixels(TS_CONST TsShaperFont *shaperFont,
                               TsFixed dupem, TS_CONST TsMatrix *m,
                               TsInt16 xdu, TsInt16 ydu,
                               TsFixed *xp, TsFixed *yp)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(shaperFont);

    shaperFont->funcs->designUnits2pixels(shaperFont->data, dupem, m, xdu, ydu, xp, yp);
}

static TsBool
getGPOSscale(TS_CONST TsShaperFont *shaperFont, TsUInt16 glyphID, TsUInt16 *du, TsMatrix *matrix, TsFixed *xppm, TsFixed *yppm)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(shaperFont, 0);

    return (shaperFont->funcs->getGPOSscale(shaperFont->data, glyphID, du, matrix, xppm, yppm));
}

static TsBool
getGPOSpoint(TS_CONST TsShaperFont *shaperFont, TsUInt16 glyphID,
                         TsUInt16 pointIndex, TsFixed26_6 *x, TsFixed26_6 *y)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(shaperFont, 0);

    return (shaperFont->funcs->getGPOSpoint(shaperFont->data, glyphID, pointIndex, x, y));
}

TsOtLayout *
TsShaperFont_findOtLayout(TS_CONST TsShaperFont *shaperFont, TsTag script, TsTag langSys)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(shaperFont);

    return shaperFont->funcs->findOtLayout(shaperFont->data, script, langSys);
}

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
extern void InitWordBlockFuncs(TsOtWordBlockFuncs *pf);
#else
extern TS_CONST TsOtWordBlockFuncs textProcessInfoArray_otWordBlockFuncs;
#endif /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES */

TsResult
TsShaperFont_otShape(TsShaperFont *shaperFont, TsShaperText *shaperText, TS_CONST TsOtLayout *layout)
{
    TsOtScaledFont otScaledFont;
    TsResult result;
    TsUInt16 cacheGlyphID1, cacheGlyphID2;
    TsInt32 cacheLength;
    TsUInt32 index;
    TsOtCacheEntry *cachedGlyph;
#ifdef TS_DEBUG_OPENTYPE_CACHE
    static TsInt32 cacheSpaceHits = 0, cache1Hits = 0, cache2Hits = 0, cacheAttempts = 0;
#endif
    TsOtWordBlock wordBlock;
    TS_CONST TsOtWordBlockFuncs *funcs;
#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsOtWordBlockFuncs funcTable;    /* function pointer table */
#endif

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperFont);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperText);

    result = TS_OK;
    cacheLength = 0;
    cacheGlyphID1 = 0;
    cacheGlyphID2 = 0;
#ifdef TS_DEBUG_OPENTYPE_CACHE
    cacheAttempts += 1;
#endif
    if(shaperFont->openTypeCache != NULL)
    {
        if(shaperText->subArrayLength == 1)
        {
            cacheLength = 1;
            if(shaperText->textInfoArray[shaperText->subArrayStart].character == TS_CHAR_SPACE)
            {
                if(shaperFont->openTypeCache->otSpaceGlyphID != TsGlyphID_MissingGlyph)
                {
                    shaperText->textInfoArray[shaperText->subArrayStart].glyphID = shaperFont->openTypeCache->otSpaceGlyphID;
#ifdef TS_DEBUG_OPENTYPE_CACHE
                    cacheSpaceHits += 1;
                    TS_PRINTF(("cacheSpaceHits: %3ld, cache1Hits: %3ld, cache2Hits: %3ld, cacheAttempts: %3ld\n", cacheSpaceHits, cache1Hits, cache2Hits, cacheAttempts));
#endif
                    return result;
                }
            }
            else if(shaperFont->openTypeCache->ot1GlyphCache != NULL)
            {
                cacheGlyphID1 = shaperText->textInfoArray[shaperText->subArrayStart].glyphID;
                index = cacheGlyphID1 & TS_OT_1GLYPH_CACHE_MASK;
                cachedGlyph = &shaperFont->openTypeCache->ot1GlyphCache[index];
                if ((cachedGlyph->inputGlyphID == cacheGlyphID1)
                 && (cachedGlyph->context == shaperText->textInfoArray[shaperText->subArrayStart].context))
                {
                    shaperText->textInfoArray[shaperText->subArrayStart].glyphID = cachedGlyph->outputGlyphID;
                    shaperText->textInfoArray[shaperText->subArrayStart].posDelta = cachedGlyph->posDelta;
#ifdef TS_DEBUG_OPENTYPE_CACHE
                    cache1Hits += 1;
                    TS_PRINTF(("cacheSpaceHits: %3ld, cache1Hits: %3ld, cache2Hits: %3ld, cacheAttempts: %3ld\n", cacheSpaceHits, cache1Hits, cache2Hits, cacheAttempts));
#endif
                    return result;
                }
            }
        } else if ((shaperFont->openTypeCache->ot2GlyphCache != NULL) && (shaperText->subArrayLength == 2))
        {
            cacheLength = 2;
            cacheGlyphID1 = shaperText->textInfoArray[shaperText->subArrayStart + 0].glyphID;
            cacheGlyphID2 = shaperText->textInfoArray[shaperText->subArrayStart + 1].glyphID;
            index = ((((TsUInt32)(cacheGlyphID1 & TS_OT_2GLYPH_CACHE_MASK) << TS_OT_2GLYPH_CACHE_SHIFT)
                    |  (TsUInt32)(cacheGlyphID2 & TS_OT_2GLYPH_CACHE_MASK)) << 1);
            cachedGlyph = &shaperFont->openTypeCache->ot2GlyphCache[index];
            if ((cachedGlyph[0].inputGlyphID == cacheGlyphID1)
             && (cachedGlyph[1].inputGlyphID == cacheGlyphID2)
             && (cachedGlyph[0].context == shaperText->textInfoArray[shaperText->subArrayStart + 0].context)
             && (cachedGlyph[1].context == shaperText->textInfoArray[shaperText->subArrayStart + 1].context))
            {
                shaperText->textInfoArray[shaperText->subArrayStart + 0].glyphID = cachedGlyph[0].outputGlyphID;
                shaperText->textInfoArray[shaperText->subArrayStart + 1].glyphID = cachedGlyph[1].outputGlyphID;
                shaperText->textInfoArray[shaperText->subArrayStart + 0].posDelta = cachedGlyph[0].posDelta;
                shaperText->textInfoArray[shaperText->subArrayStart + 1].posDelta = cachedGlyph[1].posDelta;
#ifdef TS_DEBUG_OPENTYPE_CACHE
                cache2Hits += 1;
                TS_PRINTF(("cacheSpaceHits: %3ld, cache1Hits: %3ld, cache2Hits: %3ld, cacheAttempts: %3ld\n", cacheSpaceHits, cache1Hits, cache2Hits, cacheAttempts));
#endif
                return result;
            }
        }
    }

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    InitWordBlockFuncs(&funcTable);
    funcs = &funcTable;
#else
    funcs = &textProcessInfoArray_otWordBlockFuncs;
#endif
    TsOtWordBlock_init(&wordBlock, shaperText, funcs);

    otScaledFont.scaledFontData = shaperFont;
    otScaledFont.designUnits2Pixels = (void (*)(void *, TsFixed dupem, TsMatrix *m, TsInt16, TsInt16, TsFixed *, TsFixed *))designUnits2pixels;
    otScaledFont.getGPOSpoint = (TsBool (*)(void *, TsUInt16, TsUInt16, TsFixed26_6 *, TsFixed26_6 *))getGPOSpoint;
    otScaledFont.getGPOSscale = (TsBool (*)(void *, TsUInt16, TsUInt16 *, TsMatrix *, TsFixed *, TsFixed *))getGPOSscale;

    result = TsOtLayout_shape(layout, &wordBlock, otScaledFont);

    if(shaperFont->openTypeCache != NULL)
    {
        if ((cacheLength == 1)
         && (shaperText->subArrayLength == 1))
        {
            if(shaperText->textInfoArray[shaperText->subArrayStart].character == TS_CHAR_SPACE)
            {
                shaperFont->openTypeCache->otSpaceGlyphID = shaperText->textInfoArray[shaperText->subArrayStart].glyphID;
            }
            else if (shaperFont->openTypeCache->ot1GlyphCache != NULL)
            {
                index = cacheGlyphID1 & TS_OT_1GLYPH_CACHE_MASK;
                cachedGlyph = &shaperFont->openTypeCache->ot1GlyphCache[index];
                cachedGlyph->inputGlyphID  = cacheGlyphID1;
                cachedGlyph->context       = shaperText->textInfoArray[shaperText->subArrayStart].context;
                cachedGlyph->outputGlyphID = shaperText->textInfoArray[shaperText->subArrayStart].glyphID;
                cachedGlyph->posDelta      = shaperText->textInfoArray[shaperText->subArrayStart].posDelta;
            }
        } else if ((cacheLength == 2)
         && (shaperText->subArrayLength == 2)
         && (shaperFont->openTypeCache->ot2GlyphCache != NULL))
        {
            index = (((cacheGlyphID1 & TS_OT_2GLYPH_CACHE_MASK) << TS_OT_2GLYPH_CACHE_SHIFT)
                    | (cacheGlyphID2 & TS_OT_2GLYPH_CACHE_MASK));
            cachedGlyph = &shaperFont->openTypeCache->ot2GlyphCache[index << 1];

            cachedGlyph[0].inputGlyphID  = cacheGlyphID1;
            cachedGlyph[0].context       = shaperText->textInfoArray[shaperText->subArrayStart + 0].context;
            cachedGlyph[0].outputGlyphID = shaperText->textInfoArray[shaperText->subArrayStart + 0].glyphID;
            cachedGlyph[0].posDelta      = shaperText->textInfoArray[shaperText->subArrayStart + 0].posDelta;

            cachedGlyph[1].inputGlyphID  = cacheGlyphID2;
            cachedGlyph[1].context       = shaperText->textInfoArray[shaperText->subArrayStart + 1].context;
            cachedGlyph[1].outputGlyphID = shaperText->textInfoArray[shaperText->subArrayStart + 1].glyphID;
            cachedGlyph[1].posDelta      = shaperText->textInfoArray[shaperText->subArrayStart + 1].posDelta;
        }
#ifdef TS_DEBUG_OPENTYPE_CACHE
        TS_PRINTF(("cacheSpaceHits: %3ld, cache1Hits: %3ld, cache2Hits: %3ld, cacheAttempts: %3ld\n", cacheSpaceHits, cache1Hits, cache2Hits, cacheAttempts));
#endif
    }

    return result;
}


#endif /* TS_NO_OPENTYPE */


/*lint -fpn*/ /* turn off checking for NULL pointer issues */


