/*****************************************************************************
 *
 *  tslaycmp.c  - Layout object compose methods.
 *
 *  Copyright (C) 2006-2010, 2012, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tslayout.h"
#include "pvlayout.h"
#include "pvlayctl.h"
#include "tsmem.h"
#include "tsnrmtxt.h"
#include "tsnfc.h"
#include "tsshaper.h"
#include "pvtext.h"
#include "pvfont.h"

#define TS_LINES_TO_ALLOCATE_AT_INIT 1
#define TS_LINES_GROWTH_MASK 0x0F /* (x | 0x0F) + 1) => x rounded up to the next multiple of 16 */

#define TS_DISPLAY_LIST_GROWTH_MASK 0x0F /* (x | 0x0F) + 1) => x rounded up to the next multiple of 16 */

#ifndef TS_NO_NORMALIZATION
#define TS_TEXTINFOARRAY_GROWTH_INCREMENT 16
#define NFD_BUFFER_LENGTH 16
#endif

#ifndef TS_NO_BIDIRECTIONAL
#define TS_OK_TO_USE_BIDI(layout) ((TsBool)(TsLayoutOptions_get1(layout->options, TS_DISABLE_BIDI) == FALSE))
/*#else
#define TS_OK_TO_USE_BIDI(layout) (FALSE)
*/
#endif

/* #define TS_LAYOUT_DEBUG_PARAGRAPHS */
/* #define TS_DEBUG_ALIGNMENT */

typedef enum
{
    TS_CONT_LINE_NA_DO_CURRENT_LINE,
    TS_CONT_LINE_NA_REDO_CURRENT_LINE,
    TS_CONT_LINE_NA_UNDO_CURRENT_LINE,
    TS_CONT_LINE_NA_REDO_PREV_LINE
} TsContainerLineNextAction;


static TsResult
determineJustificationPoints(TsLayout *layout)
{
    TsResult result;
    TsInt32 justificationPoints;
    TsInt32 index;
    TsDisplayListLineEntry *lineEntry;
    TsTextProcessInfo *tIAp;
    TsLineCompParams *lineCompParams;

    lineCompParams = &layout->lineCompParams;

    justificationPoints = 0;
    result = TsLayout_getLineEntry(layout, lineCompParams->lineSegmentNumber, &lineEntry);
    TS_CHECK_RESULT(result);

    if(lineEntry->justificationAdjustment > 0)
    {
        tIAp = &layout->fullText.textInfoArray[lineCompParams->startIndex];
        for (index = lineCompParams->startIndex; index <= lineCompParams->endIndex; index++, tIAp++)
        {
            /* mark potential (but not actual) line breaks as justification points,
               but not if it they are a SOLIDUS, due to long URLs breaking over a line,
               and certainly not if they are SOFT HYPHENs. */
            if (((tIAp->boundaryFlags & (TS_POTENTIAL_LINE_END | TS_LINE_BOUNDARY_AND_NEW_LINE | TS_LINE_BOUNDARY)) == TS_POTENTIAL_LINE_END) &&
                (tIAp->character != TS_CHAR_SOLIDUS) && (tIAp->character != TS_CHAR_SOFT_HYPHEN) && (tIAp->character != TS_CHAR_HYPHEN_MINUS))
            {
                tIAp->boundaryFlags |= TS_JUSTIFICATION_POINT;
                justificationPoints += 1;
            } else
            {
                tIAp->boundaryFlags &= ~TS_JUSTIFICATION_POINT;
            }
        }
        if(justificationPoints > 1)
            lineEntry->justificationAdjustment = lineEntry->justificationAdjustment / justificationPoints;
    }
    return TS_OK;
}

static TsResult
setOriginOfLines(TS_CONST TsLayout *layout)
{
    TsInt32 line, prevLineContainerIndex;
    TsDisplayListLineEntry *lineEntry;
    TsTextContainerMap *containerMap;

    /* This function should be called only for block based mode or container
     * based mode. For block based mode, there is only ever one container. */

    /* Idea: make this function more efficient for block-based mode, where
     * there is only one container and the origin is 0,0 */

    if((layout->numLines == 0) || (layout->displayListLines == NULL))
        return TS_OK; /* nothing to do */

    lineEntry = layout->displayListLines;

    prevLineContainerIndex = 0;
    containerMap = TsDynamicArray_element(&layout->containers, lineEntry->containerIndex);
    if(containerMap == NULL)
        return TS_ERR;

    for (line = 0; line < layout->numLines; line++, lineEntry++)
    {
        if(lineEntry->containerIndex != prevLineContainerIndex)
        {
            containerMap = TsDynamicArray_element(&layout->containers, lineEntry->containerIndex);
            if (containerMap == NULL)
                return TS_ERR;
            prevLineContainerIndex = lineEntry->containerIndex;
        }

        lineEntry->absLineOrigin.x = lineEntry->relLineOrigin.x + containerMap->containerOrigin.x;
        lineEntry->absLineOrigin.y = lineEntry->relLineOrigin.y + containerMap->containerOrigin.y;
    }

    return TS_OK;
}

TsResult
TsLayout_getLineEntry(TsLayout *layout, TsInt32 lineNumber, TsDisplayListLineEntry **lineEntry)
{
    if(lineNumber >= layout->displayListLinesAllocated)
    {
        TsInt32 linesToAllocate;
        TsDisplayListLineEntry *newDisplayListLines;

        if(layout->displayListLinesAllocated < 1)
            linesToAllocate = 1;
        else
            linesToAllocate = layout->displayListLinesAllocated * 2;

        TS_SET_MEMSTR(layout->memMgr, "TsLayout_getLineEntry (displayListLines)");
        newDisplayListLines = TsMemMgr_realloc(layout->memMgr, layout->displayListLines, sizeof(TsDisplayListLineEntry) * linesToAllocate);
        TS_CLEAR_MEMSTR(layout->memMgr);
        if (newDisplayListLines != NULL)
        {
            layout->displayListLines = newDisplayListLines;

            /* zero out the new part to prevent UMC reports from Purify on future copies */
            TS_MEMSET(layout->displayListLines + layout->displayListLinesAllocated, 0, sizeof(TsDisplayListLineEntry) * (linesToAllocate - layout->displayListLinesAllocated));
            layout->displayListLinesAllocated = linesToAllocate;
        }
        else
        {
            *lineEntry = NULL;
            return TS_ERR_MALLOC_FAIL;
        }
    }

    *lineEntry = &layout->displayListLines[lineNumber];
    return TS_OK;
}

TsResult
TsLayout_growDisplayListMemory(TsLayout *layout, TsInt32 glyphsNeeded)
{
    TsInt32 glyphsToAllocate;
    TsInt32 difference;
    TsDisplayListEntry *temp;
    TsResult result;

    result = TS_OK;
    if(glyphsNeeded >= layout->displayListAllocated)
    {
        difference = glyphsNeeded - layout->displayListAllocated;
        glyphsToAllocate = layout->displayListAllocated + ((difference | TS_DISPLAY_LIST_GROWTH_MASK) + 1);

        TS_SET_MEMSTR(layout->memMgr, "TsLayout_growDisplayListMemory (display list)");
        temp = TsMemMgr_malloc(layout->memMgr, sizeof(TsDisplayListEntry) * glyphsToAllocate);
        TS_CLEAR_MEMSTR(layout->memMgr);
        if(temp != NULL)
        {
            TS_MEMSET(temp, 0, sizeof(TsDisplayListEntry) * glyphsToAllocate);
            TS_MEMCPY(temp, layout->displayList, sizeof(TsDisplayListEntry) * layout->displayListAllocated);

            TS_SET_MEMSTR(layout->memMgr, "TsLayout_growDisplayListMemory (old display list)");
            TsMemMgr_free(layout->memMgr, layout->displayList);
            TS_CLEAR_MEMSTR(layout->memMgr);

            layout->displayList = temp;
            layout->displayListAllocated = glyphsToAllocate;
        } else
        {
            result = TS_ERR_MALLOC_FAIL;
        }
    }
    return result;
}

static TsResult
allocDisplayListMemory(TsLayout *layout)
{
    TsInt32 glyphsToAllocate;

    /* allocate (or reallocate) memory for the actual glyphs if we don't already have enough */
    glyphsToAllocate = ((layout->fullText.textInfoArrayLen | TS_DISPLAY_LIST_GROWTH_MASK) + 1);

    if (glyphsToAllocate > layout->displayListAllocated)
    {
        TsDisplayListEntry *oldDisplayList;

        oldDisplayList = layout->displayList;
        layout->displayListLength = 0;

        TS_SET_MEMSTR(layout->memMgr, "allocDisplayListMemory (display list)");
        layout->displayList = TsMemMgr_realloc(layout->memMgr, layout->displayList,
                                               sizeof(TsDisplayListEntry) * glyphsToAllocate);
        TS_CLEAR_MEMSTR(layout->memMgr);
        if (layout->displayList == NULL)
        {
            TS_SET_MEMSTR(layout->memMgr, "allocDisplayListMemory ( old display list)");
            TsMemMgr_free(layout->memMgr, oldDisplayList);
            layout->displayListAllocated = 0;
            return(TS_ERR_MALLOC_FAIL);
        }

        /* zero out the new part of the memory to prevent UMC reports from Purify on future copies */
        TS_MEMSET(layout->displayList + layout->displayListAllocated, 0, (sizeof(TsDisplayListEntry) * (glyphsToAllocate - layout->displayListAllocated)));

        layout->displayListAllocated = glyphsToAllocate;
    }

    /* allocate memory for the lines if we don't already have some memory */
    if (layout->displayListLines == NULL)
    {
        TsLength linesToAllocate;

        linesToAllocate = (layout->mode == TS_LAYOUT_MODE_STRING_BASED) ? 1 : TS_LINES_TO_ALLOCATE_AT_INIT;

        TS_SET_MEMSTR(layout->memMgr, "allocDisplayListMemory (display list line entries)");
        layout->displayListLines = TsMemMgr_calloc(layout->memMgr, linesToAllocate, sizeof(TsDisplayListLineEntry));
        TS_CLEAR_MEMSTR(layout->memMgr);
        if (layout->displayListLines == NULL)
        {
            layout->displayListLinesAllocated = 0;
            return(TS_ERR_MALLOC_FAIL);
        }
        layout->displayListLinesAllocated = linesToAllocate;
    }

    return(TS_OK);
}

static void
zeroDisplayList(TsLayout *layout)
{
    if ((layout->displayListLines != NULL) && (layout->displayListLinesAllocated != 0))
    {
        TS_MEMSET(layout->displayListLines, 0, layout->displayListLinesAllocated * sizeof(TsDisplayListLineEntry));
    }
    if ((layout->displayList != NULL) && (layout->displayListAllocated != 0))
    {
        TS_MEMSET(layout->displayList, 0, layout->displayListAllocated * sizeof(TsDisplayListEntry));
        layout->displayListAllocated = 0;
    }
}

static void
initBox(TsRect *box)
{
    box->x1 = TS_INT32_MAX;
    box->y1 = TS_INT32_MAX;
    box->x2 = TS_INT32_MIN;
    box->y2 = TS_INT32_MIN;
}

static TsResult
getLayoutInfo(TS_CONST TsLayout *layout, TsLayoutInfo *layoutInfo)
{
    TsDisplayListLineEntry *lineEntry;

    if (layout->numLines <= 0)
    {
        /* all values are zero */
        return TS_OK;
    }

    layoutInfo->numLines = layout->numLines;

    if(layout->displayListLines == NULL)
        return TS_ERR;

    lineEntry = layout->displayListLines;

    if ((layout->mode == TS_LAYOUT_MODE_CONTAINER_BASED) ||
        (layout->mode == TS_LAYOUT_MODE_BLOCK_BASED))
    {
        TsInt32 currentContainer;
        TsInt32 lineSegmentNumber;
        TsTextContainerMap *cm;
        TsRect tempBox;

        currentContainer = 0;

        cm = TsDynamicArray_element(&layout->containers, currentContainer);
        if (cm == NULL)
        {
            return TS_ERR;
        }

        initBox(&layoutInfo->boundingBox);
        initBox(&layoutInfo->advanceBox);

        for (lineSegmentNumber = 0; lineSegmentNumber < layout->numLines; lineSegmentNumber++, lineEntry++)
        {
            if (lineEntry->containerIndex != currentContainer)
            {
                currentContainer = lineEntry->containerIndex;
                cm = TsDynamicArray_element(&layout->containers, currentContainer);
                if (cm == NULL)
                {
                    return TS_ERR;
                }
            }

            /* update bounding box */
            tempBox = lineEntry->boundingBox;
            TsRect_offset(&tempBox, cm->containerOrigin.x + lineEntry->relLineOrigin.x,
                                            cm->containerOrigin.y + lineEntry->relLineOrigin.y);
            TsRect_union(&layoutInfo->boundingBox,
                        &layoutInfo->boundingBox, &tempBox);

            /* update advance box */
            tempBox = lineEntry->advanceBox;
            TsRect_offset(&tempBox, cm->containerOrigin.x + lineEntry->relLineOrigin.x,
                                    cm->containerOrigin.y + lineEntry->relLineOrigin.y);
            TsRect_union(&layoutInfo->advanceBox,
                        &layoutInfo->advanceBox, &tempBox);
        }

        layoutInfo->numContainersUsed = (currentContainer + 1);

        if (layout->containerParams.couldNotFit)
            layoutInfo->composeStatus = TS_COMPOSE_COULD_NOT_FIT_WIDTH;
        else if (layout->containerParams.isFull)
            layoutInfo->composeStatus = TS_COMPOSE_CONTAINER_FULL;
    }
    else if (layout->mode == TS_LAYOUT_MODE_STRING_BASED)
    {
        layoutInfo->numContainersUsed = 0;
        layoutInfo->advanceBox = lineEntry->advanceBox;
        layoutInfo->boundingBox = lineEntry->boundingBox;

        return TS_OK;
    }
    else
    {
        return TS_ERR_INVALID_LAYOUT_MODE;
    }

    return TS_OK;
}

#ifndef TS_NO_NORMALIZATION

static TsResult
getSourceChar(
    TS_CONST TsNormTextObj *textObj,
    TsInt32       index,
    TsUInt32      *charData,
    TsInt32      *sourceIndex
)
{
    TsText *source;

    source = (TsText *)textObj->text;
    *charData = TsText_getChar(source, (TsInt32)index);
    *sourceIndex = index;

    return TS_OK;
}

static TsResult
dummySetChar(
    TsNormTextObj *textObj,
    TsInt32       index,
    TsUInt32       charData,
    TsInt32       sourceIndex
)
{
    /* Dummy function */
    /* the following lines are to clear up compiler/lint warnings only */
    TS_UNUSED_PARAMETER(textObj);
    TS_UNUSED_PARAMETER(index);
    TS_UNUSED_PARAMETER(charData);
    TS_UNUSED_PARAMETER(sourceIndex);

    return TS_OK;
}

static TsResult
getTPIChar(
    TS_CONST TsNormTextObj *textObj,
    TsInt32       index,
    TsUInt32      *charData,
    TsInt32      *sourceIndex
)
{
    TsTextProcessInfo *textInfoArray;

    if(index >= textObj->size)
    {
        TS_PRINTF_DEBUG(("WARNING: attempted read past end of text buffer.\n"));
        *charData     = 0;
        *sourceIndex  = 0;
        /* TS_ASSERT(0); */
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;
    } else
    {
        textInfoArray = (TsTextProcessInfo *)textObj->text;
        *charData     = textInfoArray[index].character;
        *sourceIndex  = textInfoArray[index].sourceIndex;
        return TS_OK;
    }
}

static TsResult
setTPIChar(
    TsNormTextObj *textObj,
    TsInt32       index,
    TsUInt32       charData,
    TsInt32       sourceIndex
)
{
    TsTextProcessInfo *textInfoArray;
    TsUInt32 charsToAdd;
    TsResult result;

    result = TS_OK;
    if(index >= textObj->size)
    {
        charsToAdd = MAX((1 + index - textObj->size), textObj->growth);
        result = textObj->increaseSize(textObj, charsToAdd);
    }
    if(result == TS_OK)
    {
        textInfoArray = (TsTextProcessInfo *)textObj->text;
        textInfoArray[index].character = charData;
        textInfoArray[index].sourceIndex = (TsInt32)sourceIndex;
    }
    return result;
}

static TsResult
increaseTPISize(
    TsNormTextObj *textObj,
    TsUInt32       charsToAdd
)
{
    TsTextProcessInfo *newTextInfoArray, *oldTextInfoArray;
    TsUInt32 oldSize, newSize;

    oldSize = textObj->size;
    newSize = oldSize + charsToAdd;

    /* TS_PRINTF_DEBUG(("Growing text buffer from %d chars to %d chars.\n", oldSize, newSize)); */

    oldTextInfoArray = (TsTextProcessInfo *)textObj->text;

    TS_SET_MEMSTR(textObj->memMgr, "increaseTPISize (text info array)");
    newTextInfoArray = TsMemMgr_malloc(textObj->memMgr, newSize * sizeof(TsTextProcessInfo));
    TS_CLEAR_MEMSTR(textObj->memMgr);
    if(newTextInfoArray != NULL)
    {
        TS_MEMSET(newTextInfoArray, 0, newSize * sizeof(TsTextProcessInfo));
        TS_MEMCPY(newTextInfoArray, oldTextInfoArray, sizeof(TsTextProcessInfo) * oldSize);

        textObj->text = (void *)newTextInfoArray;
        textObj->size = newSize;

        TS_SET_MEMSTR(textObj->memMgr, "increaseTPISize (old text info array)");
        TsMemMgr_free(textObj->memMgr, oldTextInfoArray);
        TS_CLEAR_MEMSTR(textObj->memMgr);

        return TS_OK;
    } else
    {
        return TS_ERR_MALLOC_FAIL;
    }
}

static TsResult
buildTextInfoArrayUsingNFC(TsLayout *layout, TsInt32 sourceStartIndex, TsInt32 sourceLength)
{
    TsInt32 sourceEndIndex;

    sourceEndIndex = sourceStartIndex + sourceLength - 1;

    layout->chunkOfText.textInfoArrayLen = 0;

    if(sourceLength > 0)
    {
        TsResult result;
        TsInt32 endIndex;
        TsTextProcessInfo *tIAp;
        TsNormTextObj inputTextObj;
        TsNormTextObj outputTextObj;
        TsNormTextObj bufferForNFDObj;

        /*inputTextObj.memMgr = layout->memMgr;   not needed since no increaseSize function is set */
        inputTextObj.text = layout->source;
        inputTextObj.getChar = getSourceChar;
        inputTextObj.setChar = dummySetChar;

        if(layout->bufferForNFD.textInfoArray == NULL)
        {
            result = TsShaperText_init(&layout->bufferForNFD, NFD_BUFFER_LENGTH);
            TS_CHECK_RESULT(result);
        }

        bufferForNFDObj.text = layout->bufferForNFD.textInfoArray;

        /* TS_MEMSET(bufferForNFDObj.text, 0, NFD_BUFFER_LENGTH * sizeof(TsTextProcessInfo)); */

        bufferForNFDObj.memMgr = layout->memMgr;
        bufferForNFDObj.getChar = getTPIChar;
        bufferForNFDObj.setChar = setTPIChar;
        bufferForNFDObj.increaseSize = increaseTPISize;
        bufferForNFDObj.size = layout->bufferForNFD.capacity;
        bufferForNFDObj.growth = TS_TEXTINFOARRAY_GROWTH_INCREMENT;

        outputTextObj.memMgr = layout->memMgr;
        outputTextObj.text = layout->chunkOfText.textInfoArray;
        outputTextObj.getChar = getTPIChar;
        outputTextObj.setChar = setTPIChar;
        outputTextObj.increaseSize = increaseTPISize;
        outputTextObj.size = layout->chunkOfText.capacity;
        outputTextObj.growth = 16;

        result = TsNorm_composeStringToNFC(
            &inputTextObj,          /* input text */
            sourceStartIndex,       /* input start index */
            sourceEndIndex,         /* input end index */
            &outputTextObj,         /* output text */
            0,                      /* output start index */
            &endIndex,              /* output end index -- final result only, not an input */
            &bufferForNFDObj        /* NFD buffer */
        );
        TS_CHECK_RESULT(result);

        sourceLength = endIndex + 1;

        /* bufferForNFDObj may have grown, so update layout->bufferForNFD */
        layout->bufferForNFD.textInfoArray = bufferForNFDObj.text;
        layout->bufferForNFD.capacity = bufferForNFDObj.size;

        /* outputTextObj may have grown, so update layout->chunkOfText */
        layout->chunkOfText.textInfoArray = outputTextObj.text;
        layout->chunkOfText.capacity = (TsInt32)outputTextObj.size;

        layout->chunkOfText.textInfoArrayLen = sourceLength;

        tIAp = &layout->chunkOfText.textInfoArray[0];

        for(; sourceLength != 0; sourceLength--, tIAp++)
        {
            /* Note: tIAP->bidiType and tIAP->bidiLevel will be properly
                     assigned by the Bidi algorithm */
            tIAp->bidiType = TS_BIDI_L;
            tIAp->bidiLevel = 0;
            tIAp->boundaryFlags = 0;
            tIAp->advance.x = 0;
            tIAp->advance.y = 0;
            tIAp->logicalOrder = 0;
            tIAp->glyphID = TsGlyphID_UnmappedGlyph;
            tIAp->context = TS_CONTEXT_NONE;
            tIAp->boundingBox.x1 = 0;
            tIAp->boundingBox.x2 = 0;
            tIAp->boundingBox.y1 = 0;
            tIAp->boundingBox.y2 = 0;
            TsPositionAdjust_defaultPos(&tIAp->posDelta);
        }
    }

    return TS_OK;
}

#endif /* TS_NO_NORMALIZATION */


static TsResult
buildTextInfoArrayWithoutNFC(TsLayout *layout, TsInt32 sourceStartIndex, TsInt32 sourceLength)
{
    TsTextProcessInfo *textInfoArray, *end;

    layout->chunkOfText.textInfoArrayLen = sourceLength;

    textInfoArray = layout->chunkOfText.textInfoArray;
    if(textInfoArray == NULL)
        return TS_OK;

    end = layout->chunkOfText.textInfoArray + (sourceLength-1);

    while(textInfoArray <= end)
    {
        textInfoArray->sourceIndex = sourceStartIndex++;
        textInfoArray->character = TsText_getChar(layout->source, textInfoArray->sourceIndex);

        /* Note: textInfoArray->bidiType and
                 textInfoArray->bidiLevel will
                 be properly assigned by the Bidi algorithm */
        textInfoArray->bidiType = TS_BIDI_L;
        textInfoArray->bidiLevel = 0;
        textInfoArray->boundaryFlags = 0;
        textInfoArray->advance.x = 0;
        textInfoArray->advance.y = 0;
        textInfoArray->logicalOrder = 0;
        textInfoArray->glyphID = TsGlyphID_UnmappedGlyph;
        textInfoArray->context = TS_CONTEXT_NONE;
        textInfoArray->boundingBox.x1 = 0;
        textInfoArray->boundingBox.y1 = 0;
        textInfoArray->boundingBox.x2 = 0;
        textInfoArray->boundingBox.y2 = 0;
        TsPositionAdjust_defaultPos(&textInfoArray->posDelta);

        textInfoArray++;
    }
    return TS_OK;
}

static void
flagTrailingWhitespace(TS_CONST TsLayout *layout)
{
    TsInt32 index;
    TsInt32  startIndex;
    TsInt32  endIndex;
    TsTextProcessInfo *textInfoArray;

    startIndex = layout->lineCompParams.startIndex;
    endIndex   = layout->lineCompParams.endIndex;

    textInfoArray = layout->fullText.textInfoArray;

    for(index = endIndex; ((index >= startIndex) && TsUnicode_isWhitespace(textInfoArray[index].character)) ; index--)
    {
        /* set trailing whitespace flag */
        textInfoArray[index].boundaryFlags |= TS_TRAILING_WHITESPACE;
    }

    while(index >= startIndex)
    {
        /* explicitly clear out trailing whitespace flag for rest of line
           (in case this is a recompose) */
        textInfoArray[index].boundaryFlags &= ~TS_TRAILING_WHITESPACE;
        index--;
    }
}

static TsResult
verifyFontStyleSet(TS_CONST TsLayout *layout)
{
    TsInt32 i;
    TsInt32 startIndex;
    TsInt32 endIndex;
    TsInt32 nChars;
    TsFontStyle *fs;

    /* Verify that TsFontStyle has been set for each character in TsText array */
    nChars = TsText_length(layout->source);
    i = 0;
    while(i<nChars)
    {
        fs = TsText_getFontStyle(layout->source, i, &startIndex, &endIndex);
        if (fs == NULL)
        {
            return TS_ERR_FONT_STYLE_NOT_SET;
        }
        TsFontStyle_releaseHandle(fs);

        i=MAX(endIndex,i);
        i++;
    }
    return TS_OK;
}


static TsResult
buildTextInfoArrayForRange(TsLayout *layout, TsInt32 sourceStartIndex, TsInt32 sourceLength)
{
    TsResult result;

#ifndef TS_NO_NORMALIZATION
    if (TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_NFC) &&
        (TsLayoutOptions_get1(layout->options, TS_DISABLE_NORMALIZATION) == FALSE))
    {
        result = buildTextInfoArrayUsingNFC(layout, sourceStartIndex, sourceLength);
    } else
#endif
    {
        result = buildTextInfoArrayWithoutNFC(layout, sourceStartIndex, sourceLength);
    }
    return result;
}

