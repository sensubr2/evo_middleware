/*****************************************************************************
 *
 *  tslaybdl.c  - Layout object "build display line" method
 *
 *  Copyright (C) 2006, 2007, 2008, 2009, 2012, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "pvlayout.h"

#define COMBINE_WITH_NEXT TS_INT32_MAX
#ifndef TS_NDEBUG
#define TS_ENABLE_DEBUG_LINE_INFO
#endif

/* #define TS_SPLITFLAGS_DEBUG */
#ifdef TS_SPLITFLAGS_DEBUG
#define TS_SPLITFLAGS_DEBUG_MSG(x) TS_PRINTF_DEBUG(x)
#else
#define TS_SPLITFLAGS_DEBUG_MSG(x)
#endif /* TS_SPLITFLAGS_DEBUG */


static void
tsFixed_initRect(TsRect *rect)
{
    /* Note: maybe this code should be moved to tsfixed.c or ts2d.c */
    rect->x1 = TsFixed_init(rect->x1);
    rect->y1 = TsFixed_init(rect->y1);
    rect->x2 = TsFixed_init(rect->x2);
    rect->y2 = TsFixed_init(rect->y2);
}


static void
tsFixed_roundRect(TsRect *rect)
{
    /* Note: maybe this code should be moved to tsfixed.c or ts2d.c */
    rect->x1 = TsFixed_round(rect->x1);
    rect->y1 = TsFixed_round_hp(rect->y1);
    rect->x2 = TsFixed_round(rect->x2);
    rect->y2 = TsFixed_round_hp(rect->y2);
}


static TsFixed
beginLine(
    TS_CONST TsLayout *layout,
    TsBDLParams *bdlp,
    TsBool isFirstLineOfParagraph
)
{
    TsTextDirection baseDirection;
    TsAlignType alignment;
    TsFixed firstLineIndent;
    TsFixed paraSpaceBefore;
    TsFixed compWidth;
    TsInt32 sourceIndex;
    TsDisplayListLineEntry *lineEntry;


    /* alias */
    lineEntry = bdlp->lineEntry;

    sourceIndex = bdlp->currCharTextData->sourceIndex;

    if(layout->mode != TS_LAYOUT_MODE_STRING_BASED)
    {
        alignment = TsText_getAlignment(layout->source, sourceIndex, NULL, NULL);
        baseDirection = TsText_getTextDirection(layout->source, sourceIndex, NULL, NULL);
        firstLineIndent = TsText_getIndent(layout->source, sourceIndex, NULL, NULL);
        bdlp->currPos.x = TsText_getLeftIndent(layout->source, sourceIndex, NULL, NULL);
    } else
    {
        alignment = TS_ALIGN_LEFT;
        baseDirection = TS_NEUTRAL_DIRECTION;
        firstLineIndent = 0;
        bdlp->currPos.x = 0;
    }

    paraSpaceBefore = 0;
    compWidth = TsFixed_init(lineEntry->compositionWidth);

    lineEntry->baseline = 0;
    lineEntry->top = 0;
    lineEntry->bottom = 0;
    lineEntry->bidiBaseLevel = 0;
    lineEntry->minLogicalOrder = TS_INT32_MAX;
    lineEntry->maxLogicalOrder = 0;
    lineEntry->minSourceIndex = TS_INT32_MAX;
    lineEntry->maxSourceIndex = 0;

#ifndef TS_NO_BIDIRECTIONAL
    if(TsLayoutOptions_get1(layout->options, TS_DISABLE_BIDI) == FALSE)
        lineEntry->bidiBaseLevel = TsLayout_getParaBaseLevelByIndex(layout, layout->lineCompParams.startIndex);
#endif

    if(isFirstLineOfParagraph)
    {
        if(alignment != TS_ALIGN_CENTER) /* don't indent if centering */
        {
            if((baseDirection == TS_LTR_DIRECTION) || ((baseDirection == TS_NEUTRAL_DIRECTION) && (TS_IS_EVEN(lineEntry->bidiBaseLevel))))
            {
                bdlp->currPos.x += firstLineIndent;
            }
            compWidth -= firstLineIndent;
        }
        if(layout->mode != TS_LAYOUT_MODE_STRING_BASED)
        {
            paraSpaceBefore = TsText_getSpaceBefore(layout->source, sourceIndex, NULL, NULL);
        } else
        {
            paraSpaceBefore = 0;
        }
        lineEntry->baseline += paraSpaceBefore;
    }

    lineEntry->advanceBox.x1 = bdlp->currPos.x;
    lineEntry->advanceBox.y1 = bdlp->currPos.y; /* advanceBox.y1 is intended to start before paraSpaceBefore and linePadding->before are added */

    bdlp->currPos.y += paraSpaceBefore;

    lineEntry->top = TsFixed_round(bdlp->currPos.y);

    lineEntry->glyphIndex = layout->displayListLength;
    lineEntry->lineLength = 0;

    lineEntry->relLineOrigin = layout->lineCompParams.lineOrigin; /* set line origin relative to container */

    lineEntry->boundingBox.x1 = TS_INT32_MAX;
    lineEntry->boundingBox.y1 = TS_INT32_MAX;
    lineEntry->boundingBox.x2 = TS_INT32_MIN;
    lineEntry->boundingBox.y2 = TS_INT32_MIN;

    lineEntry->alignmentBox.x1 = TS_INT32_MAX;
    lineEntry->alignmentBox.y1 = TS_INT32_MAX;
    lineEntry->alignmentBox.x2 = TS_INT32_MIN;
    lineEntry->alignmentBox.y2 = TS_INT32_MIN;

    lineEntry->containerIndex = layout->lineCompParams.containerIndex;

    return compWidth;
}


static void setInfoForExactSpacing(TsFixed lineSpacingAmount, TsFixed explicitBaseline,
                                     TsLineSpacingInfo *lineSpacingInfo)
{
    if (explicitBaseline == 0)
    {
        TsFixed scale;
        TsFixed height;

        height = lineSpacingInfo->ascender + lineSpacingInfo->descenderLeading;
        scale = TsFixed_div(lineSpacingAmount, height);

        lineSpacingInfo->ascender = TsFixed_mul(scale, lineSpacingInfo->ascender);
        lineSpacingInfo->descenderLeading = TsFixed_mul(scale, lineSpacingInfo->descenderLeading);
    }
    else
    {
        lineSpacingInfo->ascender = MIN(explicitBaseline + TS_FIXED_ONE, lineSpacingAmount);
        lineSpacingInfo->descenderLeading = lineSpacingAmount - lineSpacingInfo->ascender;
    }
}

static TsFixed
calcLineHeight(
    TsLineSpacing lineSpacing,
    TsFixed lineSpacingAmount,
    TS_CONST TsLineSpacingInfo *lineSpacingInfo
)
{
    TsFixed space;
    TsFixed height;

    space = lineSpacingInfo->ascender +
            lineSpacingInfo->descenderLeading;

    switch(lineSpacing)
    {
    default:    /* default same as SINGLE */
    case TS_SINGLE_LINE:
    case TS_EXACT_LINE_SPACING:
        height = space;
        break;
    case TS_150_LINE:
        height = TsFixed_mul(space, TS_FIXED_1pt5);
        break;
    case TS_DOUBLE_LINE:
        height = TsFixed_mul(space, TS_FIXED_TWO);
        break;
    case TS_MULTIPLE_LINE:
        height = TsFixed_mul(space, lineSpacingAmount);
        break;
    }
    return height;
}


void
TsLayout_updateInlineImage(
    TsLayout *layout,
    TsInt32 sourceIndex
)
{
    TsInlineImageMetricsWithRange *inlineImageMetrics;

    inlineImageMetrics = &layout->iim;

    if(TS_NOT_IN_RANGE(sourceIndex, inlineImageMetrics->startIndex, inlineImageMetrics->endIndex))
    {
        TsResult result;
        TsUInt32 imageHandle;

        result = TsLayout_getInlineImageHandle(layout, sourceIndex, &inlineImageMetrics->startIndex, &inlineImageMetrics->endIndex, &imageHandle);
        if(result == TS_OK)
        {
            TsLayout_getInlineImageMetrics(layout, imageHandle, &inlineImageMetrics->imageMetrics);
            inlineImageMetrics->isValid = TRUE;
        } else
        {
            inlineImageMetrics->isValid = FALSE;
            TS_MEMSET(&inlineImageMetrics->imageMetrics, 0, sizeof(TsInlineImageMetrics));
        }
    }
}


void
TsLayout_updateLinePadding(
    TS_CONST TsText *source,
    TsInt32 sourceIndex,
    TsLinePadding *linePadding
)
{
    TsInt32 value;

    if(TS_NOT_IN_RANGE(sourceIndex, linePadding->before.startIndex, linePadding->before.endIndex))
    {
        value = TsText_getLinePaddingBefore(source, sourceIndex, &linePadding->before.startIndex, &linePadding->before.endIndex);
        if(value > linePadding->before.value)
            linePadding->before.value = value;
    }
    if(TS_NOT_IN_RANGE(sourceIndex, linePadding->after.startIndex, linePadding->after.endIndex))
    {
        value = TsText_getLinePaddingAfter(source, sourceIndex, &linePadding->after.startIndex, &linePadding->after.endIndex);
        if(value > linePadding->after.value)
            linePadding->after.value = value;
    }
}


TsBool
TsLayout_updateLineSpacing(
    TsLayout *layout,
    TsInt32 sourceIndex
)
{
    TsBool lineSpacingChanged;
    TsFixedWithRange *lineSpacingAmount;
    TsFixedWithRange *lineSpacingBaseline;
    TsLineSpacingWithRange *lineSpacing;

    lineSpacingChanged = FALSE;
    lineSpacingAmount = &layout->bdl.lineSpacingAmount;
    lineSpacingBaseline = &layout->bdl.lineSpacingBaseline;
    lineSpacing = &layout->bdl.lineSpacing;

    if(TS_NOT_IN_RANGE(sourceIndex, lineSpacing->startIndex, lineSpacing->endIndex))
    {
        lineSpacing->value = TsText_getLineSpacing(layout->source, sourceIndex, &lineSpacing->startIndex, &lineSpacing->endIndex);
        lineSpacingChanged = TRUE;
    }
    if(TS_NOT_IN_RANGE(sourceIndex, lineSpacingAmount->startIndex, lineSpacingAmount->endIndex))
    {
        lineSpacingAmount->value = TsText_getLineSpacingAmount(layout->source, sourceIndex,
                                                              &lineSpacingAmount->startIndex,
                                                              &lineSpacingAmount->endIndex);
        lineSpacingChanged = TRUE;
    }
    if(TS_NOT_IN_RANGE(sourceIndex, lineSpacingBaseline->startIndex, lineSpacingBaseline->endIndex))
    {
        lineSpacingBaseline->value = TsText_getLineSpacingBaseline(layout->source, sourceIndex,
                                                              &lineSpacingBaseline->startIndex,
                                                              &lineSpacingBaseline->endIndex);
        lineSpacingChanged = TRUE;
    }

    return lineSpacingChanged;
}


TsBool
TsLayout_updateFontStyleParams(
    TsLayout *layout,
    TsInt32 sourceIndex
)
{
    TsBool fontStyleChanged;
    TsFontStyleParams *fontStyleParams;

    fontStyleParams = &layout->attribCache.fontStyleParams;
    fontStyleChanged = FALSE;

    if((fontStyleParams->ascender == 0) || (TS_NOT_IN_RANGE(sourceIndex, fontStyleParams->startIndex, fontStyleParams->endIndex)))
    {
        TsFontStyle *fontStyle;

        fontStyle = TsText_getInternalFontStyle (layout->source, sourceIndex, &fontStyleParams->startIndex, &fontStyleParams->endIndex);

        fontStyleParams->ascender = TsFontStyle_getAscender(fontStyle);
        fontStyleParams->descender = TsFontStyle_getDescender(fontStyle);
        fontStyleParams->leading = TsFontStyle_getLeading(fontStyle);
        fontStyleParams->xBLOff = TsFontStyle_getXbaselineOffset(fontStyle);
        fontStyleParams->yBLOff = TsFontStyle_getYbaselineOffset(fontStyle);

        fontStyleChanged = TRUE;

        TsFontStyle_releaseHandle(fontStyle);
    }

    return fontStyleChanged;
}


/* If inline image then we calculate the line spacing based on the maximum of values from the font style
    in effect where the inline image is found and the bounding box of the inline image.
    This ensures that a line with a small inline image will have at least
    the line spacing it would have if it were text and it also ensures that a large inline image will
    have sufficient line spacing to avoid cutting off the image.
    */
void
calculateLineSpacingForInlineImage(TsLayout *layout)
{
    TsFixed ascender;
    TsFixed descenderLeading;
    TsFixed lineHeight;
    TsFontStyleParams *fontStyleParams;
    TsLineSpacingInfo *lineSpacingInfo;

    fontStyleParams = &layout->attribCache.fontStyleParams;
    lineSpacingInfo = &layout->bdl.lineSpacingInfo;

    ascender = 1 - layout->iim.imageMetrics.boundingBox.y1;
    ascender = TsFixed_init(ascender);
    ascender = MAX(ascender, fontStyleParams->ascender);

    descenderLeading = TsFixed_init(layout->iim.imageMetrics.boundingBox.y2) - TS_FIXED_ONE;
    descenderLeading = MAX(descenderLeading, fontStyleParams->descender + fontStyleParams->leading);

    lineSpacingInfo->ascender         = MAX(lineSpacingInfo->ascender, ascender);
    lineSpacingInfo->descenderLeading = MAX(lineSpacingInfo->descenderLeading, descenderLeading);
    if (TS_EXACT_LINE_SPACING == layout->bdl.lineSpacing.value)
        setInfoForExactSpacing(layout->bdl.lineSpacingAmount.value, layout->bdl.lineSpacingBaseline.value, lineSpacingInfo);
    lineHeight = calcLineHeight(layout->bdl.lineSpacing.value, layout->bdl.lineSpacingAmount.value, lineSpacingInfo);
    lineSpacingInfo->lineSpacing = MAX(lineSpacingInfo->lineSpacing, lineHeight);
}


