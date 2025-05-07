/*****************************************************************************
 *
 *  tslaydps.c  - Layout Diacritics Positioning System
 *
 *  Copyright (C) 2005, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "pvlayout.h"

#define getOrientationOfChar(origChar) \
            (TsUnicode_getMarkOrientation(mapPrivateUseThaiToNominalThai(origChar)))

/* #define IS_THAI(c) (((c >= 0x0E00) && (c <= 0x0E7F)) || ((c >= 0xF700) && (c <= 0xF71A))) */
#define IS_THAI_PRIVATE_USE(c) ((c >= 0xF700) && (c <= 0xF71A))
#define IS_THAI_WIDE_BASE(c) ((c == 0x0E1B) || (c == 0x0E1D) || (c == 0x0E1F) || (c == 0x0E28) || (c == 0x0E2C))
#define IS_THAI_TALL_BASE(c) ((c == 0x0E1B) || (c == 0x0E1D) || (c == 0x0E1F))
/* #define IS_THAI_SHORT_AND_WIDE_BASE(c) ((c == 0x0E28) || (c == 0x0E2C)) */
#define IS_KASRA_OR_KASRATAN(c) ((c == 0x064D) || (c == 0x0650))

/*
 *      Definitions intended to be safe for all implementations given the
 *      ANSI/ISO C standard that refers to shift operators (<< and >>)
 *      being undefined or implementation defined when the left argument of
 *      the operator has signed integral type and has negative value.
 *
 *      These "functions" are implemented as macros and they evaluate their
 *      arguments more than once so the arguments should never be
 *      expressions with side effects.
 */
#define TS_ONE_HALF_OF(x) (((x) < 0) ? -(TsInt32)((TsUInt32)(-(x)) >> 1) : (TsInt32)(((TsUInt32)(x)) >> 1))
#define TS_ONE_THIRD_OF(x) (((x) < 0) ? -(TsInt32)((TsUInt32)((-(x)) * 0x5556) >> 16) : (TsInt32)(((TsUInt32)((x) * 0x5556)) >> 16))
#define TS_ONE_FOURTH_OF(x) (((x) < 0) ? -(TsInt32)((TsUInt32)(-(x)) >> 2) : (TsInt32)(((TsUInt32)(x)) >> 2))

static TsUInt32
mapPrivateUseThaiToNominalThai(TsUInt32 origChar)
{
    TsUInt32 newChar;

    newChar = origChar;
    if(IS_THAI_PRIVATE_USE(origChar))
    {
        /* map the Thai private use area chars back to normal space */
        switch(origChar) /*lint -e744 suppress 'switch statement has no default' */
        {
            case 0xf700: newChar = 0x0e10; break;
            case 0xf701: newChar = 0x0e34; break;
            case 0xf702: newChar = 0x0e35; break;
            case 0xf703: newChar = 0x0e36; break;
            case 0xf704: newChar = 0x0e37; break;
            case 0xf705: newChar = 0x0e48; break;
            case 0xf706: newChar = 0x0e49; break;
            case 0xf707: newChar = 0x0e4a; break;
            case 0xf708: newChar = 0x0e4b; break;
            case 0xf709: newChar = 0x0e4c; break;
            case 0xf70a: newChar = 0x0e48; break;
            case 0xf70b: newChar = 0x0e49; break;
            case 0xf70c: newChar = 0x0e4a; break;
            case 0xf70d: newChar = 0x0e4b; break;
            case 0xf70e: newChar = 0x0e4c; break;
            case 0xf70f: newChar = 0x0e0d; break;
            case 0xf710: newChar = 0x0e31; break;
            case 0xf711: newChar = 0x0e4d; break;
            case 0xf712: newChar = 0x0e47; break;
            case 0xf713: newChar = 0x0e48; break;
            case 0xf714: newChar = 0x0e49; break;
            case 0xf715: newChar = 0x0e4a; break;
            case 0xf716: newChar = 0x0e4b; break;
            case 0xf717: newChar = 0x0e4c; break;
            case 0xf718: newChar = 0x0e38; break;
            case 0xf719: newChar = 0x0e39; break;
            case 0xf71a: newChar = 0x0e3a; break;
            /*  default:     newChar = origChar; break; */ /* Coverity reports dead code here. */
        }  /*lint +e744 */
    }
    return newChar;
}

