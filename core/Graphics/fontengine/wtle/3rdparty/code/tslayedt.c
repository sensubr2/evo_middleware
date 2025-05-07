/*****************************************************************************
 *
 *  tslayedt.c  - Implementation of TsLayout functions related to editing
 *
 *  Copyright (C) 2005, 2007, 2009, 2011, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "tslayout.h"
#include "pvlayout.h"
#include "tstext.h"
#include "tsmem.h"

/* #define POSITION_DEBUGGING */ /* outputs data in TsLayout_getValidPosition */
#undef TS_CURSOR_NO_CACHE_CHECK  /* used for debugging cursor motion */

/* Macros that return the x,y coordinates of a line's advance box relative to the layout */
#define TS_ADVANCE_BOX_X1(lineEntry) (lineEntry->absLineOrigin.x + lineEntry->advanceBox.x1)
#define TS_ADVANCE_BOX_X2(lineEntry) (lineEntry->absLineOrigin.x + lineEntry->advanceBox.x2)
#define TS_ADVANCE_BOX_Y1(lineEntry) (lineEntry->absLineOrigin.y + lineEntry->advanceBox.y1)
#define TS_ADVANCE_BOX_Y2(lineEntry) (lineEntry->absLineOrigin.y + lineEntry->advanceBox.y2)

/* Convenience macro that returns whether a layout is empty */
#define TsLayout_isEmpty(layout) ((layout->numLines <= 0) ? TRUE : FALSE)


/*  Helper functions */
static void initCaretInfo(TsCaretInfo *info);
static void setCaretInfoFlags(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret, TS_CONST TsFontStyle *style, TsCaretInfo* info);
static TsBool motionCouldLandOnTrailingEdge(TsCaretPosition type);
static TsInt32 skipTrailingWhiteSpaceNOPsOnLeftIfFirstGlyphLTR(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret);
static TsResult moveToStartOfCurrGraphemeCluster(TS_CONST TsLayout *layout, TsCaret *mark);
static TsInt32 graphemeSize(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret);
static TsBool caret_isTrailingRTLWhitespaceNOP(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret);

/* Caret Setting functions (these are declared in pvlayout.h) */
/* void TsCaret_setInvalidCaret(TsCaret *caret);
   void TsCaret_setInvalidCaretPreserveSourceIndex(TsCaret *caret);
   void TsCaret_setInvalidCaretXcoords(TsCaret *caret);
   TsResult TsCaret_setXCoordBasedOnGlyphIndex(TsLayout *layout, TsCaret *caret);
   void TsCaret_setSourceIndexBasedOnGlyphIndex(TsLayout *layout, TsCaret *caret);
   TsResult TsLayout_setCaretLogical(TsLayout *layout, TsCaret *caret); */
static void getLineAndGlyphIndexGivenSourceIndex(TS_CONST TsLayout *layout, TsInt32 sourceIndex, TsInt32 *lineNumber, TsInt32 *glyphIndex);

/* Caret accessor functions */
static TsBool caret_isEqual(TS_CONST TsCaret *mark, TS_CONST TsCaret *point);
static TsUInt16 caret_getBoundaryFlags(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret);
static TsBool caret_isRTL(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret);

/* Functions that move a caret to the previous or next glyph */
static TsResult moveToPrevNextLogicalOrder(TS_CONST TsLayout *layout, TsCaret *caret, TsBool previous); /* helper */
static TsResult TsCaret_setToPrevLogicalGlyph(TS_CONST TsLayout *layout, TsCaret *caret);
/* TsResult TsCaret_setToNextLogicalGlyph(TsLayout *layout, TsCaret *caret); (declared in pvlayout.h) */
static TsResult getPrevVisualIndex(TS_CONST TsLayout *layout, TsCaret *caret);
static TsResult getNextVisualIndex(TS_CONST TsLayout *layout, TsCaret *caret);
static TsResult getIndexofGraphemeToLeft(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 glyphIndex,
                        TsInt32 sourceIndex, TsInt32 edge, TsBool actual, TsInt32 *resultIndex, TsInt32 *resultOffset);
static TsResult getIndexofGraphemeToRight(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 glyphIndex,
                        TsInt32 sourceIndex, TsInt32 edge, TsBool actual, TsInt32 *resultIndex, TsInt32 *resultOffset);

/* Functions for moving/setting caret to beginning or end of a line */
static TsInt32 getGlyphIndexForLowestLogicalOrderOnLine(TS_CONST TsLayout *layout, TS_CONST TsDisplayListLineEntry *lineEntry);
static TsInt32 getGlyphIndexForHighestLogicalOrderOnLine(TS_CONST TsLayout *layout, TS_CONST TsDisplayListLineEntry *lineEntry);
static TsResult getInfoForGraphemeAtBeginningOfLine(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsCaretPosition type,
                                                    TsInt32 *resultIndex, TsInt32 *resultOffset);
static TsResult getInfoForGraphemeAtEndOfLine(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsCaretPosition type,
                                              TsInt32 *resultIndex, TsInt32 *resultOffset);

/* Functions for moving caret to previous/next flag */
static TsResult nextLogicalFlag(TS_CONST TsLayout *layout, TsCaret *mark, TsUInt16 flag);
static TsResult prevLogicalFlag(TS_CONST TsLayout *layout, TsCaret *mark, TsUInt16 flag);
static TsResult nextVisualFlag(TS_CONST TsLayout *layout, TsCaret *mark, TsUInt16 flag);
static TsResult prevVisualFlag(TS_CONST TsLayout *layout, TsCaret *mark, TsUInt16 flag);

/* Functions relating to up/down arrowing */
static void getInfoGivenLineAndX(TS_CONST TsLayout *layout, TS_CONST TsDisplayListLineEntry *lineEntry, TsInt32 x,
                                 TsInt32 *glyphIndex, TsInt32 *sourceIndex, TsInt32 *offset);
static TsResult internalArrowUp(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 axis,
                                                   TsInt32 *sourceIndex, TsInt32 *offset);
static TsResult internalArrowDown(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 axis,
                                                    TsInt32 *sourceIndex, TsInt32 *offset);
static TsDisplayListLineEntry * findLineAbove(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 x);
static TsDisplayListLineEntry * findLineBelow(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 x);


/*****************************************************************************
 *
 * Helper functions
 *
 *****************************************************************************/

#if defined POSITION_DEBUGGING
static void
printMotionType(TsCaretPosition motionType)
{
    switch(motionType)
    {
        case TS_NEXT_LOGICAL_GRAPHEME:      TS_PRINTF(("TS_NEXT_LOGICAL_GRAPHEME")); break;
        case TS_GRAPHEME_TO_RIGHT:          TS_PRINTF(("TS_GRAPHEME_TO_RIGHT")); break;
        case TS_PREVIOUS_LOGICAL_GRAPHEME:  TS_PRINTF(("TS_PREVIOUS_LOGICAL_GRAPHEME")); break;
        case TS_GRAPHEME_TO_LEFT:           TS_PRINTF(("TS_GRAPHEME_TO_LEFT")); break;
        case TS_NEXT_LOGICAL_WORD:          TS_PRINTF(("TS_NEXT_LOGICAL_WORD")); break;
        case TS_WORD_TO_RIGHT:              TS_PRINTF(("TS_WORD_TO_RIGHT")); break;
        case TS_PREVIOUS_LOGICAL_WORD:      TS_PRINTF(("TS_PREVIOUS_LOGICAL_WORD")); break;
        case TS_WORD_TO_LEFT:               TS_PRINTF(("TS_WORD_TO_LEFT")); break;
        case TS_NEXT_LOGICAL_LINE_BREAK:    TS_PRINTF(("TS_NEXT_LOGICAL_LINE_BREAK")); break;
        case TS_LINE_BREAK_TO_RIGHT:        TS_PRINTF(("TS_LINE_BREAK_TO_RIGHT")); break;
        case TS_PREVIOUS_LOGICAL_LINE_BREAK:TS_PRINTF(("TS_PREVIOUS_LOGICAL_LINE_BREAK")); break;
        case TS_LINE_BREAK_TO_LEFT:         TS_PRINTF(("TS_LINE_BREAK_TO_LEFT")); break;
        case TS_NEXT_LINE:                  TS_PRINTF(("TS_NEXT_LINE")); break;
        case TS_PREVIOUS_LINE:              TS_PRINTF(("TS_PREVIOUS_LINE")); break;
        case TS_BEGIN_TEXT:                 TS_PRINTF(("TS_BEGIN_TEXT")); break;
        case TS_END_TEXT:                   TS_PRINTF(("TS_END_TEXT")); break;
        case TS_BEGIN_LINE:                 TS_PRINTF(("TS_BEGIN_LINE")); break;
        case TS_LEFT_SIDE_OF_LINE:          TS_PRINTF(("TS_LEFT_SIDE_OF_LINE")); break;
        case TS_END_LINE:                   TS_PRINTF(("TS_END_LINE")); break;
        case TS_RIGHT_SIDE_OF_LINE:         TS_PRINTF(("TS_RIGHT_SIDE_OF_LINE")); break;
        default:                            TS_PRINTF(("UNKNOWN")); break;
    }
}
#endif

static void
initCaretInfo(TsCaretInfo *info)
{
    TS_MEMSET(info, 0, sizeof(TsCaretInfo));

    /* default values in case of error (all others members are set to zero above) */
    info->direction = TS_LTR_DIRECTION;
    info->caretAscender = TsFixed_init(21);
    info->caretDescender = TsFixed_init(9);
    info->width = 2;
}

static void
setCaretInfoFlags(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret, TS_CONST TsFontStyle *style, TsCaretInfo* info)
{
    if (NULL != style)
    {
        if (TsFontStyle_getBoolMetric(style, TS_FONT_IS_SUPERSCRIPT))
            info->flags |= TS_CARET_FLAG_SUPERSCRIPT;
        else if (TsFontStyle_getBoolMetric(style, TS_FONT_IS_SUBSCRIPT))
            info->flags |= TS_CARET_FLAG_SUBSCRIPT;

        if (TsFontStyle_getBoolMetric(style, TS_FONT_IS_ITALIC))
        {
            info->flags |= TS_CARET_FLAG_ITALIC;
            info->angle = TsFontStyle_getFixedMetric(style, TS_FONT_ITALIC_ANGLE);
        }

        if (TsFontStyle_getBoolMetric(style, TS_FONT_IS_BOLD))
            info->flags |= TS_CARET_FLAG_BOLD;
    }

    if (caret->glyphIndex != TS_INVALID_CARET)
    {
        TsResult result;
        TsInt32 index, resultIndex, resultOffset;
        TsDisplayListEntry *glyphEntry;
        TsDisplayListLineEntry *lineEntry;

        index = caret->glyphIndex;
        lineEntry = layout->displayListLines + caret->lineNumber;
        glyphEntry = layout->displayList + lineEntry->glyphIndex + index;

        /* see if the character at the index is non-visible */
        if ((caret->sourceIndex <= layout->maxSourceIndex) && (index < lineEntry->lineLength))
        {
            TsUInt32 c;

            if (glyphEntry->glyphID == TsGlyphID_NOP)
            {
                if (index == lineEntry->lineLength-1)
                {
                    if (TsFixed_init(TS_ADVANCE_BOX_X2(lineEntry)) - glyphEntry->glyphX == 0)
                        info->flags |= TS_CARET_FLAG_NON_VISIBLE;
                }
                else
                {
                    if (((glyphEntry->boundaryFlags & TS_GRAPHEME_END) != 0) && (glyphEntry+1)->glyphX - glyphEntry->glyphX == 0)
                        info->flags |= TS_CARET_FLAG_NON_VISIBLE;
                }
            }

            c = TsText_getChar(layout->source, glyphEntry->sourceIndex);
            if (TsUnicode_isWhitespace(c))
            {
                info->flags |= TS_CARET_FLAG_WHITESPACE;
            }
        }

        /* determine the line begin / end flags */
        if (index == getGlyphIndexForLowestLogicalOrderOnLine(layout, lineEntry))
            info->flags |= TS_CARET_FLAG_BEGIN_LINE;
        if (index == getGlyphIndexForHighestLogicalOrderOnLine(layout, lineEntry))
            info->flags |= TS_CARET_FLAG_END_LINE;

        result = getInfoForGraphemeAtBeginningOfLine(layout, caret->lineNumber, TS_LEFT_SIDE_OF_LINE, &resultIndex, &resultOffset);
        if ((TS_OK == result) && (caret->sourceIndex == resultIndex))
            info->flags |= TS_CARET_FLAG_LEFT_SIDE_OF_LINE;

        result = getInfoForGraphemeAtEndOfLine(layout, caret->lineNumber, TS_RIGHT_SIDE_OF_LINE, &resultIndex, &resultOffset);
        if ((TS_OK == result) && (caret->sourceIndex == resultIndex))
            info->flags |= TS_CARET_FLAG_RIGHT_SIDE_OF_LINE;
    }
}

static TsBool
motionCouldLandOnTrailingEdge(TsCaretPosition type)
{
    if ((type == TS_NEXT_LOGICAL_GRAPHEME) || (type == TS_PREVIOUS_LOGICAL_GRAPHEME) ||
        (type == TS_NEXT_LOGICAL_WORD) || (type == TS_PREVIOUS_LOGICAL_WORD) ||
        (type == TS_NEXT_LOGICAL_LINE_BREAK) || (type == TS_PREVIOUS_LOGICAL_LINE_BREAK) ||
        (type == TS_WORD_TO_RIGHT) || (type == TS_WORD_TO_LEFT) ||
        (type == TS_LINE_BREAK_TO_RIGHT) || (type == TS_LINE_BREAK_TO_LEFT) ||
        (type == TS_MOVE_TO_GRAPHEME_START))
    {
        return (FALSE);
    }

    return (TRUE);
}

static TsInt32
skipTrailingWhiteSpaceNOPsOnLeftIfFirstGlyphLTR(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret)
{
    TsInt32 currGlyphIndex;
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *currGlyph;
    TsInt32 glyphIndex;
    TsBool  foundFirstGrapheme;

    lineEntry = layout->displayListLines + caret->lineNumber;
    currGlyph = layout->displayList + lineEntry->glyphIndex;

    glyphIndex = 0;
    foundFirstGrapheme = FALSE;
    for (currGlyphIndex = 0; currGlyphIndex < lineEntry->lineLength; currGlyphIndex++, currGlyph++)
    {
        if ((currGlyph->boundaryFlags & TS_GRAPHEME_START) != 0)
        {
            if (!foundFirstGrapheme)
            {
                foundFirstGrapheme = TRUE;
                glyphIndex = currGlyphIndex;
            }
            if (currGlyph->glyphID != TsGlyphID_NOP)
            {
                if ((currGlyph->boundaryFlags & TS_RTL_GLYPH) == 0)
                    glyphIndex = currGlyphIndex;
                break;
            }
        }
    }

    return glyphIndex;
}

