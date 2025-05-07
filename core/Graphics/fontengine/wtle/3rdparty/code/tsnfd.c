/*****************************************************************************
 *
 *  tsnfd.c
 *
 *  NFD - Normalization Form D
 *
 *  Copyright (C) 2005, 2009, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_NORMALIZATION

#include "tsnrmtxt.h"
#include "tsnfd.h"
#include "tsnfddat.h"
#include "tscmb.h"
#include "tsresult.h"


#define IS_HANGUL_SYLLABLE(x) ((x >= 0xAC00) && (x <= 0xD7AF))


/*
How to decompose Hangul, from:
    http://www.unicode.org/reports/tr15/#Hangul


A10.1 Common Constants

    static final int
        SBase = 0xAC00, LBase = 0x1100, VBase = 0x1161, TBase = 0x11A7,
        LCount = 19, VCount = 21, TCount = 28,
        NCount = VCount * TCount,   // 588
        SCount = LCount * NCount;   // 11172

A10.2 Hangul Decomposition

    public static String decomposeHangul(char s) {
        int SIndex = s - SBase;
        if (SIndex < 0 || SIndex >= SCount) {
            return String.valueOf(s);
        }
        StringBuffer result = new StringBuffer();
        int L = LBase + SIndex / NCount;
        int V = VBase + (SIndex % NCount) / TCount;
        int T = TBase + SIndex % TCount;
        result.append((char)L);
        result.append((char)V);
        if (T != TBase) result.append((char)T);
        return result.toString();
    }
*/

#define HANGUL_SBASE 0xAC00
#define HANGUL_LBASE 0x1100
#define HANGUL_VBASE 0x1161
#define HANGUL_TBASE 0x11A7
#define HANGUL_NCOUNT 588
#define HANGUL_TCOUNT  28

static TsResult
TsNorm_decomposeHangulSyllable(
    TsUInt32       origChar,
    TsNormTextObj *outputTextObj,
    TsInt32      *outputIndex,
    TsInt32       sourceIndex
)
{
    TsUInt32 SIndex;
    TsUInt32 L;
    TsUInt32 V;
    TsUInt32 T;
    TsResult result;

    SIndex = origChar - HANGUL_SBASE;
    L = HANGUL_LBASE + SIndex / HANGUL_NCOUNT;
    V = HANGUL_VBASE + (SIndex % HANGUL_NCOUNT) / HANGUL_TCOUNT;
    T = HANGUL_TBASE + SIndex % HANGUL_TCOUNT;

    result = outputTextObj->setChar(outputTextObj, *outputIndex, L, sourceIndex);
    TS_CHECK_RESULT(result);

    *outputIndex += 1;

    result = outputTextObj->setChar(outputTextObj, *outputIndex, V, sourceIndex);
    TS_CHECK_RESULT(result);

    *outputIndex += 1;

    if(T != HANGUL_TBASE)
    {
        result = outputTextObj->setChar(outputTextObj, *outputIndex, T, sourceIndex);
        TS_CHECK_RESULT(result);

        *outputIndex += 1;
    }

    return result;
}


/* Note: as of Unicode 4.0, no char canonically decomposes to more than 4 chars */
#define DECOMPOSITION_STACK_SIZE 4
static TsResult
TsNorm_decomposeCharFully(
    TsUInt32       origChar,
    TsNormTextObj *outputTextObj,
    TsInt32      *outputIndex,
    TsInt32       sourceIndex
)
{
    TsInt8 stackDepth;
    TsBool successfulDecomp;
    TsUInt32 decompChar1;
    TsUInt32 decompChar2;
    TsUInt32 compChar;
    TsUInt32 stack[DECOMPOSITION_STACK_SIZE];
    TsResult result;

    result = TS_OK;
    decompChar1 = 0;
    decompChar2 = 0;
    compChar = origChar;
    stackDepth = -1;

    do
    {
        successfulDecomp = TsNorm_decomposeChar(compChar, &decompChar1, &decompChar2);
        if(successfulDecomp)
        {
            if((decompChar2 != 0) && (stackDepth < (DECOMPOSITION_STACK_SIZE - 1)))
            {
                stackDepth++;
                stack[stackDepth] = decompChar2;
            }
            compChar = decompChar1;
        } else if(stackDepth < (DECOMPOSITION_STACK_SIZE - 1))
        {
            stackDepth++;
            stack[stackDepth] = compChar;
        }
    } while(successfulDecomp);

    while(stackDepth >= 0)
    {
        /*lint -save -e644 */ /* tell lint I'm sure the stack will be initialized by now */
        result = outputTextObj->setChar(outputTextObj, *outputIndex, stack[stackDepth], sourceIndex);
        TS_CHECK_RESULT(result);

        /*lint -restore */
        *outputIndex += 1;
        stackDepth--;
    }

    return result;
}



