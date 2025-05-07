/*****************************************************************************
 *
 *  tslaysgm.c  - Layout object "store glyph metrics" method
 *
 *  Copyright (C) 2006, 2009, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential
 *
 ****************************************************************************/

#include "pvlayout.h"
#include "pvshapertext.h"

static void
setNOPGlyph(TsTextProcessInfo *tIAp)
{
    tIAp->glyphID = TsGlyphID_NOP;
    tIAp->advance.x = 0;
    tIAp->advance.y = 0;
    tIAp->boundingBox.x1 = 0;
    tIAp->boundingBox.y1 = 0;
    tIAp->boundingBox.x2 = 0;
    tIAp->boundingBox.y2 = 0;
    TS_CLEAR_FLAG(tIAp->flags, TS_TPI_FLAG_BB_MAX);
    TS_SET_FLAG(tIAp->flags, TS_TPI_FLAG_BB_EXACT);
}

static void
setImageGlyph(
    TsTextProcessInfo *tIAp,
    TS_CONST TsInlineImageMetrics *imageMetrics
)
{
    tIAp->glyphID = TsGlyphID_NOP;
    tIAp->advance.x = imageMetrics->xAdvance;
    tIAp->advance.y = imageMetrics->yAdvance;
    tIAp->boundingBox = imageMetrics->boundingBox;
    TS_CLEAR_FLAG(tIAp->flags, TS_TPI_FLAG_BB_MAX);
    TS_SET_FLAG(tIAp->flags, TS_TPI_FLAG_BB_EXACT);
}

static TsResult
setNormalGlyph(TsTextProcessInfo *tIAp, TsFontStyle *style, TsGlyphMetrics *metrics, TsBool useExactBB)
{
    if (tIAp->glyphID == TsGlyphID_NOP)
    {
        tIAp->advance.x = 0;
        tIAp->advance.y = 0;
        tIAp->boundingBox.x1 = 0;
        tIAp->boundingBox.x2 = 0;
        tIAp->boundingBox.y1 = 0;
        tIAp->boundingBox.y2 = 0;
        TS_CLEAR_FLAG(tIAp->flags, TS_TPI_FLAG_BB_MAX);
        TS_SET_FLAG(tIAp->flags, TS_TPI_FLAG_BB_EXACT);
    }
    else
    {
        if (!useExactBB)
        {
            TsResult result;

            result = TsFontStyle_getBoundingBox(style, &tIAp->boundingBox);
            TS_CHECK_RESULT(result);

            TS_CLEAR_FLAG(tIAp->flags, TS_TPI_FLAG_BB_EXACT);
            TS_SET_FLAG(tIAp->flags, TS_TPI_FLAG_BB_MAX);

            result = TsFontStyle_getGlyphAdvance(style, tIAp->glyphID, &tIAp->advance);
            TS_CHECK_RESULT(result);
        }
        else
        {
            TsResult result;

            result = TsFontStyle_getGlyphMetrics(style, tIAp->glyphID, metrics);
            
            if (result == TS_ERR_GLYPHMAP_NOT_FOUND)
            {
                result = TS_OK;
            }

            TS_CHECK_RESULT(result);

            tIAp->advance.x = metrics->pixelAdvance.x;
            tIAp->advance.y = metrics->pixelAdvance.y;
            tIAp->boundingBox = metrics->boundingBox;
        }
    }
    return TS_OK;
}

TsResult
TsLayout_getInlineImageHandle(TS_CONST TsLayout *layout, TsInt32 index, TsInt32 *startIndex, TsInt32 *endIndex, TsUInt32 *handle)
{
    TsResult result;
    TsInt32 i, numImages, start, end;
    TsInlineImageData *imgData;

    *handle = 0;
    start = TS_START_OF_TEXT;
    end = TS_END_OF_TEXT;

    result = TS_ERR_INVALID_INLINE_IMAGE_INDEX;

    numImages = TsDynamicArray_length(&layout->inlineImageData);

    for (i = 0; i < numImages; i++)
    {
        imgData = TsDynamicArray_element(&layout->inlineImageData, i);
        if (imgData != NULL)
        {
            if (imgData->index == index)
            {
                result = TS_OK;
                *handle = imgData->imageHandle;
                end = imgData->index;
                start = imgData->index;
            }
            else if (imgData->index < index)
                start = imgData->index+1;
            else
            {
                end = imgData->index-1;
                break;
            }
        }
    }

    if (startIndex != NULL)
        *startIndex = start;
    if (endIndex != NULL)
        *endIndex = end;

    return result;
}