static TsResult
moveToStartOfCurrGraphemeCluster(TS_CONST TsLayout *layout, TsCaret *mark)
{
    TsResult result;
    TsCaret prevMark;

    /* if at end of text, we're done */
    if (mark->sourceIndex <= layout->maxSourceIndex)
    {
        /* if not already on a grapheme start, OK to back up */
        if ((caret_getBoundaryFlags(layout, mark) & TS_GRAPHEME_START) == 0)
        {
            /* keep going backward until you have reached a grapheme start */
            do
            {
                prevMark = *mark;
                result = TsCaret_setToPrevLogicalGlyph(layout, mark);
                if ((caret_getBoundaryFlags(layout, mark) & TS_GRAPHEME_START) != 0)
                {
                    break;
                }
            } while ((result == TS_OK) && (!caret_isEqual(mark, &prevMark)));
        }
    }
    return (TS_OK);
}

static TsInt32
graphemeSize(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret)
{
    TsCaret nextLogicalCaret;

    if (caret->sourceIndex == layout->maxSourceIndexUsed + 1)
        return 0;

    nextLogicalCaret = *caret;
    if (TS_OK == nextLogicalFlag(layout, &nextLogicalCaret, TS_GRAPHEME_START))
        return (nextLogicalCaret.sourceIndex - caret->sourceIndex);

    return 0;
}

static TsBool
caret_isTrailingRTLWhitespaceNOP(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret)
{
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *glyphEntry;
    TsBool isNOP;
    TsBool isTrailingWhiteSpace;
    TsBool isRTL;

    lineEntry = layout->displayListLines + caret->lineNumber;
    glyphEntry = layout->displayList + lineEntry->glyphIndex + caret->glyphIndex;

    isNOP = (TsBool)(glyphEntry->glyphID == TsGlyphID_NOP);
    isTrailingWhiteSpace = (TsBool)((glyphEntry->boundaryFlags & TS_TRAILING_WHITESPACE) != 0);
    isRTL = (TsBool)((glyphEntry->boundaryFlags & TS_RTL_GLYPH) != 0);

    return (isNOP && isTrailingWhiteSpace && isRTL);
}


/*****************************************************************************
 *
 * Caret Setting functions
 *
 *****************************************************************************/

void
TsCaret_setInvalidCaret(TsCaret *caret)
{
    caret->lineNumber = 0;
    caret->glyphIndex = TS_INVALID_CARET;
    caret->x_lead = TS_INVALID_CARET_X;
    caret->x_lag = TS_INVALID_CARET_X;
    caret->sourceIndex = TS_INVALID_CARET;
}

void
TsCaret_setInvalidCaretPreserveSourceIndex(TsCaret *caret)
{
    TsInt32 sourceIndex;

    sourceIndex = caret->sourceIndex;
    TsCaret_setInvalidCaret(caret);
    caret->sourceIndex = sourceIndex;
}

void
TsCaret_setInvalidCaretXcoords(TsCaret *caret)
{
    caret->x_lead = TS_INVALID_CARET_X;
    caret->x_lag = TS_INVALID_CARET_X;
}

TsResult
TsCaret_setXCoordBasedOnGlyphIndex(TS_CONST TsLayout *layout, TsCaret *caret)
{
    TsDisplayListLineEntry *lineEntry;

    if (caret->lineNumber > layout->numLines-1)
    {
        TS_ASSERT(0);
        return TS_ERR;
    }

    lineEntry = layout->displayListLines + caret->lineNumber;

    if (caret->glyphIndex == lineEntry->lineLength)
    {
        if (TS_IS_ODD(lineEntry->bidiBaseLevel))
        {
            /* if we're in an RTL paragraph,
               then move caret to left-most side of box. */
            caret->x_lead = TS_ADVANCE_BOX_X1(lineEntry);
            caret->x_lag = TS_ADVANCE_BOX_X1(lineEntry);
        }
        else
        {
            /* else, move caret to right-most side of box */
            caret->x_lead = TS_ADVANCE_BOX_X2(lineEntry);
            caret->x_lag = TS_ADVANCE_BOX_X2(lineEntry);
        }
    }
    else
    {
        TsCaret c;
        TsResult result;
        TsDisplayListEntry *glyphEntry;
        TsInt32 *left, *right;
        TsInt32 initSource;

        c = *caret;
        glyphEntry = layout->displayList + lineEntry->glyphIndex + caret->glyphIndex;
        initSource = glyphEntry->sourceIndex;

        /* set pointers to receive the values of the left/right hand side of the glyph
           based on the directionality of the glyph */
        if ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0)
        {
            /* LTR glyph */
            left = &caret->x_lead;
            right = &caret->x_lag;
        }
        else
        {
            /* RTL glyph */
            left = &caret->x_lag;
            right = &caret->x_lead;
        }

        /* set the initial values of the left/right side of the glyph. For most cases,
           the left value will remain unchanged and the right value will be updated below */
        *left = lineEntry->absLineOrigin.x + TsFixed_round(glyphEntry->caretX);
        *right = TS_ADVANCE_BOX_X2(lineEntry);

        /* code to handle the case where the glyph is RTL and not a grapheme end and is
           part of the leftmost grapheme. This would happen for example when there
           is a soft hyphen at the left side of a RTL line. */
        if (((glyphEntry->boundaryFlags & TS_RTL_GLYPH) != 0) &&
            ((glyphEntry->boundaryFlags & TS_GRAPHEME_END) == 0))
        {
            do
            {
                glyphEntry--;
                c.glyphIndex--;
            } while (((glyphEntry->boundaryFlags & TS_GRAPHEME_END) == 0) &&
                     (c.glyphIndex >= 0));

            if (c.glyphIndex == 0)
                *left = TS_ADVANCE_BOX_X1(lineEntry);
        }

        if ((caret->glyphIndex + 1) != lineEntry->lineLength)
        {
            do
            {
                result = getNextVisualIndex(layout, &c);
                glyphEntry = layout->displayList + lineEntry->glyphIndex + c.glyphIndex;

                TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &c);

                if (((glyphEntry->boundaryFlags & TS_GRAPHEME_START) != 0) && (c.sourceIndex!=initSource))
                    break;

            } while ((result == TS_OK) && (c.glyphIndex < lineEntry->lineLength -1 ));

             /* set the right side to the caretX of the grapheme to the right unless we are at the end */
            if ((result == TS_OK) && ( ((glyphEntry->boundaryFlags & TS_GRAPHEME_START) != 0) && (c.sourceIndex!=initSource)) )
            {
                *right = lineEntry->absLineOrigin.x + TsFixed_round(glyphEntry->caretX);
            } /* else leave it at the advance box x2 */
        } /* else glyph is the rightmost glyph, so don't update anything */
    }

    return TS_OK;
}

void
TsCaret_setSourceIndexBasedOnGlyphIndex(TS_CONST TsLayout *layout, TsCaret *caret)
{
    /* caret->lineNumber = this is set already */
    /* caret->glyphIndex = as is this */

    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *glyphEntry;

    lineEntry = layout->displayListLines + caret->lineNumber;

    if (caret->glyphIndex >= lineEntry->lineLength)
    {
        /* this should only happen at the end of the document -- last line */
        TS_ASSERT(caret->lineNumber == (layout->numLines - 1));
        caret->sourceIndex = layout->maxSourceIndex + 1;
    }
    else
    {
        glyphEntry = layout->displayList + lineEntry->glyphIndex + caret->glyphIndex;
        caret->sourceIndex = glyphEntry->sourceIndex;
    }
}

TsResult
TsLayout_setCaretLogical(TS_CONST TsLayout *layout, TsCaret *caret)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout->displayListLines);

    if ((caret->sourceIndex < 0) || (caret->sourceIndex == TS_INVALID_CARET) ||
       (caret->sourceIndex > (layout->maxSourceIndexUsed + 1)) ||
        (TsText_length(layout->source) == 0))
    {
        TsCaret_setInvalidCaret(caret);
        return (TS_ERR_POINT_NOT_IN_LAYOUT);
    }

    caret->glyphIndex = TS_INVALID_CARET;

#ifndef TS_CURSOR_NO_CACHE_CHECK
    if (caret->sourceIndex == layout->cache.sourceIndex)
    {
        *caret = layout->cache;
    }
    else if (caret->sourceIndex == layout->mark.sourceIndex)
    {
        *caret = layout->mark;
    }
    else if (caret->sourceIndex == layout->point.sourceIndex)
    {
        *caret = layout->point;
    }
#endif

    if (caret->glyphIndex == TS_INVALID_CARET)
    {
        getLineAndGlyphIndexGivenSourceIndex(layout, caret->sourceIndex,
                                             &caret->lineNumber, &caret->glyphIndex);
    }

    return (TsCaret_setXCoordBasedOnGlyphIndex(layout, caret));
}

static void
handleInterGraphemeIndex(TS_CONST TsLayout *layout, TsInt32 sourceIndex, TS_CONST TsDisplayListLineEntry *lineEntry,
                         TsInt32 *glyphIndex)
{
    /* The source index is not on a grapheme boundary and was skipped over
    while traversing the glyphEntrys above. This could happen when entering ligatures
    or when a image substitution occured and client code specified a source
    index within a grapheme. Find the glyphIndex that is the beginning
    of the grapheme that the source index is in (or was ligated into). */

    TsInt32 closestGlyphIndex, closestSourceIndex;
    TsDisplayListEntry *glyphEntry;
    TsInt32 currGlyphIndex;

    glyphEntry = layout->displayList + lineEntry->glyphIndex;
    closestGlyphIndex = closestSourceIndex = 0;

    /* find the closest source index less than the target source index */
    for (currGlyphIndex = 0; currGlyphIndex < lineEntry->lineLength; currGlyphIndex++, glyphEntry++)
    {
        if (glyphEntry->sourceIndex == sourceIndex)
        {
            closestGlyphIndex = currGlyphIndex;
            break;
        }
        else if ((glyphEntry->sourceIndex < sourceIndex) && (glyphEntry->sourceIndex > closestSourceIndex))
        {
            closestGlyphIndex = currGlyphIndex;
            closestSourceIndex = glyphEntry->sourceIndex;
        }
    }

    *glyphIndex = closestGlyphIndex;

    /* make sure we are at the beginning of a grapheme */
    if ((glyphEntry->boundaryFlags & TS_GRAPHEME_START) == 0)
    {
        if ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0)
        {
            while (((glyphEntry->boundaryFlags & TS_GRAPHEME_START) == 0) &&
                    (glyphEntry != layout->displayList + lineEntry->glyphIndex))
            {
                (*glyphIndex)--;
                glyphEntry--;
            }
        }
        else
        {
            /* find beginning of RTL grapheme */
            while (((glyphEntry->boundaryFlags & TS_GRAPHEME_START) == 0) &&
                (glyphEntry != layout->displayList + lineEntry->glyphIndex + lineEntry->lineLength))
            {
                (*glyphIndex)++;
                glyphEntry++;
            }
        }
    }
}

static void
getLineAndGlyphIndexGivenSourceIndex(TS_CONST TsLayout *layout, TsInt32 sourceIndex,
                                     TsInt32 *lineNumber, TsInt32 *glyphIndex)
{
    if(layout->numLines == 0)
    {
        /* handle the case of an empty layout, e.g. due to anchored object covering whole container */
        *lineNumber = 0;
        *glyphIndex = 0;
    }
    else if (sourceIndex >= (layout->maxSourceIndexUsed + 1))
    {
        *lineNumber = layout->numLines - 1;
        *glyphIndex = layout->displayListLines[*lineNumber].lineLength;
    }
    else
    {
        TsInt32 currLineNumber;
        TsInt32 maxSourceIndex, minSourceIndex;
        TsInt32 rangeMin, rangeMax;
        TsBool done;

        /* Estimate the most likely line number for the given source index.
           If sourceIndex is very large then the estimation will overflow, so
           do a simpler but less accurate estimation. The number 45000 is low
           enough to ensure that there will be no overflow. This check
           addresses WTL-703. TODO: improve this estimator.   */
        if (sourceIndex < 45000)
        {
            currLineNumber = ((((sourceIndex + 1) * layout->numLines) + layout->maxSourceIndex) / (layout->maxSourceIndex + 1)) - 1;
        }
        else
        {
            currLineNumber = sourceIndex / ((layout->maxSourceIndex + 1) / layout->numLines);
        }

        currLineNumber = MIN(currLineNumber, layout->numLines-1);

        rangeMax = maxSourceIndex = -1;
        rangeMin = minSourceIndex = (layout->maxSourceIndexUsed + 1);
        done = FALSE;

        while (done == FALSE)
        {
            TsDisplayListLineEntry *lineEntry;
            TsDisplayListEntry *glyphEntry;
            TsInt32 currGlyphIndex;

            lineEntry = layout->displayListLines + currLineNumber;

            glyphEntry = layout->displayList + lineEntry->glyphIndex;
            for (currGlyphIndex = 0; currGlyphIndex < lineEntry->lineLength; currGlyphIndex++, glyphEntry++)
            {
                TsInt32 currSourceIndex;

                if ((glyphEntry->boundaryFlags & TS_GRAPHEME_START) == 0)
                    continue;

                currSourceIndex = glyphEntry->sourceIndex;

                if (currSourceIndex == sourceIndex)
                {
                    *lineNumber = currLineNumber;
                    *glyphIndex = currGlyphIndex;
                    done = TRUE;
                    break;
                }
                if (currSourceIndex < rangeMin)
                    rangeMin = currSourceIndex;
                if (currSourceIndex > rangeMax)
                    rangeMax = currSourceIndex;

                if ((sourceIndex > currSourceIndex) && (currSourceIndex > maxSourceIndex))
                {
                    maxSourceIndex = currSourceIndex;
                    *lineNumber = currLineNumber;
                    *glyphIndex = currGlyphIndex;
                }
                else if ((sourceIndex < currSourceIndex) && (currSourceIndex < minSourceIndex))
                {
                    minSourceIndex = currSourceIndex;
                    *lineNumber = currLineNumber;
                    *glyphIndex = currGlyphIndex;
                }
            }

            if (done == FALSE)
            {
                if (rangeMin > sourceIndex)
                {
                    currLineNumber--;
                    if (currLineNumber < 0)
                    {
                        *glyphIndex = MAX(0, *glyphIndex);
                        done = TRUE;
                    }
                }
                else if ((rangeMax < sourceIndex) && (sourceIndex != layout->maxSourceIndex))
                {
                    currLineNumber++;
                    if (currLineNumber == layout->numLines)
                        done = TRUE;

                    /* check for case where the index is inside the last grapheme on the line */
                    while ((((--glyphEntry)->boundaryFlags & TS_GRAPHEME_START) == 0) &&
                           (glyphEntry > layout->displayList + lineEntry->glyphIndex))
                    {
                        if (glyphEntry->sourceIndex == sourceIndex)
                        {
                            handleInterGraphemeIndex(layout, sourceIndex, lineEntry, glyphIndex);
                            done = TRUE;
                            break;
                        }
                    }
                }
                else
                {
                    handleInterGraphemeIndex(layout, sourceIndex, lineEntry, glyphIndex);
                    *lineNumber = currLineNumber;
                    done = TRUE;
                }
            }
        }
    }
}