void
calculateLineSpacingForFontStyle(
    TsLayout *layout,
    TS_CONST TsTextProcessInfo *currCharTextData,
    TsBool lineSpacingChanged,
    TsBool fontStyleChanged
)
{
    TsLineSpacingInfo *lineSpacingInfo;

    lineSpacingInfo = &layout->bdl.lineSpacingInfo;

    if(fontStyleChanged || lineSpacingChanged)
    {
        TsFontStyleParams *fontStyleParams;


        /* Do not update the lineSpacingInfo based on NOP glyphs (such as CR/LF),
           unless we have no lineSpacing info. yet (such as in a blank line),
           or it is the character which we're using for padding for monospace mode. */
        if((currCharTextData->glyphID != TsGlyphID_NOP) || (lineSpacingInfo->lineSpacing == 0) || (currCharTextData->character == TS_CHAR_MONOSPACE_PADDING))
        {
            TsFixed lineHeight;

            fontStyleParams = &layout->attribCache.fontStyleParams;

            lineSpacingInfo->ascender         = MAX(lineSpacingInfo->ascender,  fontStyleParams->ascender);
            lineSpacingInfo->descenderLeading = MAX(lineSpacingInfo->descenderLeading, fontStyleParams->descender + fontStyleParams->leading);
            if (TS_EXACT_LINE_SPACING == layout->bdl.lineSpacing.value)
                setInfoForExactSpacing(layout->bdl.lineSpacingAmount.value, layout->bdl.lineSpacingBaseline.value, lineSpacingInfo);
            lineHeight = calcLineHeight(layout->bdl.lineSpacing.value, layout->bdl.lineSpacingAmount.value, lineSpacingInfo);
            lineSpacingInfo->lineSpacing = MAX(lineSpacingInfo->lineSpacing, lineHeight);
        } else
        {
            /* reset font style and/or line spacing ranges so we check them again on the next non-NOP glyph */
            if(fontStyleChanged)
            {
                fontStyleParams = &layout->attribCache.fontStyleParams;
                fontStyleParams->startIndex = TS_INT32_MIN;
                fontStyleParams->endIndex = TS_INT32_MIN;
            }
            if(lineSpacingChanged)
            {
                layout->bdl.lineSpacing.startIndex = TS_INT32_MIN;
                layout->bdl.lineSpacing.endIndex = TS_INT32_MIN;
                layout->bdl.lineSpacingAmount.startIndex = TS_INT32_MIN;
                layout->bdl.lineSpacingAmount.endIndex = TS_INT32_MIN;
                layout->bdl.lineSpacingBaseline.startIndex = TS_INT32_MIN;
                layout->bdl.lineSpacingBaseline.endIndex = TS_INT32_MIN;
            }
        }
    }
}


static TsBool
updateLineSpacingInfo(
    TsLayout *layout,
    TS_CONST TsTextProcessInfo *currCharTextData
)
{
    TsBool fontStyleChanged;
    TsBool lineSpacingChanged;

    lineSpacingChanged = TsLayout_updateLineSpacing(layout, currCharTextData->sourceIndex);

    TsLayout_updateInlineImage(layout, currCharTextData->sourceIndex);

    fontStyleChanged = TsLayout_updateFontStyleParams(layout, currCharTextData->sourceIndex);

    if(layout->iim.isValid)
    {
        calculateLineSpacingForInlineImage(layout);
    }
    else
    {
        calculateLineSpacingForFontStyle(layout, currCharTextData, lineSpacingChanged, fontStyleChanged);
    }
    return fontStyleChanged;
}


static void
updateLineBoundingBox(
    TsDisplayListLineEntry *lineEntry,
    TS_CONST TsDisplayListEntry *currCharDispData,
    TS_CONST TsTextProcessInfo *currCharTextData,
    TsBool includeWhiteSpace
)
{
    TsRect boundingBox;

    if(!TsUnicode_isWhitespace(currCharTextData->character) &&
       ((currCharTextData->boundingBox.x1 != 0) || (currCharTextData->boundingBox.x2 != 0))) /* exclude NOPs */
    {
        /* Note: using a local copy of the glyph boundingBox, because we don't
                 want to offset the glyph bounding box for all time, just for
                 building the line bounding box. The glyph bounding box remains
                 relative to the glyph's position. */

        /* offset the current char's bounding box by the current char's position */
        boundingBox = currCharTextData->boundingBox;
        tsFixed_initRect(&boundingBox);
        TsRect_offset(&boundingBox, currCharDispData->glyphX, currCharDispData->glyphY);

        /* add the current char's bounding box to the line entry's bounding box */
        TsRect_union(&lineEntry->boundingBox, &lineEntry->boundingBox, &boundingBox);
    } else if(includeWhiteSpace)
    {
        /* make a "fake" bounding box for whitespace */
        boundingBox.x1 = 0;
        boundingBox.x2 = currCharTextData->advance.x;
        boundingBox.y1 = 0;
        boundingBox.y2 = 0;
        /* don't need to call tsFixed_initRect() here because char's xAdvance was already fixed point */
        TsRect_offset(&boundingBox, currCharDispData->glyphX, currCharDispData->glyphY);

        /* add the current char's bounding box to the line entry's bounding box */
        TsRect_union(&lineEntry->boundingBox, &lineEntry->boundingBox, &boundingBox);
    }
}

#ifndef TS_NO_BIDIRECTIONAL
static void
postSetCurrCharPosition(
    TsDisplayListEntry *currCharDispData,
    TsTextProcessInfo *currCharTextData
)
{
    TsPAType indexType;
    TsInt32 index;
    TsPositionAdjust *currCharGPOSData;

    currCharGPOSData = &currCharTextData->posDelta;

    indexType = currCharGPOSData->indexType;
    index = currCharGPOSData->index;

    if(index <= 0)
    {
        /* major problem...this shouldn't happen */
        TS_PRINTF_DEBUG(("WARNING: bad postSetCurrCharPosition!\n"));
    } else
    {
        TsDisplayListEntry *baseCharDispData;

        baseCharDispData = currCharDispData + index;

        if(indexType == TS_POSADJ_LIGACARET)
        {
            TsDisplayListEntry *nextCharDispData;

            nextCharDispData = currCharDispData + 1;

            currCharDispData->caretX = baseCharDispData->glyphX;

            nextCharDispData->caretX = baseCharDispData->glyphX +
                                       TsFixed_init( currCharGPOSData->u.caret.xCaretRTL);
        } else
        {
            currCharDispData->glyphX = baseCharDispData->glyphX +
                                       TsFixed_init( currCharGPOSData->u.place.xPlacement);

            if(indexType == TS_POSADJ_COMBINING)
            {
                currCharDispData->caretX = baseCharDispData->caretX;
            } else /* TS_POSADJ_CONNECTED */
            {
                currCharDispData->caretX = currCharDispData->glyphX;
            }

            /* negating here due to TL/BL coordinate system change */
            currCharDispData->glyphY = baseCharDispData->glyphY +
                                       TsFixed_init(-currCharGPOSData->u.place.yPlacement);
        }
    }
}
#endif /* TS_NO_BIDIRECTIONAL */


static void
setCurrCharPosition(
    TsLayout *layout,
    TsDisplayListEntry *currCharDispData,
    TS_CONST TsPositionAdjust *currCharGPOSData,
    TS_CONST PositionData *currPos
)
{
    TsFontStyleParams *fontStyleParams;
    TsDisplayListEntry *baseCharDispData;

    fontStyleParams = &layout->attribCache.fontStyleParams;

    if(currCharGPOSData->indexType == TS_POSADJ_NONE)
    {
        currCharDispData->glyphX = currPos->x +
                                   TsFixed_init( currCharGPOSData->u.place.xPlacement)+
                                   fontStyleParams->xBLOff;

        currCharDispData->caretX = currCharDispData->glyphX;

        /* negating here due to TL/BL coordinate system change */
        currCharDispData->glyphY = currPos->y +
                                   TsFixed_init(-currCharGPOSData->u.place.yPlacement)+
                                   fontStyleParams->yBLOff;
    } else if(currCharGPOSData->indexType == TS_POSADJ_LIGACARET)
    {
        currCharDispData->glyphX = currPos->x + fontStyleParams->xBLOff;

        if(currCharGPOSData->index < 0)
        {
            baseCharDispData = currCharDispData + currCharGPOSData->index;

            currCharDispData->caretX = baseCharDispData->glyphX +
                                       TsFixed_init( currCharGPOSData->u.caret.xCaretLTR);
        } else /* index > 0 */
        {
            /* flag that we need to figure this out after the whole line is done */

            currCharDispData->caretX = COMBINE_WITH_NEXT;
        }
        /* negating here due to TL/BL coordinate system change */
        currCharDispData->glyphY = currPos->y +
                                   fontStyleParams->yBLOff;
    } else if(currCharGPOSData->index < 0)
    {
        baseCharDispData = currCharDispData + currCharGPOSData->index;

        currCharDispData->glyphX = baseCharDispData->glyphX +
                                   TsFixed_init( currCharGPOSData->u.place.xPlacement);

        if(currCharGPOSData->indexType == TS_POSADJ_COMBINING)
        {
            currCharDispData->caretX = baseCharDispData->caretX;
        } else /* indexType == TS_POSADJ_CONNECTED */
        {
            currCharDispData->caretX = currCharDispData->glyphX;
        }

        /* negating here due to TL/BL coordinate system change */
        currCharDispData->glyphY = baseCharDispData->glyphY +
                                   TsFixed_init(-currCharGPOSData->u.place.yPlacement);
    } else /* index > 0 */
    {
        /* flag that we need to figure this out after the whole line is done */
        currCharDispData->caretX = COMBINE_WITH_NEXT;
    }
}


static void
updateLineAlignmentBox(
    TsDisplayListLineEntry *lineEntry,
    TS_CONST TsTextProcessInfo *currCharTextData,
    TS_CONST PositionData *currPos
)
{
    if((currCharTextData->boundaryFlags & TS_TRAILING_WHITESPACE) == 0)
    {
        /* union the currPos with the alignmentBox */
        lineEntry->alignmentBox.x1 = MIN(lineEntry->alignmentBox.x1, currPos->x);
        lineEntry->alignmentBox.y1 = MIN(lineEntry->alignmentBox.y1, currPos->y);
        lineEntry->alignmentBox.x2 = MAX(lineEntry->alignmentBox.x2, currPos->x);
        lineEntry->alignmentBox.y2 = MAX(lineEntry->alignmentBox.y1, currPos->y);
    }
}


static TsAlignType
determineAlignment(
    TS_CONST TsLayout *layout,
    TsBool isBlankLine,
    TsUInt8 bidiLevel,
    TsInt32 sourceIndex
)
{
    TsAlignType alignment;
    TsTextDirection direction;

    if(layout->mode == TS_LAYOUT_MODE_STRING_BASED)
    {
        alignment = TS_ALIGN_LEFT;
    } else
    {
        alignment = TsText_getAlignment(layout->source, sourceIndex, NULL, NULL);

        if((alignment == TS_ALIGN_DYNAMIC) ||
           (alignment == TS_ALIGN_OPPOSITE))
        {
            if(isBlankLine)
            {
                direction = TsText_getTextDirection(layout->source, sourceIndex, NULL, NULL);
                if((direction == TS_LTR_DIRECTION) || (direction == TS_NEUTRAL_DIRECTION))
                {
                    if(alignment == TS_ALIGN_OPPOSITE)
                        alignment = TS_ALIGN_RIGHT;
                    else
                        alignment = TS_ALIGN_LEFT;
                } else
                {
                    if(alignment == TS_ALIGN_OPPOSITE)
                        alignment = TS_ALIGN_LEFT;
                    else
                        alignment = TS_ALIGN_RIGHT;
                }
            } else if(TS_IS_EVEN(bidiLevel))
            {
                if(alignment == TS_ALIGN_OPPOSITE)
                    alignment = TS_ALIGN_RIGHT;
                else
                    alignment = TS_ALIGN_LEFT;
            } else
            {
                if(alignment == TS_ALIGN_OPPOSITE)
                    alignment = TS_ALIGN_LEFT;
                else
                    alignment = TS_ALIGN_RIGHT;
            }
        }
    }
    return alignment;
}


static TsBool
checkForAndZeroEmptyBoundingBox(TsDisplayListLineEntry *lineEntry)
{
    TsBool emptyBoundingBox;

    if((lineEntry->boundingBox.x1 == TS_INT32_MAX) ||
       (lineEntry->boundingBox.x2 == TS_INT32_MIN))
    {
        lineEntry->boundingBox.x1 = 0;
        lineEntry->boundingBox.x2 = 0;
        lineEntry->boundingBox.y1 = 0;
        lineEntry->boundingBox.y2 = 0;
        emptyBoundingBox = TRUE;
    } else
    {
        emptyBoundingBox = FALSE;
    }
    return emptyBoundingBox;
}


#ifndef TS_NO_BIDIRECTIONAL
static void
setCaretXForRTLCombinations(
    TsDisplayListLineEntry *lineEntry,
    TS_CONST TsDisplayListEntry *currLineStart,
    TsDisplayListEntry *currLineEnd,
    TsTextProcessInfo *currLineTPIEnd,
    TsBool includeWhiteSpaceInBoundingBox
)
{
    TsTextProcessInfo *currCharTextData;
    TsDisplayListEntry *currCharDispData;

    /* set caretX for any RTL combinations: */
    if(currLineEnd > currLineStart)
    {
        for(currCharDispData = currLineEnd - 1, currCharTextData = currLineTPIEnd - 1;
             currCharDispData > currLineStart;
             currCharDispData--, currCharTextData--)
        {
            if(currCharDispData->caretX == COMBINE_WITH_NEXT)
            {
                postSetCurrCharPosition(currCharDispData, currCharTextData);

                if(currCharTextData->posDelta.indexType != TS_POSADJ_LIGACARET)
                {
                    /* now we can "updateLineBoundingBox()" */
                    updateLineBoundingBox(lineEntry, currCharDispData, currCharTextData, includeWhiteSpaceInBoundingBox);
                }
            }
        }

        /* repeat for currCharDispData == currLineStart (avoids decrementing currCharDispData
           to a value that may be out of bounds in loop above if >= were used) */
        if(currCharDispData->caretX == COMBINE_WITH_NEXT)
        {
            postSetCurrCharPosition(currCharDispData, currCharTextData);

            if(currCharTextData->posDelta.indexType != TS_POSADJ_LIGACARET)
            {
                /* now we can "updateLineBoundingBox()" */
                updateLineBoundingBox(lineEntry, currCharDispData, currCharTextData, includeWhiteSpaceInBoundingBox);
            }
        }
    }
}
#endif


