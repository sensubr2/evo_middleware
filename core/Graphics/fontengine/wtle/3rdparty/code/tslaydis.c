/*****************************************************************************
 *
 *  tslaydis.c  - Layout object display-related implementation.
 *
 *  Copyright (C) 2005, 2007, 2009, 2012, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tslayout.h"
#include "pvlayout.h"
#include "tstxtinf.h"
#include "tslayopt.h"
#include "tsdc.h"


typedef enum TsTextLineMode_
{
    TS_TEXT_LINE_MODE_UNDERLINE,
    TS_TEXT_LINE_MODE_STRIKEOUT,
    TS_TEXT_LINE_MODE_OVERLINE,
    TS_TEXT_LINE_MODE_EMPHASIS_STRIKEOUT,
    TS_TEXT_LINE_MODE_EMPHASIS_UNDERLINE,
    TS_TEXT_LINE_MODE_EMPHASIS_OVERLINE
} TsTextLineMode;



#ifdef TS_ENABLE_LAYOUT_MARKS

static void
initInlineMarks(TsInlineMarks *inlineMarks, TsLayout *layout,
                TsDisplayListLineEntry *lineEntry,
                TsDC *dc, TsPoint lineOrigin)
{
    inlineMarks->layout = layout;
    inlineMarks->lineEntry = lineEntry;
    inlineMarks->dc = dc;
    inlineMarks->x = lineOrigin.x;
    inlineMarks->y = lineOrigin.y;

    inlineMarks->drawTextDirection = (TsBool)TsLayoutOptions_get1(layout->options,
                                TS_DRAW_TEXT_DIRECTION);
    inlineMarks->drawPotentialLineBreaks  = (TsBool)TsLayoutOptions_get1(layout->options,
                                TS_DRAW_POTENTIAL_LINE_BREAKS);
    inlineMarks->drawWordBoundaries  = (TsBool)TsLayoutOptions_get1(layout->options,
                                TS_DRAW_WORD_BOUNDARIES);
    inlineMarks->drawShapingBoundaries = (TsBool)TsLayoutOptions_get1(layout->options,
                                TS_DRAW_SHAPING_BOUNDARIES);

    if (inlineMarks->drawTextDirection  || inlineMarks->drawPotentialLineBreaks ||
                          inlineMarks->drawWordBoundaries || inlineMarks->drawShapingBoundaries)
        inlineMarks->drawInlineMarks = TRUE;
    else
        inlineMarks->drawInlineMarks = FALSE;
}


static TsResult
drawInlineMarks(TS_CONST TsInlineMarks *inlineMarks, TsInt32 lineNumber,
                TS_CONST TsDisplayListEntry *glyphEntry, TsInt32 glyphIndex)
{
    TsInt32 x,y;
    TsInt32 layoutX;
    TsResult result;
    TsLayout *layout;
    TsDC *dc;
    TsPoint p0, p1;
    TsPen debugPen;
    TsCaret caret;

    result = TS_OK;

    x = inlineMarks->x;
    y = inlineMarks->y;
    layout = inlineMarks->layout;
    dc = inlineMarks->dc;
    layoutX = inlineMarks->x - inlineMarks->lineEntry->absLineOrigin.x;

    debugPen.style = TS_LINE_SINGLE_SOLID;
    debugPen.thickness = 1;
    debugPen.color = TS_COLOR_BLACK;

    TsCaret_setInvalidCaret(&caret);

    if (inlineMarks->drawTextDirection)
    {
        p0.x = x + TsFixed_round(glyphEntry->caretX);
        p0.y = y + TsFixed_round(inlineMarks->lineEntry->baseline) + 3;

        if((glyphIndex + 1) < inlineMarks->lineEntry->lineLength)
            p1.x = x + TsFixed_round((glyphEntry + 1)->caretX);
        else
            p1.x = x + inlineMarks->lineEntry->advanceBox.x2;
        p1.y = p0.y;

        if (p0.x != p1.x)
        {
            if((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0)
                debugPen.color = TS_COLOR_CYAN;     /* LTR = cyan */
            else
                debugPen.color = TS_COLOR_MAGENTA;  /* RTL = magenta */

            result = TsDC_drawLine(dc, p0.x, p0.y, p1.x, p1.y, &debugPen);
            TS_CHECK_RESULT(result);
        }
    }

    if (inlineMarks->drawPotentialLineBreaks)
    {
        caret.lineNumber = lineNumber;
        caret.glyphIndex = glyphIndex;
        TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &caret);

        /* only for potential line breaks, not actual line breaks */
        if ((glyphEntry->boundaryFlags & (TS_POTENTIAL_LINE_END | TS_LINE_BOUNDARY | TS_LINE_BOUNDARY_AND_NEW_LINE)) == TS_POTENTIAL_LINE_END)
        {
            result = TsCaret_setXCoordBasedOnGlyphIndex(layout, &caret);
            TS_CHECK_RESULT(result);
            p0.x = caret.x_lag + layoutX;
            p1.x = p0.x;
            p0.y = layout->displayListLines[caret.lineNumber].advanceBox.y1 + y;
            p1.y = layout->displayListLines[caret.lineNumber].advanceBox.y2 + y;

            debugPen.color = TS_COLOR_BLUE; /* BLUE */

            result = TsDC_drawLine(dc, p0.x, p0.y, p1.x, p1.y, &debugPen);
            TS_CHECK_RESULT(result);
        }
    }

    if (inlineMarks->drawWordBoundaries)
    {
        if ((glyphEntry->boundaryFlags & TS_WORD_START) != 0)
        {
            TsInt32 mid_y;
            caret.lineNumber = lineNumber;
            caret.glyphIndex = glyphIndex;
            TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &caret);

            result = TsCaret_setXCoordBasedOnGlyphIndex(layout, &caret);
            TS_CHECK_RESULT(result);
            p0.x = caret.x_lead + layoutX;
            p1.x = p0.x;
            mid_y = (layout->displayListLines[caret.lineNumber].advanceBox.y2 +
                layout->displayListLines[caret.lineNumber].advanceBox.y1) / 2;
            p0.y = layout->displayListLines[caret.lineNumber].advanceBox.y1 + y;
            p1.y = mid_y + y;
            debugPen.color = TS_COLOR_BLUE;
            result = TsDC_drawLine(dc, p0.x, p0.y, p1.x, p1.y, &debugPen);
            TS_CHECK_RESULT(result);
        }
        if ((glyphEntry->boundaryFlags & TS_WORD_END) != 0)
        {
            TsInt32 mid_y;
            caret.lineNumber = lineNumber;
            caret.glyphIndex = glyphIndex;
            TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &caret);
            if (caret.lineNumber == lineNumber)
            {
                result = TsCaret_setXCoordBasedOnGlyphIndex(layout, &caret);
                TS_CHECK_RESULT(result);
                p0.x = caret.x_lag + layoutX;
                p1.x = p0.x;
                mid_y = (layout->displayListLines[caret.lineNumber].advanceBox.y2 +
                    layout->displayListLines[caret.lineNumber].advanceBox.y1) / 2;
                p0.y = mid_y + y;
                p1.y = layout->displayListLines[caret.lineNumber].advanceBox.y2 + y;
                debugPen.color = TS_COLOR_RED;
                result = TsDC_drawLine(dc, p0.x, p0.y, p1.x, p1.y, &debugPen);
                TS_CHECK_RESULT(result);
            }
        }
    }

    if (inlineMarks->drawShapingBoundaries)
    {
        if ((glyphEntry->boundaryFlags & TS_SHAPING_BOUNDARY) != 0)
        {
            caret.lineNumber = lineNumber;
            caret.glyphIndex = glyphIndex;
            TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &caret);

            result = TsCaret_setXCoordBasedOnGlyphIndex(layout, &caret);
            TS_CHECK_RESULT(result);

            p0.x = caret.x_lag + layoutX;
            p1.x = p0.x;
            p0.y = layout->displayListLines[caret.lineNumber].advanceBox.y1 + y;
            p1.y = layout->displayListLines[caret.lineNumber].advanceBox.y2 + y;
            debugPen.color = TS_COLOR_MAGENTA;

            result = TsDC_drawLine(dc, p0.x, p0.y, p1.x, p1.y, &debugPen);
            TS_CHECK_RESULT(result);

            /* Note: the following is there to clarify shaping boundaries in bidi text (e.g.: "abc|FED|ghi") */
            /* skip if the glyph is probably the truncation charater */
            if (!((0 != TsLayoutOptions_getTruncationChar(layout->options)) &&
                  (caret.sourceIndex == (layout->maxSourceIndex + 1))))
            {
                result = TsCaret_setToNextLogicalGlyph(layout, &caret);
                TS_CHECK_RESULT(result);

                if (caret.lineNumber == lineNumber)
                {
                    result = TsCaret_setXCoordBasedOnGlyphIndex(layout, &caret);
                    TS_CHECK_RESULT(result);
                    if(caret.x_lead != p0.x)
                    {
                        p0.x = caret.x_lead + layoutX;
                        p1.x = p0.x;

                        result = TsDC_drawLine(dc, p0.x, p0.y, p1.x, p1.y, &debugPen);
                        TS_CHECK_RESULT(result);
                    }
                }
            }
        }
    }

    return result;
}


static TsResult
drawLine(TsDC *dc, TS_CONST TsPoint *p1, TS_CONST TsPoint *p2, TS_CONST TsPoint *lineOrigin, TsColor color)
{
    TsPoint pa, pb;
    TsPen pen;

    pen.color = color;
    pen.style = TS_LINE_SINGLE_SOLID;
    pen.thickness = 1;

    pa = *p1;
    pb = *p2;

    pa.x += lineOrigin->x;
    pa.y += lineOrigin->y;
    pb.x += lineOrigin->x;
    pb.y += lineOrigin->y;

    return(TsDC_drawLine(dc, pa.x, pa.y, pb.x, pb.y, &pen));
}


static TsResult
drawBox(TsDC *dc, TS_CONST TsRect *box, TS_CONST TsPoint *boxOrigin, TsColor color)
{
    TsInt32 x22, y22;
    TsResult result;
    TsRect b;
    TsPen pen;

    pen.color = color;
    pen.style = TS_LINE_SINGLE_SOLID;
    pen.thickness = 1;

    b = *box;
    TsRect_offset(&b, boxOrigin->x, boxOrigin->y);

    x22 = MAX(b.x2-1,b.x1);
    y22 = MAX(b.y2-1,b.y1);

    result = TsDC_drawLine(dc, b.x1, b.y1, b.x2, b.y1, &pen); TS_CHECK_RESULT(result);
    result = TsDC_drawLine(dc, x22,  b.y1, x22,  b.y2, &pen); TS_CHECK_RESULT(result);
    result = TsDC_drawLine(dc, b.x2, y22,  b.x1, y22,  &pen); TS_CHECK_RESULT(result);
    result = TsDC_drawLine(dc, b.x1, y22,  b.x1, b.y1, &pen);

    return result;
}