/*****************************************************************************
 *
 * Caret accessor functions
 *
 *****************************************************************************/

static TsBool
caret_isEqual(TS_CONST TsCaret *mark, TS_CONST TsCaret *point)
{
    if ((mark->lineNumber == point->lineNumber) &&
        (mark->glyphIndex == point->glyphIndex))
        return (TRUE);
    else
        return (FALSE);
}

static TsUInt16
caret_getBoundaryFlags(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret)
{
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *glyphEntry;

    lineEntry = layout->displayListLines + caret->lineNumber;

    if (caret->glyphIndex >= lineEntry->lineLength)
        return 0;

    glyphEntry = layout->displayList + lineEntry->glyphIndex + caret->glyphIndex;

    return glyphEntry->boundaryFlags;
}

static TsBool
caret_isRTL(TS_CONST TsLayout *layout, TS_CONST TsCaret *caret)
{
    TsBool isRTL;

    if (caret->sourceIndex == layout->maxLogicalOrder+1)
    {
        TsDisplayListLineEntry *lineEntry;
        lineEntry = layout->displayListLines + caret->lineNumber;
        isRTL = (TS_IS_ODD(lineEntry->bidiBaseLevel) ? TRUE : FALSE);
    }
    else
    {
        TsUInt16 boundaryFlags;
        boundaryFlags = caret_getBoundaryFlags(layout, caret);
        if ((boundaryFlags & TS_RTL_GLYPH) != 0)
            isRTL = TRUE;
        else
            isRTL = FALSE;
    }

    return isRTL;
}


/*****************************************************************************
 *
 * functions that move a caret to the previous or next glyph
 * Right now this function move to the glyph which is beginning/start of grapheme.
 *
 *****************************************************************************/
static TsResult
moveToPrevNextLogicalOrder(TS_CONST TsLayout *layout, TsCaret *caret, TsBool previous)
{
    TsBool pastFirstGraphemeOfLastRTLLine;
    TsInt32 lineNumber;
    TsInt32 logicalOrder;
    TsInt32 sizeofGraphemeAtEndOfLastLine;
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *glyphEntry;


    if (TsLayout_isEmpty(layout))
    {
        caret->lineNumber = 0;
        caret->glyphIndex = 0;
        caret->sourceIndex = 0;
        caret->x_lead = 0;
        caret->x_lag = 0;
        return (TS_OK);
    }

    /* get the logical order of the caret */
    if (caret->sourceIndex >= (layout->maxSourceIndex + 1))
    {
        logicalOrder = layout->maxLogicalOrder + 1;
    }
    else
    {
        lineEntry = layout->displayListLines + caret->lineNumber;
        glyphEntry = layout->displayList + lineEntry->glyphIndex + caret->glyphIndex;

        logicalOrder = glyphEntry->logicalOrder;
    }

    /* increment or decrement the logical order */
    logicalOrder += ((previous) ? -1 : 1);

    lineNumber = caret->lineNumber;

    /* initialize */
    TsCaret_setInvalidCaret(caret);
    caret->sourceIndex = 0;
    caret->glyphIndex = 0;
    sizeofGraphemeAtEndOfLastLine = 0;
    pastFirstGraphemeOfLastRTLLine = FALSE;

    if (logicalOrder == -1)
        return TS_OK;

    if (logicalOrder >= layout->maxLogicalOrder)
    {
#if 0
        if ((layout->mode == TS_LAYOUT_MODE_LINE_BASED) &&
            (layout->numCharsComposed <= logicalOrder+1))
            return (TS_ERR_POINT_NOT_IN_LAYOUT);
#endif
        caret->lineNumber = layout->numLines - 1;
        caret->glyphIndex = layout->displayListLines[caret->lineNumber].lineLength;
        caret->sourceIndex = layout->maxSourceIndexUsed + 1;
    }

    if (logicalOrder <= layout->maxLogicalOrder)
    {
        TsBool done;
        TsBool foundMinCaret, foundMaxCaret;
        TsBool canBreakOnGlyph;
        TsInt32 beginningLineNumber, endingLineNumber;
        TsInt32 glyphIndex;
        TsInt32 maxLogicalOrder, minLogicalOrder, currLogicalOrder;
        TsCaret minCaret, maxCaret;

        done = FALSE;
        canBreakOnGlyph = ((TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GLYPH & TsLayoutOptions_getLineBreakModel(layout->options)) != 0) ?
                          TRUE : FALSE;

        maxLogicalOrder = -1;
        minLogicalOrder = (layout->maxLogicalOrder + 1);

        foundMinCaret = FALSE;
        foundMaxCaret = FALSE;

        TS_MEMSET(&minCaret, 0, sizeof(TsCaret));
        TS_MEMSET(&maxCaret, 0, sizeof(TsCaret));

        beginningLineNumber = lineNumber;

        if (previous)
            endingLineNumber = MAX(0, lineNumber-1);
        else
            endingLineNumber = MIN(lineNumber+1, layout->numLines - 1);

        /* if line breaking at glyphs is allowed, it is possible that a single grapheme will be
           split across multiple lines, in that case search over more lines */
        if (canBreakOnGlyph)
        {
            endingLineNumber = (previous) ? 0 : layout->numLines - 1;
        }

        while (done == FALSE)
        {
            lineEntry = layout->displayListLines + lineNumber;
            glyphEntry = layout->displayList + lineEntry->glyphIndex;

            for (glyphIndex = 0; glyphIndex < lineEntry->lineLength; glyphIndex++, glyphEntry++)
            {
                if (lineNumber == layout->numLines-1)
                {
                    if (TS_IS_EVEN(lineEntry->bidiBaseLevel))
                    {
                        if ((glyphEntry->boundaryFlags & TS_GRAPHEME_START) == 0)
                        {
                            sizeofGraphemeAtEndOfLastLine++;
                        }
                        else if ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0)
                            sizeofGraphemeAtEndOfLastLine = 0;
                    }
                    else
                    {
                        /* RTL line */
                        if (((glyphEntry->boundaryFlags & TS_GRAPHEME_START) == 0)
                            && (pastFirstGraphemeOfLastRTLLine == FALSE))
                        {
                            sizeofGraphemeAtEndOfLastLine++;
                        }
                        else if ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) != 0)
                            pastFirstGraphemeOfLastRTLLine = TRUE;
                    }
                }

                if ((glyphEntry->boundaryFlags & TS_GRAPHEME_START) == 0)
                {
                    continue;
                }

                currLogicalOrder = glyphEntry->logicalOrder;

                if (currLogicalOrder == logicalOrder)
                {
                    caret->lineNumber = lineNumber;
                    caret->glyphIndex = glyphIndex;
                    caret->sourceIndex = glyphEntry->sourceIndex;
                    done = TRUE;
                    break;
                }

                /* store the max found below the one we're looking for */
                if ((currLogicalOrder < logicalOrder) && (currLogicalOrder > maxLogicalOrder))
                {
                    maxLogicalOrder = currLogicalOrder;
                    maxCaret.lineNumber = lineNumber;
                    maxCaret.glyphIndex = glyphIndex;
                    maxCaret.sourceIndex = glyphEntry->sourceIndex;
                    foundMaxCaret = TRUE;
                }

                /* store the min found above the one we're looking for */
                if ((currLogicalOrder > logicalOrder) && (currLogicalOrder < minLogicalOrder))
                {
                    minLogicalOrder = currLogicalOrder;
                    minCaret.lineNumber = lineNumber;
                    minCaret.glyphIndex = glyphIndex;
                    minCaret.sourceIndex = glyphEntry->sourceIndex;
                    foundMinCaret = TRUE;
                }
            }

            if (done == FALSE)
            {
                if (lineNumber == endingLineNumber)
                {
                    if ((previous) && (foundMaxCaret))
                        *caret = maxCaret;
                    else if ((previous == FALSE) && (foundMinCaret))
                        *caret = minCaret;
                    else if (lineNumber == layout->numLines-1)
                    {
                        if ((lineEntry->lineLength == 0) || 
                            ((sizeofGraphemeAtEndOfLastLine != 0) &&
                             (   (logicalOrder > layout->maxLogicalOrder-sizeofGraphemeAtEndOfLastLine)
                              || (canBreakOnGlyph && (lineNumber != beginningLineNumber)))
                             )
                            )
                        {
                            if ((lineNumber == 0) && previous && (layout->maxSourceIndexUsed < lineEntry->lineLength))
                                return (TS_ERR);
                            caret->lineNumber = layout->numLines - 1;
                            caret->sourceIndex = layout->maxSourceIndexUsed + 1;
                            caret->glyphIndex = 0;
                            if (TS_IS_EVEN(lineEntry->bidiBaseLevel))
                                caret->glyphIndex = layout->displayListLines[caret->lineNumber].lineLength;
                        }
                    }

                    done = TRUE;
                }
                else
                    lineNumber += ((previous) ? -1 : 1);
            }
        }
    }

    return (TsCaret_setXCoordBasedOnGlyphIndex(layout, caret));
}

static TsResult
TsCaret_setToPrevLogicalGlyph(TS_CONST TsLayout *layout, TsCaret *caret)
{
    TsResult result;

    if ((caret->sourceIndex == TS_INVALID_CARET) || (caret->sourceIndex == 0))
    {
        return (TS_ERR_POINT_NOT_IN_LAYOUT);
    }

    result = moveToPrevNextLogicalOrder(layout, caret, TRUE/*previous*/);

    return result;
}

TsResult
TsCaret_setToNextLogicalGlyph(TS_CONST TsLayout *layout, TsCaret *caret)
{
    TsResult result;

    if ((caret->sourceIndex == TS_INVALID_CARET) ||
        (caret->sourceIndex > layout->maxSourceIndexUsed))
    {
        return (TS_ERR_POINT_NOT_IN_LAYOUT);
    }

    result = moveToPrevNextLogicalOrder(layout, caret, FALSE/*next*/);

    return result;
}

static TsResult
getPrevVisualIndex(TS_CONST TsLayout *layout, TsCaret *caret)
{
    TsDisplayListLineEntry *newLineEntry;

    if (caret->glyphIndex == TS_INVALID_CARET)
        return (TS_ERR_POINT_NOT_IN_LAYOUT);

    /* if we're on the first glyph of this line */
    if (caret->glyphIndex == 0)
    {
        if (TS_IS_ODD(layout->displayListLines[caret->lineNumber].bidiBaseLevel))
        {   /* RTL */

            /* if we're not the last line */
            if (caret->lineNumber < (layout->numLines - 1))
            {
                caret->lineNumber += 1;
                newLineEntry = layout->displayListLines + caret->lineNumber;

                if (newLineEntry->lineLength == 0)
                {
                    caret->glyphIndex = 0;
                }
                else
                {
                    caret->glyphIndex = MAX(0, newLineEntry->lineLength - 1);
                }
            }
            else
            {
                return (TS_ERR_POINT_NOT_IN_LAYOUT); /* we're all out of glyphs */
            }
        }
        else
        {   /* LTR */

            if (caret->lineNumber > 0)
            {
                /* if we're not the first line, move to the right-most glyph of the previous line */
                caret->lineNumber -= 1;
                caret->glyphIndex = layout->displayListLines[caret->lineNumber].lineLength - 1;
            }
            else
            {
                return (TS_ERR_POINT_NOT_IN_LAYOUT); /* we're all out of glyphs */
            }
        }
    }
    else
    {
        /* go to the glyph to the left */
        caret->glyphIndex--;
    }

    return (TS_OK);
}

static TsResult
getNextVisualIndex(TS_CONST TsLayout *layout, TsCaret *caret)
{
    TsDisplayListLineEntry *lineEntry, *newLineEntry;

    if (caret->glyphIndex == TS_INVALID_CARET)
        return (TS_ERR_POINT_NOT_IN_LAYOUT);

    lineEntry = layout->displayListLines + caret->lineNumber;

    /* if this is the last line */
    if (caret->lineNumber >= (layout->numLines - 1))
    {
        /* if this is an LTR line */
        if(TS_IS_EVEN(lineEntry->bidiBaseLevel))
        {
            /* if we've already gone one past the last glyph on the line */
            if (caret->glyphIndex == lineEntry->lineLength)
            {
                /* we're all out of glyphs */
                return (TS_ERR_POINT_NOT_IN_LAYOUT);
            }
            else
            {
                /* go to the glyph to the right */
                caret->glyphIndex++;
            }
        } else /* this is an RTL line */
        {
            /* we're at the "virtual left-most glyph" one past the end of the line (and document) */
            if (caret->glyphIndex == lineEntry->lineLength)
            {
                /* and this isn't an empty line */
                if(caret->glyphIndex != 0)
                {
                    /* go to the left-most real glyph */
                    caret->glyphIndex = 0;
                }
                else if (layout->numLines > 1)
                {
                    /* this is an empty line, go to the correct end of the line above */
                    caret->lineNumber -= 1;

                    newLineEntry = layout->displayListLines + caret->lineNumber;
                    if (TS_IS_ODD(newLineEntry->bidiBaseLevel))
                        caret->glyphIndex = 0;
                    else
                        caret->glyphIndex = newLineEntry->lineLength - 1;
                }
                else
                {
                    /* this is an empty line, and it is the only line */
                    return (TS_ERR_POINT_NOT_IN_LAYOUT);
                }
            } else if (caret->glyphIndex == (lineEntry->lineLength - 1))
            {
                if (caret->lineNumber == 0)
                    /* we're on the right-most real glyph, so no glyphs left */
                    return (TS_ERR_POINT_NOT_IN_LAYOUT);
                else
                {
                    caret->lineNumber -= 1;
                    caret->glyphIndex = 0;
                }
            } else
            {
                /* go to the glyph to the right */
                caret->glyphIndex++;
            }
        }
    }
    else if (caret->glyphIndex >= (lineEntry->lineLength - 1))
    {
        if (TS_IS_ODD(lineEntry->bidiBaseLevel))
        {
            if (caret->lineNumber == 0)
                return (TS_ERR_POINT_NOT_IN_LAYOUT);

            caret->lineNumber -= 1;
            caret->glyphIndex = 0;
        }
        else
        {
            /* if [we're on a line *before* the last line and] we're on the last glyph */
            /* go to the left-most glyph on the next line */
            caret->lineNumber += 1;

            newLineEntry = layout->displayListLines + caret->lineNumber;
            if (TS_IS_ODD(newLineEntry->bidiBaseLevel))
            {
                caret->glyphIndex = 0;
            }
            else
                caret->glyphIndex = skipTrailingWhiteSpaceNOPsOnLeftIfFirstGlyphLTR(layout, caret);
        }
    }
    else
    { /* [we're on a line before the last line, on a glyph before the last glyph of this line] */
        /* go to the glyph to the right */
        caret->glyphIndex++;
    }

    return (TS_OK);
}

