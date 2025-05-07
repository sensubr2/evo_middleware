/*****************************************************************************
 *
 *  pvfntmgr.h - private interface to font manager class.
 *
 *  Copyright (C) 2005 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVFNTMGR_H
#define PVFNTMGR_H

#include "tsmem.h"
#include "tseudata.h"
#include "tsdynarr.h"
#include "tsfntmgr.h"

TS_BEGIN_HEADER

/*****************************************************************************
 *
 *  The font manager object.
 *
 *  <GROUP fontmgr>
 */
struct TsFontMgr_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsMemMgr *memMgr;
    TsRefCount refCount;

    TsFontEngineMgr *engines;
    TsDynamicArray /* <TsFontMap> */ fonts;
};

TS_END_HEADER

#endif /* PVFNTMGR_H */
