/*****************************************************************************
 *
 *  tscmb.c - Code to process combining class data.
 *
 *  Copyright (C) 2005, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_NORMALIZATION

#include "tsuniprp.h"
#include "tsnrmtxt.h"
#include "tscmb.h"


/* General utility macros */
#define GET_COMBINING_CLASS(p)      ((TsCombClassType) (((p) & TS_COMBINING_CLASS_MASK) >> TS_COMBINING_CLASS_SHIFT))
#define TS_UNICODE_MAX_VALUE 0x010FFFF


static TsUInt32
getGeneralProps(TsUInt32 c)
{
    TsUInt32 A, B, C, D;
    TsUInt32 props;

    if (c <= 0xFF)
        props = tsGeneralPropsArray[tsGeneralPropsLut[c]];
    else
    {
        if (c > TS_UNICODE_MAX_VALUE)
            c = 0xFFFF;

        A = (c & TS_GENERAL_PROPS_INDEX_MASK_A) >> TS_GENERAL_PROPS_INDEX_SHIFT_A;
        B = (c & TS_GENERAL_PROPS_INDEX_MASK_B) >> TS_GENERAL_PROPS_INDEX_SHIFT_B;
        C = (c & TS_GENERAL_PROPS_INDEX_MASK_C) >> TS_GENERAL_PROPS_INDEX_SHIFT_C;
        D = (c & TS_GENERAL_PROPS_INDEX_MASK_D) >> TS_GENERAL_PROPS_INDEX_SHIFT_D;

        props = tsGeneralPropsArray[tsGeneralPropsLut[tsGeneralPropsIndex[tsGeneralPropsIndex[tsGeneralPropsIndex[A] + B] + C] + D]];
    }

    return(props);
}


static TsResult
sortRunOfCombiningMarks(
    TsNormTextObj *inputTextObj,
    TsInt32       runStartIndex,
    TsInt32       runEndIndex
)
{
    TsInt32 i, j;
    TsCombClassType class1, class2;
    TsUInt32 char1, char2;
    TsInt32 sourceIndex1, sourceIndex2;
    TsResult result;

    result = TS_OK;

    for(i=runStartIndex; i<runEndIndex; i++)
    {
        for (j=runStartIndex; j<(runEndIndex - (i-runStartIndex)); j++)
        {
            result = inputTextObj->getChar(inputTextObj, j, &char1, &sourceIndex1);
            TS_CHECK_RESULT(result);

            result = inputTextObj->getChar(inputTextObj, j+1, &char2, &sourceIndex2);
            TS_CHECK_RESULT(result);

            class1 = TsNorm_getCombiningClass(char1);
            class2 = TsNorm_getCombiningClass(char2);
            if ((class1 > class2))
            {
                result = inputTextObj->setChar(inputTextObj, j,   char2, sourceIndex2);
                TS_CHECK_RESULT(result);

                result = inputTextObj->setChar(inputTextObj, j+1, char1, sourceIndex1);
                TS_CHECK_RESULT(result);
            }
        }
    }

    return result;
}


/*lint +fpn *//* be sure to check for NULL pointer issues in exported functions */


TsCombClassType
TsNorm_getCombiningClass(TsUInt32 inputChar)
{
    return(GET_COMBINING_CLASS(getGeneralProps(inputChar)));
}


/* Normalization utility macros */
#define IS_COMBINING_LETTER(p)      ((TsBool)((((p) & TS_COMBINING_LETTERS_MASK) != 0) ? TRUE : FALSE))
#define IS_COMPOSITION_EXCLUDED(p)  ((TsBool)((((p) & TS_COMPOSITION_EXCLUSION_MASK) != 0) ? TRUE : FALSE))

TsBool
TsNorm_isCombiningLetter(TsUInt32 inputChar)
{
    return(IS_COMBINING_LETTER(getGeneralProps(inputChar)));
}


TsBool
TsNorm_isCompositionExcluded(TsUInt32 inputChar)
{
    return(IS_COMPOSITION_EXCLUDED(getGeneralProps(inputChar)));
}