/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

TsResult
TsNorm_decomposeStringToNFD(
    TS_CONST TsNormTextObj *inputTextObj,
    TsInt32       inputStartIndex,
    TsInt32       inputEndIndex,
    TsNormTextObj *outputTextObj,
    TsInt32       outputStartIndex,
    TsInt32       *outputEndIndex
)
{
    TsInt32 outputIndex;
    TsInt32 inputIndex;
    TsInt32 sourceIndex;
    TsUInt32 origChar;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(inputTextObj);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(outputTextObj);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(outputEndIndex);

    inputIndex = inputStartIndex;
    outputIndex = outputStartIndex;
    *outputEndIndex = outputStartIndex;

    while(inputIndex <= inputEndIndex)
    {
        result = inputTextObj->getChar(inputTextObj, inputIndex, &origChar, &sourceIndex);
        TS_CHECK_RESULT(result);

        if(IS_HANGUL_SYLLABLE(origChar))
        {
            result = TsNorm_decomposeHangulSyllable(origChar, outputTextObj, &outputIndex, sourceIndex);
            TS_CHECK_RESULT(result);
        } else
        {
            result = TsNorm_decomposeCharFully(origChar, outputTextObj, &outputIndex, sourceIndex);
            TS_CHECK_RESULT(result);
        }
        inputIndex++;
    }
    outputIndex--;

    result = TsNorm_canonicallyReorderCombiningMarks(outputTextObj, outputStartIndex, outputIndex);
    TS_CHECK_RESULT(result);

    *outputEndIndex = outputIndex;

    return result;
}



TsBool
TsNorm_decomposeChar(TsUInt32 inputChar, TsUInt32 * pDecompChar1, TsUInt32 * pDecompChar2)
{
    TsBool successfulDecomposition;
    TsInt32 lower, middle, upper;
    TsUInt16 tableNum;
    TsInt32 index;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(pDecompChar1, FALSE);
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(pDecompChar2, FALSE);

    successfulDecomposition = FALSE;

    /* binary search -- do NOT use bsearch() due to issues with Symbian packing of arrays of structs */
    lower = -1;
    upper = TS_NUM_DECOMPOSITION_GROUPS;

    while(lower+1 != upper)
    {
        middle = TS_INT32_DIV2(lower + upper);
        if(decompositionIndex[middle].start > inputChar)
            upper = middle;
        else
            lower = middle;
    }

    if(lower >= 0)
    {
        if((decompositionIndex[lower].start <= inputChar) &&
           ((decompositionIndex[lower].start + decompositionIndex[lower].length) > inputChar))
        {
            /* found a matching block */
            tableNum = ((decompositionIndex[lower].tableNumAndIndex & 0xC000) >> 14);
            index = ((decompositionIndex[lower].tableNumAndIndex & 0x3FFF) +
                     (inputChar - decompositionIndex[lower].start));
            switch(tableNum)
            {
                case 0:
                    *pDecompChar1 = decompositionData0[index].decompChar1;
                    *pDecompChar2 = decompositionData0[index].decompChar2;
                    break;
                case 1:
                    *pDecompChar1 = decompositionData1[index].decompChar1;
                    *pDecompChar2 = 0;
                    break;
                case 2:
                    *pDecompChar1 = decompositionData2[index].decompChar1;
                    *pDecompChar2 = decompositionData2[index].decompChar2;
                    break;
                case 3:
                    *pDecompChar1 = decompositionData3[index].decompChar1;
                    *pDecompChar2 = 0;
                    break;
                default:
                    /* should never get here */
                    TS_ASSERT(0); /* Note: Klocwork reports unreacable code here. */
                    break;
            }

            if(*pDecompChar1 != 0) /* make sure it is not a padding entry */
                successfulDecomposition = TRUE;
        }
    }

    if(successfulDecomposition == FALSE)
    {
        *pDecompChar1 = 0;
        *pDecompChar2 = 0;
    }
    return successfulDecomposition;
}

#endif /* TS_NO_NORMALIZATION */


/*lint -fpn */ /* turn off checking for NULL pointer issues */