static TsResult
getIndexofGraphemeToLeft(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 glyphIndex,
           TsInt32 sourceIndex, TsInt32 edge, TsBool actual, TsInt32 *resultIndex, TsInt32 *resultOffset)
{
    TsResult result;
    TsCaret initCaret, newCaret;
    TsDisplayListEntry *glyphEntry, *glyphEntry2;
    TsDisplayListLineEntry *lineEntry, *lineEntry2;

    TsCaret_setInvalidCaret(&initCaret);
    initCaret.glyphIndex = glyphIndex;
    initCaret.lineNumber = lineNumber;
    initCaret.sourceIndex = sourceIndex;
    newCaret = initCaret;

    lineEntry = layout->displayListLines + lineNumber;

    if ((sourceIndex >= layout->maxSourceIndex+1) && TS_IS_ODD(lineEntry->bidiBaseLevel))
        return (TS_ERR_POINT_NOT_IN_LAYOUT);

    result = prevVisualFlag(layout, &newCaret, TS_GRAPHEME_START);
    if (result == TS_ERR_POINT_NOT_IN_LAYOUT)
    {
        /* check for and handle cases where we are on the leftmost grapheme
           of the first or last line */

        TsBool leftMostGraphemeIsRTL;
        TsBool onLeftMostGrapheme;
        TsInt32 sizeofGrapheme;

        glyphEntry = layout->displayList + lineEntry->glyphIndex;
        leftMostGraphemeIsRTL = ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) != 0) ? TRUE : FALSE;
        sizeofGrapheme = graphemeSize(layout, &initCaret) - 1;
        onLeftMostGrapheme = (initCaret.glyphIndex - sizeofGrapheme <= 0) ? TRUE : FALSE;

        if ((onLeftMostGrapheme) &&
            !((lineNumber == 0) && TS_IS_EVEN(lineEntry->bidiBaseLevel) &&
              !leftMostGraphemeIsRTL && (edge == TS_LEADING_EDGE)))
        {
            if (lineNumber == layout->numLines-1)
            {
                /* we are on the last line */
                if (( leftMostGraphemeIsRTL && (edge == TS_LEADING_EDGE) && (sourceIndex + sizeofGrapheme == layout->maxSourceIndex)) ||
                    ( leftMostGraphemeIsRTL && (edge != TS_LEADING_EDGE)) ||
                    (!leftMostGraphemeIsRTL && (edge == TS_LEADING_EDGE)))
                {
                    *resultIndex = layout->maxSourceIndex + 1;
                    *resultOffset = TS_LEADING_EDGE;
                    result = TS_OK;
                }
                else if (!leftMostGraphemeIsRTL && (edge != TS_LEADING_EDGE))
                {
                    *resultIndex = sourceIndex;
                    *resultOffset = TS_LEADING_EDGE;
                    result = TS_OK;
                }
            }
            else if (lineNumber == 0)
            {
                /* we are on the first line */
                *resultIndex = sourceIndex;
                result = TS_OK;

                if (leftMostGraphemeIsRTL && (edge == TS_LEADING_EDGE))
                {
                    *resultOffset = graphemeSize(layout, &initCaret);
                }
                else if (!leftMostGraphemeIsRTL && (edge != TS_LEADING_EDGE))
                {
                    *resultOffset = TS_LEADING_EDGE;
                }
                else
                {
                    result = TS_ERR_POINT_NOT_IN_LAYOUT; /* at left side of RTL text forced LTR, so really is an error */
                }
            }
        }

        return result;
    }
    else if (result != TS_OK)
        return result;

    lineEntry2 = layout->displayListLines + newCaret.lineNumber;

    glyphEntry = layout->displayList + lineEntry->glyphIndex + glyphIndex;
    glyphEntry2 = layout->displayList + lineEntry2->glyphIndex + newCaret.glyphIndex;

    if ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == (glyphEntry2->boundaryFlags & TS_RTL_GLYPH))
    {
        *resultOffset = TS_LEADING_EDGE;

        /* adjacent glyphs have same directionality */
        if ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) != 0)
        {   /* RTL */
            if (actual || (edge == TS_LEADING_EDGE))
            {
                *resultIndex = newCaret.sourceIndex;
            }
            else
            {    
                TsDisplayListEntry *glyphEntry3;

                *resultIndex = newCaret.sourceIndex + graphemeSize(layout, &newCaret);

                /* check if *resultIndex,0 and glyph at index newCaret.glyphIndex-1
                 * are a bidi junction and if so change it to *resultIndex = newCaret.sourceIndex and
                 * *resultOffset = sizeof grapheme at index newCaret.glyphIndex 
                 * This is meant to handle a case like (caps = RTL, lowercase = LTR)
                 *   FEabc DCBA
                 *   9856743210
                 *   and we are on the trailing edge of index 3 (left side of D)
                 *   going left should end up in the junction of indexes 7 and 4 (the c and the space), (i.e. 4,1) not 
                 *   5,0, which would be the leading edge (left side) of the a.
                 */
                if (newCaret.glyphIndex > 0)
                {
                    glyphEntry3 = layout->displayList + lineEntry2->glyphIndex + newCaret.glyphIndex-1;

                    if ((glyphEntry3->boundaryFlags & TS_RTL_GLYPH) != (glyphEntry2->boundaryFlags & TS_RTL_GLYPH))
                    {
                        /* bidi junction */
                        *resultIndex = newCaret.sourceIndex;
                        *resultOffset = graphemeSize(layout, &newCaret);
                    }
                }
                else
                {
                    if (newCaret.lineNumber > 0)
                    {
                        lineEntry2 = layout->displayListLines + newCaret.lineNumber-1;
                        glyphEntry3 = layout->displayList + lineEntry2->glyphIndex;
                        if ((glyphEntry3->boundaryFlags & TS_RTL_GLYPH) != (glyphEntry2->boundaryFlags & TS_RTL_GLYPH))
                        {
                            /* bidi junction */
                            *resultIndex = newCaret.sourceIndex;
                            *resultOffset = graphemeSize(layout, &newCaret);
                        }
                    }
                    else
                    {
                        *resultIndex = newCaret.sourceIndex;
                        *resultOffset = graphemeSize(layout, &newCaret);
                    }
                }
            }
        }
        else
        {
            if (edge == TS_LEADING_EDGE)
                *resultIndex = newCaret.sourceIndex;
            else
                *resultIndex = sourceIndex;
        }
    }
    else if ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0)
    {   /* LTR glyph followed by RTL */
        *resultIndex = (edge == TS_LEADING_EDGE) ? newCaret.sourceIndex : sourceIndex;
        *resultOffset = TS_LEADING_EDGE;
    }
    else
    {   /* RTL glyph followed by LTR */

        if ((edge != TS_LEADING_EDGE) || ((glyphEntry2->glyphID == TsGlyphID_NOP) &&
                                          ((glyphEntry2->boundaryFlags & TS_END_FLAGS) != 0) &&
                                          (initCaret.lineNumber != newCaret.lineNumber) &&
                                          TS_IS_EVEN(lineEntry2->bidiBaseLevel)))
        {
            *resultIndex = newCaret.sourceIndex;
            *resultOffset = graphemeSize(layout, &newCaret);
        }
        else
        {
            *resultIndex = sourceIndex;
            *resultOffset = graphemeSize(layout, &initCaret);
        }
    }

    return (TS_OK);
}

static TsResult
getIndexofGraphemeToRight(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 glyphIndex,
           TsInt32 sourceIndex, TsInt32 edge, TsBool actual, TsInt32 *resultIndex, TsInt32 *resultOffset)
{
    TsResult result;
    TsInt32 i;
    TsCaret initCaret, newCaret, tempCaret;
    TsDisplayListEntry *glyphEntry, *glyphEntry2;
    TsDisplayListLineEntry *lineEntry, *lineEntry2;

    if (sourceIndex > layout->maxSourceIndex+1)
        return (TS_ERR_POINT_NOT_IN_LAYOUT);

    lineEntry = layout->displayListLines + lineNumber;
    glyphEntry  = layout->displayList + lineEntry->glyphIndex + glyphIndex;

    if ((sourceIndex == layout->maxSourceIndex+1) && TS_IS_EVEN(lineEntry->bidiBaseLevel))
        return (TS_ERR_POINT_NOT_IN_LAYOUT);

    TsCaret_setInvalidCaret(&initCaret);
    initCaret.glyphIndex = glyphIndex;
    initCaret.lineNumber = lineNumber;
    initCaret.sourceIndex = sourceIndex;

    /* check for glyphs where multiple glyph indices map to the same source index */
    tempCaret = initCaret;
    for (i = initCaret.glyphIndex+1; i < lineEntry->lineLength; i++)
    {
        tempCaret.glyphIndex = i;
        TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &tempCaret);

        if (tempCaret.sourceIndex != glyphEntry->sourceIndex)
            break;
        initCaret.glyphIndex = tempCaret.glyphIndex;
        initCaret.sourceIndex = tempCaret.sourceIndex;
    }

    newCaret = initCaret;

    /* get the next visual grapheme */
    result = nextVisualFlag(layout, &newCaret, TS_GRAPHEME_START);
    if (result == TS_ERR_POINT_NOT_IN_LAYOUT)
    {
        /* check for being on the rightmost char of first (RTL) line */
        if (TS_IS_ODD(lineEntry->bidiBaseLevel) && (lineNumber == 0) && (initCaret.glyphIndex >= lineEntry->lineLength-1))
        {
            TsBool rightMostGlyphIsRTL;
            glyphEntry = layout->displayList + lineEntry->glyphIndex + glyphIndex;
            rightMostGlyphIsRTL = ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) != 0) ? TRUE : FALSE;
            if ((rightMostGlyphIsRTL) && (edge != TS_LEADING_EDGE))
            {
                *resultIndex = sourceIndex;
                *resultOffset = TS_LEADING_EDGE;
                result = TS_OK;
            }
            else if ((rightMostGlyphIsRTL == FALSE) && (edge == TS_LEADING_EDGE))
            {
                *resultIndex = sourceIndex;
                *resultOffset = graphemeSize(layout, &initCaret);
                result = TS_OK;
            }
        }
        return result;
    }
    else if (result != TS_OK)
        return result;

    if (sourceIndex == layout->maxSourceIndex+1)
    {
        *resultIndex = newCaret.sourceIndex;
        *resultOffset = TS_LEADING_EDGE;
        return (TS_OK);
    }

    lineEntry2 = layout->displayListLines + newCaret.lineNumber;
    glyphEntry2 = layout->displayList + lineEntry2->glyphIndex + newCaret.glyphIndex;

    if ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == (glyphEntry2->boundaryFlags & TS_RTL_GLYPH))
    {
        *resultOffset = TS_LEADING_EDGE;

        /* adjacent glyphs have same directionality */
        if ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0)
        {
            if (actual || edge == TS_LEADING_EDGE)
            {
                *resultIndex = newCaret.sourceIndex;
            }
            else
            {
                TsDisplayListEntry *glyphEntry3;

                *resultIndex = newCaret.sourceIndex + graphemeSize(layout, &newCaret);
                
                /* check if *resultIndex,0 and glyph at index newCaret.glyphIndex+1
                 * are a bidi junction and if so change it to *resultIndex = newCaret.sourceIndex and
                 * *resultOffset = sizeof grapheme at index newCaret.glyphIndex
                 * This is meant to handle a case like (caps = RTL, lowercase = LTR)
                 *   abc CBAdef
                 *   0123654789
                 *   and we are on the trailing edge of index 2 (right side of c)
                 *   going right should end up in the junction of indexes 3 and 6 (the space and the C), (i.e. 3,1) not 
                 *   4,0, which would be the leading edge (right side) of the A.
                 */
                if (newCaret.glyphIndex < lineEntry2->lineLength-1)
                {
                    glyphEntry3 = layout->displayList + lineEntry2->glyphIndex + newCaret.glyphIndex+1;

                    if ((glyphEntry3->boundaryFlags & TS_RTL_GLYPH) != (glyphEntry2->boundaryFlags & TS_RTL_GLYPH))
                    {
                        /* bidi junction */
                        *resultIndex = newCaret.sourceIndex;
                        *resultOffset = graphemeSize(layout, &newCaret);
                    }
                }
                else
                {
                    if (newCaret.lineNumber < layout->numLines-1)
                    {
                        lineEntry2 = layout->displayListLines + newCaret.lineNumber+1;
                        glyphEntry3 = layout->displayList + lineEntry2->glyphIndex;
                        if ((glyphEntry3->boundaryFlags & TS_RTL_GLYPH) != (glyphEntry2->boundaryFlags & TS_RTL_GLYPH))
                        {
                            /* bidi junction */
                            *resultIndex = newCaret.sourceIndex;
                            *resultOffset = graphemeSize(layout, &newCaret);
                        }
                    }
                }
            }
        }
        else
        {
            if (edge == TS_LEADING_EDGE)
                *resultIndex = newCaret.sourceIndex;
            else
            {
                moveToStartOfCurrGraphemeCluster(layout, &initCaret);
                *resultIndex = initCaret.sourceIndex;
            }
        }
    }
    else if ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0)
    {   /* LTR glyph followed by an RTL glyph */
        if (edge == TS_LEADING_EDGE)
        {
            *resultIndex = initCaret.sourceIndex;
            *resultOffset = graphemeSize(layout, &initCaret);
        }
        else
        {
            *resultIndex = newCaret.sourceIndex;
            *resultOffset = graphemeSize(layout, &newCaret);
        }
    }
    else
    {   /* RTL glyph followed by an LTR glyph */
        *resultIndex = (edge == TS_LEADING_EDGE) ? newCaret.sourceIndex : initCaret.sourceIndex;
        *resultOffset = TS_LEADING_EDGE;
    }

    return (TS_OK);
}



/******************************************************************************
 *
 * Functions for moving/setting caret to beginning or end of a line
 *
 *****************************************************************************/

static TsInt32
getGlyphIndexForLowestLogicalOrderOnLine(TS_CONST TsLayout *layout, TS_CONST TsDisplayListLineEntry *lineEntry)
{
    if (lineEntry->lineLength == 0)
    {
        return 0;
    }
    else
    {
        TsInt32 i;
        TsInt32 minLogicalOrder, currLogicalOrder, minGlyphIndex;
        TsDisplayListEntry *glyphEntry;

        minLogicalOrder = (layout->maxLogicalOrder + 1);
        minGlyphIndex = 0;
        glyphEntry = layout->displayList + lineEntry->glyphIndex;

        for (i = 0; i < lineEntry->lineLength; i++, glyphEntry++)
        {
            if ((glyphEntry->boundaryFlags & TS_GRAPHEME_START) != 0)
            {
                currLogicalOrder = glyphEntry->logicalOrder;
                if (currLogicalOrder < minLogicalOrder)
                {
                    minLogicalOrder = currLogicalOrder;
                    minGlyphIndex = i;
                }
            }
        }

        return minGlyphIndex;
    }
}

