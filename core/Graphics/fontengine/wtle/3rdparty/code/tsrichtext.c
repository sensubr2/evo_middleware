/*****************************************************************************
 *
 *  tsrichtext.c - Implements TsRichText class derived from TsText.
 *
 *  Copyright (C) 2008, 2011, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tsmem.h"
#include "tstag.h"
#include "tsdynarr.h"
#include "tsresult.h"
#include "tstext.h"
#include "pvtext.h"
#include "tsstring.h"
#include "tsfontst.h"
#include "tsunicde.h"

#ifndef TS_NDEBUG
#include "tsfont.h"

#define FIXED_TO_DOUBLE(x)      ((double)x / (double)TS_FIXED_ONE)
#endif

#define TS_RICH_TEXT_NEW_MODE             TsMakeTag('r', 't', 'n', 'm')
#define TS_RICH_TEXT_COPY_MODE            TsMakeTag('r', 't', 'c', 'm')
#define TS_RICH_TEXT_REFERENCE_MODE       TsMakeTag('r', 't', 'r', 'm')

/* Define a local TsResult code that indicates a setAttrib resulted in no action because
 * the attribute value and range were identical to an existing value and range
 */
#define TS_ATTRIB_DUPLICATE_ENTRY       ((TsResult)-2000)

static TsUInt32
TsRichText_getChar(void *data, TsInt32 index);

static TsInt32
TsRichText_length(void *data);


struct TsRichText_
{
    TsTag mode;                         /* keep this first - used to confirm usage */
    TsInt32 length;                     /* length of the text in Unicode characters */

    TsUInt32 attribFlags;               /* bit field with bit set if attribute has been defined */
    TsUInt32 properties;                /* derived properties of characters within the text object */
    TsUInt8 optionFlags;                /* Text-related flags stored as bit field */

    TsDynamicArray string_s;            /* <TsString> */
    TsDynamicArray charAttMaps;         /* <TsAttribMap> */
    TsDynamicArray paraAttMaps;         /* <TsAttribMap> */
    TsDynamicArray paragraphs;          /* <TsParagraph> */

    TsMemMgr *memMgr;                   /* memory manager object, or NULL */
    TsText *text;                       /* pointer to base class */
};



/*******************************************************************/
/*** Atttribute maps  **********************************************/
/*******************************************************************/


typedef struct TsAttribRange_
{
    TsInt32 startIndex;
    TsInt32 endIndex;
    TsAttribValue value;
} TsAttribRange;


static TsInt32
TsAttribRange_compare(void *object1, void *object2)
{
    TsAttribRange *v1;
    TsAttribRange *v2;

    v1 = (TsAttribRange *)object1;
    v2 = (TsAttribRange *)object2;

    if (v1->startIndex < v2->startIndex)
        return(-1);
    else if (v1->startIndex > v2->startIndex)
        return(1);

    if (v1->endIndex < v2->endIndex)
        return(-1);
    else if (v1->endIndex > v2->endIndex)
        return(-1);

    return(0);
}


/* Private data: do not access directly */
typedef struct TsAttribMap_
{
    TsTag tag;
    TsSize size;        /* size of a value in bytes */
    /* TsObject obj; */

    TsDynamicArray /* <TsAttribRange> */ range_s;
} TsAttribMap;


static TsResult
TsAttribMap_init(TsAttribMap *m, TsMemMgr *memMgr, TsTag tag, TsSize size, TsObject *obj)
{
    TsResult result;

    /* First set attribute tag */
    m->tag = tag;

    /* Set the object */
    m->size = size;
    TS_UNUSED_PARAMETER(obj); /* make lint happy */

    /* Initialize the array of ranges */
    result = TsDynamicArray_initex(&m->range_s, memMgr,
                                 sizeof(TsAttribRange),
                                 NULL,
                                 NULL,
                                 TsAttribRange_compare,
                                 NULL);

    return(result);
}


static TsInt32
TsAttribMap_compare(void *object1, void *object2)
{
    TsAttribMap *m1;
    TsAttribMap *m2;

    m1 = (TsAttribMap *)object1;
    m2 = (TsAttribMap *)object2;

    if (m1->tag < m2->tag)
        return(-1);
    else if (m1->tag == m2->tag)
        return(0);
    else
        return(1);
}


static void
TsAttribMap_done(void *object)
{
    TsAttribMap *m;
    TsInt32 i;

    m = (TsAttribMap *)object;

    TS_STORE_MEMSTR(m->range_s.memMgr);
    TS_SET_MEMSTR(m->range_s.memMgr, "TsAttribMap_done (range_s)");

    /* Special case handling for fontStyle */
    if ( (m->tag == TS_ATTRIB_FONTSTYLE) || (m->tag == TS_ATTRIB_INTERNAL_FONTSTYLE) )
    {
        TsInt32 numRanges;
        numRanges = TsDynamicArray_length(&m->range_s);
        for (i=numRanges; i-->0;)
        {
            TsAttribRange *range;
            range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, i);
            if (range != NULL)
            {
                TsFontStyle_releaseHandle(range->value.fontStyle);
            }
        }
    }
    if (m->tag == TS_ATTRIB_CHAR_SUBSTITUTION)
    {
        TsInt32 numRanges;
        numRanges = TsDynamicArray_length(&m->range_s);
        for (i=numRanges; i-->0;)
        {
            TsAttribRange *range;
            range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, i);
            if (range != NULL)
            {
                if (range->value.charSubstitution.callback.remove != NULL)
                    range->value.charSubstitution.callback.remove(
                        range->value.charSubstitution.callback.view,
                        range->value.charSubstitution.imageID);
            }
        }
    }

    TsDynamicArray_done(&m->range_s);
    TS_RESTORE_MEMSTR(m->range_s.memMgr)
}


static TsResult
TsAttribMap_insertRange(TsAttribMap *m, TsInt32 startIndex, TsInt32 endIndex, TS_CONST void *value)
{
    TsAttribRange range;
    TsIndex i;

    range.startIndex = startIndex;
    range.endIndex = endIndex;
    TS_MEMSET(&range.value, 0, sizeof(TsAttribValue));
    TS_MEMCPY(&range.value, value, m->size);

    if ( (m->tag == TS_ATTRIB_FONTSTYLE) || (m->tag == TS_ATTRIB_INTERNAL_FONTSTYLE) )
        TsFontStyle_copyHandle(((TsAttribValue *)value)->fontStyle);

    i = TsDynamicArray_insert(&m->range_s, &range);

    if (i<0)
    {
        if ( (m->tag == TS_ATTRIB_FONTSTYLE) || (m->tag == TS_ATTRIB_INTERNAL_FONTSTYLE) )
            TsFontStyle_releaseHandle(((TsAttribValue *)value)->fontStyle);
        return(TS_ERR_REALLOC_FAIL);
    }
    else
        return(TS_OK);
}


static TsResult
TsAttribMap_removeRange(TsAttribMap *m, TsIndex i)
{
    TsBool removed;
    TsAttribRange *range;

    if ( (m->tag == TS_ATTRIB_FONTSTYLE) || (m->tag == TS_ATTRIB_INTERNAL_FONTSTYLE) )
    {
        range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, i);
        if (range == NULL)
            return(TS_ERR);
        TsFontStyle_releaseHandle(range->value.fontStyle);
    }

    if (m->tag == TS_ATTRIB_CHAR_SUBSTITUTION)
    {
        range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, i);
        if (range == NULL)
            return(TS_ERR);
        if (range->value.charSubstitution.callback.remove != NULL)
            range->value.charSubstitution.callback.remove(
                range->value.charSubstitution.callback.view,
                range->value.charSubstitution.imageID);
    }
    removed = TsDynamicArray_remove(&m->range_s, i);
    if (removed == FALSE)
        return(TS_ERR_ARGUMENT_OUT_OF_RANGE);
    else
        return(TS_OK);
}


static TsResult
TsAttribMap_setEntry(TsAttribMap *m, TS_CONST void *value, TsInt32 startIndex, TsInt32 endIndex)
{
    TsInt32 i;
    TsInt32 numRanges;
    TsAttribRange *range;
    TsAttribRange orig;
    TsResult result;
    TsBool merged;

    if (startIndex > endIndex)
        return(TS_ERR);

    merged = FALSE;

    TS_SET_MEMSTR(m->range_s.memMgr, "TsAttribMap_setEntry");

    numRanges = TsDynamicArray_length(&m->range_s);
    for (i=numRanges; i-->0;)
    {
        range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, i);
        if (range == NULL)
            break;

        if (m->tag != TS_ATTRIB_CHAR_SUBSTITUTION)
        {
            /* Values are the same */
            if (value != NULL && (TS_MEMCMP(value, &range->value, m->size) == 0))
            {
                /* Special case: values are the same and indexes are the same
                 * and we have not merged ranges in a previous iteration in loop.
                 * Since there is an exact match there is nothing to do and we 
                 * don't need to check the other ranges because they are sorted
                 * and non-overlapping. Return TS_ATTRIB_ALREADY_SET. This isn't an
                 * error - it's just an indication that there is no need to take 
                 * further action such as sending update notification to observers. 
                 */
                if (startIndex >= range->startIndex && endIndex <= range->endIndex && !merged)
                {
                    TS_CLEAR_MEMSTR(m->range_s.memMgr);
                    return TS_ATTRIB_DUPLICATE_ENTRY;
                }
                else if (startIndex > range->endIndex+1)  /* non-overlapping - insert new range */
                {
                    break;
                }
                else if (endIndex >= range->startIndex-1) /* overlapping - merge ranges */
                {
                    merged = TRUE;
                    startIndex = MIN(startIndex, range->startIndex);
                    endIndex = MAX(endIndex, range->endIndex);

                    result = TsAttribMap_removeRange(m, i);
                    TS_CHECK_RESULT(result);
                }
            }
            else /* Values are not the same */
            {
                if (startIndex > range->endIndex) /* non-overlapping - insert new range */
                {
                    break;
                }
                else if (endIndex >= range->startIndex) /* overlapping - split existing and insert new range */
                {
                    TsFontStyle *fs;

                    fs = NULL;

                    if (startIndex <= range->startIndex)
                    {
                        if (endIndex >= range->endIndex)
                        {
                            result = TsAttribMap_removeRange(m, i);
                        }
                        else
                        {
                            orig = *range;

                            if ( (m->tag == TS_ATTRIB_FONTSTYLE) || (m->tag == TS_ATTRIB_INTERNAL_FONTSTYLE) )
                            {
                                /* hold on to the original fontstyle in case it gets deleted in the removeRange below */
                                fs = TsFontStyle_copyHandle(orig.value.fontStyle);
                            }

                            result = TsAttribMap_removeRange(m, i);
                            if (result == TS_OK)
                            {
                                result = TsAttribMap_insertRange(m, endIndex+1, orig.endIndex, &orig.value);
                            }
                        }
                    }
                    else
                    {
                        orig = *range;

                        if ( (m->tag == TS_ATTRIB_FONTSTYLE) || (m->tag == TS_ATTRIB_INTERNAL_FONTSTYLE) )
                        {
                            /* hold on to the original fontstyle in case it gets deleted in the removeRange below */
                            fs = TsFontStyle_copyHandle(orig.value.fontStyle);
                        }

                        result = TsAttribMap_removeRange(m, i);
                        if (result == TS_OK)
                        {
                            result = TsAttribMap_insertRange(m, orig.startIndex, startIndex - 1, &orig.value);
                            if (result == TS_OK)
                            {
                                if (endIndex < orig.endIndex)
                                    result = TsAttribMap_insertRange(m, endIndex+1, orig.endIndex, &orig.value);
                            }
                        }
                    }

                    if (fs != NULL)
                        TsFontStyle_releaseHandle(fs);

                    TS_CHECK_RESULT(result);
                }
            }
        }
        else  /* Special handling for TS_ATTRIB_CHAR_SUBSTITUTION */
        {
            if (startIndex == range->startIndex && endIndex == range->endIndex && 
                value != NULL && (TS_MEMCMP(value, &range->value, m->size) == 0 && !merged))
            {
                /* Special case: values are the same and indexes are the same
                 * and we have not merged ranges in a previous iteration in loop.
                 * Since there is an exact match there is nothing to do and we 
                 * don't need to check the other ranges because they are sorted
                 * and non-overlapping. Return TS_ATTRIB_ALREADY_SET. This isn't an
                 * error - it's just an indication that there is no need to take 
                 * further action such as sending update notification to observers. 
                 */
                TS_CLEAR_MEMSTR(m->range_s.memMgr);
                return TS_ATTRIB_DUPLICATE_ENTRY;
            }
            else if (startIndex <= range->endIndex && endIndex >= range->startIndex)
            {
                merged = TRUE;
                result = TsAttribMap_removeRange(m, i);
                TS_CHECK_RESULT(result);
            }
        }
    }

    if (value != NULL)
        result = TsAttribMap_insertRange(m, startIndex, endIndex, value);
    else
        result = TS_OK;

    TS_CLEAR_MEMSTR(m->range_s.memMgr);
    return(result);
}

