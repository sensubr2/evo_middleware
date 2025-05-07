/*****************************************************************************
 *
 *  tslayshp.c  - Layout object shaping methods
 *
 *  Copyright (C) 2010, 2011, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential
 *
 ****************************************************************************/

#include "pvlayout.h"
#include "otscript.h"
#include "pvlayctl.h"
#include "pvfont.h"
#include "pvtext.h"
#include "pvshaper.h"
#include "tsnfd.h"

#define TS_IS_VARIATION_SELECTOR(c) (((c >= 0x180B) && (c <= 0x180D)) || ((c >= 0xFE00) && (c <= 0xFE0F)) || ((c >= 0xE0100) && (c <= 0xE01EF)))

#define IS_UNICODE_MEETS_NOP_CRITERIA(t) (TsBool) (                                         \
    (t->character == TsUnicode_NOP) ||                                                      \
    ((TS_IS_VARIATION_SELECTOR(tIAp->character)) &&                                         \
    (tIAp->glyphID == TsGlyphID_NOP)))

#define IS_FALLBACK_IGNORES(t) (TsBool) (                                                   \
    (t->character == 0x180E)  /* MVS */ ||                                                  \
    (!TsUnicode_isPrint(t->character)) ||                                                   \
    (t->character == TS_CHAR_SOFT_HYPHEN) ||                                                \
    (t->character == TS_CHAR_TAB) ||                                                        \
    ((t->boundaryFlags & TS_REQUIRED_LINE_END) != 0))


static void
designUnits2pixels(void *data, TsFixed dupem, TS_CONST TsMatrix *m, TsInt16 xdu, TsInt16 ydu, TsFixed *xp, TsFixed *yp)
{
    /* convert from design units to pixels */
    TsFontStyle *fontStyle;

    fontStyle = (TsFontStyle *)data;
    TsFontStyle_designUnits2pixels(fontStyle, dupem, m, xdu, ydu, xp, yp);
}

static TsBool
getGPOSscale(void *data, TsUInt16 glyphID, TsUInt16 *du, TsMatrix *m, TsFixed *xppm, TsFixed *yppm)
{
    TsFontStyle *fontStyle;
    TsBool result;

    fontStyle = (TsFontStyle *)data;
    result = TsFontStyle_getGPOSscale(fontStyle, glyphID, du, m, xppm, yppm);

    return result;
}

static TsBool
getGPOSpoint(void *data, TsUInt16 glyphID, TsUInt16 pointIndex, TsFixed26_6 *x, TsFixed26_6 *y)
{
    /* may be NULL */
    TsFontStyle *fontStyle;
    TsBool result;

    fontStyle = (TsFontStyle *)data;
    result = TsFontStyle_getGPOSpoint(fontStyle, glyphID, pointIndex, x, y);

    return result;
}


static TsResult
mapChar(void *data, TsInt32 charID, TsInt32 *glyphID)
{
    /* map character to glyph index */
    TsFontStyle *fontStyle;
    TsResult result;

    fontStyle = (TsFontStyle *)data;
    result = TsFontStyle_mapChar(fontStyle, charID, glyphID);

    return result;
}

static TsResult
mapCharVariant(void *data, TsInt32 charID, TsInt32 varSelector, TsInt32 *glyphID)
{
    /* map character to glyph index */
    TsFontStyle *fontStyle;
    TsResult result;

    fontStyle = (TsFontStyle *)data;
    result = TsFontStyle_mapCharVariant(fontStyle, charID, varSelector, glyphID);

    return result;
}


static TsBool
getBoolMetric(void *data, TsShaperFontMetric metric)
{
    TsFontStyle *fontStyle;
    TsBool result;

    fontStyle = (TsFontStyle *)data;

    switch(metric)
    {
    case TS_SHAPER_FONT_IS_THAI_PRIVATE_USE_AREA_POPULATED:
        result = TsFontStyle_getBoolMetric(fontStyle, TS_FONT_IS_THAI_PRIVATE_USE_AREA_POPULATED);
        break;
    case TS_SHAPER_FONT_IS_PAIRWISE_KERNING_SUPPORTED:
        result = TsFontStyle_getBoolMetric(fontStyle, TS_FONT_IS_PAIRWISE_KERNING_SUPPORTED);
        break;
    default:
        result = FALSE;
    }

    return result;
}

void *
getTable(void *data, TsTag tag)
{
    TsFontStyle *fontStyle;

    fontStyle = (TsFontStyle *)data;
    return(TsFontStyle_getTable(fontStyle, tag));
}


TsResult
releaseTable(void *data, TS_CONST void *table)
{
    TsFontStyle *fontStyle;

    fontStyle = (TsFontStyle *)data;
    return(TsFontStyle_releaseTable(fontStyle, table));
}

static TsResult
getKerning(void *data, TsInt32 glyphID_1, TsInt32 glyphID_2, TsFixed *dx, TsFixed *dy)
{
    TsFontStyle *fontStyle;
    TsResult result;

    fontStyle = (TsFontStyle *)data;
    result = TsFontStyle_getKerning(fontStyle, glyphID_1, glyphID_2, dx, dy);

    return result;
}

static TsOtCache *
getOpenTypeCache(void *data)
{
#ifdef TS_USE_OPENTYPE_CACHE
    TsFontStyle *fontStyle;

    fontStyle = (TsFontStyle *)data;

    return TsFontStyle_getOpenTypeCache(fontStyle);
#else
    TS_UNUSED_PARAMETER(data);
    return NULL;
#endif
}



