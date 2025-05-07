/*****************************************************************************
 *
 *  tslayll.c  - Layout object "layout line" method
 *
 *  Copyright (C) 2006, 2007, 2008, 2009, 2012, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tslayout.h"
#include "pvlayout.h"
#include "tsshaper.h"

/* #define TS_LL_DUMP_LINE_INFORMATION */

#define TS_TRUNC_CHAR_INSERT_NONE       0x00
#define TS_TRUNC_CHAR_INSERT_WIDTH      0x01
#define TS_TRUNC_CHAR_INSERT_NEWLINE    0x02
#define TS_TRUNC_CHAR_INSERT_MIDDLE     0x04
#define TS_TRUNC_CHAR_INSERT_BEGINNING  0x80


/* to get the list of chars in TS_LINE_END_CHAR(), use the command:
       egrep ";(BK|CR|LF|NL)" LineBreak.txt
*/
#define TS_LINE_END_CHAR(c) ((c == 0x000A) || (c == 0x000B) || (c == 0x000C) || (c == 0x000D) || (c == 0x0085) || (c == 0x2028) || (c == 0x2029))

#ifdef TS_LL_DUMP_LINE_INFORMATION
static void
dumpLineInformation(
    TsLayout *layout,
    TsInt32 index
)
{
    TsTextProcessInfo *tIAp;

    tIAp = &layout->fullText.textInfoArray[index];

    TS_PRINTF_DEBUG(("index: %4d, Source %4d, GlyphID: %6d, %s, xAdvance: %08lx, bbox.x1: %08lx, bbox.x2: %08lx, %c%c%c%c%c%c%c%c%c%c%c%c%c%c%c%c, lineLength: %08lx, nonWhiteLineLength: %08lx\n",
        index,
        tIAp->sourceIndex,
        tIAp->glyphID,
        ((tIAp->glyphID == TsGlyphID_NOP) ? "NOP" : "   "),
        tIAp->advance.x,
        tIAp->boundingBox.x1,
        tIAp->boundingBox.x2,
        ((tIAp->boundaryFlags & TS_RTL_GLYPH)                    != 0) ? '8' : '-',
        ((tIAp->boundaryFlags & TS_JUSTIFICATION_POINT)          != 0) ? '4' : '-',
        ((tIAp->boundaryFlags & TS_INLINE_IMAGE)                 != 0) ? '2' : '-',
        ((tIAp->boundaryFlags & TS_GPOS_OR_KERX_PROCESSED)       != 0) ? '1' : '-',
        ((tIAp->boundaryFlags & TS_TRAILING_WHITESPACE)          != 0) ? '8' : '-',
        ((tIAp->boundaryFlags & TS_SHAPING_BOUNDARY)             != 0) ? '4' : '-',
        ((tIAp->boundaryFlags & TS_PARAGRAPH_BOUNDARY)           != 0) ? '2' : '-',
        ((tIAp->boundaryFlags & TS_LINE_BOUNDARY_AND_NEW_LINE)   != 0) ? '1' : '-',
        ((tIAp->boundaryFlags & TS_LINE_BOUNDARY)                != 0) ? '8' : '-',
        ((tIAp->boundaryFlags & TS_REQUIRED_LINE_END)            != 0) ? '4' : '-',
        ((tIAp->boundaryFlags & TS_POTENTIAL_LINE_END)           != 0) ? '2' : '-',
        ((tIAp->boundaryFlags & TS_POTENTIAL_LINE_START)         != 0) ? '1' : '-',
        ((tIAp->boundaryFlags & TS_WORD_END)                     != 0) ? '8' : '-',
        ((tIAp->boundaryFlags & TS_WORD_START)                   != 0) ? '4' : '-',
        ((tIAp->boundaryFlags & TS_GRAPHEME_END)                 != 0) ? '2' : '-',
        ((tIAp->boundaryFlags & TS_GRAPHEME_START)               != 0) ? '1' : '-',
        layout->line.metrics.lineLength,
        layout->line.metrics.nonWhiteLineLength
    ));
}
#endif


static TsResult
addBlankLineAtEndOfLayout(
    TsLayout *layout,
    TsInt32 lineNumber,
    TsInt32 index,
    TsFixed compositionWidth
)
{
    TsDisplayListLineEntry *lineEntry;
    TsResult result;

    result = TsLayout_getLineEntry(layout, lineNumber + 1, &lineEntry);
    if(result == TS_OK)
    {
        lineEntry->lineFlags = 0; /* clear all flags for this line */
        lineEntry->justificationAdjustment = 0;
        lineEntry->startIndex = (index - 1);
        lineEntry->compositionWidth = compositionWidth;
        lineEntry->originalCompositionWidth = compositionWidth;

        layout->numLines = MAX(layout->numLines, (lineNumber + 2));
        layout->lineCompParams.okToInsertBlankLine = TRUE;
    }
    return result;
}

static void adjustExtentsForDiacritcis(TsTextProcessInfo *tIAp, TsFixed *x1, TsFixed *x2)
{
    TsTextProcessInfo *tempTPI;
    TsInt32 addToX1, addToX2;

    addToX1 = 0;
    addToX2 = 0;
    tempTPI = tIAp;

    do
    {
        tempTPI++;
        if (tempTPI->advance.x == 0)
        {
            if((tempTPI->boundingBox.x1 < tIAp->boundingBox.x1) && (tIAp->boundingBox.x1 - tempTPI->boundingBox.x1 > addToX1))
                addToX1 = (tIAp->boundingBox.x1 - tempTPI->boundingBox.x1);
            if((tempTPI->boundingBox.x2 > tIAp->boundingBox.x2) && (tempTPI->boundingBox.x2 - tIAp->boundingBox.x2 > addToX2))
                addToX2 = (tempTPI->boundingBox.x2 - tIAp->boundingBox.x2);
        }
    } while ((tempTPI->boundaryFlags & TS_GRAPHEME_END) == 0);

    *x1 -= TsFixed_init(addToX1);
    *x2 += TsFixed_init(addToX2);

}

static void
updateLineLength(
    TsLayout *layout,
    TsTextProcessInfo *tIAp,
    TsBool limitBoundingBoxToCompWidth
)
{
    TsFixed *currLineLength;

    currLineLength = &layout->line.metrics.lineLength.value;

    if(limitBoundingBoxToCompWidth)
    {
        TsFixed x1Extent, x2Extent;

        layout->line.lengthInfo.bidiLevel = 0;

#ifndef TS_NO_BIDIRECTIONAL
        if(TsLayoutOptions_get1(layout->options, TS_DISABLE_BIDI) == FALSE)
            layout->line.lengthInfo.bidiLevel = TsLayout_getParaBaseLevelByIndex(layout, layout->lineCompParams.startIndex);
#endif

        x1Extent = 0;
        x2Extent = 0;

        if(((layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS) ||
             (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)) &&
            ((tIAp->boundingBox.x1 != 0) || (tIAp->boundingBox.x2 != 0)) &&
            (tIAp->posDelta.indexType != TS_POSADJ_COMBINING) && /* need to check for TS_POSADJ_COMBINING in case of diacritics with [incorrect] advance widths */ 
            (tIAp->advance.x != 0)) /* need to check advance so final diacritics don't get included */
        {
            /* normal glyphs with ink */
            if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
            {
                x1Extent = 0 - TsFixed_init(tIAp->boundingBox.x1);
                x2Extent = TsFixed_init(tIAp->boundingBox.x2) - tIAp->advance.x;
            }
            else
            {
                x1Extent = 0 - TsFixed_init(tIAp->boundingBox.x2);
                x2Extent = TsFixed_init(tIAp->boundingBox.x1) - tIAp->advance.x;
            }
        }
        else if(((layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS) ||
                  (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_NEG)) &&
                 ((tIAp->boundingBox.y1 != 0) || (tIAp->boundingBox.y2 != 0)) &&
                 (tIAp->posDelta.indexType != TS_POSADJ_COMBINING) && /* need to check for TS_POSADJ_COMBINING in case of diacritics with [incorrect] advance widths */ 
                 (tIAp->advance.y != 0)) /* need to check advance so final diacritics don't get included */
        {
            /* normal glyphs with ink */
            if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
            {
                x1Extent = 0 - TsFixed_init(tIAp->boundingBox.y1);
                x2Extent = TsFixed_init(tIAp->boundingBox.y2) - tIAp->advance.y;
            }
            else
            {
                x1Extent = 0 - TsFixed_init(tIAp->boundingBox.y2);
                x2Extent = TsFixed_init(tIAp->boundingBox.y1) - tIAp->advance.y;
            }
        }
        else
        {
            if(((layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS) ||
                (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)) &&
               ((tIAp->advance.x == 0) || (tIAp->posDelta.indexType == TS_POSADJ_COMBINING)) &&
               ((tIAp->posDelta.u.place.xAdvance == 0) || (tIAp->posDelta.indexType == TS_POSADJ_LIGACARET)))
                return;

            if(((layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS) ||
                (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_NEG)) &&
               ((tIAp->advance.y == 0) || (tIAp->posDelta.indexType == TS_POSADJ_COMBINING)) &&
               ((tIAp->posDelta.u.place.yAdvance == 0) || (tIAp->posDelta.indexType == TS_POSADJ_LIGACARET)))
                return;
        }

        if(TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_BIDI))
        {
            if(TS_IS_EVEN(tIAp->bidiLevel)) /* even = LTR */
                layout->line.lengthInfo.noLTRYet = FALSE;
            else
                layout->line.lengthInfo.noRTLYet = FALSE;
        }

        if(*currLineLength == 0) /* do this for the first length-affecting character */
        {
            /* see if the first thing is not a complete grapheme cluster. If not see if
               any other glyphs (diacritics) in the grapheme cluster will extend the bounding box of the cluster */
            if(((tIAp->boundaryFlags & TS_GRAPHEME_END) == 0) && ((tIAp->boundaryFlags & TS_GRAPHEME_START) != 0) &&
                TS_IS_ODD(tIAp->bidiLevel))
            {
                adjustExtentsForDiacritcis(tIAp, &x1Extent, &x2Extent);
            }

            layout->line.lengthInfo.leftMostX1Extent = x1Extent;
            layout->line.lengthInfo.rightMostX2Extent = x2Extent;
        }
        else
        {
            if((tIAp->boundaryFlags & TS_GRAPHEME_START) != 0)
                layout->line.lengthInfo.prevCharAdvance += layout->line.metrics.charSpacing.value;
            if((tIAp->boundaryFlags & TS_POTENTIAL_LINE_START) != 0)
                layout->line.lengthInfo.prevCharAdvance += layout->line.metrics.wordSpacing.value;

            if(TS_GET_FLAG(layout->properties, TS_LAYOUT_NEEDS_BIDI))
            {
                if(TS_IS_EVEN(layout->line.lengthInfo.bidiLevel)) /* LTR paragraph */
                {
                    if(TS_IS_EVEN(tIAp->bidiLevel))
                    {
                        /* we're on an LTR char */
                        layout->line.lengthInfo.rightMostX2Extent = x2Extent;
                    } else
                    {
                        /* we're on an RTL char */
                        if(layout->line.lengthInfo.noLTRYet)
                        {
                            /* we've only seen RTL so far */
                            layout->line.lengthInfo.leftMostX1Extent = x1Extent;
                        }
                        else if (TS_IS_EVEN((tIAp-1)->bidiLevel))
                        {
                            /* prev char was LTR */
                            layout->line.lengthInfo.rightMostX2Extent = x2Extent;
                        }
                    }
                }
                else /* RTL paragraph */
                {
                    if(TS_IS_ODD(tIAp->bidiLevel))
                    {
                        /* we're on an RTL char */
                        layout->line.lengthInfo.leftMostX1Extent = x1Extent;
                    }
                    else
                    {
                        /* we're on an LTR char */
                        if(layout->line.lengthInfo.noRTLYet)
                        {
                            /* we've only seen LTR so far */
                            layout->line.lengthInfo.rightMostX2Extent = x2Extent;
                        }
                        else if (TS_IS_ODD((tIAp-1)->bidiLevel))
                        {
                            /* prev char was RTL */
                            layout->line.lengthInfo.leftMostX1Extent = x1Extent;
                        }
                    }
                }
            }
            else
            {
                /* simple non-bidi case, just keep updating rightMostX2Extent */
                layout->line.lengthInfo.rightMostX2Extent = x2Extent;
            }
        }

        if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
        {
            *currLineLength = layout->line.lengthInfo.prevCharAdvance + tIAp->advance.x + TsFixed_init(tIAp->posDelta.u.place.xAdvance) +
                              layout->line.lengthInfo.leftMostX1Extent +
                              layout->line.lengthInfo.rightMostX2Extent;

            layout->line.lengthInfo.prevCharAdvance += tIAp->advance.x + TsFixed_init(tIAp->posDelta.u.place.xAdvance);
        }
        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
        {
            *currLineLength = layout->line.lengthInfo.prevCharAdvance - tIAp->advance.x - TsFixed_init(tIAp->posDelta.u.place.xAdvance) -
                              layout->line.lengthInfo.leftMostX1Extent - layout->line.lengthInfo.rightMostX2Extent;

            layout->line.lengthInfo.prevCharAdvance -= (tIAp->advance.x + TsFixed_init(tIAp->posDelta.u.place.xAdvance));
        }
        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
        {
            *currLineLength = layout->line.lengthInfo.prevCharAdvance + tIAp->advance.y + TsFixed_init(tIAp->posDelta.u.place.yAdvance) +
                              layout->line.lengthInfo.leftMostX1Extent + layout->line.lengthInfo.rightMostX2Extent;

            layout->line.lengthInfo.prevCharAdvance += tIAp->advance.y + TsFixed_init(tIAp->posDelta.u.place.yAdvance);
        }
        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_NEG)
        {
            *currLineLength = layout->line.lengthInfo.prevCharAdvance - tIAp->advance.y - TsFixed_init(tIAp->posDelta.u.place.yAdvance) -
                              layout->line.lengthInfo.leftMostX1Extent -
                              layout->line.lengthInfo.rightMostX2Extent;

            layout->line.lengthInfo.prevCharAdvance -= (tIAp->advance.y + TsFixed_init(tIAp->posDelta.u.place.yAdvance));
        }
    } else /* else not in limitBoundingBoxToCompWidth mode */
    {
        if(*currLineLength != 0) /* don't until after the first length-affecting character */
        {
            if((tIAp->boundaryFlags & TS_GRAPHEME_START) != 0)
                *currLineLength += layout->line.metrics.charSpacing.value;
            if((tIAp->boundaryFlags & TS_POTENTIAL_LINE_START) != 0)
                *currLineLength += layout->line.metrics.wordSpacing.value;
        }

        if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
        {
            if(tIAp->posDelta.indexType != TS_POSADJ_COMBINING)
            {
                *currLineLength += tIAp->advance.x;
            }
            if(tIAp->posDelta.indexType != TS_POSADJ_LIGACARET)
            {
                *currLineLength += TsFixed_init(tIAp->posDelta.u.place.xAdvance);
            }
        }
        else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
        {
            /* use negative of the x values */
            if(tIAp->posDelta.indexType != TS_POSADJ_COMBINING)
            {
                *currLineLength -= tIAp->advance.x;
            }
            if(tIAp->posDelta.indexType != TS_POSADJ_LIGACARET)
            {
                *currLineLength -= TsFixed_init(tIAp->posDelta.u.place.xAdvance);
            }
        }
        else if (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
        {
            if(tIAp->posDelta.indexType != TS_POSADJ_COMBINING)
            {
                *currLineLength += tIAp->advance.y;
            }
            if(tIAp->posDelta.indexType != TS_POSADJ_LIGACARET)
            {
                *currLineLength += TsFixed_init(tIAp->posDelta.u.place.yAdvance);
            }
        }
        else if (layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_NEG)
        {
            if(tIAp->posDelta.indexType != TS_POSADJ_COMBINING)
            {
                *currLineLength -= tIAp->advance.y;
            }
            if(tIAp->posDelta.indexType != TS_POSADJ_LIGACARET)
            {
                *currLineLength -= TsFixed_init(tIAp->posDelta.u.place.yAdvance);
            }
        }
    }
    /* TS_PRINTF_DEBUG(("layout->numLines: %d, layout->line.lengthInfo.leftMostX1Extent: %08lx, layout->line.lengthInfo.rightMostX2Extent: %08lx\n", layout->numLines, layout->line.lengthInfo.leftMostX1Extent, layout->line.lengthInfo.rightMostX2Extent)); */
}

