/*
 * fsextchecksum.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#if !defined FSEXTCHECKSUM_H
#define FSEXTCHECKSUM_H

#include <slim/widget/widgetmanager/libamsfs/amsfs.h>
#include <slim/widget/widgetmanager/libamsfs/fsfile.h>

/* TFSExtChecksum Class Instance */
typedef struct iTFSExtChecksum_ **TFSExtChecksum;

/* value of checksum is fixed or not fixed */
enum {
	FSEXTCHECKSUM_CHECKSUM_FIX,
	FSEXTCHECKSUM_CHECKSUM_NOT_FIX
};

/* API */
AMSFS_API TFSExtChecksum FSExtChecksum_New(TFSFile in_checksum_file);
AMSFS_API slim_int TFSExtChecksum_Load(TFSExtChecksum self);
AMSFS_API slim_int TFSExtChecksum_Save(TFSExtChecksum self);
AMSFS_API void     TFSExtChecksum_Delete(TFSExtChecksum self);

/* PROTECTED */
AMSFS_PROTECTED slim_int
TFSExtChecksum_FindChecksum(
		TFSExtChecksum self,
		TString in_filename,
		slim_word *out_checksum_val,
		slim_int *out_checksum_state);
AMSFS_PROTECTED slim_int
TFSExtChecksum_InsertChecksum(
		TFSExtChecksum self,
		TString in_filename,
		slim_word in_checksum_val,
		slim_int in_checksum_state);
AMSFS_PROTECTED slim_int
TFSExtChecksum_RemoveChecksum(
		TFSExtChecksum self,
		TString in_filename);

#endif /* !FSEXTCHECKSUM_H */
