/*****************************************************************************
 *
 *  tsshaperbidi.c  - Implementation of TsShaper bidi interface
 *
 *  Copyright (C) 2010, 2013, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#include "tsproj.h"

#ifndef TS_NO_BIDIRECTIONAL

#include "pvshaper.h"
#include "tsbidi.h"
#include "tsmem.h"
#include "tsshaperbidi.h"

/* local defines */
#ifdef TS_NO_BIDIRECTIONAL_6_2
#define TS_BIDI_MAX_EMBEDDING_LEVEL 125
#define TS_BIDI_MAX_STACK_DEPTH (3* (TS_BIDI_MAX_EMBEDDING_LEVEL + 1))
#else
#define TS_BIDI_MAX_EMBEDDING_LEVEL 61
#define TS_BIDI_MAX_STACK_DEPTH (2* (TS_BIDI_MAX_EMBEDDING_LEVEL + 1))
#endif
/* these are private structures */

typedef struct TsBidiStackType_
{
    TsUInt16 currItems;
    TsUInt16 maxItems;
    TsUInt8  stackData[TS_BIDI_MAX_STACK_DEPTH];
} TsBidiStackType;


struct TsShaperBidi_
{
    TsBool isInitialized;

    TsMemMgr *memMgr;

    TsBidiStackType stack;

    TsBidiTextObj textObj;
    TsBidiStackObj stackObj;
};


static TsBool pop(TS_CONST TsBidiStackObj *stackObj, TsUInt8 *item)
{
    TsBidiStackType * pStack;
    TsUInt16 currItems;
    TsBool successfulPop;

    pStack = (TsBidiStackType *)stackObj->stack;

    currItems = pStack->currItems;

    if((currItems > 0) && ((currItems - 1) < TS_BIDI_MAX_STACK_DEPTH))
    {
        *item = pStack->stackData[(currItems - 1)];
        currItems--;
        pStack->currItems = currItems;
        successfulPop = TRUE;
        /* TS_PRINTF_DEBUG(("popping: %lu\n", *item)); */
    } else
    {
        /* TS_PRINTF_DEBUG(("Stack empty!\n")); */
        *item = 0;
        successfulPop = FALSE;
    }
    /* TS_PRINTF_DEBUG(("   %lu items now on stack\n", currItems)); */
    return successfulPop;
}


static TsBool push(TS_CONST TsBidiStackObj *stackObj, TsUInt8 item)
{
    TsBidiStackType * pStack;
    TsUInt16 currItems;
    TsBool successfulPush;

    pStack = (TsBidiStackType *)stackObj->stack;

    currItems = pStack->currItems;

    if((currItems < pStack->maxItems) && (currItems < TS_BIDI_MAX_STACK_DEPTH))
    {
        pStack->stackData[currItems] = item;
        currItems++;
        pStack->currItems = currItems;
        successfulPush = TRUE;
    } else
    {
        successfulPush = FALSE;
        TS_PRINTF_DEBUG(("ERROR: stack full!\n"));
        TS_ASSERT(0);
    }

    /* TS_PRINTF_DEBUG(("   %lu items now on stack\n", currItems)); */
    return successfulPush;
}

static TsUInt32 getChar(TS_CONST TsBidiTextObj *textObj, TsInt32 index)
{
    TsTextProcessInfo * textData;
    textData = (TsTextProcessInfo *)textObj->text;

    return textData[index].character;
}

static TsUInt8 getLevel(TS_CONST TsBidiTextObj *textObj, TsInt32 index)
{
    TsTextProcessInfo * textData;
    textData = (TsTextProcessInfo *)textObj->text;

    return textData[index].bidiLevel;
}

static void setLevel(TS_CONST TsBidiTextObj *textObj, TsInt32 index, TsUInt8 level)
{
    TsTextProcessInfo * textData;
    textData = (TsTextProcessInfo *)textObj->text;

    textData[index].bidiLevel = level;
}