static TsResult
drawLineMarks(TS_CONST TsLayout *layout, TsDC *dc,
                         TS_CONST TsDisplayListLineEntry *lineEntry,
                         TsPoint lineOrigin)
{
    TsResult result;

    result = TS_OK;

    if (TsLayoutOptions_get1(layout->options, TS_DRAW_BASELINE))
    {
        TsPen pen;
        TsInt32 x1, x2;

        pen.color = TS_COLOR_RED;
        pen.style = TS_LINE_SINGLE_SOLID;
        pen.thickness = 1;
        x1 =  lineOrigin.x + lineEntry->advanceBox.x1;
        x2 =  MAX(x1, lineOrigin.x + lineEntry->advanceBox.x2 - 1);
        result = TsDC_drawLine(dc, x1, lineOrigin.y + TsFixed_round(lineEntry->baseline),
                               x2, lineOrigin.y + TsFixed_round(lineEntry->baseline), &pen);
        TS_CHECK_RESULT(result);
    }

    if (TsLayoutOptions_get1(layout->options, TS_DRAW_LINE_BOUNDING_BOX))
    {
        result = drawBox(dc, &lineEntry->boundingBox, &lineOrigin, TS_COLOR_GREEN);
        TS_CHECK_RESULT(result);
    }

    if (TsLayoutOptions_get1(layout->options, TS_DRAW_LINE_ADVANCE_BOX))
    {
        result = drawBox(dc, &lineEntry->advanceBox, &lineOrigin, TS_COLOR_BLUE);
        TS_CHECK_RESULT(result);
    }

    return result;
}


#include "tstextcn.h"
#include "pvtextcn.h"


static TsBool isRectangularShape(TS_CONST TsTextContainer *container, TsIndex shapeIndex)
{
    TsLength pointCount;
    TsPoint topLeft, topRight, botLeft, botRight;

    pointCount = TsTextContainer_getShapePointCount(container, shapeIndex);

    if (pointCount != 5)
        return FALSE;

    TsTextContainer_getShapePoint(container, shapeIndex, 0, &topLeft);
    TsTextContainer_getShapePoint(container, shapeIndex, 1, &topRight);
    TsTextContainer_getShapePoint(container, shapeIndex, 2, &botRight);
    TsTextContainer_getShapePoint(container, shapeIndex, 3, &botLeft);

    if ((topLeft.y != topRight.y) || (topRight.x != botRight.x) ||
        (botLeft.y != botRight.y) || (botLeft.x != topLeft.x))
        return FALSE;

    return TRUE;
}

static TsResult
drawTextContainer(TS_CONST TsLayout *layout, TsDC *dc, TS_CONST TsTextContainerMap *containerMap,
                  TS_CONST TsPoint *containerAbsOrigin)
{
    TsResult result;
    TsTextContainer *container;
    TsRect rect;

    result = TS_OK;
    container = containerMap->container;

    if (TsLayoutOptions_get1(layout->options, TS_DRAW_TEXT_CONTAINERS))
    {
        rect.x1 = 0;
        rect.y1 = 0;
        rect.x2 = container->sizeX;
        rect.y2 = container->sizeY;

        result = drawBox(dc, &rect, containerAbsOrigin, TS_COLOR_BLUE);
        TS_CHECK_RESULT(result);
    }

    if (TsLayoutOptions_get1(layout->options, TS_DRAW_ANCHORED_OBJECTS))
    {
        TsIndex i;
        TsInt32 anchoredShapeCount;
        anchoredShapeCount = TsTextContainer_getAnchoredShapeCount(container);

        for (i = 0; i < anchoredShapeCount; i++)
        {
            TsIndex j;
            TsInt32 pointCount;
            TsPoint curpt, prevpt;

            pointCount = TsTextContainer_getShapePointCount(container, i);

            if (pointCount <= 0) continue;

            if (isRectangularShape(container, i))
            {
                TsInt32 minX, maxX, minY, maxY;

                minX = TS_INT32_MAX;
                maxX = TS_INT32_MIN;
                minY = TS_INT32_MAX;
                maxY = TS_INT32_MIN;

                for (j = 1; j < pointCount; j++)
                {
                    result = TsTextContainer_getShapePoint(container, i, j, &curpt);
                    TS_CHECK_RESULT(result);
                    if (curpt.x < minX) minX = curpt.x;
                    if (curpt.x > maxX) maxX = curpt.x;
                    if (curpt.y < minY) minY = curpt.y;
                    if (curpt.y > maxY) maxY = curpt.y;
                }

                rect.x1 = minX;
                rect.x2 = maxX;
                rect.y1 = minY;
                rect.y2 = maxY;

                result = drawBox(dc, &rect, containerAbsOrigin, TS_COLOR_BLACK);
                TS_CHECK_RESULT(result);
            }
            else
            {
                result = TsTextContainer_getShapePoint(container, i, 0, &prevpt);
                TS_CHECK_RESULT(result);

                for (j = 1; j < pointCount; j++)
                {
                    result = TsTextContainer_getShapePoint(container, i, j, &curpt);
                    TS_CHECK_RESULT(result);
                    result = drawLine(dc, &prevpt, &curpt, containerAbsOrigin, TS_COLOR_BLACK);
                    TS_CHECK_RESULT(result);

                    prevpt = curpt;
                }
            }
        }
    }

    return(result);
}


static TsResult
drawLayoutMarks(TsLayout *layout, TsDisplayListLineEntry *lineEntry, TsInt32 lineNumber, TsPoint lineOrigin, TsDC *dc)
{
    TsResult result;
    TsDisplayListEntry *glyphEntry, *startEntry;
    TsInt32 glyphIndex;

    initInlineMarks(&layout->dis.inlineMarks, layout, lineEntry, dc, lineOrigin);
    result = drawLineMarks(layout, dc, lineEntry, lineOrigin);
    TS_CHECK_RESULT(result);

    if (layout->dis.inlineMarks.drawInlineMarks)
    {
        startEntry = layout->displayList + lineEntry->glyphIndex;

        for (glyphEntry = startEntry, glyphIndex = 0; glyphIndex < lineEntry->lineLength; glyphIndex++, glyphEntry++)
        {
            result = drawInlineMarks(&layout->dis.inlineMarks, lineNumber, glyphEntry, glyphIndex);
            TS_CHECK_RESULT(result);
        }
    }

    return(TS_OK);
}


#endif /*#ifdef TS_ENABLE_LAYOUT_MARKS*/


static TsResult
drawBackgroundLayer(TsLayout *layout, TS_CONST TsDisplayListLineEntry *lineEntry, TS_CONST TsPoint *lineOrigin, TsDC *dc)
{
    TsResult result;
    TsColor backgroundColor;
    TsDisplayListEntry *glyphEntry;
    TsRect *clipRect;
    TsRect boundRect;


    result = TS_OK;
    clipRect = &layout->dis.interRect;
    glyphEntry = layout->displayList + lineEntry->glyphIndex;

    boundRect.x1 = lineOrigin->x + lineEntry->advanceBox.x1;
    boundRect.x2 = lineOrigin->x + lineEntry->advanceBox.x2;
    boundRect.y1 = lineOrigin->y + lineEntry->top;
    boundRect.y2 = lineOrigin->y + lineEntry->bottom;


    {
        TsInt32 sourceIndex, startIndex, endIndex;
        TsDisplayListEntry *endEntry;

        sourceIndex = glyphEntry->sourceIndex;
        backgroundColor = TsText_getBackgroundColor(layout->source, sourceIndex, &startIndex, &endIndex);
        endEntry = glyphEntry + lineEntry->lineLength;  /* find address that terminates for loop */

        for ( ; glyphEntry < endEntry; glyphEntry++)
        {
            sourceIndex = glyphEntry->sourceIndex;

            if(TS_NOT_IN_RANGE(sourceIndex, startIndex, endIndex))
            {
                boundRect.x2 = lineOrigin->x + TsFixed_ceil(glyphEntry->caretX);
                if (backgroundColor != TS_COLOR_TRANSPARENT)
                {
                    if (TsRect_intersect(&boundRect, &boundRect, clipRect))
                    {
                        result = TsDC_fillRect(dc, &boundRect, backgroundColor);
                        TS_CHECK_RESULT(result);
                    }
                }
                boundRect.x1 = lineOrigin->x + TsFixed_floor(glyphEntry->caretX);
                backgroundColor = TsText_getBackgroundColor(layout->source, sourceIndex, &startIndex, &endIndex);
            }
        }
    }

    if (backgroundColor != TS_COLOR_TRANSPARENT)
    {
        boundRect.x2 =  lineOrigin->x + lineEntry->advanceBox.x2;
        if (TsRect_intersect(&boundRect, &boundRect, clipRect))
        {
            result = TsDC_fillRect(dc, &boundRect, backgroundColor);
            TS_CHECK_RESULT(result);
        }
    }

    return(result);
}

static TsResult
drawStringBackgroundLayer(TS_CONST TsLayout *layout, TS_CONST TsDisplayListLineEntry *lineEntry, TS_CONST TsPoint *lineOrigin,
                      TsColor backgroundColor, TsDC *dc)
{
    TsResult result;
    TsRect boundRect;

    result = TS_OK;

    boundRect.x1 = lineOrigin->x + lineEntry->advanceBox.x1;
    boundRect.x2 = lineOrigin->x + lineEntry->advanceBox.x2;
    boundRect.y1 = lineOrigin->y + lineEntry->top;
    boundRect.y2 = lineOrigin->y + lineEntry->bottom;

    if (TsRect_intersect(&boundRect, &boundRect, &layout->dis.interRect))
    {
        result = TsDC_fillRect(dc, &boundRect, backgroundColor);
        TS_CHECK_RESULT(result);
    }

    return(result);
}