static TsResult
updateAscenderDescender(
    TS_CONST TsTextProcessInfo *tIAp,
    TS_CONST TsLineBreakParameters *lineBreakParameters,
    TsLineMetrics *lineMetrics
)
{
    /* This function is used in line based layout only. It will return an
       error if the ascender/descender exceeds the limits set by the client.
       Note that the behavior of this function depends on the value of
       the layout option TS_EXACT_BOUNDING_BOX_REQUIRED  */

    TsFixed currDescender;
    TsFixed currAscender;
    TsFixed offset;

    offset = lineMetrics->ascender + lineMetrics->baselineOffset + lineMetrics->linePadding.before.value;

    if(lineBreakParameters->isFirstLineOfParagraph)
        offset += lineMetrics->paraSpaceBefore;

    currDescender = TsFixed_round(TsFixed_init(tIAp->boundingBox.y2) + offset);
    lineMetrics->maxDescender = MAX(currDescender, lineMetrics->maxDescender);

    currAscender = TsFixed_round(TsFixed_init(tIAp->boundingBox.y1) + offset);
    lineMetrics->minAscender = MIN(currAscender, lineMetrics->minAscender);

    if(lineMetrics->maxDescender > lineMetrics->descenderLimit)
    {
        return TS_ERR_LINE_EXCEEDED_DESCENDER_LIMIT;
    }
    if(lineMetrics->minAscender < lineMetrics->ascenderLimit)
    {
        return TS_ERR_LINE_EXCEEDED_ASCENDER_LIMIT;
    }
    return TS_OK;
}

static void
getlineBreakParameters(
    TsLayout *layout,
    TS_CONST TsDisplayListLineEntry *lineEntry
)
{
    TsInt32 sourceIndex;
    TsLineBreakParameters *lineBreakParameters;
    TsLineCompParams *lineCompParams;

    lineCompParams = &layout->lineCompParams;
    lineBreakParameters = &layout->line.breakParams;

    sourceIndex = layout->fullText.textInfoArray[lineCompParams->startIndex].sourceIndex;

    lineBreakParameters->limitBoundingBoxToCompWidth = (TsBool)TsLayoutOptions_get1(layout->options, TS_LIMIT_BOUNDING_BOX_TO_COMP_WIDTH);

    lineBreakParameters->isJustified = TsText_getJustification(layout->source, sourceIndex, NULL, NULL);

    lineBreakParameters->hyphenCharacter = TsLayoutOptions_getHyphenChar(layout->options);
    if(lineBreakParameters->hyphenCharacter != 0)
        lineBreakParameters->hyphenate = TRUE;
    else
        lineBreakParameters->hyphenate = FALSE;

    lineBreakParameters->isFirstLineOfParagraph = (lineCompParams->startIndex > 0) ? (TsBool)((layout->fullText.textInfoArray[lineCompParams->startIndex-1].boundaryFlags & TS_PARAGRAPH_BOUNDARY) == TS_PARAGRAPH_BOUNDARY) : TRUE;

    lineBreakParameters->compositionWidth = TsFixed_init(lineEntry->compositionWidth) - (lineBreakParameters->isFirstLineOfParagraph ? TsText_getIndent(layout->source, sourceIndex, NULL, NULL) : 0);
    lineBreakParameters->compositionWidth = MAX(lineBreakParameters->compositionWidth, 0); /* prevent negative values since this gets cast to an unsigned int later! */

    lineBreakParameters->lineBreakModel = TsLayoutOptions_getLineBreakModel(layout->options);

    lineBreakParameters->truncationCharacter = 0;
    lineBreakParameters->truncCharInsertionOptions = TS_TRUNC_CHAR_INSERT_NONE;

    lineBreakParameters->truncateOnTab = TsLayoutOptions_get1(layout->options, TS_TRUNCATE_ON_TAB);

    if(lineCompParams->isLastLine)
    {
        lineBreakParameters->truncationCharacter = TsLayoutOptions_getTruncationChar(layout->options);
        if(lineBreakParameters->truncationCharacter != 0)
        {
            if(layout->subMode == TS_LAYOUT_SUBMODE_SINGLE_LINE_TRUNCATION)
            {
                TsSingleLineTruncation sltMode;

                sltMode = TsLayoutOptions_getSingleLineTruncation(layout->options);

                if (sltMode == TS_SINGLE_LINE_TRUNCATION_BEGINNING)
                    lineBreakParameters->truncCharInsertionOptions = TS_TRUNC_CHAR_INSERT_BEGINNING;
                else if (sltMode == TS_SINGLE_LINE_TRUNCATION_MIDDLE)
                    lineBreakParameters->truncCharInsertionOptions = TS_TRUNC_CHAR_INSERT_MIDDLE;
                else if (sltMode == TS_SINGLE_LINE_TRUNCATION_END)
                    lineBreakParameters->truncCharInsertionOptions = TS_TRUNC_CHAR_INSERT_WIDTH;
            }
            else if(TsLayoutOptions_get2(layout->options, TS_ELLIPSIZE_IN_MIDDLE))
            {
                lineBreakParameters->truncCharInsertionOptions = TS_TRUNC_CHAR_INSERT_MIDDLE;
                lineBreakParameters->truncateOnTab = FALSE;
            }
            else
            {
                if(TsLayoutOptions_get1(layout->options, TS_INSERT_TRUNCATION_CHAR_IF_CONTAINER_OVERFLOW))
                    lineBreakParameters->truncCharInsertionOptions |= TS_TRUNC_CHAR_INSERT_WIDTH;
                if(TsLayoutOptions_get1(layout->options, TS_INSERT_TRUNCATION_CHAR_IF_LINE_FEED))
                    lineBreakParameters->truncCharInsertionOptions |= TS_TRUNC_CHAR_INSERT_NEWLINE;
            }
        }
    }


    if ((lineBreakParameters->truncCharInsertionOptions != TS_TRUNC_CHAR_INSERT_NONE) || lineBreakParameters->truncateOnTab)
        lineBreakParameters->needToUpdateTruncationGlyph = TRUE;
    else
        lineBreakParameters->needToUpdateTruncationGlyph = FALSE;
    lineBreakParameters->needToUpdateHyphenGlyph = FALSE;
}

void
TsLayout_updateCharSpacing(
    TS_CONST TsText *source,
    TsInt32 sourceIndex,
    TsFixedWithRange *charSpacing
)
{
    if(TS_NOT_IN_RANGE(sourceIndex, charSpacing->startIndex, charSpacing->endIndex))
    {
        charSpacing->value = TsText_getCharSpacing(source, sourceIndex, &charSpacing->startIndex, &charSpacing->endIndex);
    }
}

void
TsLayout_updateWordSpacing(
    TS_CONST TsText *source,
    TsInt32 sourceIndex,
    TsFixedWithRange *wordSpacing
)
{
    if(TS_NOT_IN_RANGE(sourceIndex, wordSpacing->startIndex, wordSpacing->endIndex))
    {
        wordSpacing->value = TsText_getWordSpacing(source, sourceIndex, &wordSpacing->startIndex, &wordSpacing->endIndex);
    }
}

static TsUInt8
getNumberofTabStops(TS_CONST TsLayoutOptions *options)
{
    TsUInt8 count, alignment;
    TsUInt16 leader;
    TsResult result;
    TsFixed pos;

    count = 0;

    do
    {
        result = TsLayoutOptions_getTabStop(options, count, &pos, &alignment, &leader);
        if(TS_OK == result)
            count++;
    }
    while(result == TS_OK);

    return count;
}

static void
processTabs(
    TS_CONST TsLayout *layout,
    TsTextProcessInfo *tIAp,
    TsFixed currLineLength,
    TsUInt8 tabStopCount,
    TsFixed lineWidth,
    TsInt32 startIndex,
    TsBool isInFirstLineofPara
)
{
    if(tIAp->character != TS_CHAR_TAB)
        return;

    if(tIAp->sourceIndex == layout->fullText.textInfoArrayLen-1)
        tabStopCount = 0;

    if(tabStopCount > 0)
    {
        TsBool canFit, atEOT;
        TsUInt8 alignment, i, bidiLevel;
        TsUInt16 leader;
        TsResult result;
        TsFixed position, indent, spaceUntilNextTabChar, lineWidthSoFar;
        TsTextProcessInfo *tIAp2;

        bidiLevel = 0;
        indent = 0;

        if(isInFirstLineofPara)
            indent += TsText_getIndent(layout->source, tIAp->sourceIndex, NULL, NULL);

#ifndef TS_NO_BIDIRECTIONAL
        if (TsLayoutOptions_get1(layout->options, TS_DISABLE_BIDI) == FALSE)
            bidiLevel = TsLayout_getParaBaseLevelByIndex(layout, startIndex);

        if(TS_IS_ODD(bidiLevel))
            indent += TsText_getRightIndent(layout->source, tIAp->sourceIndex, NULL, NULL);
        else
            indent += TsText_getLeftIndent(layout->source, tIAp->sourceIndex, NULL, NULL);
#else
        TS_UNUSED_PARAMETER(startIndex);
        indent += TsText_getLeftIndent(layout->source, tIAp->sourceIndex, NULL, NULL);
#endif

        spaceUntilNextTabChar = 0;
        lineWidthSoFar = currLineLength + indent;
        tIAp2 = tIAp+1;
        canFit = FALSE;
        atEOT = FALSE;

        /*
         * Go through the tab stops, if the current position is less than
         * the tab stop position, set the xadvance appropriately for that tab stop.
         * If there are no tab stops to the 'right' of the current position
         * (or no tab stops at all) apply, the default tab stop if there is one, otherwise apply TS_DEFAULT_TAB_WIDTH pixels.
         */
        for (i = 0; i < tabStopCount; i++)
        {
            result = TsLayoutOptions_getTabStop(layout->options, i, &position, &alignment, &leader);
            if(TS_OK != result)
                return;

            if(position > (indent+currLineLength))
            {
                if(alignment == TS_TABSTOP_ALIGNMENT_CENTER)
                {
                    /* find the next tab char on current line */
                    while((lineWidthSoFar < lineWidth) &&
                          (spaceUntilNextTabChar / 2 < (position - currLineLength)) &&
                          (atEOT == FALSE))
                    {
                        if((tIAp2->character == TS_CHAR_TAB) || (tIAp2->character == TS_CHAR_LF))
                        {
                            canFit = TRUE;
                            break;
                        }

                        spaceUntilNextTabChar += tIAp2->advance.x;
                        lineWidthSoFar += tIAp2->advance.x;

                        if(tIAp2->sourceIndex == layout->fullText.textInfoArrayLen-1)
                            atEOT = TRUE;
                        else
                            tIAp2++;
                    }

                    if((canFit) || (tIAp2->sourceIndex == layout->fullText.textInfoArrayLen-1))
                    {
                        /* found a subsequent tab on this line */
                        tIAp->advance.x = (position - spaceUntilNextTabChar/2) - currLineLength - indent;
                    }
                    else
                    {
                        /* the text can't fit, so adjust the xAdvance to be a samll amount */
                        if (tIAp->advance.x > TsFixed_init(3))
                            tIAp->advance.x = TsFixed_init(3);
                    }
                    return;
                }
                else if(((alignment == TS_TABSTOP_ALIGNMENT_LEFT ) && TS_IS_ODD(bidiLevel)) ||
                        ((alignment == TS_TABSTOP_ALIGNMENT_RIGHT) && TS_IS_EVEN(bidiLevel))  )
                {
                    do
                    {
                        if((tIAp2->character == TS_CHAR_TAB) || (tIAp2->character == TS_CHAR_LF))
                        {
                            canFit = TRUE;
                            break;
                        }
                        spaceUntilNextTabChar += tIAp2->advance.x;
                        lineWidthSoFar += tIAp2->advance.x;

                        if(tIAp2->sourceIndex == layout->fullText.textInfoArrayLen-1)
                            atEOT = TRUE;
                        else
                            tIAp2++;
                    }
                    while ((lineWidthSoFar < position) && (atEOT == FALSE));

                    if((canFit) || (tIAp2->sourceIndex == layout->fullText.textInfoArrayLen-1))
                    {
                        /*
                         * There is more space between the current position and the
                         * next tab character (or EOL) than there is text, so we can left justify the
                         * text against the tabstop
                         */
                        tIAp->advance.x = (position - spaceUntilNextTabChar) - (currLineLength + indent);
                        if(tIAp->advance.x < 0) tIAp->advance.x = 0;
                    }
                    else
                    {
                        /* the text can't fit, so adjust the xAdvance to be a samll amount */
                        if(tIAp->advance.x > TsFixed_init(3))
                            tIAp->advance.x = TsFixed_init(3);
                    }
                    return;
                }
                else
                {
                    if(position - currLineLength > 0)
                    {
                        tIAp->advance.x = position - (currLineLength + indent);
                        return;
                    }
                    break;
                }
            }
        }
    }

    {
    /* Either there are no tabstops, or we are currently to the 'right' of all of them */
    TsFixed tabWidth, tabStop;
    TsFixed defTabStopPos;

    defTabStopPos = TsLayoutOptions_getTabStopPositionDefault(layout->options);

    if(defTabStopPos != 0)
        tabWidth = defTabStopPos;
    else
        tabWidth = TS_DEFAULT_TAB_WIDTH;

    tabStop = ((currLineLength / tabWidth) + 1) * tabWidth;
    tIAp->advance.x = tabStop - currLineLength;
    }
}