static void swapChars(TS_CONST TsBidiTextObj *textObj, TsInt32 index1, TsInt32 index2)
{
    TsTextProcessInfo * textData;
    TsTextProcessInfo * textData1;
    TsTextProcessInfo * textData2;
    TsTextProcessInfo tempText;

    textData = (TsTextProcessInfo *)textObj->text;

    textData1 = &textData[index1];
    textData2 = &textData[index2];

#if 0
    tempText = *textData1;
    *textData1 = *textData2;
    *textData2 = tempText;
#else
    tempText.character = textData1->character;
    tempText.sourceIndex = textData1->sourceIndex;
    tempText.logicalOrder = textData1->logicalOrder;
    tempText.glyphID = textData1->glyphID;
    tempText.boundaryFlags = textData1->boundaryFlags;
    tempText.advance = textData1->advance;
    tempText.boundingBox = textData1->boundingBox;
    tempText.flags = textData1->flags;
    tempText.context = textData1->context;
    tempText.posDelta = textData1->posDelta;
    tempText.bidiType = textData1->bidiType;
    tempText.bidiLevel = textData1->bidiLevel;

    textData1->character = textData2->character;
    textData1->sourceIndex = textData2->sourceIndex;
    textData1->logicalOrder = textData2->logicalOrder;
    textData1->glyphID = textData2->glyphID;
    textData1->boundaryFlags = textData2->boundaryFlags;
    textData1->advance = textData2->advance;
    textData1->boundingBox = textData2->boundingBox;
    textData1->flags = textData2->flags;
    textData1->context = textData2->context;
    textData1->posDelta = textData2->posDelta;
    textData1->bidiType = textData2->bidiType;
    textData1->bidiLevel = textData2->bidiLevel;

    textData2->character = tempText.character;
    textData2->sourceIndex = tempText.sourceIndex;
    textData2->logicalOrder = tempText.logicalOrder;
    textData2->glyphID = tempText.glyphID;
    textData2->boundaryFlags = tempText.boundaryFlags;
    textData2->advance = tempText.advance;
    textData2->boundingBox = tempText.boundingBox;
    textData2->flags = tempText.flags;
    textData2->context = tempText.context;
    textData2->posDelta = tempText.posDelta;
    textData2->bidiType = tempText.bidiType;
    textData2->bidiLevel = tempText.bidiLevel;

#endif

}

static TsTextDirection dummyGetOverride(TS_CONST TsBidiTextObj *textObj, TsInt32 index)
{
    TS_UNUSED_PARAMETER(textObj);
    TS_UNUSED_PARAMETER(index);
    return TS_NEUTRAL_DIRECTION;
}


static TsUInt8 getType(TS_CONST TsBidiTextObj *textObj, TsInt32 index)
{
    TsTextProcessInfo * textData;
    textData = (TsTextProcessInfo *)textObj->text;

    return textData[index].bidiType;
}


static void setType(TS_CONST TsBidiTextObj *textObj, TsInt32 index, TsUInt8 type)
{
    TsTextProcessInfo * textData;
    textData = (TsTextProcessInfo *)textObj->text;

    textData[index].bidiType = (TsBidiCharClass)type;
}

static void mirrorChar(TS_CONST TsBidiTextObj *textObj, TsInt32 index)
{
    TsTextProcessInfo * textData;

    textData = (TsTextProcessInfo *)textObj->text;

    textData[index].character = TsUnicode_getCharMirror(textData[index].character);
    textData[index].glyphID =  TsGlyphID_UnmappedGlyph;
}


static void
setFuncs(TsShaperBidi *bidi)
{
    bidi->stackObj.push = push;
    bidi->stackObj.pop = pop;

    bidi->textObj.getChar =     getChar;
    bidi->textObj.getLevel =    getLevel;
    bidi->textObj.setLevel =    setLevel;
    bidi->textObj.getOverride = dummyGetOverride;
    bidi->textObj.getType =     getType;
    bidi->textObj.setType =     setType;
    bidi->textObj.swapChars =   swapChars;
    bidi->textObj.mirrorChar =  mirrorChar;
}

TsShaperBidi *
TsShaperBidi_new(TsMemMgr *memMgr)
{
    TsShaperBidi *bidi;

    TS_SET_MEMSTR(memMgr, "TsShaperBidi_new");
    bidi = TsMemMgr_calloc(memMgr, 1, sizeof(struct TsShaperBidi_));
    TS_CLEAR_MEMSTR(memMgr);

    if (bidi != NULL)
    {
        bidi->memMgr = TsMemMgr_copyHandle(memMgr);

        setFuncs(bidi);
    }

    return bidi;
}


void
TsShaperBidi_delete(TsShaperBidi *bidi)
{
    if(bidi != NULL)
    {
        TsMemMgr *memMgr;

        memMgr = bidi->memMgr;
#ifdef TS_NO_BIDIRECTIONAL_6_2
        if(bidi->textObj.isolateSequences != NULL){
            TS_SET_MEMSTR(bidi->memMgr, "Isolate sequence remove");
            TsMemMgr_free(bidi->memMgr, bidi->textObj.isolateSequences);
            TS_CLEAR_MEMSTR(bidi->memMgr);
        }
#endif
        TS_SET_MEMSTR(memMgr, "TsShaperBidi_delete");
        TsMemMgr_free(memMgr, bidi);
        TS_CLEAR_MEMSTR(memMgr);
        TsMemMgr_releaseHandle(memMgr);
    }
}


void
TsShaperBidi_init(TsShaperBidi *bidi)
{
    if (bidi->isInitialized)
        return;

    bidi->stack.currItems = 0;
    bidi->stack.maxItems = TS_BIDI_MAX_STACK_DEPTH;

    bidi->stackObj.stack = (void *)&bidi->stack;

    bidi->textObj.text =                (void *)NULL; /* to be assigned later in the code */
    bidi->textObj.overrides =           (void *)NULL; /* to be assigned later in the code */
#ifdef TS_NO_BIDIRECTIONAL_6_2
    bidi->textObj.isolateSequences =    (void *)NULL; /* to be assigned later in the code */
    bidi->textObj.capacity =            0;/* to be assigned later in the code */
#endif
    bidi->isInitialized = TRUE;
}