static TsInt32
findAttribMapRange(TS_CONST TsAttribMap *m, TsIndex index)
{
    TsInt32 numRanges;
    TsInt32 lower;
    TsInt32 middle;
    TsInt32 upper;
    TsAttribRange *range;

    numRanges = TsDynamicArray_length(&m->range_s);
    if(numRanges <= 1)
        return (numRanges - 1); /* i.e. -1 if no ranges, 0 if there's only one range */
    
    /* binary search -- do NOT use bsearch() due to issues with Symbian packing of arrays of structs */
    lower = -1;
    upper = numRanges;
    while(lower + 1 != upper)
    {
        middle = TS_INT32_DIV2(lower + upper);

        range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, middle);
        if (range == NULL)
            break;

        if(range->startIndex > index)
            upper = middle;
        else
            lower = middle;
    }

    if(lower == -1)
        lower = 0;

    return lower;
}

static void *
TsAttribMap_getEntry(TS_CONST TsAttribMap *m, TsIndex index, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TsInt32 currentStart;
    TsInt32 currentEnd;
    void *returnVal;
    TsAttribRange *range;
    TsInt32 rangeIndex;

    returnVal = NULL;
    currentStart = TS_START_OF_TEXT;
    currentEnd = TS_END_OF_TEXT;

    rangeIndex = findAttribMapRange(m, index);
    
    if(rangeIndex != -1)
    {
        range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, rangeIndex);
        if (range != NULL)
        {
            if (index < range->startIndex)
            {
                currentEnd = range->startIndex-1;
            }
            else if (index <= range->endIndex)
            {
                currentStart = range->startIndex;
                currentEnd = range->endIndex;
                returnVal = &range->value;
            }
            else
            {
                currentStart = range->endIndex + 1;
                if((rangeIndex + 1) < TsDynamicArray_length(&m->range_s))
                {
                    range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, (rangeIndex + 1));
                    if (range != NULL)
                    {
                        currentEnd = range->startIndex - 1; 
                    }
                }
            }
        }
    }

    if (startIndex != NULL)
        *startIndex = currentStart;
    if (endIndex != NULL)
        *endIndex = currentEnd;

    return(returnVal);
}


static void
TsAttribMap_updateCharSubstRangesAfterInsert(TsAttribMap *m, TsInt32 insertIndex,
                                    TsInt32 nChars)
{
    TsInt32 numRanges;
    TsInt32 i;
    TsAttribRange *range;

    numRanges = TsDynamicArray_length(&m->range_s);

    for (i=numRanges; i-->0;)
    {
        range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, i);
        if (range == NULL)
            break;

        if (insertIndex > range->endIndex)
            break;
        else if (insertIndex > range->startIndex)
            (void)TsAttribMap_removeRange(m, i);
        else
        {
            range->startIndex += nChars;
            range->endIndex += nChars;
        }
    }
}

static TsResult
TsAttribMap_updateCharSubstRangesAfterRemoval(TsAttribMap *m, TsInt32 removeIndex,
                                    TsInt32 nChars)
{
    TsInt32 numRanges;
    TsInt32 i;
    TsInt32 endIndex;
    TsAttribRange *range;


    /* This function requires that 0 <= removeIndex <= length-1 */
    numRanges = TsDynamicArray_length(&m->range_s);

    endIndex = removeIndex + nChars - 1;

    for (i=numRanges; i-->0;)
    {
        range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, i);
        if (range == NULL)
            break;

        if (removeIndex > range->endIndex)
            break;
        else if (endIndex >= range->startIndex)
        {
            TsResult result;
            result = TsAttribMap_removeRange(m, i);
            TS_CHECK_RESULT(result)
        }
        else
        {
            range->startIndex -= nChars;
            range->endIndex -= nChars;
        }
    }

    return(TS_OK);
}

static void
TsAttribMap_updateRangesAfterInsert(TS_CONST TsAttribMap *m, TsInt32 insertIndex,
                                    TsInt32 nChars)
{
    TsInt32 numRanges;
    TsInt32 i;
    TsAttribRange *range;

    numRanges = TsDynamicArray_length(&m->range_s);

    for (i=0; i<numRanges; i++)
    {
        range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, i);
        if (range == NULL)
            break;

        if (range->endIndex < TS_END_OF_TEXT)
        {
            if (insertIndex <= range->endIndex + 1)
            {
                range->endIndex += nChars;
            }
        }

        if (range->startIndex >= 0)
        {
            if (insertIndex <= range->startIndex)
            {
                if (range->startIndex != 0)
                {
                    range->startIndex += nChars;
                }
            }
        }
    }
}

static TsResult
TsAttribMap_updateRangesAfterRemoval(TsAttribMap *m, TsInt32 removeIndex,
                                    TsInt32 nChars, TsInt32 length)
{
    TsInt32 numRanges;
    TsInt32 i, j;
    TsAttribRange *range;

    /* This function requires that 0 <= removeIndex <= length-1 */
    numRanges = TsDynamicArray_length(&m->range_s);

    for (i=0, j=0; i<numRanges; i++)
    {
        range = (TsAttribRange *)TsDynamicArray_element(&m->range_s, j);
        if (range == NULL)
            break;

        if( (MAX(range->startIndex ,0) >= removeIndex) && (removeIndex + nChars -1 >= MIN(range->endIndex, length + nChars -1)) 
            && ((length > 0)||(TsDynamicArray_length(&m->range_s) > 1))
            )
        {
            TsResult result;
            result = TsAttribMap_removeRange(m, j);
            TS_CHECK_RESULT(result)
            continue;
        }

        if (range->endIndex < TS_END_OF_TEXT)
        {
            if (removeIndex <= range->endIndex)
            {
                if (removeIndex + nChars - 1 < range->endIndex)
                {
                    range->endIndex -= nChars;
                }
                else
                {
                    range->endIndex = removeIndex - 1;
                }
            }
        }

        if (range->startIndex > 0)
        {
            if (removeIndex < range->startIndex)
            {
                if (removeIndex+nChars < range->startIndex)
                {
                    range->startIndex -= nChars;
                }
                else
                {
                    range->startIndex = removeIndex;
                }
            }
        }

        if (range->startIndex <= 0)
        {
            range->startIndex = TS_START_OF_TEXT;
        }
        if (range->endIndex >= (length-1) )
        {
            range->endIndex = TS_END_OF_TEXT;
        }
        j++;
    }

    return(TS_OK);
}



/*******************************************************************/
/*** Paragraphs and paragraph attributes  **************************/
/*******************************************************************/

typedef struct TsParagraph_
{
    TsInt32 startIndex;
} TsParagraph;

static TsBool
isParagraphSeparator(TsUInt32 c)
{
    /* Note: the following code is equivalent to:
            TsBidiCharClass currType;
            currType = TsUnicode_getBidiCharType(c);
            return ((currType == TS_BIDI_B) &&
            (c != TS_CHAR_INFORMATION_SEPARATOR_FOUR  ) &&
            (c != TS_CHAR_INFORMATION_SEPARATOR_THREE ) &&
            (c != TS_CHAR_INFORMATION_SEPARATOR_TWO ) );
       here we are not considering 001C, 001D & 001E as paragraph separator
       because line break class of these unicodes is 'CM'(combining mark)
       due to which paragraphs and lines goes out of sync.

       But the bidi code and bidi data may be not be included in this build,
       so we can not rely on TsUnicode_getBidiCharType() being there,
       hence the code below.

       To confirm that this list is up-to-date, use the following:
            awk -F; "{print $5, $1, $2, $11}" UnicodeData.txt | grep "^B "
    */
    if (
        (c == TS_CHAR_LF                          ) ||
        (c == TS_CHAR_CR                          ) ||
        (c == TS_CHAR_NEXT_LINE                   ) ||
        (c == TS_CHAR_PARAGRAPH_SEPARATOR         )
    )
    {
        return TRUE;
    } else
    {
        return FALSE;
    }
}

#ifndef TS_NDEBUG
static void
debugPrintParagraphs(TS_CONST TsRichText *t)
{
    TsInt32 numParas;
    TsInt32 currPara;
    TsParagraph *para;
    TS_PRINTF_DEBUG(("----------\n"));
    TS_PRINTF_DEBUG(("t->paragraphs:\n\n"));
    TS_PRINTF_DEBUG(("paragraph number, start index\n"));
    numParas = TsDynamicArray_length(&t->paragraphs);
    currPara = 0;
    while(currPara < numParas)
    {
        para = TsDynamicArray_element(&t->paragraphs, currPara);
        if (para != NULL)
        {
            TS_PRINTF_DEBUG(("%ld, %ld\n", (signed long)currPara, (signed long)para->startIndex));
        }
        currPara += 1;
    }
    TS_PRINTF_DEBUG(("----------\n"));

}
#endif

static void
setParagraphStartIndex(TS_CONST TsRichText *t, TsInt32 paraNum, TsInt32 startIndex)
{
    TsInt32 maxPara;
    TsParagraph *para;

    maxPara = (TsDynamicArray_length(&t->paragraphs) - 1);

    if(paraNum <= maxPara)
    {
        para = TsDynamicArray_element(&t->paragraphs, paraNum);
        if(para != NULL)
        {
            para->startIndex = startIndex;
        }
    }
}


static TsInt32
getParagraphStartIndex(TS_CONST TsRichText *t, TsInt32 paraNum)
{
    TsInt32 startIndex;
    TsInt32 maxPara;
    TsParagraph *para;

    maxPara = (TsDynamicArray_length(&t->paragraphs) - 1);

    startIndex = -1;
    if(paraNum <= maxPara)
    {
        para = TsDynamicArray_element(&t->paragraphs, paraNum);
        if(para != NULL)
        {
            startIndex = para->startIndex;
        }
    }

    return startIndex;
}


static TsInt32
getParagraphEndIndex(TS_CONST TsRichText *t, TsInt32 paraNum)
{
    TsInt32 endIndex;
    TsInt32 maxParaNum;
    TsParagraph *para;
    TsInt32 maxParaStartIndex;
    TsInt32 nextParaNum;

    maxParaNum = (TsDynamicArray_length(&t->paragraphs) - 1);

    endIndex = 0;
    nextParaNum = paraNum + 1;
    if(nextParaNum <= maxParaNum)
    {
        para = TsDynamicArray_element(&t->paragraphs, nextParaNum);
        if(para != NULL)
            endIndex = para->startIndex - 1;
    } else
    {
        /* The following code is intended to handle the case of a "virtual"
           final paragraph with a start index one past the length of the text.
           This occurs when the last real paragraph is terminated with a
           paragraph separator (e.g. CR/LF). */
        para = TsDynamicArray_element(&t->paragraphs, maxParaNum);
        if(para != NULL)
            maxParaStartIndex = para->startIndex;
        else
            maxParaStartIndex = 0;
        endIndex = MAX(t->length-1, maxParaStartIndex);
    }

    return endIndex;
}