static void processTabsStringBased(
    TS_CONST TsLayout *layout,
    TsTextProcessInfo *tIAp,
    TsFixed *currLineLength
)
{
    TsFixed tabWidth, tabStop;
    TsFixed defTabStopPos;

    /* function should be called only when current character is a tab */
    /*if (tIAp->character != TS_CHAR_TAB)
        return;*/

    defTabStopPos = TsLayoutOptions_getTabStopPositionDefault(layout->options);
    if(defTabStopPos != 0)
        tabWidth = defTabStopPos;
    else
        tabWidth = TS_DEFAULT_TAB_WIDTH;

    tabStop = ((*currLineLength / tabWidth) + 1) * tabWidth;

    if (!TS_GET_FLAG(layout->properties, TS_LAYOUT_IS_ROTATED))
    {
        tIAp->advance.x = tabStop - *currLineLength;
        *currLineLength += tIAp->advance.x;
    }
    else
    {
        TsFontStyle *fontStyle;

        fontStyle = TsText_getInternalFontStyle(layout->source, 0, NULL, NULL);
        if(fontStyle != NULL)
        {
            TsAngle angle;
            TsFixed c, s;
            TsFixed realCurrentLength, projectedTabStop, distanceToTabStop;

            angle = TsFontStyle_getFixedMetric(fontStyle, TS_FONT_ORIENTATION);
            c = TsAngle_cos(angle);
            s = TsAngle_sin(angle);

            realCurrentLength = 0;
            if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
                realCurrentLength = TsFixed_div(*currLineLength, c);
            else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
                realCurrentLength = -TsFixed_div(*currLineLength, c);
            else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
                realCurrentLength = -TsFixed_div(*currLineLength, s);
            else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_NEG)
                realCurrentLength = TsFixed_div(*currLineLength, s);

            tabStop = ((realCurrentLength / tabWidth) + 1) * tabWidth;
            distanceToTabStop = tabStop - realCurrentLength;
            projectedTabStop = 0;

            if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
            {
                projectedTabStop = TsFixed_mul(tabStop, c);
                tIAp->advance.x = projectedTabStop - *currLineLength;
                tIAp->advance.y = -TsFixed_mul(distanceToTabStop, s);
            }
            else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
            {
                projectedTabStop = -TsFixed_mul(tabStop, c);
                tIAp->advance.x = -projectedTabStop + *currLineLength;
                tIAp->advance.y = -TsFixed_mul(distanceToTabStop, s);
            }
            else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
            {
                projectedTabStop = -TsFixed_mul(tabStop, s);
                tIAp->advance.y = projectedTabStop - *currLineLength;
                tIAp->advance.x = TsFixed_mul(distanceToTabStop, c);
            }
            else if(layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_Y_NEG)
            {
                projectedTabStop = TsFixed_mul(tabStop, s);
                tIAp->advance.y = -projectedTabStop + *currLineLength;
                tIAp->advance.x = TsFixed_mul(distanceToTabStop, c);
            }

            *currLineLength = projectedTabStop;

            TsFontStyle_releaseHandle(fontStyle);
        }
        else
        {
            TS_PRINTF_DEBUG(("Failed to get fontStyle in processTabsStringBased.\n"));
            tIAp->advance.x = tabStop - *currLineLength;
            *currLineLength += tIAp->advance.x;
        }
    }
}

static void
updateNonWhiteLineLength(
    TsLayout * layout,
    TsUInt32 character,
    TsInt32 index
)
{
    if(   ((layout->line.breakParams.lineBreakModel & TS_LINE_BREAK_BIT_WRAP_WHITESPACE) != 0)
       || (character == TsUnicode_NOP)
       || (!TsUnicode_isWhitespace(character)))
    {
        layout->line.metrics.nonWhiteLineLength = layout->line.metrics.lineLength.value;
        layout->line.metrics.indexOfLastNonWhiteChar = index;
        if(layout->line.breakParams.limitBoundingBoxToCompWidth)
            layout->line.metrics.advanceOfLastNonWhiteChar = layout->line.lengthInfo.prevCharAdvance;
    }
}

static void
updateNonWhiteLineLengthFromBeginning(
    TsLayout * layout,
    TsUInt32 character,
    TsInt32 index
)
{
    if(   ((layout->line.breakParams.lineBreakModel & TS_LINE_BREAK_BIT_WRAP_WHITESPACE) != 0)
       || (character == TsUnicode_NOP)
           || (!TsUnicode_isWhitespace(character)))
    {
        layout->line.metrics.nonWhiteLineLength = layout->line.metrics.lineLength.value ;
        layout->line.metrics.indexOfLastNonWhiteChar = index;
        if(layout->line.breakParams.limitBoundingBoxToCompWidth)
            layout->line.metrics.advanceOfLastNonWhiteChar = layout->line.lengthInfo.prevCharAdvance;
    } else
    {
        if (layout->line.metrics.nonWhiteLineLength == 0)
        {
            layout->line.metrics.trailingWhiteSpaceLength = layout->line.metrics.lineLength.value;
        }
    }
}

static TsBool
isEndOfLine(
    TsLayout *layout,
    TsLineCompParams *lineCompParams,
    TsInt32 index,
    TS_CONST TsTextProcessInfo *tIAp
)
{
    TsBool isEnd;
    TsBool isLegalBreak;
    TsBool isGraphemeBreak;
    TsBool isGlyphBreak;
    TsBool isHyphenNeeded;
    TsBool isSoftHyphenBreak;
    TsBool isEllipsisNeeded;
    TsFixed effectiveLineLength;

    TsLineBreakPoint *lineBreakPoint;
    TsLineBreakParameters *lineBreakParameters;

    lineBreakPoint = &layout->line.breakPoint;
    lineBreakParameters = &layout->line.breakParams;


    /* NOTE: TsUInt32 typecast was added to effectiveLineLength and compositionWidth
             to allow line breaking to work even if compositionWidth is
             maxed out at 0x7FFFFFFF. */

    isLegalBreak = FALSE;
    isGraphemeBreak = FALSE;
    isGlyphBreak = FALSE;
    isHyphenNeeded = FALSE;
    isSoftHyphenBreak = FALSE;
    isEllipsisNeeded = FALSE;

    if(tIAp->character == TS_CHAR_SOFT_HYPHEN)
    {
        if (lineBreakParameters->hyphenate)
        {
            /* only flag as soft-hyphen break if looking for legal
               line-breaks, otherwise treat as if it were a grapheme or
               glyph break, in terms of priorities */
            if ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_USE_LEGAL_LINE_BREAK_IF_ABLE) != 0)
                isSoftHyphenBreak = TRUE;
            else if ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GRAPHEME) != 0)
                isGraphemeBreak = TRUE;
            else if ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GLYPH) != 0)
                isGlyphBreak = TRUE;
        }
    }
    else if( ((tIAp->boundaryFlags & TS_GRAPHEME_END) != 0)
        &&((lineBreakParameters->lineBreakModel & TS_TRUNCATE_ON_GRAPHEME) != 0) 
        && (lineBreakParameters->truncCharInsertionOptions != TS_TRUNC_CHAR_INSERT_NONE)
        && ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_USE_LEGAL_LINE_BREAK_IF_ABLE) != 0))
    {
        isGraphemeBreak = TRUE;
    }
    else if(((tIAp->boundaryFlags & TS_POTENTIAL_LINE_END) != 0)
        && ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_USE_LEGAL_LINE_BREAK_IF_ABLE) != 0))
    {
        isLegalBreak = TRUE;
    }
    else if(((tIAp->boundaryFlags & TS_GRAPHEME_END) != 0)
            && ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GRAPHEME) != 0)
            && (!(lineBreakPoint->isLegalBreak || lineBreakPoint->isSoftHyphenBreak)))
    {
        isGraphemeBreak = TRUE;
    }
    else if(((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GLYPH) != 0)
             && (!(lineBreakPoint->isLegalBreak || lineBreakPoint->isSoftHyphenBreak || lineBreakPoint->isGraphemeBreak)))
    {
        isGlyphBreak = TRUE;
    }

    if((layout->line.breakParams.limitBoundingBoxToCompWidth) &&
       ((lineBreakParameters->hyphenate) || (lineBreakParameters->truncCharInsertionOptions != TS_TRUNC_CHAR_INSERT_NONE)))
    {
        /* if we're in limit bounding box to comp width and we're hyphenating and/or truncating,
           then we need to include the advance of the prev char */
        effectiveLineLength = layout->line.metrics.advanceOfLastNonWhiteChar;
        if(TS_IS_EVEN(layout->line.lengthInfo.bidiLevel))
            effectiveLineLength += layout->line.lengthInfo.leftMostX1Extent; /* LTR, so add X1 extent */
        else
            effectiveLineLength += layout->line.lengthInfo.rightMostX2Extent; /* RTL, so add X2 extent */
    }
    else
    {
        effectiveLineLength = layout->line.metrics.nonWhiteLineLength;
    }

    if((isGlyphBreak || isGraphemeBreak || isSoftHyphenBreak) && lineBreakParameters->hyphenate)
    {
        /* if it's not a word end, and not whitespace, then hyphen is needed */
        if(   ((tIAp->boundaryFlags & TS_WORD_END) == 0)
           && (!TsUnicode_isWhitespace(tIAp->character)))
        {
            isHyphenNeeded = TRUE;

            /* add in the hyphen width */
            if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
                effectiveLineLength += layout->line.metrics.hyphen.advance.x;
            else if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
                effectiveLineLength -= layout->line.metrics.hyphen.advance.x;
            else if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
                effectiveLineLength += layout->line.metrics.hyphen.advance.y;
            else
                effectiveLineLength -= layout->line.metrics.hyphen.advance.y;
        }
    }

    if(lineBreakParameters->truncCharInsertionOptions != TS_TRUNC_CHAR_INSERT_NONE)
    {
        TsFixed ellipsisSize;

        if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
            ellipsisSize = layout->line.metrics.ellipsis.advance.x;
        else if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
            ellipsisSize = -layout->line.metrics.ellipsis.advance.x;
        else if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
            ellipsisSize = layout->line.metrics.ellipsis.advance.y;
        else
            ellipsisSize = -layout->line.metrics.ellipsis.advance.y;

        if((lineBreakParameters->truncCharInsertionOptions & TS_TRUNC_CHAR_INSERT_NEWLINE) == TS_TRUNC_CHAR_INSERT_NEWLINE)
        {
            if((TsUInt32)(effectiveLineLength + ellipsisSize) <= (TsUInt32)(lineBreakParameters->compositionWidth))
                lineBreakPoint->lastIndexTruncCharWouldFitAfter = index;
        }

        if((lineBreakParameters->truncCharInsertionOptions & TS_TRUNC_CHAR_INSERT_WIDTH) == TS_TRUNC_CHAR_INSERT_WIDTH)
        {
            if((TsUInt32)(effectiveLineLength + ellipsisSize) <= (TsUInt32)(lineBreakParameters->compositionWidth))
            {
                effectiveLineLength += ellipsisSize;
                isEllipsisNeeded = TRUE;
            }
            else
            {
                /* if can't fit ellipsis, then only let legal, final break through */
                isGraphemeBreak = FALSE;
                isGlyphBreak = FALSE;
                isSoftHyphenBreak = FALSE;
                isLegalBreak = FALSE;
            }
        }
    }

    /* in limit bounding box to comp width, and we don't need the hyphen or ellipse,
       then reset the effective line length */
    if(layout->line.breakParams.limitBoundingBoxToCompWidth && !isEllipsisNeeded && !isHyphenNeeded)
    {
        effectiveLineLength = layout->line.metrics.nonWhiteLineLength;
    }

    /* TS_PRINTF_DEBUG(("effectiveLineLength: %08lx, compositionWidth: %08lx\n", effectiveLineLength, lineBreakParameters->compositionWidth)); */
    /* TS_PRINTF_DEBUG(("effectiveLineLength: %4d, compositionWidth: %4d\n", (effectiveLineLength >> 16), (lineBreakParameters->compositionWidth >> 16))); */
    if(((layout->line.metrics.lineLength.value != 0) && ((TsUInt32)effectiveLineLength <= (TsUInt32)(lineBreakParameters->compositionWidth))) ||
        ((tIAp->boundaryFlags & TS_REQUIRED_LINE_END) != 0))
    {
        if(isGraphemeBreak || isLegalBreak || isSoftHyphenBreak || isGlyphBreak)
        {
            /* ...save this index as the best place to break the line that we've seen so far. */
            lineBreakPoint->index = index;
            if(lineBreakParameters->truncCharInsertionOptions != TS_TRUNC_CHAR_INSERT_NEWLINE)
                lineBreakPoint->lastIndexTruncCharWouldFitAfter = index;
            lineBreakPoint->nonWhiteLineLength = effectiveLineLength;
            lineBreakPoint->isValid = TRUE;
            lineCompParams->isHyphenNeeded = isHyphenNeeded;
            lineBreakPoint->isLegalBreak = isLegalBreak;
            lineBreakPoint->isGraphemeBreak = isGraphemeBreak;
            lineBreakPoint->isSoftHyphenBreak = isSoftHyphenBreak;
            lineCompParams->isEllipsisNeeded = isEllipsisNeeded;
            if(isHyphenNeeded)
            {
                lineBreakPoint->hyphen = layout->line.metrics.hyphen;
            }

            if(isEllipsisNeeded)
            {
                lineBreakPoint->ellipsis = layout->line.metrics.ellipsis;

                lineBreakPoint->index = layout->line.metrics.indexOfLastNonWhiteChar;
            }
        }
        isEnd = (TsBool)(tIAp->boundaryFlags & TS_REQUIRED_LINE_END); /* possibly not done with line, if not, keep going */
    } else
    {
        /* Need this because effectiveLineLength may include hyphen or ellipsis width: */
        isEnd = (TsBool)((TsUInt32)layout->line.metrics.nonWhiteLineLength > (TsUInt32)(lineBreakParameters->compositionWidth));
    }

    return isEnd;
}