TsResult
TsShaperBidi_setLevels(TsShaperBidi *bidi, TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsUInt8 *baseLevel, TsBool *bidiNeeded, TsTextDirection direction)
{
    TsUInt8 implicitLevel;
    TsUInt8 explicitLevel;
    TsBool  hasExplicitEmbeddingLevel;
    TsResult result;

    result = TS_OK;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(bidi, TS_ERR_ARGUMENT_IS_NULL_PTR);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(shaperText, TS_ERR_ARGUMENT_IS_NULL_PTR);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(baseLevel, TS_ERR_ARGUMENT_IS_NULL_PTR);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(bidiNeeded, TS_ERR_ARGUMENT_IS_NULL_PTR);

    if(endIndex >= 0)
    {
#ifdef TS_NO_BIDIRECTIONAL_6_2
        TsIsolateSequence * isolateSequences;
        TsUInt32 paraLength = (endIndex - startIndex + 1);

        bidi->textObj.text = shaperText->textInfoArray;

        if(bidi->textObj.capacity < paraLength)
        {
            if (bidi->textObj.isolateSequences != NULL){
                TS_SET_MEMSTR(bidi->memMgr, "Isolate sequence remove");
                TsMemMgr_free(bidi->memMgr, bidi->textObj.isolateSequences);
                TS_CLEAR_MEMSTR(bidi->memMgr);
            }

            TS_SET_MEMSTR(bidi->memMgr, "Isolate sequence initalize");
            isolateSequences = (TsIsolateSequence *)TsMemMgr_malloc(bidi->memMgr, paraLength * sizeof(TsIsolateSequence));
            if(isolateSequences == NULL)
            {
                return TS_ERR_MALLOC_FAIL;
            }
            TS_CLEAR_MEMSTR(bidi->memMgr);
            TS_MEMSET(isolateSequences, 0, paraLength * sizeof(TsIsolateSequence));

            bidi->textObj.isolateSequences = isolateSequences;
            bidi->textObj.capacity = paraLength;
        }
#else
        bidi->textObj.text = shaperText->textInfoArray;
#endif

        explicitLevel = 0;
        hasExplicitEmbeddingLevel = FALSE;
        switch(direction)
        {
            case TS_NEUTRAL_DIRECTION:
                break;
            case TS_RTL_DIRECTION:
                explicitLevel = 1;
                hasExplicitEmbeddingLevel = TRUE;
                break;
            case TS_LTR_DIRECTION:
                hasExplicitEmbeddingLevel = TRUE;
                break;
            default:
                break;
        }

        TsBidi_determineLevels(
            &bidi->textObj,
            startIndex, /* start index */
            endIndex,   /* end index */
            &bidi->stackObj,
            hasExplicitEmbeddingLevel, /* has explicit paragraph embedding level? */
            explicitLevel, /* explicit paragraph embedding level */
            &implicitLevel,
            bidiNeeded
        );

        if(hasExplicitEmbeddingLevel)
        {
            *baseLevel = explicitLevel;
        } else
        {
            *baseLevel = implicitLevel;
        }
    }

    return result;
}


TsResult
TsShaperBidi_reorder(TsShaperBidi *bidi, TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsUInt8 baseLevel)
{
    TsLength index;
    TsTextProcessInfo * textInfoArray;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(bidi, TS_ERR_ARGUMENT_IS_NULL_PTR);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(shaperText, TS_ERR_ARGUMENT_IS_NULL_PTR);

    if(startIndex <= endIndex)
    {
        bidi->textObj.text = shaperText->textInfoArray;

        TsBidi_reorderByLevels(
            &bidi->textObj,
            startIndex, /* start index */
            endIndex,   /* end index */
            baseLevel
        );

        /* Reverse the combiningIndex and connectedIndex sign in odd
           level to fix issues such as Arabic marks getting placed
           over the wrong chars after reordering. */
        textInfoArray = (TsTextProcessInfo *)bidi->textObj.text;
        for(index = startIndex; index <= endIndex; index++)
        {
            if(TS_IS_ODD(textInfoArray[index].bidiLevel))
            {
                textInfoArray[index].posDelta.index *= -1;
            }
        }
    }
    return TS_OK;
}


TsResult
TsShaperBidi_mirrorChars(TsShaperBidi *bidi, TS_CONST TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(bidi, TS_ERR_ARGUMENT_IS_NULL_PTR);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL(shaperText, TS_ERR_ARGUMENT_IS_NULL_PTR);

    bidi->textObj.text = shaperText->textInfoArray;
    TsBidi_processMirroredChars(&bidi->textObj, startIndex, endIndex); /* Bidi step L4 */

    return TS_OK;
}


TsResult
TsShaperBidi_setOverride(TsShaperBidi *bidi, TsTextDirection (*getOverride)(TS_CONST struct TsBidiTextObj_ *textObj, TsInt32 index), void *data)
{
    bidi->textObj.getOverride = getOverride;
    bidi->textObj.overrides = data;

    return TS_OK;
}


#endif /* TS_NO_BIDIRECTIONAL */