static TsOtLayout *
findOtLayout(void *data, TsTag script, TsTag langSys)
{
#ifndef TS_NO_OPENTYPE
    TsFontStyle *fontStyle;

    fontStyle = (TsFontStyle *)data;
    return TsFontStyle_findOtLayout(fontStyle, script, langSys);
#else
    TS_UNUSED_PARAMETER(data);
    TS_UNUSED_PARAMETER(script);
    TS_UNUSED_PARAMETER(langSys);
    return NULL; /* this won't even get called if TS_NO_OPENTYPE defined */
#endif
}


#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
static void initShaperFontFuncs(TsShaperFontFuncs *psff)
{
    psff->designUnits2pixels = designUnits2pixels;
    psff->getGPOSpoint =       getGPOSpoint;
    psff->mapChar =            mapChar;
    psff->mapCharVariant =     mapCharVariant;
    psff->getOpenTypeCache =   getOpenTypeCache;
    psff->findOtLayout =       findOtLayout;
    psff->getBoolMetric =      getBoolMetric;
    psff->getKerning =         getKerning;
    psff->getGPOSscale =       getGPOSscale;
    psff->getTable =           getTable;
    psff->releaseTable =       releaseTable; 
}
#else /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES */
TS_CONST TsShaperFontFuncs shaperFontFuncs =
{
    designUnits2pixels,
    getGPOSpoint,
    mapChar,
    mapCharVariant,
    getOpenTypeCache,
    findOtLayout,
    getBoolMetric,
    getKerning,
    getGPOSscale,
    getTable,
    (TsResult (*)(void *, void *)) releaseTable     /* typecast the pointer function for fix the linux warning*/
}; /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES */
#endif

static TsShaperFont *
createShaperFont(TsMemMgr *memMgr, TsFontStyle *fontStyle)
{
    TsShaperFont *shaperFont;
    TS_CONST TsShaperFontFuncs *funcs;
    void *data;
#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsShaperFontFuncs funcTable;    /* function pointer table */

    initShaperFontFuncs(&funcTable);
    funcs = &funcTable;
#else
    funcs = &shaperFontFuncs;
#endif

    data = fontStyle;
    shaperFont = TsShaperFont_new(memMgr, funcs, data);

    return shaperFont;
}


static TsInt32
findEndOfFontStyleRun(TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TS_CONST TsFontStyleWithRange *fontStyle)
{
    TsInt32 index;
    index = startIndex;
    do
    {
        index += 1;
    } while((index <= endIndex) && (!TS_NOT_IN_RANGE(shaperText->textInfoArray[index].sourceIndex, fontStyle->startIndex, fontStyle->endIndex)));
    index -= 1;

    return index;
}

static TsInt32
findEndOfLanguageRun(TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TS_CONST TsTagWithRange *language)
{
    TsInt32 index;
    index = startIndex;
    do
    {
        index += 1;
    } while((index <= endIndex) && (!TS_NOT_IN_RANGE(shaperText->textInfoArray[index].sourceIndex, language->startIndex, language->endIndex)));
    index -= 1;

    return index;
}

static TsResult
shape(TsLayout *layout)
{
    TsTagWithRange *language;
    TsTag currLanguage;

    TsFontStyleWithRange fontStyle;
    TsFontStyle *currFontStyle;
    TsInt32      fontStyleRunStartIndex;
    TsInt32      fontStyleRunEndIndex;

    TsInt32      languageRunStartIndex;
    TsInt32      languageRunEndIndex;

    TsInt32      arrayGrowth;
    TsResult     result;
    TsShaperText *shaperText;

    TsInt32      textStartIndex;
    TsInt32      textEndIndex;
    TsInt32      sourceIndex;

    result = TS_OK;

    language = &layout->attribCache.language;

    shaperText = &layout->chunkOfText;

    if(shaperText->textInfoArrayLen == 0)
        return TS_OK;

    textStartIndex = 0;
    textEndIndex = (shaperText->textInfoArrayLen - 1);

    fontStyle.pointer = TsText_getInternalFontStyle(layout->source, 0, &fontStyle.startIndex, &fontStyle.endIndex);
    if (fontStyle.pointer == NULL)
        return TS_ERR_DATA_HAS_NULL_PTR;

    /* process a run of text in the same font style */
    fontStyleRunStartIndex = textStartIndex;
    while(fontStyleRunStartIndex <= textEndIndex)
    {
        sourceIndex = shaperText->textInfoArray[fontStyleRunStartIndex].sourceIndex;
        if(TS_NOT_IN_RANGE(sourceIndex, fontStyle.startIndex, fontStyle.endIndex))
        {
            TsFontStyle_releaseHandle(fontStyle.pointer);
            fontStyle.pointer = TsText_getInternalFontStyle(layout->source, sourceIndex, &fontStyle.startIndex, &fontStyle.endIndex);
            if (fontStyle.pointer == NULL)
                return TS_ERR_DATA_HAS_NULL_PTR;
        }
        currFontStyle = fontStyle.pointer;
        fontStyleRunEndIndex = findEndOfFontStyleRun(shaperText, fontStyleRunStartIndex, textEndIndex, &fontStyle);

        if(layout->shaperFont == NULL)
        {
            layout->shaperFont = createShaperFont(layout->memMgr, currFontStyle);
            if(layout->shaperFont == NULL)
            {
                TsFontStyle_releaseHandle(fontStyle.pointer);
                return TS_ERR_DATA_HAS_NULL_PTR;
            }
        } else
        {
            TsShaperFont_setData(layout->shaperFont, currFontStyle);
        }

        /* process a run of text in the same language */
        languageRunStartIndex = fontStyleRunStartIndex;
        while(languageRunStartIndex <= fontStyleRunEndIndex)
        {
            sourceIndex = shaperText->textInfoArray[languageRunStartIndex].sourceIndex;
            if(TS_NOT_IN_RANGE(sourceIndex, language->startIndex, language->endIndex))
            {
                language->value = TsText_getLanguage(layout->source, sourceIndex, &language->startIndex, &language->endIndex);
            }
            currLanguage = language->value; /* language->value may be set to that of next run by findEndOfScriptRun(), so save currLanguage */
            languageRunEndIndex = findEndOfLanguageRun(shaperText, languageRunStartIndex, fontStyleRunEndIndex, language);

            TsShaper_optionsSetLanguage(layout->shaper, currLanguage);

            result = TsShaper_shape(layout->shaper, layout->shaperFont, shaperText, languageRunStartIndex, languageRunEndIndex, NULL, &arrayGrowth);
            if(result != TS_OK)
            {
                TsFontStyle_releaseHandle(fontStyle.pointer);
                TsShaperFont_clearData(layout->shaperFont);
                return result;
            }

            languageRunEndIndex += arrayGrowth;
            fontStyleRunEndIndex += arrayGrowth;
            textEndIndex += arrayGrowth;

            languageRunStartIndex = languageRunEndIndex + 1;
        }
        fontStyleRunStartIndex = fontStyleRunEndIndex + 1;
        TsShaperFont_clearData(layout->shaperFont);
    }

    TsFontStyle_releaseHandle(fontStyle.pointer);

    return result;
}

