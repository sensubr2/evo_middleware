/*****************************************************************************
 *
 *  tsnfc.c
 *
 *  NFC - Normalization Form C
 *
 *  Copyright (C) 2005, 2009, 2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_NORMALIZATION

#include "tsnrmtxt.h"
#include "tsnfc.h"
#include "tsnfcdat.h"
#include "tsnfd.h"
#include "tscmb.h"
#include "tsresult.h"



#define  IS_HANGUL_JAMO(c) (((c >= 0x1100) && (c <= 0x11FF)) || ((c >= 0x3130) && (c <= 0x318F)))
#define  IS_HANGUL_SYLLABLE(c) ((c >= 0xAC00) && (c <= 0xD7AF))


static CompositionDataType *
searchForCompChar(TsUInt16 origChar1, TsUInt16 origChar2, TsUInt16 index, TsUInt16 length)
{
    CompositionDataType * pEntry;
    TsInt32 lower, middle, upper;
    TsUInt8 decomp1, decomp2;

    /* look up the characters in the composition table */
    /* binary search -- do NOT use bsearch() due to issues with Symbian packing of arrays of structs */
    lower = index - 1;
    upper = index + length;
    decomp1 = (TsUInt8)(origChar1 & 0xFF); /* table only stores lower byte */
    decomp2 = (TsUInt8)(origChar2 & 0xFF); /* table only stores lower byte */
    while(lower+1 != upper)
    {
        middle = TS_INT32_DIV2(lower + upper);
        if(compositionData[middle].decompChar1 < decomp1)
            lower = middle;
        else if (compositionData[middle].decompChar1 > decomp1)
            upper = middle;
        else if (compositionData[middle].decompChar2 < decomp2)
            lower = middle;
        else
            upper = middle;
    }
    if((upper >= (index + length)) || (compositionData[upper].decompChar1 != decomp1) || (compositionData[upper].decompChar2 != decomp2))
    {
        pEntry = NULL;
    }
    else
    {
        pEntry = (CompositionDataType *)&compositionData[upper];
    }

    return pEntry;
}


static TsUInt32
composeChars(TsUInt32 origChar1, TsUInt32 origChar2)
{
    TsUInt32 composedChar;
    TsUInt16 block;
    TsUInt8 metaIndex;
    TS_CONST CompositionIndexType *pCompIdx;
    CompositionDataType *pCompEntry;

    composedChar = 0;

    block = (TsUInt16)((origChar1 & 0xFFFF00) >> 8);
    metaIndex = compositionMetaIndex[block];
    if(metaIndex != SENTINEL_VALUE){
        pCompIdx = &compositionIndex[metaIndex];
        if((origChar2 & 0xFFFF00) == (TsUInt32)(pCompIdx->decompChar2Min & 0xFFFF00))
        {
            if((origChar1 >= pCompIdx->decompChar1Min) &&
               (origChar1 <= pCompIdx->decompChar1Max) &&
               (origChar2 >= pCompIdx->decompChar2Min) &&
               (origChar2 <= pCompIdx->decompChar2Max))
            {
                pCompEntry = searchForCompChar((TsUInt16)origChar1, (TsUInt16)origChar2, pCompIdx->index, pCompIdx->length);
                if(pCompEntry != NULL)
                {
                    composedChar = pCompEntry->compositeChar;
                }
            }
        }
    }
    return composedChar;
}


static TsResult
composeRun(
    TS_CONST TsNormTextObj *inputTextObj,
    TsInt32       inputStartIndex,
    TsInt32       inputEndIndex,

    TsNormTextObj *outputTextObj,
    TsInt32      *outputIndex
)
{
    TsInt32 i;
    TsInt32 outputStarterCharIndex;
    TsUInt32 composedChar, composedPair;
    TsUInt16 prevCharClass;
    TsUInt16 currCharClass;
    TsUInt32 currChar;
    TsInt32 starterSourceIndex, trailerSourceIndex;
    TsResult result;

    /*
    D1. A character S is a starter if it has a canonical class of zero in the
    Unicode Character Database.
    */

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(inputTextObj);

    outputStarterCharIndex = *outputIndex;
    result = inputTextObj->getChar(inputTextObj, inputStartIndex, &composedChar, &starterSourceIndex);
    TS_CHECK_RESULT(result);

    prevCharClass = 0;

    *outputIndex += 1;
    for(i = inputStartIndex + 1; i <= inputEndIndex; i++)
    {
        result = inputTextObj->getChar(inputTextObj, i, &currChar, &trailerSourceIndex);
        TS_CHECK_RESULT(result);

        currCharClass = TsNorm_getCombiningClass(currChar);

        /*
        D2. In any character sequence beginning with a starter S, a
        character C is blocked from S if and only if there is some character
        B between S and C, and either B is a starter or it has the same or
        higher combining class as C.
        */
        composedPair = 0;
        if((currCharClass > prevCharClass) || (prevCharClass == 0))
        {
            composedPair = composeChars(composedChar, currChar);
            if(composedPair != 0)
            {
                composedChar = composedPair;
                currCharClass = 0; /* to prevent D2 blocking */
            }
        }
        if(composedPair == 0)
        {
            result = outputTextObj->setChar(outputTextObj, *outputIndex, currChar, trailerSourceIndex);
            TS_CHECK_RESULT(result);

            *outputIndex += 1;
        }
        prevCharClass = currCharClass;
    }
    result = outputTextObj->setChar(outputTextObj, outputStarterCharIndex, composedChar, starterSourceIndex);
    TS_CHECK_RESULT(result);

    return TS_OK;
}