TsResult
TsLayout_setInlineImageHandle(TsLayout *layout, TsInt32 index, TsInt32 length, TsUInt32 imageID, TsTag sourceTag)
{
    TsResult result;
    TsInlineImageID inlineImageID;
    TsInlineImageMetrics imageMetrics;
    TsFontStyle *style;
    TsUInt32 handle;
    TsTag language;

    /* if we don't have all the callbacks we need, there's no point in trying to do this */
    if((layout->inlineImageCallbacks.getInlineImage == NULL) ||
       (layout->inlineImageCallbacks.drawInlineImage == NULL) ||
       (layout->inlineImageCallbacks.releaseInlineImage == NULL))
        return TS_ERR_INLINE_IMAGE_CALLBACKS_NOT_SET;

    if(imageID == 0)
        return TS_ERR;

    /* get the fontStyle at the given index */
    style = TsText_getFontStyle(layout->source, index, NULL, NULL);
    if(style == NULL)
        return TS_ERR;

    /* get the language at the given index */
    language = TsText_getLanguage(layout->source, index, NULL, NULL);

    if(TsFontStyle_isCFRfontStyle(style))
    {
        TsFontStyle *internalFontStyle;
        internalFontStyle = TsLayout_getInitialCFRFontStyle(layout, style, language);

        TsFontStyle_releaseHandle(style);
        TS_RETURN_ERROR_IF_NULL(internalFontStyle, TS_ERR);

        style = internalFontStyle;
    }

    inlineImageID.imageID = imageID;
    inlineImageID.fontStyle = style;
    inlineImageID.sourceTag = sourceTag;
    inlineImageID.xSize = inlineImageID.ySize = TsFontStyle_getFixedMetric(style, TS_FONT_Y_SIZE);

    result = layout->inlineImageCallbacks.getInlineImage(layout->inlineImageCallbacks.view, NULL,
                                                         &inlineImageID, &imageMetrics, &handle);
    if(result == TS_OK)
    {
        result = TsLayout_setInlineImageMetrics(layout, handle, &imageMetrics);
    }

    TsFontStyle_releaseHandle(style);

    if(result == TS_OK)
    {
        TsInlineImageData id;
        TsIndex foundIndex;

        id.imageHandle = handle;
        id.imageID = imageID;
        id.index = index;

        foundIndex = TsDynamicArray_findIndex(&layout->inlineImageData, &id);
        if (-1 == foundIndex)
        {
            TsInt32 i;

            /* insert it */
            for (i = 0; i < length; i++, id.index++)
            {
                if (-1 == TsDynamicArray_insert(&layout->inlineImageData, &id))
                {
                    result = TS_ERR_REALLOC_FAIL;
                    break;
                }
            }
        }
        else
        {
            /* replace it */
            result = TsDynamicArray_replace(&layout->inlineImageData, &id, foundIndex);
        }
    }

    return result;
}

typedef struct TsGraphemeInfo_
{
    TsInt32 startIndex;
    TsInt32 endIndex;
    TsFixed advanceWidth;
    TsFixed leftExtent;  /* amount of bounding box left of origin */
    TsFixed rightExtent; /* amount of bounding box right of advance width */
    TsBool isRTL;        /* is a right-to-left grapheme that will get reordered by the bidi algorithm */
} TsGraphemeInfo;

