/* 
 * fstransaction.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSTRANSACTION_H
#define FSTRANSACTION_H

#include <slim/widget/widgetmanager/libamsfs/fstransactioncommon.h>
#include <slim/widget/widgetmanager/libamsfs/fsfile.h>

/* typedef */
typedef slim_int (*TFSTransactedItemRecoverCallback)(slim_opaque in_context, const slim_char *in_name, slim_int in_recover_type);
typedef slim_int (*TFSTransactedFileRecoverCallback)(slim_opaque in_context, TString in_filename, slim_int in_param);

/* API */ 
AMSFS_API TFSTransaction
FSTransaction_New(TFSFile in_lock_file_f, TFSFile in_lock_file_b);

AMSFS_API slim_int
TFSTransaction_ReadBegin(TFSTransaction self);

AMSFS_API slim_int
TFSTransaction_Begin(TFSTransaction self);

AMSFS_API slim_int
TFSTransaction_Commit(TFSTransaction self);

AMSFS_API slim_int
TFSTransaction_Rollback(TFSTransaction self);

AMSFS_API slim_int
TFSTransaction_Recover(TFSTransaction self, TFSFile in_base_file, TFSTransactedItemRecoverCallback in_recover_cb, slim_opaque in_recover_cb_context, TFSTransactedFileRecoverCallback in_file_recover_cb, slim_opaque in_file_recover_context);

AMSFS_API void
TFSTransaction_Delete(TFSTransaction self);

/* PROTECTED */
AMSFS_PROTECTED slim_int
TFSTransaction_State(TFSTransaction self);

AMSFS_PROTECTED slim_int
TFSTransaction_AddFile(TFSTransaction self, TFSTransactedFile in_tr_file);

AMSFS_PROTECTED slim_int
TFSTransaction_AddItem(TFSTransaction self, TFSTransactedItem in_tr_item);

/* enum */
enum {
	FS_TRANSACTION_INITIAL,
	FS_TRANSACTION_READBEGAN,
	FS_TRANSACTION_BEGAN,
	FS_TRANSACTION_END
};

#endif /* !FSTRANSACTION_H */