static void
setCaretXForMonospacedGraphemes(
    TsDisplayListEntry *currLineStart,
    TS_CONST TsDisplayListEntry *currLineEnd
)
{
    TsDisplayListEntry *currCharDispData;
    TsFixed caretX;

    /* set caretX for monospaced grapheme clusters: */
    caretX = 0;
    currCharDispData = currLineStart;
    while(currCharDispData < currLineEnd)
    {
        if(   ((currCharDispData->boundaryFlags & (TS_RTL_GLYPH | TS_GRAPHEME_END)) == (TS_RTL_GLYPH | TS_GRAPHEME_END))
           || ((currCharDispData->boundaryFlags & (TS_RTL_GLYPH | TS_GRAPHEME_START)) == (TS_GRAPHEME_START)))
        {
            caretX = currCharDispData->caretX;
        } else
        {
            currCharDispData->caretX = caretX;
        }
        currCharDispData++;
    }
}


static void
applyXAdjustAndYAdjust(
    TsDisplayListEntry *currLineStart,
    TS_CONST TsDisplayListEntry *currLineEnd,
    TsFixed xAdjust,
    TsFixed yAdjust
)
{
    TsDisplayListEntry *currCharDispData;

    if((currLineStart == NULL) || (currLineEnd == NULL))
        return;

    /* apply xAdjust and yAdjust: */
    currCharDispData = currLineStart;
    while(currCharDispData < currLineEnd)
    {
        currCharDispData->glyphX += xAdjust;
        currCharDispData->caretX += xAdjust;
        currCharDispData->glyphY += yAdjust;

        /* Note: do not adjust currCharTextData->boundingBox,
                 it is meant to be relative to the glyph's position */

        currCharDispData++;
    }
}


#ifdef TS_ENABLE_DEBUG_LINE_INFO
static void
dumpAllLineInformation(
    TS_CONST TsLayout *layout,
    TsDisplayListEntry *currLineStart,
    TS_CONST TsDisplayListEntry *currLineEnd,
    TsUInt8 bidiLevel
)
{
    TsInt32 lastGlyphX, lastCaretX;
    TsInt32 glyphIndex;
    TsDisplayListEntry *currCharDispData;

    if((layout == NULL) || (currLineStart == NULL) || (currLineEnd == NULL))
        return;

    lastGlyphX = lastCaretX = TsFixed_init(-32767);

    TS_PRINTF_DEBUG(("LINE BEGIN\n"));
    TS_PRINTF_DEBUG(("Bidi level: %d\n", bidiLevel));
    currCharDispData = currLineStart;
    while(currCharDispData < currLineEnd)
    {
        TsInt32 glyphX, glyphY, caretX;

        glyphX = TsFixed_round(currCharDispData->glyphX);
        glyphY = TsFixed_round(currCharDispData->glyphY);
        caretX = TsFixed_round(currCharDispData->caretX);
        glyphIndex = (TsInt32)(currCharDispData - layout->displayList);

        TS_PRINTF_DEBUG(("GlyphIndex: %4ld GlyphID: %6d, GlyphX %4ld GlyphY %4ld CaretX %4ld Source %4ld Logical %4ld %c %c %s %c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c 0x%04ux\n",
                   (long)glyphIndex,
                   currCharDispData->glyphID,
                   (long)glyphX,
                   (long)glyphY,
                   (long)caretX,
                   (long)currCharDispData->sourceIndex,
                   (long)currCharDispData->logicalOrder,
                   ((glyphX < lastGlyphX) ? '*' : ((glyphX == lastGlyphX) ? '=' : ' ')),
                   ((caretX < lastCaretX) ? '*' : ((caretX == lastCaretX) ? '=' : ' ')),
                   ((currCharDispData->glyphID == TsGlyphID_NOP) ? "NOP" : "   "),
                   ((currCharDispData->boundaryFlags & TS_RTL_GLYPH)                    != 0) ? '8' : '-',
                   ((currCharDispData->boundaryFlags & TS_JUSTIFICATION_POINT)          != 0) ? '4' : '-',
                   ((currCharDispData->boundaryFlags & TS_INLINE_IMAGE)                 != 0) ? '2' : '-',
                   ((currCharDispData->boundaryFlags & TS_GPOS_OR_KERX_PROCESSED)       != 0) ? '1' : '-',
                   ((currCharDispData->boundaryFlags & TS_TRAILING_WHITESPACE)          != 0) ? '8' : '-',
                   ((currCharDispData->boundaryFlags & TS_SHAPING_BOUNDARY)             != 0) ? '4' : '-',
                   ((currCharDispData->boundaryFlags & TS_PARAGRAPH_BOUNDARY)           != 0) ? '2' : '-',
                   ((currCharDispData->boundaryFlags & TS_LINE_BOUNDARY_AND_NEW_LINE)   != 0) ? '1' : '-',
                   ((currCharDispData->boundaryFlags & TS_LINE_BOUNDARY)                != 0) ? '8' : '-',
                   ((currCharDispData->boundaryFlags & TS_REQUIRED_LINE_END)            != 0) ? '4' : '-',
                   ((currCharDispData->boundaryFlags & TS_POTENTIAL_LINE_END)           != 0) ? '2' : '-',
                   ((currCharDispData->boundaryFlags & TS_POTENTIAL_LINE_START)         != 0) ? '1' : '-',
                   ((currCharDispData->boundaryFlags & TS_WORD_END)                     != 0) ? '8' : '-',
                   ((currCharDispData->boundaryFlags & TS_WORD_START)                   != 0) ? '4' : '-',
                   ((currCharDispData->boundaryFlags & TS_GRAPHEME_END)                 != 0) ? '2' : '-',
                   ((currCharDispData->boundaryFlags & TS_GRAPHEME_START)               != 0) ? '1' : '-',
                   currCharDispData->boundaryFlags));

        lastGlyphX = glyphX;
        lastCaretX = caretX;

        currCharDispData++;
    }
    TS_PRINTF_DEBUG(("LINE END\n"));
}
#endif


static void normalizeBox(TsRect *box)
{
    TsInt32 temp;
    if(box->x1 > box->x2)
    {
        temp = box->x1;
        box->x1 = box->x2;
        box->x2 = temp;
    }
    if(box->y1 > box->y2)
    {
        temp = box->y1;
        box->y1 = box->y2;
        box->y2 = temp;
    }
}


static void
endLine(
    TsLayout *layout,
    TsBDLParams *bdlp,
    TsDisplayListEntry *currLineStart,
    TS_CONST TsDisplayListEntry *currLineEnd,
    TsFixed lineCompWidth,
    TsBool isBlankLine,
    TsInt32 sourceIndex
)
{
    TsFixed xAdjust, yAdjust;
    TsFixed leftIndent;
    TsDisplayListLineEntry *lineEntry;
    TsRect alignmentBox;

    lineEntry = bdlp->lineEntry;

    lineEntry->alignment = determineAlignment(layout, isBlankLine, lineEntry->bidiBaseLevel, sourceIndex);

#ifdef TS_ADJUST_BASELINE_FOR_BACKWARD_COMPATIBILITY_WITH_2_2_0
    yAdjust = layout->bdl.lineSpacingInfo.ascender + layout->bdl.padding.before.value;
#else
    /* NOTE: subtract one from ascender needed for correct positioning of baseline */
    yAdjust = layout->bdl.padding.before.value + (layout->bdl.lineSpacingInfo.ascender - TsFixed_init(1));
#endif

    lineEntry->baseline += yAdjust;

    layout->lineCompParams.advance.y = bdlp->currPos.y;
    layout->lineCompParams.advance.x = bdlp->currPos.x;

    bdlp->currPos.y += layout->bdl.lineSpacingInfo.lineSpacing;
    
    /* if this is the last line of the paragraph, add the paragraph space after to the y position */ 
    if(layout->bdl.flags.isLastLineOfParagraph && currLineStart != NULL)
    {
        bdlp->currPos.y += TsText_getSpaceAfter(layout->source, currLineStart->sourceIndex, NULL, NULL);
        layout->bdl.flags.isLastLineOfParagraph = FALSE; /* clear this flag now that we're done with it */
        layout->bdl.flags.isFirstLineOfParagraph = TRUE; /* next line will be first line of next paragraph */
    }

    lineEntry->top += TsFixed_round(layout->bdl.padding.before.value);

    bdlp->currPos.y += layout->bdl.padding.before.value; /* note: we need to add this now so the advance & alignment boxes are tall enough */

    lineEntry->bottom = TsFixed_round(bdlp->currPos.y);

    bdlp->currPos.y += layout->bdl.padding.after.value;

    lineEntry->advanceBox.x2 = bdlp->currPos.x;
    lineEntry->advanceBox.y2 = bdlp->currPos.y;

    lineEntry->alignmentBox.y2 = bdlp->currPos.y;

    if(layout->mode == TS_LAYOUT_MODE_STRING_BASED)
        normalizeBox(&lineEntry->advanceBox);

    if((FALSE == checkForAndZeroEmptyBoundingBox(lineEntry)) &&
       (TsLayoutOptions_get1(layout->options, TS_LIMIT_BOUNDING_BOX_TO_COMP_WIDTH)) &&
       (layout->mode != TS_LAYOUT_MODE_STRING_BASED)) /* don't using bounding box for for string-based mode, since its corners are far from ink at some angles */
    {
        /*
            use local alignmentBox instead of lineEntry->alignmentBox
            because we'll use lineEntry->alignmentBox for things like
            underlining later, and we want the underline to extend past
            the boundingBox if there's room within the composition width
        */
        alignmentBox.x1 = lineEntry->boundingBox.x1;
        alignmentBox.x2 = lineEntry->boundingBox.x2;
    } else
    {
        alignmentBox.x1 = lineEntry->alignmentBox.x1;
        alignmentBox.x2 = lineEntry->alignmentBox.x2;
    }

    if((alignmentBox.x1 == TS_INT32_MAX) ||
       (alignmentBox.x2 == TS_INT32_MIN))
    {
        /* We should only get here if the line contains only whitespace,
           so align to the left edge of the advanceBox if it is LTR text,
           and the right edge if it is RTL text. */
        if(TS_IS_EVEN(lineEntry->bidiBaseLevel)) /* LTR */
        {
            alignmentBox.x1 = lineEntry->advanceBox.x1;
            alignmentBox.x2 = lineEntry->advanceBox.x1;
        } else /* RTL */
        {
            alignmentBox.x1 = lineEntry->advanceBox.x2;
            alignmentBox.x2 = lineEntry->advanceBox.x2;
        }
        lineEntry->alignmentBox.x1 = alignmentBox.x1;
        lineEntry->alignmentBox.x2 = alignmentBox.x2;
    }
    if(lineEntry->alignment == TS_ALIGN_RIGHT)
    {
        leftIndent = TsText_getLeftIndent(layout->source, sourceIndex, NULL, NULL);
        xAdjust = (lineCompWidth + leftIndent - alignmentBox.x2);
    } else if(lineEntry->alignment == TS_ALIGN_CENTER)
    {
        xAdjust = TS_INT32_DIV2(lineCompWidth - (alignmentBox.x2 - alignmentBox.x1)) -
                  (alignmentBox.x1 - lineEntry->advanceBox.x1);
    }
    else
    {
        if(!layout->lineCompParams.xAdvanceIsNegative)
            xAdjust = (lineEntry->advanceBox.x1 - alignmentBox.x1);
        else
            xAdjust = (lineEntry->advanceBox.x2 - alignmentBox.x2);
    }

    applyXAdjustAndYAdjust(currLineStart, currLineEnd, xAdjust, yAdjust);

    TsRect_offset(&lineEntry->boundingBox,  xAdjust, yAdjust );
    TsRect_offset(&lineEntry->advanceBox,   xAdjust, 0       );
    TsRect_offset(&lineEntry->alignmentBox, xAdjust, 0       );

    if ((layout->mode != TS_LAYOUT_MODE_STRING_BASED) && layout->bdl.flags.limitBoundingBoxToCompWidth)
    {
        leftIndent = TsText_getLeftIndent(layout->source, lineEntry->startIndex, NULL, NULL);

        /* limit advanceBox to fit between 0 & composition width */
        /* lineEntry->advanceBox.x1 = MIN(lineEntry->advanceBox.x1, lineEntry->boundingBox.x1); */
        lineEntry->advanceBox.x1 = MAX(lineEntry->advanceBox.x1, 0);
        /* lineEntry->advanceBox.x2 = MAX(lineEntry->advanceBox.x2, lineEntry->boundingBox.x2); */
        lineEntry->advanceBox.x2 = MIN(lineEntry->advanceBox.x2, (TsFixed_init(lineEntry->compositionWidth)+leftIndent));

        /* limit alignmentBox to fit between 0 & composition width */
        /* lineEntry->alignmentBox.x1 = MIN(lineEntry->alignmentBox.x1, lineEntry->boundingBox.x1); */
        lineEntry->alignmentBox.x1 = MAX(lineEntry->alignmentBox.x1, 0);
        /* lineEntry->alignmentBox.x2 = MAX(lineEntry->alignmentBox.x2, lineEntry->boundingBox.x2); */
        lineEntry->alignmentBox.x2 = MIN(lineEntry->alignmentBox.x2, (TsFixed_init(lineEntry->compositionWidth)+leftIndent));
    }

    /* after xAdjust & yAdjust applied, convert boxes from fixed point to integer */
    tsFixed_roundRect(&lineEntry->boundingBox);
    tsFixed_roundRect(&lineEntry->advanceBox);
    tsFixed_roundRect(&lineEntry->alignmentBox);

    lineEntry->lineFlags |= TS_LINE_COMPOSED;

    layout->lineCompParams.lineOrigin.y += TsFixed_round(bdlp->currPos.y);

#ifdef TS_ENABLE_DEBUG_LINE_INFO
    if(TsLayoutOptions_get1(layout->options, TS_DUMP_ALL_LINE_INFORMATION))
        dumpAllLineInformation(layout, currLineStart, currLineEnd, lineEntry->bidiBaseLevel);
#endif

    /* if line cannot be fit into current container then we need to move it to start of next container */
    if((layout->mode == TS_LAYOUT_MODE_CONTAINER_BASED) &&
      ((lineEntry->relLineOrigin.y + lineEntry->bottom) > layout->containerParams.sizeY) &&
      (layout->containerParams.index < (layout->containers.length - 1)))
    {
        layout->lineCompParams.containerIndex += 1;
        layout->lineCompParams.lineOrigin.y = 0;
        lineEntry->relLineOrigin.y = 0;
        lineEntry->containerIndex += 1;
    }

}


static void
addCharSpacingToCurrPosition(
    TsInt32 startIndex,
    TsInt32 index,
    TS_CONST TsTextProcessInfo *currCharTextData,
    PositionData *currPos,
    TS_CONST TsFixedWithRange *charSpacing
)
{
    if((index > startIndex) && ((currCharTextData->boundaryFlags & (TS_IS_EVEN(currCharTextData->bidiLevel) ? TS_GRAPHEME_START : TS_GRAPHEME_END)) != 0))
    {
        currPos->x += charSpacing->value;
    }
}