static void
centerMarkHorizontally(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *base,
    TsInt32 baseX1,
    TsInt32 baseX2
)
{
    TsInt32 markWidth;
    TsInt32 baseWidth;
    TsInt32 xOffset;

    /* center horizontally relative to base */
    markWidth = mark->boundingBox.x2 - mark->boundingBox.x1;
    baseWidth = baseX2 - baseX1;
    xOffset = (TS_ONE_HALF_OF(baseWidth - markWidth) + base->boundingBox.x1) - mark->boundingBox.x1;
    mark->posDelta.u.place.xPlacement = (TsPACoord)(xOffset + base->posDelta.u.place.xPlacement);
}

static void
centerMarkVertically(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *base
)
{
    TsInt32 markHeight;
    TsInt32 baseHeight;
    TsInt32 yOffset;

    if(!TsUnicode_isBaseSpace(base->character))
    {
        /* center vertically relative to base */
        markHeight = mark->boundingBox.y2 - mark->boundingBox.y1;
        baseHeight = base->boundingBox.y2 - base->boundingBox.y1;
        yOffset = mark->boundingBox.y1 - (TS_ONE_HALF_OF(baseHeight - markHeight) + base->boundingBox.y1);
        mark->posDelta.u.place.yPlacement = (TsPACoord)(yOffset + base->posDelta.u.place.yPlacement);
    }

}
static void
alignMarkWithLeftEdge(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *base,
    TsInt32 baseX1
)
{
    TsInt32 xOffset;

    /* align with left edge of base */
    xOffset = baseX1 - mark->boundingBox.x1;
    mark->posDelta.u.place.xPlacement = (TsPACoord)(xOffset + base->posDelta.u.place.xPlacement);
}

static void
centerMarkWithRightEdge(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *base,
    TsInt32 baseX2
)
{
    TsInt32 xOffset;
    TsInt32 markMidPoint;

    markMidPoint = TS_ONE_HALF_OF(mark->boundingBox.x2 + mark->boundingBox.x1);

    xOffset = baseX2 - markMidPoint;
    mark->posDelta.u.place.xPlacement = (TsPACoord)(xOffset + base->posDelta.u.place.xPlacement);
}


static void
positionMarkOneThirdPastRightEdge(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *base,
    TsInt32 baseX2
)
{
    TsInt32 xOffset;
    TsInt32 oneThirdOfMarkWidth;

    oneThirdOfMarkWidth = TS_ONE_THIRD_OF(mark->boundingBox.x2 - mark->boundingBox.x1);
    xOffset = baseX2 - (mark->boundingBox.x2 - oneThirdOfMarkWidth);
    mark->posDelta.u.place.xPlacement = (TsPACoord)(xOffset + base->posDelta.u.place.xPlacement);
}

static void
positionMarkLeftOfRightEdgeByOneThird(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *base,
    TsInt32 baseX2
)
{
    TsInt32 xOffset;
    TsInt32 oneThirdOfMarkWidth;

    oneThirdOfMarkWidth = TS_ONE_THIRD_OF(mark->boundingBox.x2 - mark->boundingBox.x1);
    xOffset = baseX2 - (mark->boundingBox.x2 + oneThirdOfMarkWidth);
    mark->posDelta.u.place.xPlacement = (TsPACoord)(xOffset + base->posDelta.u.place.xPlacement);
}


static void
alignMarkWithRightEdge(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *base,
    TsInt32 baseX2
)
{
    TsInt32 xOffset;

    /* align with right edge of base */
    xOffset = baseX2 - mark->boundingBox.x2;
    mark->posDelta.u.place.xPlacement = (TsPACoord)(xOffset + base->posDelta.u.place.xPlacement);
}

