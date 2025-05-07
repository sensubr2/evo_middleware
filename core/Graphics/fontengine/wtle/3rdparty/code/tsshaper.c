/*****************************************************************************
 *
 *  tsshaper.c - WTLE Shaping Interface
 *
 *  Copyright (C) 2002-2010, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "pvshaper.h"
#include "tsmem.h"
#include "tsnfd.h"
#include "tsshaperfont.h"


#define TS_IS_KHMER(c) (((c >= 0x1780) && (c <= 0x17FF)) || ((c >= 0x19E0) && (c <= 0x19FF)))

void
TsShaper_markGraphemeBoundaries(TsTextProcessInfo *textInfoArray,
                       TsInt32 startIndex, TsInt32 endIndex)
{
    TsInt32 index;
    TsTextProcessInfo *currChar;
    TsTextProcessInfo *prevChar;
    TsGraphemeType currType;
    TsGraphemeType prevType, prevToLastExtend;
    TsBool breakHere, oddNoOfRI;

    oddNoOfRI = FALSE;
    currChar = &textInfoArray[startIndex];
    currChar->boundaryFlags |= TS_GRAPHEME_START;

    prevChar = NULL;
    prevType = TsUnicode_getGraphemeType(currChar->character);
    prevToLastExtend = TS_GB_OTHER;
    
    for (index = startIndex; index <= endIndex; index++, currChar++)
    {
        if(currChar->character == TsUnicode_NOP)
            currType = TS_GB_EXTEND; /* need this for substitution dictionary substitutions */
        else if(TS_IS_THAI_EXTEND(currChar->character))
            currType = TS_GB_EXTEND;
        else if(TS_IS_THAI_PREPEND(currChar->character))
            currType = TS_GB_PREPEND;
        else
            currType = TsUnicode_getGraphemeType(currChar->character);

        if (currType == TS_GB_RI)
        {
            oddNoOfRI = !oddNoOfRI;
        }
        else 
            oddNoOfRI = FALSE;
        
        breakHere = TRUE;
        switch(currType)
        {
            case TS_GB_CR:
                break;
            case TS_GB_LF:
                switch(prevType) {
                    case TS_GB_CR: breakHere = FALSE; break;
                    default: break;
                }
                break;
            case TS_GB_CONTROL:
                break;
            case TS_GB_EXTEND:
                prevToLastExtend = prevType;
                switch(prevType) {
                    case TS_GB_CONTROL: /* fall through */
                    case TS_GB_CR:      /* fall through */
                    case TS_GB_LF: break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_GB_L:
                switch(prevType) {
                    case TS_GB_L: /* fall through */
                    case TS_GB_PREPEND: breakHere = FALSE; break;
                    default: break;
                }
                break;
            case TS_GB_V:
                switch(prevType) {
                    case TS_GB_L:  /* fall through */
                    case TS_GB_V:  /* fall through */
                    case TS_GB_LV: /* fall through */
                    case TS_GB_PREPEND: breakHere = FALSE; break;
                    default: break;
                }
                break;
            case TS_GB_T:
                switch(prevType) {
                    case TS_GB_LV:  /* fall through */
                    case TS_GB_LVT: /* fall through */
                    case TS_GB_V:   /* fall through */
                    case TS_GB_T:   /* fall through */
                    case TS_GB_PREPEND: breakHere = FALSE; break;
                    default: break;
                }
                break;
            case TS_GB_LV:
                switch(prevType) {
                    case TS_GB_L: /* fall through */
                    case TS_GB_PREPEND: breakHere = FALSE; break;
                    default: break;
                }
                break;
            case TS_GB_LVT:
                switch(prevType) {
                    case TS_GB_L: /* fall through */
                    case TS_GB_PREPEND: breakHere = FALSE; break;
                    default: break;
                }
                break;
            case TS_GB_RI:
                switch(prevType) {
                    case TS_GB_RI:
                        if (!oddNoOfRI)
                            breakHere = FALSE;
                        break;
                    case TS_GB_PREPEND:
                        breakHere = FALSE;
                        break;   
                    default: break;
                }
                break;
            case TS_GB_SPACING_MARK:
            case TS_GB_ZWJ:
                switch(prevType) {
                    case TS_GB_CONTROL: /* fall through */
                    case TS_GB_CR:      /* fall through */
                    case TS_GB_LF: break;
                    case TS_GB_PREPEND:
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_GB_PREPEND:
            case TS_GB_OTHER:
            case TS_GB_EB:
                switch(prevType) 
                {   case TS_GB_PREPEND: breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_GB_EM:
                switch(prevType)
                {
                    case TS_GB_EB:
                    case TS_GB_EBG:
                    case TS_GB_PREPEND: breakHere = FALSE; break;
                    case TS_GB_EXTEND: 
                        if (prevToLastExtend == TS_GB_EB || prevToLastExtend == TS_GB_EBG)
                            breakHere = FALSE;
                        break;    
                    default: break;
                }
                break;
            case TS_GB_EBG:
            case TS_GB_GAZ:
                switch(prevType)
                {
                    case TS_GB_PREPEND:
                    case TS_GB_ZWJ:
                        breakHere = FALSE;
                    break;
                    default:
                        break;
                 }
                 break;
            default:
                break;
        }
        if(breakHere)
        {
            if(prevChar != NULL) {
                prevChar->boundaryFlags |= TS_GRAPHEME_END;
            }
            currChar->boundaryFlags |= TS_GRAPHEME_START;
        }
        prevChar = currChar;
        prevType = currType;
    }

    /* the last char will always be a grapheme boundary, unless its a no-break space*/
    if((prevChar != NULL) && (prevChar->character != TS_CHAR_NO_BREAK_SPACE))
    {
        prevChar->boundaryFlags |= TS_GRAPHEME_END;
    }
}


#ifndef TS_NO_OPENTYPE

TsResult
TsShaper_doOpenTypeProcessing(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TS_CONST TsOtLayout *layout, TsShaperFont *shaperFont, TsInt32 *arrayGrowth)
{
    TsInt32 index;
    TsLength growth;
    TsResult result;

    shaperText->subArrayStart = startIndex;
    shaperText->subArrayLength = endIndex - startIndex + 1;

    result = TsShaperFont_otShape(shaperFont, shaperText, layout);
    TS_CHECK_RESULT(result);

    /* group into grapheme clusters any NOPs produced by OpenType processing,
       but not NOPs for ligature caret positions */
    for(index = startIndex + 1; index < (startIndex + shaperText->subArrayLength); index++)
    {
        if((shaperText->textInfoArray[index].glyphID == TsGlyphID_NOP) &&
           (shaperText->textInfoArray[index].posDelta.indexType != TS_POSADJ_LIGACARET))
        {
            shaperText->textInfoArray[index - 1].boundaryFlags &= ~TS_GRAPHEME_END;
            shaperText->textInfoArray[index].boundaryFlags &= ~TS_GRAPHEME_START;
        }
    }

    /* flag text that has been through GPOS processing so the DPS (Diacritics Positioning System) does not process it  */
    if(TsOtLayout_hasGPOS(layout))
    {
        for(index = startIndex; index < (startIndex + shaperText->subArrayLength); index++)
        {
            shaperText->textInfoArray[index].boundaryFlags |= TS_GPOS_OR_KERX_PROCESSED;
        }
    }

    growth = shaperText->subArrayLength - (endIndex - startIndex + 1); /* array growth */

    shaperText->subArrayStart = 0; /* reset now that we're done with it */
    shaperText->subArrayLength = 0; /* reset now that we're done with it */

    *arrayGrowth += growth;

    return result;
}
#endif /* TS_NO_OPENTYPE */


#ifdef TESTING_THAI_FILE_IN_MEMORY
extern void *TsThaiDict_loadDictIntoMemory(TsChar *path, TsLength *length_p);
#endif

static TsInt32
findEndOfThaiRun(TS_CONST TsTextProcessInfo *textInfoArray, TsInt32 startIndex, TsInt32 endIndex)
{
    TsInt32 index;
    /* find end of run of Thai */
    index = startIndex;
    do
    {
        index += 1;
    } while((index <= endIndex) && TS_IS_THAI(textInfoArray[index].character));
    index -= 1;

    return index;
}

TsResult
TsShaper_normalizeThai(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 *totalArrayGrowth)
{
    TsInt32 index;
    TsInt32 arrayGrowth;
    TsInt32 thaiEndIndex;
    TsResult result;

    result = TS_OK;
    *totalArrayGrowth = 0;
    index = startIndex;
    while(index <= endIndex)
    {
        /* find start of run of Thai */
        if(TS_IS_THAI(shaperText->textInfoArray[index].character))
        {
            thaiEndIndex = findEndOfThaiRun(shaperText->textInfoArray, index, endIndex);

            result = TsShaper_normalizeThaiText(shaperText, index, thaiEndIndex, &arrayGrowth);
            TS_CHECK_RESULT(result);
            endIndex += arrayGrowth;
            *totalArrayGrowth += arrayGrowth;
            index = thaiEndIndex + 1 + arrayGrowth;
        }
        else
        {
            index += 1;
        }
    }
    return result;
}

static TsInt32
markThaiWordBoundaries(TsThaiDict *thaiDict, TsTextProcessInfo *textInfoArray, TsInt32 runStartIndex, TsInt32 textEndIndex)
{
    TsInt32 runLength;
    TsInt32 runEndIndex;

    runEndIndex = findEndOfThaiRun(textInfoArray, runStartIndex, textEndIndex);
    runLength = runEndIndex - runStartIndex + 1;

    TsThaiDict_markWordBoundaries(thaiDict, textInfoArray, runStartIndex, runLength);

    textInfoArray[runEndIndex].boundaryFlags |= TS_WORD_END;

    return runEndIndex;
}

static TsInt32
findEndOfKhmerRun(TS_CONST TsTextProcessInfo *textInfoArray, TsInt32 startIndex, TsInt32 endIndex)
{
    TsInt32 index;
    /* find end of run of Khmer */
    index = startIndex;
    do
    {
        index += 1;
    } while((index <= endIndex) &&
        (TS_IS_KHMER(textInfoArray[index].character) ||
        (textInfoArray[index].character == TS_CHAR_ZWJ)  ||
        (textInfoArray[index].character == TS_CHAR_ZWNJ)));
    index -= 1;

    return index;
}
static TsInt32
markKhmerWordBoundaries(TsTextProcessInfo *textInfoArray, TsInt32 runStartIndex, TsInt32 textEndIndex)
{
    TsInt32 runEndIndex;

    runEndIndex = findEndOfKhmerRun(textInfoArray, runStartIndex, textEndIndex);

#ifndef TS_NO_INDIC
    /* note that TsShaper_markKhmerWordBoundaries() also fixes Khmer grapheme boundaries */
    TsShaper_markKhmerWordBoundaries(textInfoArray, runStartIndex, runEndIndex);
#endif /* TS_NO_INDIC */

    /* always set the end of run as a word end in case we don't have TsShaper_markKhmerWordBoundaries() */
    textInfoArray[runEndIndex].boundaryFlags |= TS_WORD_END;

    return runEndIndex;
}

static TsWordBreakType
getNextStrongWordBreakType(TS_CONST TsTextProcessInfo *currChar, TsInt32 index, TsInt32 endIndex)
{
    TsWordBreakType currType;

    while(index < endIndex)
    {
        index++;
        currChar++;
        currType = TsUnicode_getWordBreakType(currChar->character);
        if((currType != TS_WB_EXTEND) && (currType != TS_WB_FORMAT))
            return currType;
    }

    return TS_WB_OTHER;
}

void
TsShaper_markWordBoundaries(TsTextProcessInfo *textInfoArray, TsInt32 startIndex, TsInt32 endIndex, TsBool thaiLineBreakingEnabled, TsThaiDict *thaiDict)
{
    TsTextProcessInfo  *prevChar, *currChar;
    TsLength           index;
    TsWordBreakType    prevType, currType, nextType, prevPrevType, prevToLastExtendOrFormat;
    TsBool             breakHere, oddNoOfRI;
    TsInt32            runEndIndex;
    TsBool             haveThaiDict;

    textInfoArray[startIndex].boundaryFlags |= TS_WORD_START;
    textInfoArray[endIndex].boundaryFlags |= TS_WORD_END;

    currChar = &textInfoArray[startIndex];
    prevType = TsUnicode_getWordBreakType(currChar->character);
    prevPrevType = TS_WB_OTHER;
    prevToLastExtendOrFormat = TS_WB_OTHER;
    
    index = startIndex;
    prevChar = NULL;

    haveThaiDict = FALSE;
    oddNoOfRI = FALSE;
    /* Idea: change this code to use an array-based state machine. */
    while(index <= endIndex)
    {
        currChar = &textInfoArray[index];
        if(index > startIndex)
            prevChar = &textInfoArray[index - 1];

        /* if we have Thai and haven't built the dictionary, try to build it,
           if we can't build it, disable Thai dictionary-based word breaking
           (Thai word boundaries will be set on grapheme boundaries instead */
        if(thaiLineBreakingEnabled && TS_IS_THAI(currChar->character) && (haveThaiDict == FALSE))
        {
            haveThaiDict = TsThaiDict_build(thaiDict);
            if(haveThaiDict == FALSE)
                thaiLineBreakingEnabled = FALSE;
        }

        if(thaiLineBreakingEnabled && TS_IS_THAI(currChar->character))
        {
            if(!TS_IS_THAI_EXTEND(currChar->character)) /* Do not put a word break before a Thai Extend character */
            {
                if(prevChar != NULL)
                    prevChar->boundaryFlags |= TS_WORD_END;
                currChar->boundaryFlags |= TS_WORD_START;
            }

            runEndIndex = markThaiWordBoundaries(thaiDict, textInfoArray, index, endIndex);
            index = runEndIndex;
            if(index < endIndex)
            {
                prevChar = &textInfoArray[index + 1];
                prevChar->boundaryFlags |= TS_WORD_START;
                prevType = TsUnicode_getWordBreakType(prevChar->character);
            }
        } else if(TS_IS_KHMER(currChar->character))
        {
            if(prevChar != NULL)
                prevChar->boundaryFlags |= TS_WORD_END;
            currChar->boundaryFlags |= TS_WORD_START;

            runEndIndex = markKhmerWordBoundaries(textInfoArray, index, endIndex);
            index = runEndIndex;
            if(index < endIndex)
            {
                prevChar = &textInfoArray[index + 1];
                prevChar->boundaryFlags |= TS_WORD_START;
                prevType = TsUnicode_getWordBreakType(prevChar->character);
            }
        }
        else
        {
            if((currChar->boundaryFlags & TS_GRAPHEME_START) != 0)
            {
                currType = TsUnicode_getWordBreakType(currChar->character);

                breakHere = TRUE;
                
                if (currType == TS_WB_REGIONAL_INDICATOR)
                {
                    oddNoOfRI = !oddNoOfRI;
                }
                
                switch(currType) {
                    case TS_WB_A_LETTER: 
                        switch(prevType) {
                            case TS_WB_A_LETTER: /* fall through */
                            case TS_WB_NUMERIC:  /* fall through */
                            case TS_WB_EXTEND_NUM_LET:
                            case TS_WB_HEBREW_LETTER: breakHere = FALSE; break;
                            case TS_WB_MID_NUM_LET:
                            case TS_WB_APOSTROPHE:
                            case TS_WB_MID_LETTER:
                            if (prevPrevType == TS_WB_A_LETTER || prevPrevType == TS_WB_HEBREW_LETTER)
                                breakHere = FALSE;
                            break;
                                
                            default: break;
                        } break;
                    case TS_WB_NUMERIC:
                        switch(prevType) {
                            case TS_WB_A_LETTER: /* fall through */
                            case TS_WB_NUMERIC:  /* fall through */
                            case TS_WB_HEBREW_LETTER: 
                            case TS_WB_EXTEND_NUM_LET: breakHere = FALSE; break;
                            case TS_WB_MID_NUM_LET:
                            case TS_WB_APOSTROPHE:
                            case TS_WB_MID_NUM:
                                if (prevPrevType == TS_WB_NUMERIC)
                                    breakHere = FALSE;
                                break;
                            default: break;
                        } break;
                    case TS_WB_KATAKANA:
                        switch(prevType) {
                            case TS_WB_KATAKANA: /* fall through */
                            case TS_WB_EXTEND_NUM_LET:  breakHere = FALSE; break;
                            default: break;
                        } break;
                    case TS_WB_EXTEND_NUM_LET:
                        switch(prevType) {
                            case TS_WB_A_LETTER: /* fall through */
                            case TS_WB_NUMERIC:  /* fall through */
                            case TS_WB_KATAKANA: /* fall through */
                            case TS_WB_HEBREW_LETTER:
                            case TS_WB_EXTEND_NUM_LET:  breakHere = FALSE; break;
                            default: break;
                        } break;
                    case TS_WB_FORMAT: /* fall through */
                    case TS_WB_EXTEND:
                        prevToLastExtendOrFormat = prevType;
                        switch(prevType) {
                            case TS_WB_NEWLINE: /* fall through */
                            case TS_WB_CR:      /* fall through */
                            case TS_WB_LF: /* breakHere = TRUE; */ break;
                            default: breakHere = FALSE; break;
                        } break;
                    case TS_WB_MID_LETTER: /* see also TS_WB_MID_NUM_LET */
                        switch(prevType) {
                            case TS_WB_A_LETTER:
                            case TS_WB_HEBREW_LETTER:
                                nextType = getNextStrongWordBreakType(currChar, index, endIndex);
                                if (nextType == TS_WB_A_LETTER || nextType == TS_WB_HEBREW_LETTER) {
                                    breakHere = FALSE;
                                    currType = nextType;
                                    currChar = currChar + 1;
                                    index += 1;
                                }
                                break;
                            default: break;
                        } break;
                    case TS_WB_MID_NUM: /* see also TS_WB_MID_NUM_LET */
                        switch(prevType) {
                            case TS_WB_NUMERIC:
                                nextType = getNextStrongWordBreakType(currChar, index, endIndex);
                                if (nextType == TS_WB_NUMERIC) {
                                    breakHere = FALSE;
                                    currType = nextType;
                                    currChar = currChar + 1;
                                    index += 1;
                                }
                                break;
                            default: break;
                        } break;
                    case TS_WB_MID_NUM_LET: /* works like both TS_WB_MID_LETTER & TS_WB_MID_NUMBER */
                        switch(prevType) {
                            case TS_WB_A_LETTER:
                            case TS_WB_HEBREW_LETTER:
                                nextType = getNextStrongWordBreakType(currChar, index, endIndex);
                                if (nextType == TS_WB_A_LETTER || nextType == TS_WB_HEBREW_LETTER) {
                                    breakHere = FALSE;
                                    currType = nextType;
                                    currChar = currChar + 1;
                                    index += 1;
                                }
                                break;
                            case TS_WB_NUMERIC:
                                nextType = getNextStrongWordBreakType(currChar, index, endIndex);
                                if (nextType == TS_WB_NUMERIC) {
                                    breakHere = FALSE;
                                    currType = nextType;
                                    currChar = currChar + 1;
                                    index += 1;
                                }
                                break;
                            default: break;
                        } break;
                    case TS_WB_OTHER:
                        if(TsUnicode_isWhitespace(currChar->character) &&
                           (prevChar != NULL) && TsUnicode_isWhitespace(prevChar->character))
                        {
                            breakHere = FALSE;
                        }
                        break;
                    case TS_WB_LF:
                        if(prevType == TS_WB_CR)
                            breakHere = FALSE;
                        break;
                    case TS_WB_CR:      /* fall through */
                    case TS_WB_NEWLINE:
                        break;
                    case TS_WB_REGIONAL_INDICATOR:
                        switch(prevType) {
                            case TS_WB_REGIONAL_INDICATOR:
                                if (!oddNoOfRI)
                                    breakHere = FALSE;
                                break;   
                            default: break;
                        }
                        break;
                    case TS_WB_APOSTROPHE:
                        switch(prevType) {
                            case TS_WB_HEBREW_LETTER:
                                breakHere = FALSE;
                                break;
                            case TS_WB_A_LETTER:
                                nextType = getNextStrongWordBreakType(currChar, index, endIndex);
                                if (nextType == TS_WB_A_LETTER || nextType == TS_WB_HEBREW_LETTER) {
                                    breakHere = FALSE;
                                    currType = nextType;
                                    currChar = currChar + 1;
                                    index += 1;
                                }
                                break;
                            case TS_WB_NUMERIC:
                                nextType = getNextStrongWordBreakType(currChar, index, endIndex);
                                if (nextType == TS_WB_NUMERIC) {
                                    breakHere = FALSE;
                                    currType = nextType;
                                    currChar = currChar + 1;
                                    index += 1;
                                }
                                break;
                            default: break;
                        }
                        break;
                    case TS_WB_QUOTATION_MARK:
                        if (prevType == TS_WB_HEBREW_LETTER)
                        {
                            nextType = getNextStrongWordBreakType(currChar, index, endIndex);
                            if (nextType == TS_WB_HEBREW_LETTER) {
                                breakHere = FALSE;
                                currType = nextType;
                                currChar = currChar + 1;
                                index += 1;
                            }
                        }
                        break;
                    case TS_WB_HEBREW_LETTER:
                        switch (prevType)
                        {
                            case TS_WB_HEBREW_LETTER:
                            case TS_WB_A_LETTER:
                            case TS_WB_EXTEND_NUM_LET:
                            case TS_WB_NUMERIC:
                                breakHere = FALSE;
                                break;
                            case TS_WB_MID_NUM_LET:
                            case TS_WB_APOSTROPHE:
                            case TS_WB_MID_LETTER:
                                if (prevPrevType == TS_WB_A_LETTER || prevPrevType == TS_WB_HEBREW_LETTER)
                                    breakHere = FALSE;
                                break;
                            case TS_WB_QUOTATION_MARK:
                                if (prevPrevType == TS_WB_HEBREW_LETTER)
                                    breakHere = FALSE;
                                break;
                            default:
                                break;
                        }
                        break;
                    case TS_WB_ZWJ:
                        switch (prevType)
                        {
                            case TS_WB_CR:
                            case TS_WB_LF: 
                            case TS_WB_NEWLINE: break;
                            default:
                                breakHere = FALSE;
                            break;
                        }
                        break;
                    case TS_WB_GAZ:
                    case TS_WB_EBG:
                        if (prevType == TS_WB_ZWJ && prevToLastExtendOrFormat != TS_WB_ZWJ)
                            breakHere = FALSE;
                        break;
                    case TS_WB_EM:
                        switch (prevType)
                        {
                            case TS_WB_EB:
                            case TS_WB_EBG:
                                breakHere = FALSE;
                            break;
                            default:
                                break;
                        }
                        break;
                    default:
                        break;
                }
                if(breakHere)
                {
                    currChar->boundaryFlags |= TS_WORD_START;
                    if(prevChar != NULL)
                        prevChar->boundaryFlags |= TS_WORD_END;
                }
                if(!(((currType == TS_WB_EXTEND) || (currType == TS_WB_FORMAT) || (currType == TS_WB_ZWJ)) &&
                    ((prevType != TS_WB_CR) &&
                     (prevType != TS_WB_LF) &&
                     (prevType != TS_WB_NEWLINE))))
                {
                    prevPrevType = prevType;
                    prevType = currType;
                }
            } /* end of grapheme start branch */
        } /* end of non-Thai branch */
        index += 1;
    }
}


void
TsShaper_markLineBreaks(TsTextProcessInfo *textInfoArray, TsInt32 startIndex, TsInt32 endIndex, TsLineBreakModel lineBreakModel, TsBool treatSoftHyphenAsAL)
{
    TsLineBreakType prevNonSpaceType, prevType, currType;
    TsTextProcessInfo *prevChar, *currChar;
    TsInt32 index;
    TsBool breakHere;
    TsBool isPostNU, isPostHLHY, oddNoOfRI;
    TsBool hangulIsIdeographic;
    TsBool wrapWhiteSpace;

    hangulIsIdeographic = (TsBool)((lineBreakModel & TS_LINE_BREAK_BIT_KOREAN_USES_EAST_ASIAN_STYLE) != 0);
    wrapWhiteSpace = (TsBool)((lineBreakModel & TS_LINE_BREAK_BIT_WRAP_WHITESPACE) != 0);

    currChar = &textInfoArray[startIndex];
    currChar->boundaryFlags |= TS_POTENTIAL_LINE_START;

    currType = TsUnicode_getLineBreakType(currChar->character);
        
    if((currType == TS_LB_CM) || (currType == TS_LB_ZWJ))
        currType = TS_LB_AL;

    if((currType == TS_LB_AI) || (currType == TS_LB_XX) || (currType == TS_LB_SA))
        currType = TS_LB_AL;

    if((treatSoftHyphenAsAL) && (currChar->character == TS_CHAR_SOFT_HYPHEN))
        currType = TS_LB_AL;

    if(hangulIsIdeographic == FALSE) {
        switch(currType) {
            case TS_LB_H2:
            case TS_LB_H3:
            case TS_LB_JL:
            case TS_LB_JV:
            case TS_LB_JT:
                currType = TS_LB_AL;
                break;
            default:
                break;
        }
    }

    prevType = currType;
    prevNonSpaceType = currType;

    index = startIndex;

    if(currType == TS_LB_NU)
        isPostNU = TRUE;
    else
        isPostNU = FALSE;

    isPostHLHY = FALSE;
    oddNoOfRI = FALSE;
    if (currType == TS_LB_RI)
    {
        oddNoOfRI = !oddNoOfRI;
    }

    while(index < endIndex)
    {
        prevChar = currChar;
        if((currType != TS_LB_CM) && (currType != TS_LB_ZWJ))
        {
            prevType = currType;

            if(currType != TS_LB_SP)
                prevNonSpaceType = currType;
        }

        index++;

        currChar++;
        currType = TsUnicode_getLineBreakType(currChar->character);
    
        if (currType == TS_LB_RI)
        {
            oddNoOfRI = !oddNoOfRI;
        }

        if((currType == TS_LB_CM) || (currType == TS_LB_ZWJ))
        {
            switch(prevType)
            {
                case TS_LB_SP:
                case TS_LB_BK:
                case TS_LB_CR:
                case TS_LB_LF:
                case TS_LB_NL:
                case TS_LB_ZW:
                    currType = TS_LB_AL;
                    break;
                default:
                    break;
            }
        }

        if((currType == TS_LB_AI) || (currType == TS_LB_XX) || (currType == TS_LB_SA))
            currType = TS_LB_AL;

        if(currType == TS_LB_CJ)
            currType = TS_LB_NS;

        if((treatSoftHyphenAsAL) && (currChar->character == TS_CHAR_SOFT_HYPHEN))
            currType = TS_LB_AL;

        if(hangulIsIdeographic == FALSE) {
            switch(currType) {
                case TS_LB_H2:
                case TS_LB_H3:
                case TS_LB_JL:
                case TS_LB_JV:
                case TS_LB_JT:
                    currType = TS_LB_AL;
                    break;
                default:
                    break;
            }
        }

        if(isPostNU) {
            isPostNU = FALSE;
            switch(currType) {
                case TS_LB_CL:
                    if(prevType != TS_LB_CL)
                        isPostNU = TRUE;
                    break;
                case TS_LB_CP:
                case TS_LB_IS:
                case TS_LB_NU:
                case TS_LB_PO:
                case TS_LB_PR:
                case TS_LB_SY:
                    isPostNU = TRUE;
                    break;
                default:
                    break;
            }
        }

        breakHere = TRUE;
        switch(currType)
        {
            case TS_LB_AL:
                switch(prevType) {
                    case TS_LB_AL:
                        breakHere = FALSE;
                        if((TS_IS_THAI(currChar->character) || TS_IS_KHMER(currChar->character)) &&
                           ((currChar->boundaryFlags & TS_WORD_START) != 0))
                            breakHere = TRUE;
                        break;
                    case TS_LB_BB:
                    case TS_LB_CP:
                    case TS_LB_HL:
                    case TS_LB_GL:
                    case TS_LB_IS:
                    case TS_LB_NU:
                    case TS_LB_OP:
                    case TS_LB_PO:
                    case TS_LB_PR:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_HL:
                switch(prevType) {
                    case TS_LB_AL:
                    case TS_LB_BB:
                    case TS_LB_CP:
                    case TS_LB_HL:
                    case TS_LB_GL:
                    case TS_LB_IS:
                    case TS_LB_NU:
                    case TS_LB_OP:
                    case TS_LB_PO:
                    case TS_LB_PR:
                    case TS_LB_QU:
                    case TS_LB_SY:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_B2:
                switch(prevType)
                {
                    case TS_LB_B2:
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_OP:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        switch(prevNonSpaceType) {
                            case TS_LB_B2:
                            case TS_LB_OP: breakHere = FALSE; break;
                            default: break;
                        }
                        break;
                    default: break;
                }
                break;
            case TS_LB_BA:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CB:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_ZW: break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        else if((prevNonSpaceType != TS_LB_ZW) &&
                                ((currChar->character == TS_CHAR_DEVANAGARI_DANDA) ||
                                 (currChar->character == TS_CHAR_DEVANAGARI_DOUBLE_DANDA)))
                        {
                            /* handle danda after space the same way as full stop and exclamation mark after space are handled, */
                            /* i.e. don't break before a danda just because it was preceded by a space                          */
                            breakHere = FALSE;
                        }
                        break;
                    case TS_LB_HL:
                        isPostHLHY = TRUE;
                        breakHere = FALSE;
                        break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_BB:
                switch(prevType) {
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_OP:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_BK:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL: break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_CB:
                switch(prevType) {
                    case TS_LB_GL:
                    case TS_LB_OP:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_CL:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CM:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_ZW: break;
                    case TS_LB_SP:
                        if(prevNonSpaceType != TS_LB_ZW)
                            breakHere = FALSE;
                        break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_CP:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CM:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_ZW: break;
                    case TS_LB_SP:
                        if(prevNonSpaceType != TS_LB_ZW)
                            breakHere = FALSE;
                        break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_CM:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_SP:
                    case TS_LB_ZW: break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_CR:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL: break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_EX:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_ZW: break;
                    case TS_LB_SP:
                        if(prevNonSpaceType != TS_LB_ZW)
                            breakHere = FALSE;
                        break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_GL:
                switch(prevType) {
                    case TS_LB_BA:
                    case TS_LB_BK:
                    case TS_LB_CM:
                    case TS_LB_CR:
                    case TS_LB_HY:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_ZW: break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_H2:
                switch(prevType) {
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_JL:
                    case TS_LB_OP:
                    case TS_LB_PR:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_RI:
                switch(prevType) {
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_OP:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_RI:
                        if (!oddNoOfRI)
                            breakHere = FALSE;
                        break;   
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_H3:
                switch(prevType) {
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_JL:
                    case TS_LB_OP:
                    case TS_LB_PR:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_HY:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CB:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_ZW: break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    case TS_LB_HL:
                        isPostHLHY = TRUE;
                        breakHere = FALSE;
                        break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_ID:
                switch(prevType) {
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_OP:
                    case TS_LB_PR:
                    case TS_LB_QU:
                    case TS_LB_WJ:
                    case TS_LB_ZWJ:breakHere = FALSE; break;
                    case TS_LB_AL:
                        if (TsUnicode_getLineBreakType(prevChar->character) == TS_LB_ZWJ)
                            breakHere = FALSE;
                        break;         
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_IN:
                switch(prevType) {
                    case TS_LB_AL:
                    case TS_LB_BB:
                    case TS_LB_EB:
                    case TS_LB_EM:
                    case TS_LB_EX:
                    case TS_LB_GL:
                    case TS_LB_H2:
                    case TS_LB_H3:
                    case TS_LB_ID:
                    case TS_LB_IN:
                    case TS_LB_JL:
                    case TS_LB_JT:
                    case TS_LB_JV:
                    case TS_LB_NU:
                    case TS_LB_OP:
                    case TS_LB_QU:
                    case TS_LB_HL:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_IS:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CM:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_ZW: break;
                    case TS_LB_SP:
                        if(prevNonSpaceType != TS_LB_ZW)
                            breakHere = FALSE;
                        break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_JL:
                switch(prevType) {
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_JL:
                    case TS_LB_OP:
                    case TS_LB_PR:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_JT:
                switch(prevType) {
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_H2:
                    case TS_LB_H3:
                    case TS_LB_JT:
                    case TS_LB_JV:
                    case TS_LB_OP:
                    case TS_LB_PR:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_JV:
                switch(prevType) {
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_H2:
                    case TS_LB_JL:
                    case TS_LB_JV:
                    case TS_LB_OP:
                    case TS_LB_PR:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_LF:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_LF:
                    case TS_LB_NL: break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_NL:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL: break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_NS:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CB:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_ZW: break;
                    case TS_LB_SP:
                        switch(prevNonSpaceType) {
                            case TS_LB_CL:
                            case TS_LB_CP:
                            case TS_LB_OP: breakHere = FALSE; break;
                            default: break;
                        }
                        break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_NU:
                switch(prevType) {
                    case TS_LB_AL:
                    case TS_LB_CP:
                    case TS_LB_HL:
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_HY:
                    case TS_LB_NU:
                    case TS_LB_OP:
                    case TS_LB_PO:
                    case TS_LB_PR:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_IS:
                    case TS_LB_SY:
                        if(isPostNU)
                            breakHere = FALSE;
                        break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                isPostNU = TRUE;
                break;
            case TS_LB_OP:
                switch(prevType) {
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_AL:
                    case TS_LB_HL:
                    case TS_LB_NU:
                    case TS_LB_OP:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_SP:
                        switch(prevNonSpaceType) {
                            case TS_LB_OP:
                            case TS_LB_QU: breakHere = FALSE; break;
                            default: break;
                        }
                        break;
                    case TS_LB_PR:
                    case TS_LB_PO:
                        if((index < endIndex) &&
                           (TsUnicode_getLineBreakType((currChar + 1)->character) == TS_LB_NU))
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_PO:
                switch(prevType) {
                    case TS_LB_AL:
                    case TS_LB_BB:
                    case TS_LB_EB:
                    case TS_LB_EM:
                    case TS_LB_GL:
                    case TS_LB_H2:
                    case TS_LB_H3:
                    case TS_LB_HL:
                    case TS_LB_ID:
                    case TS_LB_JL:
                    case TS_LB_JT:
                    case TS_LB_JV:
                    case TS_LB_NU:
                    case TS_LB_OP:
                    case TS_LB_QU:
                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_CL:
                    case TS_LB_CP:
                    case TS_LB_IS:
                    case TS_LB_SY:
                        if(isPostNU)
                            breakHere = FALSE;
                        break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                isPostNU = FALSE;
                break;
            case TS_LB_PR:
                switch(prevType) {
                    case TS_LB_AL:
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_HL:
                    case TS_LB_NU:
                    case TS_LB_OP:
                    case TS_LB_QU:

                    case TS_LB_WJ: breakHere = FALSE; break;
                    case TS_LB_CL:
                    case TS_LB_CP:
                    case TS_LB_IS:
                    case TS_LB_SY:
                        if(isPostNU)
                            breakHere = FALSE;
                        break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                isPostNU = FALSE;
                break;
            case TS_LB_QU:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_ZW: break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_SP:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL: break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_SY:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CM:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_ZW: break;
                    case TS_LB_SP:
                        if(prevNonSpaceType != TS_LB_ZW)
                            breakHere = FALSE;
                        break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_WJ:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL:
                    case TS_LB_ZW: break;
                    case TS_LB_SP:
                        if(prevNonSpaceType != TS_LB_ZW)
                            breakHere = FALSE;
                        break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_ZW:
                switch(prevType) {
                    case TS_LB_BK:
                    case TS_LB_CR:
                    case TS_LB_LF:
                    case TS_LB_NL: break;
                    default: breakHere = FALSE; break;
                }
                break;
            case TS_LB_EB:
                switch(prevType) {
                    case TS_LB_PR:
                    case TS_LB_BB:
                    case TS_LB_GL:
                    case TS_LB_ZWJ:
                    case TS_LB_OP:
                    case TS_LB_QU:
                    case TS_LB_WJ:
                    breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    case TS_LB_AL:
                        if (TsUnicode_getLineBreakType(prevChar->character) == TS_LB_ZWJ)
                            breakHere = FALSE;
                        break;           
                    default: break;
                }
                break;
            case TS_LB_EM:
                switch(prevType) {
                    case TS_LB_EB:
                    case TS_LB_GL:
                    case TS_LB_PR:
                    case TS_LB_BB:
                    case TS_LB_OP:
                    case TS_LB_QU:
                    case TS_LB_WJ:
                    case TS_LB_ZWJ:breakHere = FALSE; break;
                    case TS_LB_SP:
                        if(prevNonSpaceType == TS_LB_OP)
                            breakHere = FALSE;
                        break;
                    case TS_LB_AL:
                        if (TsUnicode_getLineBreakType(prevChar->character) == TS_LB_ZWJ)
                            breakHere = FALSE;
                        break;
                    default: break;
                }
                break;
            case TS_LB_ZWJ:
                switch(prevType) {
                    case TS_LB_ID:
                    case TS_LB_EB:
                    case TS_LB_EM:breakHere = FALSE; break;
                    default: breakHere = FALSE; break;
                }
                break;

            default:
                break;
        }

        if((prevType == TS_LB_HY || prevType == TS_LB_BA) && isPostHLHY) /* When a Hebrew letter is followed by a hyphen(HY or BA), there is no break on either side of the hyphen. */
        {
            breakHere = FALSE;
            isPostHLHY = FALSE;
        }

        if((currType == TS_LB_SP) && (wrapWhiteSpace))
            breakHere = TRUE;

        if(breakHere)
        {
            prevChar->boundaryFlags |= TS_POTENTIAL_LINE_END;
            currChar->boundaryFlags |= TS_POTENTIAL_LINE_START;

            switch(prevType) {
                case TS_LB_BK:
                case TS_LB_CR:
                case TS_LB_LF:
                case TS_LB_NL:
                    prevChar->boundaryFlags |= TS_REQUIRED_LINE_END;
                    if(prevChar->character != TS_CHAR_LINE_SEPARATOR)
                        prevChar->boundaryFlags |= TS_PARAGRAPH_BOUNDARY;
                    break;
                default:
                    break;
            }
        }
    }

    currChar->boundaryFlags |= TS_POTENTIAL_LINE_END;
    switch(currType) {
        case TS_LB_BK:
        case TS_LB_CR:
        case TS_LB_LF:
        case TS_LB_NL:
            currChar->boundaryFlags |= TS_REQUIRED_LINE_END;
            if(currChar->character != TS_CHAR_LINE_SEPARATOR)
                currChar->boundaryFlags |= TS_PARAGRAPH_BOUNDARY;
            break;
        default:
            break;
    }
}

