/*****************************************************************************
 *
 *  tsshapertext.c  - Implements the interface to the TsShaperText class.
 *
 *  Copyright (C) 2005-2010, 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsshapertext.h"
#include "pvshapertext.h"
#include "tsmem.h"

#define GROWTH 8
#define GROWTH_MASK 0x07 /* (x | 0x07) + 1) => x rounded up to the next multiple of 8 */

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */


TsShaperText *
TsShaperText_new(TsMemMgr *memMgr)
{
    TsShaperText *shaperText;

    TS_SET_MEMSTR(memMgr, "TsShaperText_new");
    shaperText = TsMemMgr_malloc(memMgr, sizeof(TsShaperText));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(shaperText);
    TS_MEMSET(shaperText, 0, sizeof(TsShaperText));

    shaperText->memMgr = TsMemMgr_copyHandle(memMgr);

    return shaperText;
}

void
TsShaperText_delete(TsShaperText *shaperText)
{
    if (shaperText != NULL)
    {
        TsMemMgr *memMgr;

        TsShaperText_done(shaperText);

        memMgr = shaperText->memMgr;

        TS_SET_MEMSTR(memMgr, "TsShaperText_delete");
        TsMemMgr_free(memMgr, shaperText);
        TS_CLEAR_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
    }
}

void
TsShaperText_done(TsShaperText *shaperText)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(shaperText);

    if (shaperText->textInfoArray != NULL)
    {
        TS_SET_MEMSTR(shaperText->memMgr, "TsShaperText_done");
        TsMemMgr_free(shaperText->memMgr, shaperText->textInfoArray);
        TS_CLEAR_MEMSTR(shaperText->memMgr);
    }

    shaperText->textInfoArray = NULL;

    shaperText->textInfoArrayLen = 0;
    shaperText->capacity = 0;

    shaperText->subArrayStart = 0;
    shaperText->subArrayLength = 0;

    shaperText->decompositionOccurred = FALSE;
}

TsResult
TsShaperText_init(TsShaperText *shaperText, TsLength minCapacity)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperText);

    if (minCapacity < 1)
        minCapacity = GROWTH;
    else
    {
        /* if minCapacity not an integer multiple of GROWTH,
           round to an integer multiple of GROWTH */
        if((minCapacity & GROWTH_MASK) != 0)
            minCapacity = ((minCapacity | GROWTH_MASK) + 1);
    }

    TS_SET_MEMSTR(shaperText->memMgr, "TsShaperText_init");
    shaperText->textInfoArray = TsMemMgr_malloc(shaperText->memMgr, sizeof(TsTextProcessInfo) * minCapacity);
    TS_CLEAR_MEMSTR(shaperText->memMgr);
    if (shaperText->textInfoArray == NULL)
    {
        TsShaperText_done(shaperText);
        return (TS_ERR_MALLOC_FAIL);
    }
    else
    {
        shaperText->textInfoArrayLen = 0;
        shaperText->capacity = minCapacity;

        shaperText->subArrayStart = 0;
        shaperText->subArrayLength = 0;

        TS_MEMSET(shaperText->textInfoArray, 0, sizeof(TsTextProcessInfo) * minCapacity);
        shaperText->decompositionOccurred = FALSE;
        shaperText->mappingRequired = TRUE;
        return (TS_OK);
    }
}