static void
alignMarkWithRightOfHighestMark(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *highestMark)
{
    TsInt32 xOffset;

    xOffset = highestMark->boundingBox.x2 - mark->boundingBox.x2;
    mark->posDelta.u.place.xPlacement = (TsPACoord)(xOffset + highestMark->posDelta.u.place.xPlacement);
}

static void
positionMarkAboveHighestMark(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *highestMark,
    TsBool attached
)
{
    TsInt32 yOffset;
    TsInt32 verticalFudgeOffset;

    if(!TsUnicode_isBaseSpace(highestMark->character))
    {
        /* position mark above highest mark */
        yOffset = mark->boundingBox.y2 - highestMark->boundingBox.y1;
        if(attached)
            verticalFudgeOffset = 0;
        else
            verticalFudgeOffset = MAX(TS_ONE_THIRD_OF(mark->boundingBox.y2 - mark->boundingBox.y1), 1);

        mark->posDelta.u.place.yPlacement = (TsPACoord)(yOffset + highestMark->posDelta.u.place.yPlacement + verticalFudgeOffset);
    }
}

static void
positionMarkBelowLowestMark(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *lowestMark,
    TsBool attached
)
{
    TsInt32 yOffset;
    TsInt32 verticalFudgeOffset;

    if(!TsUnicode_isBaseSpace(lowestMark->character))
    {
        /* position mark below lowest mark */
        yOffset = mark->boundingBox.y1 - lowestMark->boundingBox.y2;
        if(attached)
            verticalFudgeOffset = 0;
        else
            verticalFudgeOffset = -MAX(TS_ONE_THIRD_OF(mark->boundingBox.y2 - mark->boundingBox.y1), 1);

        mark->posDelta.u.place.yPlacement = (TsPACoord)(yOffset + lowestMark->posDelta.u.place.yPlacement + verticalFudgeOffset);
    }
}


static void
alignMarkWithTopEdge(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *base
)
{
    TsInt32 yOffset;

    if(!TsUnicode_isBaseSpace(base->character))
    {
        yOffset = mark->boundingBox.y1 - base->boundingBox.y1;
        mark->posDelta.u.place.yPlacement = (TsPACoord)(yOffset + base->posDelta.u.place.yPlacement);
    }
}

static void
positionMarkOneThirdAboveTopEdge(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *base
)
{
    TsInt32 yOffset;
    TsInt32 oneThirdOfMarkHeight;

    if(!TsUnicode_isBaseSpace(base->character))
    {
        oneThirdOfMarkHeight = TS_ONE_THIRD_OF(mark->boundingBox.y2 - mark->boundingBox.y1);
        yOffset = (mark->boundingBox.y1 + oneThirdOfMarkHeight) - base->boundingBox.y1;
        mark->posDelta.u.place.yPlacement = (TsPACoord)(yOffset + base->posDelta.u.place.yPlacement);
    }
}

static void
positionMarkOneFourthAboveTopEdge(
    TsTextProcessInfo *mark,
    TS_CONST TsTextProcessInfo *base
)
{
    TsInt32 yOffset;
    TsInt32 oneFourthOfMarkHeight;

    if(!TsUnicode_isBaseSpace(base->character))
    {
        oneFourthOfMarkHeight = TS_ONE_FOURTH_OF(mark->boundingBox.y2 - mark->boundingBox.y1);
        yOffset = (mark->boundingBox.y1 + oneFourthOfMarkHeight) - base->boundingBox.y1;
        mark->posDelta.u.place.yPlacement = (TsPACoord)(yOffset + base->posDelta.u.place.yPlacement);
    }
}

