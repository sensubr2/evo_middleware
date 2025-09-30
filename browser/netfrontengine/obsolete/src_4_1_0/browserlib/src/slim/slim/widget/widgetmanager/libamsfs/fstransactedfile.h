/* 
 * fstransactedfile.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
#if !defined FSTRANSACTEDFILE_H
#define FSTRANSACTEDFILE_H

#include <slim/widget/widgetmanager/libamsfs/fstransactioncommon.h>

/* API */ 
AMSFS_API TFSTransactedFile
FSTransactedFile_New(TFSFile in_file, TFSTransaction in_transaction);

AMSFS_API TFSTransactedFile
FSTransactedFile_NewWithParam(TFSFile in_file, TFSTransaction in_transaction, slim_int in_param);

AMSFS_PROTECTED slim_int
TFSTransactedFile_DetermineFileName(TFSTransactedFile self);

AMSFS_PROTECTED slim_int
TFSTransactedFile_DeleteOldFile(TFSTransactedFile self);

AMSFS_PROTECTED slim_int
TFSTransactedFile_DeleteNewFile(TFSTransactedFile self);

AMSFS_PROTECTED TString
TFSTransactedFile_NewFileName(TFSTransactedFile self);

AMSFS_PROTECTED TString
TFSTransactedFile_OldFileName(TFSTransactedFile self);

AMSFS_PROTECTED slim_int
TFSTransactedFile_Param(TFSTransactedFile self);

#endif /* !FSTRANSACTEDFILE_H */
