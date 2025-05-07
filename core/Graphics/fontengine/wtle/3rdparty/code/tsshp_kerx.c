/*****************************************************************************
 *
 *  tsshp_kerx.c - WTLE kerx (AAT) shaping code
 *
 *  Copyright (C) 2011, 2012, 2013, 2015, 2017 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "pvshaper_aat.h"

#ifndef TS_NO_KERX

#include "pvshaperfont.h"
#include "pvshaper.h"

/*
    Useful URLs:
        http://developer.apple.com/fonts/TrueType-Reference-Manual/RM06/Chap6kerx.html
        http://developer.apple.com/fonts/TrueType-Reference-Manual/RM06/Chap6Tables.html
*/

#define TS_KERX_FORMAT_1_PUSH         0x8000
#define TS_KERX_FORMAT_1_DONT_ADVANCE 0x4000
#define TS_KERX_FORMAT_1_RESET        0x2000 /* clear the stack */

#define TS_KERX_FORMAT_4_MARK         0x8000
#define TS_KERX_FORMAT_4_DONT_ADVANCE 0x4000

#define TS_KERX_CONTROL_POINT_TABLE_FLAGS_OFFSET_MASK     0x00FFFFFF
#define TS_KERX_FORMAT_4_ACTION_TYPE_MASK                 0xC0000000
#define TS_KERX_FORMAT_4_ACTION_TYPE_COORDINATE           0x80000000
#define TS_KERX_FORMAT_4_ACTION_TYPE_CONTROL              0x00000000
#define TS_KERX_FORMAT_4_ACTION_TYPE_ANCHOR               0x40000000

/* Coverage Flags */
#define TS_KERX_COVERAGE_FLAG_VERTICAL    0x80000000 /* If set, this subtable has vertical adjustment values */
#define TS_KERX_COVERAGE_FLAG_CROSSSTREAM 0x40000000 /* If set, this subtable has cross-stream kerning values */
#define TS_KERX_COVERAGE_FLAG_REVERSED    0x10000000 /* */

/*
0x20000000 If set, this subtable has variation kerning values.
0x1FFFFF00 Unused bit, set to zero.
0x000000FF Subtable format.
*/

#define TS_KERX_KERNING_STACK_SIZE 8

/* using scratch memory in the shaperText object in order to reduce stack usage */
#define nClasses            shaperText->scratch1[0]
#define classTableOffset    shaperText->scratch1[1]
#define stateArrayOffset    shaperText->scratch1[2]
#define entryTableOffset    shaperText->scratch1[3]
#define classTableLength    shaperText->scratch2[0]
#define indexIntoStateArray shaperText->scratch2[1]
#define indexIntoEntryTable shaperText->scratch2[2]
#define textIndex           shaperText->scratch2[3]

static TsResult
applyFormat0(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 indexIncrement, TS_CONST TsShaperFont *shaperFont, void *kerx, TsUInt32 offset)
{
    TsUInt8 *bytes;
    TsUInt32 nPairs; /* searchRange, entrySelector, rangeShift; */
    TsInt16  xValue;
    TsFixed xValueInPixels, yValueInPixels;
    TsUInt32 offsetOfKerningPairs;
    TsUInt16 leftGlyph, rightGlyph;
    TsUInt32 searchValue, foundValue;
    TsInt32 i, j, mid, rightGlyphIndex;
    TsResult result = TS_OK;
    TsUInt16 du;
    TsMatrix matrix;
    TsFixed xppm, yppm;

    /* TS_PRINTF_DEBUG(("applyFormat0() was called\n")); */

    bytes = (TsUInt8 *)kerx;

    /* binary search info. */
    nPairs        = AAT_UINT32(offset); /* offset +=4; */ /* uint32 nPairs The number of kerning pairs in this subtable. */
    /* searchRange   = AAT_UINT32(offset); offset +=4; */ /* uint32 searchRange The largest power of two less than or equal to the value of nPairs, multiplied by the size in bytes of an entry in the subtable. */
    /* entrySelector = AAT_UINT32(offset); offset +=4; */ /* uint32 entrySelector This is calculated as log2 of the largest power of two less than or equal to the value of nPairs. This value indicates how many iterations of the search loop have to be made. For example, in a list of eight items, there would be three iterations of the loop. */ 
    /* rangeShift    = AAT_UINT32(offset); offset +=4; */ /* uint32 rangeShift The value of nPairs minus the largest power of two less than or equal to nPairs. This is multiplied by the size in bytes of an entry in the table. */
    offset += 16;
    offsetOfKerningPairs = offset;
    TS_CHECK_AAT_RESULT(result);

    for (textIndex = startIndex; textIndex != endIndex; textIndex += indexIncrement)
    {
        leftGlyph = shaperText->textInfoArray[textIndex].glyphID;
        rightGlyph = shaperText->textInfoArray[textIndex + indexIncrement].glyphID;

        /* skip if leftGlyph is deleted */
        if(leftGlyph == TsGlyphID_NOP)
        {
            continue;
        }

        /* if deleted, skip right glyph to actual glyph in sequence */
        rightGlyphIndex = textIndex + indexIncrement;
        while(rightGlyph == TsGlyphID_NOP)
        {
            rightGlyphIndex += indexIncrement;
            if(rightGlyphIndex == (endIndex + indexIncrement))
            {
                return result;
            }
            rightGlyph = shaperText->textInfoArray[rightGlyphIndex].glyphID;
        }

        /* kerning pairs */

        /* binary search */
        searchValue = ((TsUInt32)leftGlyph << 16u) | (rightGlyph);
        i = -1;
        j = nPairs;

        while(i+1 != j)
        {
            mid = TS_INT32_DIV2(i + j);
            /* Kerning Record is of 6 byte instead of 8. pad is removed from latest AAT specfication. */
            foundValue = AAT_UINT32(offsetOfKerningPairs+(mid * 6));
            TS_CHECK_AAT_RESULT(result);
            if(foundValue < searchValue)
            {
                i = mid;
            }
            else
            {
                j = mid;
            }
        }
        if((TsUInt32)j != nPairs)
        {
            offset = offsetOfKerningPairs+(j * 6);
            if(AAT_UINT32(offset) == searchValue)
            {            
                xValue = AAT_INT16(offset+4);
                TS_CHECK_AAT_RESULT(result);
                shaperFont->funcs->getGPOSscale(shaperFont->data, leftGlyph, &du, &matrix, &xppm, &yppm);
                shaperFont->funcs->designUnits2pixels(shaperFont->data, ((TsUInt32)(du)<<16), &matrix, xValue, 0 /*yValue*/, &xValueInPixels, &yValueInPixels);
                xValueInPixels = TsFixed_round(xValueInPixels);
                shaperText->textInfoArray[textIndex].posDelta.u.place.xAdvance = (TsPACoord)xValueInPixels;
            }
        }

        textIndex = rightGlyphIndex - indexIncrement;
    }
    return result;
}