static TsInt32
getGlyphIndexForHighestLogicalOrderOnLine(TS_CONST TsLayout *layout, TS_CONST TsDisplayListLineEntry *lineEntry)
{
    if (lineEntry->lineLength == 0)
    {
        return 0;
    }
    else
    {
        TsInt32 i;
        TsInt32 maxLogicalOrder, currLogicalOrder, maxGlyphIndex;
        TsDisplayListEntry *glyphEntry;

        maxLogicalOrder = -1;
        maxGlyphIndex = 0;
        glyphEntry = layout->displayList + lineEntry->glyphIndex;

        for (i = 0; i < lineEntry->lineLength; i++, glyphEntry++)
        {
            if ((glyphEntry->boundaryFlags & TS_GRAPHEME_START) != 0)
            {
                currLogicalOrder = glyphEntry->logicalOrder;
                if (currLogicalOrder > maxLogicalOrder)
                {
                    maxLogicalOrder = currLogicalOrder;
                    maxGlyphIndex = i;
                }
            }
        }

        return maxGlyphIndex;
    }
}

static TsResult
getInfoForGraphemeAtBeginningOfLine(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsCaretPosition type,
                              TsInt32 *resultIndex, TsInt32 *resultOffset)
{
    TsBool trailingEdge;
    TsCaret caret;
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *glyphEntry;

    if (lineNumber > (layout->numLines - 1))
        return (TS_ERR_POINT_NOT_IN_LAYOUT);

    trailingEdge = FALSE;

    TsCaret_setInvalidCaret(&caret);

    lineEntry = layout->displayListLines + lineNumber;
    caret.lineNumber = lineNumber;

    if ((type == TS_BEGIN_TEXT) || (type == TS_BEGIN_LINE))
        caret.glyphIndex = getGlyphIndexForLowestLogicalOrderOnLine(layout, lineEntry);
    else if (type == TS_LEFT_SIDE_OF_LINE)
        caret.glyphIndex = 0;
    else
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);

    TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &caret);

    if (type == TS_LEFT_SIDE_OF_LINE)
    {
        if (lineEntry->lineLength != 0)
        {
            trailingEdge = TRUE;

            if (TS_IS_ODD(lineEntry->bidiBaseLevel))
            {
                if ((lineNumber == layout->numLines-1) ||
                    ((layout->displayList[lineEntry->glyphIndex].boundaryFlags & TS_GRAPHEME_START) == 0))
                    moveToStartOfCurrGraphemeCluster(layout, &caret);

                /* detect CR, LF and CRLF at left side of line */
                if (((layout->displayList[lineEntry->glyphIndex].boundaryFlags & TS_REQUIRED_LINE_END) != 0))
                {
                    TsBool isCRLF;
                    isCRLF = FALSE;

                    if (((layout->displayList[lineEntry->glyphIndex].boundaryFlags & TS_GRAPHEME_START) == 0)  &&
                        (layout->displayList[lineEntry->glyphIndex].glyphID == TsGlyphID_NOP))
                    {
                        moveToStartOfCurrGraphemeCluster(layout, &caret);
                        if (layout->displayList[lineEntry->glyphIndex + caret.glyphIndex].glyphID == TsGlyphID_NOP)
                            isCRLF = TRUE; /* we have a CRLF pair */
                    }

                    if (lineEntry->lineLength < 2)
                        trailingEdge = FALSE;
                    else if (lineEntry->lineLength == 2)
                    {
                        if (isCRLF)
                            trailingEdge = FALSE;
                        else
                            nextVisualFlag(layout, &caret, TS_GRAPHEME_START);
                    }
                    else
                        nextVisualFlag(layout, &caret, TS_GRAPHEME_START);
                }
            }
        }
    }

    *resultIndex = caret.sourceIndex;
    *resultOffset = TS_LEADING_EDGE;

    if (trailingEdge)
    {
        glyphEntry = layout->displayList + lineEntry->glyphIndex + caret.glyphIndex;
        if ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) != 0)
            *resultOffset = graphemeSize(layout, &caret);
    }

    return (TS_OK);
}


static TsResult
getInfoForGraphemeAtEndOfLine(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsCaretPosition type,
                              TsInt32 *resultIndex, TsInt32 *resultOffset)
{
    TsBool trailingEdge;
    TsCaret caret, caret2;
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *glyphEntry;

    if (lineNumber > (layout->numLines - 1))
        return (TS_ERR_POINT_NOT_IN_LAYOUT);

    if (type == TS_END_TEXT)
    {
        *resultIndex = layout->maxSourceIndexUsed + 1;
        *resultOffset = TS_LEADING_EDGE;
        return (TS_OK);
    }

    trailingEdge = TRUE;

    TsCaret_setInvalidCaret(&caret);

    caret.lineNumber = lineNumber;
    lineEntry = layout->displayListLines + lineNumber;

    if (type == TS_END_LINE)
    {
        caret.glyphIndex = getGlyphIndexForHighestLogicalOrderOnLine(layout, lineEntry);
    }
    else if (type == TS_RIGHT_SIDE_OF_LINE)
    {
        caret.glyphIndex = MAX(0, lineEntry->lineLength - 1);
    }
    else
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);

    TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &caret);

    if (type == TS_RIGHT_SIDE_OF_LINE)
    {
        if (lineEntry->lineLength != 0)
        {
            /* check for ligated glyphs, particularly hyphens */
            glyphEntry = layout->displayList + lineEntry->glyphIndex + (lineEntry->lineLength-1);

            if ((glyphEntry->boundaryFlags & TS_GRAPHEME_START) == 0)
            {
                caret2 = caret;

                for (caret2.glyphIndex = caret.glyphIndex-1; caret2.glyphIndex >= 0; caret2.glyphIndex--)
                {
                    TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &caret2);

                    if (caret2.sourceIndex != glyphEntry->sourceIndex)
                        break;
                    caret.glyphIndex = caret2.glyphIndex;
                    caret.sourceIndex = caret2.sourceIndex;
                }
            }

            if ((layout->displayList[lineEntry->glyphIndex + caret.glyphIndex].boundaryFlags & TS_RTL_GLYPH) != 0)
                trailingEdge = FALSE;
        }
    }

    moveToStartOfCurrGraphemeCluster(layout, &caret);

    *resultIndex = caret.sourceIndex;    /* tentative result */

    /* if the line ends with a newline, then adjust the index so that it is before the newline.
       (So a user can edit at the end of a line, and inserted characters won't appear on the next line.) */
    if (lineEntry->lineLength != 0)
    {
        if ((layout->displayList[lineEntry->glyphIndex + lineEntry->lineLength-1].boundaryFlags & TS_LINE_BOUNDARY_AND_NEW_LINE) != 0)
        {
            if (lineEntry->lineLength < 2)
                trailingEdge = FALSE;
            else if (lineEntry->lineLength == 2)
            {
                if (!(TS_IS_ODD(lineEntry->bidiBaseLevel) &&
                      (layout->displayList[lineEntry->glyphIndex + caret.glyphIndex].boundaryFlags & TS_RTL_GLYPH) == 0))
                {
                    trailingEdge = FALSE;
                }
            }
            else
            {
                if (type != TS_RIGHT_SIDE_OF_LINE)
                {
                    prevLogicalFlag(layout, &caret, TS_GRAPHEME_START);

                    if (caret.lineNumber == lineNumber)
                        *resultIndex = caret.sourceIndex;
                }
                else
                {   /* for an LTR line, we want to be on the leading edge of the grapheme
                       with the required line end */
                    if (TS_IS_EVEN(lineEntry->bidiBaseLevel))
                        trailingEdge = FALSE;
                }
            }
        }
    }

    if ((trailingEdge)  && (caret.sourceIndex <= layout->maxSourceIndexUsed))
        *resultOffset = graphemeSize(layout, &caret);
    else
        *resultOffset = TS_LEADING_EDGE;

    return (TS_OK);
}


/******************************************************************************
 *
 * Functions for moving caret to previous/next flag
 * Right now these functions do not work with TS_GRAPHEME_END.
 *****************************************************************************/

static TsResult
nextLogicalFlag(TS_CONST TsLayout *layout, TsCaret *mark, TsUInt16 flag)
{
    TsResult result;

    /* keep going forward until you reach the flag */
    do
    {
        result = TsCaret_setToNextLogicalGlyph(layout, mark);
    } while ((result == TS_OK) &&
        (mark->sourceIndex <= layout->maxSourceIndex) &&
        ((caret_getBoundaryFlags(layout, mark) & flag) == 0));

    return result;
}

static TsResult
prevLogicalFlag(TS_CONST TsLayout *layout, TsCaret *mark, TsUInt16 flag)
{
    TsResult result;

    /* keep going backward until you have reached the flag */
    do
    {
        result = TsCaret_setToPrevLogicalGlyph(layout, mark);
    } while ((result == TS_OK) &&
             ((caret_getBoundaryFlags(layout, mark) & flag) == 0));

    return result;
}

static TsResult
nextVisualFlag(TS_CONST TsLayout *layout, TsCaret *mark, TsUInt16 flag)
{
    TsResult result;
    TsCaret prevMark;

    /* keep going forward until you reach the flag */
    do
    {
        prevMark = *mark;

        result = getNextVisualIndex(layout, mark);
        if (result != TS_OK)
            break;

        TsCaret_setSourceIndexBasedOnGlyphIndex(layout, mark);
        result = TsCaret_setXCoordBasedOnGlyphIndex(layout, mark);
        if (result != TS_OK)
            break;

        if ((caret_getBoundaryFlags(layout, mark) & flag) != 0)
            break;

    } while ((mark->sourceIndex <= layout->maxSourceIndex) &&
             (!caret_isEqual(mark, &prevMark)));

    return result;
}

static TsResult
prevVisualFlag(TS_CONST TsLayout *layout, TsCaret *mark, TsUInt16 flag)
{
    TsResult result;
    TsCaret prevMark;

    /* keep going backward until you have reached the flag */
    do
    {
        prevMark = *mark;

        result = getPrevVisualIndex(layout, mark);
        if (result != TS_OK)
            break;

        TsCaret_setSourceIndexBasedOnGlyphIndex(layout, mark);
        result = TsCaret_setXCoordBasedOnGlyphIndex(layout, mark);
        if (result != TS_OK)
            break;

        if((caret_isTrailingRTLWhitespaceNOP(layout, mark)) && (!caret_isRTL(layout, &prevMark)))
            break;

        if ((caret_getBoundaryFlags(layout, mark) & flag) != 0)
            break;

    } while ((mark->sourceIndex <= layout->maxSourceIndex) &&
             (!caret_isEqual(mark, &prevMark)));

    return result;
}

