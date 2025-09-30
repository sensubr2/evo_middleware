/*
 * fstransacteditem_p.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSTRANSACTEDITEM_P_H
#define FSTRANSACTEDITEM_P_H

#include <slim/widget/widgetmanager/libamsfs/fstransacteditem.h>
#include <slim/widget/widgetmanager/libamsfs/fstransaction.h>

#define TFSTransactedItem_Lock(h) ((iTFSTransactedItem *)(fs_handle_lock((slim_handle)(h))))
#define TFSTransactedItem_Unlock(h) (fs_handle_unlock((slim_handle)(h)))
#define TFSTransactedItem_Locate(h) ((iTFSTransactedItem *)(fs_handle_locate((slim_handle)(h))))
#define TFSTransactedItem_Unlocate(h) (fs_handle_unlocate((slim_handle)(h)))


typedef struct TFSTransactedItemTbl_ {
	TFSTransactedItem_ExistProc fExistProc;
	TFSTransactedItem_CreateNewItemProc fCreateNewItemProc;
	TFSTransactedItem_DeleteOldItemProc fDeleteOldItemProc;
	TFSTransactedItem_RollbackProc fRollbackProc;
} TFSTransactedItemTbl;

typedef struct iTFSTransactedItem_ {
	TFSTransactedItemTbl fItemTbl;
	TString fItemName;
	slim_opaque fConText;
	TString fOldItemName;
	TString fNewItemName;
	TFSTransaction fTransaction;
} iTFSTransactedItem;

#endif /* !FSTRANSACTEDITEM_P_H */