static TsResult
applyFormat1(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 indexIncrement, TS_CONST TsShaperFont *shaperFont, void *kerx, TsUInt32 offset)
{
    TsUInt8 *bytes;
    TsUInt32 valueTableOffset, coverage, tableOffset;
    TsUInt16 lookupFormat;

    TsUInt16 state, flags, kernIndex;

    TsUInt16 mClass;
    TsUInt32 *kerningStack = &shaperText->scratch1[4]; /* using scratch memory in the shaperText object in order to reduce stack usage */
    TsInt32 pushCount, poppedGlyphIndex;
    TsInt16 kerningValue;

    TsInt16 i;
    TsFixed xValueInPixels, yValueInPixels;
    TsInt32 totalKerning;

    TsUInt32 kernOffset;
    TsUInt32 offsetIntoEntryTable;
    TsBool crossStream;
    TsResult result = TS_OK;
    Ts_AAT_Lookup lookupFunc;
    TsUInt16 glyphIndex;

    TsUInt16 du;
    TsMatrix matrix;
    TsFixed xppm, yppm;
    TsBool endofText = FALSE; /* To process last glyph one more time for "End of text" class. If text has n glyphs,do n+1 processing steps: 1 for each glyph, and then a final one for End of text */

    crossStream = FALSE;
    TS_MEMSET(kerningStack,0,(TS_KERX_KERNING_STACK_SIZE*sizeof(TsUInt32)));

    bytes = (TsUInt8 *)kerx;

    coverage   = AAT_UINT32(offset - 8); /* uint32 coverage Circumstances under which this table is used. */
    TS_CHECK_AAT_RESULT(result);

    if( (coverage & TS_KERX_COVERAGE_FLAG_VERTICAL) != 0) /* To Do: after the support of vertical writing in WTLE use Orientation of text with TS_KERX_COVERAGE_FLAG_VERTICAL to decide the kerning */
    {
        return result;
    }

    if( (coverage & TS_KERX_COVERAGE_FLAG_CROSSSTREAM) != 0)
    {
        crossStream = TRUE;
    }

    if( (coverage & TS_KERX_COVERAGE_FLAG_REVERSED) != 0)
    {
        textIndex = startIndex;
        startIndex = endIndex;
        endIndex = textIndex;
        indexIncrement = -indexIncrement;
    }

    nClasses         = AAT_UINT32(offset     );
    classTableOffset = AAT_UINT32(offset +  4);
    stateArrayOffset = AAT_UINT32(offset +  8);
    entryTableOffset = AAT_UINT32(offset + 12);
    valueTableOffset = AAT_UINT32(offset + 16);
    classTableLength = stateArrayOffset - classTableOffset;

    tableOffset  = offset + classTableOffset;
    lookupFormat = AAT_UINT16(tableOffset);
    TS_CHECK_AAT_RESULT(result);

    result = Ts_getAATLookupFunc(lookupFormat, &lookupFunc);
    TS_CHECK_RESULT(result);

    state = 0;
    textIndex = startIndex;
    pushCount = 0;
    totalKerning = 0;

    while(textIndex != (endIndex + indexIncrement))
    {

        glyphIndex = shaperText->textInfoArray[textIndex].glyphID;

        if(endofText)
        {
            /* The end-of-text class is processed after the last character in the font run. */
            mClass = TS_AAT_CLASS_END_OF_TEXT;
        }
        else if(glyphIndex == TsGlyphID_NOP)
        {
            mClass = TS_AAT_CLASS_DELETED_GLYPH;
        }
        else
        {
            mClass = TS_AAT_CLASS_OUT_OF_BOUNDS;
            result = lookupFunc(kerx, glyphIndex, tableOffset, classTableLength, &mClass);
            TS_CHECK_RESULT(result);
        }

        indexIntoStateArray = offset + stateArrayOffset + (state * nClasses * 2) + (mClass * 2);
        indexIntoEntryTable = AAT_UINT16(indexIntoStateArray);
        offsetIntoEntryTable= offset + entryTableOffset + (indexIntoEntryTable * 2 * 3);
        state               = AAT_UINT16(offsetIntoEntryTable);
        flags               = AAT_UINT16(offsetIntoEntryTable + 2); /* (1 * 2) */
        kernIndex           = AAT_UINT16(offsetIntoEntryTable + 4); /* (2 * 2) */
        TS_CHECK_AAT_RESULT(result);

        if (endofText == FALSE) /*  1. An entry for class 'End of text' should never have the "push" attribute as True, since there is no current glyph to be pushed. 2. Reset actions doesn't really have any effect in case of end of text beacuse there no subsequent glyph*/
        {
            if((flags & TS_KERX_FORMAT_1_PUSH) != 0)
            {
                kerningStack[pushCount&7] = textIndex;
                pushCount++;
            }
            if((flags & TS_KERX_FORMAT_1_RESET) != 0)
            {
                /* clear the stack */
                shaperText->textInfoArray[textIndex-indexIncrement].posDelta.u.place.yAdvance += (TsPACoord)-totalKerning;
                totalKerning = 0;
                pushCount = 0;
            }
        }
        if(kernIndex != 0xFFFF)
        {
            kernOffset = offset + valueTableOffset;
            while(kernIndex > 0)
            {
                kerningValue = AAT_INT16(kernOffset);
                TS_CHECK_AAT_RESULT(result);
                kernOffset += 2;
                if(kerningValue == -1)
                    kernIndex -= 1;
            }
            for(i = 0; ((i<TS_KERX_KERNING_STACK_SIZE) && (pushCount>0)); i++)
            {
                kerningValue = AAT_INT16(kernOffset);
                TS_CHECK_AAT_RESULT(result);

                if(kerningValue != -1)
                {
                    poppedGlyphIndex = kerningStack[--pushCount&7];
                    shaperFont->funcs->getGPOSscale(shaperFont->data, glyphIndex, &du, &matrix, &xppm, &yppm);
                    if((kerningValue != 0) && (((indexIncrement == 1) && (poppedGlyphIndex > startIndex)) || ((indexIncrement == -1) && (poppedGlyphIndex < startIndex)) )) /* Condition added to avoid heap corruption */
                    {
                        if(crossStream) /* To Do: after the support of vertical writing use the TS_KERX_COVERAGE_FLAG_VERTICAL along with "crossStream" flag to decide the kerning direction */
                        {
                            shaperFont->funcs->designUnits2pixels(shaperFont->data, ((TsUInt32)(du)<<16), &matrix, 0, kerningValue, &xValueInPixels, &yValueInPixels);
                            yValueInPixels = TsFixed_round(yValueInPixels);
                            totalKerning +=  yValueInPixels;
                            shaperText->textInfoArray[poppedGlyphIndex - indexIncrement].posDelta.u.place.yAdvance += (TsPACoord)yValueInPixels;
                        }
                        else
                        {
                            shaperFont->funcs->designUnits2pixels(shaperFont->data, ((TsUInt32)(du)<<16), &matrix, kerningValue, 0, &xValueInPixels, &yValueInPixels);
                            xValueInPixels = TsFixed_round(xValueInPixels);
                            shaperText->textInfoArray[poppedGlyphIndex - indexIncrement].posDelta.u.place.xAdvance += (TsPACoord)xValueInPixels; 
                        }
                    }
                    kernOffset+= 2;
                } else
                {
                    break;
                }
            }
            pushCount = 0; /* resetting the push count after the applicable pops has been performed. */
        }

        if ((flags & TS_KERX_FORMAT_1_DONT_ADVANCE) == 0) /* dontAdvance -- If set, don't advance to the next glyph before going to the new state. */
        {
            if ((textIndex != endIndex) || (endofText))
            {
                textIndex += indexIncrement;
            }
            else
            {
                endofText = TRUE;
            }
        }
    }

    shaperText->textInfoArray[endIndex].posDelta.u.place.yAdvance += (TsPACoord)-totalKerning;
    return result;
}