static TsResult
shapeBasicText(TsLayout * layout)
{
    /* like shape() only no script/language/bidi checking, so much faster for basic scripts like Latin & CJK */
    /* uses script = TsTag_Latn, and language = 0 (default) for OpenType */
    TsFontStyleWithRange fontStyle;
    TsFontStyle *currFontStyle;
    TsLength     arrayGrowth;
    TsResult     result;
    TsShaperText *shaperText;
    TsInt32      textEndIndex;
    TsInt32      sourceIndex;
    TsInt32      fontStyleRunStartIndex;
    TsInt32      fontStyleRunEndIndex;

    result = TS_OK;

    shaperText = &layout->chunkOfText;

    if(shaperText->textInfoArrayLen == 0)
        return TS_OK;

    textEndIndex = (shaperText->textInfoArrayLen - 1);

    fontStyle.pointer = TsText_getInternalFontStyle(layout->source, 0, &fontStyle.startIndex, &fontStyle.endIndex);
    if(fontStyle.pointer == NULL)
        return TS_ERR_DATA_HAS_NULL_PTR;

    /* process a run of text with a consistent font style */
    fontStyleRunStartIndex = 0;
    while(fontStyleRunStartIndex <= textEndIndex)
    {
        sourceIndex = shaperText->textInfoArray[fontStyleRunStartIndex].sourceIndex;
        if(TS_NOT_IN_RANGE(sourceIndex, fontStyle.startIndex, fontStyle.endIndex))
        {
            TsFontStyle_releaseHandle(fontStyle.pointer);
            fontStyle.pointer = TsText_getInternalFontStyle(layout->source, sourceIndex, &fontStyle.startIndex, &fontStyle.endIndex);
            if(fontStyle.pointer == NULL)
                return TS_ERR_DATA_HAS_NULL_PTR;
        }
        currFontStyle = fontStyle.pointer;
        fontStyleRunEndIndex = findEndOfFontStyleRun(shaperText, fontStyleRunStartIndex, textEndIndex, &fontStyle);

        if(layout->shaperFont == NULL)
        {
            layout->shaperFont = createShaperFont(layout->memMgr, currFontStyle);
            if(layout->shaperFont == NULL)
            {
                TsFontStyle_releaseHandle(fontStyle.pointer);
                return TS_ERR_DATA_HAS_NULL_PTR;
            }
        } else
        {
            TsShaperFont_setData(layout->shaperFont, currFontStyle);
        }

        result = TsShaperFont_mapChars(layout->shaperFont, shaperText, fontStyleRunStartIndex, fontStyleRunEndIndex, TRUE, &arrayGrowth);
        if(result != TS_OK)
        {
            TsFontStyle_releaseHandle(fontStyle.pointer);
            return result;
        }

        fontStyleRunEndIndex += arrayGrowth;
        textEndIndex += arrayGrowth;

        if (TsShaper_optionsGet(layout->shaper, TS_SHAPER_ENABLE_KERNING))
        {
            result = TsShaper_kern(layout->shaper, layout->shaperFont, shaperText, fontStyleRunStartIndex, fontStyleRunEndIndex);
            TS_CHECK_RESULT(result);
        }

        fontStyleRunStartIndex = fontStyleRunEndIndex + 1;
        TsShaperFont_clearData(layout->shaperFont);
    }

    TsFontStyle_releaseHandle(fontStyle.pointer);

    return result;
}

#ifndef TS_NO_NORMALIZATION

/* Reference: See "Q: What are the maximum expansion factors for the different normalization forms?":
 * http://www.unicode.org/faq/normalization.html
 */
#define MAX_DECOMPOSITION 4

static TsResult decomposeChar(TsShaperText *shaperText, TsInt32 index, TsInt32 *charIDs, TsInt32 *growth)
{
    TsResult result;
    TsUInt32 decompChar1, decompChar2;
    TsInt32 i, endIndex, charID, arrayIndex, lastValidIndex;

    i = index;
    endIndex = index;

    *growth = 0;

    while(i <= endIndex)
    {
        charID = shaperText->textInfoArray[i].character;

        if(TsNorm_decomposeChar(charID, &decompChar1, &decompChar2))
        {
            if(decompChar2 != 0)
            {
                result  = TsShaperText_splitCharacter(shaperText, i, decompChar1, decompChar2);
                TS_CHECK_RESULT(result);

                arrayIndex = i - index;

                lastValidIndex = MAX_DECOMPOSITION - 2;

                if(arrayIndex > lastValidIndex)
                {
                    TS_ASSERT(0);
                    return TS_ERR_ARGUMENT_OUT_OF_RANGE;
                }

                if(arrayIndex < lastValidIndex)
                {
                    TS_MEMMOVE((charIDs + arrayIndex + 2), (charIDs + arrayIndex + 1), (lastValidIndex - arrayIndex) * sizeof(TsInt32));
                }

                charIDs[arrayIndex] = decompChar1;
                charIDs[arrayIndex + 1] = decompChar2;
                endIndex++;
            }
            else
            {
                shaperText->textInfoArray[i].character = decompChar1;
                shaperText->textInfoArray[i].glyphID = TsGlyphID_UnmappedGlyph;
                charIDs[i - index] = decompChar1;
            }


            continue;
        }
        i++;
    }

    *growth = endIndex - index;

    return TS_OK;
}
#endif