static TsResult
positionMarkRelativeToBase(
    TS_CONST TsLayout *layout,
    TsTextProcessInfo *mark,
    TsTextProcessInfo *highestMark,
    TsTextProcessInfo *lowestMark,
    TsTextProcessInfo *base,
    TsMarkOrientation orientation
)
{
    TsInt32 baseX1, baseX2;
    TsBool  attached;

    /*
     * Need the bounding box to be the actual bb for the all glyphs passed in
     */
    if (   !TS_GET_FLAG(mark->flags, TS_TPI_FLAG_BB_EXACT)
        || !TS_GET_FLAG(highestMark->flags, TS_TPI_FLAG_BB_EXACT)
        || !TS_GET_FLAG(lowestMark->flags, TS_TPI_FLAG_BB_EXACT)
        || !TS_GET_FLAG(base->flags, TS_TPI_FLAG_BB_EXACT))
    {
        TsInt32 i;
        TsFontStyleWithRange fontStyle;
        TsGlyphMetrics metrics;
        TsTextProcessInfo* glyphs[4];

        glyphs[0] = lowestMark;
        glyphs[1] = base;
        glyphs[2] = mark;
        glyphs[3] = highestMark;

        /* get the fontstyle (at lowest mark) */
        fontStyle.pointer = TsText_getInternalFontStyle(layout->source, lowestMark->sourceIndex, &fontStyle.startIndex, &fontStyle.endIndex);
        if (fontStyle.pointer == NULL)
        {
            return TS_ERR_DATA_HAS_NULL_PTR;
        }

        for (i = 0; i < 4; i++)
        {
            if (!TS_GET_FLAG(glyphs[i]->flags, TS_TPI_FLAG_BB_EXACT))
            {
                TsResult result;

                if(TS_NOT_IN_RANGE(glyphs[i]->sourceIndex, fontStyle.startIndex, fontStyle.endIndex))
                {
                    TsFontStyle_releaseHandle(fontStyle.pointer);
                    fontStyle.pointer = TsText_getInternalFontStyle(layout->source, glyphs[i]->sourceIndex, &fontStyle.startIndex, &fontStyle.endIndex);
                    if (fontStyle.pointer == NULL)
                    {
                        return TS_ERR_DATA_HAS_NULL_PTR;
                    }
                }

                result = TsFontStyle_getGlyphMetrics(fontStyle.pointer, glyphs[i]->glyphID, &metrics);

                if (result == TS_ERR_GLYPHMAP_NOT_FOUND)
                {
                    result = TS_OK;
                }

                if (result != TS_OK)
                {
                    TsFontStyle_releaseHandle(fontStyle.pointer);
                    return result;
                }

                glyphs[i]->boundingBox = metrics.boundingBox;
                TS_CLEAR_FLAG(glyphs[i]->flags, TS_TPI_FLAG_BB_MAX);
                TS_SET_FLAG(glyphs[i]->flags, TS_TPI_FLAG_BB_EXACT);
            }
        }

        TsFontStyle_releaseHandle(fontStyle.pointer);
    }

    if(TsUnicode_isBaseSpace(base->character))
    {
        baseX1 = 0;
        baseX2 = TsFixed_round(base->advance.x);
    } else
    {
        baseX1 = base->boundingBox.x1;
        baseX2 = base->boundingBox.x2;
    }

    attached = FALSE;
    switch(orientation)
    {
        case MARK_ABOVE_CENTERED_OVER_BASE:
            centerMarkHorizontally(mark, base, baseX1, baseX2);
            positionMarkAboveHighestMark(mark, highestMark, attached);
            break;
        case MARK_ABOVE_CENTERED_OVER_BASE_ATTACHED:
            attached = TRUE;
            centerMarkHorizontally(mark, base, baseX1, baseX2);
            positionMarkAboveHighestMark(mark, highestMark, attached);
            break;

        case MARK_ABOVE_CENTERED_OVER_BASE_ALIGNED_AND_TOP_ALIGNED:
            centerMarkHorizontally(mark, base, baseX1, baseX2);
            alignMarkWithTopEdge(mark, base);
            break;

        case MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_AND_TOP_ALIGNED:
            positionMarkLeftOfRightEdgeByOneThird(mark, base, baseX2);
            alignMarkWithTopEdge(mark, base);
            break;

        case MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_AND_ONE_THIRD_ABOVE_EDGE:
            positionMarkLeftOfRightEdgeByOneThird(mark, base, baseX2);
            positionMarkOneThirdAboveTopEdge(mark, base);
            break;

        case MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_ATTACHED:
            positionMarkLeftOfRightEdgeByOneThird(mark, base, baseX2);
            attached = TRUE;
            positionMarkAboveHighestMark(mark, highestMark, attached);
            break;

        case MARK_ABOVE_ALIGNED_WITH_RIGHT_OF_HIGHEST_MARK:
            alignMarkWithRightOfHighestMark(mark, highestMark);
            positionMarkAboveHighestMark(mark, highestMark, attached);
            break;

        case MARK_ABOVE_LEFT_ALIGNED:
            alignMarkWithLeftEdge(mark, base, baseX1);
            positionMarkAboveHighestMark(mark, highestMark, attached);
            break;
        case MARK_ABOVE_RIGHT_ALIGNED:
            alignMarkWithRightEdge(mark, base, baseX2);
            positionMarkAboveHighestMark(mark, highestMark, attached);
            break;
        case MARK_ABOVE_RIGHT_ATTACHED:
            attached = TRUE;
            alignMarkWithRightEdge(mark, base, baseX2);
            positionMarkAboveHighestMark(mark, highestMark, attached);
            break;
        case MARK_ABOVE_NO_HORIZONTAL_ADJUSTMENT:
            positionMarkAboveHighestMark(mark, highestMark, attached);
            break;

        case MARK_CENTERED_OR_RIGHT_AND_ONE_FOURTH_ABOVE_TOP_EDGE:
            if((base->boundingBox.x2 - base->boundingBox.x1) > (mark->boundingBox.x2 - mark->boundingBox.x1))
            {
                alignMarkWithRightEdge(mark, base, baseX2);
            }
            else
            {
                centerMarkHorizontally(mark, base, baseX1, baseX2);
            }
            positionMarkOneFourthAboveTopEdge(mark, base);
            break;

        case MARK_BELOW_CENTERED_UNDER_BASE:
            centerMarkHorizontally(mark, base, baseX1, baseX2);
            positionMarkBelowLowestMark(mark, lowestMark, attached);
            break;
        case MARK_BELOW_CENTERED_UNDER_BASE_ATTACHED:
            attached = TRUE;
            centerMarkHorizontally(mark, base, baseX1, baseX2);
            positionMarkBelowLowestMark(mark, lowestMark, attached);
            break;
        case MARK_BELOW_LEFT_ALIGNED:
            alignMarkWithLeftEdge(mark, base, baseX1);
            positionMarkBelowLowestMark(mark, lowestMark, attached);
            break;
        case MARK_BELOW_RIGHT_ALIGNED:
            alignMarkWithRightEdge(mark, base, baseX2);
            positionMarkBelowLowestMark(mark, lowestMark, attached);
            break;
        case MARK_BELOW_RIGHT_ALIGNED_ATTACHED:
            attached = TRUE;
            alignMarkWithRightEdge(mark, base, baseX2);
            positionMarkBelowLowestMark(mark, lowestMark, attached);
            break;
        case MARK_CENTERED:
            centerMarkHorizontally(mark, base, baseX1, baseX2);
            centerMarkVertically(mark, base);
            break;
        case MARK_ABOVE_RIGHT_CENTERED_OVER_RIGHT_EDGE:
            centerMarkWithRightEdge(mark, base, baseX2);
            positionMarkAboveHighestMark(mark, highestMark, attached);
            break;
        case MARK_ABOVE_RIGHT_JUTTING_OUT_ONE_THIRD:
            positionMarkOneThirdPastRightEdge(mark, base, baseX2);
            positionMarkAboveHighestMark(mark, highestMark, attached);
            break;
        case MARK_HORIZONTALLY_CENTERED:
            centerMarkHorizontally(mark, base, baseX1, baseX2);
            break;
        case MARK_LEFT:
            alignMarkWithLeftEdge(mark, base, baseX1);
            break;
        case MARK_RIGHT:
            alignMarkWithRightEdge(mark, base, baseX2);
            break;
    }

    return TS_OK;
}