static TsResult
applyFormat2(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 indexIncrement, TS_CONST TsShaperFont *shaperFont, void *kerx, TsUInt32 offset)
{
    TsUInt8 *bytes;

    /* TsUInt32 rowWidth; */
    TsUInt32 leftOffsetTable;
    TsUInt32 rightOffsetTable;
    TsUInt32 kernArray;

    TsUInt16 leftGlyph, rightGlyph;
    TsInt16 kernValue;

    TsFixed xValueInPixels, yValueInPixels;

    TsUInt16 du;
    TsMatrix matrix;
    TsFixed xppm, yppm;

    TsInt32 rightGlyphIndex;

    TsUInt16 leftLookupFormat, rightLookupFormat;
    TsUInt16 leftClass, rightClass;
    TsInt32 leftLookupLength, rightLookupLength;
    Ts_AAT_Lookup leftLookupFunc, rightLookupFunc;

    TsResult result = TS_OK;

    bytes = (TsUInt8 *)kerx;

    offset -= 12;
    /* rowWidth         = AAT_UINT32(offset + 12); */ /* The width, in bytes, of a row in the subtable. */
    leftOffsetTable  = AAT_UINT32(offset + 16); /* Offset from beginning of this subtable to the left-hand offset table. */
    rightOffsetTable = AAT_UINT32(offset + 20); /* Offset from beginning of this subtable to right-hand offset table. */
    kernArray        = AAT_UINT32(offset + 24); /* Offset from beginning of this subtable to the start of the kerning array. */

    leftLookupLength = rightOffsetTable - leftOffsetTable;  /* Length of left-hand offset table */
    rightLookupLength = kernArray - rightOffsetTable;       /* Length of right-hand offset table */

    /* Update Offsets as these offsets are stored from beginning of this subtable, not from beginning of main table */
    leftOffsetTable  += offset;
    rightOffsetTable  += offset;
    kernArray  += offset;

    leftLookupFormat   = AAT_UINT16(leftOffsetTable);   /*Lookup format of left-hand offset table */
    rightLookupFormat  = AAT_UINT16(rightOffsetTable);  /*Lookup format of right-hand offset table */

    TS_CHECK_AAT_RESULT(result);

    /* Set the lookup functions for left and right-hand offset tables */
    result = Ts_getAATLookupFunc(leftLookupFormat, &leftLookupFunc);
    TS_CHECK_RESULT(result);

    result = Ts_getAATLookupFunc(rightLookupFormat, &rightLookupFunc);
    TS_CHECK_RESULT(result);

    for (textIndex = startIndex; textIndex != endIndex; textIndex += indexIncrement)
    {
        leftGlyph = shaperText->textInfoArray[textIndex].glyphID;
        rightGlyph = shaperText->textInfoArray[textIndex + indexIncrement].glyphID;

        /* skip if leftGlyph is deleted */
        if(leftGlyph == TsGlyphID_NOP)
        {
            continue;
        }

        /* if deleted, skip right glyph to actual glyph in sequence */
        rightGlyphIndex = textIndex + indexIncrement;
        while(rightGlyph == TsGlyphID_NOP)
        {
            rightGlyphIndex += indexIncrement;
            if(rightGlyphIndex == (endIndex + indexIncrement))
            {
                return result;
            }
            rightGlyph = shaperText->textInfoArray[rightGlyphIndex].glyphID;
        }

        /* Reinitialze the classes before finding through callback function.*/
        leftClass = 0; 
        rightClass = 0;

        /* Callback calls to get left-hand class and right-hand class */
        result = leftLookupFunc(kerx, leftGlyph, leftOffsetTable, leftLookupLength, &leftClass);
        TS_CHECK_RESULT(result);

        result = rightLookupFunc(kerx, rightGlyph, rightOffsetTable, rightLookupLength, &rightClass);
        TS_CHECK_RESULT(result);

        /*Left-hand class(row) is pre-multiplied by the rowWidth and Right-hand class(column) is pre-multiplied by 2 */
        kernValue = AAT_INT16(kernArray + leftClass + rightClass);
        TS_CHECK_AAT_RESULT(result);
        /* TS_PRINTF_DEBUG(("leftGlyph: %3d, rightGlyph: %3d, kernValue: %3d\n", leftGlyph, rightGlyph, kernValue)); */ 

        if(kernValue != 0)
        {
            shaperFont->funcs->getGPOSscale(shaperFont->data, leftGlyph, &du, &matrix, &xppm, &yppm);
            shaperFont->funcs->designUnits2pixels(shaperFont->data, ((TsUInt32)(du)<<16), &matrix, kernValue/*xValue*/, 0/*yValue*/, &xValueInPixels, &yValueInPixels);
            xValueInPixels = TsFixed_round(xValueInPixels);
            shaperText->textInfoArray[textIndex].posDelta.u.place.xAdvance = (TsPACoord)xValueInPixels;
        }

        textIndex = rightGlyphIndex - indexIncrement;
    }
    return result;
}