static TsInt32
getParagraphEndIndexForRemove(TS_CONST TsRichText *t, TsInt32 paraNum, TsInt32 nChars)
{
    TsInt32 endIndex;
    TsInt32 maxParaNum;
    TsParagraph *para;
    TsInt32 textLength;
    TsInt32 maxParaStartIndex;
    TsInt32 nextParaNum;

    maxParaNum = (TsDynamicArray_length(&t->paragraphs) - 1);

    endIndex = 0;
    nextParaNum = paraNum + 1;
    if(nextParaNum <= maxParaNum)
    {
        para = TsDynamicArray_element(&t->paragraphs, nextParaNum);
        if(para != NULL)
            endIndex = para->startIndex - 1;
    } else
    {
        /* The following code is intended to handle the case of a "virtual"
           final paragraph with a start index one past the length of the text.
           This occurs when the last real paragraph is terminated with a
           paragraph separator (e.g. CR/LF). */
        para = TsDynamicArray_element(&t->paragraphs, maxParaNum);
        if(para != NULL)
            maxParaStartIndex = para->startIndex;
        else
            maxParaStartIndex = 0;
        textLength = t->length;
        if (textLength == 0)
            /* in the process of removing all the text */
            endIndex = nChars - 1;
        else
        {
            endIndex = MAX(textLength, maxParaStartIndex);
            endIndex += nChars;
        }
    }

    return endIndex;
}


static TsInt32
TsRichText_getParagraphCount(void *data)
{
    TsInt32 numberOfParagraphs;
    TsRichText *t;

    t = (TsRichText*)data;

    if(t == NULL)
        numberOfParagraphs = 0;
    else
        numberOfParagraphs = TsDynamicArray_length(&t->paragraphs);

    return(numberOfParagraphs);
}

static TsResult
TsRichText_getParagraphRange(void *data, TsInt32 paragraph, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TsInt32 maxPara;
    TsRichText *t;

    t = (TsRichText*)data;

    if(t == NULL)
        return TS_ERR_ARGUMENT_IS_NULL_PTR;

    maxPara = (TsDynamicArray_length(&t->paragraphs) - 1);

    if((paragraph < 0) || (paragraph > maxPara))
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;

    if(startIndex != NULL)
    {
        *startIndex = getParagraphStartIndex(t, paragraph);
    }
    if(endIndex != NULL)
    {
        *endIndex = getParagraphEndIndex(t, paragraph);
    }
    return(TS_OK);
}


static TsInt32
TsRichText_getParagraph(void *data, TsInt32 index)
{
    TsInt32 lower;
    TsInt32 upper;
    TsInt32 middle;
    TsParagraph *para;
    TsRichText *t;

    t = (TsRichText*)data;


    /* binary search -- do NOT use bsearch() due to issues with Symbian packing of arrays of structs */
    lower = -1;
    upper = TsDynamicArray_length(&t->paragraphs);

    while(lower+1 != upper)
    {
        middle = TS_INT32_DIV2(lower + upper);

        para = TsDynamicArray_element(&t->paragraphs, middle);
        if (para == NULL)
            return -1;
        if(para->startIndex > index)
            upper = middle;
        else
            lower = middle;
    }

    /* if there are no paragraphs yet, set the paragraph to 0 so that
       the attributes will apply to any text that is added later */
    if(lower == -1)
        lower = 0;

    return(lower);
}


static void
incrementParagraphStartIndices(TS_CONST TsRichText *t, TsInt32 firstPara, TsInt32 nChars)
{
    TsInt32 numParas;
    TsInt32 currPara;
    TsParagraph *para;

    numParas = TsDynamicArray_length(&t->paragraphs);

    for(currPara = firstPara; currPara < numParas; currPara++)
    {
        para = TsDynamicArray_element(&t->paragraphs, currPara);
        if(para != NULL)
            para->startIndex += nChars;
    }
}


static void
decrementParagraphStartIndices(TS_CONST TsRichText *t, TsInt32 firstPara, TsInt32 nChars)
{
    TsInt32 numParas;
    TsInt32 currPara;
    TsParagraph *para;

    numParas = TsDynamicArray_length(&t->paragraphs);

    for(currPara = firstPara; currPara < numParas; currPara++)
    {
        para = TsDynamicArray_element(&t->paragraphs, currPara);
        if(para != NULL)
            para->startIndex -= nChars;
    }
}


static void
updateParaAttribMapsAfterInsert(TS_CONST TsRichText *t, TsInt32 firstPara, TsInt32 parasInserted)
{
    TsInt32 nMaps;
    TsInt32 i;
    TsAttribMap *map;

    nMaps = TsDynamicArray_length(&t->paraAttMaps);
    for (i=0; i<nMaps; i++)
    {
        map = TsDynamicArray_element(&t->paraAttMaps, i);
        if (map != NULL)
            TsAttribMap_updateRangesAfterInsert(map, (firstPara + 1), parasInserted);
    }
}


static void
updateParaAttribMapsAfterRemoval(TS_CONST TsRichText *t, TsInt32 firstPara, TsInt32 parasRemoved)
{
    TsInt32 nMaps, numParas;
    TsInt32 i;
    TsAttribMap *map;

    nMaps = TsDynamicArray_length(&t->paraAttMaps);
    numParas = TsDynamicArray_length(&t->paragraphs);
    for (i=0; i<nMaps; i++)
    {
        map = TsDynamicArray_element(&t->paraAttMaps, i);
        if (map != NULL)
        {
            if (TS_OK != TsAttribMap_updateRangesAfterRemoval(map, firstPara, parasRemoved, numParas))
            {
                TS_PRINTF_DEBUG(("TsAttribMap_updateRangesAfterRemoval returned an error\n"));
            }
        }
    }
}


static TsInt32
addParagraph(TsRichText *t, TsInt32 paraNum, TsInt32 startIndex)
{
    TsInt32 maxPara;
    TsParagraph para;
    TsInt32 parasInserted;
    TsIndex index;

    maxPara = (TsDynamicArray_length(&t->paragraphs) - 1);
    para.startIndex = startIndex;
    if(paraNum > maxPara)
    {
        TS_SET_MEMSTR(t->memMgr, "addParagraph (growing paragraphs array)");
        index = TsDynamicArray_append(&t->paragraphs, &para);
        if (index == -1)
            return -1;
        parasInserted = 0;
    } else
    {
        index = TsDynamicArray_insertBefore(&t->paragraphs, &para, paraNum);
        if (index == -1)
            return -1;
        parasInserted = 1;
    }
    return parasInserted;
}


static TsInt32
addNewParagraphs(TsRichText *t, TsInt32 insertIndex, TsInt32 nChars, TsInt32 firstPara)
{
    TsInt32 index;
    TsInt32 currPara;
    TsUInt32 currChar;
    TsUInt32 nextChar;
    TsInt32 maxPara;
    TsInt32 parasInserted;
    TsInt32 textLength;
    TsInt32 inserted;

    currPara = firstPara;
    parasInserted = 0;
    maxPara = (TsDynamicArray_length(&t->paragraphs) - 1);
    index = insertIndex;

    if(currPara > maxPara)
    {
        inserted = addParagraph(t, currPara, index);
        if (inserted == -1)
            return -1;
        parasInserted += inserted;
    }
    currPara += 1;

    if (TS_GET_FLAG(t->properties, TS_TEXT_HAS_PARAGRAPH_SEPARATOR))
    {
        textLength = TsRichText_length(t);
        while(index < (insertIndex + nChars))
        {
            currChar = TsRichText_getChar(t, index);
            if(isParagraphSeparator(currChar))
            {
                /* keep CR/LF pairs in the same paragraph */
                if((currChar == TS_CHAR_CR) && (index + 1 < textLength))
                {
                    nextChar = TsRichText_getChar(t, index + 1);
                    if(nextChar == TS_CHAR_LF)
                    {
                        index += 1;

                        /* handle case of inserted CR merging with pre-existing LF of current paragraph */
                        if(index == (insertIndex + nChars))
                        {
                            continue; /* don't need to add a paragraph in this case */
                        }
                    }
                }

                /* handle case of inserted LF merging with pre-existing CR of current paragraph */
                if((currChar == TS_CHAR_LF) && (index != 0) && (index == insertIndex))
                {
                    /* using nextChar for prevChar here, to save a variable */
                    nextChar = TsRichText_getChar(t, index - 1);
                    if(nextChar == TS_CHAR_CR)
                    {
                        index += 1;
                        continue; /* don't need to add a paragraph in this case */
                    }
                }

                inserted = addParagraph(t, currPara, (index + 1));
                if (inserted == -1)
                    return -1;
                parasInserted += inserted;
                currPara += 1;
            }
            index += 1;
        }
    }

    return parasInserted;
}

static TsBool
needToMergeLFWithCROfPrevPara(TsRichText *t, TsInt32 insertIndex, TsInt32 currPara)
{
    TsParagraph *para;

    if((currPara != 0) &&
       (insertIndex != 0) &&
       (TsRichText_getChar(t, insertIndex) == TS_CHAR_LF) &&
       (TsRichText_getChar(t, insertIndex - 1) == TS_CHAR_CR))
    {
        para = TsDynamicArray_element(&t->paragraphs, currPara);
        if (para != NULL)
        {
            if(insertIndex == para->startIndex)
                return TRUE;
        }
    }
    return FALSE;
}


static void
updateParagraphsAfterInsert(TsRichText *t, TsInt32 insertIndex, TsInt32 nChars)
{
    TsInt32 numParas;
    TsInt32 firstPara;
    TsInt32 parasInserted;

    numParas = TsDynamicArray_length(&t->paragraphs);

    if(numParas > 0)
    {
        firstPara = TsRichText_getParagraph(t, insertIndex);

        if(needToMergeLFWithCROfPrevPara(t, insertIndex, firstPara))
            firstPara--;
        incrementParagraphStartIndices(t, (firstPara + 1), nChars);
    } else
    {
        firstPara = 0;
    }

    parasInserted = addNewParagraphs(t, insertIndex, nChars, firstPara);
    if(parasInserted > 0)
    {
        updateParaAttribMapsAfterInsert(t, firstPara, parasInserted);
    }

#ifndef TS_NDEBUG
    if(TS_GET_FLAG(t->optionFlags, TS_TEXT_DEBUG_DUMP_PARAGRAPH_RANGES))
    {
        debugPrintParagraphs(t);
    }
#endif
}


static void
updateParagraphsAfterRemoval(TsRichText *t, TsInt32 removeStartIndex, TsInt32 nChars)
{
    TsInt32 firstPara, lastPara, currPara;
    TsInt32 parasRemoved;
    TsInt32 firstParaStartIndex, firstParaEndIndex, lastParaEndIndex;
    TsInt32 removeEndIndex;

    if (removeStartIndex < 0)
        removeStartIndex = 0;

    removeEndIndex = (removeStartIndex + nChars - 1);

    firstPara = TsRichText_getParagraph(t, removeStartIndex);
    firstParaStartIndex = getParagraphStartIndex(t, firstPara);
    firstParaEndIndex = getParagraphEndIndexForRemove(t, firstPara, nChars);

    /* do not remove the paragraph in which the removal range begins
       if the range does not include both the start and end of this paragraph */
    if((removeStartIndex > firstParaStartIndex) || (removeEndIndex < firstParaEndIndex))
    {
        firstPara += 1;
    }

    lastPara = TsRichText_getParagraph(t, removeEndIndex + 1);
    lastParaEndIndex = getParagraphEndIndexForRemove(t, lastPara, nChars);

    /* do not remove the paragraph in which the remove range ends
       if we removed the first paragraph
       and the remove range does not include the end of this last paragraph */
    if((removeStartIndex == firstParaStartIndex) && (removeEndIndex < lastParaEndIndex))
    {
        lastPara -= 1;
    }

    parasRemoved = 0;
    for(currPara = lastPara; currPara >= firstPara; currPara--)
    {
        TsDynamicArray_remove(&t->paragraphs, currPara);
        parasRemoved++;
    }

    decrementParagraphStartIndices(t, firstPara, nChars);

    if(parasRemoved > 0)
    {
        if(removeStartIndex == firstParaStartIndex)
        {
            setParagraphStartIndex(t, firstPara, firstParaStartIndex);
        }
        updateParaAttribMapsAfterRemoval(t, firstPara, parasRemoved);
    }

#ifndef TS_NDEBUG
    if(TS_GET_FLAG(t->optionFlags, TS_TEXT_DEBUG_DUMP_PARAGRAPH_RANGES))
    {
        debugPrintParagraphs(t);
    }
#endif
}