TsResult
TsShaperText_grow(void *derived, TsLength minCapacity)
{
    TsIndex i;
    TsShaperText *shaperText;
    TsTextProcessInfo *newTextInfoArray;

    shaperText = (TsShaperText *)derived;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(shaperText);

    if (shaperText->capacity < minCapacity)
    {
        minCapacity += TS_INT32_DIV8(minCapacity); /* make it 1/8 larger than we think we need, so there's plenty of room to grow, esp. for Nastaliq */

        newTextInfoArray = TsMemMgr_malloc(shaperText->memMgr, sizeof(TsTextProcessInfo) * minCapacity);
        if (newTextInfoArray == NULL)
            return (TS_ERR_MALLOC_FAIL);

        TS_MEMSET(newTextInfoArray, 0, sizeof(TsTextProcessInfo) * minCapacity);

        for (i = 0; i < shaperText->textInfoArrayLen; i++)
        {
            newTextInfoArray[i] = shaperText->textInfoArray[i];
        }

        if (shaperText->textInfoArray != NULL)
        {
            TS_SET_MEMSTR(shaperText->memMgr, "TsShaperText_grow");
            TsMemMgr_free(shaperText->memMgr, shaperText->textInfoArray);
            TS_CLEAR_MEMSTR(shaperText->memMgr);
        }

        shaperText->textInfoArray = newTextInfoArray;
        shaperText->capacity = minCapacity;
    }
    return (TS_OK);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */

TsLength
TsShaperText_length(void *derived)
{
    TsShaperText *shaperText;
    shaperText = (TsShaperText *)derived;
    return(shaperText->subArrayLength);     /* sub array used for OT */
}

/* append storage space for count chars after index,
   e.g. appending 3 chars at index 0 in "abc" -> "a   bc"
   and the empty spaces would get their textInfoArray data from "a" */
TsResult
TsShaperText_append(void *derived, TsIndex index, TsLength count)
{
    TsIndex src, dst, i;
    TsTextProcessInfo *gdp;
    TsShaperText *shaperText;
    TsResult result;

    shaperText = (TsShaperText *)derived;

    result = TsShaperText_grow(shaperText, shaperText->textInfoArrayLen + count);
    TS_CHECK_RESULT(result);

    src = index + shaperText->subArrayStart + 1;
    dst = src + count;
    i = shaperText->textInfoArrayLen - src;

    TS_ASSERT(i >= 0);
    if(i < 0)
    {
        return TS_ERR;
    }

    gdp = &shaperText->textInfoArray[src];

    TS_MEMMOVE(&shaperText->textInfoArray[dst], gdp, i * sizeof(TsTextProcessInfo));

    shaperText->textInfoArrayLen += count;
    shaperText->subArrayLength += count;

    for (i = 0; i < count; i++)
    {
        TsUInt16 flags;

        *gdp = *(gdp - 1);

        flags = (gdp - 1)->boundaryFlags;

        (gdp - 1)->boundaryFlags = flags & (TS_START_FLAGS | TS_OTHER_FLAGS);

        gdp->character     = TsUnicode_NOP;
        gdp->glyphID       = TsGlyphID_NOP;
        gdp->boundaryFlags = flags & (TS_END_FLAGS | TS_OTHER_FLAGS);
        gdp->advance.x      = 0;
        gdp->advance.y      = 0;
        gdp->context       = TS_CONTEXT_NONE;
        TsPositionAdjust_defaultPos(&gdp->posDelta);
        gdp++;
    }
    return TS_OK;
}

/* insert storage space for count chars at index,
   e.g. inserting 3 chars at index 0 in "abc" -> "   abc"
   and the empty spaces would get their textInfoArray data from "a" */
TsResult
TsShaperText_insert(void *derived, TsIndex index, TsLength count)
{
    TsIndex src, dst, i;
    TsTextProcessInfo *gdp;
    TsShaperText *shaperText;
    TsResult result;

    shaperText = (TsShaperText *)derived;

    result = TsShaperText_grow(shaperText, shaperText->textInfoArrayLen + count);
    TS_CHECK_RESULT(result);

    src = index + shaperText->subArrayStart;
    dst = src + count;
    i = shaperText->textInfoArrayLen - src;

    TS_ASSERT(i >= 0);
    if(i < 0)
    {
        return TS_ERR;
    }

    gdp = &shaperText->textInfoArray[src];

    TS_MEMMOVE(&shaperText->textInfoArray[dst], gdp, i * sizeof(TsTextProcessInfo));

    shaperText->textInfoArrayLen += count;
    shaperText->subArrayLength += count;

    gdp = &shaperText->textInfoArray[dst - 1];

    for (i = count; i > 0; i--)
    {
        TsUInt16 flags;

        *gdp = *(gdp + 1);

        flags = (gdp + 1)->boundaryFlags;

        (gdp + 1)->boundaryFlags = flags & (TS_END_FLAGS | TS_OTHER_FLAGS);

        gdp->character     = TsUnicode_NOP;
        gdp->glyphID       = TsGlyphID_NOP;
        gdp->boundaryFlags = flags & (TS_START_FLAGS | TS_OTHER_FLAGS);
        gdp->advance.x      = 0;
        gdp->advance.y      = 0;
        gdp->context       = TS_CONTEXT_NONE;
        TsPositionAdjust_defaultPos(&gdp->posDelta);
        gdp--;
    }
    return TS_OK;
}

TsUInt32
TsShaperText_getUnicode(void *derived, TsIndex index)
{
    TsShaperText *shaperText;
    shaperText = (TsShaperText *)derived;
    return(shaperText->textInfoArray[index + shaperText->subArrayStart].character);
}

TsUInt16
TsShaperText_getGlyphID(void *derived, TsIndex index)
{
    TsShaperText *shaperText;
    shaperText = (TsShaperText *)derived;
    return(shaperText->textInfoArray[index + shaperText->subArrayStart].glyphID);
}

void
TsShaperText_setGlyphID(void *derived, TsIndex index, TsUInt16 gID)
{
    TsShaperText *shaperText;
    shaperText = (TsShaperText *)derived;
    shaperText->textInfoArray[index + shaperText->subArrayStart].glyphID = gID;
}

TsContextPosition
TsShaperText_getContext(void *derived, TsIndex index)
{
    TsShaperText *shaperText;
    shaperText = (TsShaperText *)derived;
    return(shaperText->textInfoArray[index + shaperText->subArrayStart].context);
}

void
TsShaperText_setContext(void *derived, TsIndex index, TsContextPosition cp)
{
    TsShaperText *shaperText;
    shaperText = (TsShaperText *)derived;
    shaperText->textInfoArray[index + shaperText->subArrayStart].context = cp;
}

TsPositionAdjust *
TsShaperText_positionAdjust(void *derived, TsIndex index)
{
    TsShaperText *shaperText;
    shaperText = (TsShaperText *)derived;
    return(&shaperText->textInfoArray[index + shaperText->subArrayStart].posDelta);
}


TsResult
TsShaperText_splitCharacter(TsShaperText *shaperText, TsInt32 index, TsUInt32 newChar1, TsUInt32 newChar2)
{
    TsResult result;

    result = TsShaperText_append(shaperText, index, 1);
    if (result == TS_OK)
    {
        shaperText->textInfoArray[index    ].character = newChar1;
        shaperText->textInfoArray[index + 1].character = newChar2;
        shaperText->textInfoArray[index    ].glyphID = TsGlyphID_UnmappedGlyph;
        shaperText->textInfoArray[index + 1].glyphID = TsGlyphID_UnmappedGlyph;
    }

    return result;
}


TsResult
TsShaperText_trisectCharacter(TsShaperText *shaperText, TsInt32 index, TsUInt32 newChar1, TsUInt32 newChar2, TsUInt32 newChar3)
{
    TsResult result;

    result = TsShaperText_append(shaperText, index, 2);
    if (result == TS_OK)
    {
        shaperText->textInfoArray[index    ].character = newChar1;
        shaperText->textInfoArray[index + 1].character = newChar2;
        shaperText->textInfoArray[index + 2].character = newChar3;
        shaperText->textInfoArray[index    ].glyphID = TsGlyphID_UnmappedGlyph;
        shaperText->textInfoArray[index + 1].glyphID = TsGlyphID_UnmappedGlyph;
        shaperText->textInfoArray[index + 2].glyphID = TsGlyphID_UnmappedGlyph;
    }

    return result;
}


void
TsShaperText_swapCharacters(TS_CONST TsShaperText *shaperText, TsInt32 index1, TsInt32 index2)
{
    /*
    NOTE: this code does NOT swap the source indices and it does NOT swap the
    boundary flags. This is intentional. If the boundary flags were swapped, it
    would adversely affect line breaking and caret positioning. If the source
    indices were swapped, it would adversely affect backspacing over a reordered
    grapheme.

    EXAMPLE: "sti" in Devanagari ("\u0938\u094D\u0924\u093F") gets reordered to
    "ist". The caret should only go before the "i" and after the "t",
    backspacing from after the "t" should remove the "i", then the "t", (then
    the halant mark,) then the "s" in that order.
    */

    TsTextProcessInfo tempChar;
    TsIndex sourceIndex1, sourceIndex2;
    TsUInt16 boundaryFlags1, boundaryFlags2;

    sourceIndex1 = shaperText->textInfoArray[index1].sourceIndex;
    sourceIndex2 = shaperText->textInfoArray[index2].sourceIndex;
    boundaryFlags1 = shaperText->textInfoArray[index1].boundaryFlags;
    boundaryFlags2 = shaperText->textInfoArray[index2].boundaryFlags;

    /* swap all data */
    tempChar = shaperText->textInfoArray[index1];
    shaperText->textInfoArray[index1] = shaperText->textInfoArray[index2];
    shaperText->textInfoArray[index2] = tempChar;


    /* restore source indices and boundary flags */
    shaperText->textInfoArray[index1].sourceIndex = sourceIndex1;
    shaperText->textInfoArray[index2].sourceIndex = sourceIndex2;
    shaperText->textInfoArray[index1].boundaryFlags = boundaryFlags1;
    shaperText->textInfoArray[index2].boundaryFlags = boundaryFlags2;
}


#ifndef TS_NO_OPENTYPE


#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
void InitWordBlockFuncs(TsOtWordBlockFuncs *pf)
{
    pf->length = TsShaperText_length;
    pf->append = TsShaperText_append;
    pf->getUnicode = TsShaperText_getUnicode;
    pf->getGlyphID = TsShaperText_getGlyphID;
    pf->setGlyphID = TsShaperText_setGlyphID;
    pf->getContext = TsShaperText_getContext;
    pf->setContext = TsShaperText_setContext;
    pf->positionAdjust = TsShaperText_positionAdjust;
}
#else /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES */
TS_CONST TsOtWordBlockFuncs textProcessInfoArray_otWordBlockFuncs =
{
    TsShaperText_length,
    TsShaperText_append,
    TsShaperText_getUnicode,
    TsShaperText_getGlyphID,
    TsShaperText_setGlyphID,
    TsShaperText_getContext,
    TsShaperText_setContext,
    TsShaperText_positionAdjust
};
#endif /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES */


#endif /* TS_NO_OPENTYPE */
