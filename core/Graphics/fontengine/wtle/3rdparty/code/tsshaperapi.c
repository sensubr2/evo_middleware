/*****************************************************************************
 *
 *  tsshaperapi.c  - Implementation of public World Type Shaper API functions.
 *
 *  Copyright (C) 2010, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#include "tsshaperapi.h"
#include "tseudata.h"
#include "tsunicde.h"
#include "pvshaper.h"
#include "otscript.h"
#include "tsshaperbidi.h"
#include "pvotlayout.h"

/**************************************************************************** */

#define TS_IS_INLINE_IMAGE(x) (((x.boundaryFlags & TS_INLINE_IMAGE) != 0) || (x.character == TsUnicode_NOP))


static TsResult
shapeGeneric(TsShaperText *shaperText,
#ifndef TS_NO_OPENTYPE
             TS_CONST TsOtLayout * openTypeTables,
#endif
             TsInt32 startIndex, TsInt32 endIndex,
             TsShaperFont *shaperFont, TsInt32 *arrayGrowth)
{
    TsResult result;

    TS_ASSERT(endIndex >= startIndex);

    *arrayGrowth = 0;

    result = TsShaperFont_mapChars(shaperFont, shaperText, startIndex, endIndex, TRUE, arrayGrowth);
    TS_CHECK_RESULT(result);

#ifndef TS_NO_OPENTYPE
    if (openTypeTables != NULL)
    {
        
        result = TsShaper_doOpenTypeProcessing(shaperText, startIndex, (endIndex + *arrayGrowth), openTypeTables, shaperFont, arrayGrowth);
    }
#endif
    return result;
}


#ifndef TS_NO_INDIC


static void
clearGraphemeBoundaries(TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex)
{
    TsInt32 index;

    for(index = startIndex; index <= endIndex; index++)
    {
        shaperText->textInfoArray[index].boundaryFlags &= ~(TS_GRAPHEME_START | TS_GRAPHEME_END);
    }
}


static TsResult
shapeIndic(TsShaper *shaper, TsShaperText *shaperText, TsTag script,
           TsOtLayout * openTypeTables,
           TsInt32 startIndex, TsInt32 endIndex,
           TsShaperFont *shaperFont, TsInt32 *arrayGrowth)
{
    TsResult result;

    if ((TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_COMPLEX_SHAPING) == FALSE) &&
        (openTypeTables != NULL) &&
        (TsOtLayout_hasGSUB(openTypeTables))
        )
    {
        /* If TsIndicControl isn't yet created then do it now */
        if (shaper->indicControl == NULL)
        {
            shaper->indicControl = TsIndicControl_new(shaper->memMgr);
        }

        if (shaper->indicControl != NULL)
        {
            clearGraphemeBoundaries(shaperText, startIndex, endIndex);
            TsOtLayout_getGSUBScript(openTypeTables, &script);
            TsIndicControl_init(shaper->indicControl, shaperText, openTypeTables, startIndex, endIndex, shaperFont, script, TsShaperOptions_getBaseChar(shaper->options));
            switch(script)
            {
                case TsTag_beng: /* Bengali */
                case TsTag_bng2: /* Bengali v2*/
                    result = TsShaper_shapeBengali(shaper->indicControl, arrayGrowth);
                    break;
                case TsTag_deva: /* Devanagari */
                case TsTag_dev2: /* Devanagari v2 */
                    result = TsShaper_shapeDevanagari(shaper->indicControl, arrayGrowth);
                    break;
                case TsTag_gujr: /* Gujarati */
                case TsTag_gjr2: /* Gujarati v2*/
                    result = TsShaper_shapeGujarati(shaper->indicControl, arrayGrowth);
                    break;
                case TsTag_guru: /* Gurmukhi */
                case TsTag_gur2: /* Gurmukhi v2 */
                    result = TsShaper_shapeGurmukhi(shaper->indicControl, arrayGrowth);
                    break;
                case TsTag_knda: /* Kannada */
                case TsTag_knd2: /* Kannada v2 */
                    result = TsShaper_shapeKannada(shaper->indicControl, arrayGrowth);
                    break;
                case TsTag_mlym: /* Malayalam  */
                case TsTag_mlm2: /* Malayalam v2 */
                    result = TsShaper_shapeMalayalam(shaper->indicControl, arrayGrowth);
                    break;
                case TsTag_orya: /* Oriya */
                case TsTag_ory2: /* Oriya v2 */
                    result = TsShaper_shapeOriya(shaper->indicControl, arrayGrowth);
                    break;
                case TsTag_sinh: /* Sinhala */
                    result = TsShaper_shapeSinhala(shaper->indicControl, arrayGrowth);
                    break;
                case TsTag_telu: /* Telugu */
                case TsTag_tel2: /* Telugu v2*/
                    result = TsShaper_shapeTelugu(shaper->indicControl, arrayGrowth);
                    break;
                case TsTag_taml: /* Tamil */
                case TsTag_tml2: /* Tamil v2 */
                    result = TsShaper_shapeTamil(shaper->indicControl, arrayGrowth);
                    break;
                default:
                    result = shapeGeneric(shaperText, openTypeTables, startIndex, endIndex, shaperFont, arrayGrowth);
                    break;
                }
        }
        else
        {
            result = shapeGeneric(shaperText, openTypeTables, startIndex, endIndex, shaperFont, arrayGrowth);
        }
    }
    else
    {
        result = shapeGeneric(shaperText, openTypeTables, startIndex, endIndex, shaperFont, arrayGrowth);
    }
    /* idea: get rid of the three shapeGeneric calls above, or at least reduce to only one call */

    return result;
}