static void
updateCharAttribMapsAfterInsert(TS_CONST TsRichText *t, TsInt32 insertIndex, TsInt32 nChars)
{
    TsInt32 nMaps;
    TsInt32 i;
    TsAttribMap *map;

    nMaps = TsDynamicArray_length(&t->charAttMaps);

    for (i=0; i<nMaps; i++)
    {
        map = TsDynamicArray_element(&t->charAttMaps, i);
        if (map != NULL)
        {
            if (map->tag != TS_ATTRIB_CHAR_SUBSTITUTION)
                TsAttribMap_updateRangesAfterInsert(map, insertIndex, nChars);
            else
            {
                TsAttribMap_updateCharSubstRangesAfterInsert(map, insertIndex, nChars);
            }
        }
    }
}


static void
updateAttribMapsAfterInsert(TsRichText *t, TsInt32 insertIndex, TsInt32 nChars)
{
    updateParagraphsAfterInsert(t, insertIndex, nChars); /* updates paragraph list, then calls updateParaAttribMapsAfterRemoval */
    updateCharAttribMapsAfterInsert(t, insertIndex, nChars);
}

static void
updateCharAttribMapsAfterRemoval(TS_CONST TsRichText *t, TsInt32 removeIndex, TsInt32 nChars)
{
    TsInt32 nMaps;
    TsInt32 i;
    TsAttribMap *map;

    nMaps = TsDynamicArray_length(&t->charAttMaps);

    for (i=0; i<nMaps; i++)
    {
        map = TsDynamicArray_element(&t->charAttMaps, i);
        if (map != NULL)
        {
            if (map->tag != TS_ATTRIB_CHAR_SUBSTITUTION)
            {
                if (TS_OK != TsAttribMap_updateRangesAfterRemoval(map, removeIndex, nChars, t->length))
                    TS_PRINTF_DEBUG(("TsAttribMap_updateRangesAfterRemoval returned an error\n"));
            }
            else
            {
                if (TS_OK != TsAttribMap_updateCharSubstRangesAfterRemoval(map, removeIndex, nChars))
                    TS_PRINTF_DEBUG(("TsAttribMap_updateCharSubRangesAfterRemoval returned an error\n"));
            }
        }
    }
}


static void
updateProperties(TsRichText *t, TS_CONST TsString *string)
{
    if (t->length <= 0)
        t->properties = 0x00000000;
    else if (string != NULL)
        t->properties |= TsString_getProperties(string);
}


static void
updateAttribMapsAfterRemoval(TsRichText *t, TsInt32 removeIndex, TsInt32 nChars)
{
    updateParagraphsAfterRemoval(t, removeIndex, nChars); /* updates paragraph list, then calls updateParaAttribMapsAfterRemoval */
    updateCharAttribMapsAfterRemoval(t, removeIndex, nChars);
}


static TsString *
findRun(TS_CONST TsDynamicArray /* TsString */ *string_s, TS_CONST void *run,
                   TsInt32 *charIndex, TsInt32 *stringIndex)
{
    TsInt32 i;
    TsInt32 numStrings;
    TsString *string;

    numStrings = TsDynamicArray_length(string_s);
    *charIndex = 0;

    for (i=0; i<numStrings; i++)
    {
        string = (TsString *)TsDynamicArray_element(string_s, i);
        if ((string != NULL) && (string->data == run))
        {
            if (stringIndex != NULL)
                *stringIndex = i;
            return(string);
        }
        *charIndex += TsString_length(string);
    }

    return(NULL);
}


static TsEvent
determineEvent(TsTag tag)
{
    TsEvent ret;

    ret = TS_EVENT_TEXT_ATTRIBUTE_SHAPING_NEEDED;

    switch (tag)
    {
    case TS_ATTRIB_ALIGNMENT:
    case TS_ATTRIB_CHAR_SPACING:
    case TS_ATTRIB_INDENT:
    case TS_ATTRIB_LINE_SPACING:
    case TS_ATTRIB_LINE_SPACING_AMOUNT:
    case TS_ATTRIB_LEFT_INDENT:
    case TS_ATTRIB_RIGHT_INDENT:
    case TS_ATTRIB_SPACE_AFTER:
    case TS_ATTRIB_SPACE_BEFORE:
    case TS_ATTRIB_WORD_SPACING:
    case TS_ATTRIB_JUSTIFICATION:
    case TS_ATTRIB_LINE_PADDING_AFTER:
    case TS_ATTRIB_LINE_PADDING_BEFORE:
        ret = TS_EVENT_TEXT_ATTRIBUTE_LAYOUT_NEEDED;
        break;

    case TS_ATTRIB_BIDI_OVERRIDE:
    case TS_ATTRIB_FONTSTYLE:
    case TS_ATTRIB_LANGUAGE:
    case TS_ATTRIB_TEXT_DIRECTION:
    case TS_ATTRIB_CHAR_SUBSTITUTION:
        ret = TS_EVENT_TEXT_ATTRIBUTE_SHAPING_NEEDED;
        break;

    case TS_ATTRIB_EDGE_COLOR:
    case TS_ATTRIB_OVERLINE:
    case TS_ATTRIB_OVERLINE_COLOR:
    case TS_ATTRIB_SHADOW_COLOR:
    case TS_ATTRIB_STRIKEOUT:
    case TS_ATTRIB_STRIKEOUT_COLOR:
    case TS_ATTRIB_TEXT_COLOR:
    case TS_ATTRIB_UNDERLINE:
    case TS_ATTRIB_UNDERLINE_COLOR:
    case TS_ATTRIB_BACKGROUND_COLOR:
        ret = TS_EVENT_TEXT_ATTRIBUTE_REDISPLAY_NEEDED;
        break;

    case TS_ATTRIB_INTERNAL_FONTSTYLE:
        ret = TS_EVENT_NO_EVENT;
        break;

    default:
        break;
    }

    return ret;
}

#if 0
static TsBool
isLastPopulatedParagraphInDocument(TsRichText *t, TsInt32 currPara)
{
    TsInt32 lastParaNum;
    
    /* check if the last affected paragraph is the last populated paragraph of the document */
    
    lastParaNum = TsDynamicArray_length(&t->paragraphs) - 1;

    if(currPara == lastParaNum)
    {
        /* this is the last paragraph, period */ 
        return TRUE;
    }

    if(currPara == lastParaNum - 1)
    {
        if(getParagraphStartIndex(t, lastParaNum) == TsRichText_length(t))
        {
            /* this is the last populated paragraph,
               i.e. if the last paragraph is just a blank line */
            return TRUE;
        }
    }

    return FALSE;    
}
#endif