static TsBool
isEndOfBackwardLine(
    TsLayout *layout,
    TsLineCompParams *lineCompParams,
    TsInt32 index,
    TS_CONST TsTextProcessInfo *tIAp
)
{
    TsBool isEnd;
    TsBool isLegalBreak;
    TsBool isGraphemeBreak;
    TsBool isGlyphBreak;
    TsBool isHyphenNeeded;
    TsBool isSoftHyphenBreak;
    TsBool isEllipsisNeeded;
    TsFixed effectiveLineLength;

    TsLineBreakPoint *lineBreakPoint;
    TsLineBreakParameters *lineBreakParameters;

    lineBreakPoint = &layout->line.breakPoint;
    lineBreakParameters = &layout->line.breakParams;


    /* NOTE: TsUInt32 typecast was added to effectiveLineLength and compositionWidth
             to allow line breaking to work even if compositionWidth is
             maxed out at 0x7FFFFFFF. */

    isLegalBreak = FALSE;
    isGraphemeBreak = FALSE;
    isGlyphBreak = FALSE;
    isHyphenNeeded = FALSE;
    isSoftHyphenBreak = FALSE;
    isEllipsisNeeded = FALSE;

    if(tIAp->character == TS_CHAR_SOFT_HYPHEN)
    {
        if (lineBreakParameters->hyphenate)
        {
            /* only flag as soft-hyphen break if looking for legal
               line-breaks, otherwise treat as if it were a grapheme or
               glyph break, in terms of priorities */
            if ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_USE_LEGAL_LINE_BREAK_IF_ABLE) != 0)
                isSoftHyphenBreak = TRUE;
            else if ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GRAPHEME) != 0)
                isGraphemeBreak = TRUE;
            else if ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GLYPH) != 0)
                isGlyphBreak = TRUE;
        }
    } 
    else if( ((tIAp->boundaryFlags & TS_GRAPHEME_END) != 0)
        &&((lineBreakParameters->lineBreakModel & TS_TRUNCATE_ON_GRAPHEME) != 0) 
        && (lineBreakParameters->truncCharInsertionOptions != TS_TRUNC_CHAR_INSERT_NONE)
        && ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_USE_LEGAL_LINE_BREAK_IF_ABLE) != 0))
    {
        isGraphemeBreak = TRUE;
    }
    else if(((tIAp->boundaryFlags & TS_POTENTIAL_LINE_END) != 0)
        && ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_USE_LEGAL_LINE_BREAK_IF_ABLE) != 0)
        && ((index + 1) != layout->fullText.textInfoArrayLen))
    {
        isLegalBreak = TRUE;
    }
    else if(((tIAp->boundaryFlags & TS_GRAPHEME_END) != 0)
            && ((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GRAPHEME) != 0)
            && (!(lineBreakPoint->isLegalBreak || lineBreakPoint->isSoftHyphenBreak)))
    {
        isGraphemeBreak = TRUE;
    }
    else if(((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GLYPH) != 0)
             && (!(lineBreakPoint->isLegalBreak || lineBreakPoint->isSoftHyphenBreak || lineBreakPoint->isGraphemeBreak)))
    {
        isGlyphBreak = TRUE;
    }

    if((layout->line.breakParams.limitBoundingBoxToCompWidth) &&
       ((lineBreakParameters->hyphenate) || (lineBreakParameters->truncCharInsertionOptions != TS_TRUNC_CHAR_INSERT_NONE)))
    {
        /* if we're in limit bounding box to comp width and we're hyphenating and/or truncating,
           then we need to include the advance of the prev char */
        effectiveLineLength = layout->line.metrics.advanceOfLastNonWhiteChar;
        if(TS_IS_EVEN(layout->line.lengthInfo.bidiLevel))
            effectiveLineLength += layout->line.lengthInfo.leftMostX1Extent; /* LTR, so add X1 extent */
        else
            effectiveLineLength += layout->line.lengthInfo.rightMostX2Extent; /* RTL, so add X2 extent */
    }
    else
    {
        effectiveLineLength = layout->line.metrics.lineLength.value - layout->line.metrics.trailingWhiteSpaceLength;
    }

    if((isGlyphBreak || isGraphemeBreak || isSoftHyphenBreak) && lineBreakParameters->hyphenate)
    {
        /* if it's not a word end, and not whitespace, then hyphen is needed */
        if(   ((tIAp->boundaryFlags & TS_WORD_END) == 0)
           && (!TsUnicode_isWhitespace(tIAp->character)))
        {
            isHyphenNeeded = TRUE;

            /* add in the hyphen width */
            if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
                effectiveLineLength += layout->line.metrics.hyphen.advance.x;
            else if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
                effectiveLineLength -= layout->line.metrics.hyphen.advance.x;
            else if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
                effectiveLineLength += layout->line.metrics.hyphen.advance.y;
            else
                effectiveLineLength -= layout->line.metrics.hyphen.advance.y;
        }
    }

    if(lineBreakParameters->truncCharInsertionOptions != TS_TRUNC_CHAR_INSERT_NONE)
    {
        TsFixed ellipsisSize;

        if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_X_POS)
            ellipsisSize = layout->line.metrics.ellipsis.advance.x;
        else if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_X_NEG)
            ellipsisSize = -layout->line.metrics.ellipsis.advance.x;
        else if(lineCompParams->accumulateDirection == TS_GLYPH_ADVANCE_Y_POS)
            ellipsisSize = layout->line.metrics.ellipsis.advance.y;
        else
            ellipsisSize = -layout->line.metrics.ellipsis.advance.y;

        if((lineBreakParameters->truncCharInsertionOptions & TS_TRUNC_CHAR_INSERT_NEWLINE) == TS_TRUNC_CHAR_INSERT_NEWLINE)
        {
            if((TsUInt32)(effectiveLineLength + ellipsisSize) <= (TsUInt32)(lineBreakParameters->compositionWidth))
                lineBreakPoint->lastIndexTruncCharWouldFitAfter = index;
        }
        if((lineBreakParameters->truncCharInsertionOptions & TS_TRUNC_CHAR_INSERT_BEGINNING) == TS_TRUNC_CHAR_INSERT_BEGINNING)
        {
            if((TsUInt32)(effectiveLineLength + ellipsisSize) <= (TsUInt32)(lineBreakParameters->compositionWidth))
            {
                effectiveLineLength += ellipsisSize;
                isEllipsisNeeded = TRUE;
            }
            else
            {
                /* if can't fit ellipsis, then only let legal, final break through */
                isGraphemeBreak = FALSE;
                isGlyphBreak = FALSE;
                isSoftHyphenBreak = FALSE;
                isLegalBreak = FALSE;
            }
        }
    }

    /* in limit bounding box to comp width, and we don't need the hyphen or ellipse,
       then reset the effective line length */
    if(layout->line.breakParams.limitBoundingBoxToCompWidth && !isEllipsisNeeded && !isHyphenNeeded)
    {
        effectiveLineLength = layout->line.metrics.lineLength.value - layout->line.metrics.trailingWhiteSpaceLength;
    }

    /* TS_PRINTF_DEBUG(("effectiveLineLength: %08lx, compositionWidth: %08lx\n", effectiveLineLength, lineBreakParameters->compositionWidth)); */
    /* TS_PRINTF_DEBUG(("effectiveLineLength: %4d, compositionWidth: %4d\n", (effectiveLineLength >> 16), (lineBreakParameters->compositionWidth >> 16))); */
    if(((layout->line.metrics.lineLength.value != 0) &&
       ((TsUInt32)effectiveLineLength <= (TsUInt32)(lineBreakParameters->compositionWidth))) &&
       (layout->line.metrics.nonWhiteLineLength != 0))
    {
        if(isGraphemeBreak || isLegalBreak || isSoftHyphenBreak || isGlyphBreak)
        {
            /* ...save this index as the best place to break the line that we've seen so far. */
            lineBreakPoint->index = index;
            if(lineBreakParameters->truncCharInsertionOptions != TS_TRUNC_CHAR_INSERT_NEWLINE)
                lineBreakPoint->lastIndexTruncCharWouldFitAfter = index;
            lineBreakPoint->nonWhiteLineLength = effectiveLineLength;
            lineBreakPoint->isValid = TRUE;
            lineCompParams->isHyphenNeeded = isHyphenNeeded;
            lineBreakPoint->isLegalBreak = isLegalBreak;
            lineBreakPoint->isGraphemeBreak = isGraphemeBreak;
            lineBreakPoint->isSoftHyphenBreak = isSoftHyphenBreak;
            lineCompParams->isEllipsisNeeded = isEllipsisNeeded;
            if(isHyphenNeeded)
            {
                lineBreakPoint->hyphen = layout->line.metrics.hyphen;
            }

            if(isEllipsisNeeded)
            {
                lineBreakPoint->ellipsis = layout->line.metrics.ellipsis;

                lineBreakPoint->index = layout->line.metrics.indexOfLastNonWhiteChar;
            }
        }
        isEnd = (TsBool)(tIAp->boundaryFlags & TS_REQUIRED_LINE_END); /* possibly not done with line, if not, keep going */
    } else
    {
        /* Need this because effectiveLineLength may include hyphen or ellipsis width: */
        isEnd = (TsBool)((TsUInt32)(layout->line.metrics.lineLength.value - layout->line.metrics.trailingWhiteSpaceLength) > (TsUInt32)(lineBreakParameters->compositionWidth));
    }

    return isEnd;
}

TsBool
TsLayout_okToInsertBlankLine(TsLayout *layout)
{
    TsDisplayListLineEntry *lastLineEntry;
    TsInt32 lastLineHeight;
    TsInt32 lastLineBottom;

    /* function checks if the last line of the layout is the maximum line
       allowed in the container it is in. If it is (or there is an error)
       return FALSE */

    if(layout->mode == TS_LAYOUT_MODE_LINE_BASED)
        return FALSE;
    else if(layout->mode != TS_LAYOUT_MODE_CONTAINER_BASED)
        return TRUE;

    /* Note: this does not handle the case in which the blank line would
             have flowed over into an empty container. */
    if((layout->containerParams.numLines + 1) >= layout->containerParams.maxLines)
        return FALSE;

    /* Check if we have enough space left for new line */
    TsLayout_getLineEntry(layout, layout->numLines, &lastLineEntry);
    if(lastLineEntry == NULL)
        return FALSE;

    lastLineBottom = lastLineEntry->relLineOrigin.y + lastLineEntry->bottom;
    lastLineHeight = lastLineEntry->top + lastLineEntry->bottom;

    if(((lastLineBottom + lastLineHeight) > layout->containerParams.sizeY) &&
        ((layout->containers.length - 1) == layout->containerParams.index))
        return FALSE;

    return TRUE;
}