#if 0
static TsResult
applyFormat3(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsShaperFont *shaperFont, void *kerx, TsUInt32 offset)
{
    TsUInt8 *bytes;
    TsUInt16 glyphCount;
    TsUInt16 kernValueCount; 
    /* TsUInt16 leftClassCount; */
    TsUInt16 rightClassCount; 
    /* TsUInt16 flags; */
    TsInt16  kernValue;
    TsUInt16 leftClass; 
    TsUInt16 rightClass;
    TsUInt16 kernIndex;
    TsUInt16 leftGlyph, rightGlyph;
    TsInt16  xValue, yValue;
    TsFixed xValueInPixels, yValueInPixels;
    TsResult result = TS_OK;
    TsUInt16 du;
    TsMatrix matrix;
    TsFixed xppm, yppm;

    bytes = (TsUInt8 *)kerx;

    /* The header of the format 3 simple array header subtable is as follows: */
    glyphCount      = AAT_UINT16(offset    ); /* uint16 glyphCount The number of glyphs in the table      */
    kernValueCount  = AAT_UINT16(offset + 2); /* uint16 kernValueCount The number of kerning values.      */
    /* leftClassCount  = AAT_UINT16(offset + 4); *//* uint16 leftClassCount The number of left-hand classes.   */
    rightClassCount = AAT_UINT16(offset + 6); /* uint16 rightClassCount The number of right-hand classes. */
    /* flags           = AAT_UINT16(offset + 8); *//* uint16 flags Set to zero (reserved for future use).      */
    TS_CHECK_AAT_RESULT(result);

    for(textIndex = startIndex; textIndex < endIndex; textIndex++)
    {
        leftGlyph = shaperText->textInfoArray[textIndex].glyphID;
        rightGlyph = shaperText->textInfoArray[textIndex + 1].glyphID;
        
        if ((leftGlyph < glyphCount) && (rightGlyph < glyphCount))
        {
            leftClass = AAT_UINT16(offset + 10 + ((kernValueCount + leftGlyph) * 2));
            rightClass = AAT_UINT16(offset + 10 + ((kernValueCount + glyphCount + rightGlyph) * 2));
            kernIndex = AAT_UINT16(offset + 10 + ((kernValueCount + (glyphCount * 2)) + (leftClass * rightClassCount) + rightClass) * 2);
            kernValue = AAT_INT16(offset + 10 + (kernIndex * 2));
            TS_CHECK_AAT_RESULT(result);

            /* TS_PRINTF_DEBUG(("leftClass: %3d, rightClass: %3d, kernIndex: %3d, kernValue: %3d\n", leftClass, rightClass, kernIndex, kernValue)); */ 
            if(kernValue != 0)
            {
                xValue = kernValue;
                yValue = 0;
                shaperFont->funcs->getGPOSscale(shaperFont->data, leftGlyph, &du, &matrix, &xppm, &yppm);
                shaperFont->funcs->designUnits2pixels(shaperFont->data, TsFixed_init(du), &matrix, xValue, yValue, &xValueInPixels, &yValueInPixels);
                xValueInPixels = TsFixed_round(xValueInPixels);
                shaperText->textInfoArray[textIndex].posDelta.u.place.xAdvance = (TsPACoord)xValueInPixels;
            }
        }
    }
    return result;
}
#endif