#ifndef TS_NDEBUG
static void
processFontStyle(TS_CONST TsFontStyle *fs)
{
    double d;
    TsChar str[128];
    TsFont *font;
    TsFontParam defaults, actual;

    TsFontParam_defaults(&defaults);
    TsFontStyle_getFontParams(fs, &actual);

    font = TsFontStyle_getFont(fs);
    TsFont_getName( font, 128, str);
    TsFont_releaseHandle(font);

    TS_PRINTF_DEBUG(("        %s\n",str));

    if (actual.size != defaults.size)
    {
        TS_PRINTF_DEBUG(( "                                                Size: %5ld\n", (signed long)TsFixed_round(actual.size)));
    }
    if (actual.width != defaults.width)
    {
        TS_PRINTF_DEBUG(( "                                                Width: %5ld\n", (signed long)TsFixed_round(actual.width)));
    }

    if (actual.skew != defaults.skew)
    {
        TS_PRINTF_DEBUG(( "                                                Skew: %5ld\n", (signed long)TsFixed_round(actual.skew)));
    }

    if (actual.orientation != defaults.orientation)
    {
        TS_PRINTF_DEBUG(( "                                                Orientation: %5ld\n", (signed long)TsFixed_round(actual.orientation)));
    }

    if (actual.edgeThickness != defaults.edgeThickness)
    {
        TS_PRINTF_DEBUG(( "                                                Edge Weight: %5ld\n", (signed long)TsFixed_round(actual.edgeThickness)));
    }

    if (actual.outlineOpacity != defaults.outlineOpacity)
    {
        TS_PRINTF_DEBUG(( "                                                Outline Opacity: %5ld\n", (signed long)TsFixed_round(actual.outlineOpacity)));
    }

    if (actual.shadowLength_x != defaults.shadowLength_x)
    {
        TS_PRINTF_DEBUG(( "                                                Shadow Width: %5ld\n", (signed long)TsFixed_round(actual.shadowLength_x)));
    }

    if (actual.shadowLength_y != defaults.shadowLength_y)
    {
        TS_PRINTF_DEBUG(( "                                                Shadow Height: %5ld\n", (signed long)TsFixed_round(actual.shadowLength_y)));
    }

    /*defaults.useDefaultCSM value is 0. So, print actual.useDefaultCSM when its value is 1 */
    if (actual.useDefaultCSM)
    {
        TS_PRINTF_DEBUG(( "                                                Edge UseDefaultCSM: 1\n"));
    }

    if (actual.insideCutoff != defaults.insideCutoff)
    {
        d = FIXED_TO_DOUBLE(actual.insideCutoff);
        TS_PRINTF_DEBUG((                                                 "Edge Inside Cutoff: %2.3f\n", d));
    }

    if (actual.outsideCutoff != defaults.outsideCutoff)
    {
        d = FIXED_TO_DOUBLE(actual.outsideCutoff);
        TS_PRINTF_DEBUG(( "                                                Edge Outside Cutoff: %2.3f\n", d));
    }

    if (actual.gamma != defaults.gamma)
    {
        d = FIXED_TO_DOUBLE(actual.gamma);
        TS_PRINTF_DEBUG(( "                                                Edge Gamma: %2.3f\n", d));
    }

    if (actual.sharpnessOffset != defaults.sharpnessOffset)
    {
        d = FIXED_TO_DOUBLE(actual.sharpnessOffset);
        TS_PRINTF_DEBUG(( "                                                Edge Sharpness Offset: %2.3f\n", d));
    }

    if (actual.sharpnessSlope != defaults.sharpnessSlope)
    {
        d = FIXED_TO_DOUBLE(actual.sharpnessSlope);
        TS_PRINTF_DEBUG(( "                                                Edge Sharpness Slope: %2.3f\n", d));
    }

    if (actual.thicknessOffset != defaults.thicknessOffset)
    {
        d = FIXED_TO_DOUBLE(actual.thicknessOffset);
        TS_PRINTF_DEBUG(( "                                                Edge Thickness Offset: %2.3f\n", d));
    }

    if (actual.thicknessSlope != defaults.thicknessSlope)
    {
        d = FIXED_TO_DOUBLE(actual.thicknessSlope);
        TS_PRINTF_DEBUG(( "                                                Edge Thickness Slope: %2.3f\n", d));
    }

    if (actual.bold_pct != defaults.bold_pct)
    {
        d = (FIXED_TO_DOUBLE(actual.bold_pct) * 100);
        TS_PRINTF_DEBUG(( "                                                Bold Fraction: %2.3f\n", d));
    }

    if (actual.stroke_pct != defaults.stroke_pct)
    {
        d = (FIXED_TO_DOUBLE(actual.stroke_pct) * 100);
        TS_PRINTF_DEBUG(( "                                                Stroke Fraction: %2.3f\n", d));
    }

    if (actual.emphasis != defaults.emphasis /* i.e. TS_EMPHASIS_NORMAL == 0*/)
    {
        TS_PRINTF_DEBUG(( "                                                Emphasis: \t"));
        if (TS_GET_FLAG(actual.emphasis, TS_EMPHASIS_BOLD))
        {
            TS_PRINTF_DEBUG(("Bold\t"));
        }
        if (TS_GET_FLAG(actual.emphasis, TS_EMPHASIS_ITALIC))
        {
            TS_PRINTF_DEBUG(("Italic\t"));
        }
        if (TS_GET_FLAG(actual.emphasis, TS_EMPHASIS_UNDERLINE))
        {
            TS_PRINTF_DEBUG(("Underline\t"));
        }
        if (TS_GET_FLAG(actual.emphasis, TS_EMPHASIS_OVERLINE))
        {
            TS_PRINTF_DEBUG(("Overline\t"));
        }
        if (TS_GET_FLAG(actual.emphasis, TS_EMPHASIS_STRIKEOUT))
        {
            TS_PRINTF_DEBUG(("Strikeout\t"));
        }
        TS_PRINTF_DEBUG(("\n"));
    }

    if (actual.baseline != defaults.baseline)
    {
        TS_PRINTF_DEBUG(( "                                                Baseline: \t"));
        if (actual.baseline == TS_BASELINE_NORMAL)
        {
            TS_PRINTF_DEBUG(("Normal"));
        }
        else if (actual.baseline == TS_BASELINE_SUPERSCRIPT)
        {
            TS_PRINTF_DEBUG(("Superscript"));
        }
        else
        {
            TS_PRINTF_DEBUG(("Subscript"));
        }
        TS_PRINTF_DEBUG(("\n"));
    }

    if (actual.edge != defaults.edge)
    {
        TS_PRINTF_DEBUG(( "                                                Edge: \t"));
        if (actual.edge == TS_EDGE_NORMAL)
        {
            TS_PRINTF_DEBUG(("Normal"));
        }
        else if (actual.edge == TS_EDGE_EMBOSSED)
        {
            TS_PRINTF_DEBUG(("Embossed"));
        }
        else if (actual.edge == TS_EDGE_ENGRAVED)
        {
            TS_PRINTF_DEBUG(("Engraved"));
        }
        else if (actual.edge == TS_EDGE_OUTLINED)
        {
            TS_PRINTF_DEBUG(("Outlined"));
        }
        else if (actual.edge == TS_EDGE_DROP_SHADOW)
        {
            TS_PRINTF_DEBUG(("DropShadow"));
        }
        else if (actual.edge == TS_EDGE_RAISED)
        {
            TS_PRINTF_DEBUG(("Raised"));
        }
        else if (actual.edge == TS_EDGE_DEPRESSED)
        {
            TS_PRINTF_DEBUG(("Depressed"));
        }
        else if (actual.edge == TS_EDGE_UNIFORM)
        {
            TS_PRINTF_DEBUG(("Uniform"));
        }
        else if (actual.edge == TS_EDGE_UNFILLED)
        {
            TS_PRINTF_DEBUG(("Unfilled"));
        }
        else if (actual.edge == TS_EDGE_GLOW)
        {
            TS_PRINTF_DEBUG(("Glow"));
        }
        TS_PRINTF_DEBUG(("\n"));
    }

    if (actual.render != TS_RENDER_GRAYSCALE)
    {
        TS_PRINTF_DEBUG(( "                                                Render: \tDefault\t"));
        if (TS_GET_FLAG(actual.render, TS_RENDER_BINARY))
        {
            TS_PRINTF_DEBUG(("Bitmap\t"));
        }
        if (TS_GET_FLAG(actual.render, TS_RENDER_GRAYSCALE2))
        {
            TS_PRINTF_DEBUG(("2-bitGrayscale\t"));
        }
        if (TS_GET_FLAG(actual.render, TS_RENDER_GRAYSCALE4))
        {
            TS_PRINTF_DEBUG(("4-bitGrayscale\t"));
        }
        if (TS_GET_FLAG(actual.render, TS_RENDER_GRAYSCALE8))
        {
            TS_PRINTF_DEBUG(("8-bitGrayscale\t"));
        }
        if (TS_GET_FLAG(actual.render, TS_RENDER_EDGE_TECH))
        {
            TS_PRINTF_DEBUG(("Edge\t"));
        }
        if (TS_GET_FLAG(actual.render, TS_RENDER_RASTER_ICON))
        {
            TS_PRINTF_DEBUG(("VectorIcon\t"));
        }
        if (TS_GET_FLAG(actual.render, TS_RENDER_VECTOR_ICON))
        {
            TS_PRINTF_DEBUG(("RasterIcon\t"));
        }
        TS_PRINTF_DEBUG(("\n"));
    }

    if (actual.renderFlags != defaults.renderFlags)
    {
        TS_PRINTF_DEBUG(( "                                                RenderFlags: \t"));
        if (TS_GET_FLAG(actual.renderFlags, TS_REGULAR_BOLD))
        {
            TS_PRINTF_DEBUG(("Regular Bold\t"));
        }
        if (TS_GET_FLAG(actual.renderFlags, TS_FRACTIONAL_BOLD))
        {
            TS_PRINTF_DEBUG(("Fractional Bold\t"));
        }
        if (TS_GET_FLAG(actual.renderFlags, TS_ADD_WEIGHT_BOLD))
        {
            TS_PRINTF_DEBUG(("Add Weight Bold\t"));
        }
        if (TS_GET_FLAG(actual.renderFlags, TS_CHECK_CONTOUR_WINDING))
        {
            TS_PRINTF_DEBUG(("Check Countour Winding\t"));
        }
        if (TS_GET_FLAG(actual.renderFlags, TS_DROPOUTS))
        {
            TS_PRINTF_DEBUG(("Dropouts\t"));
        }
        if (TS_GET_FLAG(actual.renderFlags, TS_DISABLE_HINTS))
        {
            TS_PRINTF_DEBUG(("Disable Hints\t"));
        }
        if (TS_GET_FLAG(actual.renderFlags, TS_DISABLE_AUTOHINT))
        {
            TS_PRINTF_DEBUG(("Disable Auto Hint\t"));
        }
        if (TS_GET_FLAG(actual.renderFlags, TS_FORCE_AUTOHINT))
        {
            TS_PRINTF_DEBUG(("Force Auto Hint\t"));
        }
        if (TS_GET_FLAG(actual.renderFlags, TS_SOFTENED))
        {
            TS_PRINTF_DEBUG(("Softened\t"));
        }
        if (TS_GET_FLAG(actual.renderFlags, TS_ENABLE_FIAB))
        {
            TS_PRINTF_DEBUG(("Enable FIAB\t"));
        }
        TS_PRINTF_DEBUG(("\n"));
    }
}

static void
processSubstitutions(TsCharSubstitution cs)
{
    if ((cs.imageID != 0) || (cs.outputChar != 0))
    {
        TS_PRINTF_DEBUG(("        Image ID: %lu\n                                                Output Characters: 0x%04lx\n", (unsigned long)cs.imageID, (unsigned long)cs.outputChar));
    }
}

static void
processLineSpacing(TsLineSpacing lsp)
{
    if (lsp == TS_SINGLE_LINE)
    {
        TS_PRINTF_DEBUG(("        Single"));
    }
    else if (lsp == TS_150_LINE)
    {
        TS_PRINTF_DEBUG(("        SingleAndHalf"));
    }
    else if (lsp == TS_DOUBLE_LINE)
    {
        TS_PRINTF_DEBUG(("        Double"));
    }
    else if (lsp == TS_MULTIPLE_LINE)
    {
        TS_PRINTF_DEBUG(("        Multiple"));
    }
    else if (lsp == TS_EXACT_LINE_SPACING)
    {
        TS_PRINTF_DEBUG(("        Amount"));
    }
}

static void
processLineStyle(TsLineStyle ls)
{
    if (ls == TS_LINE_NONE)
    {
        TS_PRINTF_DEBUG(("        Off"));
    }
    else if (ls == TS_LINE_SINGLE_SOLID)
    {
        TS_PRINTF_DEBUG(("        Single"));
    }
    else
    {
        TS_PRINTF_DEBUG(("        Double"));
    }
}

static void
processBoolValues(TsBool boolVal)
{
    if (boolVal)
    {
        TS_PRINTF_DEBUG(("        On"));
    }
    else
    {
        TS_PRINTF_DEBUG(("        Off"));
    }
}

static void
processTextDirection(TsInt8 value)
{
    if (value == TS_NEUTRAL_DIRECTION)
    {
        TS_PRINTF_DEBUG(("        Neutral"));
    }
    else if (value == TS_LTR_DIRECTION)
    {
        TS_PRINTF_DEBUG(("        LeftToRight"));
    }
    else
    {
        TS_PRINTF_DEBUG(("        RightToLeft"));
    }
}

static void
colorToValue(TsColor value)
{
    switch(value)
    {
        case TS_COLOR_BLACK:
            TS_PRINTF_DEBUG(("        Black"));
            break;
        case TS_COLOR_WHITE:
            TS_PRINTF_DEBUG(("        White"));
            break;
        case TS_COLOR_DARK_GRAY:
            TS_PRINTF_DEBUG(("        Dark Gray"));
            break;
        case TS_COLOR_RED:
            TS_PRINTF_DEBUG(("        Red"));
            break;
        case TS_COLOR_GREEN:
            TS_PRINTF_DEBUG(("        Green"));
            break;
        case TS_COLOR_BLUE:
            TS_PRINTF_DEBUG(("        Blue"));
            break;
        case TS_COLOR_CYAN:
            TS_PRINTF_DEBUG(("        Cyan"));
            break;
        case TS_COLOR_MAGENTA:
            TS_PRINTF_DEBUG(("        Magenta"));
            break;
        case TS_COLOR_YELLOW:
            TS_PRINTF_DEBUG(("        Yellow"));
            break;
        case TS_COLOR_TRANSPARENT:
            TS_PRINTF_DEBUG(("        Transparent"));
            break;
        default:
            TS_PRINTF_DEBUG(("        0x%08lx", (unsigned long)value));
            break;
    }
}

static void
processAttributeRangeValue(TsTag attribTag, TS_CONST void *value)
{
    TsFontStyle *fs;
    TsChar language[5];
    TsAlignType at;
    TsTag langTag;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(value);

    switch(attribTag)
    {
        case TS_ATTRIB_FONTSTYLE:
            fs = TsFontStyle_copyHandle((*(TsFontStyle **)value));
            processFontStyle(fs);
            TsFontStyle_releaseHandle(fs);
            break;
        case TS_ATTRIB_TEXT_COLOR:
        case TS_ATTRIB_EDGE_COLOR:
        case TS_ATTRIB_OVERLINE_COLOR:
        case TS_ATTRIB_SHADOW_COLOR:
        case TS_ATTRIB_STRIKEOUT_COLOR:
        case TS_ATTRIB_UNDERLINE_COLOR:
        case TS_ATTRIB_BACKGROUND_COLOR:
            colorToValue(*((TsColor *)value));
            break;
        case TS_ATTRIB_ALIGNMENT:
            at = *((TsInt8 *)value);
            if (at == TS_ALIGN_LEFT)
            {
                TS_PRINTF_DEBUG(("        Left"));
            }
            else if (at == TS_ALIGN_CENTER)
            {
                TS_PRINTF_DEBUG(("        Center"));
            }
            else if (at == TS_ALIGN_RIGHT)
            {
                TS_PRINTF_DEBUG(("        Right"));
            }
            else if (at == TS_ALIGN_DYNAMIC)
            {
                TS_PRINTF_DEBUG(("        Dynamic"));
            }
            else if (at == TS_ALIGN_OPPOSITE)
            {
                TS_PRINTF_DEBUG(("        Opposite"));
            }
            break;
        case TS_ATTRIB_BIDI_OVERRIDE:
        case TS_ATTRIB_TEXT_DIRECTION:
            processTextDirection(*((TsInt8 *)value));
            break;
        case TS_ATTRIB_CHAR_SPACING:
        case TS_ATTRIB_INDENT:
        case TS_ATTRIB_LINE_SPACING_AMOUNT:
        case TS_ATTRIB_LEFT_INDENT:
        case TS_ATTRIB_RIGHT_INDENT:
        case TS_ATTRIB_SPACE_AFTER:
        case TS_ATTRIB_SPACE_BEFORE:
        case TS_ATTRIB_WORD_SPACING:
        case TS_ATTRIB_LINE_PADDING_AFTER:
        case TS_ATTRIB_LINE_PADDING_BEFORE:
        case TS_ATTRIB_EXPLICIT_BASELINE:
            TS_PRINTF_DEBUG(("        %5ld", (signed long)TsFixed_round(*((TsFixed *)value))));
            break;
        case TS_ATTRIB_LANGUAGE:
            langTag = *((TsTag *)value);
            if (langTag == 0)
            {
                TS_PRINTF_DEBUG(("        DEF"));
            }
            else
            {
                TS_PRINTF_DEBUG(("        %s", TsTag_toString(langTag, language)));
            }
            break;
        case TS_ATTRIB_LINE_SPACING:
            processLineSpacing(*((TsInt8 *)value));
            break;
        case TS_ATTRIB_OVERLINE:
        case TS_ATTRIB_STRIKEOUT:
        case TS_ATTRIB_UNDERLINE:
            processLineStyle(*((TsInt8 *)value));
            break;
        case TS_ATTRIB_JUSTIFICATION:
        case TS_ATTRIB_SUPPRESS_SUBSTITUTION:
            processBoolValues(*((TsBool *)value));
            break;
        case TS_ATTRIB_CHAR_SUBSTITUTION:
            processSubstitutions(*((TsCharSubstitution *)value));
            break;
        /* Handling is done by special case */ 
        case TS_ATTRIB_INTERNAL_FONTSTYLE:
            break;
        default: TS_PRINTF_DEBUG(("<invalid attribute>"));
    }
}