static void
getGraphemeInfo(TS_CONST TsLayout *layout, TsGraphemeInfo *graphemeInfo, TsInt32 startIndex, TsInt32 endIndex)
{
    TsInt32 index;
    TsFixed currXAdvance;
    TsTextProcessInfo *tIAp;
    TsFixed minX1, maxX2;

    TS_MEMSET(graphemeInfo, 0, sizeof(TsGraphemeInfo));

    minX1 = 0;
    maxX2 = 0;
    currXAdvance = 0;
    tIAp = &layout->chunkOfText.textInfoArray[startIndex];
    graphemeInfo->startIndex = startIndex;
    graphemeInfo->isRTL = TS_IS_ODD(tIAp->bidiLevel);

    /* find the grapheme's start index
       NOTE: could have NOPs in between the last grapheme end and the next grapheme start
             (e.g. between the glyphs for "\u0915\u094D\u0930\u093F" and "\u0938"
                   in "\u0915\u094D\u0930\u093F\u0938")
             see also moveBoundaryFlagsToRealGlyphs()       */
    graphemeInfo->startIndex = startIndex;
    for(index = startIndex; index <= endIndex; index++, tIAp++)
    {
        if ((tIAp->boundaryFlags & TS_GRAPHEME_START) != 0)
        {
            graphemeInfo->startIndex = index;
            break;
        }
    }

    /* find the grapheme's end index */
    graphemeInfo->endIndex = graphemeInfo->startIndex;
    for(index = graphemeInfo->startIndex; index <= endIndex; index++, tIAp++)
    {
        if ((tIAp->boundaryFlags & TS_GRAPHEME_END) != 0)
        {
            graphemeInfo->endIndex = index;
            break;
        }
    }

    if(graphemeInfo->isRTL)
    {
        /* handle a right-to-left grapheme that will get reordered by the bidi algorithm */
        tIAp = &layout->chunkOfText.textInfoArray[graphemeInfo->endIndex];
        for(index = graphemeInfo->endIndex; index >= graphemeInfo->startIndex; index--, tIAp--)
        {
            currXAdvance -= tIAp->advance.x;
            if(tIAp->advance.x != 0) /* don't include extends of diacritics */
            {
                if ((TsFixed_init(tIAp->boundingBox.x1) + currXAdvance) < minX1)
                    minX1 = TsFixed_init(tIAp->boundingBox.x1) + currXAdvance;

                if ((TsFixed_init(tIAp->boundingBox.x2) + currXAdvance) > maxX2)
                    maxX2 = TsFixed_init(tIAp->boundingBox.x2) + currXAdvance;
            }
        }
        if(maxX2 < 0)
            graphemeInfo->rightExtent = (0 - maxX2);

        if(minX1 < currXAdvance)
            graphemeInfo->leftExtent = (currXAdvance - minX1);

        graphemeInfo->advanceWidth = (0 - currXAdvance);
    } else
    {
        /* handle a left-to-right grapheme */
        tIAp = &layout->chunkOfText.textInfoArray[graphemeInfo->startIndex];
        for(index = graphemeInfo->startIndex; index <= graphemeInfo->endIndex; index++, tIAp++)
        {
            if(tIAp->advance.x != 0) /* don't include extends of diacritics */
            {
                if ((TsFixed_init(tIAp->boundingBox.x1) + currXAdvance) < minX1)
                    minX1 = TsFixed_init(tIAp->boundingBox.x1) + currXAdvance;

                if ((TsFixed_init(tIAp->boundingBox.x2) + currXAdvance) > maxX2)
                    maxX2 = TsFixed_init(tIAp->boundingBox.x2) + currXAdvance;
            }
            currXAdvance += tIAp->advance.x;
        }
        if(maxX2 > currXAdvance)
            graphemeInfo->rightExtent = (maxX2 - currXAdvance);

        if((0 - minX1) > 0)
            graphemeInfo->leftExtent = (0 - minX1);

        graphemeInfo->advanceWidth = currXAdvance;
    }
}

static TsFixed
getMaxGraphemeWidth(TS_CONST TsLayout *layout, TsInt32 startIndex, TsInt32 endIndex)
{ /* includes bounding box extent in width */
    TsInt32 index;
    TsFixed maxWidth;
    TsFixed currWidth;
    TsGraphemeInfo graphemeInfo;

    maxWidth = TsLayoutOptions_getMonospaceMinWidth(layout->options);

    index = startIndex;
    while(index <= endIndex)
    {
        getGraphemeInfo(layout, &graphemeInfo, index, endIndex);
        index = graphemeInfo.endIndex;
        currWidth = graphemeInfo.leftExtent + graphemeInfo.advanceWidth + graphemeInfo.rightExtent;

        if(currWidth > maxWidth)
            maxWidth = currWidth;

        index++;
    }

    return maxWidth;
}

