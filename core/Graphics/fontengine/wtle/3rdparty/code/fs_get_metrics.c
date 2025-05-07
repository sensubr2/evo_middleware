/****************************************************************************
 *  fs_get_metrics.c                                                        *
 *                                                                          *
 * Copyright (C) 2013 Monotype Imaging Inc. All rights reserved.            *
 *                                                                          *
 * Confidential information of Monotype Imaging Inc.                        *
 *                                                                          *
 ****************************************************************************/

#include "fs_cfe.h"

#define COPYL(b) (((FS_FIXED)(b)[0] << 24) | ((FS_FIXED)(b)[1] << 16) | ((FS_FIXED)(b)[2] <<  8) | (b)[3]); (b) += 4
#define COPYW(b) (((b)[0] <<  8) | (b)[1]); (b) += 2

/*lint -e438 Warning -- Last value assigned to variable 'pData' not used */

/* Function to set values in byte array from extract table function to TTF_HEAD structure */
static void HEAD_init(TTF_HEAD *head, FS_BYTE* pData)
{
    if (head == NULL || pData == NULL)
        return;

    head->version = COPYL(pData);
    head->fontRevision = COPYL(pData);
    head->checkSumAdjustment = COPYL(pData);
    head->magicNumber = COPYL(pData);
    head->flags = (FS_USHORT)COPYW(pData);
    head->unitsPerEm = (FS_USHORT)COPYW(pData);
    head->created[0] = COPYL(pData);
    head->created[1] = COPYL(pData);
    head->modified[0] = COPYL(pData);
    head->modified[1] = COPYL(pData);
    head->xMin = (FS_SHORT)COPYW(pData);
    head->yMin = (FS_SHORT)COPYW(pData);
    head->xMax = (FS_SHORT)COPYW(pData);
    head->yMax = (FS_SHORT)COPYW(pData);
    head->macStyle = (FS_USHORT)COPYW(pData);
    head->lowestRecPPEM = (FS_USHORT)COPYW(pData);
    head->fontDirectionHint = (FS_SHORT)COPYW(pData);
    head->indexToLocFormat = (FS_SHORT)COPYW(pData);
    head->glyphDataFormat = (FS_SHORT)COPYW(pData);
}

/* Function to set values in byte array from extract table function to TTF_HHEA structure */
static void HHEA_init(TTF_HHEA *hhea, FS_BYTE* pData)
{
    if (hhea == NULL || pData == NULL)
        return;

    hhea->version = COPYL(pData);
    hhea->yAscender = (FS_SHORT)COPYW(pData);
    hhea->yDescender = (FS_SHORT)COPYW(pData);
    hhea->yLineGap = (FS_SHORT)COPYW(pData);
    hhea->advanceWidthMax = COPYW(pData);
    hhea->minLeftSideBearing = (FS_SHORT)COPYW(pData);
    hhea->minRightSideBearing = (FS_SHORT)COPYW(pData);
    hhea->xMaxExtent = (FS_SHORT)COPYW(pData);
    hhea->horizontalCaretSlopeNumerator = (FS_SHORT)COPYW(pData);
    hhea->horizontalCaretSlopeDenominator = (FS_SHORT)COPYW(pData);
    hhea->caretOffset = (FS_SHORT)COPYW(pData);
    hhea->reserved1 = COPYW(pData);
    hhea->reserved2 = COPYW(pData);
    hhea->reserved3 = COPYW(pData);
    hhea->reserved4 = COPYW(pData);
    hhea->metricDataFormat = (FS_SHORT)COPYW(pData);
    hhea->numberOf_LongHorMetrics = COPYW(pData);
}

