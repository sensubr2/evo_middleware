/* 
 * fstransacteditem.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
#if !defined FSTRANSACTEDITEM_H
#define FSTRANSACTEDITEM_H

#include <slim/widget/widgetmanager/libamsfs/fstransactioncommon.h>


/* typedef */
typedef slim_int (*TFSTransactedItem_ExistProc)(slim_opaque in_context, const slim_char *in_itemname);
typedef slim_int (*TFSTransactedItem_CreateNewItemProc)(slim_opaque in_context, const slim_char *in_itemname);
typedef slim_int (*TFSTransactedItem_DeleteOldItemProc)(slim_opaque in_context, const slim_char *in_itemname);
typedef slim_int (*TFSTransactedItem_RollbackProc)(slim_opaque in_context, const slim_char *in_itemname);

/* enum */
enum {
    FS_TRANSACTED_ITEM_ROLLBACK,
    FS_TRANSACTED_ITEM_ROLLFORWARD
};

/* API */ 
AMSFS_API TFSTransactedItem
FSTransactedItem_New(TFSTransaction inout_transaction, const slim_char *in_itemname, slim_opaque in_context);

AMSFS_API void
TFSTransactedItem_Delete(TFSTransactedItem self);

AMSFS_API void
TFSTransactedItem_SetExistProc(TFSTransactedItem self, TFSTransactedItem_ExistProc in_proc);

AMSFS_API void
TFSTransactedItem_SetCreateNewItemProc(TFSTransactedItem self, TFSTransactedItem_CreateNewItemProc in_proc);

AMSFS_API void
TFSTransactedItem_SetDeleteOldItemProc(TFSTransactedItem self, TFSTransactedItem_DeleteOldItemProc in_proc);

AMSFS_API void
TFSTransactedItem_SetRollbackProc(TFSTransactedItem self, TFSTransactedItem_RollbackProc in_proc);

AMSFS_PROTECTED  slim_int
TFSTransactedItem_Exist(TFSTransactedItem self, const slim_char *in_itemname);

AMSFS_PROTECTED  slim_int
TFSTransactedItem_CreateNewItem(TFSTransactedItem self, const slim_char *in_itemname);

AMSFS_PROTECTED  slim_int
TFSTransactedItem_DeleteOldItem(TFSTransactedItem self, const slim_char *in_itemname);

AMSFS_PROTECTED slim_int
TFSTransactedItem_Rollback(TFSTransactedItem self, const slim_char *in_itemname);

AMSFS_PROTECTED slim_int
TFSTransactedItem_DetermineItemName(TFSTransactedItem self);

AMSFS_PROTECTED TString
TFSTransactedItem_NewItemName(TFSTransactedItem self);

AMSFS_PROTECTED TString
TFSTransactedItem_OldItemName(TFSTransactedItem self);

#endif /* !FSTRANSACTEDITEM_H */