static TsInt32
normalizeCompatibilityJamo(TsInt32 compatibilityJamo)
{
    TsInt32 baseJamo;

    if((compatibilityJamo >= 0x3131) && (compatibilityJamo <= 0x318E))
    {
        baseJamo = (TsInt32)jamoTable[(compatibilityJamo - 0x3131)];
    }
    else
    {
        baseJamo = (TsInt32)compatibilityJamo;
    }

    return baseJamo;
}


static TsResult
normalizeHangulJamoIntoHangulSyllables(
    TS_CONST TsNormTextObj *inputTextObj,
    TsInt32      *inputIndex,
    TsInt32       inputEndIndex,
    TsNormTextObj *outputTextObj,
    TsInt32       outputIndex
)
{
    TsInt32 SBase, LBase, VBase, TBase;
    TsInt32 LCount, VCount, TCount, SCount;
    TsInt32 LIndex, VIndex, TIndex, SIndex;
    TsInt32 charsNormalized;
    TsInt32 char1, char2, char3;
    TsInt32 sourceIndex, unusedSourceIndex;
    TsUInt32 syllable;
    TsInt32 charsLeft;
    TsResult result;

    SBase = 0xAC00;
    LBase = 0x1100;
    VBase = 0x1161;
    TBase = 0x11A7;
    LCount = 19;
    VCount = 21;
    TCount = 28;
    SCount = LCount * VCount * TCount;

    charsNormalized = 1;
    syllable = 0;
    charsLeft = (TsInt32)inputEndIndex - (TsInt32)*inputIndex;

    result = inputTextObj->getChar(inputTextObj, *inputIndex, (TsUInt32*)&char1, &sourceIndex);
    TS_CHECK_RESULT(result);

    if(charsLeft >= 1) /* i.e. at least 2 chars (for LV) left */
    {
        TIndex = 0;

        result = inputTextObj->getChar(inputTextObj, *inputIndex + 1, (TsUInt32*)&char2, &unusedSourceIndex);
        TS_CHECK_RESULT(result);

        LIndex = normalizeCompatibilityJamo(char1) - LBase;
        if((LIndex >= 0) && (LIndex <= LCount))
        {
            VIndex = normalizeCompatibilityJamo(char2) - VBase;
            if((VIndex >= 0) && (VIndex <= VCount))
            {
                charsNormalized = 2;
                syllable = (TsUInt16)((LIndex * VCount + VIndex) * TCount + SBase);
            }
        }
        if(syllable == 0 || charsLeft >=2)
        {
            if(syllable != 0)
            {
                /* LV found, check if 3rd character is T */
                result = inputTextObj->getChar(inputTextObj, *inputIndex + 2, (TsUInt32*)&char3, &unusedSourceIndex);
                TS_CHECK_RESULT(result);
            }
            else
            {
                /* first character may be a syllable LV, check if char2 is a T*/
                syllable = char1;
                char3 = char2;
            }

            SIndex = normalizeCompatibilityJamo(syllable) - SBase;
            if (SIndex >= 0 && SIndex < SCount && (SIndex % TCount) == 0) 
            {
                TIndex = normalizeCompatibilityJamo(char3) - TBase;
                if (TIndex >= 0 && TIndex <= TCount) 
                {
                    /* make syllable of form LVT */
                    charsNormalized++;
                    syllable += TIndex;
                }
            }
        }
    }
    if(syllable != 0)
    {
        result = outputTextObj->setChar(outputTextObj, outputIndex, syllable, sourceIndex);
    } else
    {
        result = outputTextObj->setChar(outputTextObj, outputIndex, (TsUInt32)char1, sourceIndex);
    }
    TS_CHECK_RESULT(result);

    *inputIndex += (charsNormalized - 1);

    return TS_OK;
}