static TsFont *determineFont(TS_CONST TsFallbackList *fallbackList, TsShaperText *shaperText, TsInt32 tiaIndex, TsInt32 tiaEndIndex, TsFallbackData *fallbackData)
{
    TsFont *determinedFont, *fallbackFont;
    TsInt32 glyphID;
    TsTag script;
    TsResult result;
    TS_CONST TsScriptRangesTableEntry *cachedScript;
    TsTextProcessInfo *tIAp = &shaperText->textInfoArray[tiaIndex];
    TsBool isCommonChar;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(shaperText);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fallbackData);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fallbackData->baseFont);
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fallbackData->currFont);

    fallbackData->growth = 0;

    tIAp->context = TS_CONTEXT_NONE;
    TsPositionAdjust_defaultPos(&tIAp->posDelta);

    /* Skip NOP glyphs - variant selectors and NOP characters */
    if(IS_UNICODE_MEETS_NOP_CRITERIA(tIAp))
    {
        tIAp->glyphID = TsGlyphID_NOP;
        if(TsFont_isCFRFont(fallbackData->currFont))
        {
            return TsFont_getCfeElement(fallbackData->baseFont, 0, fallbackData->language);
        }
        return NULL;
    }

    /* Ignore special characters like TAB, CR, LF, etc. */
    if(IS_FALLBACK_IGNORES(tIAp))
    {
        if(!fallbackData->isBaseFontResolved)
        {
            determinedFont = TsFont_mapCharExtended(fallbackData->baseFont, tIAp->character, fallbackData->language, &glyphID);
            TS_RETURN_NULL_IF_NULL(determinedFont);
            fallbackData->isBaseFontResolved = TRUE;
        }
        else
        {
            determinedFont = NULL;
            result = TsFont_mapChar(fallbackData->currFont, tIAp->character, &glyphID);
            TS_RETURN_NULL_IF_ERROR(result);
        }

        tIAp->glyphID = (TsUInt16)glyphID;
        return determinedFont;
    }

    cachedScript = DEFAULT_CACHED_SCRIPT;

    /* Skipping common characters like Digits, Punctuations, etc. if they are not missing in current font */
    script = determineScript(tIAp->character, &cachedScript);
    isCommonChar = !isStrongScriptTag(script);

    if(isCommonChar)
    {
        /* store first common character index of a continuous common chars cluster */
        if(!fallbackData->wasPrevCharCommon)
            fallbackData->tiaFirstCommonCharIndex = tiaIndex;
        fallbackData->wasPrevCharCommon = TRUE;
    }
    else
    {
        /* reset to -1 if a strong char encountered */
        if(!fallbackData->wasPrevCharCommon)
            fallbackData->tiaFirstCommonCharIndex = -1;
        fallbackData->wasPrevCharCommon = FALSE;
    }

    if(isCommonChar || ((tIAp->boundaryFlags & TS_GRAPHEME_START) == 0))
    {
        if(!fallbackData->isBaseFontResolved)
        {
            determinedFont = TsFont_mapCharExtended(fallbackData->baseFont, tIAp->character, fallbackData->language, &glyphID);
            TS_RETURN_NULL_IF_NULL(determinedFont);
            fallbackData->isBaseFontResolved = TRUE;
        }
        else
        {
            determinedFont = NULL;
            result = TsFont_mapChar(fallbackData->currFont, tIAp->character, &glyphID);
            TS_RETURN_NULL_IF_ERROR(result);
        }

        if(!TS_IS_MISSING_GLYPH(glyphID) || ((TsUnicode_isWhitespace(tIAp->character)) && (TsUnicode_getGeneralCategory(tIAp->character) != TS_GC_SEPARATOR_SPACE)) || TS_IS_VARIATION_SELECTOR(tIAp->character))
        {
            tIAp->glyphID = (TsUInt16)glyphID;
            return determinedFont;
        }

        if(determinedFont != NULL)
            TsFont_releaseHandle(determinedFont);
    }

    fallbackData->isBaseFontResolved = TRUE;

    if((tiaIndex != tiaEndIndex) && TS_IS_VARIATION_SELECTOR((tIAp + 1)->character))
    {
        /* Try to determine font based on variant cmap */
        /*   TsFallbackList_mapCharVariant should be entered only if glyph is not present in basefont and fallback is ON  */

        determinedFont = TsFont_mapCharVariantExtended(fallbackData->baseFont, tIAp->character, (tIAp + 1)->character, fallbackData->language, &glyphID);

        if(!TS_IS_MISSING_GLYPH(glyphID))
        {
            tIAp->glyphID = (TsUInt16)glyphID;
            (tIAp + 1)->glyphID = TsGlyphID_NOP;
            return determinedFont;
        }
        else if(fallbackData->needsFallback)
        {
            fallbackFont = TsFallbackList_mapCharVariant(fallbackList, tIAp->character, (tIAp + 1)->character, fallbackData->language, &glyphID);

            if(fallbackFont != NULL)
            {
                TsFont_releaseHandle(determinedFont);
                tIAp->glyphID = (TsUInt16)glyphID;
                (tIAp + 1)->glyphID = TsGlyphID_NOP;
                return fallbackFont;
            }
        }

        TsFont_releaseHandle(determinedFont);
    }

    /* Try to determine font based on normal cmap */
    /* TsFallbackList_mapChar should be entered only if glyph is not present in basefont and fallback is ON  */

    determinedFont = TsFont_mapCharExtended(fallbackData->baseFont, tIAp->character, fallbackData->language, &glyphID);

    if(!TS_IS_MISSING_GLYPH(glyphID))
    {
        tIAp->glyphID = (TsUInt16)glyphID;
        return determinedFont;
    }
    else if(fallbackData->needsFallback)
    {
        fallbackFont = TsFallbackList_mapChar(fallbackList, tIAp->character, fallbackData->language, &glyphID);

        if(fallbackFont != NULL)
        {
            TsFont_releaseHandle(determinedFont);
            tIAp->glyphID = (TsUInt16)glyphID;
            return fallbackFont;
        }
    }