static TsResult
drawHighlight(TS_CONST TsLayout *layout, TS_CONST TsDisplayListLineEntry *lineEntry, TS_CONST TsPoint *lineOrigin,
                    TsDC *dc, TsBool highlightFullLine, TsHighlightMode highlightMode)
{
    TsRect highlightRect;
    TsResult result;
    TsColor backgroundColor;
    TsBool highlightToContainerWidth, drawFewPixel; /* drawFewPixel is used to draw few pixels to indicate that there is a blank line present when "highlightToContainerWidth" is false */
    TsBool isLastSelectedCharParagraphSeparator;

    result = TS_OK;

    highlightToContainerWidth = TsLayoutOptions_get(layout->options, TS_HIGHLIGHT_TO_CONTAINER_WIDTH);
    drawFewPixel =  FALSE;

    isLastSelectedCharParagraphSeparator = ((layout->selectionMaxSourceIndex == lineEntry->maxSourceIndex + 1) &&
                                           (((layout->displayList + lineEntry->maxSourceIndex)->boundaryFlags & TS_PARAGRAPH_BOUNDARY) != 0)) ? TRUE : FALSE;

    if  ((highlightMode == TS_HIGHLIGHT_COLOR_MODE) || (highlightMode == TS_HIGHLIGHT_MAINTAIN_TEXT_COLOR_MODE))
        backgroundColor = TsLayoutOptions_getHighlightBackgroundColor(layout->options);
    else
        backgroundColor = TS_COLOR_BLACK;    /* quiet a warning */

    /* TsRect_intersect allows the final rect to be in the same space as one of the input
     * rects. So we use highlightRect as the final rect throught this function in order
     * to save stack space.
     */
    if (highlightFullLine)
    {
        /* Added conditions to restrict highlight to end of glyph boundary on the last line and not to extend to the container boundary when highlight to container width is true */
        if (highlightToContainerWidth && (((isLastSelectedCharParagraphSeparator || (layout->selectionMaxSourceIndex > lineEntry->maxSourceIndex + 1)) || (lineEntry->advanceBox.x1 == lineEntry->advanceBox.x2))&& (lineEntry - layout->displayListLines != (layout->numLines-1))))
        {
            if (TS_IS_EVEN(lineEntry->bidiBaseLevel))
            {
                highlightRect.x1 = lineOrigin->x + lineEntry->advanceBox.x1;
                highlightRect.x2 = lineOrigin->x + lineEntry->originalCompositionWidth;
            }
            else
            {
                highlightRect.x1 = lineOrigin->x;
                highlightRect.x2 = lineOrigin->x + lineEntry->advanceBox.x2;
            }
        }
        else
        {
            highlightRect.x1 = lineOrigin->x + lineEntry->advanceBox.x1;
            highlightRect.x2 = lineOrigin->x + lineEntry->advanceBox.x2;
        }

        if ((highlightToContainerWidth) && (layout->selectionMinSourceIndex < lineEntry->minSourceIndex))
        {
            if (TS_IS_EVEN(lineEntry->bidiBaseLevel))
                highlightRect.x1 = lineOrigin->x;
            else
                highlightRect.x2 = lineOrigin->x + lineEntry->originalCompositionWidth;
        }
        /* To draw few pixels to indicate that there is a blank line present when "highlightToContainerWidth" is false */
        else if ( highlightRect.x1 == highlightRect.x2)
        {
            if(lineEntry->alignment == TS_ALIGN_LEFT)
                highlightRect.x2 += ((TsUInt32)(lineEntry->bottom - lineEntry->top)>>2);
            else if (lineEntry->alignment == TS_ALIGN_RIGHT)
            {
                highlightRect.x2 = lineOrigin->x + lineEntry->originalCompositionWidth;
                highlightRect.x1 = highlightRect.x2 - (((TsUInt32)(lineEntry->bottom - lineEntry->top))>>2) ;
            }
            else if(lineEntry->alignment == TS_ALIGN_CENTER)
            {
                highlightRect.x2 = lineOrigin->x + ((lineEntry->originalCompositionWidth - (((TsUInt32)(lineEntry->bottom - lineEntry->top))>>2) )>>1);
                highlightRect.x1 = highlightRect.x2 - (((TsUInt32)(lineEntry->bottom - lineEntry->top))>>2 );
            }
            drawFewPixel = TRUE;
        }

        highlightRect.y1 = lineOrigin->y + lineEntry->advanceBox.y1;
        highlightRect.y2 = lineOrigin->y + lineEntry->advanceBox.y2;

        if (backgroundColor != TS_COLOR_TRANSPARENT)
        {
            /* Added drawFewPixel check to draw few pixels to indicate that there is a blank line present when "highlightToContainerWidth" is false */
            if  ( (highlightToContainerWidth) || (drawFewPixel)|| TsRect_intersect(&highlightRect, &highlightRect, &layout->dis.interRect))
            {
                switch (highlightMode)
                {
                    case TS_HIGHLIGHT_REVERSE_VIDEO_MODE:
                        result = TsDC_highlightRect(dc, &highlightRect);
                        TS_CHECK_RESULT(result);
                        break;
                    case TS_HIGHLIGHT_COLOR_MODE:
                    case TS_HIGHLIGHT_MAINTAIN_TEXT_COLOR_MODE:
                        result = TsDC_fillRect(dc, &highlightRect, backgroundColor);
                        TS_CHECK_RESULT(result);
                        break;
                    case TS_HIGHLIGHT_DISABLED:
                    default:
                        break;
                    /*lint -fallthrough*/
                }
            }
        }
    }
    else
    {
        TsInt32 sourceIndex, glyphIndex;
        TsFixed xStart;
        TsDisplayListEntry *glyphEntry;
        TsBool xStarted;
        TsBool xStartHighlighted;

        glyphEntry = layout->displayList + lineEntry->glyphIndex;

        xStarted = FALSE;
        xStartHighlighted = FALSE;
        xStart = (TsFixed)0;     /* rid of warning...used before set */

        /* highlight partial "markLine" */
        for (glyphIndex = 0; glyphIndex < lineEntry->lineLength; glyphIndex++, glyphEntry++)
        {
            sourceIndex = glyphEntry->sourceIndex;
            if ((sourceIndex >= layout->selectionMinSourceIndex) && (sourceIndex <layout->selectionMaxSourceIndex))
            {
                if (!xStarted)
                {
                    /* If highlightToContainerWidth is true and selection is accross multiple lines and we need to extend to left edge? */
                    if ((highlightToContainerWidth) &&
                        (((layout->selectionMinSourceIndex < lineEntry->minSourceIndex) && (layout->selectionMaxSourceIndex > lineEntry->minSourceIndex) && TS_IS_EVEN(lineEntry->bidiBaseLevel)) ||
                        (((isLastSelectedCharParagraphSeparator || (layout->selectionMaxSourceIndex > lineEntry->maxSourceIndex + 1)) && (layout->selectionMinSourceIndex <= lineEntry->maxSourceIndex) && TS_IS_ODD(lineEntry->bidiBaseLevel)) &&
                        (lineEntry - layout->displayListLines != (layout->numLines-1)))))
                    {
                        if(glyphIndex == 0)
                        {
                            /* First visual glyph is also selected, the we should extend selection to left edge of container (lineOrigin->x)*/
                            xStart = (TsFixed)0;
                            xStartHighlighted = TRUE;
                        }
                        else
                        {
                            /* First visual glyph is not selected, the we should highlight the area from left edge to container (lineOrigin->x)
                             * upto start of line advance box (lineEntry->advanceBox.x1)*/
                            xStart = glyphEntry->caretX;
                            if(!xStartHighlighted)
                            {
                                highlightRect.x1 = lineOrigin->x;
                                highlightRect.x2 = lineOrigin->x + lineEntry->advanceBox.x1;
                                highlightRect.y1 = lineOrigin->y + lineEntry->advanceBox.y1;
                                highlightRect.y2 = lineOrigin->y + lineEntry->advanceBox.y2;
                                switch (highlightMode)
                                {
                                    case TS_HIGHLIGHT_REVERSE_VIDEO_MODE:
                                        result = TsDC_highlightRect(dc, &highlightRect);
                                        TS_CHECK_RESULT(result);
                                        break;
                                    case TS_HIGHLIGHT_COLOR_MODE:
                                    case TS_HIGHLIGHT_MAINTAIN_TEXT_COLOR_MODE:
                                        result = TsDC_fillRect(dc, &highlightRect, backgroundColor);
                                        TS_CHECK_RESULT(result);
                                        break;
                                    case TS_HIGHLIGHT_DISABLED:
                                    default:
                                        break;
                                    /*lint -fallthrough*/
                                }

                                xStartHighlighted = TRUE;
                            }
                        }
                    }
                    else
                        xStart = glyphEntry->caretX;
                    xStarted = TRUE;
                }
            }
            else if (xStarted)
            {
                highlightRect.x1 = lineOrigin->x + TsFixed_floor(xStart);
                highlightRect.x2 = lineOrigin->x + TsFixed_ceil(glyphEntry->caretX);
                highlightRect.y1 = lineOrigin->y + lineEntry->advanceBox.y1;
                highlightRect.y2 = lineOrigin->y + lineEntry->advanceBox.y2;

                if (highlightToContainerWidth || TsRect_intersect(&highlightRect, &highlightRect, &layout->dis.interRect))
                {
                    switch (highlightMode)
                    {
                        case TS_HIGHLIGHT_REVERSE_VIDEO_MODE:
                            result = TsDC_highlightRect(dc, &highlightRect);
                            TS_CHECK_RESULT(result);
                            break;
                        case TS_HIGHLIGHT_COLOR_MODE:
                        case TS_HIGHLIGHT_MAINTAIN_TEXT_COLOR_MODE:
                            result = TsDC_fillRect(dc, &highlightRect, backgroundColor);
                            TS_CHECK_RESULT(result);
                            break;
                        case TS_HIGHLIGHT_DISABLED:
                        default:
                            break;
                        /*lint -fallthrough*/
                    }
                }

                xStarted = FALSE;
            }
        }
        if (xStarted)
            highlightRect.x1 = lineOrigin->x + TsFixed_floor(xStart);
        else
            highlightRect.x1 = lineOrigin->x + lineEntry->advanceBox.x2;

        /* If highlightToContainerWidth is true and selection is accross multiple lines and we need to extend to right edge? */
        if ((highlightToContainerWidth) &&
            (((layout->selectionMinSourceIndex < lineEntry->minSourceIndex) && (layout->selectionMaxSourceIndex > lineEntry->minSourceIndex) && TS_IS_ODD(lineEntry->bidiBaseLevel)) ||
            (((isLastSelectedCharParagraphSeparator || (layout->selectionMaxSourceIndex > lineEntry->maxSourceIndex + 1)) && (layout->selectionMinSourceIndex <= lineEntry->maxSourceIndex) && TS_IS_EVEN(lineEntry->bidiBaseLevel)) &&
            (lineEntry - layout->displayListLines != (layout->numLines-1)))))
            highlightRect.x2 = lineOrigin->x + lineEntry->originalCompositionWidth;
        else
            highlightRect.x2 = lineOrigin->x + lineEntry->advanceBox.x2;
        highlightRect.y1 = lineOrigin->y + lineEntry->advanceBox.y1;
        highlightRect.y2 = lineOrigin->y + lineEntry->advanceBox.y2;

        if (highlightToContainerWidth || TsRect_intersect(&highlightRect, &highlightRect, &layout->dis.interRect))
        {
            switch (highlightMode)
            {
                case TS_HIGHLIGHT_REVERSE_VIDEO_MODE:
                    result = TsDC_highlightRect(dc, &highlightRect);
                    TS_CHECK_RESULT(result);
                    break;
                case TS_HIGHLIGHT_COLOR_MODE:
                case TS_HIGHLIGHT_MAINTAIN_TEXT_COLOR_MODE:
                    result = TsDC_fillRect(dc, &highlightRect, backgroundColor);
                    TS_CHECK_RESULT(result);
                    break;
                case TS_HIGHLIGHT_DISABLED:
                default:
                    break;
                    /*lint -fallthrough*/
            }
        }
    }

    return(result);
}