static void
addWordSpacingToCurrPosition(
    TsInt32 startIndex,
    TsInt32 index,
    TS_CONST TsTextProcessInfo *currCharTextData,
    PositionData *currPos,
    TS_CONST TsFixedWithRange *wordSpacing
)
{
    if((index > startIndex) && ((currCharTextData->boundaryFlags & (TS_IS_EVEN(currCharTextData->bidiLevel) ? TS_POTENTIAL_LINE_START : TS_POTENTIAL_LINE_END)) != 0))
    {
        currPos->x += wordSpacing->value;
    }
}


static void
processGlyphs(
    TsLayout *layout,
    TsBDLParams *bdlp,
    TS_CONST TsTextProcessInfo *currCharTextData,
    TsInt32 index,
    TsBool includeWhiteSpaceInBoundingBox
)
{
    TsIndex currLogicalOrder;

    if(layout->bdl.flags.isBlankLine &&
        ((currCharTextData->boundaryFlags & TS_GRAPHEME_END) != 0) &&
        ((currCharTextData->boundaryFlags & TS_LINE_BOUNDARY_AND_NEW_LINE) == 0) &&
        /* check for bidi-reordered CR-LF -> LF-CR */
        !(( (layout->lineCompParams.endIndex - layout->lineCompParams.startIndex) == 1) &&  
            (layout->fullText.textInfoArray[layout->lineCompParams.startIndex].character == TS_CHAR_LF) && (layout->fullText.textInfoArray[layout->lineCompParams.endIndex].character == TS_CHAR_CR)
        ))
    {
        layout->bdl.flags.isBlankLine = FALSE;
    }

    if(layout->mode != TS_LAYOUT_MODE_STRING_BASED)
    {
        addCharSpacingToCurrPosition(layout->lineCompParams.startIndex, index, currCharTextData, &bdlp->currPos, &layout->line.metrics.charSpacing);
        addWordSpacingToCurrPosition(layout->lineCompParams.startIndex, index, currCharTextData, &bdlp->currPos, &layout->line.metrics.wordSpacing);
    }

    setCurrCharPosition(layout, bdlp->currCharDispData, &currCharTextData->posDelta, &bdlp->currPos);
    if(bdlp->lineEntry->alignmentBox.x1 == TS_INT32_MAX)
    {
        updateLineAlignmentBox(bdlp->lineEntry, currCharTextData, &bdlp->currPos); /* update before changing pos for 1st char */
    }
    if((currCharTextData->sourceIndex < layout->lineCompParams.charsToHideSourceIndex.startIndex) || (currCharTextData->sourceIndex > layout->lineCompParams.charsToHideSourceIndex.endIndex))
    {
        /*** below code was previously in addCurrCharAdvanceToCurrPosition(), which is 'inlined' here to improve performance */

        /* TS_POSADJ_NONE is the most common case, so check for it first */
        if(currCharTextData->posDelta.indexType == TS_POSADJ_NONE)
        {
            bdlp->currPos.x += currCharTextData->advance.x + TsFixed_init(currCharTextData->posDelta.u.place.xAdvance);

            /* in theory we don't need to check for TS_LAYOUT_MODE_STRING_BASED before applying the advance.y,
            but it adds a layer of protection against bad font data in the normal use case */
            /* if(layout->mode == TS_LAYOUT_MODE_STRING_BASED) */
            bdlp->currPos.y += currCharTextData->advance.y + TsFixed_init(-currCharTextData->posDelta.u.place.yAdvance);
        } else if((currCharTextData->posDelta.indexType == TS_POSADJ_CONNECTED) && (currCharTextData->posDelta.index < 0))
        {
            if(layout->mode == TS_LAYOUT_MODE_STRING_BASED)
            {
                /* ToDo: change this to match the behavior of the non-string-based case below */
                bdlp->currPos.x += currCharTextData->advance.x + TsFixed_init(currCharTextData->posDelta.u.place.xAdvance);
                bdlp->currPos.y += currCharTextData->advance.y + TsFixed_init(-currCharTextData->posDelta.u.place.yAdvance);
            } else
            {
                TsFixed tempPosX;

                /* if the combining glyph's advance exceeds the base glyph's advance, then update the current position */
                tempPosX = currCharTextData->advance.x + TsFixed_init(currCharTextData->posDelta.u.place.xAdvance);
                if(tempPosX != 0)
                {
                    tempPosX += bdlp->currCharDispData->glyphX;
                    if(tempPosX > bdlp->currPos.x)
                    {
                        bdlp->currPos.x = tempPosX;
                    }
                }
            }
        } else if(currCharTextData->posDelta.indexType == TS_POSADJ_LIGACARET)
        {
            bdlp->currPos.x += currCharTextData->advance.x; /* do NOT include GPOS xAdvance! */
            bdlp->currPos.y += currCharTextData->advance.y; /* do NOT include GPOS yAdvance! */
        } else if((currCharTextData->posDelta.indexType == TS_POSADJ_COMBINING) && (currCharTextData->posDelta.index < 0))
        {
            bdlp->currPos.x += TsFixed_init(currCharTextData->posDelta.u.place.xAdvance);
            bdlp->currPos.y += TsFixed_init(-currCharTextData->posDelta.u.place.yAdvance);
        } else if((currCharTextData->posDelta.indexType == TS_POSADJ_COMBINING) && (currCharTextData->posDelta.index > 0))
        {
            bdlp->currPos.x -= TsFixed_init(currCharTextData->posDelta.u.place.xAdvance);
            bdlp->currPos.y -= TsFixed_init(-currCharTextData->posDelta.u.place.yAdvance);
        }
#if 0
        else if((currCharTextData->posDelta.indexType == TS_POSADJ_CONNECTED) && (currCharTextData->posDelta.index > 0))
        {
            /* Note: this code branch does not seem to be hit by any font we've seen so far */
            bdlp->currPos.x -= currCharTextData->advance.x + TsFixed_init(currCharTextData->posDelta.u.place.xAdvance);
            bdlp->currPos.y -= currCharTextData->advance.y + TsFixed_init(-currCharTextData->posDelta.u.place.yAdvance);
        }
        /*** end of what was addCurrCharAdvanceToCurrPosition() */
#endif

        updateLineAlignmentBox(bdlp->lineEntry, currCharTextData, &bdlp->currPos); /* update after changing pos for subsequent chars */

        if((bdlp->currCharDispData->caretX == COMBINE_WITH_NEXT) &&
           (currCharTextData->posDelta.indexType != TS_POSADJ_LIGACARET))
        {
            /* We don't have a valid glyphX or glyphY, yet. */
            /* "updateLineBoundingBox()" later, in "endLine()". */
        } else
        {
            updateLineBoundingBox(bdlp->lineEntry, bdlp->currCharDispData, currCharTextData, includeWhiteSpaceInBoundingBox);
        }
    }
    bdlp->lineEntry->lineLength++;

    currLogicalOrder = currCharTextData->logicalOrder;

    /* don't include a NOP glyph in minLogicalOrder unless it is really an inline image */
    if((currLogicalOrder < bdlp->lineEntry->minLogicalOrder) &&
       ((currCharTextData->glyphID != TsGlyphID_NOP) ||
        ((currCharTextData->boundaryFlags & TS_INLINE_IMAGE) != 0) ||
        (currCharTextData->character == TS_CHAR_TAB) ||
        ((currCharTextData->boundaryFlags & TS_REQUIRED_LINE_END) != 0) ))
    {
        bdlp->lineEntry->minLogicalOrder = currLogicalOrder;
        if(currLogicalOrder < layout->minLogicalOrder)
        {
            layout->minLogicalOrder = currLogicalOrder;
        }
    }

    if(currLogicalOrder > bdlp->lineEntry->maxLogicalOrder)
    {
        bdlp->lineEntry->maxLogicalOrder = currLogicalOrder; 
        if(currLogicalOrder > layout->maxLogicalOrder)
        {
            layout->maxLogicalOrder = currLogicalOrder;
        }
    }

    if(currCharTextData->sourceIndex < bdlp->lineEntry->minSourceIndex)
    {
        bdlp->lineEntry->minSourceIndex = currCharTextData->sourceIndex; 
    }

    if(currCharTextData->sourceIndex > bdlp->lineEntry->maxSourceIndex)
    {
        bdlp->lineEntry->maxSourceIndex = currCharTextData->sourceIndex; 
        if(currCharTextData->sourceIndex > layout->maxSourceIndex)
        {
            layout->maxSourceIndex = currCharTextData->sourceIndex;
        }
    }
}


/* This function is now a macro to improve performance */
#define addJustificationAdjustmentToCurrentPosition(le, currpos, currCTD)   \
            if(((currCTD)->boundaryFlags & TS_JUSTIFICATION_POINT) != 0)   \
                (currpos)->x += (le)->justificationAdjustment;


static TsResult
createBlankLineAtEndOfLayout(
    TsLayout *layout,
    TsBDLParams *bdlp
)
{
    TsResult result;
    TsFixed compWidth;
    TsFixed leftIndent;
    TsFontStyleParams *fontStyleParams;
    TsLineCompParams *lineCompParams;
    TsDisplayListLineEntry *prevLineEntry;
    TsLineSpacingInfo *lineSpacingInfo;
    TsTextFlow textFlow;
    TsRect proposedRect;
    TsRect actualRect;
    TsInt32 remainingSegments;
    TsTextDirection baseDirection;
    TsTextContainer *container;
    TsInt32 sizeX;
    TsInt32 sizeY;
    TsInt32 lineOriginY;

    /* get aliases */
    lineCompParams = &layout->lineCompParams;
    fontStyleParams = &layout->attribCache.fontStyleParams;
    lineSpacingInfo = &layout->bdl.lineSpacingInfo;

    /* create a blank line at the very end of the layout */
    prevLineEntry = bdlp->lineEntry;
    result = TsLayout_getLineEntry(layout, lineCompParams->lineSegmentNumber + 1, &bdlp->lineEntry);
    TS_CHECK_RESULT(result);

    if((layout->mode == TS_LAYOUT_MODE_CONTAINER_BASED) &&
      ((lineCompParams->lineOrigin.y + prevLineEntry->bottom) > layout->containerParams.sizeY) &&
      (layout->containerParams.index < (layout->containers.length - 1)))
    {
        TsTextContainerMap *containerMap;
        containerMap = TsDynamicArray_element(&layout->containers, layout->containerParams.index + 1);
        TS_RETURN_ERROR_IF_NULL(containerMap, TS_ERR);

        container = containerMap->container;
        result = TsTextContainer_getSize(container, &sizeX, &sizeY);
        TS_CHECK_RESULT(result);

        lineOriginY = 0;
    }
    else
    {
        container = layout->containerParams.pointer;
        sizeX = layout->containerParams.sizeX;
        sizeY = layout->containerParams.sizeY;
        lineOriginY = lineCompParams->lineOrigin.y;
    }

    TS_UNUSED_PARAMETER(sizeY);

    if(layout->mode != TS_LAYOUT_MODE_STRING_BASED)
    {
        baseDirection = TsText_getTextDirection(layout->source, layout->maxSourceIndex, NULL, NULL);
    }
    else
    {
        baseDirection = TS_NEUTRAL_DIRECTION;
    }

    textFlow.linesFlow  = TsLinesFlowTopToBottom;
    textFlow.glyphsFlow = (baseDirection != TS_RTL_DIRECTION) ? TsGlyphsFlowLeftToRight : TsGlyphsFlowRightToLeft;
    proposedRect.x1 = 0;
    proposedRect.x2 = sizeX;
    proposedRect.y1 = lineOriginY;
    proposedRect.y2 = lineOriginY + prevLineEntry->bottom;

    result = TsTextContainer_getRect(container, &textFlow, &proposedRect, &actualRect, &remainingSegments);
    TS_CHECK_RESULT(result);

    lineCompParams->lineOrigin.x = actualRect.x1;
    compWidth = actualRect.x2 - actualRect.x1;

    /* adjusting indents */
    bdlp->lineEntry->compositionWidth = compWidth - (prevLineEntry->originalCompositionWidth - prevLineEntry->compositionWidth);
    bdlp->lineEntry->originalCompositionWidth = compWidth;

    /* set line origin relative to container */
    bdlp->lineEntry->relLineOrigin = lineCompParams->lineOrigin;

    /* set some values */
    bdlp->currPos.x = 0;
    bdlp->currPos.y = 0;
    TS_MEMSET(&(layout->scratch), 0, sizeof(TsTextProcessInfo));
    bdlp->currCharTextData = &(layout->scratch); /* note that bdlp->currCharTextData may be one past the end of
                                                   layout->fullText->textInfoArray so use temp variable */
    bdlp->currCharTextData->sourceIndex = layout->maxSourceIndex + 1;

    /* create a blank line, using last bidiLevel to resolve direction if neutral */
    compWidth = beginLine(layout, bdlp, TRUE);

    /* set line sourceIndex info */
    bdlp->lineEntry->minSourceIndex = layout->maxSourceIndex; 
    bdlp->lineEntry->maxSourceIndex = layout->maxSourceIndex - 1; /* this should be one less than min, so length = 1 + max - min == 0 */
    
    lineSpacingInfo->ascender  = fontStyleParams->ascender;
    lineSpacingInfo->descenderLeading = fontStyleParams->descender + fontStyleParams->leading;
    if (TS_EXACT_LINE_SPACING == layout->bdl.lineSpacing.value)
        setInfoForExactSpacing(layout->bdl.lineSpacingAmount.value, layout->bdl.lineSpacingBaseline.value, lineSpacingInfo);
    lineSpacingInfo->lineSpacing = calcLineHeight(layout->bdl.lineSpacing.value, layout->bdl.lineSpacingAmount.value, lineSpacingInfo);

    leftIndent = TsText_getLeftIndent(layout->source, bdlp->currCharTextData->sourceIndex, NULL, NULL);
    bdlp->lineEntry->boundingBox.x1 = leftIndent;
    bdlp->lineEntry->boundingBox.x2 = leftIndent;
    bdlp->lineEntry->boundingBox.y1 = 0;
    bdlp->lineEntry->boundingBox.y2 = 0;

    endLine(layout, bdlp, NULL, NULL, compWidth, TRUE, bdlp->currCharTextData->sourceIndex);

    return result;
}