#ifndef TS_NO_NORMALIZATION
    {
        /* Try to determine font by decomposing the character */

        TsInt32 charIDs[MAX_DECOMPOSITION];

        TS_MEMSET(charIDs, 0, sizeof(TsInt32) * MAX_DECOMPOSITION);

        result = decomposeChar(shaperText, tiaIndex, charIDs, &fallbackData->growth);
        TS_ASSERT_AND_RETURN_NULL_IF_ERROR(result);

        if(fallbackData->growth > 0)
        {
            TsFont *maxMatchedFont;
            TsInt32 i, maxNumMatched = 0, baseNumMatched = 0;
            TsInt32 glyphIDs[MAX_DECOMPOSITION];

            TS_MEMSET(glyphIDs, 0, sizeof(TsInt32) * MAX_DECOMPOSITION);

            shaperText->decompositionOccurred = TRUE;

            TsFont_releaseHandle(determinedFont);

            /* Try to find the decomposed characters in the base font.*/
            determinedFont = TsFont_mapChars(fallbackData->baseFont, charIDs, fallbackData->language, fallbackData->growth + 1, glyphIDs, &baseNumMatched);

            /* First character or base character is given the highest priority (+10) for a match */
            /* TsFallbackList_mapChars should be entered only if glyphs for all decomposed characters are not present in basefont and fallback is ON */
            /* This may still not find all the glyphs for decomposed characters. But will still return a font with maximum matches */
            if(baseNumMatched != (fallbackData->growth + 11) && fallbackData->needsFallback)
            {
                TsInt32 maxMatchGlyphIDs[MAX_DECOMPOSITION];
                TS_MEMSET(maxMatchGlyphIDs, 0, sizeof(TsInt32) * MAX_DECOMPOSITION);

                maxMatchedFont = TsFallbackList_mapChars(fallbackList, charIDs, fallbackData->language, fallbackData->growth + 1, maxMatchGlyphIDs, &maxNumMatched);

                /* If a fallback font has more matches than the basefont, set determinedFont to that.*/
                if(maxNumMatched > baseNumMatched)
                {
                    TS_MEMCPY(glyphIDs, maxMatchGlyphIDs, (fallbackData->growth + 1) * sizeof(TsInt32));
                    TsFont_releaseHandle(determinedFont);
                    determinedFont = maxMatchedFont;
                }
                else if(maxMatchedFont != NULL)
                {
                    TsFont_releaseHandle(maxMatchedFont);
                }
            }

            tIAp = &shaperText->textInfoArray[tiaIndex];

            for(i = 0; i <= fallbackData->growth; i++)
            {
                (tIAp + i)->glyphID = (TsUInt16)glyphIDs[i];
            }

            return determinedFont;
        }
    }
#endif

    /* If character is still missing, then default it from baseFont */
    tIAp->glyphID = TsGlyphID_MissingGlyph;

    return determinedFont;
}

static TsBool charRequiresSwitch(TS_CONST TsTextProcessInfo *tIAp, TsInt32 tiaIndex, TsInt32 tiaFirstCommonCharIndex)
{
    TsUInt16 boundaryFlags = tIAp->boundaryFlags;
    TsBool isPotentialLineEnd = ((boundaryFlags & TS_POTENTIAL_LINE_END) != 0);
    TsBool isGraphemeStart = ((boundaryFlags & TS_GRAPHEME_START) != 0);
    TsBool isGraphemeEnd = ((boundaryFlags & TS_GRAPHEME_END) != 0);

    /* if a character is not grapheme end or,
       if it is not a potential line end and is not part of some other grapheme */
    return (!isGraphemeEnd ||
               (!isPotentialLineEnd &&
               isGraphemeStart && isGraphemeEnd &&
               (tiaFirstCommonCharIndex != -1) &&
               (tiaIndex >= tiaFirstCommonCharIndex))
            );
}