static TsResult
getKerxFormat4ControlPoints(TS_CONST TsShaperFont *shaperFont, void *ankr, TS_CONST TsUInt8 *bytes, TsUInt32 offset, TsUInt16 actionIndex, TsUInt16 currGlyphIDx, TsUInt16 markGlyphIDx, TsPACoord *xPlacement,TsPACoord *yPlacement)
{
    TsUInt16 markControlPoint, currControlPoint;
    TsFixed26_6 markX, markY, currX, currY, xValue, yValue;
    TsResult result = TS_OK;
    TsUInt32 controlPointOffset = offset + actionIndex * 4;
    TS_UNUSED_PARAMETER(ankr);

    markControlPoint = AAT_UINT16(controlPointOffset);
    currControlPoint = AAT_UINT16(controlPointOffset + 2);
    TS_CHECK_AAT_RESULT(result);

    if(!(shaperFont->funcs->getGPOSpoint(shaperFont->data, markGlyphIDx, markControlPoint, &markX, &markY)))
        return TS_ERR_KERX_FORMAT4_INVALID_CONTROL_POINT; /* invalid control point */
    if(!(shaperFont->funcs->getGPOSpoint(shaperFont->data, currGlyphIDx, currControlPoint, &currX, &currY)))
        return TS_ERR_KERX_FORMAT4_INVALID_CONTROL_POINT; /* invalid control point */

    xValue = markX - currX;
    yValue = markY - currY;
    *xPlacement = (TsPACoord)TsFixed_26_6_asymmetric_round_half_up(xValue);
    *yPlacement = (TsPACoord)TsFixed_26_6_asymmetric_round_half_up(yValue);
    return result;
}

static TsResult
getAnchorPoint(void *ankr, TsUInt16 glyphIndex, TsUInt16 anchorPointIndex, TsInt16 *ankrX, TsInt16 *ankrY)
{
    TsUInt32 offset, lookupTableOffset, glyphDataTableOffset;
    TsUInt32 tableLength, numAnchorPoints;
    TsUInt8 *bytes;
    TsUInt16 byteOffsetGlyphDataTable;
    /* TsUInt16 version, flags, commenting the code as currently version and flags are not used */
    TsUInt16 lookupFormat;
    TsResult result = TS_OK;
    Ts_AAT_Lookup lookupFunc;
    DEFINE_BOUNDS_CHECKING_LOCAL_VAR();

    bytes = (TsUInt8 *)ankr;
    offset = 0;
    byteOffsetGlyphDataTable = 0;

    /* version = AAT_UINT16(offset); */
    /* flags = AAT_UINT16(offset+2); */
    /* commenting the above code as currently version and flags are not used */
    offset += 4;
    lookupTableOffset = AAT_UINT32(offset);
    offset += 4;
    glyphDataTableOffset = AAT_UINT32(offset);
    TS_CHECK_AAT_RESULT(result);

    lookupFormat = AAT_UINT16(lookupTableOffset);
    result = Ts_getAATLookupFunc(lookupFormat, &lookupFunc);
    TS_CHECK_RESULT(result);

    tableLength = glyphDataTableOffset - lookupTableOffset;

    result = lookupFunc(ankr, glyphIndex, lookupTableOffset, tableLength, &byteOffsetGlyphDataTable);
    TS_CHECK_RESULT(result);

    /* Code to read anchor points from Glyph data table in 'ankr' table */
    numAnchorPoints = AAT_UINT32(glyphDataTableOffset + byteOffsetGlyphDataTable);
    if(anchorPointIndex < numAnchorPoints)
    {
        *ankrX = AAT_INT16(glyphDataTableOffset + byteOffsetGlyphDataTable + 4 + ((anchorPointIndex)*4));
        *ankrY = AAT_INT16(glyphDataTableOffset + byteOffsetGlyphDataTable + 4 + ((anchorPointIndex)*4) + 2);
        TS_CHECK_AAT_RESULT(result);
    }
    else
    {
        return TS_ERR_ANKR_INVALID_ANCHOR_POINT;
    }
    return result;
}