static TsResult
appendChunkOfTextToFullText(TsLayout *layout, TsLayoutParagraph *paragraph)
{
    TsInt32 chunkLength;
    TsInt32 textLength;
    TsInt32 textCapacity;
    TsInt32 newTextCapacity;
    TsResult result;

    chunkLength = layout->chunkOfText.textInfoArrayLen;
    textLength = layout->fullText.textInfoArrayLen;
    textCapacity = layout->fullText.capacity;

    /* grow fullText if not enough room for new paragraph */
    if(textCapacity < chunkLength + textLength)
    {
        newTextCapacity = chunkLength + textLength;
        result = TsShaperText_grow(&layout->fullText, newTextCapacity);
        TS_CHECK_RESULT(result);
    }

    /* copy chunkOfText onto end of fullText */
    paragraph->tiaStartIndex = textLength;
    TS_MEMCPY(&layout->fullText.textInfoArray[textLength], &layout->chunkOfText.textInfoArray[0], chunkLength * sizeof(TsTextProcessInfo));

    /* increment fullText's length */
    layout->fullText.textInfoArrayLen += chunkLength;

    return (TS_OK);
}

static TsResult
insertChunkOfTextIntoFullText(TsLayout *layout, TsLayoutParagraph *paragraph, TsInt32 paragraphNumber)
{
    TsInt32 chunkLength;
    TsInt32 textLength;
    TsInt32 textCapacity;
    TsResult result;
    TsLayoutParagraph *prevPara;

    result = TS_OK;

    chunkLength = layout->chunkOfText.textInfoArrayLen;
    textLength = layout->fullText.textInfoArrayLen;
    textCapacity = layout->fullText.capacity;

    /* grow fullText if not enough room for new paragraph */
    if(textCapacity < chunkLength + textLength)
    {
        result = TsShaperText_grow(&layout->fullText, (chunkLength + textLength));
        TS_CHECK_RESULT(result);
    }

    /* find TIA startIndex based on prev para startIndex + length */
    if(paragraphNumber > 0)
    {
        prevPara = TsDynamicArray_element(&layout->paragraphs, (paragraphNumber - 1));
        if(prevPara == NULL)
            return TS_ERR;
        paragraph->tiaStartIndex = prevPara->tiaStartIndex + prevPara->tiaLength;
    }
    else
    {
        paragraph->tiaStartIndex = 0;
    }

    /* move existing text within fullText to make room for chunkOfText */
    TS_MEMMOVE(&layout->fullText.textInfoArray[paragraph->tiaStartIndex + chunkLength],
               &layout->fullText.textInfoArray[paragraph->tiaStartIndex],
               ((textLength - paragraph->tiaStartIndex) * sizeof(TsTextProcessInfo)));

    /* copy chunkOfText into fullText */
    TS_MEMCPY(&layout->fullText.textInfoArray[paragraph->tiaStartIndex], &layout->chunkOfText.textInfoArray[0], chunkLength * sizeof(TsTextProcessInfo));

    /* increment fullText's length */
    layout->fullText.textInfoArrayLen += chunkLength;

    return result;
}

#ifdef TS_DEBUG_ALIGNMENT
static void
printAlignments(TsLayout *layout)
{
    TsAlignType alignment;
    TsInt32 length;
    TsInt32 sourceIndex, startIndex, endIndex;
    TsInt32 stop = 0;

    length = TsText_length(layout->source);
    if(length <= 1)
        return; /* don't bother for small texts, e.g. cells in Unicode view */

    sourceIndex = 0;

    TS_PRINTF_DEBUG(("length of text is: %ld\n", length));
    while ((sourceIndex < length) && !stop++)
    {
        alignment = TsText_getAlignment(layout->source, sourceIndex, &startIndex, &endIndex);
        TS_PRINTF_DEBUG(("%ld to %ld is ", startIndex, endIndex));
        switch(alignment)
        {
            case TS_ALIGN_LEFT         : TS_PRINTF_DEBUG(("left aligned\n"));               break;
            case TS_ALIGN_CENTER       : TS_PRINTF_DEBUG(("center aligned\n"));             break;
            case TS_ALIGN_RIGHT        : TS_PRINTF_DEBUG(("right aligned\n"));              break;
            case TS_ALIGN_DYNAMIC      : TS_PRINTF_DEBUG(("dynamic aligned \n"));           break;
            case TS_ALIGN_OPPOSITE     : TS_PRINTF_DEBUG(("opposite aligned \n")); break;
            default                    : TS_PRINTF_DEBUG(("UNRECOGNIZED ALIGNMENT\n"));     break;
        }
        sourceIndex = endIndex + 1;
    }
    TS_PRINTF_DEBUG(("\n"));
}
#endif

#ifdef TS_LAYOUT_DEBUG_PARAGRAPHS
static void
printParagraphList(TsLayout *layout)
{
    TsLayoutParagraph *pPara;
    TsInt32 numberOfParagraphs;
    TsInt32 currPara;

    TS_PRINTF_DEBUG(("\nreading layout paragraphs:\n"));
    numberOfParagraphs = TsDynamicArray_length(&layout->paragraphs);
    TS_PRINTF_DEBUG(("   number of paragraphs: %ld\n", numberOfParagraphs));
    for(currPara = 0; currPara < numberOfParagraphs; currPara++)
    {
        pPara= TsDynamicArray_element(&layout->paragraphs, currPara);
        if(pPara!= NULL)
        {
            TS_PRINTF_DEBUG(("   paragraph: %2ld   source start index: %4ld, length: %4ld   tia start index: %4ld, length: %4ld \n",
                currPara, pPara->sourceStartIndex, pPara->sourceLength, pPara->tiaStartIndex, pPara->tiaLength));
        }
    }
}

static void
checkParagraphList(TsLayout *layout)
{
    TsLayoutParagraph *currPara, *prevPara;
    TsInt32 numberOfParagraphs;
    TsInt32 paragraphNumber;
    TsInt32 sourceStartIndex, sourceEndIndex, sourceLength;
    TsInt32 textLength;
    TsResult result;

    textLength = TsText_length(layout->source);
    numberOfParagraphs = TsDynamicArray_length(&layout->paragraphs);

    prevPara = NULL;
    for(paragraphNumber = 0; paragraphNumber < numberOfParagraphs; paragraphNumber++)
    {
        currPara= TsDynamicArray_element(&layout->paragraphs, paragraphNumber);
        TS_ASSERT(currPara != NULL);
        if(currPara != NULL)
        {
            result = TsText_getParagraphRange(layout->source, paragraphNumber, &sourceStartIndex, &sourceEndIndex);
            TS_ASSERT(result == TS_OK);

            if(sourceStartIndex < textLength)
                sourceLength = (1 + sourceEndIndex - sourceStartIndex);
            else
                sourceLength = 0;
            if((sourceStartIndex != currPara->sourceStartIndex) || (sourceLength != currPara->sourceLength))
            {
                TS_PRINTF_DEBUG(("Error: layout paragraph does not match source paragraph!\n"));
                TS_PRINTF_DEBUG(("Para#: %ld, source start: %ld length: %ld, layout start: %ld length: %ld\n", paragraphNumber, sourceStartIndex, sourceLength, currPara->sourceStartIndex, currPara->sourceLength));
                TS_ASSERT(0);
            }
            if( (prevPara != NULL) && (currPara->tiaStartIndex !=  prevPara->tiaStartIndex + prevPara->tiaLength) )
            {
                TS_PRINTF_DEBUG(("Error: tia start index (%ld) of paragraph: %ld is not equal to tia start index (%ld) of paragraph: %ld  + length (%ld) of paragraph %ld\n", currPara->tiaStartIndex, paragraphNumber, prevPara->tiaStartIndex, (paragraphNumber - 1), prevPara->tiaLength, (paragraphNumber - 1) ));
                TS_ASSERT(0);
            }

            prevPara = currPara;
        }
    }
}
#endif


TsLayoutParagraph *
TsLayout_findParagraphForTIAIndex(TS_CONST TsLayout *layout, TsInt32 tiaIndex)
{
    TsInt32 lower, middle, upper;
    TsLayoutParagraph *paragraph;

    /* binary search -- do NOT use bsearch() due to issues with packing of arrays of structs on some systems */
    lower = -1;
    upper = TsDynamicArray_length(&layout->paragraphs);
    if(upper <= 0)
        return (NULL);

    while(lower+1 != upper)
    {
        middle = TS_INT32_DIV2(lower + upper);
        paragraph = TsDynamicArray_element(&layout->paragraphs, middle);
        if (paragraph == NULL)
            return (NULL);
        if(paragraph->tiaStartIndex > tiaIndex)
            upper = middle;
        else
            lower = middle;
    }
    if(lower < 0)
        return (NULL);

    paragraph = TsDynamicArray_element(&layout->paragraphs, lower);

    return paragraph;
}

static TsInt32
TsLayout_findParagraphNumberForSourceIndex(TS_CONST TsLayout *layout, TsInt32 sourceIndex)
{
    TsInt32 lower, middle, upper;
    TsLayoutParagraph *paragraph;

    /* binary search -- do NOT use bsearch() due to issues with packing of arrays of structs on some systems */
    lower = -1;
    upper = TsDynamicArray_length(&layout->paragraphs);
    if(upper <= 0)
        return -1;

    while(lower+1 != upper)
    {
        middle = TS_INT32_DIV2(lower + upper);
        paragraph = TsDynamicArray_element(&layout->paragraphs, middle);
        if (paragraph == NULL)
            return -1;
        if(paragraph->sourceStartIndex > sourceIndex)
            upper = middle;
        else
            lower = middle;
    }
    if(lower < 0)
        return 0;

    return lower;
}

#ifndef TS_NO_BIDIRECTIONAL
TsUInt8
TsLayout_getParaBaseLevelByIndex(TS_CONST TsLayout *layout, TsLength tiaIndex)
{
    TsUInt8 level;
    TsLayoutParagraph *currPara;

    level = 0;

    if(layout != NULL)
    {
        currPara = TsLayout_findParagraphForTIAIndex(layout, tiaIndex);
        if(currPara != NULL)
        {
            level = currPara->bidiBaseLevel;
        }
    }
    return level;
}
#endif

static TsUInt8
getParaBidiLevel(TS_CONST TsLayout *layout, TsInt32 index)
{
    TsUInt8 bidiLevel;

    bidiLevel = 0;
#ifndef TS_NO_BIDIRECTIONAL
    if(TsLayoutOptions_get1(layout->options, TS_DISABLE_BIDI) == FALSE)
    {
        bidiLevel = TsLayout_getParaBaseLevelByIndex(layout, index);
    }
#else
    /* just silence Lint warnings */
    TS_UNUSED_PARAMETER(layout);
    TS_UNUSED_PARAMETER(index);
#endif

    return bidiLevel;
}


#ifndef TS_NO_BIDIRECTIONAL
static void
reorderBidiLine(TS_CONST TsLayout *layout)
{
    TsUInt16 boundaryFlags;
    TsInt32 startIndex, endIndex;
    TsUInt8 baseLevel;

    startIndex = layout->lineCompParams.startIndex;
    endIndex   = layout->lineCompParams.endIndex;

    baseLevel = getParaBidiLevel(layout, startIndex);

    /* make sure line end doesn't get swapped */
    boundaryFlags = layout->fullText.textInfoArray[endIndex].boundaryFlags & (TS_LINE_BOUNDARY | TS_PARAGRAPH_BOUNDARY | TS_LINE_BOUNDARY_AND_NEW_LINE);
    layout->fullText.textInfoArray[endIndex].boundaryFlags &= ~(TS_LINE_BOUNDARY | TS_PARAGRAPH_BOUNDARY | TS_LINE_BOUNDARY_AND_NEW_LINE);

    /* reorder the characters in this line */
    TsShaper_bidiReorder(layout->shaper, &layout->fullText, startIndex, endIndex, baseLevel);

    layout->fullText.textInfoArray[endIndex].boundaryFlags |= boundaryFlags;
}
#endif

static TsResult
buildParagraphRecord(TS_CONST TsLayout *layout, TsLayoutParagraph *paragraph, TsInt32 paragraphNumber)
{
    TsInt32 sourceStartIndex, sourceEndIndex;
    TsInt32 sourceLength;
    TsResult result;

    sourceLength = TsText_length(layout->source);

    result = TsText_getParagraphRange(layout->source, paragraphNumber, &sourceStartIndex, &sourceEndIndex);
    TS_CHECK_RESULT(result);

    paragraph->sourceStartIndex = sourceStartIndex;
    if(sourceEndIndex < sourceLength)
        paragraph->sourceLength = (1 + sourceEndIndex - sourceStartIndex);
    else
        paragraph->sourceLength = (sourceLength - sourceStartIndex); /* handle virtual blank line at end of document */

    /* Note: bidi parameters will be set later by the bidi code, these are just tentative values: */
    paragraph->bidiNeededForPara = FALSE;
    paragraph->bidiBaseLevel = 0;

    /* Note: tia index and length will be set later by the buildTextInfoArray code */
    paragraph->tiaStartIndex = 0;
    paragraph->tiaLength = 0;

    return result;
}

static TsResult
buildParagraphList(TsLayout *layout)
{
    TsInt32 numberOfParagraphs;
    TsInt32 currPara;
    TsLayoutParagraph *pPara;
    TsResult result;
    TsLayoutParagraph paragraph;

    result = TS_OK;

    numberOfParagraphs = TsText_getParagraphCount(layout->source);

    while(TsDynamicArray_length(&layout->paragraphs) > numberOfParagraphs)
        TsDynamicArray_removeLast(&layout->paragraphs);

    for(currPara = 0; currPara < numberOfParagraphs; currPara++)
    {
        if(currPara >= TsDynamicArray_length(&layout->paragraphs))
        {
            result = buildParagraphRecord(layout, &paragraph, currPara);
            TS_CHECK_RESULT(result);
            TS_SET_MEMSTR(layout->memMgr, "buildParagraphList (growing paragraphs array)");
            if (-1 == TsDynamicArray_append(&layout->paragraphs, &paragraph))
                return(TS_ERR_REALLOC_FAIL);
        } else
        {
            pPara = TsDynamicArray_element(&layout->paragraphs, currPara);
            if(pPara == NULL)
                return(TS_ERR);
            result = buildParagraphRecord(layout, pPara, currPara);
            TS_CHECK_RESULT(result);
        }
    }
    return result;
}

static void
recordLogicalOrder(TS_CONST TsLayout *layout)
{
    TsInt32 i;

    for(i = 0; i < layout->fullText.textInfoArrayLen; i++)
    {
        layout->fullText.textInfoArray[i].logicalOrder = i;
    }
}

static TsResult
TsLayout_performUserSetSubstitutions(TsLayout *layout)
{
    TsResult result;
    TsInt32 tiaIndex, tiaEndIndex;
    TsInt32 sourceStartIndex, sourceEndIndex, sourceIndex, index;
    TsCharSubstitution charSubst;
    TsTextProcessInfo *textInfoArray;
    TsInt32 suppressStart, suppressEnd;
    TsBool suppressSubFlag = 0;
    TsInt32 minSourceEndIndex;

    result = TS_OK;
    sourceStartIndex = sourceEndIndex = 0;
    tiaIndex = 0;

    textInfoArray = layout->chunkOfText.textInfoArray;
    tiaEndIndex = layout->chunkOfText.textInfoArrayLen - 1;

    while (tiaIndex <= tiaEndIndex)
    {
        sourceIndex = textInfoArray[tiaIndex].sourceIndex;

        charSubst =  TsText_getCharSubstitution(layout->source, sourceIndex, &sourceStartIndex, &sourceEndIndex);

        if ((charSubst.imageID != 0) || (charSubst.outputChar != 0))
        {
            suppressSubFlag = 0;
            /* Checking if suppress substitution is applied within sourceStartIndex and sourceEndIndex */
            minSourceEndIndex = MIN(sourceEndIndex, textInfoArray[tiaEndIndex].sourceIndex);
            for(index = sourceStartIndex; index <= minSourceEndIndex; index++)
            {
                if(TsText_getSubstitutionSuppression(layout->source, index, &suppressStart, &suppressEnd))
                {
                    /* we need to index to the end of the suppression range */
                    while((tiaIndex <= tiaEndIndex) && (textInfoArray[tiaIndex].sourceIndex <= sourceEndIndex))
                        tiaIndex++;
                    suppressSubFlag = 1;
                    break;
                }
            }
            if(suppressSubFlag)
                continue;
            /* check if this is the first char in range -- needed in case range spans paragraph boundaries */
            if((sourceIndex == sourceStartIndex) || ((sourceIndex == 0) && (sourceStartIndex == TS_START_OF_TEXT)))
            {
                if (charSubst.imageID != 0)
                {
                    result = TsLayout_setInlineImageHandle(layout, sourceIndex, 1, charSubst.imageID, TsTag_Extn);
                    if(result != TS_OK)
                    {
                        TS_PRINTF_DEBUG(("Warning: call to TsLayout_setInlineImageHandle() returned %d...\n", result));
                        result = TS_OK;
                        if (charSubst.outputChar == 0)
                        {
                            /* if we can't set the inline image handle, and we don't have a fall-back character substitution, skip this */
                            TS_PRINTF_DEBUG(("...no fallback character substitution, so skipping this substitution entirely.\n"));
                            while((tiaIndex <= tiaEndIndex) && (textInfoArray[tiaIndex].sourceIndex <= sourceEndIndex))
                                tiaIndex += 1;
                            continue;
                        } else
                        {
                            TS_PRINTF_DEBUG(("...using fallback character substitution.\n"));
                        }
                    }
                    else /* setting inline image handle worked */
                    {
                        TS_SET_FLAG(layout->properties, TS_LAYOUT_HAS_SUBSTITUTIONS);
                        textInfoArray[tiaIndex].boundaryFlags |= TS_INLINE_IMAGE;
                    }
                }

                if(charSubst.outputChar != 0)
                    textInfoArray[tiaIndex].character = charSubst.outputChar;

                tiaIndex += 1;
            }

            while((tiaIndex <= tiaEndIndex) && (textInfoArray[tiaIndex].sourceIndex <= sourceEndIndex))
            {
                textInfoArray[tiaIndex].character = TsUnicode_NOP;
                tiaIndex += 1;
            }
        }
        else /* no substitution */
        {
            if(sourceEndIndex == TS_END_OF_TEXT)
                break;

            while((tiaIndex <= tiaEndIndex) && (textInfoArray[tiaIndex].sourceIndex <= sourceEndIndex))
                tiaIndex += 1;
        }
    }

    return result;
}


static void
TsLayout_performSubstitutions(TsLayout *layout)
{
    TsInt32 startIndex, endIndex, matchLength = 0, numCharsToCheck =0;
    TsLayoutOptions *options;
    TsInt32 index;
    TsTextProcessInfo *textInfoArray;
    TsSubstDict *substDict1;
    TsSubstDict *substDict2;
    TsSubstDict *substDictA;
    TsSubstDict *substDictB;
    TsInt32 suppressStart, suppressEnd;

    if(layout->chunkOfText.textInfoArray == NULL)
        return;

    startIndex = 0;
    endIndex = layout->chunkOfText.textInfoArrayLen - 1;

    if(endIndex < startIndex)
        return;

    options = layout->options;

    /* if any substitution dictionaries are enabled, do the substitutions */
    if(TsLayoutOptions_getSubstitutionsEnabled(options))
    {
        substDict1 = NULL;
        substDict2 = NULL;
        substDictA = NULL;
        substDictB = NULL;

        if(TsLayoutOptions_get1(options, TS_ENABLE_SUBSTITUTION_DICTIONARY_1))
            substDict1 = layout->control->substDict1;
        if(TsLayoutOptions_get1(options, TS_ENABLE_SUBSTITUTION_DICTIONARY_2))
            substDict2 = layout->control->substDict2;
        if(TsLayoutOptions_get1(options, TS_ENABLE_SUBSTITUTION_DICTIONARY_A))
            substDictA = options->substDictA;
        if(TsLayoutOptions_get1(options, TS_ENABLE_SUBSTITUTION_DICTIONARY_B))
            substDictB = options->substDictB;

        textInfoArray = layout->chunkOfText.textInfoArray;

        /*lint -e{850} */
        for(index = startIndex; index <= endIndex; index++)
        {
            /* let's see if we should suppress the substitutions */
            if(TsText_getSubstitutionSuppression(layout->source, textInfoArray[index].sourceIndex, &suppressStart, &suppressEnd))
            {
                /* we need to index to the end of the suppression range */
                while((textInfoArray[index].sourceIndex < suppressEnd)&& (index < endIndex))
                    index ++;
                continue;
            }
            /* Calculating numbers of chars to be checked for substitution */
            numCharsToCheck = MIN((suppressEnd-textInfoArray[index].sourceIndex), (endIndex-index));
            if((substDictB != NULL) && isMatchInDict(layout, substDictB, &textInfoArray[index], index, numCharsToCheck, &matchLength, TsTag_WsdB))
            {
                /* if a substitution is found, advance the index */
                index += matchLength;
                continue;
            }
            if((substDictA != NULL) && isMatchInDict(layout, substDictA, &textInfoArray[index], index, numCharsToCheck, &matchLength, TsTag_WsdA))
            {
                index += matchLength;
                continue;
            }
            if((substDict2 != NULL) && isMatchInDict(layout, substDict2, &textInfoArray[index], index, numCharsToCheck, &matchLength, TsTag_Wsd2))
            {
                index += matchLength;
                continue;
            }
            if((substDict1 != NULL) && isMatchInDict(layout, substDict1, &textInfoArray[index], index, numCharsToCheck, &matchLength, TsTag_Wsd1))
            {
                index += matchLength;
            }
        }
    }
}


#ifndef TS_NO_BIDIRECTIONAL
static TsTextDirection
getBidiOverride(TS_CONST TsBidiTextObj *textObj, TsInt32 index)
{
    TsText *source;
    TsLength  sourceIndex;
    TsTextProcessInfo *textData;
    TsLayout *layout;
    TsUInt8WithRange *bidiOverride;

    textData = (TsTextProcessInfo *)textObj->text;
    layout = (TsLayout *)textObj->overrides;
    source = layout->source;
    bidiOverride = &layout->attribCache.bidiOverride;
    sourceIndex = textData[index].sourceIndex;

    if(TS_NOT_IN_RANGE(sourceIndex, bidiOverride->startIndex, bidiOverride->endIndex))
    {
        bidiOverride->value = (TsUInt8)TsText_getBiDiOverride(source, sourceIndex, &bidiOverride->startIndex, &bidiOverride->endIndex);
    }
    return (TsTextDirection) bidiOverride->value;
}
#endif /* TS_NO_BIDIRECTIONAL */

static void
setShaperOptionsFromLayoutOptions(TS_CONST TsLayout *layout)
{
    TsBool value;
    TsLineBreakModel lineBreakModel;
    TsUInt32 baseChar;
    TsTag defaultScript;

    value = TsLayoutOptions_get(layout->options, TS_DISABLE_BIDI);
    TsShaper_optionsSet(layout->shaper, TS_SHAPER_DISABLE_BIDI, value);

    value = TsLayoutOptions_get(layout->options, TS_DISABLE_COMPLEX_SHAPING);
    TsShaper_optionsSet(layout->shaper, TS_SHAPER_DISABLE_COMPLEX_SHAPING, value);

    value = TsLayoutOptions_get(layout->options, TS_DISABLE_OPENTYPE_LAYOUT);
    TsShaper_optionsSet(layout->shaper, TS_SHAPER_DISABLE_OPENTYPE_LAYOUT, value);

    value = TsLayoutOptions_get(layout->options, TS_DISABLE_MORX_LAYOUT);
    TsShaper_optionsSet(layout->shaper, TS_SHAPER_DISABLE_MORX_LAYOUT, value);

    value = TsLayoutOptions_get(layout->options, TS_DISABLE_KERX_LAYOUT);
    TsShaper_optionsSet(layout->shaper, TS_SHAPER_DISABLE_KERX_LAYOUT, value);

    value = TsLayoutOptions_get(layout->options, TS_DISABLE_THAI_LINE_BREAKING);
    TsShaper_optionsSet(layout->shaper, TS_SHAPER_DISABLE_THAI_LINE_BREAKING, value);

    value = TsLayoutOptions_get(layout->options, TS_ENABLE_KERNING);
    TsShaper_optionsSet(layout->shaper, TS_SHAPER_ENABLE_KERNING, value);

    lineBreakModel = TsLayoutOptions_getLineBreakModel(layout->options);
    TsShaper_optionsSetLineBreakModel(layout->shaper, lineBreakModel);

    baseChar = TsLayoutOptions_getBaseChar(layout->options);
    TsShaper_optionsSetBaseChar(layout->shaper, baseChar);

    defaultScript = TsLayoutOptions_getDefaultScript(layout->options);
    TsShaper_optionsSetDefaultScript(layout->shaper, defaultScript);
}

static TsResult
buildChunkOfTextForParagraph(TsLayout *layout, TsLayoutParagraph *paragraph)
{
    TsResult result;
    TsInt32 sourceStartIndex;
    TsInt32 sourceParaLength;
#ifndef TS_NO_BIDIRECTIONAL
    TsBool useBidi;

    useBidi = TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_BIDI);