/*lint +fpn */ /* be sure to check for NULL pointer issues in exported functions */

TsResult
TsNorm_composeStringToNFC(
    TS_CONST TsNormTextObj *inputTextObj,
    TsInt32       inputStartIndex,
    TsInt32       inputEndIndex,

    TsNormTextObj *outputTextObj,
    TsInt32       outputStartIndex,
    TsInt32       *outputEndIndex, /* output only, not an input */

    TsNormTextObj *bufferForNFDObj
)
{
    TsBool   isGoodStarterIndex;
    TsBool   isCombiningLetter;
    TsBool   isCompositionExcluded;
    TsBool   isProcessingNeeded;
    TsInt32 outputIndex;
    TsInt32 inputIndex;
    TsUInt32 inputChar;
    TsCombClassType inputCharClass;
    TsInt32 outputStarterCharIndex;
    TsInt32 inputStarterCharIndex;
    TsInt32 endOfCombiningCharRunIndex;
    TsInt32 endOfNFDIndex;
    TsInt32 sourceIndex;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(inputTextObj);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(outputTextObj);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(outputEndIndex);

    inputIndex = inputStartIndex;
    outputIndex = outputStartIndex;

    *outputEndIndex = 0;

    outputStarterCharIndex = 0;
    inputStarterCharIndex = 0;
    isGoodStarterIndex = FALSE;
    isProcessingNeeded = FALSE;

    result = TS_OK;

    while(inputIndex <= inputEndIndex)
    {
        result = inputTextObj->getChar(inputTextObj, inputIndex, &inputChar, &sourceIndex);
        TS_CHECK_RESULT(result);

        TsNorm_getCombiningData(inputChar, &inputCharClass, &isCombiningLetter, &isCompositionExcluded);
        if((inputCharClass != 0) || isCombiningLetter)
        {
            /* it IS a combining mark or a combining letter */
            isProcessingNeeded = TRUE;
        } else
        {
            /* it is NOT a combining mark or a combining letter */
            if(IS_HANGUL_JAMO(inputChar)||IS_HANGUL_SYLLABLE(inputChar))
            {
                normalizeHangulJamoIntoHangulSyllables(inputTextObj, &inputIndex, inputEndIndex, outputTextObj, outputIndex);
                isGoodStarterIndex = FALSE;
                outputIndex++;
            } else if(isCompositionExcluded)
            {
                inputStarterCharIndex = inputIndex;
                outputStarterCharIndex = outputIndex;
                isGoodStarterIndex = TRUE;
                isProcessingNeeded = TRUE;
            } else
            {
                result = outputTextObj->setChar(outputTextObj, outputIndex, inputChar, sourceIndex);
                TS_CHECK_RESULT(result);

                isGoodStarterIndex = TRUE;
                inputStarterCharIndex = inputIndex;
                outputStarterCharIndex = outputIndex;
                outputIndex++;
            }
        }
        if(isProcessingNeeded)
        {
            if(isGoodStarterIndex)
            {
                result = TsNorm_findEndOfRunOfCombiningLettersAndMarks(inputTextObj, inputIndex, inputEndIndex, &endOfCombiningCharRunIndex);
                TS_CHECK_RESULT(result);

                result = TsNorm_decomposeStringToNFD(
                    inputTextObj,
                    inputStarterCharIndex,
                    endOfCombiningCharRunIndex,
                    bufferForNFDObj,
                    0, /* NFD start index */
                    &endOfNFDIndex
                );
                TS_CHECK_RESULT(result);

                isGoodStarterIndex = FALSE;
                outputIndex = outputStarterCharIndex;
                composeRun(bufferForNFDObj, 0 /*NFD start index */, endOfNFDIndex, outputTextObj, &outputIndex);
                inputIndex = endOfCombiningCharRunIndex;
            } else
            {
                /* no good starter for combining mark/letter, so just copy it directly */

                /* TS_PRINTF_DEBUG(("WARNING: No good starter for combining mark/letter, copying directly from source:%u to output:%u.\n", sourceIndex, outputIndex)); */
                result = outputTextObj->setChar(outputTextObj, outputIndex, inputChar, sourceIndex);
                TS_CHECK_RESULT(result);

                outputIndex++;

                /* Idea: consider sorting any stray combining marks in place. Note: this is NOT needed for Unicode's NormalizationTest-4.0.0.txt */
            }
            isProcessingNeeded = FALSE;
        }
        inputIndex++;
    }
    outputIndex--;

    *outputEndIndex = outputIndex;

    return result;
}

#endif /* TS_NO_NORMALIZATION */

/*lint -fpn */ /* turn off checking for NULL pointer issues */