static TsResult
getKerxFormat4AnchorPoints(TS_CONST TsShaperFont *shaperFont, void *ankr, TS_CONST TsUInt8 *bytes, TsUInt32 offset, TsUInt16 actionIndex, TsUInt16 currGlyphIDx, TsUInt16 markGlyphIDx, TsPACoord *xPlacement, TsPACoord *yPlacement)
{
    TsUInt16 markAnchorPoint, currAnchorPoint;
    TsUInt32 controlPointOffset;
    TsInt16 markX = 0, markY = 0, currX = 0, currY = 0, xValue, yValue;
    TsFixed xValueInPixels = 0, yValueInPixels = 0;
    TsUInt16 du;
    TsMatrix matrix;
    TsFixed xppm, yppm;
    TsResult result = TS_OK;

    controlPointOffset = offset + actionIndex * 4;
    markAnchorPoint = AAT_UINT16(controlPointOffset);
    currAnchorPoint = AAT_UINT16(controlPointOffset + 2);
    TS_CHECK_AAT_RESULT(result);

    result = getAnchorPoint(ankr, markGlyphIDx, markAnchorPoint, &markX, &markY);
    TS_CHECK_RESULT(result);
    result = getAnchorPoint(ankr, currGlyphIDx, currAnchorPoint, &currX, &currY);
    TS_CHECK_RESULT(result);

    xValue = markX - currX;
    yValue = markY - currY;
    shaperFont->funcs->getGPOSscale(shaperFont->data, currGlyphIDx, &du, &matrix, &xppm, &yppm);
    shaperFont->funcs->designUnits2pixels(shaperFont->data, ((TsUInt32)(du)<<16), &matrix, xValue, yValue, &xValueInPixels, &yValueInPixels);
    *xPlacement = (TsPACoord)TsFixed_round(xValueInPixels);
    *yPlacement = (TsPACoord)TsFixed_round(yValueInPixels);
    return result;
}

static TsResult
getKerxFormat4Coordinates(TS_CONST TsShaperFont *shaperFont, void *ankr, TS_CONST TsUInt8 *bytes, TsUInt32 offset, TsUInt16 actionIndex, TsUInt16 currGlyphIDx, TsUInt16 markGlyphIDx, TsPACoord *xPlacement, TsPACoord *yPlacement)
{
    TsUInt32 controlPointOffset;
    TsInt16 markX, markY, currX, currY;
    TsFixed markXValueInPixels = 0, markYValueInPixels = 0, currXValueInPixels = 0, currYValueInPixels = 0;
    TsUInt16 du;
    TsMatrix matrix;
    TsFixed xppm, yppm;
    TsResult result = TS_OK;

    TS_UNUSED_PARAMETER(ankr);

    controlPointOffset = offset + actionIndex * 8;
    markX = AAT_INT16(controlPointOffset);
    markY = AAT_INT16(controlPointOffset + 2);
    currX = AAT_INT16(controlPointOffset + 4);
    currY = AAT_INT16(controlPointOffset + 6);

    shaperFont->funcs->getGPOSscale(shaperFont->data, markGlyphIDx, &du, &matrix, &xppm, &yppm);
    shaperFont->funcs->designUnits2pixels(shaperFont->data, ((TsUInt32)(du)<<16), &matrix, markX, markY, &markXValueInPixels, &markYValueInPixels);
    shaperFont->funcs->getGPOSscale(shaperFont->data, currGlyphIDx, &du, &matrix, &xppm, &yppm);
    shaperFont->funcs->designUnits2pixels(shaperFont->data, ((TsUInt32)(du)<<16), &matrix, currX, currY, &currXValueInPixels, &currYValueInPixels);
    *xPlacement = (TsPACoord)TsFixed_round(markXValueInPixels) - (TsPACoord)TsFixed_round(currXValueInPixels);
    *yPlacement = (TsPACoord)TsFixed_round(markYValueInPixels) - (TsPACoord)TsFixed_round(currYValueInPixels);
    return result;
}

