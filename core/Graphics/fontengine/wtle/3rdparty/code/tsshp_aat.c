/*****************************************************************************
 *
 *  tsshp_aat.c - WTLE (AAT) shaping code
 *
 *  Copyright (C) 2013  Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "pvshaper_aat.h"

#if !defined(TS_NO_MORX) || !defined(TS_NO_KERX)

static TsResult Ts_AATLookupFormat_0(void *aat, TsUInt16 lookupIndex, TsUInt32 offsetToTable, TsUInt32 tableLength, TsUInt16 *lookupValue)
{
    TsUInt8  *bytes = (TsUInt8 *)aat;
    TsResult result = TS_OK;

    SET_AAT_RANGE(offsetToTable, tableLength);

    *lookupValue = AAT_UINT16(offsetToTable + 2 + (lookupIndex << 1));
    TS_CHECK_AAT_RESULT(result);

    return result;
}

static TsResult Ts_AATLookupFormat_2(void *aat, TsUInt16 lookupIndex, TsUInt32 offsetToTable, TsUInt32 tableLength, TsUInt16 *lookupValue)
{
    TsUInt8  *bytes = (TsUInt8 *)aat;
    TsResult result = TS_OK;
    TsUInt16 unitSize;
    TsUInt16 nUnits;
    TsInt32  firstUnit;
    TsInt32  i, j, mid;
    TsUInt16 val1, val2;

    SET_AAT_RANGE(offsetToTable, tableLength);

    unitSize      = AAT_UINT16(offsetToTable + 2);/*(1 * 2)*/
    nUnits        = AAT_UINT16(offsetToTable + 4);/*(2 * 2)*/
    /*
    searchRange   = AAT_UINT16(offsetToTable + (3 * 2));
    entrySelector = AAT_UINT16(offsetToTable + (4 * 2));
    rangeShift    = AAT_UINT16(offsetToTable + (5 * 2));
    */
    firstUnit     = offsetToTable + 12;/*(6 * 2)*/
    TS_CHECK_AAT_RESULT(result);

    i = 0;
    j = nUnits - 1;
    while(i<=j)
    {
        mid = TS_INT32_DIV2((i+j));
        val2 = AAT_UINT16(firstUnit + (mid * unitSize));
        val1 = AAT_UINT16(firstUnit + (mid * unitSize) + 2);
        TS_CHECK_AAT_RESULT(result);

        if((val1 <= lookupIndex) && (lookupIndex <= val2))
        {
            *lookupValue  = AAT_UINT16(firstUnit + (mid * unitSize) + 4);
            TS_CHECK_AAT_RESULT(result);
            break;
        }
        else if(val2 < lookupIndex)
        {
            i = mid + 1;
        }
        else
        {
            j = mid - 1;
        }
    }

    return result;
}