static TsBool
isOrientationAbove(TsMarkOrientation orientation)
{
    TsBool isAbove;

    isAbove = FALSE;
    switch(orientation)
    {
        case MARK_ABOVE_CENTERED_OVER_BASE:
        case MARK_ABOVE_CENTERED_OVER_BASE_ATTACHED:
        case MARK_ABOVE_LEFT_ALIGNED:
        case MARK_ABOVE_RIGHT_ALIGNED:
        case MARK_ABOVE_RIGHT_ATTACHED:
        case MARK_ABOVE_RIGHT_CENTERED_OVER_RIGHT_EDGE:
        case MARK_ABOVE_NO_HORIZONTAL_ADJUSTMENT:
        case MARK_ABOVE_RIGHT_JUTTING_OUT_ONE_THIRD:
        case MARK_ABOVE_CENTERED_OVER_BASE_ALIGNED_AND_TOP_ALIGNED:
        case MARK_ABOVE_ALIGNED_WITH_RIGHT_OF_HIGHEST_MARK:
        case MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_AND_TOP_ALIGNED:
        case MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_AND_ONE_THIRD_ABOVE_EDGE:
        case MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_ATTACHED:
        case MARK_CENTERED_OR_RIGHT_AND_ONE_FOURTH_ABOVE_TOP_EDGE:
            isAbove = TRUE;
            break;

        case MARK_BELOW_CENTERED_UNDER_BASE:
        case MARK_BELOW_CENTERED_UNDER_BASE_ATTACHED:
        case MARK_BELOW_LEFT_ALIGNED:
        case MARK_BELOW_RIGHT_ALIGNED:
        case MARK_BELOW_RIGHT_ALIGNED_ATTACHED:
        case MARK_CENTERED:
        case MARK_HORIZONTALLY_CENTERED:
        case MARK_LEFT:
        case MARK_RIGHT:
            isAbove = FALSE;
    }
    return isAbove;
}

