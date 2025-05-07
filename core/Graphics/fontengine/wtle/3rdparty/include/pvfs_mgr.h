/*****************************************************************************
 *
 *  pvfs_mgr.h - private interface to font style manager class.
 *
 *  Copyright (C) 2005, 2008 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVFS_MGR_H
#define PVFS_MGR_H

#include "tsmem.h"
#ifdef TS_USE_EXTERNAL_USERDATA
#include "tseudata.h"
#endif
#include "tsdynarr.h"
#include "tsfs_mgr.h"
#include "pvfontst.h"

TS_BEGIN_HEADER

/*****************************************************************************
 *
 *  The font style manager object.
 *
 *  <GROUP fontmgr>
 */
struct TsFontStyleMgr_
{
#ifdef TS_USE_EXTERNAL_USERDATA
    /* IMPORTANT: If externalUserData is used then it must be the first
       element in structure. This supports a particular IDL mechanism. */
    TsExternalUserData externalUserData;
#endif

    TsMemMgr *memMgr;
    TsRefCount refCount;

    TsFontStyle matchFontStyle; /* used in TsFontStyleMgr_getFontStyle to find fs */

    TsDynamicArray /* <TsFontStyle> */ fontStyles;
};

TS_END_HEADER

#endif /* PVFS_MGR_H */