static TsResult Ts_AATLookupFormat_4(void *aat, TsUInt16 lookupIndex, TsUInt32 offsetToTable, TsUInt32 tableLength, TsUInt16 *lookupValue)
{
    TsUInt8  *bytes = (TsUInt8 *)aat;
    TsResult result = TS_OK;
    TsUInt16 unitSize;
    TsUInt16 nUnits;
    TsInt32  firstUnit;
    TsInt32  i, j, mid;
    TsUInt16 val1, val2;
    TsUInt32 offsetOfSegment;

    SET_AAT_RANGE(offsetToTable, tableLength);

    unitSize      = AAT_UINT16(offsetToTable + 2);/*(1 * 2)*/
    nUnits        = AAT_UINT16(offsetToTable + 4);/*(2 * 2)*/
    /*
    searchRange   = AAT_UINT16(offsetToTable + (3 * 2));
    entrySelector = AAT_UINT16(offsetToTable + (4 * 2));
    rangeShift    = AAT_UINT16(offsetToTable + (5 * 2));
    */
    firstUnit     = offsetToTable + 12;/*(6 * 2)*/
    TS_CHECK_AAT_RESULT(result);

    i = 0;
    j = nUnits - 1;
    while(i<=j)
    {
        mid = TS_INT32_DIV2((i+j));
        val2 = AAT_UINT16(firstUnit + (mid * unitSize));
        val1 = AAT_UINT16(firstUnit + (mid * unitSize) + 2);
        TS_CHECK_AAT_RESULT(result);

        if((val1 <= lookupIndex) && (lookupIndex <= val2))
        {
            offsetOfSegment  = AAT_UINT16(firstUnit + (mid * unitSize) + 4);
            *lookupValue     = AAT_UINT16(offsetToTable + offsetOfSegment + (lookupIndex - val1) * 2);
            TS_CHECK_AAT_RESULT(result);
            break;
        }
        else if(val2 < lookupIndex)
        {
            i = mid + 1;
        }
        else
        {
            j = mid - 1;
        }
    }

    return result;
}
static TsResult Ts_AATLookupFormat_6(void *aat, TsUInt16 lookupIndex, TsUInt32 offsetToTable, TsUInt32 tableLength, TsUInt16 *lookupValue)
{
    TsUInt8  *bytes = (TsUInt8 *)aat;
    TsResult result = TS_OK;
    TsUInt16 unitSize;
    TsUInt16 nUnits;
    TsInt32  firstUnit;
    TsInt32  i, j, mid;
    TsUInt16 val;

    SET_AAT_RANGE(offsetToTable, tableLength);

    unitSize      = AAT_UINT16(offsetToTable + 2);/*(1 * 2)*/
    nUnits        = AAT_UINT16(offsetToTable + 4);/*(2 * 2)*/
    /*
    searchRange   = AAT_UINT16(offsetToTable + (3 * 2));
    entrySelector = AAT_UINT16(offsetToTable + (4 * 2));
    rangeShift    = AAT_UINT16(offsetToTable + (5 * 2));
    */
    firstUnit     = offsetToTable + 12;/*(6 * 2)*/
    TS_CHECK_AAT_RESULT(result);

    i = 0;
    j = nUnits - 1;
    while(i <= j)
    {
        mid = TS_INT32_DIV2((i+j));
        val = AAT_UINT16(firstUnit + (mid * unitSize));
        TS_CHECK_AAT_RESULT(result);

        if(val == lookupIndex)
        {
            *lookupValue = AAT_UINT16(firstUnit + (mid * unitSize) + 2);
            TS_CHECK_AAT_RESULT(result);
            break;
        }
        else if(val < lookupIndex)
        {
            i = mid + 1;
        }
        else
        {
            j = mid - 1;
        }
    }

    return result;
}

static TsResult Ts_AATLookupFormat_8(void *aat, TsUInt16 lookupIndex, TsUInt32 offsetToTable, TsUInt32 tableLength, TsUInt16 *lookupValue)
{
    TsUInt8  *bytes = (TsUInt8 *)aat;
    TsResult result = TS_OK;
    TsUInt16 lookupCount;
    TsUInt16 firstVal;
    TsInt32  i;

    SET_AAT_RANGE(offsetToTable, tableLength);

    firstVal = AAT_UINT16(offsetToTable + 2);/*(1 * 2)*/
    lookupCount = AAT_UINT16(offsetToTable + 4);/*(2 * 2)*/
    TS_CHECK_AAT_RESULT(result);

    if(!((lookupIndex < firstVal) || (lookupIndex >= firstVal + lookupCount)))
    {
        i = lookupIndex - firstVal;
        *lookupValue = AAT_UINT16(offsetToTable + ((3 + i) * 2));
        TS_CHECK_AAT_RESULT(result);
    }

    return result;
}

TsResult Ts_getAATLookupFunc(TsUInt16 lookupFormat, Ts_AAT_Lookup *lookupFunc)
{
    TsResult result = TS_OK;

    switch(lookupFormat)
    {
    case TS_AAT_LOOKUP_TABLE_FORMAT_0_SIMPLE_ARRAY:
        *lookupFunc = Ts_AATLookupFormat_0;
        break;
    case TS_AAT_LOOKUP_TABLE_FORMAT_2_SEGMENT_SINGLE:
        *lookupFunc = Ts_AATLookupFormat_2;
        break;
    case TS_AAT_LOOKUP_TABLE_FORMAT_4_SEGMENT_ARRAY:
        *lookupFunc = Ts_AATLookupFormat_4;
        break;
    case TS_AAT_LOOKUP_TABLE_FORMAT_6_SINGLE_TABLE:
        *lookupFunc = Ts_AATLookupFormat_6;
        break;
    case TS_AAT_LOOKUP_TABLE_FORMAT_8_TRIMMED_ARRAY:
        *lookupFunc = Ts_AATLookupFormat_8;
        break;
    default:
        *lookupFunc = NULL;
        return TS_ERR_AAT_INVALID_LOOKUP_FORMAT;
    }

    return result;
}

#endif