#endif /* TS_NO_INDIC */


static TsResult
shapeHebrew(TsShaperText *shaperText,
#ifndef TS_NO_OPENTYPE
            TS_CONST TsOtLayout *openTypeTables,
#endif
    TsInt32 startIndex, TsInt32 endIndex, TsShaperFont *shaperFont, TsBool bidiDisabled, TsInt32 *arrayGrowth)
{
    TsResult result;

#ifndef TS_NO_OPENTYPE
    /* if bidi is disabled, Hebrew OpenType ligatures substitutions will not work correctly, so disable OpenType for Hebrew */
    if (bidiDisabled)
        openTypeTables = NULL;

    result = shapeGeneric(shaperText, openTypeTables, startIndex, endIndex, shaperFont, arrayGrowth);
#else
    TS_UNUSED_PARAMETER(bidiDisabled);
    result = shapeGeneric(shaperText, startIndex, endIndex, shaperFont, arrayGrowth);
#endif

    return result;
}


static TsResult
shapeRun(TsShaper *shaper, TsShaperText *shaperText, TsTag script, TsInt32 startIndex,
      TsInt32 endIndex, TsTag language, TsShaperFont *shaperFont, TsInt32 *arrayGrowth)
{
#ifndef TS_NO_OPENTYPE
    TsOtLayout *openTypeTables;
#endif
    TsBool useShapeGeneric;
    TsResult result;

    result = TS_OK;
    *arrayGrowth = 0;

    /* the following two lines of code prevents sequences such as the following
       from forming grapheme clusters:  IndicChar + IndicHalant + LatinChar */
    shaperText->textInfoArray[startIndex].boundaryFlags |= TS_GRAPHEME_START;
    shaperText->textInfoArray[endIndex].boundaryFlags |= TS_GRAPHEME_END;

    if((script == TsTag_Zyyy) || (script == TsTag_Qaai))
    {
        /* if we were not able to resolve "common" or "inherited" characters to
           a specific script, use the default script */
        script = TsShaperOptions_getDefaultScript(shaper->options);
    }

#ifndef TS_NO_OPENTYPE
    if (TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_OPENTYPE_LAYOUT) == FALSE)
    {
        /* figure out if OT services are available for this font/script combo */
        openTypeTables = TsShaperFont_findOtLayout(shaperFont, script, language);
    } else
    {
        openTypeTables = NULL;
    }
#endif


    /* Idea: make this table-driven */
    /* shape */
    useShapeGeneric = TRUE;
    switch(script)
    {
#ifndef TS_NO_ARABIC
    case TsTag_arab: /* Arabic (incl. Urdu, Farsi, etc.) */
        if (TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_COMPLEX_SHAPING) == FALSE)
        {
            TsBool bidiDisabled;
            bidiDisabled = ((TsBool)(TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_BIDI)));

#ifndef TS_NO_OPENTYPE
            result = TsShaper_shapeArabic(shaperText, openTypeTables, startIndex, endIndex, shaperFont, bidiDisabled, arrayGrowth);
#else
            result = TsShaper_shapeArabic(shaperText, startIndex, endIndex, shaperFont, bidiDisabled, arrayGrowth);
#endif
            useShapeGeneric = FALSE;
        }
        break;
#endif /* TS_NO_ARABIC */

    case TsTag_hebr: /* Hebrew     */
        if (TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_COMPLEX_SHAPING) == FALSE)
        {
            TsBool bidiDisabled;
            bidiDisabled = ((TsBool)(TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_BIDI)));

#ifndef TS_NO_OPENTYPE
            result = shapeHebrew(shaperText, openTypeTables, startIndex, endIndex, shaperFont, bidiDisabled, arrayGrowth);
#else
            result = shapeHebrew(shaperText, startIndex, endIndex, shaperFont, bidiDisabled, arrayGrowth);
#endif
            useShapeGeneric = FALSE;
        }
        break;

#ifndef TS_NO_NKO
    case TsTag_nko:  /* Nko        */
        if (TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_COMPLEX_SHAPING) == FALSE)
        {
#ifndef TS_NO_OPENTYPE
            result = TsShaper_shapeNko(shaperText, openTypeTables, startIndex, endIndex, shaperFont, arrayGrowth);
#else
            result = TsShaper_shapeNko(shaperText, startIndex, endIndex, shaperFont, arrayGrowth);
#endif
            useShapeGeneric = FALSE;
        }
        break;
#endif /* TS_NO_NKO */

#ifndef TS_NO_INDIC
    case TsTag_beng: /* Bengali    */
    case TsTag_deva: /* Devanagari */
    case TsTag_gujr: /* Gujarati   */
    case TsTag_guru: /* Gurmukhi   */
    case TsTag_knda: /* Kannada    */
    case TsTag_mlym: /* Malayalam  */
    case TsTag_orya: /* Oriya      */
    case TsTag_sinh: /* Sinhala    */
    case TsTag_taml: /* Tamil      */
    case TsTag_telu: /* Telugu     */
        result = shapeIndic(shaper, shaperText, script, openTypeTables, startIndex, endIndex, shaperFont, arrayGrowth);
        useShapeGeneric = FALSE;
        break;
    case TsTag_khmr: /* Khmer      */
        result = TsShaper_shapeKhmer(shaperText, openTypeTables, startIndex, endIndex, shaperFont, arrayGrowth);
        useShapeGeneric = FALSE;
        break;
#endif /* TS_NO_INDIC */

    case TsTag_thai: /* Thai       */