static TsInt32 determineCluster(TsFont *font, TsLayout *layout, TsInt32 tiaIndex, TsFallbackData *fallbackData, TsInt32 fontStyleRunStartIndex)
{
    TsTextProcessInfo *tIAp;
    TsInt32 glyphID;
    TsBool isGraphemeStart, isBreak = FALSE;
    TsInt32 tiaFirstCommonCharIndex = fallbackData->tiaFirstCommonCharIndex;
    TsBool isCurrCharCommon = fallbackData->wasPrevCharCommon;
    TsShaperText *shaperText = &layout->chunkOfText;
    TsResult result;
    TS_CONST TsScriptRangesTableEntry *cachedScript = DEFAULT_CACHED_SCRIPT;
    TsTag script;

    TS_ASSERT(tiaIndex >= 0);

    tIAp = &shaperText->textInfoArray[tiaIndex];
    isGraphemeStart = ((tIAp->boundaryFlags & TS_GRAPHEME_START) != 0);

    /* if the current character is not a grapheme start or there are some common characters before current character */
    if(!isGraphemeStart || (tiaFirstCommonCharIndex != -1))
    {
        /* if current character is not a grapheme start and is also missing from all
         * the fonts, then it will definitely be a default glyph, so leave this */
        if(TS_IS_MISSING_GLYPH(tIAp->glyphID) && !isGraphemeStart)
        {
            return -1;
        }
        else if(!isGraphemeStart || !isCurrCharCommon) /* if current character is not common or not grapheme start */
        {
            /* Move to previous character */
            tIAp--;
            tiaIndex--;

            /* keep moving backwards until grapheme start (if current character is in middle of grapheme) or
               common characters and potential line end */
            while((tiaIndex >= fontStyleRunStartIndex) && charRequiresSwitch(tIAp, tiaIndex, tiaFirstCommonCharIndex))
            {
                if(tIAp->glyphID != TsGlyphID_NOP)
                {
                    TsFont_mapChar(font, tIAp->character, &glyphID);

                    /* if current character is a grapheme end and is missing, then break */
                    if(TS_IS_MISSING_GLYPH(glyphID))
                    {
                        if((tIAp->boundaryFlags & TS_GRAPHEME_END) != 0)
                            break;
                        else if(isCurrCharCommon || tiaFirstCommonCharIndex != -1)
                        {
                            isBreak = TRUE;
                            break ;
                        }
                    }

                    tIAp->glyphID = (TsUInt16)glyphID;
                }
                tiaIndex--;
                tIAp--;

                if(tiaFirstCommonCharIndex == -1)
                {
                    script = determineScript(tIAp->character, &cachedScript);
                    isCurrCharCommon = !isStrongScriptTag(script);
                }
            }

            if((tiaIndex >= 0) && ((tiaIndex < fontStyleRunStartIndex) || isBreak ))
            {
                if(isBreak)
                {
                    fontStyleRunStartIndex = tiaIndex+1;
                }

                /* If we cross the font style boundary and do not found the grapheme start
                or if current character is missing and next character is not the grapheme start,
                then we have to break the grapheme and insert a user defined base character */

                /* Check if current character is pre-base Thai mark */
                if(TS_IS_THAI_PREPEND(tIAp->character))
                {
                    /* insert a non-breaking space after current pre-base Thai mark */
                    result = TsShaperText_append(shaperText, fontStyleRunStartIndex-1, 1);
                    if (result != TS_OK) return (TsInt32)result;

                    shaperText->textInfoArray[fontStyleRunStartIndex ].character = TsLayoutOptions_getBaseChar(layout->options);

                    /* use the source index of the diacritic */
                    shaperText->textInfoArray[fontStyleRunStartIndex ].sourceIndex = shaperText->textInfoArray[fontStyleRunStartIndex -1].sourceIndex;

                    /* Map the newly added base character with the current font */
                    TsFont_mapChar(fallbackData->currFont, shaperText->textInfoArray[fontStyleRunStartIndex ].character, &glyphID);
                    shaperText->textInfoArray[fontStyleRunStartIndex ].glyphID = (TsUInt16)glyphID;

                    fontStyleRunStartIndex++;
                    tIAp = &shaperText->textInfoArray[tiaIndex];
                    tIAp ++;
                }
                else
                {
                    result = TsShaperText_insert(shaperText, fontStyleRunStartIndex, 1);
                    if (result != TS_OK) return (TsInt32)result;

                    shaperText->textInfoArray[fontStyleRunStartIndex].character = TsLayoutOptions_getBaseChar(layout->options);

                    /* use the source index of the diacritic */
                    shaperText->textInfoArray[fontStyleRunStartIndex].sourceIndex = shaperText->textInfoArray[fontStyleRunStartIndex+1].sourceIndex;

                    /* Map the newly added base character with the current font */
                    TsFont_mapChar(font, shaperText->textInfoArray[fontStyleRunStartIndex].character, &glyphID);
                    shaperText->textInfoArray[fontStyleRunStartIndex].glyphID = (TsUInt16)glyphID;

                    tIAp = &shaperText->textInfoArray[tiaIndex];
                }

                /* increment the array growth */
                fallbackData->growth++;

                /* Set the grapheme boundaries */
                shaperText->textInfoArray[fontStyleRunStartIndex].boundaryFlags |= TS_GRAPHEME_START;
                shaperText->textInfoArray[fontStyleRunStartIndex-1].boundaryFlags |= TS_GRAPHEME_END;
            }
            return (tIAp + 1)->sourceIndex;
        }
    }

    return tIAp->sourceIndex;
}