static TsResult
applyFormat4(TsShaperText *shaperText, TsInt32 startIndex, TsInt32 endIndex, TsInt32 indexIncrement, TS_CONST TsShaperFont *shaperFont, void *kerx, TsUInt32 offset, void *ankr)
{
    TsUInt8 *bytes;
    TsUInt32 controlPointTableFlags, controlPointTableOffset, actionType, coverage;
    TsUInt16 lookupFormat, state, flags, actionIndex;

    TsInt32 markIndex;
    TsUInt16 glyphIndex, markGlyphIndex = 0, mClass;
    TsInt32 offsetIntoEntryTable, tableOffset;
    TsPACoord xPlacement = 0, yPlacement = 0;
    Ts_AAT_Lookup lookupFunc;
    TsBool endofText = FALSE; /* To process last glyph one more time for "End of text" class. If text has n glyphs,do n+1 processing steps: 1 for each glyph, and then a final one for End of text */

    TsResult result = TS_OK;

    TsResult (*getKerxFormat4Points) (TS_CONST TsShaperFont *shaperFont, void *ankr, TS_CONST TsUInt8 *bytes, TsUInt32 offset, TsUInt16 actionIndex, TsUInt16 currGlyphIDx, TsUInt16 markGlyphIDx, TsPACoord *xPlacement, TsPACoord *yPlacement);

    bytes = (TsUInt8 *)kerx;
    coverage   = AAT_UINT32(offset - 8); /* uint32 coverage Circumstances under which this table is used. */

    if( (coverage & TS_KERX_COVERAGE_FLAG_REVERSED) != 0)
    {
        textIndex = startIndex;
        startIndex = endIndex;
        endIndex = textIndex;
        indexIncrement = -indexIncrement;
    }

    nClasses         = AAT_UINT32(offset     );
    classTableOffset = AAT_UINT32(offset +  4);
    stateArrayOffset = AAT_UINT32(offset +  8);
    entryTableOffset = AAT_UINT32(offset + 12);
    controlPointTableFlags = AAT_UINT32(offset + 16);
    TS_CHECK_AAT_RESULT(result);

    controlPointTableOffset = controlPointTableFlags & TS_KERX_CONTROL_POINT_TABLE_FLAGS_OFFSET_MASK;
    classTableLength = controlPointTableOffset - classTableOffset;
    actionType = controlPointTableFlags & TS_KERX_FORMAT_4_ACTION_TYPE_MASK;

    switch(actionType)
    {
        case TS_KERX_FORMAT_4_ACTION_TYPE_CONTROL:
            getKerxFormat4Points = getKerxFormat4ControlPoints;
            break;
        case TS_KERX_FORMAT_4_ACTION_TYPE_ANCHOR:
            getKerxFormat4Points = getKerxFormat4AnchorPoints;
            if(ankr == NULL)
                return TS_ERR_KERX_FORMAT4_ANKR_TABLE_NOT_DEFINED;
            break;
        case TS_KERX_FORMAT_4_ACTION_TYPE_COORDINATE:
            getKerxFormat4Points = getKerxFormat4Coordinates;
            break;
        default:
            return TS_ERR_KERX_FORMAT4_INVALID_ACTION_TYPE;
    }

    tableOffset = offset + classTableOffset;
    lookupFormat  = AAT_UINT16(tableOffset);
    TS_CHECK_AAT_RESULT(result);

    result = Ts_getAATLookupFunc(lookupFormat, &lookupFunc);
    TS_CHECK_RESULT(result);

    state = 0;
    textIndex = startIndex;
    markIndex = -1;
    while(textIndex != (endIndex + indexIncrement))
    {
        glyphIndex = shaperText->textInfoArray[textIndex].glyphID;

        if(endofText)
        {
            /* The end-of-text class is processed after the last character in the font run. */
            mClass = TS_AAT_CLASS_END_OF_TEXT;
        }
        else if(glyphIndex == TsGlyphID_NOP)
        {
            mClass = TS_AAT_CLASS_DELETED_GLYPH;
        }
        else
        {
            mClass = TS_AAT_CLASS_OUT_OF_BOUNDS;
            result = lookupFunc(kerx, glyphIndex, tableOffset, classTableLength, &mClass);
            TS_CHECK_RESULT(result);
        }
        indexIntoStateArray = offset + stateArrayOffset + (state * nClasses * 2) + (mClass * 2);
        indexIntoEntryTable = AAT_UINT16(indexIntoStateArray);
        offsetIntoEntryTable= offset + entryTableOffset + (indexIntoEntryTable * 2 * 3);
        state               = AAT_UINT16(offsetIntoEntryTable);
        flags               = AAT_UINT16(offsetIntoEntryTable + 2); /* (1 * 2) */
        actionIndex         = AAT_UINT16(offsetIntoEntryTable + 4); /* (2 * 2) */
        TS_CHECK_AAT_RESULT(result);

        if((flags & TS_KERX_FORMAT_4_MARK) != 0)
        {
            markIndex = textIndex;
            markGlyphIndex = glyphIndex;
        }
        if(actionIndex != 0xFFFF)
        {
            result = getKerxFormat4Points(shaperFont, ankr, bytes, offset+controlPointTableOffset, actionIndex, glyphIndex, markGlyphIndex, &xPlacement, &yPlacement);
            TS_CHECK_RESULT(result);

            shaperText->textInfoArray[textIndex].posDelta.indexType = TS_POSADJ_COMBINING;
            shaperText->textInfoArray[textIndex].posDelta.index = (TsInt8)(markIndex - textIndex);
            shaperText->textInfoArray[textIndex].posDelta.u.place.xPlacement = xPlacement;
            shaperText->textInfoArray[textIndex].posDelta.u.place.yPlacement = yPlacement;
        }

        if ((flags & TS_KERX_FORMAT_4_DONT_ADVANCE) == 0) /* dontAdvance -- If set, don't advance to the next glyph before going to the new state. */
        {
            if ((textIndex != endIndex) || (endofText))
            {
                textIndex += indexIncrement;
            }
            else
            {
                endofText = TRUE;
            }
        }
    }
    return result;
}

