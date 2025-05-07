/*****************************************************************************
 *
 *  otwrdblk.c - WTLE OpenType internal Word Block implementation.
 *
 *  Copyright (C) 2005, 2013, 2015 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#include "otwrdblk.h"
#include "tsresult.h"

/*lint +fpn*/ /* be sure to check for NULL pointer issues in exported functions */

void
TsOtWordBlock_init(TsOtWordBlock *wb, void *data, TS_CONST TsOtWordBlockFuncs *funcs)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(wb);

    wb->derived = data;

#ifdef TS_USE_DYNAMIC_FUNCTION_POINTER_TABLES
    wb->funcTable = *funcs;
    wb->funcs = &wb->funcTable;
#else
    wb->funcs = funcs;
#endif
}

/*  this is defined via inline macro in header file
TsLength
TsOtWordBlock_length(TsOtWordBlock *wb)
{
    TS_ASSERT(wb != NULL);
    if (wb == NULL) return 0;

    return(wb->funcs->length(wb->derived));
}
*/

TsResult
TsOtWordBlock_append(TS_CONST TsOtWordBlock *wb, TsIndex index, TsLength count)
{
    TS_ASSERT_AND_RETURN_ERROR_IF_NULL_ARG(wb);

    return(wb->funcs->append(wb->derived, index, count));
}

TsUInt32
TsOtWordBlock_getUnicode(TS_CONST TsOtWordBlock *wb, TsIndex index)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(wb, 0)

    return(wb->funcs->getUnicode(wb->derived, index));
}

/*  this is defined via inline macro in header file
TsUInt16
TsOtWordBlock_getGlyphID(TsOtWordBlock *wb, TsIndex index)
{
    return(wb->funcs->getGlyphID(wb->derived, index));
}
*/

void
TsOtWordBlock_setGlyphID(TS_CONST TsOtWordBlock *wb, TsIndex index, TsUInt16 gID)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(wb);

    wb->funcs->setGlyphID(wb->derived, index, gID);
}

TsContextPosition
TsOtWordBlock_getContext(TS_CONST TsOtWordBlock *wb, TsIndex index)
{
    TS_ASSERT_AND_RETURN_VALUE_IF_NULL(wb, TS_CONTEXT_NONE)

    return(wb->funcs->getContext(wb->derived, index));
}

void
TsOtWordBlock_setContext(TS_CONST TsOtWordBlock *wb,
                         TsIndex index, TsContextPosition cp)
{
    TS_ASSERT_AND_RETURN_VOID_IF_NULL(wb);

    wb->funcs->setContext(wb->derived, index, cp);
}

TsPositionAdjust *
TsOtWordBlock_positionAdjust(TS_CONST TsOtWordBlock *wb, TsIndex index)
{
    TS_ASSERT_AND_RETURN_NULL_IF_NULL(wb);

    return(wb->funcs->positionAdjust(wb->derived, index));
}

/*lint -fpn */ /* turn off checking for NULL pointer issues */