#endif

    /* work on a paragraph at a time in chunkOfText */
    sourceStartIndex = paragraph->sourceStartIndex;
    sourceParaLength = paragraph->sourceLength;

    if(sourceParaLength > layout->chunkOfText.capacity)
    {
        /* Note: we really do want done()/init() here rather than grow()
                 because grow() would copy the values and we don't need
                 them, so don't waste time copying them. */
        TsShaperText_done(&layout->chunkOfText);
        result = TsShaperText_init(&layout->chunkOfText, sourceParaLength);
        TS_CHECK_RESULT(result);
    }

    /* build (and normalize to NFC, if enabled) the textInfoArray for chunkOfText */
    result = buildTextInfoArrayForRange(layout, sourceStartIndex, sourceParaLength);
    TS_CHECK_RESULT(result);

    if(layout->mode != TS_LAYOUT_MODE_STRING_BASED)
    {
        /* add any user-set inline images to the list */
        result = TsLayout_performUserSetSubstitutions(layout);
        TS_CHECK_RESULT(result);
    }

    /* perform emoticon/smiley/etc. substitutions */
    if(TsLayoutOptions_getSubstitutionsEnabled(layout->options) ||
       TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_SUBSTITUTIONS))
    {
        TsLayout_performSubstitutions(layout);
    }

     /* be sure to do this *before* any calls into TsShaper (including bidi) */
    if(layout->needToUpdateShaperOptions)
    {
        setShaperOptionsFromLayoutOptions(layout); 
        layout->needToUpdateShaperOptions = FALSE;
    }

#ifndef TS_NO_BIDIRECTIONAL
    if(useBidi && (layout->chunkOfText.textInfoArrayLen > 0))
    {
        TsTextDirection direction;

        /* assign the bidi levels to be used for bidi reordering of each line */
        /* be sure to do this *AFTER* substitutions have been done */

        TsShaper_bidiInit(layout->shaper);

        /* ToDo: move call to TsShaper_bidiSetOverride to happen in outermost loop, not every paragraph */
        result = TsShaper_bidiSetOverride(layout->shaper, getBidiOverride, layout);
        TS_CHECK_RESULT(result);

        direction = TsText_getTextDirection(layout->source, layout->chunkOfText.textInfoArray[0].sourceIndex, NULL, NULL);
        result = TsShaper_bidiSetLevels(layout->shaper, &layout->chunkOfText, 0, (layout->chunkOfText.textInfoArrayLen - 1), &paragraph->bidiBaseLevel, &paragraph->bidiNeededForPara, direction);
        TS_CHECK_RESULT(result);

        if(paragraph->bidiNeededForPara)
        {
            layout->bidiNeededForLayout = TRUE;
        }
    }
#endif

    /* mark text boundaries and shape text runs */
    result = TsLayout_markBoundariesAndShape(layout, sourceStartIndex + sourceParaLength - 1);
    TS_CHECK_RESULT(result);

    /* determine and store the glyph metrics (e.g. bounding box, advance width, etc.) for all glyphs */
    result = TsLayout_storeGlyphMetrics(layout);
    TS_CHECK_RESULT(result);

    /* set the paragraph's textInfoArray length (its TIA startIndex will have to be set later */
    paragraph->tiaLength = layout->chunkOfText.textInfoArrayLen;

    return TS_OK;
}

static TsResult
buildAndShapeTextInfoArray(TsLayout *layout)
{
    TsLayoutParagraph *pPara;
    TsInt32 numberOfParagraphs;
    TsResult result;
    TsInt32 currPara;
    TsInt32 sourceTextLength;

    sourceTextLength = TsText_length(layout->source);
    if(layout->fullText.textInfoArray == NULL)
    {
        result = TsShaperText_init(&layout->fullText, sourceTextLength);
        TS_CHECK_RESULT(result);
    } else
    {
        if(layout->fullText.capacity < sourceTextLength)
        {
            /* Note: we really do want done()/init() here rather than
                     grow() because grow() would copy the values and we
                     don't need them, so don't waste time copying them. */
            TsShaperText_done(&layout->fullText);
            result = TsShaperText_init(&layout->fullText, sourceTextLength);
            TS_CHECK_RESULT(result);
        }
        layout->fullText.textInfoArrayLen = 0;
    }

    numberOfParagraphs = TsDynamicArray_length(&layout->paragraphs);

    for(currPara = 0; currPara < numberOfParagraphs; currPara++)
    {
        pPara = TsDynamicArray_element(&layout->paragraphs, currPara);
        if(pPara != NULL)
        {
            /* build up the paragraph in chunkOfText */
            result = buildChunkOfTextForParagraph(layout, pPara);
            TS_CHECK_RESULT(result);

            /* now that chunkOfText is shaped, grown, etc., append it to fullText */
            result = appendChunkOfTextToFullText(layout, pPara);
            TS_CHECK_RESULT(result);
        }
    }

    if (((TsLayoutOptions_get2(layout->options, TS_REDUCE_MEMORY_USAGE))) && 
        (layout->chunkOfText.textInfoArray != NULL))
    {
        TS_SET_MEMSTR(layout->memMgr, "TsLayout_freeTextInfoArray (chunkOfText.textInfoArray)");
        TsMemMgr_free(layout->memMgr, layout->chunkOfText.textInfoArray);
        TS_CLEAR_MEMSTR(layout->memMgr);
        layout->chunkOfText.textInfoArray = NULL;
        layout->chunkOfText.textInfoArrayLen = 0;
        layout->chunkOfText.capacity = 0;
    }

    /* now that the normalization code and shaper code have done any necessary
       composition, decomposition, and local reordering, but before the BiDi
       algorithm does its line-by-line reordering:
       assign the logical order values to each character
    */
    recordLogicalOrder(layout);

#ifdef TS_LAYOUT_DEBUG_PARAGRAPHS
    printParagraphList(layout);
    checkParagraphList(layout);
#endif

    layout->isShaped = TRUE;
    layout->shapeBehavior = TS_SHAPE_NONE;

    return TS_OK;
}

static TsResult
removeRangeFromFullText(TsLayout *layout, TsInt32 tiaStartIndex, TsInt32 length)
{
    TsResult result;
    TsInt32 amountToMove;

    result = TS_OK;

    amountToMove = layout->fullText.textInfoArrayLen - (tiaStartIndex + length);

    if(amountToMove > 0) /* need this check in case of last paragraph */
    {
        TS_MEMMOVE(&layout->fullText.textInfoArray[tiaStartIndex],
            &layout->fullText.textInfoArray[tiaStartIndex + length],
            (amountToMove * sizeof(TsTextProcessInfo)));
    }
    layout->fullText.textInfoArrayLen -= length;

    return result;
}

static TsResult
removeParagraphFromFullText(TsLayout *layout, TsInt32 paraNum)
{
    TsResult result;
    TsLayoutParagraph *paragraph;

    result = TS_OK;

    paragraph = TsDynamicArray_element(&layout->paragraphs, paraNum);
    if(paragraph == NULL)
        return TS_ERR;
    removeRangeFromFullText(layout, paragraph->tiaStartIndex, paragraph->tiaLength);
    TsDynamicArray_remove(&layout->paragraphs, paraNum);

    return result;
}

static TsResult
insertParagraphRecord(TsLayout *layout, TsLayoutParagraph *paragraph, TsInt32 paraNum)
{
    TsInt32 numberOfParagraphs;

    numberOfParagraphs = TsDynamicArray_length(&layout->paragraphs);
    if(paraNum < numberOfParagraphs)
    {
        if(-1 == TsDynamicArray_insertBefore(&layout->paragraphs, paragraph, paraNum))
            return(TS_ERR_REALLOC_FAIL);
    } else
    {
        if(-1 == TsDynamicArray_append(&layout->paragraphs, paragraph))
            return(TS_ERR_REALLOC_FAIL);
    }

    return (TS_OK);
}

static TsResult
addParagraphToFullText(TsLayout *layout, TsInt32 paraNum)
{
    TsResult result;
    TsLayoutParagraph paragraph;

    /* build up the paragraph record (get source start & end indices) */
    result = buildParagraphRecord(layout, &paragraph, paraNum);
    TS_CHECK_RESULT(result);

    /* compose chunkOfText for paragraph */
    result = buildChunkOfTextForParagraph(layout, &paragraph);
    TS_CHECK_RESULT(result);

    /* insert chunkOfText into fullText */
    result = insertChunkOfTextIntoFullText(layout, &paragraph, paraNum);
    TS_CHECK_RESULT(result);

    if (((TsLayoutOptions_get2(layout->options, TS_REDUCE_MEMORY_USAGE))) && 
        (layout->chunkOfText.textInfoArray != NULL))
    {
        TS_SET_MEMSTR(layout->memMgr, "TsLayout_freeTextInfoArray (chunkOfText.textInfoArray)");
        TsMemMgr_free(layout->memMgr, layout->chunkOfText.textInfoArray);
        TS_CLEAR_MEMSTR(layout->memMgr);
        layout->chunkOfText.textInfoArray = NULL;
        layout->chunkOfText.textInfoArrayLen = 0;
        layout->chunkOfText.capacity = 0;
    }

    /* Note: need to do the following step last, or else get a new handle to the
             paragraph that is actually created in the paragraph list before
             modifying the data. */
    /* insert paragraph record into paragraph list */
    result = insertParagraphRecord(layout, &paragraph, paraNum);
    return result;
}

static TsResult
updateParagraphListSourceIndices(TsLayout *layout, TsInt32 firstParaNum, TsInt32 sourceIndexDelta)
{
    TsLayoutParagraph *pPara;
    TsInt32 numberOfParagraphs;
    TsInt32 currPara;

    layout->sourceIndexDelta = sourceIndexDelta;

    numberOfParagraphs = TsDynamicArray_length(&layout->paragraphs);
    for(currPara = firstParaNum; currPara < numberOfParagraphs; currPara++)
    {
        pPara = TsDynamicArray_element(&layout->paragraphs, currPara);
        if(pPara == NULL)
            return TS_ERR;

        pPara->sourceStartIndex += sourceIndexDelta;
        TS_ASSERT(pPara->sourceStartIndex > 0);
    }
    return TS_OK;
}

static TsResult
updateParagraphListTIAIndices(TsLayout *layout, TsInt32 firstParaNum)
{
    TsLayoutParagraph *pPara;
    TsInt32 numberOfParagraphs;
    TsInt32 currPara;
    TsInt32 tiaIndex;

    pPara = TsDynamicArray_element(&layout->paragraphs, (firstParaNum - 1));
    if(pPara == NULL)
        return TS_ERR;
    tiaIndex = pPara->tiaStartIndex + pPara->tiaLength;

    numberOfParagraphs = TsDynamicArray_length(&layout->paragraphs);
    for(currPara = firstParaNum; currPara < numberOfParagraphs; currPara++)
    {
        pPara = TsDynamicArray_element(&layout->paragraphs, currPara);
        if(pPara == NULL)
            return TS_ERR;


        if(currPara == firstParaNum)
        {
            layout->tiaIndexDelta = (tiaIndex - pPara->tiaStartIndex);
        }

        pPara->tiaStartIndex = tiaIndex;
        tiaIndex += pPara->tiaLength;
    }
    return TS_OK;
}

static TsResult
updateFullTextSourceIndices(TS_CONST TsLayout *layout, TsInt32 firstParaNum, TsInt32 sourceIndexDelta)
{
    /* Note: this routine must be called AFTER updateParagraphListTIAIndices()! */
    TsLayoutParagraph *pPara;
    TsInt32 tiaStartIndex;
    TsInt32 index;
    TsInt32 numberOfParagraphs;

    if(layout->fullText.textInfoArrayLen == 0)
        return TS_OK; /* we have nothing to do */

    numberOfParagraphs = TsDynamicArray_length(&layout->paragraphs);
    if(firstParaNum >= numberOfParagraphs)
        return TS_OK; /* we have nothing to do */

    pPara = TsDynamicArray_element(&layout->paragraphs, firstParaNum);
    if(pPara == NULL)
        return TS_ERR;
    tiaStartIndex = pPara->tiaStartIndex;
    for(index = tiaStartIndex; index < layout->fullText.textInfoArrayLen; index ++)
    {
        layout->fullText.textInfoArray[index].sourceIndex += sourceIndexDelta;
    }
    return TS_OK;
}

#if 0
static TsResult
updateDisplayListIndices(TsLayout *layout, TsInt32 firstParaNum, TsInt32 sourceIndexDelta)
{
    /* Note: this routine must be called AFTER updateParagraphListTIAIndices()! */
    TsLayoutParagraph *pPara;
    TsInt32 tiaStartIndex;
    TsInt32 index;
    TsInt32 numberOfParagraphs;

    if(layout->fullText.textInfoArrayLen == 0)
        return TS_OK; /* we have nothing to do */

    if(layout->isLaidOut == FALSE)
        return TS_OK; /* we're not going to reuse the laid out lines, so don't bother updating them */
    TODO need tiaIndexDelta, see updateParagraphListTIAIndices -- could figure out delta in there?
}
#endif

static TsResult
updateRelayoutRange(TsLayout *layout, TsInt32 firstParaNum, TsInt32 lastParaNum)
{
    TsLayoutParagraph *pPara;
    TsInt32 paraNum;

    for(paraNum = firstParaNum; paraNum <= lastParaNum; paraNum++)
    {
        pPara = TsDynamicArray_element(&layout->paragraphs, paraNum);
        if(pPara == NULL)
            return TS_ERR;

        layout->relayoutRange.startIndex = MIN(layout->relayoutRange.startIndex, pPara->tiaStartIndex);
        layout->relayoutRange.endIndex = MAX(layout->relayoutRange.endIndex, ((pPara->tiaStartIndex + pPara->tiaLength) - 1));
    }
    return TS_OK;
}


static TsResult
reshapeAfterRemoval(TsLayout *layout)
{
    TsResult result;
    TsInt32  sourceStartIndex;
    TsInt32  sourceLength;
    TsInt32  firstParaNum;
    TsInt32  lastParaNum;
    TsInt32  paraNum;

    sourceStartIndex = layout->shapeMessageData.index;  /* point of removal */
    sourceLength     = layout->shapeMessageData.length; /* amount removed */

    if(sourceStartIndex <= 0)
        sourceStartIndex = 0;

    /* remove from fullText the old paragraph(s) affected by the removal */
    firstParaNum = TsLayout_findParagraphNumberForSourceIndex(layout, sourceStartIndex);

    lastParaNum  = TsLayout_findParagraphNumberForSourceIndex(layout, sourceStartIndex + sourceLength);
    if((firstParaNum == -1) || (lastParaNum == -1))
        return TS_ERR;

    for(paraNum = lastParaNum; paraNum >= firstParaNum; paraNum--)
    {
        /* remove the paragraph from fullText */
        result = removeParagraphFromFullText(layout, paraNum);
        TS_CHECK_RESULT(result);
    }

    if(0 == TsText_length(layout->source))
    {
        /* the text object is now empty, so no paragraphs to insert. */
        return TS_OK;
    }

    /* recompose and insert into fullText the affected paragraph left after the removal */
    paraNum = TsText_getParagraph(layout->source, sourceStartIndex);
    result = addParagraphToFullText(layout, paraNum);
    TS_CHECK_RESULT(result);

    /* update the logical orders in fullText */
    recordLogicalOrder(layout);

    /* update source indices in paragraphs list */
    result = updateParagraphListSourceIndices(layout, (paraNum + 1), -sourceLength);
    TS_CHECK_RESULT(result);

    /* update textInfoArray indices in paragraphs list */
    result = updateParagraphListTIAIndices(layout, (paraNum + 1));
    TS_CHECK_RESULT(result);

    /* update source indices in fullText.textInfoArray */
    result = updateFullTextSourceIndices(layout, (paraNum + 1), -sourceLength);
    TS_CHECK_RESULT(result);

    /* update the range that needs to have its layout recalculated */
    result = updateRelayoutRange(layout, paraNum, paraNum);
    TS_CHECK_RESULT(result);

    layout->isShaped = TRUE;
    layout->shapeBehavior = TS_SHAPE_NONE;

#ifdef TS_LAYOUT_DEBUG_PARAGRAPHS
    printParagraphList(layout);
    checkParagraphList(layout);
#endif

    return result;
}

static TsResult
reshapeAfterInsert(TsLayout *layout)
{
    TsResult result;
    TsInt32  sourceStartIndex;
    TsInt32  sourceLength;
    TsInt32  firstParaNum;
    TsInt32  lastParaNum;
    TsInt32  paraNum;

    sourceStartIndex = layout->shapeMessageData.index;  /* point of insertion */
    sourceLength     = layout->shapeMessageData.length; /* amount inserted */

    /* remove from fullText the old paragraph(s) affected by the removal */
    firstParaNum = TsLayout_findParagraphNumberForSourceIndex(layout, sourceStartIndex); /* old paragraph */
    lastParaNum  = firstParaNum; /* should only need to remove one paragraph unless CR/LF caused merge */

    /* if an LF was inserted after a CR, need to merge it into the previous paragraph */
    if((sourceStartIndex > 0) &&
       (TsText_getChar(layout->source, sourceStartIndex)     == TS_CHAR_LF) &&
       (TsText_getChar(layout->source, sourceStartIndex - 1) == TS_CHAR_CR))
    {
        firstParaNum -= 1;
    }

    if((firstParaNum < 0) || (lastParaNum < 0))
        return TS_ERR;

    for(paraNum = lastParaNum; paraNum >= firstParaNum; paraNum--)
    {
        /* remove the paragraph from fullText */
        result = removeParagraphFromFullText(layout, paraNum);
        TS_CHECK_RESULT(result);
    }

    /* recompose and insert into fullText the paragraph(s) directly affected by the insertion */
    firstParaNum = TsText_getParagraph(layout->source, sourceStartIndex);
    lastParaNum =  TsText_getParagraph(layout->source, sourceStartIndex + sourceLength);
    for(paraNum = firstParaNum; paraNum <= lastParaNum; paraNum++)
    {
        result = addParagraphToFullText(layout, paraNum);
        TS_CHECK_RESULT(result);
    }
    /* update the logical orders in fullText */
    recordLogicalOrder(layout);

    /* update source indices in paragraphs list */
    result = updateParagraphListSourceIndices(layout, (lastParaNum + 1), sourceLength);
    TS_CHECK_RESULT(result);

    /* update textInfoArray indices in paragraphs list */
    result = updateParagraphListTIAIndices(layout, (lastParaNum + 1));
    TS_CHECK_RESULT(result);

    /* update source indices in fullText.textInfoArray */
    result = updateFullTextSourceIndices(layout, (lastParaNum + 1), sourceLength);
    TS_CHECK_RESULT(result);

    /* update the range that needs to have its layout recalculated */
    result = updateRelayoutRange(layout, firstParaNum, lastParaNum);
    TS_CHECK_RESULT(result);

    layout->isShaped = TRUE;
    layout->shapeBehavior = TS_SHAPE_NONE;

#ifdef TS_LAYOUT_DEBUG_PARAGRAPHS
    printParagraphList(layout);
    checkParagraphList(layout);
#endif

    return result;
}

static TsResult
relayoutAfterAttribChange(TsLayout *layout)
{
    TsResult result;
    TsInt32  sourceStartIndex;
    TsInt32  sourceLength;
    TsInt32  firstParaNum;
    TsInt32  lastParaNum;

    sourceStartIndex = layout->shapeMessageData.index;  /* point of attribute change */
    sourceLength     = layout->shapeMessageData.length; /* length of attribute change */

    if(sourceStartIndex <= 0)
        sourceStartIndex = 0;

    /* remove from fullText the old paragraph(s) directly affected by the attribute change */
    firstParaNum = TsLayout_findParagraphNumberForSourceIndex(layout, sourceStartIndex);

    lastParaNum  = TsLayout_findParagraphNumberForSourceIndex(layout, sourceStartIndex + sourceLength);
    if((firstParaNum == -1) || (lastParaNum == -1))
        return TS_ERR;

    /* update the range that needs to have its layout recalculated */
    result = updateRelayoutRange(layout, firstParaNum, lastParaNum);
    TS_CHECK_RESULT(result);

    layout->isShaped = TRUE;
    layout->shapeBehavior = TS_SHAPE_NONE;

#ifdef TS_LAYOUT_DEBUG_PARAGRAPHS
    printParagraphList(layout);
    checkParagraphList(layout);
#endif


    return result;
}

static TsResult
reshapeAfterAttribChange(TsLayout *layout)
{
    TsResult result;
    TsInt32  sourceStartIndex;
    TsInt32  sourceLength;
    TsInt32  firstParaNum;
    TsInt32  lastParaNum;
    TsInt32  paraNum;

    sourceStartIndex = layout->shapeMessageData.index;  /* point of attribute change */
    sourceLength     = layout->shapeMessageData.length; /* length of attribute change */

    if(sourceStartIndex <= 0)
        sourceStartIndex = 0;

    /* remove from fullText the old paragraph(s) directly affected by the attribute change */
    firstParaNum = TsLayout_findParagraphNumberForSourceIndex(layout, sourceStartIndex);

    lastParaNum  = TsLayout_findParagraphNumberForSourceIndex(layout, sourceStartIndex + sourceLength);
    if((firstParaNum == -1) || (lastParaNum == -1))
        return TS_ERR;

    for(paraNum = lastParaNum; paraNum >= firstParaNum; paraNum--)
    {
        /* remove the paragraph from fullText */
        result = removeParagraphFromFullText(layout, paraNum);
        TS_CHECK_RESULT(result);
    }

    /* recompose and insert into fullText the paragraph(s) directly affected by the attribute change */
    firstParaNum = TsText_getParagraph(layout->source, sourceStartIndex);
    lastParaNum =  TsText_getParagraph(layout->source, sourceStartIndex + sourceLength);
    for(paraNum = firstParaNum; paraNum <= lastParaNum; paraNum++)
    {
        result = addParagraphToFullText(layout, paraNum);
        TS_CHECK_RESULT(result);
    }

    /* update the logical orders in fullText */
    recordLogicalOrder(layout);

    /* update textInfoArray indices in paragraphs list */
    result = updateParagraphListTIAIndices(layout, (lastParaNum + 1));
    TS_CHECK_RESULT(result);

    /* update the range that needs to have its layout recalculated */
    result = updateRelayoutRange(layout, firstParaNum, lastParaNum);
    TS_CHECK_RESULT(result);

    layout->isShaped = TRUE;
    layout->shapeBehavior = TS_SHAPE_NONE;

#ifdef TS_LAYOUT_DEBUG_PARAGRAPHS
    printParagraphList(layout);
    checkParagraphList(layout);
#endif

    return result;
}

static void
incrementInlineImageInUseCount(TS_CONST TsLayout *layout, TsUInt32 imageHandle)
{
    TsInlineImageRecord *imageRecord;
    TsInt32 i;
    TsInt32 numRecords;

    numRecords = TsDynamicArray_length(&layout->inlineImages);
    if(numRecords == 0)
        return;

    for(i = 0; i < numRecords; i++)
    {
        imageRecord = TsDynamicArray_element(&layout->inlineImages, i);
        if(imageRecord == NULL)
            continue;
        if(imageRecord->imageHandle == imageHandle)
        {
            imageRecord->handlesInUse += 1;
        }
    }
}

static void
TsLayout_updateInlineImageData(TsLayout *layout)
{
    TsInt32 index;
    TsInlineImageData *imgData;

    index = TsDynamicArray_length(&layout->inlineImageData);
    if(0 == index)
        return;

    if(layout->shapeBehavior == TS_SHAPE_NONE)
    {
        /* do not alter the image list */
        return;
    }
    else if(layout->shapeBehavior == TS_SHAPE_ALL)
    {
        /* remove everything from the list */
        TsDynamicArray_clear(&layout->inlineImageData);
    }
    else if(layout->shapeBehavior == TS_SHAPE_AFTER_INSERT)
    {
        TsInt32 startPara, endPara;
        TsInt32 startBegin, dontcare, endEnd;

        /* determine the paragraphs that are going to be reshaped */
        startPara = TsText_getParagraph(layout->source, layout->shapeMessageData.index);
        endPara = TsText_getParagraph(layout->source, layout->shapeMessageData.index + layout->shapeMessageData.length);

        /* determine the start, end indicies of these paragraphs */
        TsText_getParagraphRange(layout->source, startPara, &startBegin, &dontcare);
        TsText_getParagraphRange(layout->source, endPara, &dontcare, &endEnd);

        while(--index >= 0)
        {
            imgData = TsDynamicArray_element(&layout->inlineImageData, index);
            if((imgData == NULL) || (imgData->index < startBegin))
                break;

            if(imgData->index <= endEnd-layout->shapeMessageData.length)
            {   /* remove entries that have indicies within the range to be reshaped */
                TsDynamicArray_remove(&layout->inlineImageData, index);
            }
            else
            {   /* shift the index of any entries beyond where the insertion/removal happened */
                imgData->index += layout->shapeMessageData.length;
            }
        }
    }
    else if(layout->shapeBehavior == TS_SHAPE_AFTER_REMOVAL)
    {
        TsInt32 para, start, end;
        TsInt32 lastIndexToRemove;

        /* determine the paragraph that are going to be reshaped */
        para = TsText_getParagraph(layout->source, layout->shapeMessageData.index);

        /* determine the start, end indicies of this paragraph */
        TsText_getParagraphRange(layout->source, para, &start, &end);

        /*inline images' indices don't get length subtracted from them until later in the routine, hence the need to remove all images with (old) indices up to end + length.*/
        lastIndexToRemove = end + layout->shapeMessageData.length;

        while(--index >= 0)
        {
            imgData = TsDynamicArray_element(&layout->inlineImageData, index);
            if((imgData == NULL) || (imgData->index < start))
                break;

            if(imgData->index <= lastIndexToRemove)
            {   /* remove entries that have indicies within the range to be reshaped or was removed */
                TsDynamicArray_remove(&layout->inlineImageData, index);
            }
            else
            {   /* shift the index of any entries beyond where the insertion/removal happened */
                imgData->index -=layout->shapeMessageData.length;
            }
        }
    }
    else if(layout->shapeBehavior == TS_SHAPE_AFTER_ATTRIB_CHANGE)
    {
        /* attribute changed -- remove the entries that are in the range that was affected
           since the attribute that changed could be the fact that an index has an image */
        /* shift the indicies of the entrys which are after the insertion */
        TsInt32 firstPara, lastPara, start, end;

        /* determine the paragraph that are going to be re-layout */
        firstPara = TsText_getParagraph(layout->source, layout->shapeMessageData.index);
        lastPara = TsText_getParagraph(layout->source, layout->shapeMessageData.index + layout->shapeMessageData.length);

        if(firstPara == lastPara) {
            TsText_getParagraphRange(layout->source, firstPara, &start, &end);
        } else {
            TsInt32 tmp;
            TsText_getParagraphRange(layout->source, firstPara, &start, &tmp);
            TsText_getParagraphRange(layout->source, lastPara, &tmp, &end);
        }

        while(--index >= 0)
        {
            imgData = TsDynamicArray_element(&layout->inlineImageData, index);
            if((imgData == NULL) || (imgData->index < start) || (imgData->index > end))
                continue;
            TsDynamicArray_remove(&layout->inlineImageData, index);
        }
    }
    /* Note: do nothing for TS_LAYOUT_AFTER_ATTRIB_CHANGE */
}