static TsResult
drawInlineImages(TS_CONST TsLayout *layout, TsDisplayListEntry *startEntry, TS_CONST TsDisplayListEntry *endEntry, TS_CONST TsPoint *lineOrigin, TsDC *dc)
{
    TsBool foundImage;
    TsInt32 inlineImageStart, inlineImageEnd;
    TsUInt32 inlineImageHandle;
    TsDisplayListEntry *glyphEntry;

    if (layout->inlineImageCallbacks.drawInlineImage != NULL)
    {
        inlineImageEnd = TS_INT32_MIN;
        inlineImageStart = TS_INT32_MIN;
        foundImage = FALSE;
        inlineImageHandle = 0;

        for (glyphEntry = startEntry; glyphEntry < endEntry; glyphEntry++)
        {
            if (TS_NOT_IN_RANGE(glyphEntry->sourceIndex, inlineImageStart, inlineImageEnd))
            {
                if (TS_OK == TsLayout_getInlineImageHandle(layout, glyphEntry->sourceIndex,
                                     &inlineImageStart, &inlineImageEnd, &inlineImageHandle))
                {
                    foundImage = TRUE;
                }
                else
                {
                    if ((TS_START_OF_TEXT == inlineImageStart) && (TS_END_OF_TEXT == inlineImageEnd))
                        break;
                    foundImage = FALSE;
                }
            }

            /* need to also check TS_INLINE_IMAGE flag because monospace mode fillers have same source index as inline image */
            if (foundImage && ((glyphEntry->boundaryFlags & TS_INLINE_IMAGE) != 0))
            {
                /* Note: casting the result to void for now, we may want to add error handling if the result is FALSE */
                (void)layout->inlineImageCallbacks.drawInlineImage(layout->inlineImageCallbacks.view, inlineImageHandle,
                                                                lineOrigin->x + TsFixed_round(glyphEntry->glyphX),
                                                                lineOrigin->y + TsFixed_round(glyphEntry->glyphY), dc);
            }
        }
    }

    return(TS_OK);
}

static TsBool
getClipRect(TS_CONST TsDisplayListLineEntry *lineEntry, TS_CONST TsPoint *lineOrigin, TS_CONST TsDC *dc, TsRect *finalClipRect)
{
    TsBool haveClip;
    TsRect clipRect;
    TsResult result;

    TsRect_union(finalClipRect, &lineEntry->boundingBox, &lineEntry->advanceBox);
    finalClipRect->x2 +=1; /* make the box one pixel wider to account for shaping marks */
    TsRect_offset(finalClipRect, lineOrigin->x, lineOrigin->y);

    result = TsDC_getClipRect(dc, &clipRect, &haveClip);
    if (result == TS_OK && haveClip)
    {
        haveClip = TsRect_intersect(finalClipRect, finalClipRect, &clipRect);
    }
    else
    {
        haveClip = TRUE;

    }

    return haveClip;
}


static TsResult
drawEdgeLayer(TS_CONST TsLayout *layout, TsDisplayListEntry *startEntry, TS_CONST TsDisplayListEntry *endEntry,
              TsBool afterText, TS_CONST TsPoint *lineOrigin, TsDC *dc)
{
    TsColor color;
    TsInt32 startIndex, endIndex;
    TsInt32 colorStartIndex, colorEndIndex;
    TsInt32 sourceIndex;
    TsInt32 numGlyphs;
    TsDisplayListEntry *startRun, *glyphEntry;
    TsFontStyle *fontStyle;

    color = TS_COLOR_BLACK;
    startIndex = endIndex = colorStartIndex = colorEndIndex = TS_INT32_MIN;
    numGlyphs = 0;
    startRun = NULL;
    fontStyle = NULL;

    for (glyphEntry = startEntry; glyphEntry < endEntry; glyphEntry++)
    {
        sourceIndex = glyphEntry->sourceIndex;

        if (TS_NOT_IN_RANGE(sourceIndex, startIndex, endIndex))
        {
            /* If numGlyphs is positive then this transition marks the end of a run,
             * so go ahead and draw the run.
             */
            if (numGlyphs > 0 &&  dc != NULL)
            {
                (void)TsDC_drawGlyphs(dc, startRun, numGlyphs, fontStyle, TS_GLYPH_EDGE_LAYER,
                    color, lineOrigin->x, lineOrigin->y, &(layout->dis.interRect));
                numGlyphs = 0;
                startRun = NULL;
            }

            /* The first time through loop is a special case - this code is reached only
             * at fontStyle transitions, which usually won't occur that often.
             * So rather than making code outside of the for loop more complex, we use
             * an extra 'if' statement here.
             */
            if (glyphEntry == startEntry)
            {
                fontStyle = TsFontStyle_copyHandle(layout->dis.fontStyle.pointer);
                startIndex = layout->dis.fontStyle.startIndex;
                endIndex = layout->dis.fontStyle.endIndex;
            }
            else
            {
                if (fontStyle != NULL)
                {
                    TsFontStyle_releaseHandle(fontStyle);
                }
                fontStyle = TsText_getInternalFontStyle(layout->source, sourceIndex, &startIndex, &endIndex);
            }

            /* Only start a new run if the new fontStyle has an edge layer AND the edge layer
             * should be drawn now (before or after the text layer depending on afterText argument.
             */
            if (TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DRAW_EDGE_LAYER))
            {
                TsBool metricAfterText = TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DRAW_EDGE_LAYER_AFTER_TEXT);
                if ((afterText &&  metricAfterText) || (!afterText &&  !metricAfterText))
                {
                    startRun = glyphEntry;
                }
            }
        }

        if (startRun != NULL)
        {
            if (TS_NOT_IN_RANGE(sourceIndex, colorStartIndex, colorEndIndex))
            {
                /* If numGlyphs is positive then this transition marks the end of a run,
                * so go ahead and draw the run.
                */
                if (numGlyphs > 0 &&  dc != NULL)
                {
                    (void)TsDC_drawGlyphs(dc, startRun, numGlyphs, fontStyle, TS_GLYPH_EDGE_LAYER,
                        color, lineOrigin->x, lineOrigin->y, &(layout->dis.interRect));
                    numGlyphs = 0;
                    startRun = glyphEntry;
                }

                color = TsText_getEdgeColor(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
            }
            numGlyphs++;
        }
    }

    if (numGlyphs > 0 &&  dc != NULL)
    {
        (void)TsDC_drawGlyphs(dc, startRun, numGlyphs, fontStyle, TS_GLYPH_EDGE_LAYER,
            color, lineOrigin->x, lineOrigin->y, &(layout->dis.interRect));
    }

    if (fontStyle != NULL)
    {
        TsFontStyle_releaseHandle(fontStyle);
    }

    return (TS_OK);
}

typedef TsLineStyle (*TsGetTextLineFunc)(TS_CONST TsText *, TsInt32,TsInt32 *,TsInt32 *);
typedef TsColor (*TsGetColorFunc)(TS_CONST TsText *,TsInt32,TsInt32 *,TsInt32 *);
typedef TsInt32 (*TsGetPositionFunc) (TS_CONST TsFontStyle *style, TS_CONST TsDisplayListLineEntry *lineEntry, TsInt32 thickness);


static TsInt32 getUnderlinePosition(TS_CONST TsFontStyle *fontStyle, TS_CONST TsDisplayListLineEntry *lineEntry,  TsInt32 thickness)
{
    TsFixed offset;

    TS_UNUSED_PARAMETER(thickness); /* lint */

    offset = lineEntry->baseline + TsFontStyle_getYbaselineOffset(fontStyle);

    return( TsFixed_round(offset) -
            TsFontStyle_getInt32Metric(fontStyle, TS_FONT_UNDERLINE_POSITION) );
}

static TsInt32 getStrikeoutPosition(TS_CONST TsFontStyle *fontStyle, TS_CONST TsDisplayListLineEntry *lineEntry, TsInt32 thickness)
{
    TsFixed offset;

    TS_UNUSED_PARAMETER(thickness); /* lint */

    offset = lineEntry->baseline + TsFontStyle_getYbaselineOffset(fontStyle);

    return( TsFixed_round(offset) -
            TsFontStyle_getInt32Metric(fontStyle, TS_FONT_STRIKEOUT_POSITION) );
}

static TsInt32 getOverlinePosition(TS_CONST TsFontStyle *fontStyle, TS_CONST TsDisplayListLineEntry *lineEntry, TsInt32 thickness)
{
    TS_UNUSED_PARAMETER(fontStyle); /* lint */

    return(lineEntry->top + thickness/2);
}