static TsResult
backupToLineBreakPoint(
    TsLayout *layout,
    TsInt32 *index,
    TsBool preview,
    TsDisplayListLineEntry *lineEntry,
    TsInt32 lineNumber
)
{
    TsBool forceLineBoundaryAndNewLine;
    TsTextProcessInfo *tIAp;
    TsLineBreakParameters *lineBreakParameters;

    forceLineBoundaryAndNewLine = FALSE;
    lineBreakParameters = &layout->line.breakParams;

    if (!layout->line.breakPoint.isValid)
        return TS_ERR_COULD_NOT_FIT_WIDTH;

    /* back up to previous legal break */
    *index = layout->line.breakPoint.index;

    if(   (layout->mode == TS_LAYOUT_MODE_STRING_BASED)
       && ((layout->lineCompParams.truncationCode & TS_TRUNCATION_NEWLINE) == TS_TRUNCATION_NEWLINE)
       && (layout->lineCompParams.isEllipsisNeeded))
    {
        *index = layout->line.breakPoint.lastIndexTruncCharWouldFitAfter;
    }

    if(preview)
    {
        *index += 1;
        return TS_OK;
    }

    layout->lineCompParams.hyphen = layout->line.breakPoint.hyphen;
    layout->lineCompParams.ellipsis = layout->line.breakPoint.ellipsis;

    tIAp = &layout->fullText.textInfoArray[*index];

    /* hide wrapped whitespace */
    if((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_WRAP_WHITESPACE) != 0)
    {
        /* Note: we're using TS_LINE_END_CHAR() here instead of (boundaryFlag & TS_REQUIRED_LINE_END), because we want to stop on the CR of a CR/LF pair */

        /* if we're on a line end character, we're done */
        if(!TS_LINE_END_CHAR(layout->fullText.textInfoArray[*index].character))
        {
            /* hide all whitespace that would have wrapped */
            if((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_HIDE_ALL_WRAPPED_WHITESPACE) != 0)
            {
                /* hide run whitespace chars until end of doc, required line end char, or non-whitespace char */
                while(((*index + 1) < layout->fullText.textInfoArrayLen)
                      && (TsUnicode_isWhitespace(layout->fullText.textInfoArray[*index + 1].character))
                      && (!TS_LINE_END_CHAR(layout->fullText.textInfoArray[*index + 1].character)))
                {
                    *index += 1;
                    tIAp = &layout->fullText.textInfoArray[*index];
                    forceLineBoundaryAndNewLine = TRUE;
                    layout->lineCompParams.charsToHideSourceIndex.startIndex = MIN(layout->lineCompParams.charsToHideSourceIndex.startIndex, layout->fullText.textInfoArray[*index].sourceIndex);
                    layout->lineCompParams.charsToHideSourceIndex.endIndex = MAX(layout->lineCompParams.charsToHideSourceIndex.endIndex, layout->fullText.textInfoArray[*index].sourceIndex);
                }
                /* TS_PRINTF_DEBUG(("layout->lineCompParams.charsToHideSourceIndex.startIndex: %ld, endIndex: %ld\n", layout->lineCompParams.charsToHideSourceIndex.startIndex, layout->lineCompParams.charsToHideSourceIndex.endIndex)); */ 
            }
            /* hide first whitespace that would have wrapped */ 
            else if((lineBreakParameters->lineBreakModel & TS_LINE_BREAK_BIT_HIDE_INITIAL_WRAPPED_WHITESPACE) != 0)
            {
                /* if we're at the end of the document, we're done */
                if((*index + 1) < layout->fullText.textInfoArrayLen)
                {
                    /* if the next character is a whitespace, include it in this line and hide it */
                    if(TsUnicode_isWhitespace(layout->fullText.textInfoArray[*index + 1].character))
                    {
                        *index += 1;
                        tIAp = &layout->fullText.textInfoArray[*index];
                        forceLineBoundaryAndNewLine = TRUE;
                        layout->lineCompParams.charsToHideSourceIndex.startIndex = MIN(layout->lineCompParams.charsToHideSourceIndex.startIndex, layout->fullText.textInfoArray[*index].sourceIndex);
                        layout->lineCompParams.charsToHideSourceIndex.endIndex = MAX(layout->lineCompParams.charsToHideSourceIndex.endIndex, layout->fullText.textInfoArray[*index].sourceIndex);
                    }
                }
            }
        }
    }

    /* mark end of line */
    tIAp->boundaryFlags |= TS_LINE_BOUNDARY;

    /* Note: justificationAdjustment will be divided by number of
             justification points in determineJustificationPoints() */
    if(lineBreakParameters->isJustified)
    {
        TsFixed nonWhiteLength;
        nonWhiteLength = layout->line.breakPoint.nonWhiteLineLength;
        if (layout->lineCompParams.isEllipsisNeeded)
            nonWhiteLength += layout->line.metrics.ellipsis.advance.x;
        lineEntry->justificationAdjustment = MAX(0,(lineBreakParameters->compositionWidth - nonWhiteLength));
    }

    if(((tIAp->boundaryFlags & TS_REQUIRED_LINE_END) != 0) || (forceLineBoundaryAndNewLine))
    {
        tIAp->boundaryFlags |= TS_LINE_BOUNDARY_AND_NEW_LINE; /* mark end of line */

        if((tIAp->boundaryFlags & TS_REQUIRED_LINE_END) != 0)
            lineEntry->justificationAdjustment = 0; /* don't justify lines that end with a required line end */

        if(((*index + 1) == layout->fullText.textInfoArrayLen) && TsLayout_okToInsertBlankLine(layout))
        {
            /* handle case of CR/LF/etc. at very end of text */
            addBlankLineAtEndOfLayout(layout, lineNumber, (*index + 1), lineBreakParameters->compositionWidth);
        }
    }

    *index += 1;

    return TS_OK;
}

static TsResult
updateGlyph(
    TS_CONST TsLayout *layout,
    TsTextProcessInfo *tIAp
)
{
    TsResult result;
    TsInt32 glyphID;
    TsFontStyleWithRange fontStyle;

    fontStyle.pointer = TsText_getInternalFontStyle(layout->source, tIAp->sourceIndex, &fontStyle.startIndex, &fontStyle.endIndex);
    if(fontStyle.pointer == NULL)
        return TS_ERR_DATA_HAS_NULL_PTR;

    result = TsFontStyle_mapChar(fontStyle.pointer, tIAp->character, &glyphID);
    if(TS_OK == result)
    {
        tIAp->glyphID = (TsUInt16)glyphID;

        if(FALSE == TsLayoutOptions_get2(layout->options, TS_EXACT_BOUNDING_BOX_REQUIRED))
        {
            /* use the 'max' bounding box */
            result = TsFontStyle_getBoundingBox(fontStyle.pointer, &tIAp->boundingBox);
            if(TS_OK == result)
            {
                TS_CLEAR_FLAG(tIAp->flags, TS_TPI_FLAG_BB_EXACT);
                TS_SET_FLAG(tIAp->flags, TS_TPI_FLAG_BB_MAX);

                TsFontStyle_getGlyphAdvance(fontStyle.pointer, tIAp->glyphID, &tIAp->advance);
            }
        }
        else
        {
            /* use the exact bounding box */
            TsGlyphMetrics metrics;

            result = TsFontStyle_getGlyphMetrics(fontStyle.pointer, glyphID, &metrics);
            
            if (result == TS_ERR_GLYPHMAP_NOT_FOUND)
            {
                result = TS_OK;
            }
            
            if(TS_OK == result)
            {
                tIAp->advance.x = metrics.pixelAdvance.x;
                tIAp->advance.y = metrics.pixelAdvance.y;
                tIAp->boundingBox = metrics.boundingBox;

                TS_CLEAR_FLAG(tIAp->flags, TS_TPI_FLAG_BB_MAX);
                TS_SET_FLAG(tIAp->flags, TS_TPI_FLAG_BB_EXACT);
            }
        }
    }

    TsFontStyle_releaseHandle(fontStyle.pointer);

    return result;
}

static TsResult
updateHyphenGlyph(
    TsLayout *layout,
    TsInt32 sourceIndex
)
{
    TsResult result;

    result = TS_OK;
    if(layout->line.breakParams.hyphenate)
    {
        TsTextProcessInfo *tIAp;

        tIAp = &layout->line.metrics.hyphen;
        tIAp->character = layout->line.breakParams.hyphenCharacter;
        tIAp->sourceIndex = sourceIndex;
        result = updateGlyph(layout, tIAp);
        if(result != TS_OK)
        {
            TS_PRINTF_DEBUG(("WARNING: unable to get hyphen glyph!\n"));
            layout->line.breakParams.hyphenate = FALSE; /* turn off hyphenation if hyphen glyph missing */
        }
    }
    layout->line.breakParams.needToUpdateHyphenGlyph = FALSE;

    return result;
}

static TsResult
updateTruncationGlyph(
    TsLayout *layout,
    TsInt32 sourceIndex
)
{
    TsResult result;

    result = TS_OK;
    if(layout->line.breakParams.truncCharInsertionOptions != TS_TRUNC_CHAR_INSERT_NONE)
    {
        TsTextProcessInfo *tIAp;

        tIAp = &layout->line.metrics.ellipsis;
        tIAp->character = layout->line.breakParams.truncationCharacter;
        tIAp->sourceIndex = sourceIndex;
        result = updateGlyph(layout, tIAp);
        if(result != TS_OK)
        {
            TS_PRINTF_DEBUG(("WARNING: unable to get truncation glyph!\n"));
            layout->line.breakParams.truncCharInsertionOptions = TS_TRUNC_CHAR_INSERT_NONE; /* turn off truncation if truncation glyph missing */
        }
    }
    layout->line.breakParams.needToUpdateTruncationGlyph = FALSE;

    return result;
}

static TsResult
updateFontInfo(
    TsLayout *layout,
    TS_CONST TsTextProcessInfo *tIAp,
    TsBool *fontStyleChanged
)
{
    TsInt32 sourceIndex;
    TsResult result;
    TsBool fsChanged;

    result = TS_OK;
    sourceIndex = tIAp->sourceIndex;

    fsChanged = TsLayout_updateFontStyleParams(layout, sourceIndex);
    if(fontStyleChanged != NULL)
        *fontStyleChanged = fsChanged;

    if(fsChanged || (layout->line.metrics.ascender == 0))
    {
        TsFontStyleParams *fontStyleParams;

        fontStyleParams = &layout->attribCache.fontStyleParams;
        layout->line.metrics.baselineOffset = fontStyleParams->yBLOff;
        layout->line.metrics.ascender       = fontStyleParams->ascender;
    }

    if(layout->line.breakParams.hyphenate)
    {
        if((layout->line.metrics.hyphen.advance.x == 0) && (layout->line.metrics.hyphen.advance.y == 0))
        {
            result = updateHyphenGlyph(layout, sourceIndex);
            TS_CHECK_RESULT(result);

            layout->lineCompParams.hyphen = layout->line.breakPoint.hyphen = layout->line.metrics.hyphen;
        }
        else if((fsChanged) || (layout->line.breakParams.needToUpdateHyphenGlyph))
        {
            if (!TsUnicode_isWhitespace(tIAp->character))
            {
                result = updateHyphenGlyph(layout, sourceIndex);
                TS_CHECK_RESULT(result);
            }
            else
                layout->line.breakParams.needToUpdateHyphenGlyph = TRUE;
        }
    }

    if(layout->line.breakParams.truncCharInsertionOptions != TS_TRUNC_CHAR_INSERT_NONE)
    {
        if((layout->line.metrics.ellipsis.advance.x == 0) && (layout->line.metrics.ellipsis.advance.y == 0))
        {
            result = updateTruncationGlyph(layout, sourceIndex);
            TS_CHECK_RESULT(result);
            layout->lineCompParams.ellipsis = layout->line.breakPoint.ellipsis = layout->line.metrics.ellipsis;
        }
        else if((fsChanged) || (layout->line.breakParams.needToUpdateTruncationGlyph))
        {
            if (!TsUnicode_isWhitespace(tIAp->character))
            {
                result = updateTruncationGlyph(layout, sourceIndex);
                TS_CHECK_RESULT(result);
            }
            else
                layout->line.breakParams.needToUpdateTruncationGlyph = TRUE;
        }
    }
    return result;
}

static TsResult
processSpacingGlyphs(
    TsLayout *layout,
    TsTextProcessInfo *tIAp
)
{
    TsResult result;

    result = TS_OK;

    updateLineLength(layout, tIAp, layout->line.breakParams.limitBoundingBoxToCompWidth);
    if(layout->mode == TS_LAYOUT_MODE_LINE_BASED)
    {
        result = updateAscenderDescender(tIAp, &layout->line.breakParams, &layout->line.metrics);
    }

    return result;
}

static void
initLineLengthInfo(TsLineLengthInfo *lineLengthInfo)
{
    lineLengthInfo->prevCharAdvance   = 0;
    lineLengthInfo->leftMostX1Extent  = 0;
    lineLengthInfo->rightMostX2Extent = 0;
    lineLengthInfo->noRTLYet = TRUE;
    lineLengthInfo->noLTRYet = TRUE;
}

static void
initLineMetrics(TsLineMetrics *lineMetrics, TS_CONST TsLineCompParams *lineCompParams)
{
    lineMetrics->maxDescender = TS_INT32_MIN;
    lineMetrics->minAscender = TS_INT32_MAX;
    lineMetrics->baselineOffset = 0;
    lineMetrics->ascender = 0;
    lineMetrics->ascenderLimit = lineCompParams->ascenderLimit;
    lineMetrics->descenderLimit = lineCompParams->descenderLimit;
    TsFixedWithRange_set(&lineMetrics->charSpacing, TS_INT32_MIN, TS_INT32_MIN, 0);
    TsFixedWithRange_set(&lineMetrics->wordSpacing, TS_INT32_MIN, TS_INT32_MIN, 0);
    TsFixedWithRange_set(&lineMetrics->linePadding.before, TS_INT32_MIN, TS_INT32_MIN, 0);
    TsFixedWithRange_set(&lineMetrics->linePadding.after, TS_INT32_MIN, TS_INT32_MIN, 0);
    lineMetrics->nonWhiteLineLength = 0;
    lineMetrics->trailingWhiteSpaceLength = 0;
    lineMetrics->lineLength.value = 0;
    lineMetrics->indexOfLastNonWhiteChar = lineCompParams->startIndex;
    lineMetrics->paraSpaceBefore = 0;
    lineMetrics->advanceOfLastNonWhiteChar = 0;
    lineMetrics->hyphen.advance.x = 0;
    lineMetrics->hyphen.advance.y = 0;
    lineMetrics->ellipsis.advance.x = 0;
    lineMetrics->ellipsis.advance.y = 0;
}

static void
initLineBreakPoint(TsLineBreakPoint *lineBreakPoint)
{
    lineBreakPoint->nonWhiteLineLength = 0;
    lineBreakPoint->index = 0;
    lineBreakPoint->lastIndexTruncCharWouldFitAfter = 0;
    lineBreakPoint->newlineIndex = -1;
    lineBreakPoint->isValid = FALSE;
    lineBreakPoint->isLegalBreak = FALSE;
    lineBreakPoint->isGraphemeBreak = FALSE;
    lineBreakPoint->isSoftHyphenBreak = FALSE;
    lineBreakPoint->hyphen.advance.x = 0;
    lineBreakPoint->ellipsis.advance.x = 0;
}