static void
releaseUnusedInlineImages(TsLayout *layout)
{
    TsResult result;
    TsInt32 i, numRecords;
    TsInt32 sourceIndex, sourceEndIndex;
    TsUInt32 imageHandle;
    TsInlineImageRecord *imageRecord;

    /* always clear any inline images generated by dictionaries earlier
    before processing the text again to prevent old images from lingering in
    the text */
    if (layout->shapeBehavior != TS_SHAPE_NONE)
        TsLayout_updateInlineImageData(layout);

    /* if we don't have a releaseInlineImage() callback, there's nothing we can do here */
    if(layout->inlineImageCallbacks.releaseInlineImage == NULL)
        return;

    /* reset inUse counts to zero */
    numRecords = TsDynamicArray_length(&layout->inlineImages);
    if(numRecords == 0)
        return;

    for(i = 0; i < numRecords; i++)
    {
        imageRecord = TsDynamicArray_element(&layout->inlineImages, i);
        if(imageRecord == NULL)
            continue;
        imageRecord->handlesInUse = 0;
    }

    sourceIndex = 0;
    sourceEndIndex = TsText_length(layout->source) - 1;

    /* count actual use */
    while(sourceIndex <= sourceEndIndex)
    {
        /* Note: do not range check, because we want to count each instance! */
        result = TsLayout_getInlineImageHandle(layout, sourceIndex, NULL, NULL, &imageHandle);
        if(TS_OK == result)
            incrementInlineImageInUseCount(layout, imageHandle);

        sourceIndex += 1;
    }

    /* free unused handles */
    for(i = 0; i < numRecords; i++)
    {
        imageRecord = TsDynamicArray_element(&layout->inlineImages, i);
        if(imageRecord == NULL)
            continue;
        while(imageRecord->handlesAvailable > imageRecord->handlesInUse)
        {
            (void)layout->inlineImageCallbacks.releaseInlineImage(layout->inlineImageCallbacks.view,imageRecord->imageHandle);
            imageRecord->handlesAvailable -= 1;
        }
    }
}

static void
updateProperties(TsLayout *layout)
{
    /* note: layout level properties that are specific to string
             based layout must have been set prior to calling this function */
    if(layout->mode != TS_LAYOUT_MODE_STRING_BASED)
        layout->properties = 0;

    layout->properties |= TsText_getProperties(layout->source);

    /* check for DPS -
       DPS will be applied if the string needs it, the layout option to disable DPS has
       not been set, and the text is not rotated */
    if(TS_GET_FLAG(layout->properties, TS_LAYOUT_TEXT_NEEDS_DPS) &&
        (FALSE == TsLayoutOptions_get1(layout->options, TS_DISABLE_DIACRITICS_POSITIONING)) &&
        (FALSE == TS_GET_FLAG(layout->properties, TS_LAYOUT_IS_ROTATED)))
        TS_SET_FLAG(layout->properties, TS_LAYOUT_NEEDS_DPS);
    else
        TS_CLEAR_FLAG(layout->properties, TS_LAYOUT_NEEDS_DPS);

    /* check for Bidi -
       Bidi algorithms will applied if the layout option to disable bidi has not
       been set, and either the string needs it, or a text attribute that causes bidi to be
       needed has been set */
#ifndef TS_NO_BIDIRECTIONAL
    if(TS_OK_TO_USE_BIDI(layout))
    {
        if(TS_GET_FLAG(layout->properties, TS_LAYOUT_TEXT_NEEDS_BIDI))
        {
            TS_SET_FLAG(layout->properties, TS_LAYOUT_NEEDS_BIDI);
        }
        else
        {
            TsBool bidiNeeded;
            TsInt32 i, start, end, len;

            bidiNeeded = FALSE;
            i = 0;
            len = TsText_length(layout->source);
            while(i < len)
            {
                if(TsText_getBiDiOverride(layout->source, i, &start, &end) != TS_NEUTRAL_DIRECTION)
                {
                    bidiNeeded = TRUE;
                    break;
                }
                i = end+1;
            }
            if(!bidiNeeded)
            {
                i = 0;
                while(i < len)
                {
                    if(TsText_getTextDirection(layout->source, i, &start, &end) != TS_NEUTRAL_DIRECTION)
                    {
                        bidiNeeded = TRUE;
                        break;
                    }
                    i = end+1;
                }
            }

            if(bidiNeeded)
                TS_SET_FLAG(layout->properties, TS_LAYOUT_NEEDS_BIDI);
        }
    }
#endif

    /* Check options for forced algorithms */
    if (TsLayoutOptions_get1(layout->options, TS_FORCE_NFC))
        TS_SET_FLAG(layout->properties, TS_LAYOUT_NEEDS_NFC);
    if (TsLayoutOptions_get1(layout->options, TS_FORCE_FULL_SHAPING))
        TS_SET_FLAG(layout->properties, TS_LAYOUT_NEEDS_SHAPING);
}

static void
initCommon(TsLayout *layout)
{
    TsLayout_initAttribCache(layout);

    layout->minLogicalOrder = layout->fullText.textInfoArrayLen;
    layout->maxLogicalOrder = 0;
    layout->maxSourceIndex = 0;
    layout->maxSourceIndexUsed = 0;

    layout->displayListLength = 0;
    layout->numLines = 0;
    /* don't clear layout->prevNumLines */
    /* don't clear layout->prevDisplayListLength */
    layout->numCharsComposed = 0;

    updateProperties(layout);

    releaseUnusedInlineImages(layout);
}

static TsResult
initLayout(TsLayout *layout)
{
    TsResult result;

    initCommon(layout);

    result = verifyFontStyleSet(layout);
    TS_CHECK_RESULT(result);

    /* reset the cached carets */
    TsCaret_setInvalidCaret(&layout->cache);
    TsCaret_setInvalidCaret(&layout->mark);
    TsCaret_setInvalidCaret(&layout->point);

    /* TS_PRINTF_DEBUG(("shapeBehavior: %d\n", layout->shapeBehavior)); */

    /* ensure a full shaping and layout if we don't have a paragraph list yet */
    if(TsDynamicArray_length(&layout->paragraphs) == 0)
    {
        layout->shapeBehavior = TS_SHAPE_ALL;
        layout->isShaped = FALSE;
        layout->isLaidOut = FALSE;
    }

    layout->relayoutRange.startIndex = TS_END_OF_TEXT;
    layout->relayoutRange.endIndex = TS_START_OF_TEXT;
    layout->tiaIndexDelta = 0;
    layout->sourceIndexDelta = 0;

    if((layout->isShaped == FALSE) || (layout->shapeBehavior != TS_SHAPE_NONE))
    {
        switch(layout->shapeBehavior)
        {
            case TS_SHAPE_AFTER_REMOVAL:
                result = reshapeAfterRemoval(layout);           TS_CHECK_RESULT(result);
                break;
            case TS_SHAPE_AFTER_INSERT:
                result = reshapeAfterInsert(layout);            TS_CHECK_RESULT(result);
                break;
            case TS_SHAPE_AFTER_ATTRIB_CHANGE:
                result = reshapeAfterAttribChange(layout);      TS_CHECK_RESULT(result);
                break;
            case TS_LAYOUT_AFTER_ATTRIB_CHANGE:
                result = relayoutAfterAttribChange(layout);      TS_CHECK_RESULT(result);
                break;
            case TS_SHAPE_ALL:
                result = buildParagraphList(layout);            TS_CHECK_RESULT(result);
                result = buildAndShapeTextInfoArray(layout);    TS_CHECK_RESULT(result);
                layout->relayoutRange.startIndex = TS_START_OF_TEXT;
                layout->relayoutRange.endIndex = TS_END_OF_TEXT;
                break;
            case TS_SHAPE_NONE:
            default:
                break;
        }
    }

    if(!((layout->mode == TS_LAYOUT_MODE_STRING_BASED) && (layout->subMode == TS_LAYOUT_SUBMODE_GET_WIDTH_ONLY)))
    {
        result = allocDisplayListMemory(layout);
    }

    /* TS_PRINTF_DEBUG(("relayout range: %ld to %ld\n", layout->relayoutRange.startIndex, layout->relayoutRange.endIndex)); */
#ifdef TS_DEBUG_ALIGNMENT
    printAlignments(layout);
#endif
    return result;
}

static TsResult
initLayoutStringBased(TsLayout *layout)
{
    TsResult result;

    layout->isShaped = FALSE;
    layout->shapeBehavior = TS_SHAPE_ALL;
    layout->isLaidOut = FALSE;

    initCommon(layout);

    /* Always do TS_SHAPE_ALL */
    result = buildParagraphList(layout);
    TS_CHECK_RESULT(result);

    result = buildAndShapeTextInfoArray(layout);
    TS_CHECK_RESULT(result);

    if(layout->subMode != TS_LAYOUT_SUBMODE_GET_WIDTH_ONLY)
    {
        result = allocDisplayListMemory(layout);
    }

    return result;
}

#ifndef TS_NO_BIDIRECTIONAL

static TsResult
backupCurrentLine(TsLayout *layout)
{
    TsInt32 length;
    TsLineCompParams *lineCompParams;

    lineCompParams = &layout->lineCompParams;

    length = (1 + lineCompParams->endIndex - lineCompParams->startIndex);
    if(length > 0)
    {
        if(layout->chunkOfText.capacity < length)
        {
            TsResult result;

            /* Note: we really do want done()/init() here rather than
                     grow() because grow() would copy the values and we
                     don't need them, so don't waste time copying them. */
            TsShaperText_done(&layout->chunkOfText);
            result = TsShaperText_init(&layout->chunkOfText, length);
            TS_CHECK_RESULT(result);
        }
        TS_MEMCPY(&layout->chunkOfText.textInfoArray[0],
                  &layout->fullText.textInfoArray[lineCompParams->startIndex],
                  (length * sizeof(TsTextProcessInfo)));
        layout->chunkOfText.textInfoArrayLen = length;
    } else
    {
        layout->chunkOfText.textInfoArrayLen = 0;
    }

    return (TS_OK);
}

static void
restoreCurrentLine(TsLayout *layout)
{
    TsInt32 length;
    TsLineCompParams *lineCompParams;

    lineCompParams = &layout->lineCompParams;
    if(layout->chunkOfText.textInfoArray != NULL)
        length = layout->chunkOfText.textInfoArrayLen;
    else
        length = 0;

    if(length > 0)
    {
        TS_MEMCPY(&layout->fullText.textInfoArray[lineCompParams->startIndex],
                  &layout->chunkOfText.textInfoArray[0],
                  (length * sizeof(TsTextProcessInfo)));
    }
}

#endif /* TS_NO_BIDIRECTIONAL */

static TsResult
reuseBlankLineAtEndOfLayout(TsLayout *layout, TS_CONST TsDisplayListLineEntry *prevLineEntry)
{
    TsDisplayListLineEntry *lineEntry;
    TsResult result;
    TsInt32 tempX;
    TsFixed firstLineIndent;
    TsFixed leftIndent;
    TsFixed rightIndent;
    TsTextDirection direction;

    result = TsLayout_getLineEntry(layout, layout->lineCompParams.lineSegmentNumber + 1, &lineEntry);
    TS_CHECK_RESULT(result);

    layout->numLines = MAX(layout->numLines, (layout->lineCompParams.lineSegmentNumber + 2));

    /* TS_PRINTF(("recreating blank line at end of layout -- line %ld\n", (layout->numLines - 1))); */

    /* zero out everything, only explicitly set the things that need to be non-zero */
    TS_MEMSET(lineEntry, 0, sizeof(TsDisplayListLineEntry));

    lineEntry->alignment                    = TsText_getAlignment(layout->source, layout->maxSourceIndex + 1, NULL, NULL);
    lineEntry->bidiBaseLevel                = prevLineEntry->bidiBaseLevel;
    lineEntry->compositionWidth             = prevLineEntry->originalCompositionWidth;
    lineEntry->containerIndex               = prevLineEntry->containerIndex;
    lineEntry->endIndex                     = prevLineEntry->endIndex;
    lineEntry->minLogicalOrder              = prevLineEntry->maxLogicalOrder;
    lineEntry->maxLogicalOrder              = prevLineEntry->maxLogicalOrder;
    lineEntry->minSourceIndex               = prevLineEntry->maxSourceIndex;
    lineEntry->maxSourceIndex               = lineEntry->minSourceIndex - 1; /* so length = 1 + max - min == 0 */
    lineEntry->originalCompositionWidth     = prevLineEntry->originalCompositionWidth;
    lineEntry->startIndex                   = prevLineEntry->endIndex;

    lineEntry->glyphIndex                   = layout->displayListLength;

    lineEntry->absLineOrigin.x              = prevLineEntry->absLineOrigin.x;
    lineEntry->absLineOrigin.y              = prevLineEntry->absLineOrigin.y + prevLineEntry->advanceBox.y2;
    lineEntry->relLineOrigin.x              = prevLineEntry->relLineOrigin.x;
    lineEntry->relLineOrigin.y              = prevLineEntry->relLineOrigin.y + prevLineEntry->advanceBox.y2;
    lineEntry->advanceBox.y2                = prevLineEntry->advanceBox.y2;
    lineEntry->boundingBox.y2               = prevLineEntry->boundingBox.y2;
    lineEntry->alignmentBox.y2              = prevLineEntry->alignmentBox.y2;

    lineEntry->baseline                     = prevLineEntry->baseline;
    lineEntry->top                          = prevLineEntry->top;
    lineEntry->bottom                       = prevLineEntry->bottom;

    firstLineIndent = TsText_getIndent(layout->source, layout->maxSourceIndex + 1, NULL, NULL);

    if((lineEntry->alignment == TS_ALIGN_DYNAMIC) ||
        (lineEntry->alignment == TS_ALIGN_OPPOSITE))
    {
        direction = TsText_getTextDirection(layout->source, layout->maxSourceIndex + 1, NULL, NULL);
        if((direction == TS_LTR_DIRECTION) || (direction == TS_NEUTRAL_DIRECTION))
        {
            if(lineEntry->alignment == TS_ALIGN_OPPOSITE)
                lineEntry->alignment = TS_ALIGN_RIGHT;
            else
                lineEntry->alignment = TS_ALIGN_LEFT;
        } else
        {
            if(lineEntry->alignment == TS_ALIGN_OPPOSITE)
                lineEntry->alignment = TS_ALIGN_LEFT;
            else
                lineEntry->alignment = TS_ALIGN_RIGHT;
        }
    }

    switch(lineEntry->alignment)
    {
        case TS_ALIGN_LEFT:
            leftIndent = TsText_getLeftIndent(layout->source, layout->maxSourceIndex + 1, NULL, NULL) + firstLineIndent;
            tempX = TsFixed_round(leftIndent);
            lineEntry->advanceBox.x1 = lineEntry->advanceBox.x2 = tempX;
            lineEntry->boundingBox.x1 = lineEntry->boundingBox.x2 = tempX;
            lineEntry->alignmentBox.x1 = lineEntry->alignmentBox.x2 = tempX;
            break;
        case TS_ALIGN_CENTER:
                leftIndent = TsText_getLeftIndent(layout->source, layout->maxSourceIndex + 1, NULL, NULL) + firstLineIndent;
                rightIndent = TsText_getRightIndent(layout->source, layout->maxSourceIndex + 1, NULL, NULL) + firstLineIndent;
                tempX = TsFixed_round(leftIndent + rightIndent);
                tempX = TsFixed_round(leftIndent) + TS_INT32_DIV2(lineEntry->originalCompositionWidth - tempX);
                lineEntry->advanceBox.x1 = lineEntry->advanceBox.x2 = tempX;
                lineEntry->boundingBox.x1 = lineEntry->boundingBox.x2 = tempX;
                lineEntry->alignmentBox.x1 = lineEntry->alignmentBox.x2 = tempX;
            break;
        case TS_ALIGN_RIGHT:
            rightIndent = TsText_getRightIndent(layout->source, layout->maxSourceIndex + 1, NULL, NULL) + firstLineIndent;
            tempX = lineEntry->originalCompositionWidth - TsFixed_round(rightIndent);
            lineEntry->advanceBox.x1 = lineEntry->advanceBox.x2 = tempX;
            lineEntry->boundingBox.x1 = lineEntry->boundingBox.x2 = tempX;
            lineEntry->alignmentBox.x1 = lineEntry->alignmentBox.x2 = tempX;
            break;
        default:
            break;
    }
    return result;
}

static TsResult
reuseLine(TsLayout *layout, TsDisplayListLineEntry *lineEntry)
{
    TsResult result;

    TS_ASSERT(layout->lineCompParams.startIndex == lineEntry->startIndex);

    layout->lineCompParams.endIndex = lineEntry->endIndex;
    layout->numLines = MAX(layout->numLines, (layout->lineCompParams.lineSegmentNumber + 1));

    if(lineEntry->minLogicalOrder < layout->minLogicalOrder)
        layout->minLogicalOrder = lineEntry->minLogicalOrder;
    if(lineEntry->maxLogicalOrder > layout->maxLogicalOrder)
        layout->maxLogicalOrder = lineEntry->maxLogicalOrder;
    if(lineEntry->maxSourceIndex > layout->maxSourceIndex)
    {
        layout->maxSourceIndex = lineEntry->maxSourceIndex;
        layout->maxSourceIndexUsed = lineEntry->maxSourceIndex;
    }
    layout->displayListLength = lineEntry->glyphIndex + lineEntry->lineLength;

    lineEntry->relLineOrigin = layout->lineCompParams.lineOrigin;

    /* handle case of this being the last populated line and ending with a linefeed -> need to add an extra blank line */
    if((layout->lineCompParams.endIndex == (layout->fullText.textInfoArrayLen - 1)) &&
       ((layout->fullText.textInfoArray[layout->lineCompParams.endIndex].boundaryFlags & TS_LINE_BOUNDARY_AND_NEW_LINE) != 0) &&
       TsLayout_okToInsertBlankLine(layout))
    {
        result = reuseBlankLineAtEndOfLayout(layout, lineEntry);
        TS_CHECK_RESULT(result);
    }

    return TS_OK;
}

static TsResult
reusePreChangeLine(TsLayout *layout, TsDisplayListLineEntry *lineEntry)
{
    TsResult result;

    /* TS_PRINTF(("reusing pre-change line %ld\n", layout->lineCompParams.lineSegmentNumber)); */

    result = reuseLine(layout, lineEntry);
    TS_CHECK_RESULT(result);

    return TS_OK;
}

static TsResult
reusePostChangeLine(TsLayout *layout, TsDisplayListLineEntry *lineEntry)
{
    TsResult result;
    TsDisplayListLineEntry *tempLineEntry;
    TsDisplayListLineEntry *prevLineEntry;
    TsInt32 glyphsNeeded;


    /* TS_PRINTF(("reusing post-change line %ld\n", layout->lineCompParams.lineSegmentNumber)); */

    if(layout->lineCompParams.lineSegmentNumber == 0)
    {
        TS_ASSERT(0);
        return TS_ERR; /* should never get here */
    }


    if((layout->dListBackup.restoredBackedupLines == FALSE) &&
      (layout->lineCompParams.startIndex == layout->relayoutRange.endIndex + 1))
    {
        /* restore all the lines and the glyphs */

        /* this get will trigger growth of layout->displayListLines if it doesn't have enough lines */
        /* IDEA: replace with a call to TsLayout_growDisplayListLinesMemory (need to write it first) */
        result = TsLayout_getLineEntry(layout, layout->lineCompParams.lineSegmentNumber + layout->dListBackup.numLines, &tempLineEntry);
        TS_CHECK_RESULT(result);

        /* refresh our pointer to the current line because the array may have grown */
        result = TsLayout_getLineEntry(layout, layout->lineCompParams.lineSegmentNumber, &lineEntry);
        TS_CHECK_RESULT(result);

        /* get the previous line */
        result = TsLayout_getLineEntry(layout, layout->lineCompParams.lineSegmentNumber - 1, &prevLineEntry);
        TS_CHECK_RESULT(result);

        /* make sure we have enough display list memory */
        glyphsNeeded = prevLineEntry->glyphIndex + prevLineEntry->lineLength + layout->dListBackup.displayListLength;
        TsLayout_growDisplayListMemory(layout, glyphsNeeded);

        /* copy the lines */
        TS_MEMCPY(lineEntry,layout->dListBackup.displayListLines, layout->dListBackup.numLines * sizeof(TsDisplayListLineEntry));

        /* figure out where our new line's glyphs start */
        lineEntry->glyphIndex = prevLineEntry->glyphIndex + prevLineEntry->lineLength;

        /* copy the glyphs */
        TS_MEMCPY(&layout->displayList[lineEntry->glyphIndex], layout->dListBackup.displayList, layout->dListBackup.displayListLength * sizeof(TsDisplayListEntry));

        layout->dListBackup.restoredBackedupLines = TRUE;
    }

    if((layout->dListBackup.restoredBackedupLines == FALSE) &&
       (layout->lineCompParams.startIndex != layout->relayoutRange.endIndex + 1))
    {
        TS_ASSERT(0);
        return TS_ERR; /* should never get here */
    }

    /* get the previous line */
    result = TsLayout_getLineEntry(layout, layout->lineCompParams.lineSegmentNumber - 1, &prevLineEntry);
    TS_CHECK_RESULT(result);

    /* update the glyphIndex for this line */
    lineEntry->glyphIndex = prevLineEntry->glyphIndex + prevLineEntry->lineLength;

    /* do a reality check -- only works for non-bidi cases, so comment out when not needed */
    /* TS_ASSERT(layout->displayList[lineEntry->glyphIndex].sourceIndex == layout->fullText.textInfoArray[layout->lineCompParams.startIndex].sourceIndex); */

    result = reuseLine(layout, lineEntry);
    TS_CHECK_RESULT(result);

    return TS_OK;
}