#ifndef TS_NO_OPENTYPE
        result = TsShaper_shapeThai(shaperText, openTypeTables, startIndex, endIndex, shaperFont, arrayGrowth);
#else
        result = TsShaper_shapeThai(shaperText, startIndex, endIndex, shaperFont, arrayGrowth);
#endif
        useShapeGeneric = FALSE;
        break;

#ifndef TS_NO_OPENTYPE
    case TsTag_mong: /* Mongolian  */
        result = TsShaper_shapeMongolian(shaperText, openTypeTables, startIndex, endIndex, shaperFont, arrayGrowth);
        useShapeGeneric = FALSE;
        break;
#endif

    case TsTag_tibt: /* Tibetan    */
        /* the default OpenType shaping is sufficient for Tibetan */
        /* useShapeGeneric is TRUE by default (see above) */
        break;

    default:         /* Default */
        /* useShapeGeneric is TRUE by default (see above) */
        break;
    }
    if(useShapeGeneric)
    {
#ifndef TS_NO_OPENTYPE
        result = shapeGeneric(shaperText, openTypeTables, startIndex, endIndex, shaperFont, arrayGrowth);
#else
        result = shapeGeneric(shaperText, startIndex, endIndex, shaperFont, arrayGrowth);
#endif
    }

    /* Silence Lint warnings */

#ifdef TS_NO_OPENTYPE
    TS_UNUSED_PARAMETER(language);
#endif

    return result;
}

TsBool
isStrongScriptTag(TsTag script)
{
    if((script == TsTag_Qaai) || (script == TsTag_Zyyy))
        return FALSE;
    else
        return TRUE;
}

static TsBool
isPotentialLineBreak(TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 index)
{

    if((shaperText->textInfoArray[index].boundaryFlags & TS_POTENTIAL_LINE_END) != 0)
    {
        /* don't break up words (esp. Arabic words) containing soft hyphens */
        if(shaperText->textInfoArray[index].character != TS_CHAR_SOFT_HYPHEN)
        {
            /* don't break up a run of Thai */
            if(!((index > startIndex) &&
               TS_IS_THAI(shaperText->textInfoArray[index].character) &&
               TS_IS_THAI(shaperText->textInfoArray[index-1].character)))
            {
                return TRUE; /* end of line break run if potential line end (unless it is a soft hyphen or within a run of Thai) */
            }
        }
    }

    return FALSE;
}

static TsLength
findEndOfScriptRun(TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsTag *script, TS_CONST TsScriptRangesTableEntry ** cachedScript)
{
    TsInt32 index;
    TsTag        currScript;
    TsTextProcessInfo *currChar;
    TsInt32 lastPotentialScriptBreak = -1;
    TsInt32 lastGraphemeStartOfWeakChar = -1;

    index = startIndex;

    currChar = &shaperText->textInfoArray[index];
    *script = determineScript(currChar->character, cachedScript);

    while(index <= endIndex)
    {
        currChar = &shaperText->textInfoArray[index];
        currScript = determineScript(currChar->character, cachedScript);

        if(index != endIndex)
        {
            if(((shaperText->textInfoArray[index  ].boundaryFlags & TS_REQUIRED_LINE_END) != 0) || /* end of line break run if required line end */
               (((shaperText->textInfoArray[index  ].boundaryFlags & TS_GRAPHEME_END) != 0) &&
               (TS_IS_INLINE_IMAGE(shaperText->textInfoArray[index  ]) != 
                TS_IS_INLINE_IMAGE(shaperText->textInfoArray[index+1]))))/*lint !e731*/
            {
                index++;
                break;  /* treat transitions to/from inline images as if they were a potential line breaks */
            }
        }

        if(isStrongScriptTag(currScript))
        {
            if(!isStrongScriptTag(*script))
            {
                *script = currScript;
            }

            if(currScript == *script)
            {
                lastPotentialScriptBreak = -1;
            }
            else
            {
                if(lastPotentialScriptBreak != -1)
                {
                    index = lastPotentialScriptBreak + 1;
                }
                else if((lastGraphemeStartOfWeakChar != -1) && ((shaperText->textInfoArray[index].boundaryFlags & TS_GRAPHEME_START) == 0))
                {
                    index = lastGraphemeStartOfWeakChar;
                }

                break;
            }
            lastGraphemeStartOfWeakChar = -1;
        }
        else if((shaperText->textInfoArray[index].boundaryFlags & TS_GRAPHEME_START) != 0)
        {
            lastGraphemeStartOfWeakChar =  index;
        }

        if(isPotentialLineBreak(shaperText, startIndex, index))
        {
            lastPotentialScriptBreak = index;
        }

        index++;
    }

    index--;
    return index;
}