TsResult
kerxKern(TsShaperText *shaperText, TsInt32 start, TsInt32 end, TS_CONST TsShaperFont *shaperFont, void *kerx)
{
    TsUInt32 version;
    TsUInt32 nTables;
    TsUInt8 *bytes;
    TsUInt32 offset;
    TsUInt32  length, coverage,/* tupleIndex, */ format;
    TsUInt32 i;
    TsInt32 index;
    TsResult result = TS_OK;
    void *ankr;
    TsInt32 startIndex; 
    TsInt32 endIndex; 
    TsInt32 indexIncrement; 
    TsUInt8 bidiLevel; 
    /* TS_PRINTF_DEBUG(("kerxKern() was called\n")); */

    bytes = (TsUInt8 *)kerx;
    offset = 0;

    SET_AAT_RANGE(0, 0xFFFFFFFF)

    /* kerx header */
    version = AAT_UINT32(offset); /* fixed32 version The version number of the kerning table (0x00020000 for the current version). */
    if((version < 0x00020000) || (version > 0x00030000))
    {
        return TS_ERR_KERX_UNSUPPORTED_VERSION;
    }

    offset += 4;
    nTables = AAT_UINT32(offset); /* uint32 nTables The number of subtables included in the kerning table. */
    offset += 4;
    TS_CHECK_AAT_RESULT(result);

    for(index = start; index <= end; index++)
    {
        shaperText->textInfoArray[index].boundaryFlags |= TS_GPOS_OR_KERX_PROCESSED;
    }

    bidiLevel = shaperText->textInfoArray[start].bidiLevel;

    /* the following code excludes CR, LF, and CR + LF from shaping */
    if((shaperText->textInfoArray[end].character == TS_CHAR_LF) && ((shaperText->textInfoArray[end].boundaryFlags & TS_GRAPHEME_START) == 0))
    {
        end -= 2; /* if the LF is not a grapheme start, it must be in a CR + LF pair, so consume both */
    }
    else if((shaperText->textInfoArray[end].character == TS_CHAR_CR) || (shaperText->textInfoArray[end].character == TS_CHAR_LF))
    {
        end -= 1; /* isolated CR or LF, consume it */
    }

    /* check if there's anything left on the line to process */
    if (start > end)
    {
        return result;
    }

    /* determine direction based on level, even = LTR, odd = RTL */
    if(TS_IS_ODD(bidiLevel))
    {
        /* odd means RTL so go in reverse order */
        startIndex = end;
        endIndex = start;
        indexIncrement = -1;
    }
    else
    {
        /* even means LTR so we go in logical order */
        startIndex = start;
        endIndex = end;
        indexIncrement = 1;
    }

    ankr = TsShaperFont_getTable(shaperFont, TsMakeTag('a','n','k','r'));

    for(i=0; i<nTables; i++)
    {
        SET_AAT_RANGE(0, 0xFFFFFFFF)
        /* table header */ 
        length = AAT_UINT32(offset); /* uint32 length The length of this subtable in bytes, including this header. */
        SET_AAT_RANGE(offset, length)

        offset += 4;
        coverage = AAT_UINT32(offset); /* uint32 coverage Circumstances under which this table is used. */
        offset += 4;
        /* tupleIndex = AAT_UINT32(offset);*/ /* uint32 tupleIndex The tuple index (used for variations fonts). This value specifies which tuple this subtable covers. */
        offset += 4;
        format = coverage & 0xFF;
        TS_CHECK_AAT_RESULT(result);

        switch(format)
        {
            case 0:
                result = applyFormat0(shaperText, startIndex, endIndex, indexIncrement, shaperFont, kerx, offset);
                break;
            case 1:
                result = applyFormat1(shaperText, startIndex, endIndex, indexIncrement, shaperFont, kerx, offset);
                break;
            case 2:
                result = applyFormat2(shaperText, startIndex, endIndex, indexIncrement, shaperFont, kerx, offset);
                break;
#if 0
            case 3:
                result = applyFormat3(shaperText, startIndex, endIndex, shaperFont, kerx, offset);
                break;
#endif
            case 4:
                result = applyFormat4(shaperText, startIndex, endIndex, indexIncrement, shaperFont, kerx, offset, ankr);
                break;
            default:
                result = TS_ERR_KERX_UNSUPPORTED_FORMAT;
                break;
        }
        if(result != TS_OK)
        {
            if(ankr != NULL)
            {
                TsShaperFont_releaseTable(shaperFont, ankr);
            }
            return result; /* break out of loop and fall through to the code to release the ankr table. */
        }
        offset += length-12;
    }
    if(ankr != NULL)
    {
        result = TsShaperFont_releaseTable(shaperFont, ankr);
        TS_CHECK_RESULT(result);
    }
    return result;
}

#endif /* TS_NO_KERX */