static void
setLineEntryCompositionWidth(
    TsDisplayListLineEntry *lineEntry,
    TS_CONST TsText *source,
    TsInt32 compWidth,
    TsInt32 sourceIndex
)
{
    TsFixed indentsWidth;

    indentsWidth = TsText_getLeftIndent(source, sourceIndex, NULL, NULL) +
                   TsText_getRightIndent(source, sourceIndex, NULL, NULL);
    lineEntry->compositionWidth = compWidth - TsFixed_round(indentsWidth);
    lineEntry->originalCompositionWidth = compWidth;
}

static void
initLineCompParams(TsLineCompParams *lineCompParams)
{
    lineCompParams->isHyphenNeeded = FALSE;
    lineCompParams->isEllipsisNeeded = FALSE;
    lineCompParams->okToInsertBlankLine = FALSE;
    lineCompParams->hyphen.advance.x = 0;
    lineCompParams->ellipsis.advance.x = 0;
    lineCompParams->lineHeight = 0;
    lineCompParams->charsToHideSourceIndex.startIndex = TS_INT32_MAX;
    lineCompParams->charsToHideSourceIndex.endIndex = TS_INT32_MIN;
}

static TsResult
layoutLineStringBasedFast(TsLayout *layout)
{
    TsTextProcessInfo *tIAp;
    TsDisplayListLineEntry *lineEntry;
    TsLineCompParams *lineCompParams;

    lineCompParams = &layout->lineCompParams;
    initLineCompParams(lineCompParams);
    lineCompParams->endIndex = (layout->fullText.textInfoArrayLen != 0) ? (layout->fullText.textInfoArrayLen - 1) : 0; /* tentative value */

    if(lineCompParams->startIndex >= layout->fullText.textInfoArrayLen)
        return TS_OK;

    lineEntry = &layout->displayListLines[0];
    lineEntry->lineFlags = 0; /* clear all flags for this line */
    lineEntry->startIndex = lineCompParams->startIndex;

    tIAp = &layout->fullText.textInfoArray[lineCompParams->startIndex];

    if(TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_MANDATORY_LINE_BREAK))
    {
        TsInt32 index;

        for (index = lineEntry->startIndex; index < layout->fullText.textInfoArrayLen; index++, tIAp++)
        {
            if(TS_IS_MANDATORY_LINE_BREAK_CHAR(tIAp->character))
            {
                lineCompParams->truncationCode = TS_TRUNCATION_NEWLINE;
                lineCompParams->endIndex = index; /* make sure the newline is consumed */
                lineEntry->endIndex = lineCompParams->endIndex;
                break;
            }
        }
    }

    /*layout->numLines = MAX(layout->numLines, (lineCompParams->lineSegmentNumber + 1));*/
    /*TS_ASSERT(layout->numLines == 1);*/
    layout->numLines = 1;

    return TS_OK;
}

/* version of above that supports fixed width and truncation */
static TsResult
layoutLineStringBasedEx(TsLayout *layout)
{
    TsBool fixedWidth, simpleLengthCalculation, hasMandatoryLB;
    TsResult result;
    TsInt32 index;
    TsTextProcessInfo *tIAp;
    TsDisplayListLineEntry *lineEntry;
    TsLineBreakParameters *lineBreakParameters;
    TsLineCompParams *lineCompParams;
    TsLineMetrics *lineMetrics;

    lineCompParams = &layout->lineCompParams;
    lineMetrics = &layout->line.metrics;
    lineBreakParameters = &layout->line.breakParams;

    initLineCompParams(lineCompParams);
    lineCompParams->endIndex = (layout->fullText.textInfoArrayLen != 0) ? (layout->fullText.textInfoArrayLen - 1) : 0; /* tentative value */

    if(lineCompParams->startIndex >= layout->fullText.textInfoArrayLen)
        return TS_OK;

    initLineMetrics(lineMetrics, lineCompParams);

    lineEntry = &layout->displayListLines[0]; /* there is only ever one line in string mode */
    lineEntry->lineFlags = 0; /* clear all flags for this line */
    lineEntry->startIndex = lineCompParams->startIndex;
    lineEntry->compositionWidth = lineCompParams->width;
    lineEntry->originalCompositionWidth = lineCompParams->width;
    lineEntry->justificationAdjustment = 0;

    /* if fixedWidth is TRUE, the code that handles line breaking must be executed */
    fixedWidth = (layout->lineCompParams.width < TS_MAXIMUM_COMPOSITION_WIDTH) ? TRUE : FALSE;

    hasMandatoryLB = TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_MANDATORY_LINE_BREAK);

    tIAp = &layout->fullText.textInfoArray[lineCompParams->startIndex];

    initLineLengthInfo(&layout->line.lengthInfo);
    initLineBreakPoint(&layout->line.breakPoint);
    getlineBreakParameters(layout, lineEntry);

    simpleLengthCalculation = ((layout->lineCompParams.accumulateDirection == TS_GLYPH_ADVANCE_X_POS) &&
                               (lineBreakParameters->limitBoundingBoxToCompWidth == FALSE)) ? TRUE : FALSE;

    if(fixedWidth)
    {
        result = updateFontInfo(layout, tIAp, NULL);
        TS_CHECK_RESULT(result);
    }
    else if(layout->line.breakParams.needToUpdateTruncationGlyph)
    {
        result = updateTruncationGlyph(layout, tIAp->sourceIndex);
        TS_CHECK_RESULT(result);
        layout->lineCompParams.ellipsis = layout->line.breakPoint.ellipsis = layout->line.metrics.ellipsis;
    }

    for (index = lineCompParams->startIndex; index < layout->fullText.textInfoArrayLen; index++, tIAp++)
    {
        if(hasMandatoryLB && TS_IS_MANDATORY_LINE_BREAK_CHAR(tIAp->character))
        {
            lineCompParams->truncationCode = TS_TRUNCATION_NEWLINE;
            layout->line.breakPoint.newlineIndex = index;

            if(!fixedWidth)
            {
                index++; /* consume the line ending character */
                if ((index != layout->fullText.textInfoArrayLen) && (tIAp+1)->character == TS_CHAR_LF)
                    index++;  /* if CR/LF, also consume the LF */
                break;
            }
        }

        if(fixedWidth || TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_TAB))
        {
            if(tIAp->character == TS_CHAR_TAB)
            {
                if(lineBreakParameters->truncateOnTab)
                {
                    lineCompParams->truncationCode = TS_TRUNCATION_TAB;
                    lineCompParams->isEllipsisNeeded = FALSE;
                    index++; /* consume the tab */
                    break;
                }

                processTabsStringBased(layout, tIAp, &lineMetrics->lineLength.value);
            }
            else
            {
                if(simpleLengthCalculation)
                {
                    if(tIAp->posDelta.indexType != TS_POSADJ_COMBINING)
                    {
                        lineMetrics->lineLength.value += tIAp->advance.x;
                    }
                    if(tIAp->posDelta.indexType != TS_POSADJ_LIGACARET)
                    {
                        lineMetrics->lineLength.value += TsFixed_init(tIAp->posDelta.u.place.xAdvance);
                    }
                }
                else
                {
                    updateLineLength(layout, tIAp, lineBreakParameters->limitBoundingBoxToCompWidth);
                }
            }
        }

        if(lineMetrics->lineLength.value < 0)
            return TS_ERR_COULD_NOT_FIT_WIDTH;

        if(fixedWidth)
        {
            updateNonWhiteLineLength(layout, tIAp->character, index);

            if(!isEndOfLine(layout, lineCompParams, index, tIAp))
            {
                continue;
            }

            if(lineCompParams->truncationCode == TS_TRUNCATION_NEWLINE)
            {
                if((lineBreakParameters->truncCharInsertionOptions & TS_TRUNC_CHAR_INSERT_NEWLINE) == TS_TRUNC_CHAR_INSERT_NEWLINE)
                {
                    lineCompParams->isEllipsisNeeded = TRUE;
                }
                else if((lineBreakParameters->truncCharInsertionOptions & TS_TRUNC_CHAR_INSERT_WIDTH) == TS_TRUNC_CHAR_INSERT_WIDTH)
                {
                    /* if we get to a newline before max width we don't want the ellipsis inserted */
                    lineCompParams->isEllipsisNeeded = FALSE;
                }
            }
            else
            {
                lineCompParams->truncationCode = TS_TRUNCATION_WIDTH;
            }

            result = backupToLineBreakPoint(layout, &index, lineCompParams->preview, lineEntry, lineCompParams->lineSegmentNumber);
            TS_CHECK_RESULT(result);

            if(lineCompParams->truncationCode == TS_TRUNCATION_NEWLINE)
            {
                if(index < layout->line.breakPoint.newlineIndex-1)
                {
                    lineCompParams->truncationCode |= TS_TRUNCATION_WIDTH;
                }
                else
                {
                    /* make sure that the newline is consumed */
                    index = layout->line.breakPoint.newlineIndex;
                }
            }
            break;
        }
    }

    if(index == layout->fullText.textInfoArrayLen)
    {
        /* we don't need these if we reached the end of text */
        lineCompParams->isHyphenNeeded = FALSE;
        lineCompParams->isEllipsisNeeded = FALSE;
    }

    if(!fixedWidth
        && ((lineCompParams->truncationCode & TS_TRUNCATION_NEWLINE) == TS_TRUNCATION_NEWLINE)
        && ((lineBreakParameters->truncCharInsertionOptions & TS_TRUNC_CHAR_INSERT_NEWLINE) == TS_TRUNC_CHAR_INSERT_NEWLINE))
    {
        lineCompParams->isEllipsisNeeded = TRUE;
        result = updateTruncationGlyph(layout, tIAp->sourceIndex);
        TS_CHECK_RESULT(result);
    }

    layout->numLines = MAX(layout->numLines, (lineCompParams->lineSegmentNumber + 1));
    lineCompParams->endIndex = (index > lineCompParams->startIndex) ? (index - 1) : (index);

    /* call TsLayout_getLineEntry again, because pointer may be stale, 
       due to call to addBlankLineAtEndOfLayout from backupToLineBreakPoint */
    result = TsLayout_getLineEntry(layout, lineCompParams->lineSegmentNumber, &lineEntry);
    TS_CHECK_RESULT(result);

    lineEntry->endIndex = lineCompParams->endIndex;

    return TS_OK;
}


static TsResult
layoutBeginTruncatedLine(TsLayout *layout, TsTextProcessInfo *tIAp,
                         TsDisplayListLineEntry *lineEntry, TsUInt8 tabStopCount,
                         TsInt32 *endIndex)
{
    TsBool fontStyleChanged;
    TsBool lineSpacingChanged;
    TsResult result;
    TsInt32 index;
    TsLineCompParams *lineCompParams;
    TsLineMetrics *lineMetrics;
    TsLineBreakParameters *lineBreakParameters;

    /* assign scratch space pointers */
    lineCompParams = &layout->lineCompParams;
    lineMetrics = &layout->line.metrics;
    lineBreakParameters = &layout->line.breakParams;

    /* lay out backward starting at end until (width - ellipsis width) is exceeded */
    for (index = lineCompParams->startIndex; index >=0; index--, tIAp--)
    {
        /* clear out any line boundary flags from an earlier pass through this text */
        tIAp->boundaryFlags &= ~(TS_LINE_BOUNDARY | TS_LINE_BOUNDARY_AND_NEW_LINE);

        if(lineBreakParameters->truncateOnTab && (tIAp->character == TS_CHAR_TAB))
        {
            lineCompParams->truncationCode = TS_TRUNCATION_TAB;
            index++; /* consume the tab */
            break;
        }

        if((tIAp->boundaryFlags & TS_REQUIRED_LINE_END) == 0)
        {
            processTabs(layout, tIAp, lineMetrics->lineLength.value, tabStopCount,
                        TsFixed_init(lineCompParams->width), lineCompParams->startIndex,
                        lineBreakParameters->isFirstLineOfParagraph);
            result = updateFontInfo(layout, tIAp, &fontStyleChanged);
            TS_CHECK_RESULT(result);

            result = processSpacingGlyphs(layout, tIAp);
            TS_CHECK_RESULT(result);

            TsLayout_updateCharSpacing(layout->source, tIAp->sourceIndex, &lineMetrics->charSpacing);
            TsLayout_updateWordSpacing(layout->source, tIAp->sourceIndex, &lineMetrics->wordSpacing);
            TsLayout_updateLinePadding(layout->source, tIAp->sourceIndex, &lineMetrics->linePadding);

            updateNonWhiteLineLengthFromBeginning(layout, tIAp->character, index);
            if(lineCompParams->preview)
            {
                lineSpacingChanged = TsLayout_updateLineSpacing(layout, tIAp->sourceIndex);
                TsLayout_updateInlineImage(layout, tIAp->sourceIndex);

                if(layout->iim.isValid)
                {
                    calculateLineSpacingForInlineImage(layout);
                }
                else
                {
                    calculateLineSpacingForFontStyle(layout, tIAp, lineSpacingChanged, fontStyleChanged);
                }
            }
        }
#ifdef TS_LL_DUMP_LINE_INFORMATION
        dumpLineInformation(layout, index);
#endif
        if(!isEndOfBackwardLine(layout, lineCompParams, index, tIAp))
        {
            continue;
        }
        result = backupToLineBreakPoint(layout, &index, lineCompParams->preview, lineEntry, lineCompParams->lineSegmentNumber);
        TS_CHECK_RESULT(result);
        index--;
        break;
    }

    lineCompParams->isEllipsisNeeded = TRUE;

    if (index == -1)
    {
        /* everything fit */
        index = 0;
        lineCompParams->isEllipsisNeeded = FALSE;
    }

    lineCompParams->endIndex = lineCompParams->startIndex;
    lineCompParams->startIndex = index;
    *endIndex = index;

    return TS_OK;
}