void
TsNorm_getCombiningData(TsUInt32 inputChar, TsCombClassType *combiningClass, TsBool *isCombiningLetter, TsBool *isCompositionExcluded)
{
    TsUInt32 props;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(combiningClass);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(isCombiningLetter);
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(isCompositionExcluded);

    props = getGeneralProps(inputChar);

    *combiningClass = GET_COMBINING_CLASS(props);
    *isCombiningLetter = IS_COMBINING_LETTER(props);
    *isCompositionExcluded = IS_COMPOSITION_EXCLUDED(props);
}


TsResult
TsNorm_findEndOfRunOfCombiningLettersAndMarks(
    TS_CONST TsNormTextObj *inputTextObj,
    TsInt32       runStartIndex,
    TsInt32       inputEndIndex,
    TsInt32      *runEndIndex
)
{
    TsBool  isCombiningLetter;
    TsBool  isCompositionExcluded;
    TsUInt32 currChar;
    TsInt32 sourceIndex;
    TsCombClassType currClass;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(inputTextObj);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(runEndIndex);

    *runEndIndex = runStartIndex + 1;
    result = TS_OK;

    if(*runEndIndex <= inputEndIndex)
    {
        do
        {
            result = inputTextObj->getChar(inputTextObj, *runEndIndex, &currChar, &sourceIndex);
            TS_CHECK_RESULT(result);

            TsNorm_getCombiningData(currChar, &currClass, &isCombiningLetter, &isCompositionExcluded);
            if(((currClass != TS_COMB_CLASS_000) || isCombiningLetter) && (*runEndIndex <= inputEndIndex))
            {
                *runEndIndex += 1;
            }
        } while ((currClass != TS_COMB_CLASS_000) && (*runEndIndex <= inputEndIndex));
    }
    *runEndIndex -= 1;

    return result;
}


TsResult
TsNorm_findEndOfRunOfCombiningMarks(
    TS_CONST TsNormTextObj *inputTextObj,
    TsInt32       runStartIndex,
    TsInt32       inputEndIndex,
    TsInt32      *runEndIndex
)
{
    TsUInt32 currChar;
    TsInt32 sourceIndex;
    TsCombClassType currClass;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(inputTextObj);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(runEndIndex);

    result = TS_OK;

    *runEndIndex = runStartIndex + 1;

    if(*runEndIndex <= inputEndIndex)
    {
        do
        {
            result = inputTextObj->getChar(inputTextObj, *runEndIndex, &currChar, &sourceIndex);
            TS_CHECK_RESULT(result);

            currClass = TsNorm_getCombiningClass(currChar);
            if((currClass != TS_COMB_CLASS_000) && (*runEndIndex <= inputEndIndex))
            {
                *runEndIndex += 1;
            }
        } while ((currClass != TS_COMB_CLASS_000) && (*runEndIndex <= inputEndIndex));
    }
    *runEndIndex -= 1;

    return result;
}


TsResult
TsNorm_canonicallyReorderCombiningMarks(
    TsNormTextObj *inputTextObj,
    TsInt32       inputStartIndex,
    TsInt32       inputEndIndex
)
{
    TsInt32 i, runStartIndex, runEndIndex;
    TsInt32 sourceIndex;
    TsUInt32 currChar;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(inputTextObj);

    result = TS_OK;

    i = inputStartIndex;

    while(i <= inputEndIndex)
    {
        result = inputTextObj->getChar(inputTextObj, i, &currChar, &sourceIndex);
        TS_CHECK_RESULT(result);

        if(TsNorm_getCombiningClass(currChar) != TS_COMB_CLASS_000)
        {
            runStartIndex = i;

            result = TsNorm_findEndOfRunOfCombiningMarks(inputTextObj, runStartIndex, inputEndIndex, &runEndIndex);
            TS_CHECK_RESULT(result);

            result = sortRunOfCombiningMarks(inputTextObj, runStartIndex, runEndIndex);
            TS_CHECK_RESULT(result);
            i = runEndIndex;
        }
        i++;
    }
    return result;
}


#endif /* TS_NO_NORMALIZATION */

/*lint -fpn */ /* turn off checking for NULL pointer issues */