static TsResult
createInternalFontStyles(TsLayout *layout, TsInt32 sourceParaEndIndex)
{
    TsFontStyleWithRange fontStyle;
    TsInt32 tiaIndex;
    TsInt32 sourceNextRunStartIndex;
    TsInt32 sourceIndex;
    TsFont *nextFont = NULL;
    TsInt32 sourceCurrentRunStartIndex;
    TsInt32 fontStyleRunEndIndex;
    TsInt32 fontStyleRunStartIndex;
    TsFontStyle *internalFontStyle;
    TsFallbackList *fallbackList;
    TsInt32 fb_count;
    TsResult result = TS_OK;
    TsTagWithRange *language;
    TsInt32 languageRunEndIndex;
    TsBool isCFRPresent, fallbackPresent = FALSE;
    TsInt32 tiaLength = layout->chunkOfText.textInfoArrayLen;
    TsInt32 sourceEndIndex;
    TsFallbackData fallbackData;

    language = &layout->attribCache.language;

    /* If fallback list is not set, or list is empty then internal font styles will be same as user font styles,
     * So, we do not need to create internal font styles. See TsText_getInternalFontStyle */
    fallbackList = TsText_getFallbackList(layout->source);

    isCFRPresent = TS_GET_FLAG(layout->source->properties, TS_TEXT_HAS_CFR_FONTSTYLE); /* Check if CFR fontstyle is present. */

    if(fallbackList != NULL)
    {
        fb_count = TsFallbackList_getCount(fallbackList);
        if(fb_count != 0)
        {
            fallbackPresent = TRUE;
        }
    }

    if(!fallbackPresent && !isCFRPresent) /* Return if either of fallback list or CFR fontstyle is not present */
    {
        TsFallbackList_releaseHandle(fallbackList);
        return TS_OK;
    }

    TS_MEMSET(&fallbackData, 0, sizeof(TsFallbackData));

    /* check if font fallback layout option is enabled or not.
     * If fallback option is disabled, then we just need to copy user font styles to internal font styles.
     * This is required as TsText_getInternalFontStyle cannot take care of this and cannot return user font styles if this option is disabled.
     */
    fallbackData.needsFallback = TsLayoutOptions_get2(layout->options, TS_ENABLE_FONT_FALLBACK) && fallbackPresent;

    tiaIndex = 0;

    while(tiaIndex < tiaLength)
    {
        TsBool needCFRProcessing;
        sourceIndex = layout->chunkOfText.textInfoArray[tiaIndex].sourceIndex;
        sourceCurrentRunStartIndex = sourceIndex;
        fontStyleRunStartIndex = tiaIndex;

        /* Get the user font style for the sourceIndex */
        fontStyle.pointer = TsText_getFontStyle(layout->source, sourceIndex, &fontStyle.startIndex, &fontStyle.endIndex);
        if (fontStyle.pointer == NULL)
        {
            result = TS_ERR_DATA_HAS_NULL_PTR;
            break;
        }

        /* Find actual end of font style run for current paragraph */
        fontStyleRunEndIndex = findEndOfFontStyleRun(&layout->chunkOfText, tiaIndex, tiaLength - 1, &fontStyle);

        /* Get the user font for this run */
        fallbackData.baseFont = TsFontStyle_getFont(fontStyle.pointer);
        if(fallbackData.baseFont == NULL)
        {
            TsFontStyle_releaseHandle(fontStyle.pointer);
            result = TS_ERR_DATA_HAS_NULL_PTR;
            break;
        }

        if(fontStyleRunEndIndex == tiaLength - 1)
            sourceEndIndex = sourceParaEndIndex;
        else
            sourceEndIndex = layout->chunkOfText.textInfoArray[fontStyleRunEndIndex + 1].sourceIndex - 1;

        /* Check if current fontstyle is CFR fontstyle */
        needCFRProcessing = TsFontStyle_isCFRfontStyle(fontStyle.pointer);

        /* Intially set the internal font style for CFR font using 1st component font */
        if(!needCFRProcessing)
        {
            /* First set the internal font style same as user font style */
            result = TsText_setInternalFontStyle(layout->source, fontStyle.pointer, sourceIndex, sourceEndIndex);
            if(TS_IS_ERROR(result))
            {
                TsFont_releaseHandle(fallbackData.baseFont);
                TsFontStyle_releaseHandle(fontStyle.pointer);
                break;
            }
        }

        fallbackData.currFont = TsFont_copyHandle(fallbackData.baseFont);

        if(fallbackData.needsFallback || needCFRProcessing)
        {
            TsFontParam fontParam;

            /* Store user font style parameters. This will be used to create internal font styles.*/
            TsFontStyle_getFontParams(fontStyle.pointer, &fontParam);

            while(tiaIndex <= fontStyleRunEndIndex)
            {
                sourceIndex = layout->chunkOfText.textInfoArray[tiaIndex].sourceIndex;

                language->value = TsText_getLanguage(layout->source, sourceIndex, &language->startIndex, &language->endIndex);
                fallbackData.language = language->value;
                languageRunEndIndex = findEndOfLanguageRun(&layout->chunkOfText, tiaIndex, fontStyleRunEndIndex, language);

                if(needCFRProcessing)
                    fallbackData.isBaseFontResolved = FALSE;
                else
                    fallbackData.isBaseFontResolved = TRUE;

                fallbackData.tiaFirstCommonCharIndex = -1;
                fallbackData.wasPrevCharCommon = FALSE;

                while(tiaIndex <= languageRunEndIndex)
                {
                    /* determine font for the current character, this font can be the user font or a font from fallback list
                    * This call will also map the character to respective glypphID.
                    */
                    nextFont = determineFont(fallbackList, &layout->chunkOfText, tiaIndex, fontStyleRunEndIndex, &fallbackData);
                    if(nextFont != NULL)
                    {
                        /* if current character is missing from previous font, we need to break font style run */
                        if(fallbackData.currFont != nextFont)
                        {
                            /* determine cluster of characters needed to be mapped to single font */
                            sourceNextRunStartIndex = determineCluster(nextFont, layout, tiaIndex, &fallbackData, fontStyleRunStartIndex);
                            if(sourceNextRunStartIndex == -1)
                            {
                                if(tiaIndex == 0)
                                {
                                    TsFont_releaseHandle(fallbackData.currFont);
                                    fallbackData.currFont = nextFont;
                                }
                                else
                                {
                                    TsFont_releaseHandle(nextFont);
                                }
                                tiaIndex += fallbackData.growth + 1;
                                fontStyleRunEndIndex += fallbackData.growth;
                                languageRunEndIndex += fallbackData.growth;
                                tiaLength += fallbackData.growth;
                                continue;
                            }

                            if((fallbackData.currFont != fallbackData.baseFont) && (sourceCurrentRunStartIndex <= sourceNextRunStartIndex))
                            {
                                /* will create internal font style only if the font is not the user font, it is already present otherwise */
                                internalFontStyle = TsFontStyleMgr_getFontStyle(layout->internalFontStyleMgr, fallbackData.currFont, &fontParam);
                                TsText_setInternalFontStyle(layout->source, internalFontStyle, sourceCurrentRunStartIndex, sourceNextRunStartIndex - 1);
                                TsFontStyle_releaseHandle(internalFontStyle);
                            }

                            /* update previous font as current */
                            TsFont_releaseHandle(fallbackData.currFont);
                            fallbackData.currFont = nextFont;
                            sourceCurrentRunStartIndex = sourceNextRunStartIndex;
                        }
                        else
                        {
                            TsFont_releaseHandle(nextFont);
                        }
                    }
                    tiaIndex += fallbackData.growth + 1;
                    fontStyleRunEndIndex += fallbackData.growth;
                    languageRunEndIndex += fallbackData.growth;
                    tiaLength += fallbackData.growth;
                }
            }

            /* Handling for last run */
            if(fallbackData.currFont != fallbackData.baseFont)
            {
                if(fontStyleRunEndIndex == tiaLength - 1)
                    sourceEndIndex = sourceParaEndIndex;
                else
                    sourceEndIndex = layout->chunkOfText.textInfoArray[fontStyleRunEndIndex + 1].sourceIndex - 1;

                internalFontStyle = TsFontStyleMgr_getFontStyle(layout->internalFontStyleMgr, fallbackData.currFont, &fontParam);
                TsText_setInternalFontStyle(layout->source, internalFontStyle, sourceCurrentRunStartIndex, sourceEndIndex);
                TsFontStyle_releaseHandle(internalFontStyle);
            }

            layout->chunkOfText.mappingRequired = FALSE;
        }
        TsFont_releaseHandle(fallbackData.baseFont);
        TsFont_releaseHandle(fallbackData.currFont);
        tiaIndex = fontStyleRunEndIndex + 1;
        TsFontStyle_releaseHandle(fontStyle.pointer);
    }

    TsFallbackList_releaseHandle(fallbackList);

    return result;
}