static TsResult
layoutLineInternal(TsLayout *layout, TsTextProcessInfo *tIAp,
                         TsDisplayListLineEntry *lineEntry, TsUInt8 tabStopCount,
                         TsInt32 *index)
{
    TsBool fontStyleChanged;
    TsBool lineSpacingChanged;
    TsResult result;
    TsLineCompParams *lineCompParams;
    TsLineMetrics *lineMetrics;
    TsLineBreakParameters *lineBreakParameters;

    /* assign scratch space pointers */
    lineCompParams = &layout->lineCompParams;
    lineMetrics = &layout->line.metrics;
    lineBreakParameters = &layout->line.breakParams;

    for (*index = lineCompParams->startIndex; *index < layout->fullText.textInfoArrayLen; (*index)++, tIAp++)
    {
        /* clear out any line boundary flags from an earlier pass through this text */
        tIAp->boundaryFlags &= ~(TS_LINE_BOUNDARY | TS_LINE_BOUNDARY_AND_NEW_LINE);

        if(lineBreakParameters->truncateOnTab && (tIAp->character == TS_CHAR_TAB))
        {
            lineCompParams->truncationCode = TS_TRUNCATION_TAB;
            (*index)++; /* consume the tab */
            break;
        }

        if((tIAp->boundaryFlags & TS_REQUIRED_LINE_END) == 0)
        {
            if(layout->mode == TS_LAYOUT_MODE_STRING_BASED && tIAp->character == TS_CHAR_TAB)
            {
                processTabsStringBased(layout, tIAp, &lineMetrics->lineLength.value);
            }
            else
            {
                processTabs(layout, tIAp, lineMetrics->lineLength.value, tabStopCount,
                        TsFixed_init(lineCompParams->width), lineCompParams->startIndex,
                        lineBreakParameters->isFirstLineOfParagraph);
                result = updateFontInfo(layout, tIAp, &fontStyleChanged);
                TS_CHECK_RESULT(result);

                result = processSpacingGlyphs(layout, tIAp);
                TS_CHECK_RESULT(result);

                TsLayout_updateCharSpacing(layout->source, tIAp->sourceIndex, &lineMetrics->charSpacing);
                TsLayout_updateWordSpacing(layout->source, tIAp->sourceIndex, &lineMetrics->wordSpacing);
                TsLayout_updateLinePadding(layout->source, tIAp->sourceIndex, &lineMetrics->linePadding);

                updateNonWhiteLineLength(layout, tIAp->character, *index);
                if(lineCompParams->preview)
                {
                    lineSpacingChanged = TsLayout_updateLineSpacing(layout, tIAp->sourceIndex);
                    TsLayout_updateInlineImage(layout, tIAp->sourceIndex);

                    if(layout->iim.isValid)
                    {
                        calculateLineSpacingForInlineImage(layout);
                    }
                    else
                    {
                        calculateLineSpacingForFontStyle(layout, tIAp, lineSpacingChanged, fontStyleChanged);
                    }
                }
            }
        }
#ifdef TS_LL_DUMP_LINE_INFORMATION
        dumpLineInformation(layout, *index);
#endif
        if(!isEndOfLine(layout, lineCompParams, *index, tIAp))
        {
            continue;
        }
        result = backupToLineBreakPoint(layout, index, lineCompParams->preview, lineEntry, lineCompParams->lineSegmentNumber);
        TS_CHECK_RESULT(result);
        break;
    }

    return TS_OK;
}

static TsResult
layoutLine(TsLayout *layout)
{
    TsUInt8 tabStopCount;
    TsResult result;
    TsInt32 index;
    TsTextProcessInfo *tIAp;
    TsText *source;
    TsDisplayListLineEntry *lineEntry;
    TsLineCompParams *lineCompParams;
    TsLineMetrics *lineMetrics;
    TsLineBreakParameters *lineBreakParameters;

    /* assign scratch space pointers */
    lineCompParams = &layout->lineCompParams;
    lineMetrics = &layout->line.metrics;
    lineBreakParameters = &layout->line.breakParams;

    initLineCompParams(lineCompParams);
    lineCompParams->endIndex = (layout->fullText.textInfoArrayLen != 0) ? (layout->fullText.textInfoArrayLen - 1) : 0; /* tentative value */
    if(lineCompParams->startIndex >= layout->fullText.textInfoArrayLen)
        return TS_OK;

    initLineMetrics(lineMetrics, lineCompParams);

    result = TsLayout_getLineEntry(layout, lineCompParams->lineSegmentNumber, &lineEntry);
    TS_CHECK_RESULT(result);
    lineEntry->lineFlags = 0; /* clear all flags for this line */
    lineEntry->startIndex = lineCompParams->startIndex;

    tIAp = &layout->fullText.textInfoArray[lineCompParams->startIndex];
    source = layout->source;
    setLineEntryCompositionWidth(lineEntry, source, lineCompParams->width, tIAp->sourceIndex);
    lineEntry->justificationAdjustment = 0;

    initLineLengthInfo(&layout->line.lengthInfo);
    initLineBreakPoint(&layout->line.breakPoint);
    getlineBreakParameters(layout, lineEntry);
    if((lineBreakParameters->compositionWidth == 0) && !TS_IS_MANDATORY_LINE_BREAK_CHAR(tIAp->character))
        return TS_ERR_COULD_NOT_FIT_WIDTH;

    if (lineBreakParameters->truncCharInsertionOptions == TS_TRUNC_CHAR_INSERT_BEGINNING)
    {
        /* swap the begin/end */
        TsInt32 temp = lineCompParams->startIndex;
        lineCompParams->startIndex = lineCompParams->endIndex;
        lineCompParams->endIndex = temp;
        lineEntry->startIndex = lineCompParams->startIndex;
        tIAp = &layout->fullText.textInfoArray[lineCompParams->startIndex];
        layout->line.breakPoint.index = lineCompParams->startIndex;
        layout->line.metrics.indexOfLastNonWhiteChar = lineCompParams->startIndex;
        setLineEntryCompositionWidth(lineEntry, source, lineCompParams->width, tIAp->sourceIndex);
    }
    else if (lineBreakParameters->truncCharInsertionOptions == TS_TRUNC_CHAR_INSERT_MIDDLE)
    {
        /* there must be at least two characters */
        if (layout->fullText.textInfoArrayLen < 2)
            return TS_ERR_NO_CHARACTERS_LEFT_TO_COMPOSE;
    }

    lineMetrics->paraSpaceBefore = TsText_getSpaceBefore(source, tIAp->sourceIndex, NULL, NULL);

    result = updateFontInfo(layout, tIAp, NULL);
    TS_CHECK_RESULT(result);

    if(lineCompParams->preview)
    {
        TsFixedWithRange_set(&layout->bdl.lineSpacingAmount, TS_INT32_MIN, TS_INT32_MIN, 0);
        TsFixedWithRange_set(&layout->bdl.lineSpacingBaseline, TS_INT32_MIN, TS_INT32_MIN, 0);
        TsLineSpacingWithRange_set(&layout->bdl.lineSpacing, TS_INT32_MIN, TS_INT32_MIN, 0);
        TsInlineImageMetricsWithRange_set(&layout->iim, TS_INT32_MIN, TS_INT32_MIN);

        layout->bdl.lineSpacingInfo.lineSpacing = 0;
        layout->bdl.lineSpacingInfo.ascender = 0;
        layout->bdl.lineSpacingInfo.descenderLeading = 0;
    }

    tabStopCount = getNumberofTabStops(layout->options);

#ifdef TS_LL_DUMP_LINE_INFORMATION
    TS_PRINTF_DEBUG(("BEGIN LINE\n"));
#endif

    if (lineBreakParameters->truncCharInsertionOptions == TS_TRUNC_CHAR_INSERT_BEGINNING)
    {
        index = 0;
        result = layoutBeginTruncatedLine(layout, tIAp, lineEntry, tabStopCount, &index);
        TS_CHECK_RESULT(result);
    }
    else if (lineBreakParameters->truncCharInsertionOptions == TS_TRUNC_CHAR_INSERT_MIDDLE)
    {
        /* temporarily change the width and layout the line in infinite width */
        TsFixed realWidth = layout->lineCompParams.width;
        TsFixed realFixedWidth = layout->line.breakParams.compositionWidth;
        layout->lineCompParams.width = TS_MAXIMUM_COMPOSITION_WIDTH;
        layout->line.breakParams.compositionWidth = TsFixed_init(TS_MAXIMUM_COMPOSITION_WIDTH);

        result = layoutLineInternal(layout, tIAp, lineEntry, tabStopCount, &index);
        TS_CHECK_RESULT(result);

        /* newlines are not allowed */
        if ((layout->line.metrics.nonWhiteLineLength == 0) ||
            (layout->line.breakPoint.index < (layout->fullText.textInfoArrayLen - 1)))
            return TS_ERR_COULD_NOT_FIT_WIDTH;

        layout->lineCompParams.width = realWidth;
        layout->line.breakParams.compositionWidth = realFixedWidth;
    }
    else
    {
        result = layoutLineInternal(layout, tIAp, lineEntry, tabStopCount, &index);
        TS_CHECK_RESULT(result);
    }

#ifdef TS_LL_DUMP_LINE_INFORMATION
    TS_PRINTF_DEBUG(("END LINE\n\n"));
#endif

    if(index == layout->fullText.textInfoArrayLen)
    {
        /* we don't need these if we reached the end of text */
        lineCompParams->isHyphenNeeded = FALSE;
        lineCompParams->isEllipsisNeeded = FALSE;
    }
    if(!lineCompParams->preview)
        layout->numLines = MAX(layout->numLines, (lineCompParams->lineSegmentNumber + 1));

    /* call TsLayout_getLineEntry again, because pointer may be stale, 
       due to call to addBlankLineAtEndOfLayout from backupToLineBreakPoint */
    result = TsLayout_getLineEntry(layout, lineCompParams->lineSegmentNumber, &lineEntry);
    TS_CHECK_RESULT(result);
    
    if ((lineBreakParameters->truncCharInsertionOptions == TS_TRUNC_CHAR_INSERT_BEGINNING) ||
        (lineBreakParameters->truncCharInsertionOptions == TS_TRUNC_CHAR_INSERT_MIDDLE))
    {
        ; /*set above */
    }
    else
    {
        lineCompParams->endIndex = (index > lineCompParams->startIndex) ? (index - 1) : (index);
    }

    lineEntry->endIndex = lineCompParams->endIndex;

    if(lineCompParams->preview)
        lineCompParams->lineHeight = TsFixed_round(layout->bdl.lineSpacingInfo.lineSpacing + lineMetrics->linePadding.before.value);

    return TS_OK;
}


#define FAST_LINE_LAYOUT_MASK (TS_LAYOUT_FLAGS_MASK | TS_TEXT_HAS_TAB)


TsResult
TsLayout_layoutLine(TsLayout *layout)
{
    TsResult result;

    /* line breaking and glyph placement */
    if((layout->mode != TS_LAYOUT_MODE_STRING_BASED) || (TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_CFR_FONTSTYLE)))
    {
        result = layoutLine(layout);
    }
    else if((layout->properties & FAST_LINE_LAYOUT_MASK) == 0)
    {
        result = layoutLineStringBasedFast(layout);
    }
    else
    {
        result = layoutLineStringBasedEx(layout);
    }

    return result;
}

static void
updateMaxLineSegmentLength(
    TsFixedWithRange *currLineLength,
    TsFixedWithRange *maxLineLength
)
{
    /* lineSegment->value = length in pixels */
    if(currLineLength->value > maxLineLength->value)
    {
        maxLineLength->value      = currLineLength->value;
        maxLineLength->startIndex = currLineLength->startIndex;
        maxLineLength->endIndex   = currLineLength->endIndex;
    }
    else if ((currLineLength->value == 0) && (currLineLength->value == maxLineLength->value))
    {
        maxLineLength->endIndex   = currLineLength->endIndex;
    }
    currLineLength->value = 0;
    currLineLength->endIndex += 1;
    currLineLength->startIndex = currLineLength->endIndex;
}

static TsResult
getHyphenWidth(
    TS_CONST TsLayout *layout,
    TsIndex sourceIndex,
    TsFixed *width
)
{
    TsTextProcessInfo tIAp;
    TsResult result;

    TS_MEMSET(&tIAp, 0, sizeof(TsTextProcessInfo));
    /* Note: could also do tIAp.flags = TS_TPI_FLAG_BB_EMPTY;
       since updateGlyph() does not use most elements of tIAp */
    /* tIAp.advance.x = 0; extraneous -- done above */
    tIAp.character = TsLayoutOptions_getHyphenChar(layout->options);
    tIAp.sourceIndex = sourceIndex;
    result = updateGlyph(layout, &tIAp);
    if(result != TS_OK)
    {
        TS_PRINTF_DEBUG(("WARNING: unable to get hyphen glyph!\n"));
        tIAp.advance.x = 0;
        *width = 0;
    } else
    {
        *width = tIAp.advance.x;
    }

    return result;
}