static TsResult
padIsolatedDiacriticsWithSpaces(TS_CONST TsShaper *shaper, TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 *arrayGrowth)
{
    TsTextProcessInfo *currChar;
    TsInt32 index;
    TsBool  prevCharWasNonSpacingMark;
    TsBool  prevCharWasValidBaseChar;
    TsBool  prevCharWasPunctuationMark;
    TsBool  prevCharWasPlainSpace;
    TsBool  isNonSpacing;
    TsBool  isEnclosingMark;
    TsBool  isThaiExtend;
    TsBool  isThaiPrepend;
    TsBool  isLetterOther;
    TsBool  prevCharWasThaiPrepend;
    TsBool  isMarkChar;
    TsBool  isPrevCharNotValid;
    TsBool  isPrint;
    TsResult result;
    TsInt32 thaiPrependIndex;
    TsTag script, currScript;
    TS_CONST TsScriptRangesTableEntry * cachedScript;
    TsGeneralCategory generalCategory;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperText);

    prevCharWasNonSpacingMark = FALSE;
    prevCharWasValidBaseChar = FALSE;
    prevCharWasPlainSpace = FALSE;
    isEnclosingMark = FALSE;
    prevCharWasThaiPrepend = FALSE;
    prevCharWasPunctuationMark = FALSE;

    *arrayGrowth = 0;
    result = TS_OK;

    /* inserts spaces before "floating" diacritics */
    index = startIndex;

    cachedScript = DEFAULT_CACHED_SCRIPT;
    currChar = &shaperText->textInfoArray[index];
    script = determineScript(currChar->character, &cachedScript);

    while(index <= endIndex)
    {
        currChar = &shaperText->textInfoArray[index];
        TsUnicode_getDPSInfo(currChar->character, &isNonSpacing, &isPrint, &isEnclosingMark);
        currScript = determineScript(currChar->character, &cachedScript);
        generalCategory = TsUnicode_getGeneralCategory(currChar->character);
        isLetterOther = (generalCategory == TS_GC_LETTER_OTHER);
        isThaiExtend = isLetterOther && TS_IS_THAI_EXTEND(currChar->character);
        isThaiPrepend = isLetterOther && TS_IS_THAI_PREPEND(currChar->character);

        /* a non-spacing, enclosing, or spacing combining mark, or a post-base Thai mark in the "Letter, other" category */
        isMarkChar = isNonSpacing || isEnclosingMark || (generalCategory == TS_GC_MARK_SPACING_COMBINING) || isThaiExtend;

        isPrevCharNotValid = (!(prevCharWasNonSpacingMark || prevCharWasValidBaseChar)) || (prevCharWasPlainSpace) ||
                             (isStrongScriptTag(currScript) && isStrongScriptTag(script) && (currScript != script)) ||
                             (isStrongScriptTag(currScript) && prevCharWasPunctuationMark); /* check if current character is a strong character and previous is punctuation mark */

        if(isMarkChar)
        {
            if(isPrevCharNotValid)
            {
                /* insert a non-breaking space before this non-spacing mark */
                result = TsShaperText_insert(shaperText, index, 1);
                TS_CHECK_RESULT(result);

                shaperText->textInfoArray[index].character = TsShaperOptions_getBaseChar(shaper->options);
                /* shaperText->textInfoArray[index].character = TS_CHAR_NO_BREAK_SPACE; */ /* NO-BREAK SPACE -- the default */
                /* shaperText->textInfoArray[index].character = TS_CHAR_DOTTED_CIRCLE;  */ /* DOTTED CIRCLE */

                /* use the source index of the diacritic */
                shaperText->textInfoArray[index].sourceIndex = shaperText->textInfoArray[index+1].sourceIndex;

                index++;
                endIndex++;
                *arrayGrowth += 1;
            }
            prevCharWasNonSpacingMark = TRUE;
            prevCharWasValidBaseChar = FALSE;
            prevCharWasPlainSpace = FALSE;
            prevCharWasPunctuationMark = FALSE;
        } else
        {
            prevCharWasNonSpacingMark = FALSE;
            prevCharWasPlainSpace = FALSE;
            prevCharWasPunctuationMark = FALSE;
            if(TsUnicode_isPunctuationMark(currChar->character))
            {
                prevCharWasPunctuationMark = TRUE;
            }

            if(!isThaiPrepend && (isPrint || TsUnicode_isBaseSpace(currChar->character)) && (currChar->character != TS_CHAR_LINE_SEPARATOR))
            {
                prevCharWasValidBaseChar = TRUE;
                if(currChar->character == TS_CHAR_SPACE)
                    prevCharWasPlainSpace = TRUE;
            } else
            {
                prevCharWasValidBaseChar = FALSE;
                if((currChar->character == TS_CHAR_ZWNJ) || (currChar->character == TS_CHAR_ZWJ))
                {
                    prevCharWasValidBaseChar = TRUE;
                }
            }
        }


        thaiPrependIndex = -1;

        if(isThaiPrepend)
        {
            if((index < endIndex) && ((TsUnicode_getGeneralCategory((currChar + 1)->character) == TS_GC_LETTER_OTHER) && TS_IS_THAI_PREPEND((currChar + 1)->character)))
                thaiPrependIndex = index;
        }
        else if (prevCharWasThaiPrepend)
        {
            isPrevCharNotValid = (!(prevCharWasNonSpacingMark || prevCharWasValidBaseChar)) || (prevCharWasPlainSpace) ||
                                 (isStrongScriptTag(currScript) && isStrongScriptTag(script) && (currScript != script))||
                                 (isStrongScriptTag(script) && prevCharWasPunctuationMark); /* check if current character is a strong character and previous is punctuation mark */

            /* At this point isPrevCharNotValid is pointing to current character and prevCharWasThaiPrepend is to previous one */
            if(isMarkChar || isPrevCharNotValid)
                thaiPrependIndex = index - 1;
        }

        if(thaiPrependIndex != -1)
        {
            /* insert a non-breaking space after previous pre-base Thai mark */
            result = TsShaperText_append(shaperText, thaiPrependIndex, 1);
            TS_CHECK_RESULT(result);

            shaperText->textInfoArray[thaiPrependIndex + 1].character = TsShaperOptions_getBaseChar(shaper->options);

            /* use the source index of the diacritic */
            shaperText->textInfoArray[thaiPrependIndex + 1].sourceIndex = shaperText->textInfoArray[thaiPrependIndex].sourceIndex;

            index++;
            endIndex++;
            *arrayGrowth += 1;
        }

        prevCharWasThaiPrepend = isThaiPrepend;

        index++;
        script = currScript;
    }
    return result;
}