static TsBool
isOrientationBelow(TsMarkOrientation orientation)
{
    TsBool isBelow;

    isBelow = FALSE;
    switch(orientation)
    {
        case MARK_ABOVE_CENTERED_OVER_BASE:
        case MARK_ABOVE_CENTERED_OVER_BASE_ATTACHED:
        case MARK_ABOVE_LEFT_ALIGNED:
        case MARK_ABOVE_RIGHT_ALIGNED:
        case MARK_ABOVE_RIGHT_ATTACHED:
        case MARK_ABOVE_RIGHT_CENTERED_OVER_RIGHT_EDGE:
        case MARK_ABOVE_NO_HORIZONTAL_ADJUSTMENT:
        case MARK_ABOVE_RIGHT_JUTTING_OUT_ONE_THIRD:
        case MARK_ABOVE_CENTERED_OVER_BASE_ALIGNED_AND_TOP_ALIGNED:
        case MARK_ABOVE_ALIGNED_WITH_RIGHT_OF_HIGHEST_MARK:
        case MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_AND_TOP_ALIGNED:
        case MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_AND_ONE_THIRD_ABOVE_EDGE:
        case MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_ATTACHED:
        case MARK_CENTERED_OR_RIGHT_AND_ONE_FOURTH_ABOVE_TOP_EDGE:
            isBelow = FALSE;
            break;

        case MARK_BELOW_CENTERED_UNDER_BASE:
        case MARK_BELOW_CENTERED_UNDER_BASE_ATTACHED:
        case MARK_BELOW_LEFT_ALIGNED:
        case MARK_BELOW_RIGHT_ALIGNED:
        case MARK_BELOW_RIGHT_ALIGNED_ATTACHED:
            isBelow = TRUE;
            break;

        case MARK_CENTERED:
        case MARK_HORIZONTALLY_CENTERED:
        case MARK_LEFT:
        case MARK_RIGHT:
            isBelow = FALSE;
            break;
    }
    return isBelow;
}