static void splitFlags(TsDisplayListEntry *src, TsDisplayListEntry *dest, TsBool srcIsStart)
{
    /* src  = glyph for character that is based on the original source text */
    /* dest = new glyph, not based on source text, e.g. ellipsis or hyphen  */  
    TsUInt16 flags;

    TS_SPLITFLAGS_DEBUG_MSG(("src->glyphID: %5d, dest->glyphID: %5d, srcIsStart: %1d\n", src->glyphID, dest->glyphID, srcIsStart));
    flags = src->boundaryFlags;
    if(flags == 0)
        flags = (TS_GRAPHEME_START | TS_GRAPHEME_END);

    if (srcIsStart)
    {
        src->boundaryFlags = flags & (TS_START_FLAGS | TS_OTHER_FLAGS);
        dest->boundaryFlags = (flags & (TS_END_FLAGS | TS_OTHER_FLAGS));
    }
    else
    {
        src->boundaryFlags = flags & (TS_END_FLAGS | TS_OTHER_FLAGS);
        dest->boundaryFlags = (flags & (TS_START_FLAGS | TS_OTHER_FLAGS));
    }
    dest->boundaryFlags &= ~TS_INLINE_IMAGE; /* new glyph should not be an inline image */
}

static void updateCaretX(TS_CONST TsDisplayListEntry *src, TsDisplayListEntry*dest, TsInt32 graphemeSize)
{
    TsInt32 i;

    /* update carerX */
    for (i = 0; i < graphemeSize; i++, dest++)
    {
        dest->caretX = src->caretX;
    }
}

static TsInt32 findSizeOfRTLGrapheme(TsDisplayListEntry *src, TsBool forward)
{
    if (forward)
    {
        if ((src->boundaryFlags & TS_GRAPHEME_START) == 0)
        {
            TsDisplayListEntry *p = src;
            while ((p->boundaryFlags & TS_GRAPHEME_START) == 0)
            {
                p++;
            }
            return (TsInt32)((p - src) + 1);
        }
        else
            return 1;
    }
    else
    {
        if ((src->boundaryFlags & TS_GRAPHEME_END) == 0)
        {
            TsDisplayListEntry *p = src;
            while ((p->boundaryFlags & TS_GRAPHEME_END) == 0)
            {
                p--;
            }
            return (TsInt32)((src - p) + 1);
        }
        else
            return 1;
    }
}

static void
prependTerminalGlyph(
    TsLayout *layout,
    TS_CONST TsTextProcessInfo *terminalCharTextData,
    TsBDLParams *bdlp,
    TsInt32 index
)
{
    /* use indices, etc. from first real char */
    bdlp->currCharDispData->sourceIndex = bdlp->currCharTextData->sourceIndex;
    bdlp->currCharDispData->logicalOrder = bdlp->currCharTextData->logicalOrder;
    bdlp->currCharDispData->boundaryFlags = bdlp->currCharTextData->boundaryFlags;
    /* Note: boundary flags will get split up later */

    /* get glyph, etc. from hyphen/ellipsis char */
    bdlp->currCharDispData->glyphID = terminalCharTextData->glyphID;
    bdlp->currCharDispData->boundaryFlags &= ~TS_INLINE_IMAGE;

    processGlyphs(layout, bdlp, terminalCharTextData, index, FALSE);
}


static void
appendTerminalGlyph(
    TsLayout *layout,
    TS_CONST TsTextProcessInfo *terminalCharTextData,
    TsBDLParams *bdlp,
    TsInt32 index
)
{
    if (TS_IS_ODD(bdlp->lineEntry->bidiBaseLevel))
    {
        /* use indices, etc. from last real char */
        bdlp->currCharDispData->sourceIndex = (bdlp->currCharTextData - 1)->sourceIndex;
        bdlp->currCharDispData->logicalOrder = (bdlp->currCharTextData - 1)->logicalOrder;
    }
    else
    {
        /* use the highest source index on the line */
        bdlp->currCharDispData->sourceIndex = bdlp->lineEntry->maxSourceIndex;
        bdlp->currCharDispData->logicalOrder = bdlp->lineEntry->maxLogicalOrder;
    }

    /* get glyph from hyphen/ellipsis char */
    bdlp->currCharDispData->glyphID = terminalCharTextData->glyphID;

    if ((TS_IS_ODD(bdlp->lineEntry->bidiBaseLevel)) ||
        (bdlp->lineEntry->maxSourceIndex == (bdlp->currCharTextData - 1)->sourceIndex))
    {
        if (((bdlp->currCharDispData-1)->boundaryFlags & TS_RTL_GLYPH) == 0)
        {
            TS_SPLITFLAGS_DEBUG_MSG(("splitFlags case  1 of 11: "));
            splitFlags(bdlp->currCharDispData - 1, bdlp->currCharDispData, TRUE); /* LTR */
        }
        else
        {
            TsInt32 graphemeSize =  findSizeOfRTLGrapheme(bdlp->currCharDispData - 1, FALSE);
            TS_SPLITFLAGS_DEBUG_MSG(("splitFlags case  2 of 11: "));
            splitFlags(bdlp->currCharDispData - 1, bdlp->currCharDispData, FALSE);
            updateCaretX(bdlp->currCharDispData - 1, bdlp->currCharDispData, graphemeSize);
        }
    }
    else
    {
        bdlp->currCharDispData->boundaryFlags = (TS_GRAPHEME_START | TS_GRAPHEME_END);
        if (TS_IS_ODD(bdlp->lineEntry->bidiBaseLevel))
        {
            bdlp->currCharDispData->boundaryFlags |= TS_RTL_GLYPH;
        }
    }

    /* clear out any copy of the inline image flag */
    bdlp->currCharDispData->boundaryFlags &= ~TS_INLINE_IMAGE;

    processGlyphs(layout, bdlp, terminalCharTextData, index, FALSE);
}


static void
insertMiddleGlyph(
    TsLayout *layout,
    TS_CONST TsTextProcessInfo *middleCharData,
    TsBDLParams *bdlp,
    TsInt32 index,
    TsInt32 indexToCopy
)
{
    TsTextProcessInfo *tia;

    tia = &layout->fullText.textInfoArray[indexToCopy];

    bdlp->currCharDispData->sourceIndex = tia->sourceIndex;
    bdlp->currCharDispData->logicalOrder = tia->logicalOrder;
    bdlp->currCharDispData->boundaryFlags = tia->boundaryFlags;
    bdlp->currCharDispData->boundaryFlags &= ~TS_INLINE_IMAGE;
    bdlp->currCharDispData->glyphID = middleCharData->glyphID;

    processGlyphs(layout, bdlp, middleCharData, index, FALSE);
}


static TsResult
checkDisplayList(TsLayout *layout)
{
    TsInt32 length;
    length = 1 + layout->lineCompParams.endIndex - layout->lineCompParams.startIndex;
    if(layout->lineCompParams.isHyphenNeeded)
        length += 1;
    if(layout->lineCompParams.isEllipsisNeeded)
        length += 1;

    if(layout->displayListLength + length >= layout->displayListAllocated)
    {
        return(TsLayout_growDisplayListMemory(layout, (layout->displayListLength + length)));
    }

    return(TS_OK);
}


static void
initLinePadding(
    TsLayout *layout,
    TsInt32 sourceIndex
)
{
    TsLinePadding *linePadding;

    linePadding = &layout->bdl.padding;

    if(layout->mode != TS_LAYOUT_MODE_STRING_BASED)
    {
        linePadding->before.value = TsText_getLinePaddingBefore(layout->source, sourceIndex, &linePadding->before.startIndex, &linePadding->before.endIndex);
        linePadding->after.value = TsText_getLinePaddingAfter(layout->source, sourceIndex, &linePadding->after.startIndex, &linePadding->after.endIndex);
    } else
    {
        linePadding->before.value = 0;
        linePadding->after.value = 0;
    }
}


static void
stringBasedInitializeLineSpacingInfo(TsLayout *layout)
{
    TsFontStyleParams *fontStyleParams;
    TsLineSpacingInfo *lineSpacingInfo;

    fontStyleParams = &layout->attribCache.fontStyleParams;
    lineSpacingInfo = &layout->bdl.lineSpacingInfo;

    TsLayout_updateFontStyleParams(layout, 0);

    lineSpacingInfo->ascender = fontStyleParams->ascender;
    lineSpacingInfo->descenderLeading = fontStyleParams->descender + fontStyleParams->leading;
    lineSpacingInfo->lineSpacing = lineSpacingInfo->ascender + lineSpacingInfo->descenderLeading;
}


static void
initializeBDLParams(TsLayout *layout)
{
    TsFixedWithRange_set(&layout->bdl.padding.before, TS_INT32_MIN, TS_INT32_MIN, 0);
    TsFixedWithRange_set(&layout->bdl.padding.after, TS_INT32_MIN, TS_INT32_MIN, 0);
    TsFixedWithRange_set(&layout->bdl.lineSpacingAmount, TS_INT32_MIN, TS_INT32_MIN, 0);
    TsFixedWithRange_set(&layout->bdl.lineSpacingBaseline, TS_INT32_MIN, TS_INT32_MIN, 0);
    TsLineSpacingWithRange_set(&layout->bdl.lineSpacing, TS_INT32_MIN, TS_INT32_MIN, 0);

    TsInlineImageMetricsWithRange_set(&layout->iim, TS_INT32_MIN, TS_INT32_MIN);
    layout->attribCache.fontStyleParams.startIndex = TS_INT32_MIN;
    layout->attribCache.fontStyleParams.endIndex = TS_INT32_MIN;

    layout->bdl.lastRTLSpace = TS_INT32_MAX;
    layout->bdl.lineSpacingInfo.lineSpacing = 0;
    layout->bdl.lineSpacingInfo.ascender = 0;
    layout->bdl.lineSpacingInfo.descenderLeading = 0;

    layout->bdl.flags.isBlankLine = TRUE;
    layout->bdl.flags.includeWhiteSpaceInBoundingBox = FALSE;
    layout->bdl.flags.pastWhiteSpace = FALSE;
    layout->bdl.flags.limitBoundingBoxToCompWidth = TsLayoutOptions_get1(layout->options, TS_LIMIT_BOUNDING_BOX_TO_COMP_WIDTH);
    layout->bdl.flags.wrapWhiteSpace = (TsBool)((TsLayoutOptions_getLineBreakModel(layout->options) & TS_LINE_BREAK_BIT_WRAP_WHITESPACE) != 0);
    layout->bdl.flags.isFirstLineOfParagraph = (layout->lineCompParams.startIndex > 0) ?
                                               (TsBool)((layout->fullText.textInfoArray[layout->lineCompParams.startIndex-1].boundaryFlags & TS_PARAGRAPH_BOUNDARY) == TS_PARAGRAPH_BOUNDARY) : TRUE;
    layout->bdl.flags.isLastLineOfParagraph = FALSE;

    initLinePadding(layout, layout->fullText.textInfoArray[layout->lineCompParams.startIndex].sourceIndex);

    if(layout->mode == TS_LAYOUT_MODE_STRING_BASED)
    {
        stringBasedInitializeLineSpacingInfo(layout);
    } else
    {
        TsFixedWithRange_set(&layout->line.metrics.charSpacing, TS_INT32_MIN, TS_INT32_MIN, 0);
        TsFixedWithRange_set(&layout->line.metrics.wordSpacing, TS_INT32_MIN, TS_INT32_MIN, 0);
    }
}


static TsInt32
stringBasedProcessLine(TsLayout *layout, TsBDLParams *bdlp)
{
    TsInt32 index;
    TsDisplayListEntry **currCharDispData;

    /*  string based mode */

    /* alias */
    currCharDispData = &bdlp->currCharDispData;

    index = layout->lineCompParams.startIndex;

    for(; index <= layout->lineCompParams.endIndex; index++, bdlp->currCharTextData++, (*currCharDispData)++)
    {
        if(layout->bdl.flags.limitBoundingBoxToCompWidth)
        {
            if (layout->bdl.flags.wrapWhiteSpace)
                layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
            else if (layout->bdl.flags.isFirstLineOfParagraph)
            {
                if(TS_IS_ODD(bdlp->lineEntry->bidiBaseLevel))
                {
                    /* Include space at the beginning of RTL line in the bounding box */
                    if(index >= layout->bdl.lastRTLSpace)
                        layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
                } else
                {
                    if(!layout->bdl.flags.pastWhiteSpace)
                    {
                        /* Include space at the beginning of LTR line in the bounding box */
                        if(TsUnicode_isWhitespace(bdlp->currCharTextData->character))
                            layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
                        else
                        {
                            layout->bdl.flags.includeWhiteSpaceInBoundingBox = FALSE;
                            layout->bdl.flags.pastWhiteSpace = TRUE;
                        }
                    }
                }
            }
        }

        (*currCharDispData)->sourceIndex = bdlp->currCharTextData->sourceIndex;
        (*currCharDispData)->logicalOrder = bdlp->currCharTextData->logicalOrder;
        (*currCharDispData)->boundaryFlags = bdlp->currCharTextData->boundaryFlags;
        if((bdlp->currCharTextData->sourceIndex < layout->lineCompParams.charsToHideSourceIndex.startIndex) || (bdlp->currCharTextData->sourceIndex > layout->lineCompParams.charsToHideSourceIndex.endIndex))
            (*currCharDispData)->glyphID = bdlp->currCharTextData->glyphID;
        else
            (*currCharDispData)->glyphID = TsGlyphID_NOP;

        /* clear boundary flags of non-displayed soft hyphens that are not isolated */
        if((bdlp->currCharTextData->character == TS_CHAR_SOFT_HYPHEN) && (bdlp->currCharTextData->glyphID == TsGlyphID_NOP))
        {
            if ((index > 0) &&
                !((bdlp->currCharTextData-1)->glyphID == TsGlyphID_NOP && ((bdlp->currCharTextData-1)->character != TS_CHAR_MONOSPACE_PADDING)))
            {
                bdlp->currCharDispData->boundaryFlags &= TS_CHAR_SOFT_HYPHEN_FLAGS_TO_PRESERVE;
            }
        }

        processGlyphs(layout, bdlp, bdlp->currCharTextData, index, layout->bdl.flags.includeWhiteSpaceInBoundingBox);

        if(layout->lineCompParams.width == TS_MAXIMUM_COMPOSITION_WIDTH)
        {
            if(!TS_GET_FLAG(layout->properties, TS_LAYOUT_IS_ROTATED))
            {
                /* not rotated - maximum width allowed is TS_MAXIMUM_COMPOSITION_WIDTH = 32K */
                if(((bdlp->currPos.x & TsFixed_lastNonSignBit) != 0) && (bdlp->currPos.x < 0)) /* < 0 indicates that we have overflowed,
                                                                                                  i.e. widths between 16K and 32K are allowed */
                    return -1;
            }
            else
            {
                /* rotated - maximum allowed in the direction in which the width is accumulated is 16K (which allows
                   for a maximum of 23592 pixels along the baseline when rotated). */
                if (    ((layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS) && ((bdlp->currPos.x & TsFixed_lastNonSignBit) != 0))
                     || ((layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS) && ((bdlp->currPos.y & TsFixed_lastNonSignBit) != 0))
                     || ((layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG) && ((bdlp->currPos.x & TsFixed_lastNonSignBit) == 0))
                     || ((layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_NEG) && ((bdlp->currPos.y & TsFixed_lastNonSignBit) == 0))
                   )
                {
                    return -1;
                }
            }
        }
    }

    return index;
}