static TsLength
findEndOfBidiRun(TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex)
{
    TsInt32  index;
    TsUInt8 currLevel;

    index = startIndex;

    currLevel  = shaperText->textInfoArray[index].bidiLevel;

    do
    {
        index++;
    } while((index <= endIndex) && (currLevel == shaperText->textInfoArray[index].bidiLevel));

    index -= 1;

    return index;
}


static TsResult
markBoundaries(TS_CONST TsShaper *shaper, TsShaperText *shaperText, TsThaiDict *thaiDict, TsInt32 startIndex, TsInt32 endIndex, TsInt32 *totalArrayGrowth)
{
    TsInt32      textStartIndex;
    TsInt32      textEndIndex;
    TsInt32      bidiRunStartIndex;
    TsInt32      bidiRunEndIndex;
    TsBool       thaiLineBreakingEnabled;
    TsBool       complexShapingEnabled;
    TsBool       hasDiacritics;
    TsResult     result;
    TsInt32      arrayGrowth;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperText);

    if(shaperText->textInfoArrayLen == 0)
        return TS_OK;

    arrayGrowth = 0;
    *totalArrayGrowth = 0;
    result = TS_OK;

    textStartIndex = startIndex;
    textEndIndex = endIndex;

    /* idea: use (TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_THAI) */
    thaiLineBreakingEnabled = (TsBool)(TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_THAI_LINE_BREAKING) == FALSE);

    /* idea: use (TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_SHAPING) */
    complexShapingEnabled = (TsBool)(TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_COMPLEX_SHAPING) == FALSE);

    /* idea: use (TsBool)(TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_DIACRITICS)) */
    hasDiacritics = TRUE;


    TsPositionAdjust_defaultPos(&shaperText->textInfoArray[0].posDelta);

    /* Process a run of text in the same Bidi level */
    bidiRunStartIndex = textStartIndex;
    while(bidiRunStartIndex <= textEndIndex)
    {
        bidiRunEndIndex = findEndOfBidiRun(shaperText, bidiRunStartIndex, textEndIndex);

        /* normalize any Thai text in this run so that we can correctly
           identify words from dictionary for word boundaries, and also
           because Thai OpenType fonts expect the text in that form */
        /* idea: use (TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_THAI), but not thaiLineBreakingEnabled */
        if(complexShapingEnabled /* Thai OpenType fonts expect Thai to be normalized so don't check thaiLineBreakingEnabled here*/)
        {
            result = TsShaper_normalizeThai(shaperText, bidiRunStartIndex, bidiRunEndIndex, &arrayGrowth);
            TS_CHECK_RESULT(result);
            bidiRunEndIndex += arrayGrowth;
            textEndIndex += arrayGrowth;
        }

        if(hasDiacritics)
        {
            result = padIsolatedDiacriticsWithSpaces(shaper, shaperText, bidiRunStartIndex, bidiRunEndIndex, &arrayGrowth);
            TS_CHECK_RESULT(result);
            bidiRunEndIndex += arrayGrowth;
            textEndIndex += arrayGrowth;
        }

        TsShaper_markGraphemeBoundaries(shaperText->textInfoArray, bidiRunStartIndex, bidiRunEndIndex);

        /* idea: use these: */
        /* if((layout->mode != TS_LAYOUT_MODE_STRING_BASED) ||
               (layout->lineCompParams.width < TS_MAXIMUM_COMPOSITION_WIDTH)) */
        {
            TsShaper_markWordBoundaries(shaperText->textInfoArray, bidiRunStartIndex, bidiRunEndIndex, thaiLineBreakingEnabled, thaiDict);
        }

        bidiRunStartIndex = bidiRunEndIndex + 1;
    }

    TsShaper_markLineBreaks(shaperText->textInfoArray, textStartIndex, textEndIndex, TsShaperOptions_getLineBreakModel(shaper->options), TRUE);

    *totalArrayGrowth = (textEndIndex - endIndex);

    return result;
}

static void
setRTLGlyphBoundaryFlags(TS_CONST TsShaperText *shaperText,  TsInt32 startIndex, TsInt32 endIndex)
{
    TsInt32 index;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(shaperText);

    index = startIndex;

    while(index <= endIndex)
    {
        if(TS_IS_ODD(shaperText->textInfoArray[index].bidiLevel))
        {
            shaperText->textInfoArray[index].boundaryFlags |= TS_RTL_GLYPH;
        }
        index++;
    }
}

/**************************************************************************
 **************************************************************************
 **************************************************************************

    The public shaping API.

 *************************************************************************
 *************************************************************************
 *************************************************************************/

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */


