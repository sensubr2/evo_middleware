/*****************************************************************************
 *
 *  otjstf.c - OpenType layout JSTF table header implementation.
 *
 *  Copyright (C) 2002 Monotype Imaging Inc. All rights reserved.
 *
 *  Monotype Imaging Confidential.
 *
 ****************************************************************************/

#include "tsfixed.h"

#include "otjstf.h"
#include "otutil.h"

/*lint -esym(754, TsOtJstfHeader_::version) */

struct TsOtJstfHeader_
{
    TsFixed version;
};

TsOtJstfHeader *
TsOtJstfHeader_new(TsUInt8 *b)
{
    TS_UNUSED_PARAMETER(b);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtJstfHeader_new");
    return(NULL);
}

#ifdef TS_OT_DUMP

void
TsOtJstfHeader_dump(TsOtJstfHeader *h)
{
    TS_UNUSED_PARAMETER(h);  /* silence warning */
    TS_OT_NOT_IMPLEMENTED("TsOtJstfHeader_dump");
}

#endif /* TS_OT_DUMP */