TsResult
TsLayout_getWidthOfLineBreakSequence(
    TsLayout *layout,
    TsInt32 *width,
    TsInt32 *startSourceIndex,
    TsInt32 *endSourceIndex,
    TsBool getNext
)
{
    TsBool limitBoundingBoxToCompWidth;
    TsBool hyphenationEnabled;
    TsBool isInFirstLineofPara;
    TsUInt8 tabStopCount;
    TsInt32 index;
    TsInt32 startIndex;
    TsTextProcessInfo *tIAp;
    TsFixedWithRange *currLineLength;
    TsFixedWithRange maxLineLength;

    currLineLength = &layout->line.metrics.lineLength;

    startIndex = layout->numCharsComposed;

    TsFixedWithRange_set(&layout->line.metrics.charSpacing, TS_INT32_MIN, TS_INT32_MIN, 0);
    TsFixedWithRange_set(&layout->line.metrics.wordSpacing, TS_INT32_MIN, TS_INT32_MIN, 0); /* stays set to zero, not really used */
    TsFixedWithRange_set(currLineLength, startIndex, startIndex, 0);
    TsFixedWithRange_set(&maxLineLength, startIndex, startIndex, 0);

    *width = 0;
    *startSourceIndex = 0;
    *endSourceIndex = 0;

    if(startIndex < layout->fullText.textInfoArrayLen)
        tIAp = &layout->fullText.textInfoArray[startIndex];
    else
    {
        *startSourceIndex = TsText_length(layout->source);
        *endSourceIndex = *startSourceIndex;
        return TS_OK;
    }

    initLineLengthInfo(&layout->line.lengthInfo);

    limitBoundingBoxToCompWidth = (TsBool)TsLayoutOptions_get1(layout->options, TS_LIMIT_BOUNDING_BOX_TO_COMP_WIDTH);
    hyphenationEnabled = (TsBool)(TsLayoutOptions_getHyphenChar(layout->options) != 0);

    tabStopCount = getNumberofTabStops(layout->options);

    for (index = startIndex; index < layout->fullText.textInfoArrayLen; index++, tIAp++)
    {
        if((tIAp->boundaryFlags & TS_REQUIRED_LINE_END) != 0)
        {
            currLineLength->endIndex = index;
            /* TS_PRINTF_DEBUG(("1. currline -- start: %3d, end: %3d, length: %3d\n", currLineLength.startIndex, currLineLength.endIndex, (currLineLength.value >> 16))); */
            updateMaxLineSegmentLength(currLineLength, &maxLineLength);
            initLineLengthInfo(&layout->line.lengthInfo);

            if(getNext)
            {
                index++;
                break;
            }
            else
                continue;
        }

        isInFirstLineofPara = (startIndex > 0) ? (TsBool)((layout->fullText.textInfoArray[startIndex-1].boundaryFlags & TS_PARAGRAPH_BOUNDARY) == TS_PARAGRAPH_BOUNDARY) : TRUE;
        processTabs(layout,tIAp,currLineLength->value, tabStopCount, TS_INT32_MAX, currLineLength->startIndex, isInFirstLineofPara);

        /* use the previous charSpacing to go between the previous char and the current char */
        if((index > startIndex) && ((tIAp->boundaryFlags & TS_GRAPHEME_START) != 0))
        {
            currLineLength->value += layout->line.metrics.charSpacing.value;
            if((currLineLength->value & TsFixed_lastNonSignBit) != 0) /* if we're running out of bits */
            {
                TsFixed tempWidth;

                tempWidth = TsFixed_trunc(currLineLength->value);
                *width += tempWidth; /* add integer part to width */
                currLineLength->value -= TsFixed_init(tempWidth); /* keep only fractional part in lineLength */
            }
        }

        TsLayout_updateCharSpacing(layout->source, tIAp->sourceIndex, &layout->line.metrics.charSpacing);

        updateLineLength(layout, tIAp, limitBoundingBoxToCompWidth);

        /* If it is legal to line break here */
        if(((tIAp->boundaryFlags & TS_POTENTIAL_LINE_END) != 0) ||
           ((tIAp->character == TS_CHAR_SOFT_HYPHEN) && hyphenationEnabled))
        {
            if((tIAp->character != TS_CHAR_SOFT_HYPHEN) || (hyphenationEnabled))
            {
                if(tIAp->character == TS_CHAR_SOFT_HYPHEN)
                {
                    TsFixed tempWidth;
                    TsResult result;

                    result = getHyphenWidth(layout, tIAp->sourceIndex, &tempWidth);
                    TS_CHECK_RESULT(result);
                    currLineLength->value += tempWidth;
                    if((currLineLength->value & TsFixed_lastNonSignBit) != 0) /* if we're running out of bits */
                    {
                        tempWidth = TsFixed_trunc(currLineLength->value);
                        *width += tempWidth; /* add integer part to width */
                        currLineLength->value -= TsFixed_init(tempWidth); /* keep only fractional part in lineLength */
                    }
                }
                currLineLength->endIndex = index;
                /* TS_PRINTF_DEBUG(("2. currline -- start: %3d, end: %3d, length: %3d\n", currLineLength.startIndex, currLineLength.endIndex, (currLineLength.value >> 16))); */
                updateMaxLineSegmentLength(currLineLength, &maxLineLength);
                initLineLengthInfo(&layout->line.lengthInfo);
                if(getNext)
                {
                    index++;
                    break;
                }
            }
        }
    }

    currLineLength->endIndex = index - 1;
    /* TS_PRINTF_DEBUG(("3. currline -- start: %3d, end: %3d, length: %3d\n", currLineLength.startIndex, currLineLength.endIndex, (currLineLength.value >> 16))); */
    updateMaxLineSegmentLength(currLineLength, &maxLineLength);
    *width += TsFixed_round(maxLineLength.value);
    *startSourceIndex = layout->fullText.textInfoArray[maxLineLength.startIndex].sourceIndex;
    *endSourceIndex = layout->fullText.textInfoArray[maxLineLength.endIndex].sourceIndex;

    return TS_OK;
}


/* ************************************************************************** */

void
TsFixedWithRange_set(TsFixedWithRange *item, TsInt32 startIndex, TsInt32 endIndex, TsFixed value)
{
    item->startIndex = startIndex;
    item->endIndex = endIndex;
    item->value = value;
}

void
TsUInt8WithRange_set(TsUInt8WithRange *item, TsInt32 startIndex, TsInt32 endIndex, TsUInt8 value)
{
    item->startIndex = startIndex;
    item->endIndex = endIndex;
    item->value = value;
}

void
TsFontStyleWithRange_set(TsFontStyleWithRange *item, TsInt32 startIndex, TsInt32 endIndex, TsFontStyle *pointer)
{
    item->startIndex = startIndex;
    item->endIndex = endIndex;
    item->pointer = pointer;
}

void
TsLineSpacingWithRange_set(TsLineSpacingWithRange *item, TsInt32 startIndex, TsInt32 endIndex, TsLineSpacing value)
{
    item->startIndex = startIndex;
    item->endIndex = endIndex;
    item->value = value;
}

void
TsInlineImageMetricsWithRange_set(TsInlineImageMetricsWithRange *item, TsInt32 startIndex, TsInt32 endIndex)
{
    item->startIndex = startIndex;
    item->endIndex = endIndex;

    TS_MEMSET(&item->imageMetrics, 0, sizeof(TsInlineImageMetrics));
}

void
TsTagWithRange_set(TsTagWithRange *item, TsInt32 startIndex, TsInt32 endIndex, TsTag value)
{
    item->startIndex = startIndex;
    item->endIndex = endIndex;
    item->value = value;
}


TsResult
TsLayout_getWidthOfString(
    TsLayout *layout,
    TsInt32 *width
)
{
    TsBool limitBoundingBoxToCompWidth;
    TsInt32 index;
    TsTextProcessInfo *tIAp;

    if((layout->mode != TS_LAYOUT_MODE_STRING_BASED) || (layout->subMode != TS_LAYOUT_SUBMODE_GET_WIDTH_ONLY))
        return TS_ERR_INVALID_LAYOUT_MODE;

    TsFixedWithRange_set(&layout->line.metrics.charSpacing, TS_INT32_MIN, TS_INT32_MIN, 0);
    TsFixedWithRange_set(&layout->line.metrics.wordSpacing, TS_INT32_MIN, TS_INT32_MIN, 0); /* stays set to zero, not really used */
    TsFixedWithRange_set(&layout->line.metrics.lineLength, 0, 0, 0);

    initLineLengthInfo(&layout->line.lengthInfo);

    limitBoundingBoxToCompWidth = (TsBool)TsLayoutOptions_get1(layout->options, TS_LIMIT_BOUNDING_BOX_TO_COMP_WIDTH);

    tIAp = &layout->fullText.textInfoArray[0];

    *width = 0;

    for(index = 0; index < layout->fullText.textInfoArrayLen; index++, tIAp++)
    {
        if(tIAp->character == TS_CHAR_TAB)
        {
            if(TsLayoutOptions_get1(layout->options, TS_TRUNCATE_ON_TAB))
                break;

            processTabsStringBased(layout, tIAp, &layout->line.metrics.lineLength.value);
        }
        else
        {
            updateLineLength(layout, tIAp, limitBoundingBoxToCompWidth);
        }

        if((layout->line.metrics.lineLength.value & TsFixed_lastNonSignBit) != 0) /* if we're running out of bits */
        {
            TsFixed tempWidth;

            tempWidth = TsFixed_trunc(layout->line.metrics.lineLength.value);
            *width += tempWidth; /* add integer part to width */
            layout->line.metrics.lineLength.value -= TsFixed_init(tempWidth); /* keep only fractional part in lineLength */
        }
    }
    layout->line.metrics.lineLength.endIndex = index - 1;

    *width += TsFixed_round(layout->line.metrics.lineLength.value);
    if(*width < 0)
    {
        *width = 0;
        return TS_ERR_COULD_NOT_FIT_WIDTH;
    }

    return TS_OK;
}


/* lint +fpn */ /* be sure to check for NULL pointer issues in exported functions  */


TsResult
TsLayout_getWidthOfNextLineBreakSequence(
    TsLayout *layout,
    TsInt32 *width,
    TsInt32 *startSourceIndex,
    TsInt32 *endSourceIndex
)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(width)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(startSourceIndex)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(endSourceIndex)

    if(layout->mode != TS_LAYOUT_MODE_LINE_BASED)
        return TS_ERR_INVALID_LAYOUT_MODE;

    return TsLayout_getWidthOfLineBreakSequence(layout, width, startSourceIndex, endSourceIndex, TRUE);
}


TsResult
TsLayout_getWidthOfLongestRemainingLineBreakSequence(
    TsLayout *layout,
    TsInt32 *width,
    TsInt32 *startSourceIndex,
    TsInt32 *endSourceIndex
)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(width)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(startSourceIndex)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(endSourceIndex)

    if(layout->mode != TS_LAYOUT_MODE_LINE_BASED)
        return TS_ERR_INVALID_LAYOUT_MODE;

    return TsLayout_getWidthOfLineBreakSequence(layout, width, startSourceIndex, endSourceIndex, FALSE);
}


TsResult
TsLayout_getWidthOfRemainingTextUntilMandatoryLineBreak(
    TsLayout *layout,
    TsInt32 *width,
    TsInt32 *startSourceIndex,
    TsInt32 *endSourceIndex
)
{
    TsBool limitBoundingBoxToCompWidth, hasMandatoryLB;
    TsInt32 index;
    TsInt32 startIndex;
    TsTextProcessInfo *tIAp;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(width)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(startSourceIndex)
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(endSourceIndex)

    startIndex = layout->numCharsComposed;

    TsFixedWithRange_set(&layout->line.metrics.charSpacing, TS_INT32_MIN, TS_INT32_MIN, 0);
    TsFixedWithRange_set(&layout->line.metrics.wordSpacing, TS_INT32_MIN, TS_INT32_MIN, 0); /* stays set to zero, not really used */
    TsFixedWithRange_set(&layout->line.metrics.lineLength, startIndex, startIndex, 0);

    *width = 0;
    *startSourceIndex = 0;
    *endSourceIndex = 0;

    if(startIndex < layout->fullText.textInfoArrayLen)
        tIAp = &layout->fullText.textInfoArray[startIndex];
    else
    {
        *width = 0;
        *startSourceIndex = TsText_length(layout->source);
        *endSourceIndex = *startSourceIndex;
        return TS_OK;
    }

    initLineLengthInfo(&layout->line.lengthInfo);

    limitBoundingBoxToCompWidth = (TsBool)TsLayoutOptions_get1(layout->options, TS_LIMIT_BOUNDING_BOX_TO_COMP_WIDTH);

    hasMandatoryLB = TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_MANDATORY_LINE_BREAK);

    *width = 0;
    for (index = startIndex; index < layout->fullText.textInfoArrayLen; index++, tIAp++)
    {
        if(hasMandatoryLB && TS_IS_MANDATORY_LINE_BREAK_CHAR(tIAp->character))
        {
            if (index == 0)
                return TS_OK;
            index++;
            if ((tIAp->character == TS_CHAR_CR) &&
                (index != layout->fullText.textInfoArrayLen) &&
                ((tIAp+1)->character == TS_CHAR_LF))
            {
                index++;
            }
            break;
        }

        /* use the previous charSpacing to go between the previous char and the current char */
        if((index > startIndex) && ((tIAp->boundaryFlags & TS_GRAPHEME_START) != 0))
        {
            layout->line.metrics.lineLength.value += layout->line.metrics.charSpacing.value;
        }

        TsLayout_updateCharSpacing(layout->source, tIAp->sourceIndex, &layout->line.metrics.charSpacing);

        if(tIAp->character == TS_CHAR_TAB)
        {
            if (TsLayoutOptions_get1(layout->options, TS_TRUNCATE_ON_TAB))
                break;

            processTabsStringBased(layout, tIAp, &layout->line.metrics.lineLength.value);
        }
        else
        {
            updateLineLength(layout, tIAp, limitBoundingBoxToCompWidth);
        }

        if((layout->line.metrics.lineLength.value & TsFixed_lastNonSignBit) != 0) /* if we're running out of bits */
        {
            TsFixed tempWidth;

            tempWidth = TsFixed_trunc(layout->line.metrics.lineLength.value);
            *width += tempWidth; /* add integer part to width */
            layout->line.metrics.lineLength.value -= TsFixed_init(tempWidth); /* keep only fractional part in lineLength */
        }
    }

    layout->line.metrics.lineLength.endIndex = index - 1;

    *width += TsFixed_round(layout->line.metrics.lineLength.value);
    if(*width < 0)
    {
        *width = 0;
        return TS_ERR_COULD_NOT_FIT_WIDTH;
    }

    *startSourceIndex = layout->fullText.textInfoArray[layout->line.metrics.lineLength.startIndex].sourceIndex;
    *endSourceIndex = layout->fullText.textInfoArray[layout->line.metrics.lineLength.endIndex].sourceIndex;

    return TS_OK;
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