TsShaper *
TsShaper_new(TsMemMgr *memMgr)
{
    TsShaper *shaper;

    TS_SET_MEMSTR(memMgr, "TsShaper_new");
    shaper = TsMemMgr_calloc(memMgr, 1, sizeof(TsShaper));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(shaper);

    shaper->refCount =  0;
    shaper->memMgr = TsMemMgr_copyHandle(memMgr);

#ifndef TS_NO_BIDIRECTIONAL
    shaper->bidi = TsShaperBidi_new(memMgr);
    if(shaper->bidi == NULL)
    {
        TS_PRINTF_DEBUG(("Allocation failed in TsShaperBidi_new\n"));
        TsShaper_delete(shaper);
        return (NULL);
    }
#endif
#ifndef TS_NO_INDIC 
    shaper->indicControl = NULL;
#endif
    shaper->options = TsShaperOptions_new(memMgr);
    if (shaper->options == NULL)
    {
        TS_PRINTF_DEBUG(("Allocation failed in TsShaper_new\n"));
        TsShaper_delete(shaper);
        return (NULL);
    }

#ifdef TS_USE_EXTERNAL_USERDATA
    shaper->externalUserData.deleteIt = NULL;
    shaper->externalUserData.pRefCount = NULL;

    if (TsExternalUserData_init(TsObjectId_TsShaper, (void*)shaper, &shaper->externalUserData) != TS_OK)
    {
        /* Klocwork note: unreachable code reported here since     */
        /* TsExternalUserData_init always returns TS_OK.           */
        /* Code left as is in case that changes later.             */
        TsShaper_delete(shaper);
        return (NULL);
    }
#endif /* TS_USE_EXTERNAL_USERDATA */

    return (TsShaper_copyHandle(shaper));
}


void
TsShaper_delete(TsShaper *shaper)
{
    if (shaper != NULL)
    {
        if (shaper->refCount <= 1)
        {
            TsMemMgr *memMgr;

            memMgr = shaper->memMgr;
            TS_DELETE_EXTERNAL_USERDATA(shaper);

            if (shaper->options != NULL)
                TsShaperOptions_releaseHandle(shaper->options);

#ifndef TS_NO_BIDIRECTIONAL
            TsShaperBidi_delete(shaper->bidi);
#endif
#ifndef TS_NO_INDIC
            TsIndicControl_delete(shaper->indicControl);
#endif

            TS_SET_MEMSTR(memMgr, "TsShaper_delete");
            TsMemMgr_free(memMgr, shaper);
            TS_CLEAR_MEMSTR(memMgr);
            TsMemMgr_releaseHandle(memMgr);
        }
        else
        {
            shaper->refCount--;
            TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(shaper);
        }
    }
}


TsShaper *
TsShaper_copyHandle(TsShaper *shaper)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(shaper);

    shaper->refCount++;
    TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(shaper);

    return (shaper);
}


void
TsShaper_releaseHandle(TsShaper *shaper)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(shaper);

    if (shaper->refCount <= 1)
    {
        TsShaper_delete(shaper);
    }
    else
    {
        shaper->refCount--;
        TS_SYNCHRONIZE_EXTERNAL_USERDATA_REFCOUNT(shaper);
    }
}

static TsResult
kern(TS_CONST TsShaperFont *shaperFont, TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex)
{
    TsFixed dx;
    TsFixed dy;
    TsResult result;
    TsInt32 index;
    TsTextProcessInfo *tIAp;

    result = TS_OK;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperFont);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperText);

    if((TsShaperFont_getBoolMetric(shaperFont, TS_SHAPER_FONT_IS_PAIRWISE_KERNING_SUPPORTED)) == FALSE)
    {
        return result;
    }

    tIAp = shaperText->textInfoArray;

    index = startIndex;
    while (index < endIndex)
    {
        /* skip pairs that contain at least one NOP or  already really GPOS'd */
        if((tIAp[index].glyphID == TsGlyphID_NOP) || ((tIAp[index].boundaryFlags & TS_GPOS_OR_KERX_PROCESSED) != 0))
        {
            index++;
            continue;
        }

        if(tIAp[index + 1].glyphID == TsGlyphID_NOP)
        {
            index += 2;
            continue;
        }

        result = TsShaperFont_getKerning(
            shaperFont,
            tIAp[index].glyphID,
            tIAp[index+1].glyphID,
            &dx,
            &dy
        );
        TS_CHECK_RESULT(result);

        if(dx != 0)
        {
            tIAp[index].posDelta.u.place.xAdvance = (TsPACoord)(tIAp[index].posDelta.u.place.xAdvance + TsFixed_round(dx));
        }

        if(dy != 0)
        {
            tIAp[index].posDelta.u.place.yAdvance = (TsPACoord)(tIAp[index].posDelta.u.place.yAdvance + TsFixed_round(dy));
        }

        index++;
    }

    return result;
}


TsResult 
getAATTables(TS_CONST TsShaper *shaper, TS_CONST TsShaperFont *shaperFont, void **morx, void **kerx)
{
    TsResult result = TS_ERR;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperFont);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(morx);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(kerx);

#ifndef TS_NO_MORX
    if (TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_MORX_LAYOUT) == FALSE)
    {
        *morx = TsShaperFont_getTable(shaperFont, TsMakeTag('m', 'o', 'r', 'x'));
        if(*morx != NULL)
        {
            result = TS_OK;
        }
    }
#endif
#ifndef TS_NO_KERX
    if (TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_KERX_LAYOUT) == FALSE)
    {
        *kerx = TsShaperFont_getTable(shaperFont, TsMakeTag('k', 'e', 'r', 'x'));
        if(*kerx != NULL)
        {
            result = TS_OK;
        }
    }
#endif
    return result;
}

TsResult
releaseAATTables(TS_CONST TsShaperFont *shaperFont, void *morx, void *kerx)
{
    TsResult result = TS_OK;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperFont);

#ifndef TS_NO_MORX
    if(morx != NULL)
    {
        result = TsShaperFont_releaseTable(shaperFont, morx);
        TS_CHECK_RESULT(result);
    }
#else
        TS_UNUSED_PARAMETER(morx);
#endif

#ifndef TS_NO_KERX
    if(kerx != NULL)
    {
        result = TsShaperFont_releaseTable(shaperFont, kerx);
        TS_CHECK_RESULT(result);
    }