static TsChar *
attributeNameToString(TsTag attribTag)
{
    switch(attribTag)
    {
        case TS_ATTRIB_FONTSTYLE: return "Font Style";
        case TS_ATTRIB_TEXT_COLOR: return "Text Color";
        case TS_ATTRIB_EDGE_COLOR: return "Edge Color";
        case TS_ATTRIB_ALIGNMENT: return "Alignment";
        case TS_ATTRIB_BIDI_OVERRIDE: return "Bidi Override";
        case TS_ATTRIB_CHAR_SPACING: return "Char Spacing";
        case TS_ATTRIB_INDENT: return "Indent";
        case TS_ATTRIB_LANGUAGE: return "Language";
        case TS_ATTRIB_LINE_SPACING: return "Line Spacing";
        case TS_ATTRIB_LINE_SPACING_AMOUNT: return "Line Spacing Amount";
        case TS_ATTRIB_LEFT_INDENT: return "Left Indent";
        case TS_ATTRIB_RIGHT_INDENT: return "Right Indent";
        case TS_ATTRIB_OVERLINE: return "Overline";
        case TS_ATTRIB_OVERLINE_COLOR: return "Overline Color";
        case TS_ATTRIB_SHADOW_COLOR: return "Shadow Color";
        case TS_ATTRIB_SPACE_AFTER: return "Space After";
        case TS_ATTRIB_SPACE_BEFORE: return "Space Before";
        case TS_ATTRIB_STRIKEOUT: return "Strikeout";
        case TS_ATTRIB_STRIKEOUT_COLOR: return "Strikeout Color";
        case TS_ATTRIB_TEXT_DIRECTION: return "Text Direction";
        case TS_ATTRIB_UNDERLINE: return "Underline";
        case TS_ATTRIB_UNDERLINE_COLOR: return "Underline Color";
        case TS_ATTRIB_WORD_SPACING: return "Word Spacing";
        case TS_ATTRIB_JUSTIFICATION: return "Justification";
        case TS_ATTRIB_LINE_PADDING_AFTER: return "Line Padding After";
        case TS_ATTRIB_LINE_PADDING_BEFORE: return "Line Padding Before";
        case TS_ATTRIB_BACKGROUND_COLOR: return "Background Color";
        case TS_ATTRIB_CHAR_SUBSTITUTION: return "Character Substitution";
        case TS_ATTRIB_EXPLICIT_BASELINE: return "Baseline";
        case TS_ATTRIB_SUPPRESS_SUBSTITUTION: return "Suppress Substitution";
        case TS_ATTRIB_INTERNAL_FONTSTYLE: return "Internal Font Style";
        default: return "<invalid>";
    }
}

static void
processTsAttribMap(TS_CONST TsAttribMap *a)
{
    TsInt32 numRanges;
    TsInt32 i;
    TsAttribRange *range;
    void *value;

    TS_ASSERT_AND_RETURN_VOID_IF_NULL(a);

    TS_PRINTF_DEBUG(("\n%s:\n\n", attributeNameToString(a->tag)));

    numRanges = TsDynamicArray_length(&a->range_s);
    for (i =0 ; i < numRanges; i++)
    {
        range = (TsAttribRange *)TsDynamicArray_element(&a->range_s, i);
        if (range != NULL)
        {
            TS_PRINTF_DEBUG(("%5ld\t", (signed long)i));
            if(range->startIndex == TS_START_OF_TEXT)
            {
                TS_PRINTF_DEBUG(("            SOT\t"));
            }
            else
            {
                TS_PRINTF_DEBUG(("%15ld\t", (signed long)range->startIndex));
            }
            if(range->endIndex == TS_END_OF_TEXT)
            {
                TS_PRINTF_DEBUG(("            EOT\t"));
            }
            else
            {
                TS_PRINTF_DEBUG(("%15ld\t", (signed long)range->endIndex));
            }
            value = &range->value;
            processAttributeRangeValue(a->tag, value);
            TS_PRINTF_DEBUG(("\n"));
        }
    }
}

static void
debugInternalFontStyle(TS_CONST TsRichText *t)
{
    TsFontStyle *fs;
    TsInt32 i, j, startIndex, endIndex;

    TS_PRINTF_DEBUG(("\n%s:\n\n", attributeNameToString(TS_ATTRIB_INTERNAL_FONTSTYLE)));

    i = 0;
    j = 0;
    while(i <= t->length)
    {
        fs = TsText_getInternalFontStyle(t->text, i, &startIndex, &endIndex);
        if (fs == NULL)
        {
            break;
        }

        TS_PRINTF_DEBUG(("%5ld\t", (signed long)j++));
        if(startIndex == TS_START_OF_TEXT)
        {
            TS_PRINTF_DEBUG(("            SOT\t"));
        }
        else
        {
            TS_PRINTF_DEBUG(("%15ld\t", (signed long)startIndex));
        }
        if(endIndex == TS_END_OF_TEXT)
        {
            TS_PRINTF_DEBUG(("            EOT\t"));
        }
        else
        {
            TS_PRINTF_DEBUG(("%15ld\t", (signed long)endIndex));
        }

        processFontStyle(fs);
        TS_PRINTF_DEBUG(("\n"));
        TsFontStyle_releaseHandle(fs);
        i = endIndex + 1;
    }
}

TsResult
TsRichText_debugDumpAllAttributes(TS_CONST TsRichText *t)
{
    TsInt32 numTags;
    TsAttribMap *a;
    TsInt32 i;
    TsBool checkNumberOfRangesFlag = FALSE;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(t);

    TS_PRINTF_DEBUG(("\n*******************************Text Attributes Information*************************************\n"));

    numTags = TsDynamicArray_length(&t->paraAttMaps);
    for (i = 0 ; i < numTags; i++)
    {
        a = (TsAttribMap *)TsDynamicArray_element(&t->paraAttMaps, i);
        /* Print when any attribute have ranges. */
        if (a!= NULL && TsDynamicArray_length(&a->range_s) > 0)
        {
            /* Also print only one time. */
            if (checkNumberOfRangesFlag == FALSE) 
            {
                TS_PRINTF_DEBUG(("\nParagraph Attributes:\n"));
                TS_PRINTF_DEBUG(("-----------------------------------------------------------------------------------------------\n"));
                TS_PRINTF_DEBUG(("RangeIndex\tStartParaIndex\tEndParaIndex\tValue\n"));
                TS_PRINTF_DEBUG(("-----------------------------------------------------------------------------------------------\n"));
                checkNumberOfRangesFlag = TRUE;
            }
            processTsAttribMap(a);
        }
    }

    if (checkNumberOfRangesFlag)
    {
        TS_PRINTF_DEBUG(("-----------------------------------------------------------------------------------------------\n"));
        checkNumberOfRangesFlag = FALSE;
    }

    numTags = TsDynamicArray_length(&t->charAttMaps);
    for (i = 0 ; i < numTags; i++)
    {
        a = (TsAttribMap *)TsDynamicArray_element(&t->charAttMaps, i);
        /* Print when any attribute have ranges. */
        if (a!= NULL && TsDynamicArray_length(&a->range_s) > 0)
        {
            /* Also print only one time. */
            if (checkNumberOfRangesFlag == FALSE) 
            {
                TS_PRINTF_DEBUG(("\nCharacter Attributes:\n"));
                TS_PRINTF_DEBUG(("-----------------------------------------------------------------------------------------------\n"));
                TS_PRINTF_DEBUG(("RangeIndex\tStartCharIndex\tEndCharIndex\tValue\n"));
                TS_PRINTF_DEBUG(("-----------------------------------------------------------------------------------------------\n"));
                checkNumberOfRangesFlag = TRUE;
            }

            /* No need to process for internal font styles beacuse it handled by special case.*/
            if(a->tag != TS_ATTRIB_INTERNAL_FONTSTYLE)
            {
                processTsAttribMap(a);
            }
        }
    }

    /*  Special case to handle Internal font styles.*/
    debugInternalFontStyle(t);

    if (checkNumberOfRangesFlag)
    {
        TS_PRINTF_DEBUG(("-----------------------------------------------------------------------------------------------\n"));
    }

    return(TS_OK);
}
#endif

static void
updateCFEFontStyleFlag(TsText *tx)
{
    TsRichText *t;
    TsInt32 j;
    TsInt32 numRanges;
    TsAttribMap *map;
    TsAttribMap m;
    TsAttribRange *range;
    TsFontStyle *fs;

    TS_ASSERT(tx != NULL);
    if(tx == NULL)
        return;

    t = (TsRichText *)(tx->data);

    m.tag = TS_ATTRIB_FONTSTYLE;

    map = TsDynamicArray_find(&t->charAttMaps, &m);
    if (map != NULL)
    {
        numRanges = TsDynamicArray_length(&map->range_s);
        for (j=0; j<numRanges; j++)
        {
            range = (TsAttribRange *)TsDynamicArray_element(&map->range_s, j);
            if(range == NULL)
                return;
            fs = range->value.fontStyle;
            if(TsFontStyle_isCFRfontStyle(fs))
            {
                TS_SET_FLAG(tx->properties, TS_TEXT_HAS_CFR_FONTSTYLE);
                return;
            }
        }
    }

    TS_CLEAR_FLAG(tx->properties, TS_TEXT_HAS_CFR_FONTSTYLE);
}