/* Function to set values in byte array from extract table function to TTF_VHEA structure */
static void VHEA_init(TTF_VHEA *vhea, FS_BYTE* pData)
{
    if (vhea == NULL || pData == NULL)
        return;

    vhea->version = COPYL(pData);
    vhea->yAscender = (FS_SHORT)COPYW(pData);
    vhea->yDescender = (FS_SHORT)COPYW(pData);
    vhea->yLineGap = (FS_SHORT)COPYW(pData);
    vhea->advanceHeightMax = COPYW(pData);
    vhea->minTopSideBearing = (FS_SHORT)COPYW(pData);
    vhea->minBottomSideBearing = (FS_SHORT)COPYW(pData);
    vhea->yMaxExtent = (FS_SHORT)COPYW(pData);
    vhea->horizontalCaretSlopeNumerator = (FS_SHORT)COPYW(pData);
    vhea->horizontalCaretSlopeDenominator = (FS_SHORT)COPYW(pData);
    vhea->caretOffset = (FS_SHORT)COPYW(pData);
    vhea->reserved1 = COPYW(pData);
    vhea->reserved2 = COPYW(pData);
    vhea->reserved3 = COPYW(pData);
    vhea->reserved4 = COPYW(pData);
    vhea->metricDataFormat = (FS_SHORT)COPYW(pData);
    vhea->numberOf_LongVerMetrics = COPYW(pData);
}

/* Function to set values in byte array from extract table function to TTF_OS2 structure */
static void OS2_init(TTF_OS2 *os2, FS_BYTE *pData)
{
    int i; 

    if (os2 == NULL || pData == NULL)
        return;

    os2->version = COPYW(pData);
    os2->xAvgCharWidth = (FS_SHORT)COPYW(pData);
    os2->usWeightClass = COPYW(pData);
    os2->usWidthClass = COPYW(pData);
    os2->fsType = COPYW(pData);
    os2->ySubscriptXSize = (FS_SHORT)COPYW(pData);
    os2->ySubscriptYSize = (FS_SHORT)COPYW(pData);
    os2->ySubscriptXOffset = (FS_SHORT)COPYW(pData);
    os2->ySubscriptYOffset = (FS_SHORT)COPYW(pData);
    os2->ySuperscriptXSize = (FS_SHORT)COPYW(pData);
    os2->ySuperscriptYSize = (FS_SHORT)COPYW(pData);
    os2->ySuperscriptXOffset = (FS_SHORT)COPYW(pData);
    os2->ySuperscriptYOffset = (FS_SHORT)COPYW(pData);
    os2->yStrikeoutSize = (FS_SHORT)COPYW(pData);
    os2->yStrikeoutPosition = (FS_SHORT)COPYW(pData);
    os2->sFamilyClass = (FS_SHORT)COPYW(pData);

    for (i = 0; i < 10; i++)
    {
        os2->panose[i] = *pData++;
    }
    os2->ulUnicodeRange1 = COPYL(pData);
    os2->ulUnicodeRange2 = COPYL(pData);
    os2->ulUnicodeRange3 = COPYL(pData);
    os2->ulUnicodeRange4 = COPYL(pData);

    for (i = 0; i < 4; i++)
    {
        os2->achVendID[i] = (char)*pData++;
    }
    os2->fsSelection = COPYW(pData);
    os2->usFirstCharIndex = COPYW(pData);
    os2->usLastCharIndex = COPYW(pData);

    /* FYI ... V1.66 has these 3 as unsigned short, they really are short */
    os2->sTypoAscender = (FS_SHORT)COPYW(pData);
    os2->sTypoDescender = (FS_SHORT)COPYW(pData);
    os2->sTypoLineGap = (FS_SHORT)COPYW(pData);

    os2->usWinAscent = COPYW(pData);
    os2->usWinDescent = COPYW(pData);

    if (os2->version > 1)
    {
        os2->ulCodePageRange1 = COPYL(pData);
        os2->ulCodePageRange2 = COPYL(pData);

        if (os2->version > 2)
        {
            os2->sxHeight = (FS_SHORT)COPYW(pData);
            os2->sCapHeight = (FS_SHORT)COPYW(pData);
            os2->usDefaultChar = COPYW(pData);
            os2->usBreakChar = COPYW(pData);
            os2->usMaxContext = COPYW(pData);
        }
    }
}

