/*****************************************************************************
 *
 *  pvfb_list.h - private interface to font fallback list class.
 *
 *  Copyright (C) 2013 Monotype Imaging Inc. All rights reserved.
 *
 *  Confidential Information of Monotype Imaging Inc.
 *
 ****************************************************************************/

#ifndef PVFB_LIST_H
#define PVFB_LIST_H

#include "tsfallbacklist.h"

TS_BEGIN_HEADER

/*****************************************************************************
 *
 *  The font fallback list object.
 *
 *  <GROUP fontfallbacklist>
 */
struct TsFallbackList_
{
    TsMemMgr *memMgr;
    TsRefCount refCount;
    TsRefCount observerCount;

    TsDynamicArray /* <TsObserverInfo> */ observers;
    TsDynamicArray /* <TsFont*> */ fallbackFonts;
};

void TsFallbackList_sendMessage(TS_CONST TsFallbackList *fallbackList, TsEvent event, TS_CONST TsFallbackMessageData *data);

TS_END_HEADER

#endif /* PVFB_LIST_H */
