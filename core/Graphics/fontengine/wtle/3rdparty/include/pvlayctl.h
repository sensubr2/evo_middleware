/*****************************************************************************
 *
 *  pvlayctl.h - LayoutControl object private interface.
 *
 *  Copyright (C) 2005 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVLAYCTL_H
#define PVLAYCTL_H

#include "tsproj.h"
#include "tsdynarr.h"
#include "tsthaidi.h"
#include "tssubsdi.h"
#ifdef TS_USE_EXTERNAL_USERDATA
#include "tseudata.h"
#endif

TS_BEGIN_HEADER

struct TsLayoutControl_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsThaiDict *thaiDict;       /* Thai only */
    TsSubstDict *substDict1;    /* base substitution dictionary */
    TsSubstDict *substDict2;    /* supplemental substitution dictionary */

    TsDynamicArray /* <TsObserverInfo> */ observers;
    TsRefCount refCount;
    TsRefCount observerCount;
    TsMemMgr *memMgr;           /*  memory manager object, or NULL */
};

TS_END_HEADER

#endif /* PVLAYCTL_H */