/* Function to set values in byte array from extract table function to TTF_POST structure */
static void POST_init(TTF_POST *post, FS_BYTE *pData)
{
    if (post == NULL || pData == NULL)
        return;

    post->version = COPYL(pData);
    post->italicAngle = COPYL(pData);
    post->underlinePosition = (FS_SHORT)COPYW(pData);
    post->underlineThickness = (FS_SHORT)COPYW(pData);
    post->isFixedPitch = COPYL(pData);
    post->minMemType42 = COPYL(pData);
    post->maxMemType42 = COPYL(pData);
    post->minMemType1 = COPYL(pData);
    post->maxMemType1 = COPYL(pData);
}

/* Function to set values in byte array from extract table function to TTF_MAXP structure */
static void MAXP_init(TTF_MAXP *maxp, FS_BYTE *pData)
{
    if (maxp == NULL || pData == NULL)
        return;

    maxp->version = COPYL(pData);
    maxp->numGlyphs = (FS_USHORT)COPYW(pData);
    maxp->maxPoints = (FS_USHORT)COPYW(pData);
    maxp->maxContours = (FS_USHORT)COPYW(pData);
    maxp->maxCompositePoints = (FS_USHORT)COPYW(pData);
    maxp->maxCompositeContours = (FS_USHORT)COPYW(pData);
    maxp->maxElements = (FS_USHORT)COPYW(pData);
    maxp->maxTwilightPoints = (FS_USHORT)COPYW(pData);
    maxp->maxStorage = (FS_USHORT)COPYW(pData);
    maxp->maxFunctionDefs = (FS_USHORT)COPYW(pData);
    maxp->maxInstructionDefs = (FS_USHORT)COPYW(pData);
    maxp->maxStackElements = (FS_USHORT)COPYW(pData);
    maxp->maxSizeOfInstructions = (FS_USHORT)COPYW(pData);
    maxp->maxComponentElements = (FS_USHORT)COPYW(pData);
    maxp->maxComponentDepth = (FS_USHORT)COPYW(pData);
}

/*lint +e438 Warning -- Last value assigned to variable 'pData' not used */