void
TsLayout_zeroOutDiacriticsAdvanceWidths(TS_CONST TsLayout * layout)
{
    /* Since the main DPS code does not get called until after line layout is done, we need to do this now: */
    TsInt32 index;
    TsTextProcessInfo *currChar;
    TsInt32 startIndex,  endIndex;
    TsBool isBaseCharValid = TRUE;

    if(layout->chunkOfText.textInfoArrayLen == 0)
        return;

    startIndex = 0;
    endIndex = layout->chunkOfText.textInfoArrayLen - 1;

    currChar = &layout->chunkOfText.textInfoArray[startIndex];


    for (index = startIndex; index <= endIndex; index++, currChar++)
    {
        if(((currChar->boundaryFlags & TS_GPOS_OR_KERX_PROCESSED) == 0)   /* not already really GPOS'd */
           && (!TS_EXCLUDE_FROM_DPS(currChar->character)))                /* and do not apply DPS to scripts that require OpenType or AAT shaping */
        {
            if ((currChar->glyphID != TsGlyphID_MissingGlyph)             /* and not a missing glyph */
            && (TsUnicode_isNonSpacing(currChar->character) || TsUnicode_isEnclosingMark(currChar->character)))             /* and is a nonspacing mark */
            {
                if(isBaseCharValid)                                       /* if base char is not excluded from DPS or Kerx/GPOS has not been applied */
                {
                    currChar->advance.x = 0; /* zero out the advance width */
                }
            }
            else
            {
                isBaseCharValid = TRUE;
            }
        }
        else
        {
            isBaseCharValid = FALSE;
        }
    }
}