static void
drawTextLine(TS_CONST TsLayout *layout, TsTextLineMode mode, TS_CONST TsPoint *lineOrigin, TS_CONST TsDisplayListLineEntry *lineEntry,
                      TsDisplayListEntry *startEntry, TS_CONST TsDisplayListEntry *endEntry, TsDC *dc)
{
    TsBool fontStyleMode;
    TsBool subscript, prevSubscript;
    TsInt32 sourceIndex;
    TsInt32 startIndex, endIndex;
    TsInt32 colorStartIndex, colorEndIndex;
    TsInt32 lineStyleStartIndex, lineStyleEndIndex;
    TsInt32 y;
    TsInt32 xStart, xEnd;
    TsInt32 numGlyphs;
    TsFontStyle *fontStyle;
    TsDisplayListEntry *startRun, *glyphEntry;
    TsPen pen;
    TsGetTextLineFunc getTextLineFunc;
    TsGetColorFunc getColorFunc;
    TsGetPositionFunc getPositionFunc;
    TsFontMetric thicknessMode;
    TsFontMetric emphasisMode;

    /* Set up function pointers and fontStyle metrics based on the mode
     * argument (which can be underline/strikeout/overline in either text attribute
     * form or as an emphasis attribute - the latter sets fontStyleMode to TRUE.
     * The fontStyleMode modes have special handling in the code because we don't
     * look up the lineStyle in the text objecgt, instead we get it from the fontStyle.
     */
    switch (mode)
    {
    case TS_TEXT_LINE_MODE_UNDERLINE:
        fontStyleMode = FALSE;
        getTextLineFunc = TsText_getUnderline;
        getColorFunc = TsText_getUnderlineColor;
        getPositionFunc = getUnderlinePosition;
        thicknessMode = TS_FONT_UNDERLINE_THICKNESS;
        emphasisMode = TS_FONT_DO_UNDERLINE;
        break;
    case TS_TEXT_LINE_MODE_EMPHASIS_UNDERLINE:
        fontStyleMode = TRUE;
        getTextLineFunc = TsText_getUnderline;
        getColorFunc = TsText_getTextColor;
        getPositionFunc = getUnderlinePosition;
        thicknessMode = TS_FONT_UNDERLINE_THICKNESS;
        emphasisMode = TS_FONT_DO_UNDERLINE;
        break;
    case TS_TEXT_LINE_MODE_STRIKEOUT:
        fontStyleMode = FALSE;
        getTextLineFunc = TsText_getStrikeout;
        getColorFunc = TsText_getStrikeoutColor;
        getPositionFunc = getStrikeoutPosition;
        thicknessMode = TS_FONT_STRIKEOUT_THICKNESS;
        emphasisMode = TS_FONT_DO_STRIKEOUT;
        break;
    case TS_TEXT_LINE_MODE_EMPHASIS_STRIKEOUT:
        fontStyleMode = TRUE;
        getTextLineFunc = TsText_getStrikeout;
        getColorFunc = TsText_getTextColor;
        getPositionFunc = getStrikeoutPosition;
        thicknessMode = TS_FONT_STRIKEOUT_THICKNESS;
        emphasisMode = TS_FONT_DO_STRIKEOUT;
        break;
    case TS_TEXT_LINE_MODE_OVERLINE:
        fontStyleMode = FALSE;
        getTextLineFunc = TsText_getOverline;
        getColorFunc = TsText_getOverlineColor;
        getPositionFunc = getOverlinePosition;
        thicknessMode = TS_FONT_OVERLINE_THICKNESS;
        emphasisMode = TS_FONT_DO_OVERLINE;
        break;
    case TS_TEXT_LINE_MODE_EMPHASIS_OVERLINE:
        fontStyleMode = TRUE;
        getTextLineFunc = TsText_getOverline;
        getColorFunc = TsText_getTextColor;
        getPositionFunc = getOverlinePosition;
        thicknessMode = TS_FONT_OVERLINE_THICKNESS;
        emphasisMode = TS_FONT_DO_OVERLINE;
        break;
    default:
        return;
    }

    lineStyleStartIndex = lineStyleEndIndex = colorStartIndex =
    xStart = xEnd = colorEndIndex = TS_INT32_MIN;
    startRun = NULL;
    numGlyphs = 0;
    pen.color = TS_COLOR_BLACK;

    fontStyle = TsFontStyle_copyHandle(layout->dis.fontStyle.pointer);
    startIndex = layout->dis.fontStyle.startIndex;
    endIndex = layout->dis.fontStyle.endIndex;
    subscript = TsFontStyle_getBoolMetric(fontStyle, TS_FONT_IS_SUBSCRIPT);
    pen.thickness = 0;
    y = TS_INT32_MIN;

    if (fontStyleMode)
    {
        pen.style = TS_LINE_SINGLE_SOLID;
        if (TsFontStyle_getBoolMetric(fontStyle, emphasisMode))
        {
            startRun = startEntry;
            pen.thickness = TsFontStyle_getInt32Metric(fontStyle, thicknessMode);
            y = lineOrigin->y + getPositionFunc(fontStyle, lineEntry, pen.thickness);
        }
    }
    else
    {
        pen.style = TS_LINE_NONE;
    }

    for (glyphEntry = startEntry; glyphEntry < endEntry; glyphEntry++)
    {
        sourceIndex = glyphEntry->sourceIndex;

        if ((glyphEntry->boundaryFlags & TS_TRAILING_WHITESPACE) == 0)
        {
            /* Check for transitions that occur due to a change in the text attribute,
            * which is abstracted by the call to getTextLineFunc.
            * If in fontStyleMode then skip this step because, in that case,
            * the fontStyle emphasis is used to determine line styles.
            */
            if (!fontStyleMode)
            {
                /* If a transition occurs then handle the state change:
                *  - if in a current run then draw the line and end the run
                *  - if current index indicates an active line attribute, start a new run
                */
                if (TS_NOT_IN_RANGE(sourceIndex, lineStyleStartIndex, lineStyleEndIndex))
                {
                    /* if in a run then draw the line and end the run */
                    if (numGlyphs > 0 && startRun != NULL)
                    {
                        xStart = lineOrigin->x + MIN(MAX(TsFixed_round(startRun->caretX), lineEntry->alignmentBox.x1), lineEntry->alignmentBox.x2);
                        xEnd   = lineOrigin->x + MIN(MAX(TsFixed_round(glyphEntry->caretX), lineEntry->alignmentBox.x1), lineEntry->alignmentBox.x2);
                        (void)TsDC_drawLine(dc, xStart, y, xEnd, y, &pen);
                        startRun = NULL;
                        numGlyphs = 0;
                    }

                    /* if current index indicates an active line attribute, start a new run */
                    pen.style = getTextLineFunc(layout->source, sourceIndex, &lineStyleStartIndex, &lineStyleEndIndex);
                    if (pen.style != TS_LINE_NONE)
                    {
                        startRun = glyphEntry;
                    }

                    pen.thickness = TsFontStyle_getInt32Metric(fontStyle, thicknessMode);
                    y = lineOrigin->y + getPositionFunc(fontStyle, lineEntry, pen.thickness);
                }
            }

            /* If in a run or in fontStyleMode then check for transitions that occur due
            * to a change in fontStyle. Update the line thickness and position based
            * on fontStyle parameters.
            */
            if (startRun != NULL || fontStyleMode)
            {
                if (TS_NOT_IN_RANGE(sourceIndex, startIndex, endIndex))
                {
                    if (fontStyle != NULL)
                    {
                        TsFontStyle_releaseHandle(fontStyle);
                    }
                    fontStyle = TsText_getInternalFontStyle(layout->source, sourceIndex, &startIndex, &endIndex);
                    prevSubscript = subscript;
                    subscript = TsFontStyle_getBoolMetric(fontStyle, TS_FONT_IS_SUBSCRIPT);

                    /* If there is a continous underline or overline across several fontStyles,
                     * the maximum (lowest) position and maximimum thickness in the contiguous line
                     * are accumulated and the line is drawn once the line ends.
                     *
                     * An exception to this rule: don't merge lines if drawing an udnerline and there
                     * is a change from or to subscript.
                     */
                    if  (((mode == TS_TEXT_LINE_MODE_UNDERLINE || mode == TS_TEXT_LINE_MODE_EMPHASIS_UNDERLINE)
                        && ((subscript && prevSubscript) || (!subscript && !prevSubscript))) ||
                        mode == TS_TEXT_LINE_MODE_OVERLINE ||
                        mode == TS_TEXT_LINE_MODE_EMPHASIS_OVERLINE)
                    {
                        TsLineStyle lineStyle;

                        if (fontStyleMode)
                            lineStyle = TsFontStyle_getBoolMetric(fontStyle, emphasisMode);
                        else
                            lineStyle = pen.style;


                        if (numGlyphs > 0 && startRun != NULL)
                        {
                             /* if in a run and starting a new run then merge runs, taking maximum thickness and position */
                            if (lineStyle != TS_LINE_NONE)
                            {
                                TsInt32 temp;

                                temp = TsFontStyle_getInt32Metric(fontStyle, thicknessMode);
                                pen.thickness = MAX(pen.thickness, temp);
                                temp = lineOrigin->y + getPositionFunc(fontStyle, lineEntry, pen.thickness);
                                y = MAX(y, temp);
                            }
                            /* if not starting a new run then draw the previous line */
                            else
                            {
                                xStart = lineOrigin->x + MIN(MAX(TsFixed_round(startRun->caretX), lineEntry->alignmentBox.x1), lineEntry->alignmentBox.x2);
                                xEnd   = lineOrigin->x + MIN(MAX(TsFixed_round(glyphEntry->caretX), lineEntry->alignmentBox.x1), lineEntry->alignmentBox.x2);
                                (void)TsDC_drawLine(dc, xStart, y, xEnd, y, &pen);
                                startRun = NULL;
                                numGlyphs = 0;
                                pen.thickness = 0;
                                y = TS_INT32_MIN;
                            }
                        }

                        pen.style = lineStyle;

                        if (startRun == NULL && pen.style != TS_LINE_NONE)
                        {
                            startRun = glyphEntry;
                            numGlyphs = 0;
                            pen.thickness = TsFontStyle_getInt32Metric(fontStyle, thicknessMode);
                            y = lineOrigin->y + getPositionFunc(fontStyle, lineEntry, pen.thickness);
                        }
                    }
                    else
                    {
                      /* if in a run then draw the line and end the run */
                        if (numGlyphs > 0 && startRun != NULL)
                        {
                            xStart = lineOrigin->x + MIN(MAX(TsFixed_round(startRun->caretX), lineEntry->alignmentBox.x1), lineEntry->alignmentBox.x2);
                            xEnd   = lineOrigin->x + MIN(MAX(TsFixed_round(glyphEntry->caretX), lineEntry->alignmentBox.x1), lineEntry->alignmentBox.x2);
                            (void)TsDC_drawLine(dc, xStart, y, xEnd, y, &pen);
                            startRun = NULL;
                            numGlyphs = 0;
                        }

                        if (fontStyleMode)
                        {
                            pen.style = TsFontStyle_getBoolMetric(fontStyle, emphasisMode);
                        }

                        if (startRun == NULL && pen.style != TS_LINE_NONE)
                        {
                            startRun = glyphEntry;
                            numGlyphs = 0;
                        }


                        pen.thickness = TsFontStyle_getInt32Metric(fontStyle, thicknessMode);
                        y = lineOrigin->y + getPositionFunc(fontStyle, lineEntry, pen.thickness);
                    }
                }

                /* Look for changes in line color. Note that a change in underline color will cause
                 * the line to be drawn, but it will retain the maximum line thickness and position
                 * for continued use, if the underine continues in a different color.
                 * This doesn't work perfectly: if the line that follows is thicker, or lower, the
                 * first line will be drawn without knowing that. So it will not accumulate the
                 * proper thickness and position. But that would be an unusual case. It is not
                 * clear exactly what the rule should be.
                 */
                if (startRun != NULL)
                {
                    if (TS_NOT_IN_RANGE(sourceIndex, colorStartIndex, colorEndIndex))
                    {
                        /* If numGlyphs is positive then this transition marks the end
                        * of a run, so go ahead and draw the run.
                        */
                        if (numGlyphs > 0)
                        {
                            xStart = lineOrigin->x + MIN(MAX(TsFixed_round(startRun->caretX), lineEntry->alignmentBox.x1), lineEntry->alignmentBox.x2);
                            xEnd   = lineOrigin->x + MIN(MAX(TsFixed_round(glyphEntry->caretX), lineEntry->alignmentBox.x1), lineEntry->alignmentBox.x2);
                            (void)TsDC_drawLine(dc, xStart, y, xEnd, y, &pen);
                            numGlyphs = 0;

                            if (pen.style != TS_LINE_NONE)
                                startRun = glyphEntry;
                            else
                                startRun = NULL;
                        }

                        /* If highlight mode is color mode, then selected text must have been drawn with
                         * highlight text color (refer TsLayout_displayLineAux). Hence in that case
                         * if line mode is dependent on text color then line color should also be
                         * highlight text color in order to follow text color.
                         * To check line mode we have used (mode >= TS_TEXT_LINE_MODE_EMPHASIS_STRIKEOUT) condition on the basis
                         * of current TsTextLineMode enum. But, if in future the enum is changed we should also change the
                         * condition accordingly.
                         */
                        if ((TsLayoutOptions_getHighlightMode(layout->options) == TS_HIGHLIGHT_COLOR_MODE) && 
                            (mode >= TS_TEXT_LINE_MODE_EMPHASIS_STRIKEOUT))
                        {
                            if (sourceIndex < layout->selectionMinSourceIndex)
                            {
                                pen.color = getColorFunc(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
                                colorEndIndex = MIN(colorEndIndex, layout->selectionMinSourceIndex - 1);
                            }
                            else if (sourceIndex < layout->selectionMaxSourceIndex)
                            {
                                pen.color = TsLayoutOptions_getHighlightTextColor(layout->options);
                                colorStartIndex = layout->selectionMinSourceIndex;
                                colorEndIndex = layout->selectionMaxSourceIndex - 1;
                            }
                            else
                            {
                                pen.color = getColorFunc(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
                                colorStartIndex = MAX(colorStartIndex, layout->selectionMaxSourceIndex);
                            }
                        }
                        else
                        {
                            pen.color = getColorFunc(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
                        }
                    }

                    numGlyphs++;
                }
            }
        }
    }

    /* Finish off any line that was started. In this case, the end of the line is the
     * right side of the advance box.
     */
    if (numGlyphs > 0 && startRun != NULL)
    {
        xStart = lineOrigin->x + MIN(MAX(TsFixed_round(startRun->caretX), lineEntry->alignmentBox.x1), lineEntry->alignmentBox.x2);
        (void)TsDC_drawLine(dc, xStart, y, lineOrigin->x + lineEntry->alignmentBox.x2, y, &pen);
    }

    if (fontStyle != NULL)
    {
        TsFontStyle_releaseHandle(fontStyle);
    }
}


#define TS_DRAW_EDGE_LAYER              0x01
#define TS_DRAW_EDGE_LAYER_AFTER_TEXT   0x02
#define TS_DRAW_FONT_OVERLINE           0x04
#define TS_DRAW_FONT_STRIKEOUT          0x08
#define TS_DRAW_FONT_UNDERLINE          0x0F


/* Check whether certain operations need to be done at all */
static TsInt32
getDrawFlags(TsLayout *layout, TsDisplayListEntry *startEntry, TS_CONST TsDisplayListEntry *endEntry, TsInt32 textLength)
{
    TsInt32 drawFlags;
    TsInt32 startIndex, endIndex;
    TsInt32 sourceIndex;
    TsFontStyle *fontStyle;
    TsDisplayListEntry *glyphEntry;

    drawFlags = 0;
    startIndex = endIndex = TS_INT32_MIN;
    fontStyle = NULL;

    for (glyphEntry = startEntry; glyphEntry < endEntry; glyphEntry++)
    {
        sourceIndex = glyphEntry->sourceIndex;

        if (TS_NOT_IN_RANGE(sourceIndex, startIndex, endIndex))
        {
            if (fontStyle != NULL)
            {
                TsFontStyle_releaseHandle(fontStyle);
            }
            fontStyle = TsText_getInternalFontStyle(layout->source, sourceIndex, &startIndex, &endIndex);

            /* Cache the first style - this saves time later */
            if (glyphEntry == startEntry)
            {
                layout->dis.fontStyle.pointer = TsFontStyle_copyHandle(fontStyle);
                layout->dis.fontStyle.startIndex = startIndex;
                layout->dis.fontStyle.endIndex = endIndex;
            }

            if (TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DRAW_EDGE_LAYER))
            {
                if (TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DRAW_EDGE_LAYER_AFTER_TEXT))
                {
                    TS_SET_FLAG(drawFlags, TS_DRAW_EDGE_LAYER_AFTER_TEXT);
                }
                else
                {
                    TS_SET_FLAG(drawFlags, TS_DRAW_EDGE_LAYER);
                }
            }

            if (!TS_GET_FLAG(drawFlags, TS_DRAW_FONT_OVERLINE) &&
                TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DO_OVERLINE))
            {
                TS_SET_FLAG(drawFlags, TS_DRAW_FONT_OVERLINE);
            }

            if (!TS_GET_FLAG(drawFlags, TS_DRAW_FONT_STRIKEOUT) &&
                TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DO_STRIKEOUT))
            {
                TS_SET_FLAG(drawFlags, TS_DRAW_FONT_STRIKEOUT);
            }

            if (!TS_GET_FLAG(drawFlags, TS_DRAW_FONT_UNDERLINE) &&
                TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DO_UNDERLINE))
            {
                TS_SET_FLAG(drawFlags, TS_DRAW_FONT_UNDERLINE);
            }
        }
        if (startIndex <=0 && endIndex >= textLength)
            break;
    }
    if (fontStyle != NULL)
    {
        TsFontStyle_releaseHandle(fontStyle);
    }

    return(drawFlags);
}

