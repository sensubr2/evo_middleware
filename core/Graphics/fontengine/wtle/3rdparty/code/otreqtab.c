/*****************************************************************************
 *
 *  otreqtab.c - OpenType "required table" utilities.
 *
 *  Copyright (C) 2004, 2008 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "otcopy.h"
#include "otreqtab.h"


TsUInt8 *
TsOthead_init(TsOthead *head, TsUInt8 *begin, TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(begin);  /* rid of warning */

    if ((head == NULL) || (b == NULL))
    {
        TS_ASSERT(0);
        return(NULL);
    }

    head->version = TS_COPYL(b);
    head->fontRevision = TS_COPYL(b);
    head->checkSumAdjustment = TS_COPYL(b);
    head->magicNumber = TS_COPYL(b);
    head->flags = (TsUInt16)TS_COPYW(b);
    head->unitsPerEm = (TsUInt16)TS_COPYW(b);
    head->created[0] = TS_COPYL(b);
    head->created[1] = TS_COPYL(b);
    head->modified[0] = TS_COPYL(b);
    head->modified[1] = TS_COPYL(b);
    head->xMin = (TsInt16)TS_COPYW(b);
    head->yMin = (TsInt16)TS_COPYW(b);
    head->xMax = (TsInt16)TS_COPYW(b);
    head->yMax = (TsInt16)TS_COPYW(b);
    head->macStyle = (TsUInt16)TS_COPYW(b);
    head->lowestRecPPEM = (TsUInt16)TS_COPYW(b);
    head->fontDirectionHint = (TsInt16)TS_COPYW(b);
    head->indexToLocFormat = (TsInt16)TS_COPYW(b);
    head->glyphDataFormat = (TsUInt16)TS_COPYW(b);

    return(b);
}

TsUInt8 *
TsOtHhea_init(TsOtHhea *hhea, TsUInt8 *begin, TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(begin);  /* rid of warning */

    if ((hhea == NULL) || (b == NULL))
    {
        TS_ASSERT(0);
        return(NULL);
    }

    hhea->version = TS_COPYL(b);
    hhea->ascender = (TsInt16)TS_COPYW(b);
    hhea->descender = (TsInt16)TS_COPYW(b);
    hhea->lineGap = (TsInt16)TS_COPYW(b);
    hhea->advanceWidthMax = TS_COPYW(b);
    hhea->minLeftSideBearing = (TsInt16)TS_COPYW(b);
    hhea->minRightSideBearing = (TsInt16)TS_COPYW(b);
    hhea->xMaxExtent = (TsInt16)TS_COPYW(b);
    hhea->caretSlopeRise = (TsInt16)TS_COPYW(b);
    hhea->caretSlopeRun = (TsInt16)TS_COPYW(b);
    hhea->caretOffset = (TsInt16)TS_COPYW(b);
    hhea->reserved1 = TS_COPYW(b);
    hhea->reserved2 = TS_COPYW(b);
    hhea->reserved3 = TS_COPYW(b);
    hhea->reserved4 = TS_COPYW(b);
    hhea->metricDataFormat = (TsInt16)TS_COPYW(b);
    hhea->numberOfHMetrics = TS_COPYW(b);

    return(b);
}

TsUInt8 *
TsOtOS_2_init(TsOtOS_2 *os2, TsUInt8 *begin, TsUInt8 *b)
{
    TsIndex i;

    TS_UNUSED_PARAMETER(begin);  /* rid of warning */

    if ((os2 == NULL) || (b == NULL))
    {
        TS_ASSERT(0);
        return(NULL);
    }

    os2->version = TS_COPYW(b);
    os2->xAvgCharWidth = (TsInt16)TS_COPYW(b);
    os2->usWeightClass = TS_COPYW(b);
    os2->usWidthClass = TS_COPYW(b);
    os2->fsType = TS_COPYW(b);
    os2->ySubscriptXSize = (TsInt16)TS_COPYW(b);
    os2->ySubscriptYSize = (TsInt16)TS_COPYW(b);
    os2->ySubscriptXOffset = (TsInt16)TS_COPYW(b);
    os2->ySubscriptYOffset = (TsInt16)TS_COPYW(b);
    os2->ySuperscriptXSize = (TsInt16)TS_COPYW(b);
    os2->ySuperscriptYSize = (TsInt16)TS_COPYW(b);
    os2->ySuperscriptXOffset = (TsInt16)TS_COPYW(b);
    os2->ySuperscriptYOffset = (TsInt16)TS_COPYW(b);
    os2->yStrikeoutSize = (TsInt16)TS_COPYW(b);
    os2->yStrikeoutPosition = (TsInt16)TS_COPYW(b);
    os2->sFamilyClass = (TsInt16)TS_COPYW(b);

    for (i = 0; i < 10; i++)
    {
        os2->panose[i] = *b++;
    }
    os2->ulUnicodeRange1 = TS_COPYL(b);
    os2->ulUnicodeRange2 = TS_COPYL(b);
    os2->ulUnicodeRange3 = TS_COPYL(b);
    os2->ulUnicodeRange4 = TS_COPYL(b);

    for (i = 0; i < 4; i++)
    {
        os2->achVendID[i] = (TsChar)*b++;
    }
    os2->fsSelection = TS_COPYW(b);
    os2->usFirstCharIndex = TS_COPYW(b);
    os2->usLastCharIndex = TS_COPYW(b);

    /* FYI ... V1.66 has these 3 as unsigned short, they really are short */
    os2->sTypoAscender = (TsInt16)TS_COPYW(b);
    os2->sTypoDescender = (TsInt16)TS_COPYW(b);
    os2->sTypoLineGap = (TsInt16)TS_COPYW(b);

    os2->usWinAscent = TS_COPYW(b);
    os2->usWinDescent = TS_COPYW(b);

    if (os2->version > 1)
    {
        os2->ulCodePageRange1 = TS_COPYL(b);
        os2->ulCodePageRange2 = TS_COPYL(b);

        if (os2->version > 2)
        {
            os2->sxHeight = (TsInt16)TS_COPYW(b);
            os2->sCapHeight = (TsInt16)TS_COPYW(b);
            os2->usDefaultChar = TS_COPYW(b);
            os2->usBreakChar = TS_COPYW(b);
            os2->usMaxContext = TS_COPYW(b);
        }
    }
    return(b);
}

TsUInt8 *
TsOt_post_init(TsOt_post *post, TsUInt8 *begin, TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(begin);  /* rid of warning */

    if ((post == NULL) || (b == NULL))
    {
        TS_ASSERT(0);
        return(NULL);
    }

    post->version = TS_COPYL(b);
    post->italicAngle = TS_COPYL(b);
    post->underlinePosition = (TsInt16)TS_COPYW(b);
    post->underlineThickness = (TsInt16)TS_COPYW(b);
    post->isFixedPitch = TS_COPYL(b);

    return(b);
}

