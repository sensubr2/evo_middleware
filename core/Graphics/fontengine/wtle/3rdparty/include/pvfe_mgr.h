/*****************************************************************************
 *
 *  pvfe_mgr.h - private interface to font engine manager class.
 *
 *  Copyright (C) 2005 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVFE_MGR_H
#define PVFE_MGR_H

#include "tsmem.h"
#ifdef TS_USE_EXTERNAL_USERDATA
#include "tseudata.h"
#endif
#include "tsdynarr.h"

TS_BEGIN_HEADER

/*****************************************************************************
 *
 *  The font manager object.
 *
 *  <GROUP fontmgr>
 */
struct TsFontEngineMgr_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsMemMgr *memMgr;
    TsRefCount refCount;

    TsDynamicArray /* <TsFontEngine *> */ engines;
};


TS_END_HEADER

#endif /* PVFE_MGR_H */