static TsBool shouldMiddleEllipsize(TS_CONST TsLayout *layout, TsFixed composeWidth, TsFixed *ellipsisWidth)
{
    TsBool retVal = FALSE;

    *ellipsisWidth = TS_FIXED_ZERO;

    if ((layout->mode == TS_LAYOUT_MODE_STRING_BASED) &&
        (TS_GET_OPTION2(layout->options->layoutFlags2, TS_ELLIPSIZE_IN_MIDDLE)))
    {
        if (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
        {
            if (layout->lineCompParams.advance.x > composeWidth)
            {
                *ellipsisWidth = layout->line.metrics.ellipsis.advance.x;
                retVal = TRUE;
            }
        }
        else if (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
        {
            if (- layout->lineCompParams.advance.x > composeWidth)
            {
                *ellipsisWidth = -layout->line.metrics.ellipsis.advance.x;
                retVal = TRUE;
            }
        }
        else if (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
        {
            if (layout->lineCompParams.advance.y > composeWidth)
            {
                *ellipsisWidth = layout->line.metrics.ellipsis.advance.y;
                retVal = TRUE;
            }
        }
        else
        {
            if (-layout->lineCompParams.advance.y > composeWidth)
            {
                *ellipsisWidth = -layout->line.metrics.ellipsis.advance.y;
                retVal = TRUE;
            }
        }
    }

    return retVal;
}

static void doEllipsisPadding(TS_CONST TsLayout *layout, TsTextProcessInfo *tPI, TsInt32 ellipsisIndex, TsFixed leftSlack, TsFixed rightSlack)
{
    /* pad the character before the ellipsis and the ellipsis each with half of the total slack */
    TsFixed slack = TsFixed_div((leftSlack + rightSlack), TS_FIXED_TWO);

    /* use the ratio of the x advance vs. the x+y advance to avoid passing around the angle and using trig functions */
    TsFixed ratio = TS_FIXED_ONE;

    /* find the grapheme start prior to ellipsis */
    TsInt32 index = ellipsisIndex-1;

    while ((index > -1) && ((tPI[index].boundaryFlags & TS_GRAPHEME_START) == 0))
    {
        index--;
    }

    if (!((tPI[index].advance.x == 0) && (tPI[index].advance.y == 0)))
    {
        ratio = TsFixed_div(ABS(tPI[index].advance.x),
                            ABS(tPI[index].advance.x) + ABS(tPI[index].advance.y));
    }

    if ((layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS) && (ratio == TS_FIXED_ONE))
    {
        /* normal case */
        tPI[index].advance.x += slack;
        tPI[ellipsisIndex].advance.x += slack;
    }
    else
    {
        /* rotated case */
        TsFixed xSlack, ySlack;

        xSlack = TsFixed_mul(ratio, slack);
        ySlack = TsFixed_mul((TS_FIXED_ONE - ratio), slack);

        if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
        {
            if (tPI[index].advance.y < TS_FIXED_ZERO)
                ySlack = -ySlack;
        }
        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
        {
            xSlack = -xSlack;

            if (tPI[index].advance.y < TS_FIXED_ZERO)
                ySlack = -ySlack;
        }
        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
        {
            if (tPI[index].advance.x < TS_FIXED_ZERO)
                xSlack = -xSlack;
        }
        else
        {
            ySlack = -ySlack;

            if (tPI[index].advance.x < TS_FIXED_ZERO)
                xSlack = -xSlack;
        }

        tPI[index].advance.x += xSlack;
        tPI[index].advance.y += ySlack;
        tPI[ellipsisIndex].advance.x += xSlack;
        tPI[ellipsisIndex].advance.y += ySlack;
    }
}

static TsResult updateTruncChar(TS_CONST TsLayout *layout, TsTextProcessInfo *truncChar)
{
    TsResult result;
    TsInt32 glyphID;
    TsFontStyleWithRange fontStyle;

    fontStyle.pointer = TsText_getInternalFontStyle(layout->source, truncChar->sourceIndex, &fontStyle.startIndex, &fontStyle.endIndex);
    if(fontStyle.pointer == NULL)
        return TS_ERR_DATA_HAS_NULL_PTR;

    result = TsFontStyle_mapChar(fontStyle.pointer, truncChar->character, &glyphID);
    if(TS_OK == result)
    {
        truncChar->glyphID = (TsUInt16)glyphID;
        result = TsFontStyle_getBoundingBox(fontStyle.pointer, &truncChar->boundingBox);
        if(TS_OK == result)
        {
            TsFontStyle_getGlyphAdvance(fontStyle.pointer, truncChar->glyphID, &truncChar->advance);
        }
    }

    TsFontStyle_releaseHandle(fontStyle.pointer);

    return result;
}

static TsResult performMiddleEllipsizing(TsLayout *layout, TsFixed realWidth, TsFixed ellipsisWidth)
{
    TsUInt8 bidiLevel;
    TsResult result;
    TsInt32 i, glyphsOnLeft, glyphsOnRight;
    TsInt32 endIndex, lastGoodStoppingIndex;
    TsFixed spaceOnEachSide, curWidth, widthSoFar;
    TsFixed lastGoodWidth;
    TsFixed leftSideSlack, rightSideSlack;
    TsTextProcessInfo *tempTextInfoArray;

    TsBool fontStyleChanged;
    TsFixed localEllipsisWidth;
    TsBool hasCFR;

    if (ellipsisWidth >= realWidth)
    {
        /* can't even fit the ellipsis! */
        return TS_ERR_COULD_NOT_FIT_WIDTH;
    }

    hasCFR = TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_CFR_FONTSTYLE);
    layout->line.metrics.ellipsis = layout->lineCompParams.ellipsis; /* Using layout->line.metrics.ellipsis as this is the scratch space. */

    spaceOnEachSide = TsFixed_div((realWidth - ellipsisWidth), TS_FIXED_TWO);
    leftSideSlack = rightSideSlack = TS_FIXED_ZERO;

    bidiLevel = 0;
#ifndef TS_NO_BIDIRECTIONAL
    if (TS_OK_TO_USE_BIDI(layout))
        bidiLevel = TsLayout_getParaBaseLevelByIndex(layout, 0);
#endif

    /* if the string has a newline, the entire original string will not be used */
    endIndex = layout->lineCompParams.endIndex;

    /* get rid of the existing display line and reset stuff */
    zeroDisplayList(layout);
    layout->displayListLength = 0;
    layout->lineCompParams.width = realWidth;
    layout->lineCompParams.lineOrigin.x = layout->lineCompParams.lineOrigin.y = 0;
    layout->lineCompParams.advance.x = layout->lineCompParams.advance.y = 0;

    /* allocate temp TextInfoArray */
    TS_SET_MEMSTR(layout->memMgr, "composeLine (temp TextInfoArray)");
    tempTextInfoArray = TsMemMgr_malloc(layout->memMgr, sizeof(TsTextProcessInfo) * layout->fullText.textInfoArrayLen);
    TS_CLEAR_MEMSTR(layout->memMgr);

    if (tempTextInfoArray == NULL)
        return TS_ERR_MALLOC_FAIL;

    TS_MEMSET(tempTextInfoArray, 0, sizeof(TsTextProcessInfo) * layout->fullText.textInfoArrayLen);

    /* add up widths for the left side. Stop only at a grapheme end (grapheme start if RTL). 
       If it is not a potential line break, check if the previous glyph is and go back to that if so */
    lastGoodStoppingIndex = 0;
    glyphsOnLeft = 0;
    widthSoFar = lastGoodWidth = TS_FIXED_ZERO;

    for (i = 0; i <= endIndex; i++)
    {
        if(hasCFR)
        {
            fontStyleChanged = TsLayout_updateFontStyleParams(layout, layout->fullText.textInfoArray[i].sourceIndex);
            if(fontStyleChanged)
            {
                layout->line.metrics.ellipsis.sourceIndex = layout->fullText.textInfoArray[i].sourceIndex;
                result = updateTruncChar(layout, &layout->line.metrics.ellipsis);
                if(result != TS_OK)
                {
                    TS_SET_MEMSTR(layout->memMgr, "performMiddleEllipsizing (temp textInfoArray)");
                    TsMemMgr_free(layout->memMgr, tempTextInfoArray);
                    TS_CLEAR_MEMSTR(layout->memMgr);
                    return TS_ERR_COULD_NOT_FIT_WIDTH;
                }

                if (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
                    localEllipsisWidth = layout->line.metrics.ellipsis.advance.x;
                else if (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
                    localEllipsisWidth = -layout->line.metrics.ellipsis.advance.x;
                else if (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
                    localEllipsisWidth = layout->line.metrics.ellipsis.advance.y;
                else
                    localEllipsisWidth = -layout->line.metrics.ellipsis.advance.y;

                spaceOnEachSide = TsFixed_div((realWidth - localEllipsisWidth), TS_FIXED_TWO);
            }
        }

        if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
            curWidth = layout->fullText.textInfoArray[i].advance.x;
        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
            curWidth = -layout->fullText.textInfoArray[i].advance.x;
        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
            curWidth = layout->fullText.textInfoArray[i].advance.y;
        else
            curWidth = -layout->fullText.textInfoArray[i].advance.y;

        if (curWidth + widthSoFar > spaceOnEachSide)
        {
            if (widthSoFar == 0)
                break;   /* nothing fits */

            glyphsOnLeft = lastGoodStoppingIndex+1;
            leftSideSlack = spaceOnEachSide - lastGoodWidth;

            if(hasCFR && leftSideSlack < 0)
            {
                layout->line.metrics.ellipsis.sourceIndex = layout->fullText.textInfoArray[lastGoodStoppingIndex].sourceIndex;
                result = updateTruncChar(layout, &layout->line.metrics.ellipsis);
                if(result != TS_OK)
                {
                    TS_SET_MEMSTR(layout->memMgr, "performMiddleEllipsizing (temp textInfoArray)");
                    TsMemMgr_free(layout->memMgr, tempTextInfoArray);
                    TS_CLEAR_MEMSTR(layout->memMgr);
                    return TS_ERR_COULD_NOT_FIT_WIDTH;
                }

                if (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
                    localEllipsisWidth = layout->line.metrics.ellipsis.advance.x;
                else if (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
                    localEllipsisWidth = -layout->line.metrics.ellipsis.advance.x;
                else if (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
                    localEllipsisWidth = layout->line.metrics.ellipsis.advance.y;
                else
                    localEllipsisWidth = -layout->line.metrics.ellipsis.advance.y;

                spaceOnEachSide = TsFixed_div((realWidth - localEllipsisWidth), TS_FIXED_TWO);
                leftSideSlack = spaceOnEachSide - lastGoodWidth;
            }

            /* see if the glyph is also a potential line end, if not, check if the one before that is */
            if ((glyphsOnLeft > 1) &&
                (layout->fullText.textInfoArray[glyphsOnLeft-1].boundaryFlags & TS_POTENTIAL_LINE_END) == 0)
            {
                /* check if the previous grapheme end is a potential line end and use that instead if it is */
                TsInt32 x = glyphsOnLeft-2;

                /* find the grapheme end to left (start if RTL) */
                while ((x > 0) && (
                    (TS_IS_EVEN(bidiLevel) && ((layout->fullText.textInfoArray[x].boundaryFlags & TS_GRAPHEME_END) == 0)) ||
                    (TS_IS_ODD(bidiLevel)  && ((layout->fullText.textInfoArray[x].boundaryFlags & TS_GRAPHEME_START) == 0))))
                {
                    x--;
                }

                if ((layout->fullText.textInfoArray[x].boundaryFlags & TS_POTENTIAL_LINE_END) != 0)
                {
                    TsInt32 j;

                    /* update left side slack */
                    for (j = x+1; j < glyphsOnLeft; j++)
                    {
                        if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
                            leftSideSlack += layout->fullText.textInfoArray[j].advance.x;
                        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
                            leftSideSlack += -layout->fullText.textInfoArray[j].advance.x;
                        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
                            leftSideSlack +=  layout->fullText.textInfoArray[j].advance.y;
                        else
                            leftSideSlack += -layout->fullText.textInfoArray[j].advance.y;
                    }

                    glyphsOnLeft = x+1;
                }
            }
            break;
        }
        else
        {
            widthSoFar += curWidth;

            if ((TS_IS_EVEN(bidiLevel) && ((layout->fullText.textInfoArray[i].boundaryFlags & TS_GRAPHEME_END) != 0)) ||
                (TS_IS_ODD(bidiLevel)  && ((layout->fullText.textInfoArray[i].boundaryFlags & TS_GRAPHEME_START) != 0)) )
            {
                lastGoodStoppingIndex = i;
                lastGoodWidth = widthSoFar;
                layout->lineCompParams.ellipsis = layout->line.metrics.ellipsis;
            }
        }
    }

#ifndef TS_NDEBUG
    TS_ASSERT(leftSideSlack >= 0);
#endif

    if ((glyphsOnLeft == 0) /* can't fit anything! */ ||
        (i > endIndex) /* something wrong -- should not reach end */)
    {
        TS_SET_MEMSTR(layout->memMgr, "composeLine (temp textInfoArray)");
        TsMemMgr_free(layout->memMgr, tempTextInfoArray);
        TS_CLEAR_MEMSTR(layout->memMgr);
        return TS_ERR_COULD_NOT_FIT_WIDTH;
    }

    /* copy the left side */
    TS_MEMCPY(tempTextInfoArray, layout->fullText.textInfoArray, glyphsOnLeft*sizeof(TsTextProcessInfo));

    /* copy the ellipsis */
    TS_MEMCPY(tempTextInfoArray+glyphsOnLeft, &layout->lineCompParams.ellipsis, sizeof(TsTextProcessInfo));

    /* add up widths on the right side starting from the end.  Stop only at a grapheme start. 
       If the previous grapheme to where we will stop is not a potential line break, check if the
       one where we will stop is and if it is, stop at the grapheme to the right of it instead */
    widthSoFar = 0;
    glyphsOnRight = 0;
    lastGoodStoppingIndex = 0;

    for (i = endIndex; i > 0; i--)
    {
        if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
            curWidth = layout->fullText.textInfoArray[i].advance.x;
        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
            curWidth = -layout->fullText.textInfoArray[i].advance.x;
        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
            curWidth = layout->fullText.textInfoArray[i].advance.y;
        else
            curWidth = -layout->fullText.textInfoArray[i].advance.y;

        if (curWidth + widthSoFar > spaceOnEachSide)
        {
            if (lastGoodStoppingIndex == 0)
            {
                /* problem -- maybe a string that has/is a very long grapheme */
                TS_SET_MEMSTR(layout->memMgr, "composeLine (temp textInfoArray)");
                TsMemMgr_free(layout->memMgr, tempTextInfoArray);
                TS_CLEAR_MEMSTR(layout->memMgr);
                return TS_ERR_COULD_NOT_FIT_WIDTH;
            }

            glyphsOnRight = endIndex+1 - lastGoodStoppingIndex;
            rightSideSlack = spaceOnEachSide - lastGoodWidth;

            /* see if the glyph before where we will stop is also a potential line end, if is is not,
               check if the one where we will stop is and use that instead if it is */
            if ((glyphsOnRight > 1) &&
                (layout->fullText.textInfoArray[endIndex-glyphsOnRight].boundaryFlags & TS_POTENTIAL_LINE_END) == 0)
            {
                /* check if the grapheme end of the one we are stopping on is a potential line end and use the one
                   after that instead if it is */
                TsInt32 x = endIndex+1-glyphsOnRight;

                /* find the grapheme end to right (start if RTL) */
                while ((x <= endIndex) && (
                    (TS_IS_EVEN(bidiLevel) && ((layout->fullText.textInfoArray[x].boundaryFlags & TS_GRAPHEME_END) == 0)) ||
                    (TS_IS_ODD(bidiLevel) && ((layout->fullText.textInfoArray[x].boundaryFlags & TS_GRAPHEME_START) == 0))))
                {
                    x++;
                }

                if (((layout->fullText.textInfoArray[x].boundaryFlags & TS_POTENTIAL_LINE_END) != 0) ||
                    (TS_IS_ODD(bidiLevel) && (layout->fullText.textInfoArray[x].boundaryFlags & TS_POTENTIAL_LINE_START) != 0))
                {
                    TsInt32 j;

                    /* update right side slack */
                    for (j = layout->fullText.textInfoArrayLen-glyphsOnRight; j < x+1; j++)
                    {
                        if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
                            rightSideSlack += layout->fullText.textInfoArray[j].advance.x;
                        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
                            rightSideSlack += -layout->fullText.textInfoArray[j].advance.x;
                        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
                            rightSideSlack += layout->fullText.textInfoArray[j].advance.y;
                        else
                            rightSideSlack += -layout->fullText.textInfoArray[j].advance.y;
                    }

                    glyphsOnRight = endIndex - x;
                }
            }
            break;
        }
        else
        {
            widthSoFar += curWidth;

            /* must be the beginning of a grapheme (end if line is RTL) */
            if ((TS_IS_EVEN(bidiLevel) && ((layout->fullText.textInfoArray[i].boundaryFlags & TS_GRAPHEME_START) != 0)) ||
                (TS_IS_ODD(bidiLevel)  && ((layout->fullText.textInfoArray[i].boundaryFlags & TS_GRAPHEME_END) != 0)))
            {
                lastGoodStoppingIndex = i;
                lastGoodWidth = widthSoFar;
            }
        }
    }

    if (glyphsOnRight == 0)
    {
        /* can't fit anything! */
        TS_SET_MEMSTR(layout->memMgr, "composeLine (temp textInfoArray)");
        TsMemMgr_free(layout->memMgr, tempTextInfoArray);
        TS_CLEAR_MEMSTR(layout->memMgr);
        return TS_ERR_COULD_NOT_FIT_WIDTH;
    }

    /* copy the right side */
    TS_MEMCPY(tempTextInfoArray+glyphsOnLeft+1,
              layout->fullText.textInfoArray+(endIndex+1-glyphsOnRight),
              glyphsOnRight*sizeof(TsTextProcessInfo));

    /* pad the ellipsis */
    doEllipsisPadding(layout, tempTextInfoArray, glyphsOnLeft, leftSideSlack, rightSideSlack);

    /* swap text info array */
    layout->fullText.capacity = layout->fullText.textInfoArrayLen;
    layout->fullText.textInfoArrayLen = glyphsOnLeft + glyphsOnRight + 1;

    TS_SET_MEMSTR(layout->memMgr, "composeLine (orig textInfoArray)");
    TsMemMgr_free(layout->memMgr, layout->fullText.textInfoArray);
    TS_CLEAR_MEMSTR(layout->memMgr);

    layout->fullText.textInfoArray = tempTextInfoArray;
    layout->lineCompParams.endIndex = glyphsOnLeft + glyphsOnRight;

    /* rebuild display line */
    result = TsLayout_buildDisplayLine(layout);
    TS_CHECK_RESULT(result);

    /* the truncation could possibly be _NEWLINE at this point but should not be anything else */
    layout->lineCompParams.truncationCode |= TS_TRUNCATION_MIDDLE;

    return result;
}

static TsResult
composeLine(
    TsLayout *layout
)
{
    TsResult result;
    TsDisplayListLineEntry *lineEntry;
    TsFixed realWidth = TS_FIXED_ZERO;
    TsFixed ellipsisWidth;

    if (TS_GET_OPTION2(layout->options->layoutFlags2, TS_ELLIPSIZE_IN_MIDDLE))
    {
        realWidth = TsFixed_init(layout->lineCompParams.width);
        layout->lineCompParams.width = TS_MAXIMUM_COMPOSITION_WIDTH;
    }

    result = TsLayout_getLineEntry(layout, layout->lineCompParams.lineSegmentNumber, &lineEntry);
    TS_CHECK_RESULT(result);

    /* check if we can reuse an existing line */
    if(layout->isLaidOut)
    {
        if ((lineEntry->startIndex < layout->relayoutRange.startIndex) &&
            (layout->lineCompParams.lineSegmentNumber < layout->prevNumLines) && /* don't try to reuse a line if we didn't use it last time */
            (lineEntry->startIndex == layout->lineCompParams.startIndex) && /* this should be covered by the lineSegmentNumber < prevNumLines comparisons, but check anyway */
            (lineEntry->originalCompositionWidth == layout->lineCompParams.width) &&
            (lineEntry->lineLength != 0)) /* lineLength is only 0 for extra blank line at end of text */
        {
            TS_ASSERT(lineEntry->startIndex == layout->lineCompParams.startIndex); /* keep this, especially if you remove the (lineEntry->startIndex == layout->lineCompParams.startIndex) check above */

            result = reusePreChangeLine(layout, lineEntry);
            return result;
        }
        else if((layout->lineCompParams.startIndex > layout->relayoutRange.endIndex) &&
                (layout->dListBackup.numLines != 0))
        {
            result = reusePostChangeLine(layout, lineEntry);
            return result;
        }
    }

    /* TS_PRINTF(("laying out line %ld\n", layout->lineCompParams.lineSegmentNumber)); */

    /* line breaking and glyph placement */
    result = TsLayout_layoutLine(layout);

    if(result != TS_OK)
    {
        /* if we haven't been able to compose even the first line of text,
           free the display list and set its pointer to NULL to prevent the
           edit code from letting the user try move the cursor, etc. */
        if((layout->numLines == 0) && (layout->displayListLines != NULL))
        {
            TS_SET_MEMSTR(layout->memMgr, "composeLine (display list lines)");
            TsMemMgr_free(layout->memMgr, layout->displayListLines);
            TS_CLEAR_MEMSTR(layout->memMgr);
            layout->displayListLines = NULL;
            layout->displayListLinesAllocated = 0;
        }
        return result;
    }

    if(layout->lineCompParams.preview)
        return result;

    if(layout->mode != TS_LAYOUT_MODE_STRING_BASED)
    {
        result = determineJustificationPoints(layout);
        TS_CHECK_RESULT(result);
    }

    /* do GPOS-like nonspacing-mark (i.e. diacritics) positioning if we don't have GPOS */
    /* NOTE: the DPS code uses the glyph bounding boxes, so this call must occur
             *after* the call to TsLayout_layoutLine() */

    if(TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_DPS))
    {
        result = TsLayout_positionDiacritics(layout);
        TS_CHECK_RESULT(result);
    }

    /* don't flag whitespace as trailing if we're in wrap whitespace mode,
       since we don't want alignment calculations to exclude the whitespace in that case.
       Also skip flagging the whitespace if the x advance is negative. */
    if(   ((TsLayoutOptions_getLineBreakModel(layout->options) & TS_LINE_BREAK_BIT_WRAP_WHITESPACE) == 0)
       && (!layout->lineCompParams.xAdvanceIsNegative))
    {
        flagTrailingWhitespace(layout);
    }

#ifndef TS_NO_BIDIRECTIONAL
    if(TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_BIDI) && layout->bidiNeededForLayout)
    {
        /* Idea: change to only call backup and reorder if bidi needed for this para */
        result = backupCurrentLine(layout);
        TS_CHECK_RESULT(result);

        reorderBidiLine(layout);
    }
#endif

#ifndef TS_NDEBUG
    if (layout->debugShapingInfoFunc != NULL)
    {
        layout->debugShapingInfoFunc(layout->userData, layout->lineCompParams.startIndex,
                                     layout->lineCompParams.endIndex,
                                     layout->fullText.textInfoArray);
    }
#endif

    result = TsLayout_buildDisplayLine(layout);

    /* see if we are ellipsizing in the middle, and retrieve the ellipsis width if so */
    if ((TS_OK == result) && (shouldMiddleEllipsize(layout, realWidth, &ellipsisWidth)))
    {
        result = performMiddleEllipsizing(layout, realWidth, ellipsisWidth);
    }

#ifndef TS_NO_BIDIRECTIONAL
    if(TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_BIDI) && layout->bidiNeededForLayout)
    {
        /* Idea: change to only call restore if bidi needed for this para */
        restoreCurrentLine(layout);
    }
#endif

    return result;
}

static TsResult
getContainer(TS_CONST TsLayout *layout, TsContainerParams *container)
{
    TsTextContainerMap *containerMap;

    containerMap = TsDynamicArray_element(&layout->containers, container->index);
    if(containerMap == NULL)
        return TS_ERR;

    container->pointer = containerMap->container;
    TsTextContainer_getSize(container->pointer, &container->sizeX, &container->sizeY);
    container->maxLines = TsTextContainer_getMaxLines(container->pointer);
    container->lineNumber = 0;
    container->isFull = FALSE;
    container->numLines = 0;
    container->couldNotFit = FALSE;

    return TS_OK;
}

static void
saveLineCompState(TS_CONST TsLayout *layout, TsLineCompState *lineCompState)
{
    lineCompState->startIndex        = layout->lineCompParams.startIndex;
    lineCompState->lineSegmentNumber = layout->lineCompParams.lineSegmentNumber;
    lineCompState->lineOriginY       = layout->lineCompParams.lineOrigin.y;

    lineCompState->minLogicalOrder   = layout->minLogicalOrder;
    lineCompState->maxLogicalOrder   = layout->maxLogicalOrder;
    lineCompState->maxSourceIndex    = layout->maxSourceIndex;

    lineCompState->numLines          = layout->numLines;
}

static void
restoreLineCompState(TsLayout *layout, TS_CONST TsLineCompState *lineCompState)
{
    if(lineCompState->numLines >= layout->numLines)
        return;

    layout->lineCompParams.startIndex        = lineCompState->startIndex;
    layout->lineCompParams.lineSegmentNumber = lineCompState->lineSegmentNumber;
    layout->lineCompParams.lineOrigin.y      = lineCompState->lineOriginY;

    layout->minLogicalOrder          = lineCompState->minLogicalOrder;
    layout->maxLogicalOrder          = lineCompState->maxLogicalOrder;
    layout->maxSourceIndex           = lineCompState->maxSourceIndex;

    layout->numLines = lineCompState->numLines;
}

static TsResult
composeContainerLine(TsLayout *layout, TsContainerParams *container, TsInt32 numContainers)
{
    TsBool isLastLine;
    TsBool lastLineRedoInProgress;
    TsBool done;
    TsContainerLineNextAction nextAction;
    TsResult result;
    TsInt32 maxLineSegmentHeight;
    TsInt32 firstLineSegmentNumber;
    TsInt32 composedSegments;
    TsInt32 remainingSegments;
    TsInt32 lastLineLastFittingSegment;
    TsFixed minAvailableHeight;
    TsLineCompParams *lineCompParams;
    TsDisplayListLineEntry *lineEntry;
    TsTextFlow textFlow;
    TsRect proposedRect;
    TsRect actualRect;
    TsRect previousProposed;

    if(container->lineNumber >= container->maxLines)
    {
        container->isFull = TRUE;
        return TS_OK;
    }

    /*
     * Initialize
     */

    result = TS_OK;

    lineCompParams = &layout->lineCompParams;

    maxLineSegmentHeight = 1; /* just something to start with, we'll use real values once we start composing */

    textFlow.glyphsFlow = TS_IS_EVEN(getParaBidiLevel(layout, lineCompParams->startIndex))  ? TsGlyphsFlowLeftToRight
                                                                                            : TsGlyphsFlowRightToLeft;
    textFlow.linesFlow  = TsLinesFlowTopToBottom;

    proposedRect.x1 = 0;
    proposedRect.y1 = lineCompParams->lineOrigin.y;
    proposedRect.x2 = container->sizeX;
    proposedRect.y2 = lineCompParams->lineOrigin.y + maxLineSegmentHeight;

    actualRect.y1 = proposedRect.y1; /* make sure actualRect.y1 is always initialized */

    previousProposed.x1 = 0;
    previousProposed.x2 = 0;
    previousProposed.y1 = 0;
    previousProposed.y2 = 0;

    lineCompParams->preview = FALSE;
    lineCompParams->ascenderLimit = TS_INT32_MIN;
    lineCompParams->descenderLimit = TS_INT32_MAX;
    lineCompParams->isLastLine = FALSE;

    firstLineSegmentNumber = lineCompParams->lineSegmentNumber;
    composedSegments = 0;
    minAvailableHeight = TS_INT32_MAX;
    nextAction = TS_CONT_LINE_NA_DO_CURRENT_LINE;
    isLastLine = FALSE;
    lastLineRedoInProgress = FALSE;
    lastLineLastFittingSegment = -1;

    saveLineCompState(layout, &lineCompParams->currLineStart);

    do {
        done = FALSE;

        switch (nextAction)
        {
            case TS_CONT_LINE_NA_REDO_PREV_LINE:
                {
                TsInt32 currLineSegNumber;
                currLineSegNumber = lineCompParams->lineSegmentNumber;

                /* we need to redo the previous line as the last line, in case ellipsis needed */
                restoreLineCompState(layout, &lineCompParams->prevLineStart);
                layout->lineCompParams.isPrevLineStartValid = FALSE;

                isLastLine = TRUE;

                firstLineSegmentNumber = lineCompParams->lineSegmentNumber;

                minAvailableHeight = TS_INT32_MAX;

                proposedRect.x1 = 0;
                proposedRect.y1 = lineCompParams->lineOrigin.y;
                proposedRect.x2 = container->sizeX;

                if(lineCompParams->lineSegmentNumber > 0)
                {
                    result = TsLayout_getLineEntry(layout, lineCompParams->lineSegmentNumber, &lineEntry);
                    TS_CHECK_RESULT(result);

                    proposedRect.y2 = lineCompParams->lineOrigin.y + (lineEntry->advanceBox.y2 - lineEntry->advanceBox.y1);
                    textFlow.glyphsFlow = TS_IS_EVEN(lineEntry->bidiBaseLevel) ? TsGlyphsFlowLeftToRight : TsGlyphsFlowRightToLeft;

                    maxLineSegmentHeight = lineEntry->advanceBox.y2 - lineEntry->advanceBox.y1;

                    if(currLineSegNumber - lineCompParams->lineSegmentNumber == 1)
                    {
                        proposedRect.x1 = lineEntry->relLineOrigin.x;
                        proposedRect.x2 = proposedRect.x1 + lineEntry->originalCompositionWidth;
                    }
                    else
                    {
                        TsDisplayListLineEntry *endLineEntry;

                        /*  get the line entry for the last segment on the line */
                        result = TsLayout_getLineEntry(layout, lineCompParams->lineSegmentNumber + (currLineSegNumber-lineCompParams->lineSegmentNumber-1), &endLineEntry);
                        TS_CHECK_RESULT(result);

                        if(TS_IS_EVEN(lineEntry->bidiBaseLevel))
                        {
                            proposedRect.x1 = lineEntry->relLineOrigin.x;
                            proposedRect.x2 = endLineEntry->relLineOrigin.x + endLineEntry->compositionWidth;
                        }
                        else
                        {
                            proposedRect.x1 = endLineEntry->relLineOrigin.x;
                            proposedRect.x2 = lineEntry->relLineOrigin.x + lineEntry->compositionWidth;
                        }
                    }
                }
                else
                {
                    proposedRect.y2 = lineCompParams->lineOrigin.y + maxLineSegmentHeight;
                }
                }
                break;
            case TS_CONT_LINE_NA_REDO_CURRENT_LINE:
                /* we need to redo this line, typically due to change in height requirements */
                restoreLineCompState(layout, &lineCompParams->currLineStart);
                composedSegments = 0;

                minAvailableHeight = TS_INT32_MAX;

                proposedRect.x1 = 0;
                proposedRect.y1 = lineCompParams->lineOrigin.y;
                proposedRect.x2 = container->sizeX;
                proposedRect.y2 = lineCompParams->lineOrigin.y + maxLineSegmentHeight;
                break;
            case TS_CONT_LINE_NA_UNDO_CURRENT_LINE:
                /* we can not fit only line we've tried, so undo it */
                restoreLineCompState(layout, &lineCompParams->currLineStart);
                done = TRUE;

                /* composeLine succeeded but the line could not fit in the available height.
                   Reduce numLines so that this last line is not included in the display */
                layout->numLines--;
                break;
            default:
                break;
        }
        if(done)
            break;

        done = TRUE;

        /* get the next rectangle where we can put text */
        if (TS_OK != TsTextContainer_getRect(container->pointer, &textFlow, &proposedRect, &actualRect, &remainingSegments))
        {
            container->isFull = TRUE;
            break;
        }

        /*
        TS_PRINTF_DEBUG(("propsd rect: %d, %d, %d, %d \n",proposedRect.x1, proposedRect.y1, proposedRect.x2, proposedRect.y2));
        TS_PRINTF_DEBUG(("actual rect: %d, %d, %d, %d \n\n",actualRect.x1, actualRect.y1, actualRect.x2, actualRect.y2));
        */

        minAvailableHeight = MIN(minAvailableHeight, (actualRect.y2 - actualRect.y1));
        if(actualRect.x2 == 0)
        {
            /* go to the next container, if any. */
            if(((container->index + 1) < numContainers) ||
               ((proposedRect.y2 > container->sizeY) && (actualRect.y2 == 0) && (TS_CONT_LINE_NA_REDO_PREV_LINE == nextAction)) ||
               (0 == TS_MEMCMP(&previousProposed, &proposedRect, sizeof(TsRect))) ||
               (container->numLines == 0 /*no previous lines in this container*/))
            {
                container->isFull = TRUE;
                break;
            } else
            {
                nextAction = TS_CONT_LINE_NA_REDO_PREV_LINE;
                isLastLine = TRUE;
                done = FALSE;
                previousProposed = proposedRect;
                continue;
            }
        }

        /* this is the last container and we're on the last segment of this line... */
        if(((container->index + 1) == numContainers) &&
           ((remainingSegments == 0) || (lastLineLastFittingSegment-1 == composedSegments)))
        {
            /* ...and we've reached the container's maximum number of lines... */
            /* ...or we already know this is the last line... */
            if(((container->lineNumber + 1) == container->maxLines) || (isLastLine))
            {
                lineCompParams->isLastLine = TRUE; /* ...we may need to truncate with ellipsis. */
                if(lineCompParams->lineSegmentNumber > 0 && isLastLine)
                    container->isFull = TRUE;
                /* if we are already redoing the previous line as the last line, the container is full */
                if(nextAction == TS_CONT_LINE_NA_REDO_PREV_LINE)
                    container->isFull = TRUE;
            }
        }

        lineCompParams->lineOrigin.x = actualRect.x1;
        lineCompParams->lineOrigin.y = actualRect.y1;
        lineCompParams->width = actualRect.x2 - actualRect.x1;
        lineCompParams->containerIndex = container->index;

        /* compose the line with the given width */
        result = composeLine(layout);

        if(result != TS_ERR_COULD_NOT_FIT_WIDTH)
        {
            TS_CHECK_RESULT(result);

            /* if the max line height grows larger than the minimum box height we've seen, we need to start over */
            result = TsLayout_getLineEntry(layout, lineCompParams->lineSegmentNumber, &lineEntry);
            TS_CHECK_RESULT(result);

            maxLineSegmentHeight = MAX(maxLineSegmentHeight, (lineEntry->advanceBox.y2 - lineEntry->advanceBox.y1));

            if(maxLineSegmentHeight > minAvailableHeight)
            {
                if((composedSegments == 0) && (nextAction != TS_CONT_LINE_NA_DO_CURRENT_LINE))
                {
                    /* we have not successfully composed any prior segments for this line */
                    if(lineCompParams->isPrevLineStartValid)
                    {
                        if(nextAction != TS_CONT_LINE_NA_REDO_PREV_LINE)
                        {
                            /* we have a previous line, so redo it with ellipsis if needed */
                            nextAction = TS_CONT_LINE_NA_REDO_PREV_LINE;
                            done = FALSE;
                        } else
                        {
                            /* the container is full and we already tried redo the previous line */
                            if((container->isFull) && (lineCompParams->isLastLine))
                            {
                                break;
                            }
                        }
                    } else
                    {
                        /* we don't have a previous line, so just back out the current line */
                        nextAction = TS_CONT_LINE_NA_UNDO_CURRENT_LINE;
                        done = FALSE;
                    }
                } else
                {
                    /* have either successfully composed prior segments for this line
                       or this is the first time through and we should try again */
                    nextAction = TS_CONT_LINE_NA_REDO_CURRENT_LINE;
                    done = FALSE;
                }
                continue;
            }

            composedSegments += 1;
            /* If the previous line segment ended on a paragraph boundary,
               don't draw any more line segments for this line. */
            if((layout->fullText.textInfoArray[lineCompParams->endIndex].boundaryFlags & TS_PARAGRAPH_BOUNDARY) != 0)
            {
                remainingSegments = 0;
                if(isLastLine)
                    container->isFull = TRUE;
            }

            if(lastLineRedoInProgress)
            {
                if(composedSegments < lastLineLastFittingSegment)
                {
                    done = FALSE;
                }
                if(composedSegments == lastLineLastFittingSegment-1)
                    lineCompParams->isLastLine = TRUE;
            }

            lineCompParams->startIndex = lineCompParams->endIndex + 1;
            lineCompParams->lineSegmentNumber++;

            if(lineCompParams->startIndex >= layout->fullText.textInfoArrayLen)
            {
                remainingSegments = 0;
                done = TRUE;
            }
        } else
        {
            /* if we can't fit in this width, and this is the width of the
               container, then we're done with this container */
            if(lineCompParams->width == container->sizeX)
            {
                container->couldNotFit = TRUE;
                if(TS_CONT_LINE_NA_REDO_PREV_LINE == nextAction)
                {
                    /* tried again already */
                    break;
                }

                nextAction = TS_CONT_LINE_NA_REDO_PREV_LINE;
                done = FALSE;
                continue;
            }
            else
            {
                /* we can't fit in this width. If we are redoing the last line, redo it again,
                   but stop one segment earlier */
                if((isLastLine) && (container->isFull) && (composedSegments > 0))
                {
                    if(lastLineRedoInProgress == FALSE)
                    {
                        lastLineRedoInProgress = TRUE;
                        lastLineLastFittingSegment = composedSegments;
                        lineCompParams->isLastLine = FALSE;
                        composedSegments = 0;
                        nextAction = TS_CONT_LINE_NA_REDO_PREV_LINE;
                        done = FALSE;
                    }
                    else
                    {
                        /* we are redoing the last line, but all the segments still don't
                           fit. If no segments fit then we are done (and the ellipsis will
                           not be drawn on the previous line that did fit). Otherwise
                           retry with one less segment */
                        lastLineLastFittingSegment--;
                        if(lastLineLastFittingSegment < 0)
                        {
                            done = TRUE;
                        }
                        else
                        {
                            nextAction = TS_CONT_LINE_NA_REDO_PREV_LINE;
                            done = FALSE;
                            lineCompParams->isLastLine = FALSE;
                            composedSegments = 0;
                            container->isFull = FALSE;
                        }
                    }

                    continue;
                }
            }
        }
        if(textFlow.glyphsFlow == TsGlyphsFlowLeftToRight)
        {
            proposedRect.x1 = actualRect.x2 + 1;
            proposedRect.x2 = container->sizeX;
        } else
        {
            proposedRect.x1 = 0;
            proposedRect.x2 = actualRect.x1 - 1;
        }

        nextAction = TS_CONT_LINE_NA_DO_CURRENT_LINE;

    } while((done == FALSE) || ((remainingSegments > 0) && (!lineCompParams->isLastLine)));


    /*
     *
     */

    if(composedSegments > 0)
    {
        TsInt32 maxAdvanceBoxY2;

        /* ...align baselines, etc. for all line segments on this line */
        result = TsLayout_verticallyAlignLineSegments(layout, firstLineSegmentNumber, (lineCompParams->lineSegmentNumber - 1), &maxAdvanceBoxY2);
        if (result == TS_OK)
        {
            lineCompParams->lineOrigin.y = actualRect.y1 + maxAdvanceBoxY2;
            container->lineNumber++;
        }
    }

    return result;
}

static TsResult
composeContainers(TsLayout *layout, TsRect *composeRect)
{
    TsResult result;
    TsInt32 numContainers;
    TsLineCompParams *lineCompParams;
    TsContainerParams *containerParams;

    numContainers = TsDynamicArray_length(&layout->containers);
    if(numContainers == 0)
        return TS_ERR_NO_CONTAINERS_SPECIFIED;

    TS_UNUSED_PARAMETER(composeRect); /* make lint happy */  /* ToDo: actually use compose rect */

    result = TS_OK;

    lineCompParams = &layout->lineCompParams;
    containerParams = &layout->containerParams;

    lineCompParams->startIndex = 0;
    lineCompParams->lineSegmentNumber = 0;
    containerParams->index = 0;

    lineCompParams->isPrevLineStartValid = FALSE;

    /* compose all the containers for this layout */
    while((lineCompParams->startIndex < layout->fullText.textInfoArrayLen) && (containerParams->index < numContainers))
    {
        result = getContainer(layout, containerParams);
        TS_CHECK_RESULT(result);

        lineCompParams->lineOrigin.x = 0;
        lineCompParams->lineOrigin.y = 0;
        lineCompParams->isPrevLineStartValid = FALSE;

        /* compose all the lines for this container */
        while((!containerParams->isFull) && (lineCompParams->startIndex < layout->fullText.textInfoArrayLen))
        {
            /* compose all the line segments for this line */
            result = composeContainerLine(layout, containerParams, numContainers);

            if(result == TS_OK)
            {
                layout->lineCompParams.prevLineStart = layout->lineCompParams.currLineStart;
                lineCompParams->isPrevLineStartValid = TRUE;
                containerParams->numLines++;
            } else if(result == TS_ERR_COULD_NOT_FIT_WIDTH)
            {
                if(!containerParams->isFull)
                {
                    lineCompParams->lineOrigin.y += 1;
                    if(lineCompParams->lineOrigin.y == containerParams->sizeY)
                    {
                        containerParams->isFull = TRUE;
                        result = TS_OK;
                    }
                } else
                {
                    /* clear the TS_ERR_COULD_NOT_FIT_WIDTH error if we composed any lines at all */
                    /* Note: This may result in the truncation character not being included on the last composed
                             line. See WTL-737. */
                    if(lineCompParams->lineSegmentNumber > 0)
                    {
                        result = TS_OK; /* Note: Klocwork reports 'unreachable code' here. This seems to
                                           be an incorrect report since this code is reachable and if removed
                                           will cause regression test failures. */
                    }
                }
            } else
            {
                return result;
            }
        }

        containerParams->index++;
    }
    layout->numCharsComposed = lineCompParams->startIndex;
    if ((result == TS_OK) && (layout->numCharsComposed == 0) && (TsText_length(layout->source) != 0))
        result = TS_ERR_COULD_NOT_FIT_WIDTH;

    return result;
}


/* String based layout functions */

static void
resetLayout(TsLayout *layout)
{
    layout->isShaped = FALSE;
    layout->shapeBehavior = TS_SHAPE_NONE;
    layout->isLaidOut = FALSE;
    layout->numLines = 0;
    layout->numCharsComposed = 0;

    zeroDisplayList(layout);
}

#define COMPLEX_STRING_MASK (TS_STRING_NEEDS_BIDI               | \
                             TS_STRING_NEEDS_DPS                | \
                             TS_STRING_NEEDS_NFC                | \
                             TS_STRING_NEEDS_SHAPING            | \
                             TS_STRING_HAS_TAB                  | \
                             TS_STRING_HAS_MANDATORY_LINE_BREAK | \
                             TS_STRING_HAS_PARAGRAPH_SEPARATOR  | \
                             TS_STRING_HAS_THAI                 | \
                             TS_STRING_HAS_CONTROL_CODES)


static TsBool /* returns TRUE if successful, FALSE otherwise */
quickGetStringWidth(void *string, TsInt32 nUnits, TsEncoding encoding,
                           TsFontStyle *fontStyle, TsInt32 *width)
{
    TsInt32 glyphID;
    TsInt32 i;
    TsInt32 length;
    TsFixed stringWidth;
    TsUInt32 properties;
    TsUInt32 currChar;
    TsUInt8 *simpleUTF8;
    TsUInt16 *simpleUTF16;
    TsString *tempString;
    TsPoint advance;

    *width = 0;
    tempString = TsString_new();

    TsString_initByRef(tempString, string, nUnits, encoding);

    properties = TsString_getProperties(tempString);

    /* most DLP bits must be 0 to do quick path */
    if((properties & COMPLEX_STRING_MASK) != 0)
    {
        TsString_delete(tempString);
        return FALSE;
    }

    simpleUTF8 = NULL;
    simpleUTF16 = NULL;

    if(!TS_GET_FLAG(properties, TS_STRING_DO_DECODE))
    {
        if(encoding == TS_UTF8)
            simpleUTF8 = string;
        else if(encoding == TS_UTF16)
            simpleUTF16 = string;
    }

    stringWidth = 0;
    i = 0;
    length = TsString_length(tempString);
    *width = 0;
    while(i < length)
    {
        if(simpleUTF8 != NULL)
            currChar = *simpleUTF8++;
        else if(simpleUTF16 != NULL)
            currChar = *simpleUTF16++;
        else
            currChar = TsString_getChar(tempString, i);

        if(currChar != TS_CHAR_SOFT_HYPHEN)
        {
            if(TS_OK != TsFontStyle_mapChar(fontStyle, currChar, &glyphID))
            {
                TsString_delete(tempString);
                return FALSE;
            }

            if(TS_OK != TsFontStyle_getGlyphAdvance(fontStyle, glyphID, &advance))
            {
                TsString_delete(tempString);
                return FALSE;
            }

            stringWidth += advance.x;

            if((stringWidth & TsFixed_lastNonSignBit) != 0) /* if we're running out of bits */
            {
                TsFixed tempWidth;

                tempWidth = TsFixed_trunc(stringWidth);
                *width += tempWidth; /* add integer part to width */
                stringWidth -= TsFixed_init(tempWidth); /* keep only fractional part in stringWidth */
            }
        }
        i++;
    }

    *width += TsFixed_round(stringWidth);

    TsString_delete(tempString);
    return TRUE;
}

static void
setAlignmentOffset(TS_CONST TsLayout *layout, TsDisplayListLineEntry *lineEntry, TsAlignType alignment, TsAngle angle)
{
    TsAlignType verticalAlignment, horizontalAlignment;
    TsPoint delta;

    verticalAlignment = (alignment & TS_VERTICAL_ALIGNMENT);
    horizontalAlignment = (alignment & TS_HORIZONTAL_ALIGNMENT);

    if((horizontalAlignment == TS_ALIGN_DYNAMIC) ||
        (horizontalAlignment == TS_ALIGN_OPPOSITE))
    {
#ifndef TS_NO_BIDIRECTIONAL
        TsUInt8 bidiLevel;
        bidiLevel = 0;

        if(TS_OK_TO_USE_BIDI(layout))
            bidiLevel = TsLayout_getParaBaseLevelByIndex(layout, 0);

        if(TS_IS_EVEN(bidiLevel))
        {
            if(horizontalAlignment == TS_ALIGN_OPPOSITE)
                horizontalAlignment = TS_ALIGN_RIGHT;
            else
                horizontalAlignment = TS_ALIGN_LEFT;
        }
        else
        {
            if(horizontalAlignment == TS_ALIGN_OPPOSITE)
                horizontalAlignment = TS_ALIGN_LEFT;
            else
                horizontalAlignment = TS_ALIGN_RIGHT;
        }
#else
        horizontalAlignment = TS_ALIGN_LEFT;
#endif
    }

    delta.x = 0;
    delta.y = 0;

    if(angle == 0)
    {
        switch (horizontalAlignment)
        {
        case TS_ALIGN_CENTER:
            delta.x -= TS_INT32_DIV2(TsFixed_init(lineEntry->advanceBox.x1 + lineEntry->advanceBox.x2 - 1));
            break;
        case TS_ALIGN_RIGHT:
            delta.x -= TsFixed_init(lineEntry->advanceBox.x2-1);
            break;
        default:
            break;
        }

        switch (verticalAlignment)
        {
        case TS_ALIGN_MIDDLE:
            delta.y -= TS_INT32_DIV2(TsFixed_init(lineEntry->advanceBox.y1 + lineEntry->advanceBox.y2 - 1));
            break;
        case TS_ALIGN_BOTTOM:
            delta.y -= TsFixed_init(lineEntry->advanceBox.y2-1);
            break;
        case TS_ALIGN_BASELINE:
            delta.y -= lineEntry->baseline;
            break;
        default:
            break;
        }
    }
    else
    {
        TsFixed c, s, h, belowbaseline, halfHeight, quadrant;

        c = TsAngle_cos(angle);
        s = TsAngle_sin(angle);
        h = layout->attribCache.fontStyleParams.ascender + layout->attribCache.fontStyleParams.descender;
        belowbaseline = h - lineEntry->baseline-TS_FIXED_ONE;
        halfHeight = TS_INT32_DIV2(h);

        /* determine what quadrant the angle is in */
        if ((c == TS_FIXED_ONE) && (s == 0))       /*   0 */
            quadrant = 0;
        else if ((c == 0) && (s == TS_FIXED_ONE))  /*  90 */
            quadrant = 1;
        else if ((c == -TS_FIXED_ONE) && (s == 0)) /* 180 */
            quadrant = 2;
        else if ((c == 0) && (s == -TS_FIXED_ONE)) /* 270 */
            quadrant = 3;
        else if (c < 0)
        {
            if (s > 0) quadrant = 1;
            else quadrant = 2;
        }
        else
        {
            if (s > 0) quadrant = 0;
            else quadrant = 3;
        }

        switch (horizontalAlignment)
        {
        default:
        case TS_ALIGN_LEFT:
            {
                switch (verticalAlignment)
                {
                case TS_ALIGN_BASELINE:
                default:
                    delta.y -= lineEntry->baseline;

                    if (quadrant == 0)
                    {
                        delta.x += s;
                    }
                    else if (quadrant == 1)
                    {
                        delta.x += TS_FIXED_ONE;
                        delta.y += c;
                    }
                    else if (quadrant == 2)
                    {
                        delta.x -= c;
                        delta.y -= TS_FIXED_ONE;
                    }
                    else
                    {
                        delta.y += s;
                    }
                    break;
                case TS_ALIGN_TOP:
                    delta.y = -TsFixed_mul(lineEntry->baseline, (TS_FIXED_ONE - c));
                    delta.x = TsFixed_mul(lineEntry->baseline, s);

                    if (quadrant == 0)
                        delta.x += TS_FIXED_ONE - c;
                    else if (quadrant == 1)
                    {
                        delta.x += TS_FIXED_ONE;
                        delta.y += c;
                    }
                    else if (quadrant == 2)
                    {
                        delta.x -= c;
                        delta.y -= TS_FIXED_ONE;
                    }
                    else
                    {
                        delta.x += TS_FIXED_ONE + s;
                        delta.y += s;
                    }
                    break;
                case TS_ALIGN_MIDDLE:
                    delta.y -= lineEntry->baseline;
                    delta.y -= TsFixed_mul((halfHeight-lineEntry->baseline), c);
                    delta.x -= TsFixed_mul((halfHeight-lineEntry->baseline), s);

                    if (quadrant == 0)
                    {
                        delta.x += TsFixed_mul(TS_FIXED_TWO, s);
                        delta.y += c;
                    }
                    else if (quadrant == 1)
                    {
                        delta.x += TS_FIXED_ONE;
                        delta.y += TsFixed_mul(TS_FIXED_TWO, c);
                    }
                    else if (quadrant == 2)
                    {
                        delta.x += TsFixed_mul(TS_FIXED_TWO, s) + TS_FIXED_ONE;
                        delta.y -= TS_FIXED_ONE;
                    }
                    else
                    {
                        delta.y += TsFixed_mul(TS_FIXED_TWO, c) - TS_FIXED_ONE;
                    }
                    break;
                case TS_ALIGN_BOTTOM:
                    delta.y = -lineEntry->baseline;
                    delta.y -= TsFixed_mul(belowbaseline, c);
                    delta.x -= TsFixed_mul(belowbaseline, s);

                    if (quadrant == 0)
                        delta.x += TS_FIXED_ONE - c;
                    else if (quadrant == 1)
                    {
                        delta.x += TS_FIXED_ONE;
                        delta.y += c;
                    }
                    else if (quadrant == 2)
                    {
                        delta.x -= c;
                        delta.y -= TS_FIXED_ONE;
                    }
                    else
                    {
                        delta.x += TS_FIXED_ONE + s;
                        delta.y += s;
                    }
                    break;
                }
            }
            break;
        case TS_ALIGN_CENTER:
            {
                delta.y += -lineEntry->baseline;
                delta.y -= TS_INT32_DIV2(layout->lineCompParams.advance.y);
                delta.x -= TS_INT32_DIV2(layout->lineCompParams.advance.x);

                switch (verticalAlignment)
                {
                case TS_ALIGN_BASELINE:
                default:
                    if (quadrant == 0)
                    {
                        delta.x += TsFixed_mul(TS_FIXED_TWO, s);
                        delta.y -= s;
                    }
                    else if (quadrant == 1)
                    {
                        delta.x += s;
                        delta.y += TsFixed_mul(TS_FIXED_TWO, c);
                    }
                    else if (quadrant == 2)
                    {
                        delta.y += c;
                    }
                    else
                    {
                        delta.x += c;
                        delta.y += c;
                    }
                    break;
                case TS_ALIGN_TOP:
                    delta.y += TsFixed_mul(lineEntry->baseline, c);
                    delta.x += TsFixed_mul(lineEntry->baseline, s);

                    if (quadrant == 0)
                    {
                        delta.x += s;
                        delta.y -= s;
                    }
                    else if (quadrant == 1)
                    {
                        delta.x += s;
                        delta.y += c;
                    }
                    else if (quadrant == 2)
                    {
                        delta.y += c;
                    }
                    else
                    {
                        delta.x += c;
                    }
                    break;
                case TS_ALIGN_MIDDLE:
                    delta.x -= TsFixed_mul((halfHeight-lineEntry->baseline), s);
                    delta.y -= TsFixed_mul((halfHeight-lineEntry->baseline), c);

                    if (quadrant == 0)
                    {
                        delta.x += TsFixed_mul(TS_FIXED_TWO, s);
                        delta.y -= s;
                    }
                    else if (quadrant == 1)
                    {
                        delta.x += s;
                        delta.y += TsFixed_mul(TS_FIXED_TWO, c);
                    }
                    else if (quadrant == 2)
                    {
                        delta.y += c;
                    }
                    else
                    {
                        delta.x += c;
                        delta.y += c;
                    }
                    break;
                case TS_ALIGN_BOTTOM:
                    delta.x -= TsFixed_mul(belowbaseline, s);
                    delta.y -= TsFixed_mul(belowbaseline, c);

                    if (quadrant == 0)
                    {
                        delta.x += TS_FIXED_ONE;
                    }
                    else if (quadrant == 1)
                    {
                        delta.x += TS_FIXED_ONE;
                        delta.y += c;
                    }
                    else if (quadrant == 2)
                    {
                        delta.y -= TS_FIXED_ONE;
                    }
                    break;
                }
            }
            break;
        case TS_ALIGN_RIGHT:
            {
                delta.x += -layout->lineCompParams.advance.x;
                delta.y += -(layout->lineCompParams.advance.y+(lineEntry->baseline)) - TS_FIXED_ONE;

                switch (verticalAlignment)
                {
                case TS_ALIGN_BASELINE:
                default:
                    if (quadrant == 0)
                    {
                        delta.x += TS_FIXED_ONE + s;
                        delta.y += c;
                    }
                    else if (quadrant == 1)
                    {
                        delta.x += s;
                    }
                    else if (quadrant == 2)
                    {
                        delta.y -= s;
                    }
                    else
                    {
                        delta.x += c;
                        delta.y += TS_FIXED_ONE;
                    }
                    break;
                case TS_ALIGN_TOP:

                    delta.y += TsFixed_mul(lineEntry->baseline, c);
                    delta.x += TsFixed_mul(lineEntry->baseline, s);

                    if (quadrant == 0)
                    {
                        delta.x += s;
                        delta.y += c;
                    }
                    else if (quadrant == 1)
                        delta.x += s;
                    else if (quadrant == 2)
                        delta.y -= s;
                    else
                    {
                        delta.x += c;
                        delta.y += TS_FIXED_ONE;
                    }
                    break;
                case TS_ALIGN_MIDDLE:
                    delta.x -= TsFixed_mul((halfHeight-lineEntry->baseline), s);
                    delta.y -= TsFixed_mul((halfHeight-lineEntry->baseline), c);

                    if (quadrant == 0)
                    {
                        delta.x += TS_FIXED_ONE + s;
                        delta.y += c;
                    }
                    else if (quadrant == 1)
                        delta.x += s;
                    else if (quadrant == 2)
                        delta.y -= s;
                    else
                    {
                        delta.x += c;
                        delta.y += TS_FIXED_ONE;
                    }
                    break;
                case TS_ALIGN_BOTTOM:
                    delta.x -= TsFixed_mul(belowbaseline, s);
                    delta.y -= TsFixed_mul(belowbaseline, c);

                    if (quadrant == 0)
                    {
                        delta.x += TS_FIXED_ONE;
                        delta.y += c;
                    }
                    else if (quadrant == 1)
                        delta.x += s;
                    else if (quadrant == 2)
                        delta.y -= s;
                    else
                    {
                        delta.x += c;
                        delta.y += TS_FIXED_ONE;
                    }
                    break;
                }
            }
            break;
        }
    }

    lineEntry->relLineOrigin.x += TsFixed_round(delta.x);
    lineEntry->relLineOrigin.y += TsFixed_round(delta.y);
}

static TsFixed
setAccumulateDirection(TsLayout *layout, TsFixed angle)
{
    TsFixed scaleFactor;

    /* Based on the rotation angle, determine which component of the glyphs'
       advance width will be used in the calculation of the string's length.
       Return the scale factor by which to multiply the client's max width
       to set the internal max width.

      angle (degrees)       method
         315 - 45           TS_GLYPH_ADVANCE_X_POS
         45  - 135          TS_GLYPH_ADVANCE_Y_NEG
         135 - 225          TS_GLYPH_ADVANCE_X_NEG
         225 - 315          TS_GLYPH_ADVANCE_Y_POS
     */

    scaleFactor = TsAngle_cos(angle);
    if (scaleFactor < 0)
        layout->lineCompParams.xAdvanceIsNegative = TRUE;

    if (ABS(scaleFactor) <= TS_FIXED_COS45)
    {
        scaleFactor = TsAngle_sin(angle);
        if (scaleFactor <= 0)
            layout->lineCompParams.accumulateDirection = TS_GLYPH_ADVANCE_Y_POS;
        else
            layout->lineCompParams.accumulateDirection = TS_GLYPH_ADVANCE_Y_NEG;
    }
    else if (scaleFactor < 0)
        layout->lineCompParams.accumulateDirection = TS_GLYPH_ADVANCE_X_NEG;

    scaleFactor = ABS(scaleFactor);

    return scaleFactor;
}

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */


TsResult
TsLayout_getContainerInfo(TS_CONST TsLayout *layout, TsInt32 containerIndex, TsContainerInfo *containerInfo)
{
    TsInt32 lineSegmentNumber;
    TsInt32 currentContainer;
    TsInt32 numLines;
    TsInt32 numContainers;
    TsDisplayListLineEntry *lineEntry;
    TsTextContainerMap *cm;
    TsRect  tempBox;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(containerInfo);

    if((layout->mode != TS_LAYOUT_MODE_BLOCK_BASED) && (layout->mode != TS_LAYOUT_MODE_CONTAINER_BASED))
        return TS_ERR_INVALID_LAYOUT_MODE;
    TS_MEMSET(containerInfo, 0, sizeof(TsContainerInfo));

    if(containerIndex < 0)
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;

    numContainers = TsDynamicArray_length(&layout->containers);
    if(containerIndex >= numContainers)
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;

    if(layout->numLines <= 0)
    {
        /* all values are zero */
        return TS_OK;
    }

    currentContainer = 0;

    cm = TsDynamicArray_element(&layout->containers, currentContainer);
    if(cm == NULL)
    {
        return TS_ERR;
    }

    numLines = 0;

    lineEntry = layout->displayListLines;
    for(lineSegmentNumber = 0; lineSegmentNumber < layout->numLines; lineSegmentNumber++, lineEntry++)
    {
        if(lineEntry->containerIndex != currentContainer)
        {
            currentContainer = lineEntry->containerIndex;
            cm = TsDynamicArray_element(&layout->containers, currentContainer);
            if(cm == NULL)
            {
                return TS_ERR;
            }
        }

        if(lineEntry->containerIndex == containerIndex)
        {
            if(numLines == 0)
            {
                initBox(&containerInfo->boundingBox);
                initBox(&containerInfo->advanceBox);
                containerInfo->firstLineNumber = lineSegmentNumber;
            }
            numLines += 1;

            /* update bounding box */
            tempBox = lineEntry->boundingBox;
            TsRect_offset(&tempBox, cm->containerOrigin.x + lineEntry->relLineOrigin.x,
                                    cm->containerOrigin.y + lineEntry->relLineOrigin.y);
            TsRect_union(&containerInfo->boundingBox,
                         &containerInfo->boundingBox, &tempBox);

            /* update advance box */
            tempBox = lineEntry->advanceBox;
            TsRect_offset(&tempBox, cm->containerOrigin.x + lineEntry->relLineOrigin.x,
                                    cm->containerOrigin.y + lineEntry->relLineOrigin.y);
            TsRect_union(&containerInfo->advanceBox,
                         &containerInfo->advanceBox, &tempBox);
        } else if(lineEntry->containerIndex > containerIndex)
        {
            break;
        }
    }

    containerInfo->numLines = numLines;

    return TS_OK;
}

void
TsLayout_saveMarkAndPoint(TsLayout *layout)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(layout);

    /* when recomposing, the only resilient caret position is the source */

    /* save mark & point */
    TsCaret_setInvalidCaretPreserveSourceIndex(&layout->mark);
    TsCaret_setInvalidCaretPreserveSourceIndex(&layout->point);

    /* invalidate cache */
    TsCaret_setInvalidCaret(&layout->cache);
}

TsResult
TsLayout_restoreMarkAndPoint(TsLayout *layout)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    result = TsLayout_setCaretLogical(layout, &layout->mark);
    if (TS_OK == result)
        result = TsLayout_setCaretLogical(layout, &layout->point);

    return result;
}

TsResult
TsLayout_composeLineInit(TsLayout *layout)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    layout->mode = TS_LAYOUT_MODE_LINE_BASED;
    layout->subMode = TS_LAYOUT_SUBMODE_NONE;

    result = initLayout(layout);

    layout->lineCompParams.startIndex = 0;

    layout->isLaidOut = FALSE; /* don't try to reuse displayList contents for fast recompose */

    return result;
}

TsResult
TsLayout_composeLine(TsLayout *layout, TsInt32 width, TsInt32 ascenderLimit, TsInt32 descenderLimit,
                     TsInt32 lineNumber, TsBool preview, TsInt32 *startIndex, TsInt32 *endIndex,
                     TsInt32 *charsLeftToCompose)
{
    TsResult result;
    TsInt32 startSourceIndex, endSourceIndex;
    TsInt32 numCharsComposed;
    TsLineCompParams *lineCompParams;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(charsLeftToCompose);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(startIndex);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(endIndex);
    TS_IF_WIDTH_OUT_OF_RANGE_RETURN_ERR(width);

    *startIndex = 0; /* tentative value to be used if error occurs */
    *endIndex = 0;   /* tentative value to be used if error occurs */
    *charsLeftToCompose = layout->fullText.textInfoArrayLen - layout->numCharsComposed; /* tentative value to be used if error occurs */

    if((layout->mode != TS_LAYOUT_MODE_LINE_BASED) && (layout->mode != TS_LAYOUT_MODE_STRING_BASED))
        return TS_ERR_INVALID_LAYOUT_MODE;

    layout->lineCompParams.width = width;

    if(layout->fullText.textInfoArrayLen == 0)
        return TS_OK;

    lineCompParams = &layout->lineCompParams;

    lineCompParams->ascenderLimit     = ascenderLimit;
    lineCompParams->descenderLimit    = descenderLimit;
    lineCompParams->lineSegmentNumber = lineNumber;
    lineCompParams->preview           = preview;
    /* lineCompParams->startIndex is initialized in TsLayout_composeLineInit() and updated below, it is not an input from the client app. */
    lineCompParams->endIndex          = 0; /* tentative value */

    if(*charsLeftToCompose == 0)
        return TS_ERR_NO_CHARACTERS_LEFT_TO_COMPOSE;

    if(lineCompParams->lineSegmentNumber == layout->numLines)
    {
        /* compose new lines */
        lineCompParams->startIndex = layout->numCharsComposed;
    } else /* error */
    {
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;
    }

    lineCompParams->lineOrigin.x = 0;
    lineCompParams->lineOrigin.y = 0;
    lineCompParams->containerIndex = 0; /* Note: containerIndex is not used for line-based layout */

    lineCompParams->isLastLine = ((layout->mode == TS_LAYOUT_MODE_STRING_BASED) ? TRUE : FALSE);

    result = composeLine(layout);
    TS_CHECK_RESULT(result);

    startSourceIndex = layout->fullText.textInfoArray[lineCompParams->startIndex].sourceIndex;
    endSourceIndex   = layout->fullText.textInfoArray[lineCompParams->endIndex].sourceIndex;
    *startIndex = MIN(startSourceIndex, endSourceIndex); /* give the logical start */
    *endIndex   = MAX(startSourceIndex, endSourceIndex); /* give the logical end */

    numCharsComposed = (lineCompParams->endIndex + 1);
    *charsLeftToCompose = layout->fullText.textInfoArrayLen - numCharsComposed;

    if(!lineCompParams->preview)
    {
        layout->numCharsComposed = numCharsComposed;
        lineCompParams->startIndex = lineCompParams->endIndex + 1;
    }

    return result;
}

TsResult
TsLayout_positionLine(TS_CONST TsLayout *layout, TsInt32 x, TsInt32 y, TsInt32 lineNumber)
{
    TsDisplayListLineEntry *lineEntry;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    if(layout->mode != TS_LAYOUT_MODE_LINE_BASED)
        return TS_ERR_INVALID_LAYOUT_MODE;

    if((lineNumber < 0) || (lineNumber >= layout->numLines))
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;

    if(layout->displayListLines == NULL)
        return TS_ERR;

    lineEntry = layout->displayListLines + lineNumber;

    lineEntry->relLineOrigin.x = x;
    lineEntry->relLineOrigin.y = y;
    lineEntry->absLineOrigin = lineEntry->relLineOrigin;

    return TS_OK;
}

static TsResult
backupDisplayListLinesMalloc(TsLayout *layout, TsInt32 linesToAllocate, TsInt32 linesToCopy)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    TS_SET_MEMSTR(layout->memMgr, "copyDisplayListData (displayListLines)");
    layout->dListBackup.displayListLines = TsMemMgr_malloc(layout->memMgr, sizeof(TsDisplayListLineEntry) * linesToAllocate);
    TS_CLEAR_MEMSTR(layout->memMgr);
    if(layout->dListBackup.displayListLines == NULL)
    {
        return TS_ERR_MALLOC_FAIL;
    }

    /* zero out the new part to prevent UMC reports from Purify on future copies */
    TS_MEMSET(layout->dListBackup.displayListLines + linesToCopy, 0, sizeof(TsDisplayListLineEntry) * (linesToAllocate - linesToCopy));
    layout->dListBackup.displayListLinesAllocated = linesToAllocate;

    return TS_OK;
}