static TsResult
padGraphemes(TsLayout *layout, TsInt32 startIndex, TsInt32 endIndex, TsFixed maxWidth)
{
    TsGraphemeInfo graphemeInfo;
    TsInt32 index;
    TsFixed currWidth;
    TsFixed padding;
    TsFixed startPadding;
    TsFixed endPadding;
    TsResult result;
    TsTextProcessInfo *tIAp;

    result = TS_OK;
    index = startIndex;
    while(index <= endIndex)
    {
        getGraphemeInfo(layout, &graphemeInfo, index, endIndex);
        index = graphemeInfo.endIndex;

        currWidth = graphemeInfo.advanceWidth;

        if(currWidth == 0)
        {
            index++;
            continue;
        }

        padding = (maxWidth - currWidth);

        if(padding > 0)
        {
            /* cover the glyph bits that extend outside the advance width and
               take into account bidi reordering when deciding where to put padding */
            if(graphemeInfo.isRTL)
            {
                endPadding = graphemeInfo.leftExtent;
                startPadding = graphemeInfo.rightExtent;
            } else
            {
                startPadding = graphemeInfo.leftExtent;
                endPadding = graphemeInfo.rightExtent;
            }

            /* evenly divide up whatever's left of the padding */
            padding -= (startPadding + endPadding);
            padding = (TsFixed)TS_INT32_DIV2(padding);
            startPadding += padding;
            endPadding += padding;

            /* append padding at end of grapheme */
            result = TsShaperText_append(&layout->chunkOfText, graphemeInfo.endIndex, 1);
            TS_CHECK_RESULT(result);

            tIAp = &layout->chunkOfText.textInfoArray[graphemeInfo.endIndex + 1];

            tIAp->character = TS_CHAR_MONOSPACE_PADDING; /* dummy character value, needs to not be a whitespace due to bidi reordering */
            tIAp->advance.x = endPadding;
            tIAp->boundaryFlags &= ~TS_INLINE_IMAGE; /* clear the inline image flag so we don't draw multiple copies of an image */

            endIndex++;
            index++;

            /* insert padding in beginning of grapheme */
            result = TsShaperText_insert(&layout->chunkOfText, graphemeInfo.startIndex, 1);
            TS_CHECK_RESULT(result);

            tIAp = &layout->chunkOfText.textInfoArray[graphemeInfo.startIndex];

            tIAp->character = TS_CHAR_MONOSPACE_PADDING; /* dummy character value, needs to not be a whitespace due to bidi reordering */
            tIAp->advance.x = startPadding;
            tIAp->boundaryFlags &= ~TS_INLINE_IMAGE; /* clear the inline image flag so we don't draw multiple copies of an image */

            endIndex++;
            index++;
        }
        index++;
    }
    return result;
}

static TsResult
monospaceGraphemeClusters(TsLayout *layout)
{
    TsInt32 startIndex;
    TsInt32 endIndex;
    TsFixed maxWidth;
    TsFixed padding;
    TsResult result;

    startIndex = 0;
    endIndex = layout->chunkOfText.textInfoArrayLen - 1;

    if(startIndex >= layout->chunkOfText.textInfoArrayLen)
        return TS_OK;

    maxWidth = getMaxGraphemeWidth(layout, startIndex, endIndex);
    if(maxWidth == 0)
        return TS_OK;

    padding = TsLayoutOptions_getMonospaceMinPadding(layout->options);
    maxWidth += (padding * 2); /* twice the padding, since we're padding both sides */

    result = padGraphemes(layout, startIndex, endIndex, maxWidth);

    return result;
}


#define IS_BASIC_LATIN(c) ((c >= 0x0020) && (c < 0x007F))

#define TS_MEETS_NOP_CRITERIA(t) (TsBool) (                                                 \
    (t->character == TS_CHAR_SOFT_HYPHEN) ||                                                \
    (t->character == TS_CHAR_TAB) ||                                                        \
    ((t->boundaryFlags & TS_REQUIRED_LINE_END) != 0) ||                 \
    ((t->character == TS_CHAR_MONOSPACE_PADDING) && (t->glyphID == TsGlyphID_NOP)) ||       \
    ((t->glyphID == TsGlyphID_NOP) && (t->posDelta.indexType != TS_POSADJ_LIGACARET)) ||    \
    ((t->character >= 0x180B) && (t->character <= 0x180E)) || /* FVS1, FVS2, FVS3, & MVS */ \
    ((t->character >= 0xFE00) && (t->character <= 0xFE0F)) ||                               \
    ((t->character >= 0xE0100) && (t->character <= 0xE01EF)) ||                             \
    ((t->character != TsUnicode_NOP) && \
    !((t->glyphID != TsGlyphID_MissingGlyph) && (((t->character >= 0x0600) && (t->character <= 0x0603)) || (t->character == 0x06DD))) && /* Arabic subtending & enclosing marks */ \
    !TsUnicode_isPrint(t->character)))