static TsResult
TsRichText_setAttrib(void *data, TsTag tag, TsSize size, TsObject *obj, TS_CONST void *value,
                 TsInt32 startIndex, TsInt32 endIndex, TsBool isParaAttrib)
{
    TsAttribMap *a;
    TsAttribMap m;
    TsInt32 i;
    TsInt32 firstPara, lastPara;
    TsEvent event;
    TsTextMessageData md;
    TsRichText *t;
    TsResult setEntryResult;

    t = (TsRichText *)data;

    if (startIndex > endIndex)
        return(TS_ERR);

    t->attribFlags |= (1U << tag);

    /* just set the tag */
    m.tag = tag;

    if(isParaAttrib == FALSE)
    {
        /* Is there an attribute map with this tag already in list */
        a = TsDynamicArray_find(&t->charAttMaps, &m);

        /* If this attribute has never been set and the value is default then no need to set it */
        if (a == NULL && value == NULL)
        {
            return(TS_OK);
        }

        /* If not then make the attribute map and insert it in list */
        if (a == NULL)
        {
            TsAttribMap_init(&m, t->memMgr, tag, size, obj);
            TS_SET_MEMSTR(t->memMgr, "TsRichText_setAttrib (growing charAttMaps array)");
            i = TsDynamicArray_insert(&t->charAttMaps, &m);
            TS_CLEAR_MEMSTR(t->memMgr);
            if (i<0)
                return(TS_ERR);
            a = TsDynamicArray_element(&t->charAttMaps, i);
            if (a == NULL)
                return(TS_ERR);
        }

        /* character substitution should not have its indices extended */
        if(tag != TS_ATTRIB_CHAR_SUBSTITUTION)
        {
            /* extend the start index to start-of-text if it's on or before the first text character */
            if (startIndex <= 0)
                startIndex = TS_START_OF_TEXT;

            /* extend the end index to end-of-text if it's on or above the last text character */
            if (endIndex >= t->length-1)
                endIndex = TS_END_OF_TEXT;
        }

        /* Now set the attribute range */
        setEntryResult = TsAttribMap_setEntry(a, value, startIndex, endIndex);
    }else
    {
        /* Is there an attribute map with this tag already in list */
        a = TsDynamicArray_find(&t->paraAttMaps, &m);

        /* If this attribute has never been set and the value is default then no need to set it */
        if (a == NULL && value == NULL)
        {
            return(TS_OK);
        }

        /* If not then make the attribute map and insert it in list */
        if (a == NULL)
        {
            TsAttribMap_init(&m, t->memMgr, tag, size, obj);
            TS_SET_MEMSTR(t->memMgr, "TsRichText_setAttrib (growing paraAttMaps array)");
            i = TsDynamicArray_insert(&t->paraAttMaps, &m);
            TS_CLEAR_MEMSTR(t->memMgr);
            if (i<0)
                return(TS_ERR);
            a = TsDynamicArray_element(&t->paraAttMaps, i);
            if (a == NULL)
                return(TS_ERR);
        }
        firstPara = TsRichText_getParagraph(t, startIndex);
        if (firstPara <= 0)
            firstPara = TS_START_OF_TEXT;
        
        if (endIndex == TS_END_OF_TEXT)
        {
            lastPara = TS_END_OF_TEXT;
        }
        else
        {
            lastPara = TsRichText_getParagraph(t,  endIndex);

            /* check if the last affected paragraph is the last paragraph of the document */ 
            if(lastPara >= TsDynamicArray_length(&t->paragraphs) - 1)
            {
                lastPara = TS_END_OF_TEXT;
            }
        }
        /* Now set the attribute range */
        setEntryResult = TsAttribMap_setEntry(a, value, firstPara, lastPara);
    }

    /* If the attribute value and range are already set then no need to send a message */
    if (setEntryResult == TS_ATTRIB_DUPLICATE_ENTRY)
        return(TS_OK);

    /* check for any other issues */
    TS_CHECK_RESULT(setEntryResult);

    if(tag == TS_ATTRIB_FONTSTYLE)
    {
        updateCFEFontStyleFlag(t->text);
    }

    event = determineEvent(tag);

    if(event != TS_EVENT_NO_EVENT)
    {
        if (startIndex < 0)
            startIndex = 0;
        if (endIndex >= t->length)
            endIndex = t->length-1;
        if (endIndex < 0)
            endIndex = 0;

        md.index = startIndex;
        md.length = endIndex - startIndex + 1;

        TsText_sendMessage(t->text, event, &md);
    }

#ifndef TS_NDEBUG
    if(TS_GET_FLAG(t->optionFlags, TS_TEXT_DEBUG_DUMP_ALL_ATTRIBUTES))
    {
        TsRichText_debugDumpAllAttributes(t);
    }
#endif

    return(TS_OK);
}


static void *
TsRichText_getAttrib(void *data,  TsTag attribTag, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex, TsBool isParaAttrib)
{
    TsRichText *t;

    t = (TsRichText *)data;

    if (!((t->attribFlags & (1U << attribTag)) == 0))
    {
        TsAttribMap *a;
        TsAttribMap m;

        /* just set the tag */
        m.tag = attribTag;

        if(isParaAttrib == FALSE)
        {
            /* Is there an attribute map with this tag in list? */
            a = TsDynamicArray_find(&t->charAttMaps, &m);

            if (a != NULL)
                return(TsAttribMap_getEntry(a, index, startIndex, endIndex));
        }
        else
        {
            /* Is there an attribute map with this tag in list? */
            a = TsDynamicArray_find(&t->paraAttMaps, &m);

            if (a != NULL)
            {
                TsInt32 currPara, firstPara, lastPara;
                void *value;

                currPara = TsRichText_getParagraph(t, index);
                value = TsAttribMap_getEntry(a, currPara, &firstPara, &lastPara);

                if (firstPara == TS_START_OF_TEXT)
                    firstPara = 0;
                if (lastPara == TS_END_OF_TEXT)
                    lastPara = TsRichText_getParagraph(t, lastPara);

                if (t->length == 0)
                {
                    /* if we have no text, we have no paragraphs, so don't call TsRichText_getParagraphRange() */
                    if (startIndex != NULL)
                        *startIndex = TS_START_OF_TEXT;
                    if (endIndex != NULL)
                        *endIndex = TS_END_OF_TEXT;
                    return(value);
                }
                else if ((TsRichText_getParagraphRange(t, firstPara, startIndex, NULL) != TS_OK) ||
                         (TsRichText_getParagraphRange(t, lastPara, NULL, endIndex) != TS_OK))
                {
                    TS_PRINTF_DEBUG(("TsRichText_getParagraphRange returned an error\n"));
                }
                else
                    return(value);
            }
        }
    }

    if (startIndex != NULL)
        *startIndex = TS_START_OF_TEXT;
    if (endIndex != NULL)
        *endIndex = TS_END_OF_TEXT;

    return(NULL);
}


static void
TsRichText_delete(void *data)
{
    TsRichText *t;
    TsMemMgr *memMgr;

    t = (TsRichText*)data;
    memMgr = t->memMgr;

    TS_SET_MEMSTR(memMgr, "TsRichText_delete (string_s)");
    TsDynamicArray_done(&t->string_s);
    TS_SET_MEMSTR(memMgr, "TsRichText_delete (charAttMaps)");
    TsDynamicArray_done(&t->charAttMaps);
    TS_SET_MEMSTR(memMgr, "TsRichText_delete (paraAttMaps)");
    TsDynamicArray_done(&t->paraAttMaps);
    TS_SET_MEMSTR(memMgr, "TsRichText_delete (paragraphs)");
    TsDynamicArray_done(&t->paragraphs);

    TS_SET_MEMSTR(memMgr, "TsRichText_delete");
    TsMemMgr_free(memMgr, t);
    TS_CLEAR_MEMSTR(memMgr);
    TsMemMgr_releaseHandle(memMgr);
}


static TsInt32
TsRichText_length(void *data)
{
    TsRichText *t;
    t = (TsRichText*)data;

    return(t->length);
}


static TsUInt32
TsRichText_getChar(void *data, TsInt32 index)
{
    TsInt32 i;
    TsInt32 nStrings;
    TsString *s;
    TsRichText *t;

    t = (TsRichText *)data;

    nStrings = TsDynamicArray_length(&t->string_s);
    if (nStrings == 1)
    {
        s = TsDynamicArray_element(&t->string_s, 0);
        if (s != NULL)
        {
            return(TsString_getChar(s, index));
        }
    }
    else
    {
        TsInt32 top;
        TsInt32 len;
        top = 0;

        for (i=0; i < nStrings; i++)
        {
            s = TsDynamicArray_element(&t->string_s, i);
            if (s != NULL)
            {
                len = TsString_length(s);
                top += len;
                if (index < top)
                {
                    return(TsString_getChar(s, (index - top + len) ));
                }
            }
        }
    }

    return(0xFFFF); /* Indicates an invalid character */
}


TsResult
TsRichText_getString(void *data, void **buf, TsInt32 *nUnits, TsEncoding *encoding, TsInt32 *length, TsUInt32 *properties)
{
    TsString *string;
    TsRichText *t;

    t = (TsRichText *)data;

    /* Only support this function if number of strings is exactly 1 */
    if (TsDynamicArray_length(&t->string_s) != 1)
        return(TS_ERR_FUNCTION_NOT_SUPPORTED);

    string = (TsString *)TsDynamicArray_element(&t->string_s, 0);
    if (NULL == string)
        return(TS_ERR_DATA_HAS_NULL_PTR);

    return(TsString_getData(string, buf, nUnits, encoding, length, properties));
}


static TsUInt32
TsRichText_getProperties(void *data)
{
    TsRichText *t;
    t = (TsRichText*)data;

    return(t->properties);
}


#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
static void
initRichTextFuncs(TsTextFuncs *tf)
{
    tf->deleteIt = TsRichText_delete;
    tf->getChar = TsRichText_getChar;
    tf->getString = TsRichText_getString;
    tf->getLength = TsRichText_length;
    tf->getAttrib =  TsRichText_getAttrib;
    tf->setAttrib = TsRichText_setAttrib;
    tf->getProperties = TsRichText_getProperties;
    tf->getParagraphCount = TsRichText_getParagraphCount;
    tf->getParagraphRange = TsRichText_getParagraphRange;
    tf->getParagraph = TsRichText_getParagraph;
}
#else
TS_CONST TsTextFuncs richTextFuncs =
{
    TsRichText_delete,
    TsRichText_getChar,
    TsRichText_getString,
    TsRichText_length,
    TsRichText_getAttrib,
    TsRichText_setAttrib,
    TsRichText_getProperties,
    TsRichText_getParagraphCount,
    TsRichText_getParagraphRange,
    TsRichText_getParagraph
};
#endif /* TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES  */



static TsText*
cleanupRichTextUponError(TsRichText *t)
{
    TsRichText_delete(t);
    return (NULL);
}



/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */



TsResult
TsRichText_insertText(TS_CONST TsText *tx, void *run, TsInt32 nUnits, TsEncoding encoding, TsInt32 insertIndex)
{
    TsInt32 nChars;
    TsString newString;
    TsString *string;
    TsTextMessageData md;
    TsRichText *t;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(tx);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(run);

    t = (TsRichText*)tx->data;

    if (t->mode == TS_RICH_TEXT_NEW_MODE)
        t->mode = TS_RICH_TEXT_COPY_MODE;
    else if (t->mode != TS_RICH_TEXT_COPY_MODE)
        return(TS_ERR_INVALID_MODE);

    if (insertIndex < 0)
    {
        if (insertIndex == TS_START_OF_TEXT)
            insertIndex = 0;
        else
            return(TS_ERR_ARGUMENT_OUT_OF_RANGE);
    }
    else if (insertIndex > t->length)
    {
        if (insertIndex == TS_END_OF_TEXT)
            insertIndex = t->length;
        else
            return(TS_ERR_ARGUMENT_OUT_OF_RANGE);
    }

    TsString_initByRef(&newString, run, nUnits, encoding);

    if (TsDynamicArray_length(&t->string_s) <= 0)
    {
        TsResult result;
        TsString firstString;
        result = TsString_initByCopy(&firstString, t->memMgr, NULL, 0, TS_UTF16);
        TS_CHECK_RESULT(result);
        TS_SET_MEMSTR(t->memMgr, "TsRichText_insertText (growing string array)");
        if (-1 == TsDynamicArray_append(&t->string_s, &firstString))
            return(TS_ERR_MALLOC_FAIL);
    }

    string = TsDynamicArray_element(&t->string_s, 0);
    if (string == NULL)
        return(TS_ERR);
    nChars = TsString_insertString(string, &newString, insertIndex);
    t->length += nChars;
    updateProperties(t, string);
    updateAttribMapsAfterInsert(t, insertIndex, nChars);

    md.index = insertIndex;
    md.length = nChars;

    TsText_sendMessage(t->text, TS_EVENT_TEXT_INSERTION, &md);

#ifndef TS_NDEBUG
    if(TS_GET_FLAG(t->optionFlags, TS_TEXT_DEBUG_DUMP_ALL_ATTRIBUTES))
    {
        TsRichText_debugDumpAllAttributes(t);
    }
#endif

    return(TS_OK);
}