static TsResult
getVisualFlagIndex(TS_CONST TsLayout *layout, TsCaretPosition motion, TsInt32 lineNumber, TsInt32 glyphIndex, TsInt32 sourceIndex,
                TsInt32 edge, TsUInt16 flag, TsInt32 *resultIndex, TsInt32 *resultOffset)
{
    TsBool isEndFlag;
    TsBool firstLoop;
    TsBool checkForWordEnds;
    TsResult result;
    TsInt32 currGlyphIndex;
    TsInt32 newOffset;
    TsInt32 size;
    TsInt32 prevOffset, prevSourceIndex, prevGlyphIndex, prevLineNumber;
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *glyphEntry;
    TsDisplayListEntry *endOfGraphemeEntry;

    TsCaret c1;

    currGlyphIndex = glyphIndex;
    newOffset = edge;
    isEndFlag = FALSE;
    firstLoop = TRUE;
    checkForWordEnds = ((flag & TS_WORD_END) != 0) ? TRUE : FALSE;

    /* This function handles only visual word and line break motion */
    switch (motion)
    {
    case TS_LINE_BREAK_TO_LEFT:
    case TS_LINE_BREAK_TO_RIGHT:
    case TS_WORD_TO_LEFT:
    case TS_WORD_TO_RIGHT:
        break;
    default:
        return TS_ERR;
    }

    if (checkForWordEnds)
    {
        TsCaret_setInvalidCaret(&c1);

        c1.glyphIndex = currGlyphIndex;
        c1.lineNumber = lineNumber;
        c1.sourceIndex = sourceIndex;

        size = graphemeSize(layout, &c1);

        lineEntry = layout->displayListLines + lineNumber;
        glyphEntry = layout->displayList + lineEntry->glyphIndex + currGlyphIndex;

        if (size != 0)
        {
            /* check if we just need to go to the end of the current grapheme */

            endOfGraphemeEntry = glyphEntry + (((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0) ? (size-1) : -(size-1));

            if (((endOfGraphemeEntry->boundaryFlags & TS_WORD_END) != 0) && (edge == TS_LEADING_EDGE))
            {
                if (((motion == TS_WORD_TO_RIGHT) && ((endOfGraphemeEntry->boundaryFlags & TS_RTL_GLYPH) == 0)) ||
                    ((motion == TS_WORD_TO_LEFT)  && ((endOfGraphemeEntry->boundaryFlags & TS_RTL_GLYPH) != 0)))
                {
                    *resultIndex = sourceIndex;
                    *resultOffset = size;
                    return TS_OK;
                }
            }
        }

        /* check to see if we need to go to the beginning of the grapheme */
        if (edge != TS_LEADING_EDGE)
        {
            if (size > 1)
            {
                if ((motion == TS_WORD_TO_RIGHT) && ((glyphEntry->boundaryFlags & (TS_RTL_GLYPH | TS_WORD_END)) != 0))
                {
                    newOffset = TS_LEADING_EDGE; /* set to leading edge so that the next word boundary to the right is found below */
                }
                else
                {
                    /* goto end of grapheme */
                    glyphEntry += (((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0) ? (size-1) : -(size-1));

                    if ((glyphEntry->boundaryFlags & TS_WORD_END) != 0)
                    {
                        if ((motion == TS_WORD_TO_LEFT) && ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0))
                        {
                            *resultIndex = sourceIndex;
                            *resultOffset = TS_LEADING_EDGE;
                            return TS_OK;
                        }
                    }
                }
            }
        }
    }

    do
    {
        prevOffset = newOffset;
        prevGlyphIndex = currGlyphIndex;
        prevLineNumber = lineNumber;
        prevSourceIndex = sourceIndex;

        if ((motion == TS_WORD_TO_LEFT) || (motion == TS_LINE_BREAK_TO_LEFT))
            result = getIndexofGraphemeToLeft(layout, lineNumber, currGlyphIndex,
                                          sourceIndex, newOffset, (TsBool)((flag & TS_WORD_END) != 0),
                                          &sourceIndex, &newOffset);
        else
            result = getIndexofGraphemeToRight(layout, lineNumber, currGlyphIndex,
                                          sourceIndex, newOffset, (TsBool)((flag & TS_WORD_END) != 0),
                                          &sourceIndex, &newOffset);

        if (result != TS_OK)
            break;

        getLineAndGlyphIndexGivenSourceIndex(layout, sourceIndex, &lineNumber, &currGlyphIndex);

        lineEntry = layout->displayListLines + lineNumber;
        glyphEntry = layout->displayList + lineEntry->glyphIndex + currGlyphIndex;

        if (!checkForWordEnds)
        {
            /* check for starts only */
            if ((glyphEntry->boundaryFlags & flag) != 0)
            {
                if ((sourceIndex != prevSourceIndex) || (edge != TS_LEADING_EDGE))
                    break;
            }
        }
        else
        {
            /* also checking for word ends */

            /* if the first grapheme to the left/right has multiple glyphs, check to see if it is a word end */
            if (firstLoop && ((glyphEntry->boundaryFlags & TS_GRAPHEME_END) == 0))
            {
                TsCaret_setInvalidCaret(&c1);
                c1.glyphIndex = currGlyphIndex;
                c1.lineNumber = lineNumber;
                c1.sourceIndex = sourceIndex;
                size = graphemeSize(layout, &c1) - 1;

                endOfGraphemeEntry = glyphEntry + (((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0) ? size : -size);

                if (((endOfGraphemeEntry->boundaryFlags & TS_WORD_END) != 0) && (motion == TS_WORD_TO_LEFT) &&
                    ((endOfGraphemeEntry->boundaryFlags & TS_RTL_GLYPH) == 0))
                {
                    isEndFlag = TRUE;
                    break;
                }
            }

            if ((glyphEntry->boundaryFlags & flag) != 0)
            {
                if ((glyphEntry->boundaryFlags & TS_WORD_END) == 0)
                {
                    if ((sourceIndex != prevSourceIndex) || (edge != TS_LEADING_EDGE))
                        break;
                }
                else
                {
                    if ((glyphEntry->boundaryFlags & TS_WORD_START) == 0)
                    {
                        if (!((sourceIndex == prevSourceIndex) && (edge != TS_LEADING_EDGE)))
                        {
                            isEndFlag = TRUE;
                            break;
                        }
                    }
                    else
                    {
                        if (sourceIndex != prevSourceIndex)
                        {
                            if (((motion == TS_WORD_TO_LEFT)  && ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0)) ||
                                ((motion == TS_WORD_TO_RIGHT) && ((glyphEntry->boundaryFlags & TS_RTL_GLYPH) != 0)))
                                isEndFlag = TRUE;
                        }
                        else
                        {
                            if (edge == TS_LEADING_EDGE)
                                isEndFlag = TRUE;
                        }
                        break;
                    }
                }
            }
            else
            {
                /* if current glyph is not a grapheme end, (which means that the grapheme has more than one glyph)
                   then see if the last glyph in the grapheme is also a word end */
                if ((glyphEntry->boundaryFlags & TS_GRAPHEME_END) == 0)
                {
                    TsCaret_setInvalidCaret(&c1);
                    c1.glyphIndex = currGlyphIndex;
                    c1.lineNumber = lineNumber;
                    c1.sourceIndex = sourceIndex;
                    size = graphemeSize(layout, &c1) - 1;

                    glyphEntry += (((glyphEntry->boundaryFlags & TS_RTL_GLYPH) == 0) ? size : -size);

                    if ((glyphEntry->boundaryFlags & TS_WORD_END) != 0)
                    {
                        isEndFlag = TRUE;
                        break;
                    }
                }
            }

            firstLoop = FALSE;
        }

        if ((lineNumber == prevLineNumber) && (currGlyphIndex == prevGlyphIndex) && (prevOffset == newOffset))
        {
            result = TS_ERR_POINT_NOT_IN_LAYOUT;
            break;
        }
    } while (sourceIndex <= layout->maxSourceIndex);

    if (result == TS_OK)
    {
        *resultIndex = sourceIndex;
        *resultOffset = TS_LEADING_EDGE;
        if (isEndFlag)
        {
            TsCaret_setInvalidCaret(&c1);
            c1.glyphIndex = currGlyphIndex;
            c1.lineNumber = lineNumber;
            c1.sourceIndex = sourceIndex;
            *resultOffset = graphemeSize(layout, &c1);
        }
    }

    return result;
}

/******************************************************************************
 *
 * Functions relating to up/down arrowing
 *
 *****************************************************************************/

static void
getInfoGivenLineAndX(TS_CONST TsLayout *layout, TS_CONST TsDisplayListLineEntry *lineEntry, TsInt32 x,
                                   TsInt32 *glyphIndex, TsInt32 *sourceIndex, TsInt32 *offset)
{
    TsCaret caret;

    *sourceIndex = lineEntry->glyphIndex;
    *offset = TS_LEADING_EDGE;

    TsCaret_setInvalidCaret(&caret);

    caret.lineNumber = (TsInt32)(lineEntry - layout->displayListLines);

    if ((caret.lineNumber == layout->numLines - 1) && (lineEntry->lineLength <= 0))
    {
        /* case of an empty last line */
        caret.glyphIndex = 0;
        TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &caret);
        if (TS_OK != TsCaret_setXCoordBasedOnGlyphIndex(layout, &caret))
            return;

        *sourceIndex = caret.sourceIndex;
    }
    else if (x < TS_ADVANCE_BOX_X1(lineEntry))
    {
        /* case where the point is to the left of the line */
        getInfoForGraphemeAtBeginningOfLine(layout, caret.lineNumber, TS_LEFT_SIDE_OF_LINE, sourceIndex, offset);
    }
    else if (x >= TS_ADVANCE_BOX_X2(lineEntry))
    {
        /* case where the point is to the right of the line */
        getInfoForGraphemeAtEndOfLine(layout, caret.lineNumber, TS_RIGHT_SIDE_OF_LINE, sourceIndex, offset);
    }
    else
    {
        TsBool isRTL, multiLineGlyph;
        TsInt32 currX, nextX, currMidX;
        TsInt32 currGlyphIndex, prevGlyphIndex;
        TsDisplayListEntry *currGlyph;

        /* point is in the middle of the line */
        currMidX = 0;
        currX = 0;
        nextX = 0;
        multiLineGlyph = FALSE;
        prevGlyphIndex = 0;
        currGlyph = layout->displayList + lineEntry->glyphIndex;

        /* make sure we are at a grapheme start */
        while (((currGlyph->boundaryFlags & TS_GRAPHEME_START) == 0) &&
               (prevGlyphIndex < lineEntry->lineLength))
        {
            prevGlyphIndex++;
            currGlyph++;
        }

        *glyphIndex = caret.glyphIndex = prevGlyphIndex; /* tentative value */

        for (currGlyphIndex = prevGlyphIndex; currGlyphIndex <= lineEntry->lineLength; currGlyphIndex++, currGlyph++)
        {
            if (((currGlyph->boundaryFlags & TS_GRAPHEME_START) == 0) &&
                (currGlyphIndex < (lineEntry->lineLength - 1)))
            {
                continue;
            }

            if (currGlyphIndex < (lineEntry->lineLength - 1))
            {
                TsDisplayListEntry *nextGlyph;
                TsInt32 index;

                caret.glyphIndex = currGlyphIndex;
                caret.lineNumber = (TsInt32)(lineEntry - layout->displayListLines);
                *glyphIndex = caret.glyphIndex;

                TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &caret);

                currX = lineEntry->absLineOrigin.x + TsFixed_round(currGlyph->caretX);

                if (x < currX)
                {
                    currMidX = TS_INT32_DIV2(lineEntry->absLineOrigin.x + currX + 1); /* note: the plus one is for rounding */

                    isRTL = ((currGlyph->boundaryFlags & TS_RTL_GLYPH) != 0) ? TRUE : FALSE;
                    if ( ((x < currMidX) && isRTL) || ((x >= currMidX) && !isRTL) )
                        *offset = graphemeSize(layout, &caret);
                    break;
                }

                /* find the next index that is the start of a grapheme, this is the next visual boundary */
                nextGlyph = currGlyph;
                index = currGlyphIndex;

                nextGlyph++;
                index++;

                while (((nextGlyph->boundaryFlags & TS_GRAPHEME_START) == 0) && (index < lineEntry->lineLength))
                {
                    nextGlyph++;
                    index++;
                };

                if (index == lineEntry->lineLength)
                {
                    nextX = TS_ADVANCE_BOX_X2(lineEntry);

                    if (((nextGlyph->boundaryFlags & TS_GRAPHEME_START) == 0) &&
                        (caret.lineNumber != layout->numLines-1) &&
                        ((TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GLYPH & TsLayoutOptions_getLineBreakModel(layout->options)) != 0))
                    {
                        multiLineGlyph = TRUE;
                        break;
                    }

                }
                else
                    nextX = lineEntry->absLineOrigin.x + TsFixed_round((nextGlyph)->caretX);

                currMidX = TS_INT32_DIV2(currX + nextX + 1); /* note: the plus one is for rounding */
            }
            else
            {
                if ((currGlyphIndex != lineEntry->lineLength))
                {
                    currX = lineEntry->absLineOrigin.x + TsFixed_round(currGlyph->caretX);
                    nextX = TS_ADVANCE_BOX_X2(lineEntry);
                    currMidX = TS_INT32_DIV2(currX + nextX + 1); /* note: the plus one is for rounding */
                    caret.glyphIndex = currGlyphIndex;
                    TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &caret);
                }
                else
                {
                    /* we didn't find the start of the next grapheme on this line.
                       This could occur when line breaking is allowed at glyph boundaries, and a
                       grapheme has been split across multiple lines, so check for that case */
                    if ((TS_LINE_BREAK_BIT_OK_TO_BREAK_ON_GLYPH & TsLayoutOptions_getLineBreakModel(layout->options)) != 0)
                    {
                        multiLineGlyph = TRUE;
                        break;
                    }
                }
            }

            if ((currX == nextX) && (currGlyphIndex > 0) && (currGlyphIndex < lineEntry->lineLength))
                continue;

            if ((x >= currX) && (x < nextX))
            {
                isRTL = ((currGlyph->boundaryFlags & TS_RTL_GLYPH) != 0) ? TRUE : FALSE;
                if ( ((x < currMidX) && isRTL) || ((x >= currMidX) && !isRTL) )
                    *offset = graphemeSize(layout, &caret);
                break;
            }
        }

        if (multiLineGlyph)
        {
            /* handle unlikely case of a grapheme being split across two (or more) lines */
            TsInt32 origLine;

            origLine = caret.lineNumber;
            currGlyph = layout->displayList + lineEntry->glyphIndex + lineEntry->lineLength-1;
            while (((currGlyph->boundaryFlags & TS_GRAPHEME_START) == 0) &&
                (currGlyph >= layout->displayList))
            {
                currGlyph--;
            }

            caret.sourceIndex = currGlyph->sourceIndex;
            TsLayout_setCaretLogical(layout, &caret);

            TsCaret_setSourceIndexBasedOnGlyphIndex(layout, &caret);

            if (origLine != caret.lineNumber)
                nextLogicalFlag(layout, &caret, TS_GRAPHEME_START);
        }

        *sourceIndex = caret.sourceIndex;
    }
}

static TsResult
internalArrowUp(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 axis, TsInt32 *sourceIndex, TsInt32 *offset)
{
    if (lineNumber <= 0)
    {
        return (TS_ERR_POINT_NOT_IN_LAYOUT);
    }
    else
    {
        TsInt32 glyphIndex;
        TsDisplayListLineEntry *lineEntry;

        lineEntry = findLineAbove(layout, lineNumber, axis);

        getInfoGivenLineAndX(layout, lineEntry, axis, &glyphIndex, sourceIndex, offset);

        return (TS_OK);
    }
}

static TsResult
internalArrowDown(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 axis, TsInt32 *sourceIndex, TsInt32 *offset)
{
    if (lineNumber >= (layout->numLines - 1))
    {
        return (TS_ERR_POINT_NOT_IN_LAYOUT);
    }
    else
    {
        TsInt32 glyphIndex;
        TsDisplayListLineEntry *lineEntry;

        lineEntry = findLineBelow(layout, lineNumber, axis);

        getInfoGivenLineAndX(layout, lineEntry, axis, &glyphIndex, sourceIndex, offset);

        return (TS_OK);
    }
}

static TsDisplayListLineEntry *
findLineAbove(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 x)
{
    TsDisplayListLineEntry *lineEntry, *prev;
    TsInt32 origYoffset, origTextContainer;

    lineEntry = layout->displayListLines + lineNumber;
    origYoffset = lineEntry->absLineOrigin.y;
    origTextContainer = lineEntry->containerIndex;

    while (lineNumber > 0)
    {
        lineNumber--;
        lineEntry--;

        if (lineEntry->containerIndex < origTextContainer)
            break;

        if (lineEntry->absLineOrigin.y < origYoffset)
        {
            if (lineNumber == 0)
                break;

            prev = lineEntry - 1;

            if (prev->containerIndex < lineEntry->containerIndex)
                break;

            if ((prev->absLineOrigin.y < lineEntry->absLineOrigin.y) ||
                ( (TS_IS_ODD(lineEntry->bidiBaseLevel) && (x < TS_ADVANCE_BOX_X2(lineEntry))) ||
                    (!TS_IS_ODD(lineEntry->bidiBaseLevel) &&
                    ((TS_ADVANCE_BOX_X2(prev) < x) && (x >= TS_ADVANCE_BOX_X1(lineEntry))) ) ) )
            {
                break;
            }
        }
    }

    return lineEntry;
}

static TsDisplayListLineEntry *
findLineBelow(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 x)
{
    TsDisplayListLineEntry *lineEntry, *next;
    TsInt32 origYoffset, origTextContainer;

    lineEntry = layout->displayListLines + lineNumber;
    origYoffset = lineEntry->absLineOrigin.y;
    origTextContainer = lineEntry->containerIndex;

    while (lineNumber < (layout->numLines - 1))
    {
        lineNumber++;
        lineEntry++;

        if (lineEntry->containerIndex > origTextContainer)
            break;

        if (lineEntry->absLineOrigin.y > origYoffset)
        {
            if (lineNumber == (layout->numLines - 1))
                break;

            next = lineEntry + 1;

            if (next->containerIndex > lineEntry->containerIndex)
                break;

            if ((next->absLineOrigin.y > lineEntry->absLineOrigin.y) ||
                (( TS_IS_ODD(lineEntry->bidiBaseLevel)) && ( (x >= TS_ADVANCE_BOX_X1(lineEntry) &&
                                                            x > TS_ADVANCE_BOX_X2(next) ) ) )
                ||
                ((!TS_IS_ODD(lineEntry->bidiBaseLevel)) && ( x < TS_ADVANCE_BOX_X1(next) ) ))
            {
                break;
            }
        }
    }

    return lineEntry;
}


/******************************************************************************
 *
 * Exported functions
 *
 */