static TsResult
backupDisplayListLines(TsLayout *layout, TsInt32 lineNumber)
{
    TsInt32 linesToCopy;
    TsResult result;
    TsInt32 difference;
    TsInt32 linesToAllocate;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    layout->dListBackup.restoredBackedupLines = FALSE;

    linesToCopy = layout->prevNumLines - lineNumber;

    if(layout->dListBackup.displayListLines == NULL)
    {
        linesToAllocate = (linesToCopy | TS_LINES_GROWTH_MASK) + 1;
        result = backupDisplayListLinesMalloc(layout, linesToAllocate, linesToCopy);
        TS_CHECK_RESULT(result);
    }
    else if(linesToCopy >= layout->dListBackup.displayListLinesAllocated) /* grow the display list lines if necessary */
    {
        difference = linesToCopy - layout->dListBackup.displayListLinesAllocated;
        linesToAllocate = layout->dListBackup.displayListLinesAllocated + ((difference | TS_LINES_GROWTH_MASK) + 1);

        TS_SET_MEMSTR(layout->memMgr, "copyDisplayListData (displayListLines)");
        TsMemMgr_free(layout->memMgr, layout->dListBackup.displayListLines);
        TS_CLEAR_MEMSTR(layout->memMgr);

        result = backupDisplayListLinesMalloc(layout, linesToAllocate, linesToCopy);
        TS_CHECK_RESULT(result);
    }

    /* actually copy the display list lines */
    TS_MEMCPY(layout->dListBackup.displayListLines, &layout->displayListLines[lineNumber], sizeof(TsDisplayListLineEntry) * linesToCopy);
    layout->dListBackup.numLines = linesToCopy;

    return TS_OK;
}