TsResult
TsRichText_removeText(TsText *tx, TsInt32 startIndex, TsInt32 endIndex)
{
    TsInt32 nChars;
    TsString *string;
    TsTextMessageData md;
    TsRichText *t;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(tx);


    t = (TsRichText*)tx->data;

    if (t->mode == TS_RICH_TEXT_NEW_MODE)
        t->mode = TS_RICH_TEXT_COPY_MODE;
    else if (t->mode != TS_RICH_TEXT_COPY_MODE)
        return(TS_ERR_INVALID_MODE);

    if (startIndex < 0)
    {
        if (startIndex == TS_START_OF_TEXT)
            startIndex = 0;
        else
            return(TS_ERR_ARGUMENT_OUT_OF_RANGE);
    }

    if (endIndex < startIndex)
        return(TS_ERR_ARGUMENT_OUT_OF_RANGE);

    if (0 == TsRichText_length(t))
        return (TS_OK);

    string = (TsString *)TsDynamicArray_element(&t->string_s, 0);
    if (NULL == string)
        return (TS_ERR_DATA_HAS_NULL_PTR);

    nChars = TsString_removeChars(string, startIndex, endIndex);
    t->length -= nChars;

    updateProperties(t, string);
    updateAttribMapsAfterRemoval(t, startIndex, nChars);

    updateCFEFontStyleFlag(tx);

    md.index = startIndex;
    md.length = nChars;
    TsText_sendMessage(t->text, TS_EVENT_TEXT_REMOVAL, &md);

#ifndef TS_NDEBUG
    if(TS_GET_FLAG(t->optionFlags, TS_TEXT_DEBUG_DUMP_ALL_ATTRIBUTES))
    {
        TsRichText_debugDumpAllAttributes(t);
    }
#endif

    return(TS_OK);
}


TsResult
TsRichText_insertRun(TS_CONST TsText *tx, void *run, TsInt32 nUnits, TsEncoding encoding, TS_CONST void *insertHere)
{
    TsString s;
    TsInt32 stringIndex;
    TsInt32 insertIndex;
    TsInt32 nChars;
    TsTextMessageData md;
    TsRichText *t;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(tx)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(run);

    t = (TsRichText*)tx->data;

    if (t->mode == TS_RICH_TEXT_NEW_MODE)
        t->mode = TS_RICH_TEXT_REFERENCE_MODE;
    else if (t->mode != TS_RICH_TEXT_REFERENCE_MODE)
        return(TS_ERR_INVALID_MODE);

    stringIndex = 0;
    insertIndex = 0;

    TsString_initByRef(&s, run, nUnits, encoding);

    if (insertHere == NULL)
    {
        stringIndex = TsDynamicArray_append(&t->string_s, &s);
        if (stringIndex == -1)
        {
            return(TS_ERR);
        }
        insertIndex = t->length;
    }
    else
    {
        findRun(&t->string_s, insertHere, &insertIndex, &stringIndex);
        stringIndex = TsDynamicArray_insertBefore(&t->string_s, &s, stringIndex);
        if (-1 == stringIndex)
            return(TS_ERR);
    }

    nChars = TsString_length(&s);
    t->length += nChars;
    updateProperties(t, &s);
    updateAttribMapsAfterInsert(t, insertIndex, nChars);

    md.index = insertIndex;
    md.length = nChars;
    TsText_sendMessage(t->text, TS_EVENT_TEXT_INSERTION, &md);

    return(TS_OK);
}


TsResult
TsRichText_changeRun(TS_CONST TsText *tx, void *newRun, TsInt32 nUnits,
                     TsEncoding encoding, TS_CONST void *oldRun, TsInt32 hints)
{
    TsString newString;
    TsString *oldString;
    TsResult result;
    TsInt32 length_os;
    TsInt32 length_ns;
    TsInt32 insertIndex;
    TsTextMessageData md;
    TsRichText *t;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(tx)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(oldRun)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(newRun) /* note: newRun is also checked in TsString_initByRef, but
                                                            the error wouldn't be reported if TS_ASSERT were not
                                                            define and length_ns would end up being an invalid number. */

    t = (TsRichText*)tx->data;

    if (t->mode == TS_RICH_TEXT_NEW_MODE)
        t->mode = TS_RICH_TEXT_REFERENCE_MODE;
    else if (t->mode != TS_RICH_TEXT_REFERENCE_MODE)
        return(TS_ERR_INVALID_MODE);

    result = TS_OK;

    TS_UNUSED_PARAMETER(hints); /* make lint happy */

    TsString_initByRef(&newString, newRun, nUnits, encoding);
    length_ns = TsString_length(&newString);

    insertIndex = 0;

    oldString = findRun(&t->string_s, oldRun, &insertIndex, NULL);

    if (oldString != NULL)
    {
        length_os = TsString_length(oldString);
        *oldString = newString;
        t->length += length_ns - length_os;
    }
    else
    {
        result = TS_ERR;
        return(result);
    }

    if(length_os != 0)
    {
        updateAttribMapsAfterRemoval(t, insertIndex, length_os);

        md.index = insertIndex;
        md.length = length_os;
        TsText_sendMessage(t->text, TS_EVENT_TEXT_REMOVAL, &md);
    }

    if (length_ns != 0)
    {
        updateAttribMapsAfterInsert(t, insertIndex, length_ns);

        md.index = insertIndex;
        md.length = length_ns;
        TsText_sendMessage(t->text, TS_EVENT_TEXT_INSERTION, &md);
    }
    updateProperties(t, &newString);

    TsString_done(&newString);
    return(result);
}


TsResult
TsRichText_removeRun(TS_CONST TsText *tx, TS_CONST void *run)
{
    TsString *string;
    TsInt32 stringIndex;
    TsInt32 charIndex;
    TsInt32 nChars;
    TsTextMessageData md;
    TsRichText *t;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(tx);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(run);

    t = (TsRichText*)tx->data;

    if (t->mode == TS_RICH_TEXT_NEW_MODE)
        t->mode = TS_RICH_TEXT_REFERENCE_MODE;
    else if (t->mode != TS_RICH_TEXT_REFERENCE_MODE)
        return(TS_ERR_INVALID_MODE);

    stringIndex = 0;
    charIndex = 0;

    string = findRun(&t->string_s, run, &charIndex, &stringIndex);

    if (string == NULL)
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);

    nChars = TsString_length(string);
    t->length -= nChars;

    if (FALSE == TsDynamicArray_remove(&t->string_s, stringIndex))
        return(TS_ERR_ARGUMENT_OUT_OF_RANGE);

    updateProperties(t, NULL);
    updateAttribMapsAfterRemoval(t, charIndex, nChars);

    md.index = charIndex;
    md.length = nChars;
    TsText_sendMessage(t->text, TS_EVENT_TEXT_REMOVAL, &md);

    return (TS_OK);
}


TsResult
TsRichText_getRunRange(TS_CONST TsText *tx, TS_CONST void *run, TsInt32 *startIndex, TsInt32 *endIndex)
{
    TsString *string;
    TsRichText *t;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(tx);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(run);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(startIndex);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(endIndex);

    t = (TsRichText*)tx->data;

    if (t->mode == TS_RICH_TEXT_NEW_MODE)
        t->mode = TS_RICH_TEXT_REFERENCE_MODE;
    else if (t->mode != TS_RICH_TEXT_REFERENCE_MODE)
        return(TS_ERR_INVALID_MODE);

    string = findRun(&t->string_s, run, startIndex, NULL);
    if (string != NULL)
    {
        *endIndex = *startIndex + TsString_length(string) - 1;
        return(TS_OK);
    }
    else
    {
        return(TS_ERR);
    }
}


TsResult
TsRichText_clearAllAttributes(TS_CONST TsText *tx)
{
    TsRichText *t;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(tx);

    t = (TsRichText *)tx->data;
    TsDynamicArray_done(&t->charAttMaps);
    TsDynamicArray_done(&t->paraAttMaps);

    return(TS_OK);
}

TsResult
TsRichText_setOption(TS_CONST TsText *tx,TsTextOptionsTag tag, TsBool value)
{
    TsRichText *t;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(tx);

    t = (TsRichText *)tx->data;

    /* set the flag */
    if (value)
    {
        TS_SET_FLAG(t->optionFlags, (TsUInt8)tag);
    }
    else
    {
        TS_CLEAR_FLAG(t->optionFlags, (TsUInt8)tag);
    }
    return TS_OK;
}

TsBool
TsRichText_getOption(TS_CONST TsText *tx,TsTextOptionsTag tag)
{
    TsRichText *t;

    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(tx, FALSE);

    t = (TsRichText *)tx->data;

    /* set the flag */
    return TS_GET_FLAG(t->optionFlags, (TsUInt8)tag);
}

TsResult
TsRichText_initStringBasedMode(TsText *t, void *string, TsInt32 nUnits, TsEncoding encoding, TS_CONST TsFontStyle *fontStyle, TS_CONST TsStringParams *params)
{
    TsResult result;
    TsTag language;
    TsTextDirection direction;

    result = TsRichText_clearAllAttributes(t);
    TS_CHECK_RESULT(result);

    result = TsRichText_removeText(t, TS_START_OF_TEXT, TS_END_OF_TEXT);
    TS_CHECK_RESULT(result);

    result = TsRichText_insertText(t, string, nUnits, encoding, TS_START_OF_TEXT);
    TS_CHECK_RESULT(result);

    result = TsText_setFontStyle(t, fontStyle, TS_START_OF_TEXT, TS_END_OF_TEXT);
    TS_CHECK_RESULT(result);

    if(params != NULL)
    {
        language = params->language;
        direction = params->direction;

        result = TsText_setLanguage(t, language, TS_START_OF_TEXT, TS_END_OF_TEXT);
        TS_CHECK_RESULT(result);

        result = TsText_setTextDirection(t, direction, TS_START_OF_TEXT, TS_END_OF_TEXT);
        TS_CHECK_RESULT(result);
    }

    return TS_OK;
}

TsText *
TsRichText_new(TsMemMgr *memMgr)
{
    TS_CONST TsTextFuncs *funcs;
    TsRichText *t;

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    TsTextFuncs funcTable;    /* function pointer table */
    initRichTextFuncs(&funcTable);
    funcs = &funcTable;
#else
    funcs = &richTextFuncs;
#endif

    TS_SET_MEMSTR(memMgr, "TsRichText_new");
    t = TsMemMgr_calloc(memMgr, 1, sizeof(TsRichText));
    TS_CLEAR_MEMSTR(memMgr);
    TS_RETURN_NULL_IF_NULL(t);


    /* Klocwork Note: Klocwork reports 'Unreachable code' in the cleanup code below. This is
       becuase the current implementation of TsDynamicArray_initex will always return TS_OK */


    if (TsDynamicArray_initex(&t->string_s, memMgr, sizeof(TsString),
                        NULL,
                        NULL,
                        NULL,
                        TsString_done) != TS_OK)
        return(cleanupRichTextUponError(t));

    if (TsDynamicArray_initex(&t->charAttMaps, memMgr, sizeof(TsAttribMap),
                        NULL,
                        NULL,
                        TsAttribMap_compare,
                        TsAttribMap_done) != TS_OK)
        return(cleanupRichTextUponError(t));

    if (TsDynamicArray_initex(&t->paraAttMaps, memMgr, sizeof(TsAttribMap),
                        NULL,
                        NULL,
                        TsAttribMap_compare,
                        TsAttribMap_done) != TS_OK)
        return(cleanupRichTextUponError(t));

    if (TsDynamicArray_initex(&t->paragraphs, memMgr, sizeof(TsParagraph),
                        NULL,
                        NULL,
                        NULL,
                        NULL) != TS_OK)
        return(cleanupRichTextUponError(t));

    t->memMgr = TsMemMgr_copyHandle(memMgr);

    /* Construct the base class and keep a pointer here for inheritance */
    t->text = TsText_newex(memMgr, funcs, t);
    if (t->text == NULL)
    {
        TsRichText_delete(t);
        return(NULL);
    }
    t->mode = TS_RICH_TEXT_NEW_MODE;

    return(t->text);
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