/* lint +fpn *//* be sure to check for NULL pointer issues in exported functions  */

TsResult
TsLayout_setSelection(TsLayout *layout, TsInt32 markIndex, TsInt32 pointIndex)
{
    TsResult result;
    TsCaret mark, point;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_IF_EDITING_NOT_ALLOWED_RETURN_ERR(layout);

    if (TsLayout_isEmpty(layout))
    {
        layout->mark.sourceIndex = 0;
        layout->point.sourceIndex = 0;

        if ((markIndex == 0) && (pointIndex == 0))
            return (TS_OK);
        else
            return (TS_ERR_POINT_NOT_IN_LAYOUT);
    }

    /* rogue case...getting called before compose */
    if (layout->fullText.textInfoArray == NULL)
    {
        layout->mark.sourceIndex = markIndex;
        layout->point.sourceIndex = pointIndex;
        return (TS_OK);
    }

    TsCaret_setInvalidCaret(&mark);
    TsCaret_setInvalidCaret(&point);

    mark.sourceIndex = MIN(markIndex, (layout->maxSourceIndexUsed + 1));

    result = TsLayout_setCaretLogical(layout, &mark);
    if (result != TS_OK)
        return (result);

    if (pointIndex != markIndex)
    {
        point.sourceIndex = MIN(pointIndex, (layout->maxSourceIndexUsed + 1));

        result = TsLayout_setCaretLogical(layout, &point);
        if (result != TS_OK)
            return (result);
    }
    else
    {
        point = mark;
    }

    layout->mark = mark;
    layout->point = point;

    if (layout->mark.sourceIndex < layout->point.sourceIndex)
    {
        layout->selectionMinSourceIndex = layout->mark.sourceIndex;
        layout->selectionMaxSourceIndex = layout->point.sourceIndex;
    }
    else
    {
        layout->selectionMinSourceIndex = layout->point.sourceIndex;
        layout->selectionMaxSourceIndex = layout->mark.sourceIndex;
    }

    return (TS_OK);
}

TsResult
TsLayout_getSelection(TS_CONST TsLayout *layout, TsInt32 *markIndex, TsInt32 *pointIndex)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(markIndex);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(pointIndex);
    TS_IF_EDITING_NOT_ALLOWED_RETURN_ERR(layout);

    *markIndex = layout->mark.sourceIndex;
    *pointIndex = layout->point.sourceIndex;

    if (*markIndex == TS_INVALID_CARET)
        *markIndex = 0;

    if (*pointIndex == TS_INVALID_CARET)
        *pointIndex = *markIndex;

    return (TS_OK);
}


TsResult
TsLayout_getValidPosition(TsLayout *layout, TsInt32 startIndex, TsInt32 startIndexOffset,
                          TsCaretPosition type, TsInt32 *resultIndex, TsInt32 *resultOffset)
{
    TsResult result;
    TsBool potentialTrailingeEdgeResult;
    TsCaret mark;
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *glyphEntry;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(resultIndex);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(resultOffset);
    TS_IF_EDITING_NOT_ALLOWED_RETURN_ERR(layout);
    if (TsLayout_isEmpty(layout))
        return (TS_ERR_POINT_NOT_IN_LAYOUT);

    TsCaret_setInvalidCaret(&mark);

    potentialTrailingeEdgeResult = motionCouldLandOnTrailingEdge(type);

    /* Determine the proper initial source index */
    if (type == TS_BEGIN_TEXT)
    {
        mark.sourceIndex = 0;
    }
    else if (type == TS_END_TEXT)
    {
        mark.sourceIndex = (layout->maxSourceIndexUsed + 1);
    }
    else
    {
        mark.sourceIndex = startIndex;
    }


    if (startIndexOffset != TS_LEADING_EDGE) 
    {
        if (((FALSE == potentialTrailingeEdgeResult) && (type != TS_MOVE_TO_GRAPHEME_START)) &&
        (type != TS_LINE_BREAK_TO_LEFT) && (type != TS_WORD_TO_LEFT) &&
        (type != TS_LINE_BREAK_TO_RIGHT) && (type != TS_WORD_TO_RIGHT))
        {
            mark.sourceIndex += startIndexOffset;
        }
        else if ((type == TS_MOVE_TO_GRAPHEME_END) ||(type == TS_MOVE_TO_GRAPHEME_START))
        {
            mark.sourceIndex += startIndexOffset - 1;
        }
    }


    /* Get the line number and glyph index */
    result = TsLayout_setCaretLogical(layout, &mark);
    if (result != TS_OK)
        return (result);

    /* dispatch to the function appropriate for the motion type */
    switch (type)
    {
    case TS_NEXT_LOGICAL_GRAPHEME:
        /* TsLayout_setCaretLogical() may have already bumped us up, especially
           if ligation occurred after an insertion at this index, so check where
           we really are before calling nextLogicalFlag() */
        if ((mark.sourceIndex <= startIndex+startIndexOffset) ||
           ((caret_getBoundaryFlags(layout, &mark) & TS_GRAPHEME_START) == 0))
        {
            result = nextLogicalFlag(layout, &mark, TS_GRAPHEME_START);
        }
        break;

    case TS_GRAPHEME_TO_RIGHT:
        result = getIndexofGraphemeToRight(layout, mark.lineNumber, mark.glyphIndex,
                                           mark.sourceIndex, startIndexOffset, FALSE, resultIndex, resultOffset);
        break;

    case TS_PREVIOUS_LOGICAL_GRAPHEME:
        result = prevLogicalFlag(layout, &mark, TS_GRAPHEME_START);
        break;

    case TS_GRAPHEME_TO_LEFT:
        result = getIndexofGraphemeToLeft(layout, mark.lineNumber, mark.glyphIndex,
                                          mark.sourceIndex, startIndexOffset, FALSE, resultIndex, resultOffset);
        break;

    /* ---------------------------------------- */

    case TS_NEXT_LOGICAL_WORD:
        result = nextLogicalFlag(layout, &mark, TS_WORD_START);
        break;

    case TS_WORD_TO_RIGHT:
        result = getVisualFlagIndex(layout, TS_WORD_TO_RIGHT, mark.lineNumber, mark.glyphIndex, mark.sourceIndex,
                                    startIndexOffset, TS_WORD_START, resultIndex, resultOffset);
        break;

    case TS_WORD_EDGE_TO_RIGHT:
        result = getVisualFlagIndex(layout, TS_WORD_TO_RIGHT, mark.lineNumber, mark.glyphIndex, mark.sourceIndex,
                                    startIndexOffset, TS_WORD_START | TS_WORD_END, resultIndex, resultOffset);
        break;

    case TS_PREVIOUS_LOGICAL_WORD:
        result = prevLogicalFlag(layout, &mark, TS_WORD_START);
        break;

    case TS_WORD_TO_LEFT:
        result = getVisualFlagIndex(layout, TS_WORD_TO_LEFT, mark.lineNumber, mark.glyphIndex, mark.sourceIndex,
                                    startIndexOffset, TS_WORD_START, resultIndex, resultOffset);
        break;

    case TS_WORD_EDGE_TO_LEFT:
        result = getVisualFlagIndex(layout, TS_WORD_TO_LEFT, mark.lineNumber, mark.glyphIndex, mark.sourceIndex,
                                startIndexOffset, TS_WORD_START | TS_WORD_END, resultIndex, resultOffset);
        break;

    /* ---------------------------------------- */

    case TS_NEXT_LOGICAL_LINE_BREAK:
        result = nextLogicalFlag(layout, &mark, TS_POTENTIAL_LINE_START);
        break;

    case TS_LINE_BREAK_TO_RIGHT:
        result = getVisualFlagIndex(layout, TS_LINE_BREAK_TO_RIGHT, mark.lineNumber, mark.glyphIndex,
                                    mark.sourceIndex, startIndexOffset, TS_POTENTIAL_LINE_START, resultIndex, resultOffset);
        break;

    case TS_PREVIOUS_LOGICAL_LINE_BREAK:
        result = prevLogicalFlag(layout, &mark, TS_POTENTIAL_LINE_START);
        break;

    case TS_LINE_BREAK_TO_LEFT:
        result = getVisualFlagIndex(layout, TS_LINE_BREAK_TO_LEFT, mark.lineNumber, mark.glyphIndex,
                                    mark.sourceIndex, startIndexOffset, TS_POTENTIAL_LINE_START, resultIndex, resultOffset);
        break;

    /* ---------------------------------------- */

    case TS_NEXT_LINE:
        result = internalArrowDown(layout, mark.lineNumber,
                                   (startIndexOffset == TS_LEADING_EDGE) ? mark.x_lead : mark.x_lag,
                                   resultIndex, resultOffset);
        break;

    case TS_PREVIOUS_LINE:
        result = internalArrowUp(layout, mark.lineNumber,
                                 (startIndexOffset == TS_LEADING_EDGE) ? mark.x_lead : mark.x_lag,
                                 resultIndex, resultOffset);
        break;

    /* ---------------------------------------- */

    case TS_BEGIN_TEXT:
    case TS_BEGIN_LINE:
    case TS_LEFT_SIDE_OF_LINE:
        result = getInfoForGraphemeAtBeginningOfLine(layout, mark.lineNumber, type, resultIndex, resultOffset);
        break;

    case TS_END_TEXT:
    case TS_END_LINE:
    case TS_RIGHT_SIDE_OF_LINE:
        result = getInfoForGraphemeAtEndOfLine(layout, mark.lineNumber, type, resultIndex, resultOffset);
        break;

    /* ---------------------------------------- */

    case TS_MOVE_TO_GRAPHEME_START:
        lineEntry = layout->displayListLines + mark.lineNumber;
        glyphEntry = layout->displayList + lineEntry->glyphIndex + mark.glyphIndex;
        if (mark.glyphIndex < lineEntry->lineLength)
        {
                mark.sourceIndex = glyphEntry->sourceIndex;
        }
        else
        {
            return (TS_ERR_POINT_NOT_IN_LAYOUT);
        }
        break;

    case TS_MOVE_TO_GRAPHEME_END:
        lineEntry = layout->displayListLines + mark.lineNumber;
        glyphEntry = layout->displayList + lineEntry->glyphIndex + mark.glyphIndex;
        if (mark.glyphIndex < lineEntry->lineLength)
        {
            *resultIndex = glyphEntry->sourceIndex;
            /* first find the index of next grapheme start to calculate the grapheme length of current grapheme */
            result = nextLogicalFlag(layout, &mark, TS_GRAPHEME_START);
            *resultOffset = mark.sourceIndex - *resultIndex ;
        }
        else
        {
            return (TS_ERR_POINT_NOT_IN_LAYOUT);
        }
        break;

    /* ---------------------------------------- */

    default:
        /* should never get here since all the TsCaretPosition enumerations are listed above */
        TS_ASSERT(0); /* Klocwork report 'unreachable code' here. We will leave this code in place
                         in case there is an error which causes it to be hit. */
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
        /* NOBREAK */
    }

    if ((potentialTrailingeEdgeResult) || (type == TS_WORD_TO_LEFT) || (type == TS_LINE_BREAK_TO_LEFT) ||
        (type == TS_LINE_BREAK_TO_RIGHT) || (type == TS_WORD_TO_RIGHT))
    {   /* the x coords of the caret at the new position have not been determined yet */
        TsCaret_setInvalidCaret(&mark);
        mark.sourceIndex = *resultIndex;
        TsLayout_setCaretLogical(layout, &mark);
    }
    else
    {   /* x coords are in mark (as well as the result index) */
        *resultIndex = mark.sourceIndex;
        *resultOffset = TS_LEADING_EDGE;
    }

    /* cache the new caret */
    if ((type != TS_BEGIN_TEXT) && (type != TS_END_TEXT))
    {
        layout->cache = mark;
    }

#if defined POSITION_DEBUGGING
    TS_PRINTF(("%d, %d --> ", startIndex, startIndexOffset));
    printMotionType(type);
    TS_PRINTF(("  --> %d, %d\n", *resultIndex, *resultOffset));
#endif

    if (result != TS_OK)
    {
        *resultIndex = startIndex;
        *resultOffset = startIndexOffset;
    }

    return (result);
}


TsResult
TsLayout_getIndexForXY(TS_CONST TsLayout *layout, TsInt32 x, TsInt32 y, TsInt32 *sourceIndex, TsInt32 *offset)
{
    TsInt32 line, closestLine, glyphIndex;
    TsPoint position, distance, minDistance;
    TsRect currAdvanceBox;
    TsDisplayListLineEntry *lineEntry;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(sourceIndex);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(offset);
    TS_IF_EDITING_NOT_ALLOWED_RETURN_ERR(layout);
    if (TsLayout_isEmpty(layout))
        return (TS_ERR_POINT_NOT_IN_LAYOUT);

    /* initialize values */
    *sourceIndex = 0;
    *offset = 0;

    position.x = x;
    position.y = y;

    /* First, find the line that point is on */
    lineEntry = layout->displayListLines;

    closestLine = 0;
    minDistance.x = TS_INT32_MAX;
    minDistance.y = TS_INT32_MAX;

    for (line = 0; line < layout->numLines; line++, lineEntry++)
    {
        currAdvanceBox = lineEntry->advanceBox;
        TsRect_offset(&currAdvanceBox, lineEntry->absLineOrigin.x, lineEntry->absLineOrigin.y);
        TsRect_getDistance(&currAdvanceBox, &position, &distance);
        if ((distance.y == 0) && (distance.x == 0))
        {
            closestLine = line;
            break;
        }
        else if (distance.y < minDistance.y)
        {
            minDistance = distance;
            closestLine = line;
        }
        else if (distance.y == minDistance.y)
        {
            if (distance.x < minDistance.x)
            {
                minDistance = distance;
                closestLine = line;
            }
        }
    }

    /* we know what line we are on, now find which glyph */
    lineEntry = layout->displayListLines + closestLine;

    getInfoGivenLineAndX(layout, lineEntry, x, &glyphIndex, sourceIndex, offset);

    return (TS_OK);
}


TsResult
TsLayout_arrowUp(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 axis,
                            TsInt32 *resultIndex, TsInt32 *resultIndexOffset)
{
    TsDisplayListLineEntry *lineEntry;
    TsInt32 glyphIndex;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(resultIndex);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(resultIndexOffset);
    TS_IF_EDITING_NOT_ALLOWED_RETURN_ERR(layout);

    if ((lineNumber < 0) || (lineNumber  > layout->numLines))
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
    if (lineNumber == 0)
        return (TS_ERR_POINT_NOT_IN_LAYOUT);
    if (TsLayout_isEmpty(layout))
        return (TS_ERR_POINT_NOT_IN_LAYOUT);

    lineEntry = findLineAbove(layout, lineNumber, axis);

    getInfoGivenLineAndX(layout, lineEntry, axis, &glyphIndex, resultIndex, resultIndexOffset);

    return (TS_OK);
}