TsResult
TsLayout_positionDiacritics(TS_CONST TsLayout * layout)
{
    TsInt32 index;
    TsInt32 baseCharIndex;
    TsTextProcessInfo *currChar;
    TsTextProcessInfo *prevChar;
    TsTextProcessInfo *baseChar;
    TsTextProcessInfo *highestMark;
    TsTextProcessInfo *lowestMark;
    TsMarkOrientation orientation;
    TsUInt32 nominalChar;
    TsInt32 startIndex,  endIndex;
    TsResult result;
    TsBool isBaseCharValid;

    startIndex = layout->lineCompParams.startIndex;
    endIndex = layout->lineCompParams.endIndex;

    currChar = &layout->fullText.textInfoArray[startIndex];
    baseChar = currChar;
    baseCharIndex = 0;
    isBaseCharValid = TRUE;

    highestMark = baseChar;
    lowestMark = baseChar;
    prevChar = currChar;

    for (index = startIndex; index <= endIndex; index++, currChar++)
    {
        /* Note: the code below excludes Indic characters from DPS
                 processing because DPS is not intended for use with
                 Indic scripts. WTLE requires OpenType tables for Indic
                 script support and if the font has GSUB, but not GPOS
                 for the Indic script it is because no positioning is
                 needed. */
        if(((currChar->boundaryFlags & TS_GPOS_OR_KERX_PROCESSED) == 0) /* not already really GPOS'd */
           && (!TS_EXCLUDE_FROM_DPS(currChar->character))) /* and do not apply DPS to scripts that require OpenType or AAT shaping */
        {
            if((TsUnicode_isNonSpacing(currChar->character) || TsUnicode_isEnclosingMark(currChar->character)) &&     /* a nonspacing mark */
                (currChar->glyphID != TsGlyphID_MissingGlyph)) /* and not a missing glyph */
            {
                if(isBaseCharValid) /* if base char is not excluded from DPS or Kerx/GPOS has not been applied */
                {
                    currChar->advance.x = 0;

                    TsPositionAdjust_defaultPos(&currChar->posDelta);
                    currChar->posDelta.indexType = TS_POSADJ_COMBINING;
                    currChar->posDelta.index = (TsInt8)(baseCharIndex - index);

                    if(index != 0)
                    {
                        orientation = getOrientationOfChar(currChar->character);
                        if(isOrientationAbove(orientation))
                        {
                            if(IS_THAI_WIDE_BASE(baseChar->character))
                            {
                                if(highestMark == baseChar)
                                {
                                    nominalChar = mapPrivateUseThaiToNominalThai(currChar->character);
                                    switch(nominalChar)
                                    {
                                        case 0x0E48:
                                        case 0x0E4B:
                                        case 0x0E4D:
                                        case 0x0E4E:
                                            if(IS_THAI_TALL_BASE(baseChar->character))
                                                orientation = MARK_ABOVE_CENTERED_OVER_BASE_ALIGNED_AND_TOP_ALIGNED;
                                            else
                                                orientation = MARK_ABOVE_CENTERED_OVER_BASE;
                                            break;
                                        case 0x0E47:
                                        case 0x0E49:
                                        case 0x0E4A:
                                        case 0x0E4C:
                                            if(IS_THAI_TALL_BASE(baseChar->character))
                                                orientation = MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_AND_ONE_THIRD_ABOVE_EDGE;
                                            else
                                                orientation = MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_ATTACHED;
                                            break;
                                        default:
                                            if(IS_THAI_TALL_BASE(baseChar->character))
                                                orientation = MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_AND_TOP_ALIGNED;
                                            else
                                                orientation = MARK_ABOVE_LEFT_OF_RIGHT_EDGE_BY_ONE_THIRD_ATTACHED;
                                            break;
                                    }
                                } else
                                {
                                    baseChar = highestMark;
                                }
                            }
                        }
                        if
                        (
                            IS_KASRA_OR_KASRATAN(currChar->character) &&
                            TsUnicode_isNonSpacing(prevChar->character) &&
                            isOrientationAbove(getOrientationOfChar(prevChar->character))
                        )
                        {
                            /* back up and bump any preceding mark above to be above the KASRA/KASRATAN */
                            highestMark = baseChar;
                            orientation = MARK_ABOVE_CENTERED_OVER_BASE;
                            result = positionMarkRelativeToBase(layout, currChar, highestMark, lowestMark, baseChar, orientation);
                            TS_CHECK_RESULT(result);
                            highestMark = currChar;
                            result = positionMarkRelativeToBase(layout, prevChar, highestMark, lowestMark, baseChar, orientation);
                            TS_CHECK_RESULT(result);
                        }
                        else
                        {
                            result = positionMarkRelativeToBase(layout, currChar, highestMark, lowestMark, baseChar, orientation);
                            TS_CHECK_RESULT(result);
                        }

                        if(isOrientationAbove(orientation))
                        {
                            highestMark = currChar;
                        } else if(isOrientationBelow(orientation))
                        {
                            lowestMark = currChar;
                        }
                    }
                }
            } else
            {
                if(currChar->character == TS_CHAR_THAI_VOWEL_SIGN_SARA_AM)
                {
                    /* back up and bump up height of any preceding mark above to be above the SARA AM */
                    if(TsUnicode_isNonSpacing(prevChar->character))
                    {
                        orientation = getOrientationOfChar(prevChar->character);
                        if(isOrientationAbove(orientation))
                        {
                            orientation = MARK_ABOVE_NO_HORIZONTAL_ADJUSTMENT;
                            result = positionMarkRelativeToBase(layout, prevChar, currChar, currChar, currChar, orientation);
                            TS_CHECK_RESULT(result);
                        }
                    }
                }
                if(currChar->glyphID != TsGlyphID_NOP)
                {
                    baseChar = currChar;
                    baseCharIndex = index;
                    isBaseCharValid = TRUE;

                    highestMark = baseChar;
                    lowestMark = baseChar;
                }
            }
            prevChar = currChar;
        }
        else
        {
            isBaseCharValid = FALSE;
        }
    }
    return TS_OK;
}