#else
        TS_UNUSED_PARAMETER(kerx);
#endif
    return result;
}

TsResult
TsShaper_shape(TsShaper *shaper, TsShaperFont *shaperFont, TsShaperText *shaperText,
               TsInt32 startIndex, TsInt32 endIndex, void *data, TsInt32 *arrayGrowth)
{
    TsInt32      scriptRunEndIndex;
    TsInt32      bidiRunEndIndex;
    TsInt32      index;
    TsTag        script, prevScript;
    TS_CONST TsScriptRangesTableEntry * cachedScript;
    TsInt32      tempArrayGrowth, totalArrayGrowth;
    TsResult     result;
    TsTag        language;
    void         *morx = NULL;
    void         *kerx = NULL;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperFont);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperText);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(arrayGrowth);
    TS_ASSERT(startIndex >= 0);

    TS_UNUSED_PARAMETER(data);

    if (startIndex < 0)
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;

    totalArrayGrowth = 0;
    result = TS_OK;

    if(getAATTables(shaper, shaperFont, &morx, &kerx) == TS_OK)
    {
        result = TsShaperFont_mapChars(shaperFont, shaperText, startIndex, endIndex, TRUE, &totalArrayGrowth);
        if(result != TS_OK)
        {
            releaseAATTables(shaperFont, morx, kerx);
            return result;
        }

        endIndex += totalArrayGrowth;

       /* process a run in the same bidi level */
        index = startIndex;
        while(index <= endIndex)
        {
            bidiRunEndIndex = findEndOfBidiRun(shaperText, index, endIndex);
            shaperText->textInfoArray[bidiRunEndIndex].boundaryFlags |= TS_SHAPING_BOUNDARY;
#ifndef TS_NO_MORX
            if(morx != NULL) 
            {
                /* TS_PRINTF_DEBUG(("Found morx table!\n")); */
                result = morxShape(shaper, shaperText, index, bidiRunEndIndex, &tempArrayGrowth, morx);
                if(result != TS_OK)
                {
                    releaseAATTables(shaperFont, morx, kerx);
                    return result;
                }

                bidiRunEndIndex += tempArrayGrowth;
                endIndex += tempArrayGrowth;
                totalArrayGrowth += tempArrayGrowth;
            }
#endif

#ifndef TS_NO_KERX
            if(kerx != NULL)
            {
                /* TS_PRINTF_DEBUG(("Found kerx table!\n")); */
                result = kerxKern(shaperText, index, bidiRunEndIndex, shaperFont, kerx);
                if(result != TS_OK)
                {
                    releaseAATTables(shaperFont, morx, kerx);
                    return result;
                }
            }
#endif
            if ((TsShaperOptions_get(shaper->options, TS_SHAPER_ENABLE_KERNING)) && (kerx == NULL))
            {
                result = kern(shaperFont, shaperText, index, bidiRunEndIndex);
                if(result != TS_OK)
                {
                    releaseAATTables(shaperFont, morx, kerx);
                    return result;
                }
            }
            index = bidiRunEndIndex + 1;
        }
        result = releaseAATTables(shaperFont, morx, kerx);
        TS_CHECK_RESULT(result);
    }
    else
    {
        cachedScript = DEFAULT_CACHED_SCRIPT;
        script = TsShaperOptions_getDefaultScript(shaper->options);
        prevScript = script;
        language = TsShaperOptions_getLanguage(shaper->options);

        /* process a run of text between two potential line breaks */
        index = startIndex;
        while(index <= endIndex)
        {
            scriptRunEndIndex = findEndOfScriptRun(shaperText, index, endIndex, &script, &cachedScript);
            if(!isStrongScriptTag(script))
            {
                script = prevScript; /* idea: consider changing to use default script from shaper->options */
            }

            /* process a run in the same bidi level */
            while(index <= scriptRunEndIndex)
            {
                bidiRunEndIndex = findEndOfBidiRun(shaperText, index, scriptRunEndIndex);

                if((index > startIndex) && (shaperText->textInfoArray[index - 1].character == TS_CHAR_ZWJ))
                {
                    index -= 1; /* ZWJ's can straddle two runs */
                    if(index > startIndex)
                        shaperText->textInfoArray[index-1].boundaryFlags |= TS_GRAPHEME_END; /* Set TS_GRAPHEME_END for character before ZWJ */ 
                    shaperText->textInfoArray[index].boundaryFlags |= (TS_GRAPHEME_START | TS_GRAPHEME_END); /* Make a ZWJ that straddles two runs into its own grapheme*/
                }

                shaperText->textInfoArray[bidiRunEndIndex].boundaryFlags |= TS_SHAPING_BOUNDARY;
                result = shapeRun(shaper, shaperText, script, index, bidiRunEndIndex, language, shaperFont, &tempArrayGrowth);
                TS_CHECK_RESULT(result);

                bidiRunEndIndex += tempArrayGrowth;
                scriptRunEndIndex += tempArrayGrowth;
                endIndex += tempArrayGrowth;
                totalArrayGrowth += tempArrayGrowth;

                if ((TsShaperOptions_get(shaper->options, TS_SHAPER_ENABLE_KERNING)))
                {
                    result = kern(shaperFont, shaperText, index, bidiRunEndIndex);
                    TS_CHECK_RESULT(result);
                }

                index = bidiRunEndIndex + 1;  
            }

            prevScript = script;

            index = scriptRunEndIndex + 1;
        }
    }

    *arrayGrowth = totalArrayGrowth;

    return result;
}