static TsResult
backupDisplayListMalloc(TsLayout *layout, TsInt32 glyphsToAllocate, TsInt32 glyphsToCopy)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    TS_SET_MEMSTR(layout->memMgr, "backupDisplayListMalloc (display list)");
    layout->dListBackup.displayList = TsMemMgr_malloc(layout->memMgr, sizeof(TsDisplayListEntry) * glyphsToAllocate);
    TS_CLEAR_MEMSTR(layout->memMgr);
    if(layout->dListBackup.displayList == NULL)
    {
        return TS_ERR_MALLOC_FAIL;
    }

    /* zero out the new part to prevent UMC reports from Purify on future copies */
    TS_MEMSET(layout->dListBackup.displayList, glyphsToCopy, sizeof(TsDisplayListEntry) * (glyphsToAllocate - glyphsToCopy));
    layout->dListBackup.displayListAllocated = glyphsToAllocate;

    return TS_OK;
}

static TsResult
backupDisplayList(TsLayout *layout)
{
    TsInt32 glyphsToCopy;
    TsInt32 glyphStartIndex;
    TsInt32 difference;
    TsInt32 glyphsToAllocate;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    glyphStartIndex = layout->dListBackup.displayListLines[0].glyphIndex;
    glyphsToCopy = layout->prevDisplayListLength - glyphStartIndex;

    TS_ASSERT(glyphsToCopy > 0);

    /* malloc the memory if we haven't already */
    if(layout->dListBackup.displayList == NULL)
    {
        glyphsToAllocate = (glyphsToCopy | TS_DISPLAY_LIST_GROWTH_MASK) + 1;
        result = backupDisplayListMalloc(layout, glyphsToAllocate, glyphsToCopy);
        TS_CHECK_RESULT(result);
    }
    else if(glyphsToCopy >= layout->dListBackup.displayListAllocated) /* grow the display list if necessary */
    {
        difference = glyphsToCopy - layout->dListBackup.displayListAllocated;
        glyphsToAllocate = layout->dListBackup.displayListAllocated + ((difference | TS_DISPLAY_LIST_GROWTH_MASK) + 1);

        TS_SET_MEMSTR(layout->memMgr, "backupDisplayList (display list)");
        TsMemMgr_free(layout->memMgr, layout->dListBackup.displayList);
        TS_CLEAR_MEMSTR(layout->memMgr);

        result = backupDisplayListMalloc(layout, glyphsToAllocate, glyphsToCopy);
        TS_CHECK_RESULT(result);
    }

    /* actually copy the display list */
    TS_MEMCPY(layout->dListBackup.displayList, &layout->displayList[glyphStartIndex], sizeof(TsDisplayListEntry) * glyphsToCopy);
    layout->dListBackup.displayListLength = glyphsToCopy;

    return TS_OK;
}

static TsResult
adjustBackupDisplayListLinesIndices(TS_CONST TsLayout *layout)
{
    TsInt32 i;
    TsInt32 glyphIndexDelta;
    /* TsInt32 sourceLength; */

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    /* sourceLength = TsText_length(layout->source); */

    glyphIndexDelta = 0 - layout->dListBackup.displayListLines[0].glyphIndex;

    for(i = 0; i < layout->dListBackup.numLines; i++)
    {
        layout->dListBackup.displayListLines[i].glyphIndex += glyphIndexDelta;
        layout->dListBackup.displayListLines[i].startIndex += layout->tiaIndexDelta;
        layout->dListBackup.displayListLines[i].endIndex   += layout->tiaIndexDelta;
        layout->dListBackup.displayListLines[i].minLogicalOrder += layout->tiaIndexDelta;
        layout->dListBackup.displayListLines[i].maxLogicalOrder += layout->tiaIndexDelta;
        layout->dListBackup.displayListLines[i].minSourceIndex += layout->sourceIndexDelta;
        layout->dListBackup.displayListLines[i].maxSourceIndex += layout->sourceIndexDelta;

        /* test code -- please do not remove -- CJC
        TS_ASSERT(layout->dListBackup.displayListLines[i].glyphIndex >= 0);
        TS_ASSERT(layout->dListBackup.displayListLines[i].glyphIndex <= layout->dListBackup.displayListLength);
        TS_ASSERT(layout->dListBackup.displayListLines[i].startIndex >= 0);
        TS_ASSERT(layout->dListBackup.displayListLines[i].startIndex < layout->fullText.textInfoArrayLen);
        TS_ASSERT(layout->dListBackup.displayListLines[i].endIndex >= 0);
        TS_ASSERT(layout->dListBackup.displayListLines[i].endIndex < layout->fullText.textInfoArrayLen);
        TS_ASSERT(layout->dListBackup.displayListLines[i].minLogicalOrder >= 0);
        TS_ASSERT(layout->dListBackup.displayListLines[i].minLogicalOrder <= layout->fullText.textInfoArrayLen);
        TS_ASSERT(layout->dListBackup.displayListLines[i].maxLogicalOrder >= 0);
        TS_ASSERT(layout->dListBackup.displayListLines[i].maxLogicalOrder <= layout->fullText.textInfoArrayLen);
        TS_ASSERT(layout->dListBackup.displayListLines[i].minSourceIndex >= 0);
        TS_ASSERT(layout->dListBackup.displayListLines[i].minSourceIndex < sourceLength);
        TS_ASSERT(layout->dListBackup.displayListLines[i].maxSourceIndex >= 0);
        TS_ASSERT(layout->dListBackup.displayListLines[i].maxSourceIndex < sourceLength);
        */
    }

    return TS_OK;
}

static TsResult
adjustBackupDisplayListIndices(TS_CONST TsLayout *layout)
{
    TsInt32 i;
    /* TsInt32 sourceLength; */

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    /* sourceLength = TsText_length(layout->source); */

    for (i = 0; i < layout->dListBackup.displayListLength; i++)
    {
        layout->dListBackup.displayList[i].sourceIndex  += layout->sourceIndexDelta;
        layout->dListBackup.displayList[i].logicalOrder += layout->tiaIndexDelta;
        /* test code -- please do not remove -- CJC
        TS_ASSERT(layout->dListBackup.displayList[i].sourceIndex >= 0);
        TS_ASSERT(layout->dListBackup.displayList[i].logicalOrder >= 0);
        TS_ASSERT(layout->dListBackup.displayList[i].sourceIndex < sourceLength);
        TS_ASSERT(layout->dListBackup.displayList[i].logicalOrder < layout->fullText.textInfoArrayLen);
        */
    }

    return TS_OK;
}


static TsResult
backupPostChangeDisplayListData(TsLayout *layout)
{
    TsInt32 lineNumber;
    TsInt32 i;
    TsInt32 tiaStartIndexOfPostChangesLine;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    /* make sure we don't try to use these lines if we haven't backed them up */
    layout->dListBackup.numLines = 0;

    if(layout->isLaidOut == FALSE)
        return TS_OK;

    tiaStartIndexOfPostChangesLine = layout->relayoutRange.endIndex + 1 - layout->tiaIndexDelta;
    if(tiaStartIndexOfPostChangesLine >= layout->fullText.textInfoArrayLen)
        return TS_OK;

    if(layout->relayoutRange.endIndex < layout->relayoutRange.startIndex)
        return TS_OK;

    TS_ASSERT(layout->prevNumLines <= layout->displayListLinesAllocated);

    /* IDEA: change the following to a binary search */
    lineNumber = -1;
    for(i = 0; i < layout->prevNumLines; i++)
    {
        if(layout->displayListLines[i].startIndex == tiaStartIndexOfPostChangesLine)
        {
            /* found it */
            lineNumber = i;
            break;
        }
        else if(layout->displayListLines[i].startIndex > tiaStartIndexOfPostChangesLine)
        {
            /* went too far */
            break;
        }
    }
    if(lineNumber == -1)
    {
        /* TS_PRINTF(("first post-change line not found\n")); */
        return TS_OK;
    }

    /* TS_PRINTF(("first post-change line: %ld\n", i)); */

    result = backupDisplayListLines(layout, lineNumber);
    TS_CHECK_RESULT(result);

    result = backupDisplayList(layout);
    TS_CHECK_RESULT(result);

    result = adjustBackupDisplayListLinesIndices(layout);
    TS_CHECK_RESULT(result);

    result = adjustBackupDisplayListIndices(layout);
    TS_CHECK_RESULT(result);

    return TS_OK;
}


TsResult
TsLayout_compose(TsLayout *layout, TsInt32 width, TsLayoutInfo *layoutInfo)
{
    TsResult result;
    TsRect rect;

    if (layoutInfo != NULL)
        TS_MEMSET(layoutInfo, 0, sizeof(TsLayoutInfo));

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_IF_WIDTH_OUT_OF_RANGE_RETURN_ERR(width);

    /* check mode  -- some clients use line-based layout functions to
       find widest line-break sequence prior to calling this function,
       so that mode is allowed here */
    if (!(   (layout->mode == TS_LAYOUT_MODE_BLOCK_BASED)
          || (layout->mode == TS_LAYOUT_MODE_NONE)
          || (layout->mode == TS_LAYOUT_MODE_LINE_BASED)))
        return TS_ERR_INVALID_LAYOUT_MODE;

    layout->mode = TS_LAYOUT_MODE_BLOCK_BASED;
    layout->subMode = TS_LAYOUT_SUBMODE_NONE;

    result = initLayout(layout);
    TS_CHECK_RESULT(result);

    backupPostChangeDisplayListData(layout);

    if(TsLayoutOptions_get1(layout->options, TS_LIMIT_WIDTH_TO_LONGEST_LINEBREAK_SEQUENCE))
    {
        TsInt32 sequenceWidth, sequenceStartSourceIndex, sequenceEndSourceIndex;

        result = TsLayout_getWidthOfLineBreakSequence(layout, &sequenceWidth, &sequenceStartSourceIndex, &sequenceEndSourceIndex, FALSE);
        TS_CHECK_RESULT(result);
        if(sequenceWidth < width)
        {
            width = sequenceWidth;
        }
    }

    if(0 == TsDynamicArray_length(&layout->containers))
    {
        TsTextContainer *container;
        TsInt32 containerID;
        TsPoint containerOrigin;

        /* allocate the internal container */
        container = TsTextContainer_newex(layout->memMgr);
        if (container == NULL)
            return TS_ERR_MALLOC_FAIL;

        /* add the container to the layout */
        containerID = 0x1234; /* arbitrary ID */
        containerOrigin.x = 0;
        containerOrigin.y = 0;

        result = TsLayout_addContainerToLayout(layout, container, containerID, containerOrigin);
        TS_CHECK_RESULT(result);

        /* set the container's size (width & height) */
        result = TsTextContainer_setSize(container, width, TS_INT32_MAX);
        TS_CHECK_RESULT(result);

        /* remove the local reference count from the container, the layout holds a reference to it */
        TsTextContainer_releaseHandle(container);
    }
    else
    {
        TsTextContainerMap *cm;

        cm = TsDynamicArray_element(&layout->containers, 0);
        if(cm != NULL)
        {
            /* (re)set the container's size (width & height) */
            result = TsTextContainer_setSize(cm->container, width, TS_INT32_MAX);
            TS_CHECK_RESULT(result);

            cm->containerOrigin.x = 0;
            cm->containerOrigin.y = 0;
        }
    }

    /* set the composition rectangle */
    rect.x1 = TS_INT32_MIN;
    rect.y1 = TS_INT32_MIN;
    rect.x2 = TS_INT32_MAX;
    rect.y2 = TS_INT32_MAX;

    /* do the work */
    result = composeContainers(layout, &rect);
    TS_CHECK_RESULT(result);

    /* set the absolute origin of the lines */
    result = setOriginOfLines(layout);
    TS_CHECK_RESULT(result);

    if(layoutInfo != NULL)
    {
        result = getLayoutInfo(layout, layoutInfo);
        TS_CHECK_RESULT(result);
    }

    if(layout->containerParams.couldNotFit || layout->containerParams.isFull)
    {
        /* compose didn't finish, so don't try to reuse displayList later */
        layout->isLaidOut = FALSE;
    } else
    {
        /* OK to reuse displayList contents for fast recompose */
        layout->isLaidOut = TRUE;
        layout->prevNumLines = layout->numLines;
        layout->prevDisplayListLength = layout->displayListLength;
    }

    return result;
}