static void
processLine(TsLayout *layout, TsBDLParams *bdlp)
{
    TsInt32 index;
    TsBool fontStyleChanged;

    /* non-string based mode */

    index = layout->lineCompParams.startIndex;

    for(; index <= layout->lineCompParams.endIndex; index++, bdlp->currCharTextData++, bdlp->currCharDispData++)
    {
        if(layout->bdl.flags.limitBoundingBoxToCompWidth)
        {
            if(layout->bdl.flags.wrapWhiteSpace)
                layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
            else if(layout->bdl.flags.isFirstLineOfParagraph)
            {
                if(TS_IS_ODD(bdlp->lineEntry->bidiBaseLevel))
                {
                    /* Include space at the beginning of RTL line in the bounding box */
                    if(index >= layout->bdl.lastRTLSpace)
                        layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
                } else
                {
                    if(!layout->bdl.flags.pastWhiteSpace)
                    {
                        /* Include space at the beginning of LTR line in the bounding box */
                        if(TsUnicode_isWhitespace(bdlp->currCharTextData->character))
                            layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
                        else
                        {
                            layout->bdl.flags.includeWhiteSpaceInBoundingBox = FALSE;
                            layout->bdl.flags.pastWhiteSpace = TRUE;
                        }
                    }
                }
            }
        }

        TsLayout_updateLinePadding(layout->source, bdlp->currCharTextData->sourceIndex, &layout->bdl.padding);
        fontStyleChanged = updateLineSpacingInfo(layout, bdlp->currCharTextData);
        if(fontStyleChanged)
        {
            /* if the font style has changed, reset y position in case glyphs in previous run had vertical advances */
            bdlp->currPos.y = bdlp->savedY;
        }

        bdlp->currCharDispData->sourceIndex = bdlp->currCharTextData->sourceIndex;
        bdlp->currCharDispData->logicalOrder = bdlp->currCharTextData->logicalOrder;
        bdlp->currCharDispData->boundaryFlags = bdlp->currCharTextData->boundaryFlags;
        if((bdlp->currCharTextData->sourceIndex < layout->lineCompParams.charsToHideSourceIndex.startIndex) || (bdlp->currCharTextData->sourceIndex > layout->lineCompParams.charsToHideSourceIndex.endIndex))
        {
            bdlp->currCharDispData->glyphID = bdlp->currCharTextData->glyphID;
        }
        else
        {
            /* hide wrapped whitespace(s) */
            bdlp->currCharDispData->glyphID = TsGlyphID_NOP;

            /* merge hidden chars into one grapheme */
            bdlp->currCharDispData->boundaryFlags &= ~(TS_GRAPHEME_START|TS_GRAPHEME_END);
            if(bdlp->currCharTextData->sourceIndex == layout->lineCompParams.charsToHideSourceIndex.startIndex)
                bdlp->currCharDispData->boundaryFlags |= TS_GRAPHEME_START;
            if(bdlp->currCharTextData->sourceIndex == layout->lineCompParams.charsToHideSourceIndex.endIndex)
                bdlp->currCharDispData->boundaryFlags |= TS_GRAPHEME_END;
        }

        
        /* clear boundary flags of non-displayed soft hyphens that are not isolated */
        if((bdlp->currCharTextData->character == TS_CHAR_SOFT_HYPHEN) && (bdlp->currCharTextData->glyphID == TsGlyphID_NOP))
        {
            if ((index > 0) &&
                !((bdlp->currCharTextData-1)->glyphID == TsGlyphID_NOP && ((bdlp->currCharTextData-1)->character != TS_CHAR_MONOSPACE_PADDING)))
            {
                bdlp->currCharDispData->boundaryFlags &= TS_CHAR_SOFT_HYPHEN_FLAGS_TO_PRESERVE;
            }
        }

        TsLayout_updateCharSpacing(layout->source, bdlp->currCharTextData->sourceIndex, &layout->line.metrics.charSpacing);
        TsLayout_updateWordSpacing(layout->source, bdlp->currCharTextData->sourceIndex, &layout->line.metrics.wordSpacing);

        /* add RTL glyph's justification adjustment *before* the glyph */
        if(TS_IS_ODD(bdlp->currCharTextData->bidiLevel))
            addJustificationAdjustmentToCurrentPosition(bdlp->lineEntry, &bdlp->currPos, bdlp->currCharTextData);

        processGlyphs(layout, bdlp, bdlp->currCharTextData, index, layout->bdl.flags.includeWhiteSpaceInBoundingBox);

        /* add LTR glyph's justification adjustment *after* the glyph */
        if(TS_IS_EVEN(bdlp->currCharTextData->bidiLevel))
            addJustificationAdjustmentToCurrentPosition(bdlp->lineEntry, &bdlp->currPos, bdlp->currCharTextData);

        /* if we reach a paragraph boundary, flag that this is the last line so we know to add space after it */
        if((bdlp->currCharTextData->boundaryFlags & TS_PARAGRAPH_BOUNDARY) != 0)
        {
            layout->bdl.flags.isLastLineOfParagraph = TRUE;
        }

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

static TsResult
processLineMiddleTruncation(TsLayout *layout, TsBDLParams *bdlp)
{
    TsBool fontStyleChanged;
    TsUInt8 bidiLevel;
    TsResult result;
    TsFixed halfWidth, targetWidth, widthSoFar, curWidth;
    TsInt32 index, glyphsOnLeft, glyphsOnRight, lastGoodStoppingIndex;
    TsInt32 graphemeCount = 0;
    TsTextProcessInfo localEllipsis;
    TsDisplayListEntry *trunCharEntry;

    /* make sure we are at the beginning */
    TS_ASSERT(bdlp->currCharTextData == layout->fullText.textInfoArray);
    TS_ASSERT(layout->lineCompParams.startIndex == 0);

    TS_MEMSET(&localEllipsis, 0, sizeof(TsTextProcessInfo));
    localEllipsis.character = layout->lineCompParams.ellipsis.character;


    /* there must be at least two graphemes */
    for (index = 0; ((index < layout->lineCompParams.endIndex) && (graphemeCount < 2)); index++)
    {
        if ((layout->fullText.textInfoArray[index].boundaryFlags & TS_GRAPHEME_END) != 0)
            graphemeCount++;
    }
    if (graphemeCount < 2)
        return TS_ERR_NO_CHARACTERS_LEFT_TO_COMPOSE;

    /*
     * Algorithm:
     * The ellipsis sould have the fontstyle of the glyph that it is
       visually after, in the logical reading order

       First figure out what will fit on the initial side including 1/2 of
       the width of the truncation character, then determine what will fit on
       the final side. Then transfer over the data like the regular
       processGlyphs().
    */

    bidiLevel = bdlp->lineEntry->bidiBaseLevel;
    halfWidth = TsFixed_init(layout->lineCompParams.width/2);

    /* if LTR we go left to right to see how much fits else go right to left */

    if(TS_IS_EVEN(bidiLevel))
    {
        TsLayout_updateFontStyleParams(layout, layout->lineCompParams.startIndex);
        localEllipsis.sourceIndex = layout->fullText.textInfoArray[layout->lineCompParams.startIndex].sourceIndex;
        result = updateTruncChar(layout, &localEllipsis);
        TS_CHECK_RESULT(result);
        layout->lineCompParams.ellipsis = localEllipsis;

        targetWidth = halfWidth - TsFixed_div(localEllipsis.advance.x, TS_FIXED_TWO);

        /* add up widths for the left side. Stop only at a grapheme end (grapheme start if RTL).
           If it is not a potential line break, check if the previous glyph is and go back to that if so */
        lastGoodStoppingIndex = 0;
        glyphsOnLeft = 0;
        widthSoFar = TS_FIXED_ZERO;

        /* figure out many glyphs will fit on the left */
        for(index = 0; index <= layout->lineCompParams.endIndex; index++)
        {
            fontStyleChanged = TsLayout_updateFontStyleParams(layout, layout->fullText.textInfoArray[index].sourceIndex);
            if(fontStyleChanged)
            {
                localEllipsis.sourceIndex = layout->fullText.textInfoArray[index].sourceIndex;
                result = updateTruncChar(layout, &localEllipsis);
                TS_CHECK_RESULT(result);

                targetWidth = halfWidth - TsFixed_div(localEllipsis.advance.x, TS_FIXED_TWO);
            }

            curWidth = layout->fullText.textInfoArray[index].advance.x;

            if(curWidth + widthSoFar > targetWidth)
            {
                if(widthSoFar == 0)
                    return TS_ERR_COULD_NOT_FIT_WIDTH;   /* nothing fits */

                glyphsOnLeft = lastGoodStoppingIndex+1;
                break;
            }
            else
            {
                widthSoFar += curWidth;

                if ((((layout->fullText.textInfoArray[index].boundaryFlags & TS_RTL_GLYPH) != 0) &&
                     ((layout->fullText.textInfoArray[index].boundaryFlags & TS_GRAPHEME_START) != 0)) ||
                    (((layout->fullText.textInfoArray[index].boundaryFlags & TS_RTL_GLYPH) == 0) &&
                     ((layout->fullText.textInfoArray[index].boundaryFlags & TS_GRAPHEME_END) != 0)))
                {
                    lastGoodStoppingIndex = index;
                    layout->lineCompParams.ellipsis = localEllipsis;
                }
            }
        }

        /* make sure there is room for the truncation character */
        if (widthSoFar + layout->lineCompParams.ellipsis.advance.x > TsFixed_init(layout->lineCompParams.width))
            return TS_ERR_COULD_NOT_FIT_WIDTH; /* can't fit */

        targetWidth = halfWidth - TsFixed_div(layout->lineCompParams.ellipsis.advance.x, TS_FIXED_TWO);

        /* ok we  have glyphsOnLeft, now see what fits on the right */


        /* add up widths on the right side starting from the end.  Stop only at a grapheme start. 
           If the previous grapheme to where we will stop is not a potential line break, check if the
           one where we will stop is and if it is, stop at the grapheme to the right of it instead */
        widthSoFar = TS_FIXED_ZERO;
        glyphsOnRight = 0;
        lastGoodStoppingIndex = layout->lineCompParams.endIndex;

        for(index = layout->lineCompParams.endIndex; index > 0; index--)
        {
            curWidth = layout->fullText.textInfoArray[index].advance.x;

            if(curWidth + widthSoFar > targetWidth)
            {
                glyphsOnRight = layout->lineCompParams.endIndex+1 - lastGoodStoppingIndex;
                break;
            }
            else
            {
                widthSoFar += curWidth;

                /* must be the beginning of a grapheme (end if line is RTL) */
                if ((((layout->fullText.textInfoArray[index].boundaryFlags & TS_RTL_GLYPH) != 0) &&
                     ((layout->fullText.textInfoArray[index].boundaryFlags & TS_GRAPHEME_END) != 0)) ||
                    (((layout->fullText.textInfoArray[index].boundaryFlags & TS_RTL_GLYPH) == 0) &&
                     ((layout->fullText.textInfoArray[index].boundaryFlags & TS_GRAPHEME_START) != 0)))
                {
                    lastGoodStoppingIndex = index;
                }
            }
        }

        if (lastGoodStoppingIndex == layout->lineCompParams.endIndex)
            return TS_ERR_COULD_NOT_FIT_WIDTH; /* no graphemes fit on the right */
    }
    else
    {
        /* RTL line */

        index = layout->lineCompParams.endIndex;

        TsLayout_updateFontStyleParams(layout, layout->fullText.textInfoArray[layout->lineCompParams.endIndex].sourceIndex);
        localEllipsis.sourceIndex = layout->fullText.textInfoArray[layout->lineCompParams.endIndex].sourceIndex;
        result = updateTruncChar(layout, &localEllipsis);
        TS_CHECK_RESULT(result);
        layout->lineCompParams.ellipsis = localEllipsis;

        targetWidth = halfWidth - TsFixed_div(localEllipsis.advance.x, TS_FIXED_TWO);

        /* add up widths on the right side starting from the end.  Stop only at a grapheme start.
           If the previous grapheme to where we will stop is not a potential line break, check if the
           one where we will stop is and if it is, stop at the grapheme to the right of it instead */
        widthSoFar = TS_FIXED_ZERO;
        glyphsOnRight = 0;
        lastGoodStoppingIndex = index;

        for(; index > 0; index--)
        {
            fontStyleChanged = TsLayout_updateFontStyleParams(layout, layout->fullText.textInfoArray[index].sourceIndex);
            if(fontStyleChanged)
            {
                localEllipsis.sourceIndex = layout->fullText.textInfoArray[index].sourceIndex;
                result = updateTruncChar(layout, &localEllipsis);
                TS_CHECK_RESULT(result);

                targetWidth = halfWidth - TsFixed_div(localEllipsis.advance.x, TS_FIXED_TWO);
            }

            curWidth = layout->fullText.textInfoArray[index].advance.x;

            if(curWidth + widthSoFar > targetWidth)
            {
                if (widthSoFar == 0)
                    return TS_ERR_COULD_NOT_FIT_WIDTH;

                glyphsOnRight = layout->lineCompParams.endIndex+1 - lastGoodStoppingIndex;
                break;
            }
            else
            {
                widthSoFar += curWidth;

                /* must be the beginning of a grapheme (end if line is RTL) */
                if ((((layout->fullText.textInfoArray[index].boundaryFlags & TS_RTL_GLYPH) != 0) &&
                     ((layout->fullText.textInfoArray[index].boundaryFlags & TS_GRAPHEME_END) != 0)) ||
                    (((layout->fullText.textInfoArray[index].boundaryFlags & TS_RTL_GLYPH) == 0) &&
                     ((layout->fullText.textInfoArray[index].boundaryFlags & TS_GRAPHEME_START) != 0)))
                {
                    lastGoodStoppingIndex = index;
                    layout->lineCompParams.ellipsis = localEllipsis;
                }
            }
        }

        /* make sure there is room for the truncation character */
        if (widthSoFar + layout->lineCompParams.ellipsis.advance.x > TsFixed_init(layout->lineCompParams.width))
            return TS_ERR_COULD_NOT_FIT_WIDTH; /* can't fit */

        targetWidth = halfWidth - TsFixed_div(layout->lineCompParams.ellipsis.advance.x, TS_FIXED_TWO);

        /* add up widths for the left side. Stop only at a grapheme end (grapheme start if RTL). 
           If it is not a potential line break, check if the previous glyph is and go back to that if so */
        lastGoodStoppingIndex = 0;
        glyphsOnLeft = 0;
        widthSoFar = TS_FIXED_ZERO;

        /* figure out many glyphs will fit on the left */
        for(index = 0; index <= layout->lineCompParams.endIndex; index++)
        {
            curWidth = layout->fullText.textInfoArray[index].advance.x;

            if(curWidth + widthSoFar > targetWidth)
            {
                if(widthSoFar == 0)
                    return TS_ERR_COULD_NOT_FIT_WIDTH;   /* nothing fits */

                glyphsOnLeft = lastGoodStoppingIndex+1;
                break;
            }
            else
            {
                widthSoFar += curWidth;

                if ((((layout->fullText.textInfoArray[index].boundaryFlags & TS_RTL_GLYPH) != 0) &&
                     ((layout->fullText.textInfoArray[index].boundaryFlags & TS_GRAPHEME_START) != 0)) ||
                    (((layout->fullText.textInfoArray[index].boundaryFlags & TS_RTL_GLYPH) == 0) &&
                     ((layout->fullText.textInfoArray[index].boundaryFlags & TS_GRAPHEME_END) != 0)))
                {
                    lastGoodStoppingIndex = index;
                }
            }
        }

        if (glyphsOnLeft == 0)
            return TS_ERR_COULD_NOT_FIT_WIDTH; /* no graphemes fit on the left */

    }

    /*  now actually put them in the display list */

    index = layout->lineCompParams.startIndex;

    for(; index < glyphsOnLeft; index++, bdlp->currCharTextData++, bdlp->currCharDispData++)
    {
        if(layout->bdl.flags.limitBoundingBoxToCompWidth)
        {
            if(layout->bdl.flags.wrapWhiteSpace)
                layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
            else if(layout->bdl.flags.isFirstLineOfParagraph)
            {
                if(TS_IS_ODD(bdlp->lineEntry->bidiBaseLevel))
                {
                    /* Include space at the beginning of RTL line in the bounding box */
                    if(index >= layout->bdl.lastRTLSpace)
                        layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
                } else
                {
                    if(!layout->bdl.flags.pastWhiteSpace)
                    {
                        /* Include space at the beginning of LTR line in the bounding box */
                        if(TsUnicode_isWhitespace(bdlp->currCharTextData->character))
                            layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
                        else
                        {
                            layout->bdl.flags.includeWhiteSpaceInBoundingBox = FALSE;
                            layout->bdl.flags.pastWhiteSpace = TRUE;
                        }
                    }
                }
            }
        }

        TsLayout_updateLinePadding(layout->source, bdlp->currCharTextData->sourceIndex, &layout->bdl.padding);
        updateLineSpacingInfo(layout, bdlp->currCharTextData);

        bdlp->currCharDispData->sourceIndex = bdlp->currCharTextData->sourceIndex;
        bdlp->currCharDispData->logicalOrder = bdlp->currCharTextData->logicalOrder;
        bdlp->currCharDispData->boundaryFlags = bdlp->currCharTextData->boundaryFlags;
        if((bdlp->currCharTextData->sourceIndex < layout->lineCompParams.charsToHideSourceIndex.startIndex) || (bdlp->currCharTextData->sourceIndex > layout->lineCompParams.charsToHideSourceIndex.endIndex))
        {
            bdlp->currCharDispData->glyphID = bdlp->currCharTextData->glyphID;
        }
        else
        {
            /* hide wrapped whitespace(s) */
            bdlp->currCharDispData->glyphID = TsGlyphID_NOP;

            /* merge hidden chars into one grapheme */
            bdlp->currCharDispData->boundaryFlags &= ~(TS_GRAPHEME_START|TS_GRAPHEME_END);
            if(bdlp->currCharTextData->sourceIndex == layout->lineCompParams.charsToHideSourceIndex.startIndex)
                bdlp->currCharDispData->boundaryFlags |= TS_GRAPHEME_START;
            if(bdlp->currCharTextData->sourceIndex == layout->lineCompParams.charsToHideSourceIndex.endIndex)
                bdlp->currCharDispData->boundaryFlags |= TS_GRAPHEME_END;
        }

        /* clear boundary flags of non-displayed soft hyphens that are not isolated */
        if((bdlp->currCharTextData->character == TS_CHAR_SOFT_HYPHEN) && (bdlp->currCharTextData->glyphID == TsGlyphID_NOP))
        {
            if ((index > 0) &&
                !((bdlp->currCharTextData-1)->glyphID == TsGlyphID_NOP && ((bdlp->currCharTextData-1)->character != TS_CHAR_MONOSPACE_PADDING)))
            {
                bdlp->currCharDispData->boundaryFlags &= TS_CHAR_SOFT_HYPHEN_FLAGS_TO_PRESERVE;
            }
        }

        TsLayout_updateCharSpacing(layout->source, bdlp->currCharTextData->sourceIndex, &layout->line.metrics.charSpacing);
        TsLayout_updateWordSpacing(layout->source, bdlp->currCharTextData->sourceIndex, &layout->line.metrics.wordSpacing);

        /* add RTL glyph's justification adjustment *before* the glyph */
        if(TS_IS_ODD(bdlp->currCharTextData->bidiLevel))
            addJustificationAdjustmentToCurrentPosition(bdlp->lineEntry, &bdlp->currPos, bdlp->currCharTextData);

        processGlyphs(layout, bdlp, bdlp->currCharTextData, index, layout->bdl.flags.includeWhiteSpaceInBoundingBox);

        /* add LTR glyph's justification adjustment *after* the glyph */
        if(TS_IS_EVEN(bdlp->currCharTextData->bidiLevel))
            addJustificationAdjustmentToCurrentPosition(bdlp->lineEntry, &bdlp->currPos, bdlp->currCharTextData);

        /* if we reach a paragraph boundary, flag that this is the last line so we know to add space after it */
        if((bdlp->currCharTextData->boundaryFlags & TS_PARAGRAPH_BOUNDARY) != 0)
        {
            layout->bdl.flags.isLastLineOfParagraph = TRUE;
        }
    }

    /* put the ellipsis in the display list */
    trunCharEntry = bdlp->currCharDispData;
    if(TS_IS_EVEN(bidiLevel))
    {
        insertMiddleGlyph(layout, &layout->lineCompParams.ellipsis, bdlp, index, layout->lineCompParams.startIndex + glyphsOnLeft - 1);
        if (((bdlp->currCharDispData-1)->boundaryFlags & TS_RTL_GLYPH) == 0)
        {
            TS_SPLITFLAGS_DEBUG_MSG(("splitFlags case  3 of 11: "));
            splitFlags(bdlp->currCharDispData-1, bdlp->currCharDispData, TRUE);
        }
        else
        {
            TsInt32 graphemeSize;
            graphemeSize =  findSizeOfRTLGrapheme(bdlp->currCharDispData - 1, FALSE);
            TS_SPLITFLAGS_DEBUG_MSG(("splitFlags case  4 of 11: "));
            splitFlags(bdlp->currCharDispData-1, bdlp->currCharDispData, FALSE);
            updateCaretX(bdlp->currCharDispData-1, bdlp->currCharDispData, graphemeSize);
        }
    }
    else
    {
        insertMiddleGlyph(layout, &layout->lineCompParams.ellipsis, bdlp, index, layout->lineCompParams.endIndex + 1 - glyphsOnRight);
    }

    /* now put the glyphs on the right in the display list */
    index = layout->lineCompParams.endIndex + 1 - glyphsOnRight;

    bdlp->currCharTextData = &layout->fullText.textInfoArray[index];
    bdlp->currCharDispData = &layout->displayList[glyphsOnLeft+1];

    for(; index <= layout->lineCompParams.endIndex; index++, bdlp->currCharTextData++, bdlp->currCharDispData++)
    {
        if(layout->bdl.flags.limitBoundingBoxToCompWidth)
        {
            if(layout->bdl.flags.wrapWhiteSpace)
                layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
            else if(layout->bdl.flags.isFirstLineOfParagraph)
            {
                if(TS_IS_ODD(bdlp->lineEntry->bidiBaseLevel))
                {
                    /* Include space at the beginning of RTL line in the bounding box */
                    if(index >= layout->bdl.lastRTLSpace)
                        layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
                } else
                {
                    if(!layout->bdl.flags.pastWhiteSpace)
                    {
                        /* Include space at the beginning of LTR line in the bounding box */
                        if(TsUnicode_isWhitespace(bdlp->currCharTextData->character))
                            layout->bdl.flags.includeWhiteSpaceInBoundingBox = TRUE;
                        else
                        {
                            layout->bdl.flags.includeWhiteSpaceInBoundingBox = FALSE;
                            layout->bdl.flags.pastWhiteSpace = TRUE;
                        }
                    }
                }
            }
        }

        TsLayout_updateLinePadding(layout->source, bdlp->currCharTextData->sourceIndex, &layout->bdl.padding);
        updateLineSpacingInfo(layout, bdlp->currCharTextData);

        bdlp->currCharDispData->sourceIndex = bdlp->currCharTextData->sourceIndex;
        bdlp->currCharDispData->logicalOrder = bdlp->currCharTextData->logicalOrder;
        bdlp->currCharDispData->boundaryFlags = bdlp->currCharTextData->boundaryFlags;
        if((bdlp->currCharTextData->sourceIndex < layout->lineCompParams.charsToHideSourceIndex.startIndex) || (bdlp->currCharTextData->sourceIndex > layout->lineCompParams.charsToHideSourceIndex.endIndex))
        {
            bdlp->currCharDispData->glyphID = bdlp->currCharTextData->glyphID;
        }
        else
        {
            /* hide wrapped whitespace(s) */
            bdlp->currCharDispData->glyphID = TsGlyphID_NOP;

            /* merge hidden chars into one grapheme */
            bdlp->currCharDispData->boundaryFlags &= ~(TS_GRAPHEME_START|TS_GRAPHEME_END);
            if(bdlp->currCharTextData->sourceIndex == layout->lineCompParams.charsToHideSourceIndex.startIndex)
                bdlp->currCharDispData->boundaryFlags |= TS_GRAPHEME_START;
            if(bdlp->currCharTextData->sourceIndex == layout->lineCompParams.charsToHideSourceIndex.endIndex)
                bdlp->currCharDispData->boundaryFlags |= TS_GRAPHEME_END;
        }

        /* clear boundary flags of non-displayed soft hyphens that are not isolated */
        if((bdlp->currCharTextData->character == TS_CHAR_SOFT_HYPHEN) && (bdlp->currCharTextData->glyphID == TsGlyphID_NOP))
        {
            if ((index > 0) &&
                !((bdlp->currCharTextData-1)->glyphID == TsGlyphID_NOP && ((bdlp->currCharTextData-1)->character != TS_CHAR_MONOSPACE_PADDING)))
            {
                bdlp->currCharDispData->boundaryFlags &= TS_CHAR_SOFT_HYPHEN_FLAGS_TO_PRESERVE;
            }
        }

        TsLayout_updateCharSpacing(layout->source, bdlp->currCharTextData->sourceIndex, &layout->line.metrics.charSpacing);
        TsLayout_updateWordSpacing(layout->source, bdlp->currCharTextData->sourceIndex, &layout->line.metrics.wordSpacing);

        /* add RTL glyph's justification adjustment *before* the glyph */
        if(TS_IS_ODD(bdlp->currCharTextData->bidiLevel))
            addJustificationAdjustmentToCurrentPosition(bdlp->lineEntry, &bdlp->currPos, bdlp->currCharTextData);

        processGlyphs(layout, bdlp, bdlp->currCharTextData, index, layout->bdl.flags.includeWhiteSpaceInBoundingBox);

        /* add LTR glyph's justification adjustment *after* the glyph */
        if(TS_IS_EVEN(bdlp->currCharTextData->bidiLevel))
            addJustificationAdjustmentToCurrentPosition(bdlp->lineEntry, &bdlp->currPos, bdlp->currCharTextData);

        /* if we reach a paragraph boundary, flag that this is the last line so we know to add space after it */
        if((bdlp->currCharTextData->boundaryFlags & TS_PARAGRAPH_BOUNDARY) != 0)
        {
            layout->bdl.flags.isLastLineOfParagraph = TRUE;
        }
    }

    if(TS_IS_ODD(bidiLevel))
    {
        if (((trunCharEntry+1)->boundaryFlags & TS_RTL_GLYPH) == 0)
        {
            TS_SPLITFLAGS_DEBUG_MSG(("splitFlags case  5 of 11: "));
            splitFlags(trunCharEntry+1, trunCharEntry, TRUE);
        }
        else
        {
            TsInt32 graphemeSize = findSizeOfRTLGrapheme(trunCharEntry+1, TRUE);
            TS_SPLITFLAGS_DEBUG_MSG(("splitFlags case  6 of 11: "));
            splitFlags(trunCharEntry+1, trunCharEntry, TRUE);

            updateCaretX(trunCharEntry, trunCharEntry+1, graphemeSize);
        }
    }

    layout->displayListLength = glyphsOnLeft + glyphsOnRight + 1;

    return TS_OK;
}

static void
unionRTLWhiteSpace(TsDisplayListLineEntry *lineEntry, TS_CONST PositionData *currPos)
{
    TsRect boundingBox;

    boundingBox.x1 = currPos->x;
    boundingBox.x2 = currPos->x;
    boundingBox.y1 = currPos->y;
    boundingBox.y2 = currPos->y;

    TsRect_union(&lineEntry->boundingBox, &lineEntry->boundingBox, &boundingBox);
}

TsResult
TsLayout_buildDisplayLine(TsLayout *layout)
{
    TsInt32 index;
    TsResult result;
    TsFixed compWidth;
    TsLineCompParams *lineCompParams;
    TsDisplayListEntry *currLineStart;
    TsBDLParams bdlp;
    TsSingleLineTruncation truncMode = TS_SINGLE_LINE_TRUNCATION_NONE;

    /* see if the display list needs to grow */
    result = checkDisplayList(layout);
    TS_CHECK_RESULT(result);

    /* initialze the values in the layout->bdl structure */
    initializeBDLParams(layout);

    /* get alias */
    lineCompParams = &layout->lineCompParams;

    if (layout->subMode == TS_LAYOUT_SUBMODE_SINGLE_LINE_TRUNCATION)
        truncMode = TsLayoutOptions_getSingleLineTruncation(layout->options);

    /* initialze the values in the local bdlp structure */
    bdlp.currCharTextData = &layout->fullText.textInfoArray[lineCompParams->startIndex];
    bdlp.currCharDispData = currLineStart = &layout->displayList[layout->displayListLength];
    result = TsLayout_getLineEntry(layout, lineCompParams->lineSegmentNumber, &bdlp.lineEntry); TS_CHECK_RESULT(result);
    bdlp.currPos.x = 0;
    bdlp.currPos.y = 0;

    /* initialize values in the line entry and current position */
    compWidth = beginLine(layout, &bdlp, layout->bdl.flags.isFirstLineOfParagraph);

    /* For RTL lines, insert the truncation character and/or hyphen if needed, also if
       in limit bounding box... mode check for any leading whitespace on the line */
    if(TS_IS_ODD(bdlp.lineEntry->bidiBaseLevel))
    {
        index = lineCompParams->startIndex;

        if ((lineCompParams->isEllipsisNeeded) && ((truncMode == TS_SINGLE_LINE_TRUNCATION_NONE) || (truncMode == TS_SINGLE_LINE_TRUNCATION_END)))
        {
            prependTerminalGlyph(layout, &lineCompParams->ellipsis, &bdlp, index);
            bdlp.currCharDispData++;
        }
        if(lineCompParams->isHyphenNeeded)
        {
            prependTerminalGlyph(layout, &lineCompParams->hyphen, &bdlp, index);
            bdlp.currCharDispData++;
        }

        if((layout->bdl.flags.limitBoundingBoxToCompWidth &&
                layout->bdl.flags.isFirstLineOfParagraph) && (!layout->bdl.flags.wrapWhiteSpace))
        {
            /* Determine if there is whitespace at the beginning of the RTL line and remember
               the index of the last (leftmost) leading whitespace character. These will be included
               in the bounding box calculation below */
            TsTextProcessInfo *firstLineTextData;
            firstLineTextData = &layout->fullText.textInfoArray[lineCompParams->endIndex];

            for(index = lineCompParams->endIndex; index >= lineCompParams->startIndex; index--, firstLineTextData--)
            {
                if(!TsUnicode_isWhitespace(firstLineTextData->character))
                    break;

                layout->bdl.lastRTLSpace = index;
            }
        }
    }
    else
    {
        index = lineCompParams->startIndex;

        if ((truncMode == TS_SINGLE_LINE_TRUNCATION_BEGINNING) && (layout->lineCompParams.isEllipsisNeeded))
        {
            prependTerminalGlyph(layout, &lineCompParams->ellipsis, &bdlp, index);
            bdlp.currCharDispData++;
        }
    }

    /* process all the glyphs on the line */
    if(layout->mode == TS_LAYOUT_MODE_STRING_BASED)
    {
        index = stringBasedProcessLine(layout, &bdlp);
        if (index == -1)
        {
            return TS_ERR_ARGUMENT_OUT_OF_RANGE;
        }
    } else
    {
        index = 0;
        bdlp.savedY = bdlp.currPos.y; /* save the y position in case some glyphs have vertical advance adjustments */
        if ((TS_SINGLE_LINE_TRUNCATION_MIDDLE != truncMode) ||
            (layout->line.metrics.nonWhiteLineLength <= TsFixed_init(lineCompParams->width)))
        {
            processLine(layout, &bdlp);
        }
        else
        {
            result = processLineMiddleTruncation(layout, &bdlp);
            lineCompParams->isEllipsisNeeded = FALSE;
            if (result != TS_OK)
            {
                layout->numLines = 0;
                return result;
            }
        }
        bdlp.currPos.y = bdlp.savedY; /* restore the y position in case some glyphs had vertical advance adjustments */
    }

    /* For RTL lines, include the width of the rightmost space in the bounding box */
    if(TS_IS_ODD(bdlp.lineEntry->bidiBaseLevel))
    {
        if(layout->bdl.flags.limitBoundingBoxToCompWidth && layout->bdl.flags.isFirstLineOfParagraph &&
           (layout->bdl.lastRTLSpace != TS_INT32_MAX))
        {
            unionRTLWhiteSpace(bdlp.lineEntry, &bdlp.currPos);
        }
    }

#ifndef TS_NO_BIDIRECTIONAL
    /* If there are bidi characters in the layout, set the caretX for any RTL combinations.
       Note: Function called if there is any bidi in the entire layout, consider changing to do on a
             paragraph basis. */
    if(layout->bidiNeededForLayout)
        setCaretXForRTLCombinations(bdlp.lineEntry, currLineStart, bdlp.currCharDispData,
                                    bdlp.currCharTextData, layout->bdl.flags.includeWhiteSpaceInBoundingBox);
#endif

    /* for LTR lines, insert the hyphen and/or truncation character if needed */
    if(TS_IS_EVEN(bdlp.lineEntry->bidiBaseLevel))
    {
        if(lineCompParams->isHyphenNeeded)
        {
            appendTerminalGlyph(layout, &lineCompParams->hyphen, &bdlp, index);

            /* if the previous item is a soft hyphen, clear the grapheme start flag on the corresponding NOP
               and the grapheme end flag of the character before that so that it and the inserted hyphen
               will form a grapheme cluster */
            if (((bdlp.currCharTextData-1)->glyphID == TsGlyphID_NOP) &&
                (TS_CHAR_SOFT_HYPHEN == TsText_getChar(layout->source, (bdlp.currCharDispData-1)->sourceIndex)) &&
                (bdlp.currCharDispData - currLineStart > 1))
            {
                (bdlp.currCharDispData-1)->boundaryFlags &= ~(TS_GRAPHEME_START);
                (bdlp.currCharDispData-2)->boundaryFlags &= ~(TS_GRAPHEME_END);
            }

            bdlp.currCharDispData++;
        }
        if(lineCompParams->isEllipsisNeeded)
        {
            if (truncMode == TS_SINGLE_LINE_TRUNCATION_BEGINNING)
            {
                if (((currLineStart+1)->boundaryFlags & TS_RTL_GLYPH) == 0)
                {
                    TS_SPLITFLAGS_DEBUG_MSG(("splitFlags case  7 of 11: "));
                    splitFlags(currLineStart + 1, currLineStart, FALSE);
                }
                else
                {
                    TsInt32 graphemeSize =  findSizeOfRTLGrapheme(currLineStart + 1, TRUE);
                    TS_SPLITFLAGS_DEBUG_MSG(("splitFlags case  8 of 11: "));
                    splitFlags(currLineStart + 1, currLineStart, TRUE);
                    updateCaretX(currLineStart, currLineStart + 1, graphemeSize);
                }
            }
            else
            {
                appendTerminalGlyph(layout, &lineCompParams->ellipsis, &bdlp, index);
                bdlp.currCharDispData++;
            }
        }
    } else /* must be TS_IS_ODD(bidiLevel) */
    {
        if(lineCompParams->isEllipsisNeeded)
        {
            if (truncMode == TS_SINGLE_LINE_TRUNCATION_BEGINNING)
            {
                appendTerminalGlyph(layout, &lineCompParams->ellipsis, &bdlp, index);
                bdlp.currCharDispData->caretX = (bdlp.currCharDispData-1)->caretX;
                bdlp.currCharDispData++;
            }
            else
            {
                if (((currLineStart+1)->boundaryFlags & TS_RTL_GLYPH) == 0)
                {
                    if (bdlp.lineEntry->maxSourceIndex == (currLineStart)->sourceIndex)
                    {
                        TS_SPLITFLAGS_DEBUG_MSG(("splitFlags case  9 of 11: "));
                        splitFlags(currLineStart + 1, currLineStart, FALSE);
                    }
                    else
                    {
                        currLineStart->sourceIndex = bdlp.lineEntry->maxSourceIndex + 1;
                        currLineStart->logicalOrder = bdlp.lineEntry->maxLogicalOrder + 1;
                        currLineStart->boundaryFlags = (TS_GRAPHEME_START | TS_GRAPHEME_END);
                        currLineStart->boundaryFlags |= TS_RTL_GLYPH;
                    }
                }
                else
                {
                    TsInt32 graphemeSize =  findSizeOfRTLGrapheme(currLineStart + 1, TRUE);
                    TS_SPLITFLAGS_DEBUG_MSG(("splitFlags case 10 of 11: "));
                    splitFlags(currLineStart + 1, currLineStart, TRUE);
                    updateCaretX(currLineStart, currLineStart + 1, graphemeSize);
                }
            }
        }
        if(lineCompParams->isHyphenNeeded)
        {
            TsDisplayListEntry *start;

            start = (lineCompParams->isEllipsisNeeded) ? currLineStart + 1 : currLineStart;

            TS_SPLITFLAGS_DEBUG_MSG(("splitFlags case 11 of 11: "));
            splitFlags(start + 1, start, TRUE);

            start->boundaryFlags |= TS_GRAPHEME_END;

            /* if there is a soft hyphen where the hyphen was inserted, clear the grapheme start
               flag on the corresponding NOP and the grapheme end flag of the character to the
               right so that it and the inserted hyphen will form a grapheme cluster */
            if (((start+1)->glyphID == TsGlyphID_NOP) &&
                (TS_CHAR_SOFT_HYPHEN == TsText_getChar(layout->source, (start+1)->sourceIndex)) &&
                (start < layout->displayList + layout->displayListAllocated - 2))
            {
                (start+1)->boundaryFlags &= ~(TS_GRAPHEME_START);
                (start+2)->boundaryFlags &= ~(TS_GRAPHEME_END);
            }
        }
    }

    if(TsLayoutOptions_get1(layout->options, TS_ENABLE_FORCED_MONOSPACE))
        setCaretXForMonospacedGraphemes(currLineStart, bdlp.currCharDispData);

    /* finalize values in the lineEntry, include advance, bounding, and alignment boxes */
    endLine(layout, &bdlp, currLineStart, bdlp.currCharDispData, compWidth, layout->bdl.flags.isBlankLine,
            layout->fullText.textInfoArray[lineCompParams->startIndex].sourceIndex);

    if(layout->mode != TS_LAYOUT_MODE_STRING_BASED)
    {
        if((lineCompParams->endIndex == (layout->fullText.textInfoArrayLen - 1)) &&
           ((layout->fullText.textInfoArray[lineCompParams->endIndex].boundaryFlags & TS_LINE_BOUNDARY_AND_NEW_LINE) != 0) &&
           (lineCompParams->okToInsertBlankLine))
        {
            createBlankLineAtEndOfLayout(layout, &bdlp);
        }
    }

    /* figure the new length of the display list */
    if (TS_SINGLE_LINE_TRUNCATION_MIDDLE != truncMode)
        layout->displayListLength = (TsInt32)(bdlp.currCharDispData - layout->displayList);
    TS_ASSERT(layout->displayListLength < layout->displayListAllocated);

    if(lineCompParams->endIndex == (layout->fullText.textInfoArrayLen - 1))
    {
        layout->maxSourceIndexUsed = TsText_length(layout->source) - 1;
    } else
    {
        layout->maxSourceIndexUsed = layout->fullText.textInfoArray[lineCompParams->endIndex + 1].sourceIndex - 1;
    }

    return TS_OK;
}


TsResult
TsLayout_verticallyAlignLineSegments(
    TsLayout *layout,
    TsInt32 startLineSegmentNumber,
    TsInt32 endLineSegmentNumber,
    TsInt32 *maxY2
)
{
    TsResult result;
    TsDisplayListLineEntry *lineEntry;
    TsInt32 lineSegmentNumber;
    TsInt32 maxAdvanceBoxY2;
    TsFixed maxBaseline;

    *maxY2 = 0;

    /* find max(baseline) and max(advanceBox.y2) */
    maxBaseline = 0;
    maxAdvanceBoxY2 = 0;
    for(lineSegmentNumber = startLineSegmentNumber; lineSegmentNumber <= endLineSegmentNumber; lineSegmentNumber++)
    {
        result = TsLayout_getLineEntry(layout, lineSegmentNumber, &lineEntry);
        TS_CHECK_RESULT(result);

        maxBaseline     = MAX(maxBaseline, lineEntry->baseline);
        maxAdvanceBoxY2 = MAX(maxAdvanceBoxY2, lineEntry->advanceBox.y2);
    }

    /* don't waste time if there's only one line segment on this line */
    if(endLineSegmentNumber > startLineSegmentNumber)
    {
        TsFixed xAdjust;
        TsFixed yAdjustFixed;
        TsInt32 yAdjustInt;
        TsDisplayListEntry *currLineStart;
        TsDisplayListEntry *currLineEnd;

        /* align the lines using max(baseline) and max(advanceBox.y2) */
        xAdjust = 0;
        for(lineSegmentNumber = startLineSegmentNumber; lineSegmentNumber <= endLineSegmentNumber; lineSegmentNumber++)
        {
            result = TsLayout_getLineEntry(layout, lineSegmentNumber, &lineEntry);
            TS_CHECK_RESULT(result);

            yAdjustFixed = (maxBaseline - lineEntry->baseline);
            yAdjustInt = TsFixed_round(yAdjustFixed);
            if((yAdjustInt != 0) || (maxAdvanceBoxY2 != lineEntry->advanceBox.y2))
            {
                currLineStart = layout->displayList + lineEntry->glyphIndex;
                currLineEnd   = currLineStart + lineEntry->lineLength; /* Note: currLineEnd is end index + 1 */

                applyXAdjustAndYAdjust(currLineStart, currLineEnd, xAdjust, yAdjustFixed);

                lineEntry->boundingBox.y1 += yAdjustInt;
                lineEntry->boundingBox.y2 += yAdjustInt;

                lineEntry->advanceBox.y2 = maxAdvanceBoxY2;
                lineEntry->baseline      = maxBaseline;

                lineEntry->top += yAdjustInt;
                lineEntry->bottom += yAdjustInt;

                /* note: lineEntry->alignmentBox.y1 & y2 are not used, so there is no need to align them */
            }
        }
    }
    *maxY2 = maxAdvanceBoxY2;
    return TS_OK;
}