static TsResult
TsLayout_displayLineAux(TsLayout *layout, TsDC *dc, TsInt32 lineNumber, TsInt32 x, TsInt32 y)
{
    TsBool highlightFullLine;
    TsHighlightMode highlightMode;
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *glyphEntry, *startEntry, *endEntry;
    TsInt32 startIndex, endIndex;
    TsResult result;
    TsInt32 drawFlags;
    TsInt32 textLength;
    TsFontStyle *fontStyle;
    TsPoint lineOrigin;

    /* Return with error if display list lines doesn't exist */
    if (layout->displayListLines == NULL)
        return TS_ERR;

    /* Return with nothing to do if:
     *      line is entirely outside of clipping rectangle or,
     *      line length is 0 or,
     *      line has not been composed
     */
    lineEntry = layout->displayListLines + lineNumber;
    lineOrigin.x = lineEntry->relLineOrigin.x + x;
    lineOrigin.y = lineEntry->relLineOrigin.y + y;
    if (
         FALSE == getClipRect(lineEntry, &lineOrigin, dc, &layout->dis.interRect) ||
         lineEntry->lineLength <= 0 ||
         ((lineEntry->lineFlags & TS_LINE_COMPOSED) == 0)  )
    {
        return TS_OK;
    }

    /* Initialize some more values */
    lineEntry->lineFlags |= TS_LINE_DISPLAYED;
    result = TS_OK;
    startEntry = layout->displayList + lineEntry->glyphIndex;
    endEntry = startEntry + lineEntry->lineLength;
    textLength = TsText_length(layout->source);

    /* Get some locally computed flags that specify whether certain drawing steps are needed */
    drawFlags = getDrawFlags(layout, startEntry, endEntry, textLength);

    /* If some of the line might have a non-transparent background then draw it */
    if (TS_GET_FLAG(TsText_getProperties(layout->source), TS_TEXT_HAS_BACKGROUND_LAYER))
    {
        drawBackgroundLayer(layout, lineEntry, &lineOrigin, dc);
    }

    /* Set up highlight parameters for this line */
    highlightFullLine = FALSE;
    if ((layout->mark.sourceIndex == layout->point.sourceIndex) ||
        (layout->mark.sourceIndex == TS_INVALID_CARET || layout->point.sourceIndex == TS_INVALID_CARET))
    {
        highlightMode = TS_HIGHLIGHT_DISABLED;
    }
    else
    {
        highlightMode = TsLayoutOptions_getHighlightMode(layout->options);
        if (layout->mark.lineNumber < layout->point.lineNumber)
        {
            if ((lineNumber < layout->mark.lineNumber) || (lineNumber > layout->point.lineNumber))
                highlightMode = TS_HIGHLIGHT_DISABLED;
        }
        else
        {
            if ((lineNumber < layout->point.lineNumber) || (lineNumber > layout->mark.lineNumber))
                highlightMode = TS_HIGHLIGHT_DISABLED;
        }

        /* As in "highlightFullLine ==true" case of drawHighlight function, we handle all the cases so there is no need of below code */
        /*if (lineNumber == layout->mark.lineNumber || lineNumber == layout->point.lineNumber)
            highlightFullLine = FALSE;
        else
            highlightFullLine = TRUE;*/

        /* Changed condition from "layout->selectionMaxSourceIndex >= lineEntry->maxSourceIndex" to "layout->selectionMaxSourceIndex > lineEntry->maxSourceIndex" to fix issue:
         * WTL2028: "When 'Highlight to container width' option is set ON, WTLE do not allows to select a string of exact (n-1) characters from a string of n characters on the demo window" 
         * Suppose there are only 3 glyph in line, then lineEntry->maxSourceIndex will be 2 and user selected first 2 glyph then layout->selectionMaxSourceIndex will also be 2.
         * In that situation "layout->selectionMaxSourceIndex == lineEntry->maxSourceIndex" and highlightFullLine becomes TRUE
        */
        if (/*TsLayoutOptions_get(layout->options, TS_HIGHLIGHT_TO_CONTAINER_WIDTH) &&*/
            (layout->selectionMinSourceIndex <= lineEntry->minSourceIndex) &&
            (layout->selectionMaxSourceIndex > lineEntry->maxSourceIndex))
        {
            highlightFullLine = TRUE;
        }

        /* If some of the line is highlighted then call the function that draws highlight layer */
        if ((highlightMode == TS_HIGHLIGHT_COLOR_MODE) || (highlightMode == TS_HIGHLIGHT_MAINTAIN_TEXT_COLOR_MODE))
        {
            drawHighlight(layout, lineEntry, &lineOrigin, dc, highlightFullLine, highlightMode);
        }
    }

    /* If some of the line has edge layer to be drawn before text then draw it */
    if (TS_GET_FLAG(drawFlags, TS_DRAW_EDGE_LAYER))
    {
        drawEdgeLayer(layout, startEntry, endEntry, FALSE, &lineOrigin, dc);
    }

#ifdef TS_ENABLE_LAYOUT_MARKS
    /* paint any debugging marks that are turned on */
    drawLayoutMarks(layout, lineEntry, lineNumber, lineOrigin, dc);
#endif

    /* Draw the text layer */
    {
        TsColor color;
        TsInt32 colorStartIndex, colorEndIndex;
        TsInt32 sourceIndex;
        TsInt32 numGlyphs;
        TsDisplayListEntry *startRun;

        numGlyphs = 0;
        colorStartIndex = colorEndIndex = TS_INT32_MIN;
        sourceIndex = startEntry->sourceIndex;
        fontStyle = TsFontStyle_copyHandle(layout->dis.fontStyle.pointer);
        startIndex = layout->dis.fontStyle.startIndex;
        endIndex = layout->dis.fontStyle.endIndex;

        if ((highlightMode == TS_HIGHLIGHT_COLOR_MODE) || (highlightMode == TS_HIGHLIGHT_MAINTAIN_TEXT_COLOR_MODE ))
        {
            if (sourceIndex < layout->selectionMinSourceIndex)
            {
                color = TsText_getTextColor(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
                colorEndIndex = MIN(colorEndIndex, layout->selectionMinSourceIndex - 1);
            }
            else if (sourceIndex < layout->selectionMaxSourceIndex)
            {
                if (highlightMode == TS_HIGHLIGHT_MAINTAIN_TEXT_COLOR_MODE)
                {
                    color = TsText_getTextColor(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
                }
                else
                {
                    color = TsLayoutOptions_getHighlightTextColor(layout->options);
                    colorStartIndex = layout->selectionMinSourceIndex;
                    colorEndIndex = layout->selectionMaxSourceIndex - 1;
                }
            }
            else
            {
                color = TsText_getTextColor(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
                colorStartIndex = MAX(colorStartIndex, layout->selectionMaxSourceIndex);
            }
        }
        else
        {
            color = TsText_getTextColor(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
        }

        startRun = startEntry;
        for (glyphEntry = startEntry; glyphEntry < endEntry; glyphEntry++)
        {
            sourceIndex = glyphEntry->sourceIndex;

            if (TS_NOT_IN_RANGE(sourceIndex, startIndex, endIndex))
            {
                if (numGlyphs > 0 && dc != NULL)
                {
                    (void)TsDC_drawGlyphs(dc, startRun, numGlyphs, fontStyle, TS_GLYPH_TEXT_LAYER,
                        color, lineOrigin.x, lineOrigin.y, &(layout->dis.interRect));
                    startRun = glyphEntry;
                    numGlyphs = 0;
                }

                TsFontStyle_releaseHandle(fontStyle);
                fontStyle = TsText_getInternalFontStyle(layout->source, sourceIndex, &startIndex, &endIndex);
            }

            if (TS_NOT_IN_RANGE(sourceIndex, colorStartIndex, colorEndIndex))
            {
                if (numGlyphs > 0)
                {
                    (void)TsDC_drawGlyphs(dc, startRun, numGlyphs, fontStyle, TS_GLYPH_TEXT_LAYER,
                        color, lineOrigin.x, lineOrigin.y, &(layout->dis.interRect));
                    startRun = glyphEntry;
                    numGlyphs = 0;
                }

                if ((highlightMode == TS_HIGHLIGHT_COLOR_MODE) || (highlightMode == TS_HIGHLIGHT_MAINTAIN_TEXT_COLOR_MODE))
                {
                    if (sourceIndex < layout->selectionMinSourceIndex)
                    {
                        color = TsText_getTextColor(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
                        colorEndIndex = MIN(colorEndIndex, layout->selectionMinSourceIndex - 1);
                    }
                    else if (sourceIndex < layout->selectionMaxSourceIndex)
                    {
                        if(highlightMode == TS_HIGHLIGHT_MAINTAIN_TEXT_COLOR_MODE)
                        {
                            color = TsText_getTextColor(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
                        }
                        else
                        {
                            color = TsLayoutOptions_getHighlightTextColor(layout->options);
                            colorStartIndex = layout->selectionMinSourceIndex;
                            colorEndIndex = layout->selectionMaxSourceIndex - 1;
                        }
                    }
                    else
                    {
                        color = TsText_getTextColor(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
                        colorStartIndex = MAX(colorStartIndex, layout->selectionMaxSourceIndex);
                    }
                }
                else
                {
                    color = TsText_getTextColor(layout->source, sourceIndex, &colorStartIndex, &colorEndIndex);
                }
            }

            numGlyphs++;
        }

        if (numGlyphs > 0 && dc != NULL)
        {
            (void)TsDC_drawGlyphs(dc, startRun, numGlyphs, fontStyle, TS_GLYPH_TEXT_LAYER, color,
                                    lineOrigin.x, lineOrigin.y, &(layout->dis.interRect));
        }

        if (fontStyle != NULL)
        {
            TsFontStyle_releaseHandle(fontStyle);
        }
    }

    /* If some of the line has an edge layer of the type that should be drawn after text then draw it */
    if (TS_GET_FLAG(drawFlags, TS_DRAW_EDGE_LAYER_AFTER_TEXT))
    {
        drawEdgeLayer(layout, startEntry, endEntry, TRUE, &lineOrigin, dc);
    }

    /* Draw overline, strikeout and underline */
    {
        /* If the TsText has any part that is underlined then draw underlines based on
         * underline attribute settings in the text object. In that case, the fontStyle
         * emphasis attribute is ignored. If no part of the text object is underlined
         * then look at the emphasis setting (which was checked above). If any
         * emphasis indicates underlined text then draw underlines based on emphasis.
         */
        if (TsText_getUnderline(layout->source, 0, &startIndex, &endIndex) != TS_LINE_NONE ||
            startIndex > 0 || endIndex < textLength)
        {
            drawTextLine(layout, TS_TEXT_LINE_MODE_UNDERLINE, &lineOrigin, lineEntry, startEntry, endEntry, dc);
        }
        else if (TS_GET_FLAG(drawFlags, TS_DRAW_FONT_UNDERLINE))
        {
            drawTextLine(layout, TS_TEXT_LINE_MODE_EMPHASIS_UNDERLINE, &lineOrigin, lineEntry, startEntry, endEntry, dc);
        }

        /* If the TsText has any part that has strikeout then draw strikeouts based on
         * strikeout attribute settings in the text object. In that case, the fontStyle
         * emphasis attribute is ignored. If no part of the text object has strikeout
         * then look at the emphasis setting (which was checked above). If any
         * emphasis indicates strikeout text then draw strikeout based on emphasis.
         */
        if (TsText_getStrikeout(layout->source, 0, &startIndex, &endIndex) != TS_LINE_NONE ||
            startIndex > 0 || endIndex < textLength)
        {
            drawTextLine(layout, TS_TEXT_LINE_MODE_STRIKEOUT, &lineOrigin, lineEntry, startEntry, endEntry, dc);
        }
        else if (TS_GET_FLAG(drawFlags, TS_DRAW_FONT_STRIKEOUT))
        {
            drawTextLine(layout, TS_TEXT_LINE_MODE_EMPHASIS_STRIKEOUT, &lineOrigin, lineEntry, startEntry, endEntry, dc);
        }

        /* If the TsText has any part that has overline then draw overline based on
         * outline attribute settings in the text object. In that case, the fontStyle
         * emphasis attribute is ignored. If no part of the text object has overline
         * then look at the emphasis setting (which was checked above). If any
         * emphasis indicates overline text then draw overline based on emphasis.
         */
        if (TsText_getOverline(layout->source, 0, &startIndex, &endIndex) != TS_LINE_NONE ||
            startIndex > 0 || endIndex < textLength)
        {
            drawTextLine(layout, TS_TEXT_LINE_MODE_OVERLINE, &lineOrigin, lineEntry, startEntry, endEntry, dc);
        }
        else if (TS_GET_FLAG(drawFlags, TS_DRAW_FONT_OVERLINE))
        {
            drawTextLine(layout, TS_TEXT_LINE_MODE_EMPHASIS_OVERLINE, &lineOrigin, lineEntry, startEntry, endEntry, dc);
        }
    }

    /* Draw inline images */
    drawInlineImages(layout, startEntry, endEntry, &lineOrigin, dc);

    /* Draw the highlight in reverse video */
    if (highlightMode == TS_HIGHLIGHT_REVERSE_VIDEO_MODE)
    {
        drawHighlight(layout, lineEntry, &lineOrigin, dc, highlightFullLine,  highlightMode);
    }

    if (layout->dis.fontStyle.pointer != NULL)
    {
        TsFontStyle_releaseHandle(layout->dis.fontStyle.pointer);
    }

    return result;
}


static void
invalidateMarkPointAndCacheXCoordinates(TsLayout *layout)
{
    TsCaret_setInvalidCaretXcoords(&layout->mark);
    TsCaret_setInvalidCaretXcoords(&layout->point);
    TsCaret_setInvalidCaretXcoords(&layout->cache);
}


static TsInt32
getContainerIndex(TS_CONST TsLayout *layout, TsInt32 lineNumber)
{
    TsDisplayListLineEntry *lineEntry;

    lineEntry = layout->displayListLines + lineNumber;

    return lineEntry->containerIndex;
}

static TsResult
displayContainers(TsLayout *layout, TsDC *dc, TsInt32 layoutOriginX, TsInt32 layoutOriginY)
{
    TsInt32 lineNumber;
    TsInt32 containerIndex, prevContainerIndex;
    TsTextContainerMap *containerMap;
    TsResult result;
    TsPoint containerAbsOrigin;

    /* If dc is NULL then there is nothing to do */
    if(dc == NULL) return(TS_OK);

    /* If displayListLines hasn't been set and text is non-empty then return an error */
    if(layout->displayListLines == NULL)
    {
        if(layout->fullText.textInfoArrayLen == 0)
            return TS_OK;
        else
            return TS_ERR_DATA_HAS_NULL_PTR;
    }

    invalidateMarkPointAndCacheXCoordinates(layout);

    result = TS_OK;
    if (TsDynamicArray_length(&layout->containers) == 1)
    {
        /* Typically there is only one container - so provide "special" case handling
         * that avoids overhead of looping through containers and related math
         */
        containerIndex = getContainerIndex(layout, 0);
        containerMap = TsDynamicArray_element(&layout->containers, containerIndex);
        if (containerMap == NULL) return TS_ERR;
        containerAbsOrigin = containerMap->containerOrigin;
        containerAbsOrigin.x += layoutOriginX;
        containerAbsOrigin.y += layoutOriginY;
#ifdef TS_ENABLE_LAYOUT_MARKS
            if (layout->mode == TS_LAYOUT_MODE_CONTAINER_BASED)
                drawTextContainer(layout, dc, containerMap, &containerAbsOrigin);
#endif
        for (lineNumber = 0; lineNumber < layout->numLines; lineNumber++)
        {
            result = TsLayout_displayLineAux(layout, dc, lineNumber, containerAbsOrigin.x, containerAbsOrigin.y);
            TS_CHECK_RESULT(result);
        }
    }
    else /* multiple containers so loop through them */
    {
        containerAbsOrigin.x = 0;
        containerAbsOrigin.y = 0;

        prevContainerIndex = TS_INT32_MIN;  /* make undefined */

        for (lineNumber = 0; lineNumber < layout->numLines; lineNumber++)
        {
            containerIndex = getContainerIndex(layout, lineNumber);
            if(containerIndex != prevContainerIndex)
            {
                prevContainerIndex = containerIndex;

                containerMap = TsDynamicArray_element(&layout->containers, containerIndex);
                if (containerMap == NULL) return TS_ERR;

                containerAbsOrigin = containerMap->containerOrigin;
                containerAbsOrigin.x += layoutOriginX;
                containerAbsOrigin.y += layoutOriginY;
#ifdef TS_ENABLE_LAYOUT_MARKS
                if (layout->mode == TS_LAYOUT_MODE_CONTAINER_BASED)
                    drawTextContainer(layout, dc, containerMap, &containerAbsOrigin);
#endif
            }
            result = TsLayout_displayLineAux(layout, dc, lineNumber, containerAbsOrigin.x, containerAbsOrigin.y);
            TS_CHECK_RESULT(result);
        }
    }
    return result;
}


/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */


TsResult
TsLayout_highlightSelection(TS_CONST TsLayout *layout, TS_CONST TsDC *dc)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(dc);

    return TS_OK;
}

TsResult
TsLayout_displayString(TsLayout *layout, TsDC *dc, TsInt32 x, TsInt32 y, TS_CONST TsDrawGlyphParams *drawParams)
{
    TsInt32 start, end;
    TsFontStyle *fontStyle;
    TsPoint lineOrigin;
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *startEntry;
    TsDrawGlyphParams drawGlyphParams;
    TsHighlightMode highlightMode;

    /* Validate arguments and layout state */
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout)

    if(layout->mode != TS_LAYOUT_MODE_STRING_BASED)
        return(TS_ERR_INVALID_LAYOUT_MODE);

    /* If dc is NULL then there is nothing to do */
    if(dc == NULL) return(TS_OK);

    /* If displayListLines hasn't been set and text is non-empty then return an error */
    if(layout->displayListLines == NULL)
    {
        if(layout->fullText.textInfoArrayLen == 0)
            return TS_OK;
        else
            return TS_ERR_DATA_HAS_NULL_PTR;
    }

    lineEntry = layout->displayListLines;
    lineOrigin.x = lineEntry->relLineOrigin.x + x;
    lineOrigin.y = lineEntry->relLineOrigin.y + y;

   /* Return with nothing to do if:
     *      line is entirely outside of clipping rectangle or,
     *      line length is 0 or,
     *      line has not been composed
     */
    if (
         FALSE == getClipRect(lineEntry, &lineOrigin, dc, &layout->dis.interRect) ||
         lineEntry->lineLength <= 0 ||
         ((lineEntry->lineFlags & TS_LINE_COMPOSED) == 0)  )
    {
        return TS_OK;
    }

    /* Initialize some values */
    lineEntry->lineFlags |= TS_LINE_DISPLAYED;

    /* Find the source index corresponding with the zeroth position in display list */
    startEntry = layout->displayList + lineEntry->glyphIndex;

    /* If needed, assign default drawParams, or use the ones passed in */
    if(drawParams == NULL)
    {
        TsDrawGlyphParams_init(&drawGlyphParams);
    }
    else
    {
        drawGlyphParams = *drawParams;
    }

    /* Get the one and only fontStyle */
    fontStyle = TsText_getFontStyle(layout->source, 0, &start, &end);
    if (fontStyle == NULL)
        return(TS_ERR);

    if(TsFontStyle_isCFRfontStyle(fontStyle))
    {
        TsFontStyle_releaseHandle(fontStyle);

        TsText_setBackgroundColor(layout->source, drawGlyphParams.backgroundColor, TS_START_OF_TEXT, TS_END_OF_TEXT);
        TsText_setEdgeColor(layout->source, drawGlyphParams.edgeColor, TS_START_OF_TEXT, TS_END_OF_TEXT);
        TsText_setShadowColor(layout->source, drawGlyphParams.shadowColor, TS_START_OF_TEXT, TS_END_OF_TEXT);
        TsText_setTextColor(layout->source, drawGlyphParams.textColor, TS_START_OF_TEXT, TS_END_OF_TEXT);

        return TsLayout_displayLine(layout, dc, x, y, 0);
    }

    /* Draw background layer */
    if (drawGlyphParams.backgroundColor != TS_COLOR_TRANSPARENT)
    {
        drawStringBackgroundLayer(layout, lineEntry, &lineOrigin,
                    drawGlyphParams.backgroundColor, dc);
    }

    /* Set up highlight parameters  */
    if ((layout->mark.sourceIndex == layout->point.sourceIndex) ||
        (layout->mark.sourceIndex == TS_INVALID_CARET || layout->point.sourceIndex == TS_INVALID_CARET))
    {
        highlightMode = TS_HIGHLIGHT_DISABLED;
    }
    else
    {
        /* Draw highlight's background color if in color mode */
        highlightMode = TsLayoutOptions_getHighlightMode(layout->options);
        if (highlightMode == TS_HIGHLIGHT_COLOR_MODE)
        {
            drawHighlight(layout, lineEntry, &lineOrigin, dc, TRUE, highlightMode);
        }
    }

#ifdef TS_ENABLE_LAYOUT_MARKS
    /* paint any debugging marks that are turned on */
    drawLayoutMarks(layout, lineEntry, 0, lineOrigin, dc);
#endif

    /* Draw edge and text glyph layers */
    if (!TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DRAW_EDGE_LAYER))
    {
        TsDC_drawGlyphs(dc, startEntry, lineEntry->lineLength, fontStyle, TS_GLYPH_TEXT_LAYER,
            drawGlyphParams.textColor, lineOrigin.x, lineOrigin.y, &(layout->dis.interRect));
    }
    else
    {
        if (TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DRAW_EDGE_LAYER_AFTER_TEXT))
        {
            TsDC_drawGlyphs(dc, startEntry, lineEntry->lineLength, fontStyle, TS_GLYPH_TEXT_LAYER,
                drawGlyphParams.textColor, lineOrigin.x, lineOrigin.y, &(layout->dis.interRect));

            TsDC_drawGlyphs(dc, startEntry, lineEntry->lineLength, fontStyle, TS_GLYPH_EDGE_LAYER,
                drawGlyphParams.edgeColor, lineOrigin.x, lineOrigin.y, &(layout->dis.interRect));
        }
        else
        {
            TsDC_drawGlyphs(dc, startEntry, lineEntry->lineLength, fontStyle, TS_GLYPH_EDGE_LAYER,
                drawGlyphParams.edgeColor, lineOrigin.x, lineOrigin.y, &(layout->dis.interRect));

            TsDC_drawGlyphs(dc, startEntry, lineEntry->lineLength, fontStyle, TS_GLYPH_TEXT_LAYER,
                drawGlyphParams.textColor, lineOrigin.x, lineOrigin.y, &(layout->dis.interRect));
        }
    }

    /* Draw overline */
    if (TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DO_OVERLINE))
    {
        TsPen pen;
        TsInt32 lineY;
        pen.color = drawGlyphParams.textColor;
        pen.style = TS_LINE_SINGLE_SOLID;
        pen.thickness = TsFontStyle_getInt32Metric(fontStyle, TS_FONT_OVERLINE_THICKNESS);
        lineY = lineOrigin.y  + TsFixed_round(lineEntry->top) + pen.thickness/2;
        TsDC_drawLine(dc, lineOrigin.x, lineY, lineOrigin.x + lineEntry->alignmentBox.x2, lineY, &pen);
    }

    /* Draw strikeout */
    if (TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DO_STRIKEOUT))
    {
        TsPen pen;
        TsInt32 lineY;
        pen.color = drawGlyphParams.textColor;
        pen.style = TS_LINE_SINGLE_SOLID;
        pen.thickness = TsFontStyle_getInt32Metric(fontStyle, TS_FONT_STRIKEOUT_THICKNESS);
        lineY = lineOrigin.y  + TsFixed_round(lineEntry->baseline) -
                TsFontStyle_getInt32Metric(fontStyle, TS_FONT_STRIKEOUT_POSITION);
        TsDC_drawLine(dc, lineOrigin.x, lineY, lineOrigin.x + lineEntry->alignmentBox.x2, lineY, &pen);
    }

    /* Draw underline */
    if (TsFontStyle_getBoolMetric(fontStyle, TS_FONT_DO_UNDERLINE))
    {
        TsPen pen;
        TsInt32 lineY;
        pen.color = drawGlyphParams.textColor;
        pen.style = TS_LINE_SINGLE_SOLID;
        pen.thickness = TsFontStyle_getInt32Metric(fontStyle, TS_FONT_UNDERLINE_THICKNESS);
        lineY = lineOrigin.y  + TsFixed_round(lineEntry->baseline) -
                TsFontStyle_getInt32Metric(fontStyle, TS_FONT_UNDERLINE_POSITION);
        TsDC_drawLine(dc, lineOrigin.x, lineY, lineOrigin.x + lineEntry->alignmentBox.x2, lineY, &pen);
    }

    /* Draw inline images */
    drawInlineImages(layout, startEntry, startEntry + lineEntry->lineLength, &lineOrigin, dc);

    /* Draw the highlight in reverse video, if applicable */
    if (highlightMode == TS_HIGHLIGHT_REVERSE_VIDEO_MODE)
    {
        drawHighlight(layout, lineEntry, &lineOrigin, dc, TRUE,  highlightMode);
    }

    /* Release the one and only fontStyle */
    TsFontStyle_releaseHandle(fontStyle);

    return(TS_OK);
}

TsResult
TsLayout_displayLine(TsLayout *layout, TsDC *dc, TsInt32 originX, TsInt32 originY, TsInt32 lineNumber)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    /* CFR support in String Based requires call to this function. */
    if((layout->mode != TS_LAYOUT_MODE_LINE_BASED) && ((layout->mode != TS_LAYOUT_MODE_STRING_BASED) || (!TS_GET_FLAG(layout->properties, TS_LAYOUT_HAS_CFR_FONTSTYLE))))
        return(TS_ERR_INVALID_LAYOUT_MODE);

    if(lineNumber < 0  || lineNumber >= layout->numLines)
        return(TS_ERR_ARGUMENT_OUT_OF_RANGE);

    invalidateMarkPointAndCacheXCoordinates(layout);

    return(TsLayout_displayLineAux(layout, dc, lineNumber, originX, originY/*, NULL*/));
}


TsResult
TsLayout_displayContainers(TsLayout *layout, TsDC *dc, TsInt32 originX, TsInt32 originY)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    if(layout->mode != TS_LAYOUT_MODE_CONTAINER_BASED)
        return(TS_ERR_INVALID_LAYOUT_MODE);

    return(displayContainers(layout, dc, originX, originY));
}


TsResult
TsLayout_display(TsLayout *layout, TsDC *dc, TsInt32 originX, TsInt32 originY)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);

    if(layout->mode != TS_LAYOUT_MODE_BLOCK_BASED)
        return(TS_ERR_INVALID_LAYOUT_MODE);

    return(displayContainers(layout, dc, originX, originY));
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
