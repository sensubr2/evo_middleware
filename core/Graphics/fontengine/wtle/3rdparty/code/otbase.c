/*****************************************************************************
 *
 *  otbase.c - OpenType layout BASE table header implementation.
 *
 *  Copyright (C) 2002 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#include "tsfixed.h"

#include "otbase.h"
#include "otutil.h"

/*lint -esym(754, TsOtBaseHeader_::version) */

struct TsOtBaseHeader_
{
    TsFixed version;
};

TsOtBaseHeader *
TsOtBaseHeader_new(TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(b);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtBaseHeader_new");
    return(NULL);
}

#ifdef TS_OT_DUMP

void
TsOtBaseHeader_dump(TsOtBaseHeader *h)
{
    TS_UNUSED_PARAMETER(h);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtBaseHeader_dump");
}

#endif /* TS_OT_DUMP */