TsResult
TsLayout_markBoundariesAndShape(TsLayout *layout, TsInt32 sourceParaEndIndex)
{
    TsResult result;
    TsInt32 arrayGrowth;
    TsBool value;

    /* we don't need to mark boundaries for string-based mode if this is simple text like Latin unless we're truncating */
    if((layout->mode != TS_LAYOUT_MODE_STRING_BASED)            ||
       TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_SHAPING) ||
       TS_GET_FLAG(layout->properties, TS_LAYOUT_TRUNCATING)    ||
       TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_CFR_FONTSTYLE))
    {
        if((layout->mode == TS_LAYOUT_MODE_STRING_BASED) &&
           TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_THAI) &&
           (!TS_GET_FLAG(layout->properties, TS_LAYOUT_TRUNCATING)))
        {
            /* if this is string-based Thai and we're not truncating, then we don't need to do dictionary lookups for Thai word boundaries */
            TsShaper_optionsSet(layout->shaper, TS_SHAPER_DISABLE_THAI_LINE_BREAKING, TRUE);

            result = TsShaper_markBoundaries(layout->shaper, &layout->chunkOfText, layout->control->thaiDict, 0, (layout->chunkOfText.textInfoArrayLen - 1), &arrayGrowth);
            TS_CHECK_RESULT(result);

            /* restore the setting */
            value = TsLayoutOptions_get(layout->options, TS_DISABLE_THAI_LINE_BREAKING);
            TsShaper_optionsSet(layout->shaper, TS_SHAPER_DISABLE_THAI_LINE_BREAKING, value);
        } else
        {
            result = TsShaper_markBoundaries(layout->shaper, &layout->chunkOfText, layout->control->thaiDict, 0, (layout->chunkOfText.textInfoArrayLen - 1), &arrayGrowth);
            TS_CHECK_RESULT(result);
        }
    }

    layout->chunkOfText.mappingRequired = TRUE;

    if((layout->mode != TS_LAYOUT_MODE_STRING_BASED) || (TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_CFR_FONTSTYLE)))
    {
        /* Check if fallback list is applied, if yes then create internal font style ranges and map characters to respective glyphIDs and fonts */
        createInternalFontStyles(layout, sourceParaEndIndex);
    }

    /* ToDo: move bidi mirrored chars code into shaper */
#ifndef TS_NO_BIDIRECTIONAL
    /* Now that line breaks have been marked, but before any shaping is done, mirror any characters that need it. */
    /* Note: ideally processMirroredChars() would happen in TsBidi_reorderByLevels(), but since shaping happens
         before that, we do it here. */
    if (TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_BIDI))
    {
        TsShaper_bidiMirrorChars(layout->shaper, &layout->chunkOfText, 0, layout->chunkOfText.textInfoArrayLen -1);
    }
#endif

    if(TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_SHAPING))
    {
        result = shape(layout);
    }
    else
    {
        result = shapeBasicText(layout); /* much faster than shape, but no script/language/bidi checking */
    }

    if ((layout->chunkOfText.decompositionOccurred) &&
        (FALSE == TsLayoutOptions_get1(layout->options, TS_DISABLE_DIACRITICS_POSITIONING)) &&
        (FALSE == TS_GET_FLAG(layout->properties, TS_LAYOUT_IS_ROTATED)))
        TS_SET_FLAG(layout->properties, TS_LAYOUT_NEEDS_DPS);


    return result;
}