CfeErrCode CFE_get_metricsCFC(CFE *pCfe, CFC *pCfc)
{
    CfeErrCode err;
    FS_BYTE *table;
    FS_ULONG len;
    TTF_HEAD ttfHead = {0};
    TTF_VHEA ttfVhea = {0};
    FS_ULONG lenVHEA;
    TTF_HHEA ttfHhea = {0};
    TTF_OS2  ttfOs2 = {0};
    TTF_POST ttfPost = {0};
    TTF_MAXP ttfMaxp = {0};

    /* set everything to 0 */
    SYS_MEMSET(&(pCfe->MetricsCFC), 0, sizeof(CFEFontMetrics));

    /* set the current font in iType */
    err = CFE_set_font_CFC(pCfe, pCfc);
    if (err != CFE_SUCCESS)
        return err;

    /* Get all the table data */
    table = FS_get_table(pCfe->pState, TAG_head, TBL_EXTRACT, &len);
    if (FS_error(pCfe->pState))
        return CFE_INTERNAL_RENDERER_ERROR;
    HEAD_init(&ttfHead, table);
    FS_free_table(pCfe->pState, table);

    table = FS_get_table(pCfe->pState, TAG_hhea, TBL_EXTRACT, &len);
    if (FS_error(pCfe->pState))
        return CFE_INTERNAL_RENDERER_ERROR;
    HHEA_init(&ttfHhea, table);
    FS_free_table(pCfe->pState, table);

    table = FS_get_table(pCfe->pState, TAG_vhea, TBL_EXTRACT, &lenVHEA);
    if (lenVHEA != 0)
    {
        VHEA_init(&ttfVhea, table);
        FS_free_table(pCfe->pState, table);
    }

    table = FS_get_table(pCfe->pState, TAG_OS2, TBL_EXTRACT, &len);
    if (len != 0)
    {
        OS2_init(&ttfOs2, table);
        FS_free_table(pCfe->pState, table);
    }

    table = FS_get_table(pCfe->pState, TAG_post, TBL_EXTRACT, &len);
    if (len != 0)
    {
        POST_init(&ttfPost, table);
        FS_free_table(pCfe->pState, table);
    }

    table = FS_get_table(pCfe->pState, TAG_maxp, TBL_EXTRACT, &len);
    if (len != 0)
    {
        MAXP_init(&ttfMaxp, table);
        FS_free_table(pCfe->pState, table);
    }

    /* fill the MetricsCFC structure */
    pCfe->MetricsCFC.unitsPerEm = ttfHead.unitsPerEm;
    pCfe->MetricsCFC.xMin = ttfHead.xMin;
    pCfe->MetricsCFC.yMin = ttfHead.yMin;
    pCfe->MetricsCFC.xMax = ttfHead.xMax;
    pCfe->MetricsCFC.yMax = ttfHead.yMax;
    pCfe->MetricsCFC.macStyle = ttfHead.macStyle;
    pCfe->MetricsCFC.lowestRecPPEM = ttfHead.lowestRecPPEM;

    pCfe->MetricsCFC.advanceWidthMax = ttfHhea.advanceWidthMax;
    pCfe->MetricsCFC.minLeftSideBearing = ttfHhea.minLeftSideBearing;
    pCfe->MetricsCFC.minRightSideBearing = ttfHhea.minRightSideBearing;
    pCfe->MetricsCFC.xMaxExtent = ttfHhea.xMaxExtent;
    pCfe->MetricsCFC.caretSlopeRise = ttfHhea.horizontalCaretSlopeNumerator;
    pCfe->MetricsCFC.caretSlopeRun = ttfHhea.horizontalCaretSlopeDenominator;
    pCfe->MetricsCFC.caretOffset = ttfHhea.caretOffset;
    if (ttfOs2.usWinAscent == 0 && ttfOs2.usWinDescent == 0)
    {
        pCfe->MetricsCFC.ascender = ttfHhea.yAscender;
        pCfe->MetricsCFC.descender = -ttfHhea.yDescender;
    }
    else
    {
        pCfe->MetricsCFC.ascender = ttfOs2.usWinAscent;
        pCfe->MetricsCFC.descender = ttfOs2.usWinDescent;
    }
        
    pCfe->MetricsCFC.lineGap = ttfHhea.yLineGap;

    pCfe->MetricsCFC.weightClass = ttfOs2.usWeightClass;
    pCfe->MetricsCFC.widthClass = ttfOs2.usWidthClass;
    pCfe->MetricsCFC.familyClass = ttfOs2.sFamilyClass;

    pCfe->MetricsCFC.italicAngle = ttfPost.italicAngle;
    pCfe->MetricsCFC.underlinePosition = ttfPost.underlinePosition;
    pCfe->MetricsCFC.underlineThickness = ttfPost.underlineThickness;
    pCfe->MetricsCFC.isFixedPitch = ttfPost.isFixedPitch;

    pCfe->MetricsCFC.numGlyphs = ttfMaxp.numGlyphs;

    pCfe->MetricsCFC.vertTypoAscender = ttfVhea.yAscender;
    pCfe->MetricsCFC.vertTypoDescender = ttfVhea.yDescender;
    pCfe->MetricsCFC.vertTypoLineGap = ttfVhea.yLineGap;
    pCfe->MetricsCFC.advanceHeightMax = ttfVhea.advanceHeightMax;
    pCfe->MetricsCFC.minTopSideBearing = ttfVhea.minTopSideBearing;
    pCfe->MetricsCFC.minBottomSideBearing = ttfVhea.minBottomSideBearing;
    pCfe->MetricsCFC.yMaxExtent = ttfVhea.yMaxExtent;
    pCfe->MetricsCFC.vertCaretSlopeRise = ttfVhea.horizontalCaretSlopeNumerator;
    pCfe->MetricsCFC.vertCaretSlopeRun = ttfVhea.horizontalCaretSlopeDenominator;
    pCfe->MetricsCFC.vertCaretOffset = ttfVhea.caretOffset;

    return CFE_SUCCESS;
}