TsResult
TsLayout_storeGlyphMetrics(TsLayout *layout)
{
    TsBool useExactBoundingBox;
    TsInt32 styleStartIndex;
    TsInt32 styleEndIndex;
    TsInt32 imageStartIndex;
    TsInt32 imageEndIndex;
    TsTextProcessInfo *tIAp;
    TsTextProcessInfo *tIApEnd;
    TsFontStyle *style;
    TsGlyphMetrics *metrics;
    TsResult result;

    if(layout->chunkOfText.textInfoArrayLen == 0)
        return TS_OK;

    result = TS_OK;
    
    /* initialize */
    useExactBoundingBox = TsLayoutOptions_get2(layout->options, TS_EXACT_BOUNDING_BOX_REQUIRED);

    styleStartIndex = TS_INT32_MIN;
    styleEndIndex = TS_INT32_MIN;
    imageStartIndex = TS_INT32_MIN;
    imageEndIndex = TS_INT32_MIN;

    metrics = &layout->metrics;

    tIAp = &layout->chunkOfText.textInfoArray[0];
    tIApEnd = tIAp + layout->chunkOfText.textInfoArrayLen;

    /* get the fontstyle */
    style = TsText_getInternalFontStyle(layout->source, tIAp->sourceIndex, &styleStartIndex, &styleEndIndex);

    /* Loop over all the entries in the chunk of text.
       To improve performance, if we are in string-based mode and there are no substitutions,
       we can omit the checking for the ranges of new fontstyles and inline images. */
    if ((layout->mode == TS_LAYOUT_MODE_STRING_BASED) && (!TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_SUBSTITUTIONS)) && (!TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_CFR_FONTSTYLE)))
    {
        for (; tIAp < tIApEnd; tIAp++)
        {
            if (!IS_BASIC_LATIN(tIAp->character) && TS_MEETS_NOP_CRITERIA(tIAp))
            {
                setNOPGlyph(tIAp);
            }
            else
            {
                result = setNormalGlyph(tIAp, style, metrics, useExactBoundingBox);
                if(result != TS_OK)
                    break; /* break out of loop on error instead of returning, so we can release the handle */
            }
        }
    }
    else
    {
        for (; tIAp < tIApEnd; tIAp++)
        {
            if(TS_NOT_IN_RANGE(tIAp->sourceIndex, styleStartIndex, styleEndIndex))
            {
                if (style != NULL)
                    TsFontStyle_releaseHandle(style);
                style = TsText_getInternalFontStyle(layout->source, tIAp->sourceIndex, &styleStartIndex, &styleEndIndex);
            }

            if (!IS_BASIC_LATIN(tIAp->character) && TS_MEETS_NOP_CRITERIA(tIAp))
            {
                setNOPGlyph(tIAp);
            }
            else
            {
                if(TS_NOT_IN_RANGE(tIAp->sourceIndex, imageStartIndex, imageEndIndex))
                {
                    TsUInt32 handle;
                    TsInlineImageMetrics imageMetrics; /* idea: move this to the layout */

                    /* Note: no need to propagate result of call to TsLayout_getInlineImageHandle() */ 
                    if (TS_OK == TsLayout_getInlineImageHandle(layout, tIAp->sourceIndex, &imageStartIndex, &imageEndIndex, &handle))
                    {
                        /* Note: clear out the range if we actually got an image ID, because we want to get a handle for each instance! */
                        imageStartIndex = TS_INT32_MIN;
                        imageEndIndex = TS_INT32_MIN;

                        /* Note: no need to propagate result of call to TsLayout_getInlineImageMetrics() */
                        if (TS_OK == TsLayout_getInlineImageMetrics(layout, handle, &imageMetrics))
                        {
                            setImageGlyph(tIAp, &imageMetrics);
                            continue;
                        }
                    }
                }

                result = setNormalGlyph(tIAp, style, metrics, useExactBoundingBox);
                if(result != TS_OK)
                    break; /* break out of loop on error instead of returning, so we can release the handle */
            }
        }
    }

    TsFontStyle_releaseHandle(style);

    TS_CHECK_RESULT(result); /* check for error from the loop above *after* releasing the handle */

    /* if using DPS, then need to set the advance width of diacritics to zero before monospacing glyphs or laying out lines */
    if (TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_DPS))
        TsLayout_zeroOutDiacriticsAdvanceWidths(layout);

    if (TsLayoutOptions_get1(layout->options, TS_ENABLE_FORCED_MONOSPACE))
        result = monospaceGraphemeClusters(layout);

    return result;
}