TsResult
TsShaper_kern(TS_CONST TsShaper *shaper, TS_CONST TsShaperFont *shaperFont, TS_CONST TsShaperText *shaperText,
               TsInt32 startIndex, TsInt32 endIndex)
{
    TsResult result = TS_ERR_NO_KERNING;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperFont);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperText);

    if (TsShaperOptions_get(shaper->options, TS_SHAPER_ENABLE_KERNING))
    {
        result = kern(shaperFont, shaperText, startIndex, endIndex);
        TS_CHECK_RESULT(result);
    }

    return result;
}


TsResult
TsShaper_markBoundaries(TS_CONST TsShaper *shaper, TsShaperText *shaperText, void *thaiDict, TsInt32 startIndex, TsInt32 endIndex, TsInt32 *arrayGrowth)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperText);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(arrayGrowth);
    TS_ASSERT(startIndex >= 0);

    *arrayGrowth = 0;

    if (startIndex < 0)
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;

    result = markBoundaries(shaper, shaperText, (TsThaiDict *)thaiDict, startIndex, endIndex, arrayGrowth);

    return result;
}


TsExternalUserData *
TsShaper_getExternalUserdata(TsShaper *shaper)
{
    TS_RETURN_EXTERNAL_USERDATA(shaper);
}


#ifndef TS_NO_BIDIRECTIONAL


void
TsShaper_bidiInit(TS_CONST TsShaper *shaper)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(shaper);

    if((TsBool)(TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_BIDI)))
        return;

    TsShaperBidi_init(shaper->bidi);
}

TsResult
TsShaper_bidiMirrorChars(TS_CONST TsShaper *shaper, TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);

    if((TsBool)(TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_BIDI)))
        return TS_OK;

    TS_ASSERT(startIndex >= 0);
    if (startIndex < 0)
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;
    return TsShaperBidi_mirrorChars(shaper->bidi, shaperText, startIndex, endIndex);
}

TsResult
TsShaper_bidiReorder(TS_CONST TsShaper *shaper, TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsUInt8 baseLevel)
{
    TsResult result;
    
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);

    if((TsBool)(TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_BIDI)))
        return TS_OK;

    TS_ASSERT(startIndex >= 0);
    if (startIndex < 0)
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;

    result = TsShaperBidi_reorder(shaper->bidi, shaperText, startIndex, endIndex, baseLevel);
    TS_CHECK_RESULT(result);

    /* note that the following needs to happen after TsShaperBidi_reorder() because whitespace bidi levels are changed at that time */
    setRTLGlyphBoundaryFlags(shaperText, startIndex, endIndex);

    return TS_OK;
}

TsResult
TsShaper_bidiSetLevels(TS_CONST TsShaper *shaper, TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsUInt8 *baseLevel, TsBool *bidiNeeded, TsTextDirection direction)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);

    if((TsBool)(TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_BIDI)))
        return TS_OK;

    return TsShaperBidi_setLevels(shaper->bidi, shaperText, startIndex, endIndex, baseLevel, bidiNeeded, direction);
}

TsResult
TsShaper_bidiSetOverride(TS_CONST TsShaper *shaper, TsTextDirection (*getOverride)(TS_CONST struct TsBidiTextObj_ *textObj, TsInt32 index), void *data)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);

    if((TsBool)(TsShaperOptions_get(shaper->options, TS_SHAPER_DISABLE_BIDI)))
        return TS_OK;

    return TsShaperBidi_setOverride(shaper->bidi, getOverride, data);
}


#endif /* TS_NO_BIDIRECTIONAL */


TsResult
TsShaper_optionsSet(TS_CONST TsShaper *shaper, TsShaperOptionsTag tag, TsBool value)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);
    return TsShaperOptions_set(shaper->options, tag, value);
}

TsResult
TsShaper_optionsSetBaseChar(TS_CONST TsShaper *shaper, TsUInt32 baseChar)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);
    return TsShaperOptions_setBaseChar(shaper->options, baseChar);
}

TsResult
TsShaper_optionsSetDefaultScript(TS_CONST TsShaper *shaper, TsTag script)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);
    return TsShaperOptions_setDefaultScript(shaper->options, script);
}

TsResult
TsShaper_optionsSetLanguage(TS_CONST TsShaper *shaper, TsTag language)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);
    return TsShaperOptions_setLanguage(shaper->options, language);
}

TsResult
TsShaper_optionsSetLineBreakModel(TS_CONST TsShaper *shaper, TsLineBreakModel model)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaper);
    return TsShaperOptions_setLineBreakModel(shaper->options, model);
}

TsTag
TsShaper_optionsGetLanguage(TS_CONST TsShaper *shaper)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(shaper, 0);
    return TsShaperOptions_getLanguage(shaper->options);
}

 TsBool
 TsShaper_optionsGet(TS_CONST TsShaper *shaper, TsShaperOptionsTag tag)
 {
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(shaper, FALSE);
    return TsShaperOptions_get(shaper->options, tag);
 }

TsLineBreakModel
TsShaper_optionsGetLineBreakModel(TS_CONST TsShaper *shaper)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(shaper, 0);
    return TsShaperOptions_getLineBreakModel(shaper->options);
}

TsUInt32
TsShaper_optionsGetBaseChar(TS_CONST TsShaper *shaper)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(shaper, 0);
    return TsShaperOptions_getBaseChar(shaper->options);
}

TsTag
TsShaper_optionsGetDefaultScript(TS_CONST TsShaper *shaper)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(shaper, TsTag_DFLT);
    return TsShaperOptions_getDefaultScript(shaper->options);
}


/*lint -fpn*/ /* turn off checking for NULL pointer issues */