static void detectSingleLineTruncation(TsLayout *layout)
{
    if ((layout != NULL) && (TS_SINGLE_LINE_TRUNCATION_NONE != TsLayoutOptions_getSingleLineTruncation(layout->options)) &&
        (1 == TsDynamicArray_length(&layout->containers)) &&
        (0 != TsLayoutOptions_getTruncationChar(layout->options)))
    {
        TsContainerParams *containerParams;

        containerParams = &layout->containerParams;
        containerParams->index = 0;

        if (TS_OK == getContainer(layout, containerParams))
        {
            /* must have max lines = 1 and no anchored objects */
            if ((1 == containerParams->maxLines) && (0 == TsTextContainer_getAnchoredShapeCount(containerParams->pointer)))
            {
                layout->subMode = TS_LAYOUT_SUBMODE_SINGLE_LINE_TRUNCATION;
            }
        }
    }
}

TsResult
TsLayout_composeContainers(TsLayout *layout, TsRect *composeRect)
{
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    /*ToDo: enable when composeRect is used */
    /*TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(composeRect); */

    layout->isLaidOut = FALSE; /* don't try to reuse displayList contents for fast recompose */

    /* check mode */
    if (layout->mode != TS_LAYOUT_MODE_CONTAINER_BASED)
        return TS_ERR_INVALID_LAYOUT_MODE;

    layout->mode = TS_LAYOUT_MODE_CONTAINER_BASED;
    layout->subMode = TS_LAYOUT_SUBMODE_NONE;

    /* detect single line truncation */
    detectSingleLineTruncation(layout);

    result = initLayout(layout);
    TS_CHECK_RESULT(result);

    result = composeContainers(layout, composeRect);
    TS_CHECK_RESULT(result);

    result = setOriginOfLines(layout);
    TS_CHECK_RESULT(result);

    return result;
}

TsResult
TsLayout_getLayoutInfo(TS_CONST TsLayout *layout, TsLayoutInfo *layoutInfo)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layoutInfo);

    TS_MEMSET(layoutInfo, 0, sizeof(TsLayoutInfo));

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    if(layout->mode == TS_LAYOUT_MODE_LINE_BASED)
        return TS_ERR_INVALID_LAYOUT_MODE;

    return getLayoutInfo(layout, layoutInfo);
}

/* String based layout functions */

TsFontStyle* 
TsLayout_getInitialCFRFontStyle(TS_CONST TsLayout *layout, TS_CONST TsFontStyle *fontStyle, TsTag language)
{
    TsFont *cfeFont;
    TsFont *font;
    TsFontStyle *internalFontStyle;
    TsFontParam fontParam ;

    TS_ASSERT_AND_RETURN_NULL_IF_NULL(layout)
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(fontStyle)

    if(!TsFontStyle_isCFRfontStyle(fontStyle))
        return NULL;

    font = TsFontStyle_getFont(fontStyle);
    TS_RETURN_NULL_IF_NULL(font);

    cfeFont = TsFont_getCfeElement(font, 0, language);
    if(cfeFont == NULL)
    {
        TsFont_releaseHandle(font);
        return NULL;
    }
    TsFont_releaseHandle(font);

    TsFontStyle_getFontParams(fontStyle, &fontParam);

    internalFontStyle = TsFontStyleMgr_getFontStyle(layout->internalFontStyleMgr, cfeFont, &fontParam);
    if(internalFontStyle == NULL)
    {
        TsFont_releaseHandle(cfeFont);
        return NULL;
    }
    TsFont_releaseHandle(cfeFont);

    return internalFontStyle;
}

static TsResult
initializeTextStringBased(TsLayout *layout, void *string, TsInt32 nUnits,
                        TsEncoding encoding, TsFontStyle *fontStyle, TS_CONST TsStringParams *params, TsFixed *orientation)
{
    TsResult result;
    TsBool isCFRPresent = FALSE;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontStyle)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(string)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(orientation)

#ifndef TS_DISABLE_CFR
    if(layout->source != NULL)
    {
        isCFRPresent = TS_GET_FLAG(layout->source->properties, TS_TEXT_HAS_CFR_FONTSTYLE);
    }

    if(TsFontStyle_isCFRfontStyle(fontStyle))
    {
        TsFontStyle *internalFontStyle;

        if(layout->source == NULL || !isCFRPresent)
        {
            TsText_delete(layout->source);
            layout->source = TsRichText_new(layout->memMgr);
            TS_RETURN_ERROR_IF_NULL(layout->source, TS_ERR_DATA_HAS_NULL_PTR);
        }

        result = TsRichText_initStringBasedMode(layout->source, string, nUnits, encoding, fontStyle, params);
        TS_CHECK_RESULT(result);

        if(params == NULL)
        {
            internalFontStyle = TsLayout_getInitialCFRFontStyle(layout, fontStyle, TS_DEFAULT_LANGUAGE);
        }
        else
        {
            internalFontStyle = TsLayout_getInitialCFRFontStyle(layout, fontStyle, params->language);
        }
        TS_RETURN_ERROR_IF_NULL(internalFontStyle, TS_ERR_DATA_HAS_NULL_PTR);

        result = TsText_setInternalFontStyle(layout->source, internalFontStyle, TS_START_OF_TEXT, TS_END_OF_TEXT);

        if(TS_IS_ERROR(result))
        {
            TsFontStyle_releaseHandle(internalFontStyle);
            return result;
        }

        fontStyle = internalFontStyle;
        TsFontStyle_releaseHandle(internalFontStyle);
    }
    else
#endif /* TS_DISABLE_CFR */

    {
        if(layout->source == NULL || isCFRPresent)
        {
            TsText_delete(layout->source);
            layout->source = TsSimpleText_new(layout->memMgr);
            TS_RETURN_ERROR_IF_NULL(layout->source, TS_ERR_ARGUMENT_IS_NULL_PTR);
        }

        result = TsSimpleText_init(layout->source, string, nUnits, encoding, fontStyle, params);
    }

    *orientation = TsFontStyle_getFixedMetric(fontStyle, TS_FONT_ORIENTATION);

    return result;
}

TsResult
TsLayout_composeString(TsLayout *layout, void *string, TsInt32 nUnits,
                        TsEncoding encoding, TsFontStyle *fontStyle, TsInt32 maxWidth,
                        TsAlignType alignment, TS_CONST TsStringParams *stringParams, TsStringInfo *info)
{
    TsResult result;
    TsBool isRotated;
    TsFixed orientation;
    TsInt32 startIndex, endIndex, charsLeftToCompose;
    TsDisplayListLineEntry *lineEntry;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontStyle)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(string)
    /* params and info are allowed to be NULL */

    if (layout->mode != TS_LAYOUT_MODE_STRING_BASED)
        return (TS_ERR_INVALID_LAYOUT_MODE);

    if (nUnits < 0)
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);

    charsLeftToCompose = 0;

    result = initializeTextStringBased(layout, string, nUnits, encoding, fontStyle, stringParams, &orientation);
    TS_CHECK_RESULT(result);

    if (nUnits == 0)
    {
        /* reset some layout parameters (since nUnits is 0, much of the compose
           process is skipped, so these wouldn't otherwise be updated) */
        resetLayout(layout);
        if (info != NULL)
        {
            TS_MEMSET(info, 0, sizeof(TsStringInfo));
        }
        return (TS_OK);
    }

    if (maxWidth == 0)
        maxWidth = TS_MAXIMUM_COMPOSITION_WIDTH;

    /* set this in case calling TsLayout_getStringWidth is mixed with calling this function */
    layout->subMode = TS_LAYOUT_SUBMODE_NONE;

    isRotated = orientation == 0 ? FALSE : TRUE;

    /* initialize the layout parameters */
    layout->lineCompParams.width = maxWidth;

    /* set properties */
    layout->properties = 0;
    if (maxWidth != TS_MAXIMUM_COMPOSITION_WIDTH)
        TS_SET_FLAG(layout->properties, TS_LAYOUT_TRUNCATING);
    if (isRotated)
        TS_SET_FLAG(layout->properties, TS_LAYOUT_IS_ROTATED);

    if (stringParams != NULL)
    {
        if (stringParams->direction != TS_NEUTRAL_DIRECTION)
            TS_SET_FLAG(layout->properties, TS_LAYOUT_NEEDS_BIDI);
    }
    if (TsLayoutOptions_get1(layout->options, TS_INSERT_TRUNCATION_CHAR_IF_LINE_FEED))
        TS_SET_FLAG(layout->properties, TS_LAYOUT_TRUNC_CHAR_ON_NL);
    result = initLayoutStringBased(layout);
    if (TS_IS_ERROR(result))
    {
        /* TODO: handle error: should there be a clear text function as part of funcs? */
        return result;
    }

    layout->lineCompParams.startIndex = 0;
    layout->lineCompParams.accumulateDirection = TS_GLYPH_ADVANCE_X_POS;
    layout->lineCompParams.truncationCode = TS_TRUNCATION_NONE;
    layout->lineCompParams.xAdvanceIsNegative = FALSE;

    /* set some more parameters if the text is rotated */
    if (isRotated)
    {
        TsFixed fixedScale;

        fixedScale = setAccumulateDirection(layout, orientation);

        if (maxWidth != TS_MAXIMUM_COMPOSITION_WIDTH)
        {
            /* scale the maxwidth to adjust for the angle that the text is at */
            TsFixed temp;
            temp = TsFixed_mul(TsFixed_init(maxWidth), fixedScale);
            maxWidth = TsFixed_round(temp);
            maxWidth = MIN(maxWidth, TS_MAXIMUM_COMPOSITION_WIDTH);
        }
    }

    /* do the work */
    result = TsLayout_composeLine(layout, maxWidth, TS_INT32_MIN, TS_INT32_MAX, 0,
                                  FALSE, &startIndex, &endIndex, &charsLeftToCompose);
    if (TS_IS_ERROR(result))
    {
        /* TODO: handle error: should there be a clear text function as part of funcs? */
        return result;
    }

    if(layout->displayListLines == NULL)
        return TS_ERR;

    lineEntry = &layout->displayListLines[0]; /* we know it is always line 0 */

    /* adjust the line origin according to the alignment */
    if ((!isRotated) && (alignment == TS_ALIGN_DEFAULT))
    {
        /* simple case (not rotated, default alignment) */
        lineEntry->relLineOrigin.y -= TsFixed_round(lineEntry->baseline);
    }
    else
    {
        /* this function handles other cases */
        setAlignmentOffset(layout, lineEntry, alignment, orientation);
    }

    /* fill in info structure if passed in */
    if (info != NULL)
    {
        info->advance = layout->lineCompParams.advance;
        info->nCharsConsumed = layout->fullText.textInfoArrayLen - charsLeftToCompose;
        info->nUnitsConsumed = nUnits;
        info->truncation = layout->lineCompParams.truncationCode;

        if (charsLeftToCompose != 0)
        {
            /* TODO: replace this with a new TsRichText function to get numUnits) */
            /* that way we don't have to generate a new string */
            TsString s;
            TsString_initByRef(&s, string, nUnits, encoding);
            info->nUnitsConsumed = TsString_getNumUnits(&s, info->nCharsConsumed);
        }
    }

    return (TS_OK);
}

TsResult
TsLayout_composeEllipsizedString(TsLayout *layout, void *string, TsInt32 nUnits,
                        TsEncoding encoding, TsFontStyle *fontStyle, TsInt32 maxWidth,
                        TsAlignType alignment, TS_CONST TsStringParams *params,  TsStringInfo *info)
{
    TsResult result;
    TsBool isRotated, setTruncChar = FALSE;
    TsFixed orientation;
    TsInt32 startIndex, endIndex, charsLeftToCompose;
    TsDisplayListLineEntry *lineEntry;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontStyle)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(string)
    /* params and info are allowed to be NULL */

    if (layout->mode != TS_LAYOUT_MODE_STRING_BASED)
        return (TS_ERR_INVALID_LAYOUT_MODE);

    if (nUnits < 0)
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);

    if ((maxWidth <= 0) || (maxWidth >= TS_MAXIMUM_COMPOSITION_WIDTH))
    {
        /*TS_PRINTF_DEBUG(("ERROR -- width must be passed to TsLayout_composeEllipsizedString."));*/
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
    }

    charsLeftToCompose = 0;

    result = initializeTextStringBased(layout, string, nUnits, encoding, fontStyle, params, &orientation);
    TS_CHECK_RESULT(result);

    if (nUnits == 0)
    {
        /* reset some layout parameters (since nUnits is 0, much of the compose
           process is skipped, so these wouldn't otherwise be updated) */
        resetLayout(layout);
        if (info != NULL)
        {
            TS_MEMSET(info, 0, sizeof(TsStringInfo));
        }
        return (TS_OK);
    }

    /* set this in case calling TsLayout_getStringWidth is mixed with calling this function */
    layout->subMode = TS_LAYOUT_SUBMODE_NONE;

    isRotated = orientation == 0 ? FALSE : TRUE;

    /* initialize the layout parameters */
    layout->lineCompParams.width = maxWidth;

    /* set properties */
    layout->properties = 0;

    TS_SET_FLAG(layout->properties, TS_LAYOUT_TRUNCATING);
    if (isRotated)
        TS_SET_FLAG(layout->properties, TS_LAYOUT_IS_ROTATED);

    if (params != NULL)
    {
        if (params->direction != TS_NEUTRAL_DIRECTION)
            TS_SET_FLAG(layout->properties, TS_LAYOUT_NEEDS_BIDI);
    }

    result = initLayoutStringBased(layout);
    if (TS_IS_ERROR(result))
    {
        /* TODO: handle error: should there be a clear text function as part of funcs? */
        return result;
    }

    layout->lineCompParams.startIndex = 0;
    layout->lineCompParams.accumulateDirection = TS_GLYPH_ADVANCE_X_POS;
    layout->lineCompParams.truncationCode = TS_TRUNCATION_NONE;
    layout->lineCompParams.xAdvanceIsNegative = FALSE;

    /* set some more parameters if the text is rotated */
    if (isRotated)
    {
        TsFixed fixedScale;
        TsFixed temp;

        fixedScale = setAccumulateDirection(layout, orientation);

        /* scale the maxwidth to adjust for the angle that the text is at */
        temp = TsFixed_mul(TsFixed_init(maxWidth), fixedScale);
        maxWidth = TsFixed_round(temp);
        maxWidth = MIN(maxWidth, TS_MAXIMUM_COMPOSITION_WIDTH);
    }

    /* set internal option flag */
    if (layout->options != NULL)
    {
        TS_SET_OPTION2(layout->options->layoutFlags2, TS_ELLIPSIZE_IN_MIDDLE);
    }
    else
    {
        TS_PRINTF_DEBUG(("ERROR -- NULL layout options TsLayout_composeEllipsizedString (will not ellipsize)."));
    }

    /* set truncation character to ellipsis if there isn't one already */
    if (0 == TsLayoutOptions_getTruncationChar(layout->options))
    {
        setTruncChar = TRUE;
        TsLayoutOptions_setTruncationChar(layout->options, TS_CHAR_HORIZONTAL_ELLIPSIS);
    }

    /* compose the text */
    result = TsLayout_composeLine(layout, maxWidth, TS_INT32_MIN, TS_INT32_MAX, 0,
                                  FALSE, &startIndex, &endIndex, &charsLeftToCompose);

    /* clear internal option flag */
    if (layout->options != NULL)
    {
        TS_CLEAR_OPTION2(layout->options->layoutFlags2, TS_ELLIPSIZE_IN_MIDDLE);
    }
    if (setTruncChar)
        TsLayoutOptions_setTruncationChar(layout->options, 0x0);

    if (TS_IS_ERROR(result))
    {
        /* TODO: handle error: should there be a clear text function as part of funcs? */
        return result;
    }

    if (layout->displayListLines == NULL)
        return TS_ERR;

    lineEntry = &layout->displayListLines[0]; /* we know it is always line 0 */

    /* adjust the line origin according to the alignment */
    if ((!isRotated) && (alignment == TS_ALIGN_DEFAULT))
    {
        /* simple case (not rotated, default alignment) */
        lineEntry->relLineOrigin.y -= TsFixed_round(lineEntry->baseline);
    }
    else
    {
        /* this function handles other cases */
        setAlignmentOffset(layout, lineEntry, alignment, orientation);
    }

    /* fill in info structure if passed in */
    if (info != NULL)
    {
        info->advance = layout->lineCompParams.advance;
        info->nCharsConsumed = layout->maxSourceIndex+1;
        info->nUnitsConsumed = nUnits;
        info->truncation = layout->lineCompParams.truncationCode;

        if (charsLeftToCompose != 0)
        {
            /* TODO: replace this with a new TsRichText function to get numUnits) */
            /* that way we don't have to generate a new string */
            TsString s;
            TsString_initByRef(&s, string, nUnits, encoding);
            info->nUnitsConsumed = TsString_getNumUnits(&s, info->nCharsConsumed);
        }
    }

    return (TS_OK);
}

static TsResult
getStringWidthInternal(TsLayout *layout,
                        void *string, TsInt32 nUnits, TsEncoding encoding,
                        TsFontStyle *fontStyle, TsBool ignoreNewLines,
                        TS_CONST TsStringParams *stringParams, TsInt32 *width)
{
    TsBool isRotated;
    TsFixed orientation, scaleFactor;
    TsResult result;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(string)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(fontStyle)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(width)

    if((layout->mode != TS_LAYOUT_MODE_NONE) && (layout->mode != TS_LAYOUT_MODE_STRING_BASED))
        return TS_ERR_INVALID_LAYOUT_MODE;

    if(nUnits < 0)
        return TS_ERR_ARGUMENT_OUT_OF_RANGE;
    if(nUnits == 0)
    {
        *width = 0;
        return TS_OK;
    }

    /* Skip quick string width calculation in case of CFR font */
    if(!TsFontStyle_isCFRfontStyle(fontStyle))
    {
        orientation = TsFontStyle_getFixedMetric(fontStyle, TS_FONT_ORIENTATION);
        isRotated = orientation == 0 ? FALSE : TRUE;

    /* check if string width can be calculated simply and return basic width calculation if so */
        if(!isRotated && quickGetStringWidth(string, nUnits, encoding, fontStyle, width))
            return TS_OK;
    }

    result = initializeTextStringBased(layout, string, nUnits, encoding, fontStyle, stringParams, &orientation);
    TS_CHECK_RESULT(result);

    isRotated = orientation == 0 ? FALSE : TRUE;
    scaleFactor = 0;

    layout->mode = TS_LAYOUT_MODE_STRING_BASED;
    layout->subMode = TS_LAYOUT_SUBMODE_GET_WIDTH_ONLY;
    layout->properties = 0;

    /* Note: Uncomment the following line to forcibly disable normalization.
             As of 11 October 2007, it only makes a 2% improvement in speed for a large Latin corpus. */
    /* TsLayoutOptions_set(layout->options, TS_DISABLE_NORMALIZATION, TRUE); */

    /* set properties */
    layout->properties = 0;
    if (isRotated)
        TS_SET_FLAG(layout->properties, TS_LAYOUT_IS_ROTATED);

    result = initLayoutStringBased(layout);
    TS_CHECK_RESULT(result);

    layout->lineCompParams.startIndex = 0;
    layout->lineCompParams.accumulateDirection = TS_GLYPH_ADVANCE_X_POS;
    layout->lineCompParams.truncationCode = TS_TRUNCATION_NONE;
    layout->lineCompParams.xAdvanceIsNegative = FALSE;
    if(isRotated)
        scaleFactor = setAccumulateDirection(layout, orientation);

    if(!ignoreNewLines)
    {
        TsInt32 startSourceIndex, endSourceIndex;
        result = TsLayout_getWidthOfRemainingTextUntilMandatoryLineBreak(layout, width, &startSourceIndex, &endSourceIndex);
    }
    else
    {
        result = TsLayout_getWidthOfString(layout, width);
    }
    TS_CHECK_RESULT(result);

    if(isRotated)
        *width = TsFixed_div(*width, scaleFactor);

    return(TS_OK);
}

TsResult
TsLayout_getStringWidthExtended(TsLayout *layout,
                        void *string, TsInt32 nUnits, TsEncoding encoding,
                        TsFontStyle *fontStyle, TS_CONST TsStringParams *stringParams, TsInt32 *width)
{
    return(getStringWidthInternal(layout, string, nUnits, encoding, fontStyle, FALSE, stringParams, width));
}

TsResult
TsLayout_getStringWidth(TsLayout *layout,
                        void *string, TsInt32 nUnits, TsEncoding encoding,
                        TsFontStyle *fontStyle, TsInt32 *width)
{
    return(getStringWidthInternal(layout, string, nUnits, encoding, fontStyle, FALSE, NULL, width));
}

TsResult
TsLayout_getStringWidthIgnoringNewlinesEx(TsLayout *layout,
                        void *string, TsInt32 nUnits, TsEncoding encoding,
                        TsFontStyle *fontStyle, TS_CONST TsStringParams *stringParams, TsInt32 *width)
{
    return(getStringWidthInternal(layout, string, nUnits, encoding, fontStyle, TRUE, stringParams, width));
}

TsResult
TsLayout_getStringWidthIgnoringNewlines(TsLayout *layout,
                        void *string, TsInt32 nUnits, TsEncoding encoding,
                        TsFontStyle *fontStyle, TsInt32 *width)
{
    return(getStringWidthInternal(layout, string, nUnits, encoding, fontStyle, TRUE, NULL, width));
}

TsResult
TsLayout_drawStringExtended(TsLayout *layout,
                        void *string, TsInt32 nUnits, TsEncoding encoding,
                        TsFontStyle *fontStyle, TsDC *dc, TsInt32 x, TsInt32 y, TsAlignType alignment,
                        TS_CONST TsDrawGlyphParams *drawParams, TS_CONST TsStringParams *stringParams)
{
    TsResult result;

    /* parameter checking is done by composeString and displayString */

    result = TsLayout_composeString(layout, string, nUnits,
                                    encoding, fontStyle, 0,
                                    alignment, stringParams, NULL);
    TS_CHECK_RESULT(result);

    result = TsLayout_displayString(layout, dc, x, y, drawParams);

    return result;
}

TsResult
TsLayout_drawString(TsLayout *layout,
                        void *string, TsInt32 nUnits, TsEncoding encoding,
                        TsFontStyle *fontStyle, TsDC *dc, TsInt32 x, TsInt32 y,
                        TS_CONST TsDrawGlyphParams *drawParams)
{
    return(TsLayout_drawStringExtended(layout, string, nUnits, encoding, fontStyle, dc, x, y, TS_ALIGN_LEFT | TS_ALIGN_TOP, drawParams, NULL));
}

TsResult
TsLayout_drawEllipsizedStringExtended(TsLayout *layout,
                        void *string, TsInt32 nUnits, TsEncoding encoding,
                        TsFontStyle *fontStyle, TsDC *dc, TsInt32 x, TsInt32 y, TsInt32 maxWidth,
                        TsAlignType alignment, TS_CONST TsDrawGlyphParams *drawParams, TS_CONST TsStringParams *stringParams)
{
    TsResult result;

    /* parameter checking is done by composeString and displayString */

    result = TsLayout_composeEllipsizedString(layout, string, nUnits,
                                    encoding, fontStyle, maxWidth,
                                    alignment, stringParams,
                                    NULL);
    TS_CHECK_RESULT(result);

    result = TsLayout_displayString(layout, dc, x, y, drawParams);

    return result;
}

TsResult
TsLayout_drawEllipsizedString(TsLayout *layout,
                        void *string, TsInt32 nUnits, TsEncoding encoding,
                        TsFontStyle *fontStyle, TsDC *dc, TsInt32 x, TsInt32 y,
                        TsInt32 maxWidth, TS_CONST TsDrawGlyphParams *drawParams)
{
    return(TsLayout_drawEllipsizedStringExtended(layout, string, nUnits, encoding, fontStyle, dc, x, y, maxWidth, TS_ALIGN_LEFT | TS_ALIGN_TOP, drawParams, NULL));
}


/*lint -fpn*/ /* turn off checking for NULL pointer issues */