TsResult
TsLayout_arrowDown(TS_CONST TsLayout *layout, TsInt32 lineNumber, TsInt32 axis,
                            TsInt32 *resultIndex, TsInt32 *resultIndexOffset)
{
    TsDisplayListLineEntry *lineEntry;
    TsInt32 glyphIndex;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(resultIndex);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(resultIndexOffset);
    TS_IF_EDITING_NOT_ALLOWED_RETURN_ERR(layout);

    if ((lineNumber < 0) || (lineNumber >= layout->numLines))
        return (TS_ERR_ARGUMENT_OUT_OF_RANGE);
    if (lineNumber == layout->numLines-1)
        return (TS_ERR_POINT_NOT_IN_LAYOUT);
    if (TsLayout_isEmpty(layout))
        return (TS_ERR_POINT_NOT_IN_LAYOUT);

    lineEntry = findLineBelow(layout, lineNumber, axis);

    getInfoGivenLineAndX(layout, lineEntry, axis, &glyphIndex, resultIndex, resultIndexOffset);

    return (TS_OK);
}

static void
setMarkToLeftEdgeOfLine(TS_CONST TsLayout *layout, TsCaret *mark)
{
    TsDisplayListLineEntry *lineEntry;

    lineEntry = layout->displayListLines + mark->lineNumber;

    mark->glyphIndex = 0;
    mark->x_lead = mark->x_lag = TS_ADVANCE_BOX_X1(lineEntry);
}

static void
setMarkToRightEdgeOfLine(TS_CONST TsLayout *layout, TsCaret *mark)
{
    TsDisplayListLineEntry *lineEntry;

    lineEntry = layout->displayListLines + mark->lineNumber;

    mark->glyphIndex = MAX((lineEntry->lineLength - 1), 0);
    mark->x_lead = mark->x_lag = TS_ADVANCE_BOX_X2(lineEntry);
}

static void setMarkToStartOfLine(TS_CONST TsLayout *layout, TsCaret *mark)
{
    TsDisplayListLineEntry *lineEntry;
    
    lineEntry = layout->displayListLines + mark->lineNumber;

    if(TS_IS_EVEN(lineEntry->bidiBaseLevel)) /* LTR */
    {
        setMarkToLeftEdgeOfLine(layout, mark);
    }
    else /* RTL */
    {
        setMarkToRightEdgeOfLine(layout, mark);
    }
}

static void setMarkToEndOfLine(TS_CONST TsLayout *layout, TsCaret *mark)
{
    TsDisplayListLineEntry *lineEntry;

    lineEntry = layout->displayListLines + mark->lineNumber;

    if(TS_IS_EVEN(lineEntry->bidiBaseLevel)) /* LTR */
    {
        setMarkToRightEdgeOfLine(layout, mark);
    }
    else /* RTL */
    {
        setMarkToLeftEdgeOfLine(layout, mark);
    } 
}

static void
getPrevLogicalGlyphOrStartOfLine(TS_CONST TsLayout *layout, TsCaret *mark)
{
    TsDisplayListLineEntry *lineEntry;
    TsInt32 origLineNumber;

    lineEntry = layout->displayListLines + mark->lineNumber;

    if(mark->sourceIndex == lineEntry->minSourceIndex)
    {
        setMarkToStartOfLine(layout, mark);
    }
    else
    {
        origLineNumber = mark->lineNumber;
        prevLogicalFlag(layout, mark, TS_GRAPHEME_START);
        if(mark->lineNumber != origLineNumber)
        {
            mark->lineNumber = origLineNumber;
            setMarkToStartOfLine(layout, mark);
        }
    }
}

static void
getNextLogicalGlyphOrEndOfLine(TS_CONST TsLayout *layout, TsCaret *mark)
{
    TsDisplayListLineEntry *lineEntry;
    TsInt32 origLineNumber;

    lineEntry = layout->displayListLines + mark->lineNumber;

    if(mark->sourceIndex == lineEntry->maxSourceIndex)
    {
        setMarkToEndOfLine(layout, mark);
    }
    else
    {
        origLineNumber = mark->lineNumber;
        nextLogicalFlag(layout, mark, TS_GRAPHEME_START);
        if(mark->lineNumber != origLineNumber)
        {
            mark->lineNumber = origLineNumber;
            setMarkToEndOfLine(layout, mark);
        }
    }
}

static TsBool
marksHaveDifferentDirections(TS_CONST TsLayout *layout, TS_CONST TsCaret *mark, TS_CONST TsCaret *mark2)
{
    TsInt32 direction, direction2;
    TsDisplayListLineEntry *lineEntry;
    TsDisplayListEntry *glyphEntry;

    lineEntry = layout->displayListLines + mark->lineNumber;
    glyphEntry = layout->displayList + lineEntry->glyphIndex + mark->glyphIndex;
    direction = glyphEntry->boundaryFlags & TS_RTL_GLYPH;

    lineEntry = layout->displayListLines + mark2->lineNumber;
    glyphEntry = layout->displayList + lineEntry->glyphIndex + mark2->glyphIndex;
    direction2 = glyphEntry->boundaryFlags & TS_RTL_GLYPH;
    
    return (TsBool)(direction != direction2);
}

static TsInt32
getAlternateCaretPosition(TS_CONST TsLayout *layout, TsBool isLeadingEdge, TsCaret *mark)
{
    TsCaret mark2;
    TsInt32 x;

    /* get the glyph entry for the relevent logically adjacent grapheme */
    mark2 = *mark; /* initialize */

    if(isLeadingEdge)
    {
        getPrevLogicalGlyphOrStartOfLine(layout, &mark2);
        x = mark2.x_lag;
        if((x != mark->x_lead) || marksHaveDifferentDirections(layout, mark, &mark2))
        {
            *mark = mark2;
        }
    }
    else /* is Lagging Edge */
    {
        getNextLogicalGlyphOrEndOfLine(layout, &mark2);
        x = mark2.x_lead;
        if((x != mark->x_lag) || marksHaveDifferentDirections(layout, mark, &mark2))
        {
            *mark = mark2;
        }
    }

    return x;
}

static TsInt32 getCaretYforEmptyLayout(TS_CONST TsLayout *layout, TS_CONST TsCaretInfo *info, TS_CONST TsFontStyle *style)
{
    TsFixed infoY;

    TsFixed spaceBefore = TsText_getLinePaddingBefore(layout->source, 0, NULL, NULL) +
                          TsText_getSpaceBefore(layout->source, 0, NULL, NULL);

    if(TsText_getLineSpacing(layout->source, 0, NULL, NULL) == TS_EXACT_LINE_SPACING)
    {
        TsFixed explicitBaseline = TsText_getLineSpacingBaseline(layout->source, 0, NULL, NULL);
        TsFixed lineSpacingAmount = TsText_getLineSpacingAmount(layout->source, 0, NULL, NULL);

        if (explicitBaseline == 0)
        {
            TsFixed scale, height;
            height = info->caretAscender + info->caretDescender;
            if(style != NULL)
                height += TsFontStyle_getFixedMetric(style, TS_FONT_LEADING);

            scale = TsFixed_div(lineSpacingAmount, height);
            infoY = TsFixed_mul(scale, info->caretAscender) + spaceBefore;
            return TsFixed_round(infoY);
        }

        infoY = MIN(explicitBaseline + TS_FIXED_ONE, lineSpacingAmount) + spaceBefore;
        return TsFixed_round(infoY);
    }

    infoY = info->caretAscender + spaceBefore;
    return TsFixed_round(infoY);
}

TsResult
TsLayout_getCaretInfo(TS_CONST TsLayout *layout, TsInt32 sourceIndex, TsInt32 sourceIndexOffset,
                            TsBool primary, TsCaretInfo *info)
{
    TsResult result;
    TsInt32 upperLimit, lowerLimit;
    TsCaret mark;
    TsFontStyle *style;
    TsDisplayListLineEntry *lineEntry;
    TsBool isLeadingEdge;
    TsText *text;
    TsInt32 alignment;
    TsTextDirection textDirection;
    TsTextContainerMap *containerMap;
    TsContainerParams container;

    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(layout);
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(info);
    TS_IF_EDITING_NOT_ALLOWED_RETURN_ERR(layout);

    TsCaret_setInvalidCaret(&mark);
    initCaretInfo(info);

    if (TsLayout_isEmpty(layout))
    {
        TsFixed leftIndent, rightIndent, firstLineIndent;

        style = TsText_getInternalFontStyle(layout->source, 0, NULL, NULL);
        if (style != NULL)
        {
            info->caretAscender  = TsFontStyle_getFixedMetric(style, TS_FONT_CURSOR_ASCENDER);
            info->caretDescender = TsFontStyle_getFixedMetric(style, TS_FONT_CURSOR_DESCENDER);
        }

        text = TsLayout_getText(layout);
        alignment = TsText_getAlignment(text, 0, NULL, NULL);

        textDirection = TsText_getTextDirection(text, 0, NULL, NULL);
        info->direction = textDirection;

        if((alignment == TS_ALIGN_DYNAMIC) ||
           (alignment == TS_ALIGN_OPPOSITE))
        {
            if((textDirection == TS_LTR_DIRECTION) || (textDirection == TS_NEUTRAL_DIRECTION))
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
        firstLineIndent = TsText_getIndent(text, 0, NULL, NULL);
        leftIndent = TsText_getLeftIndent(text, 0, NULL, NULL);
        rightIndent = TsText_getRightIndent(text, 0, NULL, NULL);

        TsText_releaseHandle(text);

        setCaretInfoFlags(layout, &mark, style, info);

        if (layout->mode != TS_LAYOUT_MODE_LINE_BASED)
        {
            containerMap = TsDynamicArray_element(&layout->containers, 0);
            if(containerMap == NULL)
            {
                if (style != NULL)
                    TsFontStyle_releaseHandle(style);
                return TS_ERR;
            }
            container = layout->containerParams;
            container.pointer = containerMap->container;

            if(alignment == TS_ALIGN_RIGHT)
            { 
                TsTextContainer_getSize(container.pointer, &container.sizeX, &container.sizeY);
                info->x = container.sizeX + containerMap->containerOrigin.x - TsFixed_round(rightIndent + firstLineIndent);
            }
            else if(alignment == TS_ALIGN_CENTER)
            {
                TsTextContainer_getSize(container.pointer, &container.sizeX, &container.sizeY);
                info->x = ((container.sizeX - TsFixed_round(leftIndent + rightIndent + firstLineIndent + firstLineIndent)) / 2) + containerMap->containerOrigin.x + TsFixed_round(leftIndent + firstLineIndent);
            }
            else
                info->x = containerMap->containerOrigin.x + TsFixed_round(firstLineIndent + leftIndent);

            info->y = containerMap->containerOrigin.y + getCaretYforEmptyLayout(layout, info, style);
        }
        else
        {
            TsInt32 compositionWidth= layout->lineCompParams.width;
            if(alignment == TS_ALIGN_RIGHT)
            { 
                info->x = compositionWidth - TsFixed_round(rightIndent + firstLineIndent);
            }
            else if(alignment == TS_ALIGN_CENTER)
            {
                info->x = ((compositionWidth - TsFixed_round(leftIndent + rightIndent + firstLineIndent + firstLineIndent)) / 2) + TsFixed_round(leftIndent + firstLineIndent);
            }
            else
                info->x = TsFixed_round(firstLineIndent + leftIndent);

            info->y = getCaretYforEmptyLayout(layout, info, style);
        }

        if (style != NULL)
            TsFontStyle_releaseHandle(style);

        return (TS_OK);
    }

    mark.sourceIndex = sourceIndex;

    result = TsLayout_setCaretLogical(layout, &mark);
    if (result != TS_OK)
        return result;

    if (mark.lineNumber >= layout->numLines)
        return (TS_ERR_INVALID_CARET); /* not to be confused with TS_INVALID_CARET */

    isLeadingEdge = (TsBool)(sourceIndexOffset == TS_LEADING_EDGE);
    lineEntry = layout->displayListLines + mark.lineNumber;

    if (primary)
    {   /* if the leading edge was requested, the x coordinate is leading edge */
        info->x = isLeadingEdge ? mark.x_lead : mark.x_lag;
    }
    else
    {
        info->x = getAlternateCaretPosition(layout, isLeadingEdge, &mark);
    }

    info->direction = caret_isRTL(layout, &mark) ? TS_RTL_DIRECTION : TS_LTR_DIRECTION;
    info->glyphIndex = mark.glyphIndex;
    info->lineNumber = mark.lineNumber;

    if (mark.sourceIndex < layout->maxSourceIndex)
        style = TsText_getInternalFontStyle(layout->source, mark.sourceIndex, NULL, NULL);
    else
        style = TsText_getInternalFontStyle(layout->source, layout->maxSourceIndex, NULL, NULL);

    /* determine the flags */
    setCaretInfoFlags(layout, &mark, style, info);

    if (style != NULL)
    {
        info->caretAscender = TsFontStyle_getFixedMetric(style, TS_FONT_CURSOR_ASCENDER);
        info->caretDescender = TsFontStyle_getFixedMetric(style, TS_FONT_CURSOR_DESCENDER);
    } /* else leave at defaults */

    upperLimit = TS_ADVANCE_BOX_Y1(lineEntry);
    lowerLimit = TS_ADVANCE_BOX_Y2(lineEntry);

    if (mark.glyphIndex >= lineEntry->lineLength)
    {
        /* handle end of line / empty line */
        if (mark.glyphIndex > 0)
            info->y = lineEntry->absLineOrigin.y + TsFixed_round(layout->displayList[lineEntry->glyphIndex + mark.glyphIndex - 1].glyphY);
        else
            info->y = upperLimit + TsFixed_round(lineEntry->baseline) + 1;
    }
    else
    {
        /* find the y of the current glyph */
        info->y = lineEntry->absLineOrigin.y + TsFixed_round(layout->displayList[lineEntry->glyphIndex + mark.glyphIndex].glyphY);
    }

    if (info->y < upperLimit)
        info->y = upperLimit;

    if (info->y + TsFixed_round(info->caretDescender) > lowerLimit)
        info->caretDescender = TsFixed_init(lowerLimit - info->y);
    if ((info->y+1) - TsFixed_round(info->caretAscender) < upperLimit)
        info->caretAscender = TsFixed_init(info->y+1 - upperLimit);

    if((TsBool)TsLayoutOptions_get1(layout->options, TS_LIMIT_BOUNDING_BOX_TO_COMP_WIDTH))
    {
        if (info->x < TS_ADVANCE_BOX_X1(lineEntry))
            info->x = TS_ADVANCE_BOX_X1(lineEntry);
        if (info->x > TS_ADVANCE_BOX_X2(lineEntry))
            info->x = TS_ADVANCE_BOX_X2(lineEntry);
    }

    if (style != NULL)
        TsFontStyle_releaseHandle(style);

    return result;
}

/*lint -fpn*/ /* turn off checking for NULL pointer issues */
