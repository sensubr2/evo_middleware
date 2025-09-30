/*
 * fsextchecksummedfile.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libamsfs/fsextchecksummedfile_p.h>
#include <slim/widget/widgetmanager/libamsfs/fsextchecksummedstream.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

AMSFS_OVERRIDING static slim_int
TFSExtChecksummedFile_SetFileName(TFSFile self, const slim_char *in_filename);
AMSFS_OVERRIDING static slim_int
TFSExtChecksummedFile_Exist(TFSFile self);
AMSFS_OVERRIDING static slim_int
TFSExtChecksummedFile_Open(TFSFile self,slim_int in_mode, TFSStream *out_stream);
AMSFS_OVERRIDING static slim_int
TFSExtChecksummedFile_Size(TFSFile self);
AMSFS_OVERRIDING static slim_int
TFSExtChecksummedFile_DeleteFile(TFSFile self);
AMSFS_OVERRIDING static TFSFile
TFSExtChecksummedFile_Clone(TFSFile self);
AMSFS_OVERRIDING static void
TFSExtChecksummedFile_Finalize(TFSFile self);
static slim_int
TFSExtChecksummedFile_Initialize(TFSExtChecksummedFile self, TFSFile in_file, TFSExtChecksum in_checksum);

/**
 * @brief Creates an instance of TFSExtChecksummedFile
 *
 * @param[in] in_file TFSFile instance of object that calculates checksum.
 *
 * @param[in] in_checksum TFSExtChecksum instance
 *
 * @return  Address of TFSExtChecksummedFile
 */
AMSFS_API TFSExtChecksummedFile
FSExtChecksummedFile_New(TFSFile in_file, TFSExtChecksum in_checksum)
{
	TFSExtChecksummedFile self;
	
	self = (TFSExtChecksummedFile)fs_handle_alloc(sizeof(iTFSExtChecksummedFile));
	if (self == slim_nil) {
		return slim_nil;
	}
	
	if (TFSExtChecksummedFile_Initialize(self, in_file, in_checksum) != SLIM_E_OK) {
		fs_handle_free((slim_handle)self);
		return slim_nil;
	}
	
	return self;
}

AMSFS_OVERRIDING static slim_int
TFSExtChecksummedFile_SetFileName(TFSFile self, const slim_char *in_filename)
{
	iTFSExtChecksummedFile *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSEXTCHECKSUMMEDFILE);
	
	iself = TFSExtChecksummedFile_Lock(self);
	ret = TFSFile_SetFileName(iself->fTransfer, in_filename);
	if (ret != SLIM_E_OK) {
		goto exit_0;
	}
	
	iself->fFileName = String_NewCS((slim_char *)in_filename);
	if (iself->fFileName == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_0;
	}
	
exit_0:
	TFSExtChecksummedFile_Unlock(self);
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSExtChecksummedFile_Exist(TFSFile self)
{
	iTFSExtChecksummedFile *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSEXTCHECKSUMMEDFILE);
	
	iself = TFSExtChecksummedFile_Lock(self);
	ret = TFSFile_Exist(iself->fTransfer);
	TFSExtChecksummedFile_Unlock(self);
	
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSExtChecksummedFile_Open(TFSFile self, slim_int in_mode, TFSStream *out_stream)
{
	iTFSExtChecksummedFile *iself;
	TFSStream strm;
	slim_int ret;
	slim_int filesize = 0;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSEXTCHECKSUMMEDFILE);
	
	*out_stream = slim_nil;
	iself = TFSExtChecksummedFile_Lock(self);
	ret = TFSFile_Open(iself->fTransfer, in_mode, &strm);
	if (ret != SLIM_E_OK) {
		goto exit_0;
	}
	
	if (in_mode == FS_OPENMODE_READ) {
		filesize = TFSFile_Size(self);
		SLIM_ASSERT(filesize >= 0);
		ret = TFSExtChecksum_FindChecksum(iself->fChecksum, iself->fFileName, slim_nil, slim_nil);
		if (ret != SLIM_E_OK) {
			ret = SLIM_FS_E_OPEN;
			goto exit_1;
		}
	} else if (in_mode == FS_OPENMODE_WRITE) {
		ret = TFSExtChecksum_InsertChecksum(iself->fChecksum, iself->fFileName, 0, FSEXTCHECKSUM_CHECKSUM_NOT_FIX);
		if (ret != SLIM_E_OK) {
			goto exit_1;
		}
	} else {
		SLIM_ASSERT(0);
	}
	
	*out_stream = (TFSStream)FSExtChecksummedStream_New(strm, iself->fChecksum, iself->fFileName, filesize);
	if (*out_stream == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_1;
	}
	ret = SLIM_E_OK;
	goto exit_0;
	
exit_1:
	TFSStream_Close(strm);
	TFSStream_Delete(strm);
exit_0:
	TFSExtChecksummedFile_Unlock(self);
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSExtChecksummedFile_Size(TFSFile self)
{
	iTFSExtChecksummedFile *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSEXTCHECKSUMMEDFILE);
	
	iself = TFSExtChecksummedFile_Lock(self);
	ret = TFSFile_Size(iself->fTransfer);
	TFSExtChecksummedFile_Unlock(self);
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSExtChecksummedFile_DeleteFile(TFSFile self)
{
	iTFSExtChecksummedFile *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSEXTCHECKSUMMEDFILE);
	
	iself = TFSExtChecksummedFile_Lock(self);
	ret = TFSFile_DeleteFile(iself->fTransfer);
	if (ret == SLIM_E_OK || ret == SLIM_E_NOTFOUND) {
		(void)TFSExtChecksum_RemoveChecksum(iself->fChecksum, iself->fFileName);
	}
	TFSExtChecksummedFile_Unlock(self);
	
	return ret;
}

AMSFS_OVERRIDING static TFSFile
TFSExtChecksummedFile_Clone(TFSFile self)
{
	TFSFile clone;
	TFSFile work;
	iTFSExtChecksummedFile *iself;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSEXTCHECKSUMMEDFILE);
	
	iself = TFSExtChecksummedFile_Lock(self);
	work = TFSFile_Clone(iself->fTransfer);
	if (work == slim_nil) {
		TFSExtChecksummedFile_Unlock(self);
		return slim_nil;
	}
	clone = (TFSFile)FSExtChecksummedFile_New(work, iself->fChecksum);
	if (clone == slim_nil) {
		TFSFile_Delete(work);
	}
	TFSExtChecksummedFile_Unlock(self);
	return clone;
}

static slim_int
TFSExtChecksummedFile_Initialize(TFSExtChecksummedFile self, TFSFile in_file, TFSExtChecksum in_checksum)
{
	iTFSExtChecksummedFile *iself;
	
	SLIM_ASSERT(self);
	
	if (in_file == slim_nil || in_checksum == slim_nil) {
		return SLIM_E_INVAL;
	}
	
	iself = TFSExtChecksummedFile_Lock(self);
	
	iself->fBase.fVTable.fFinalize = TFSExtChecksummedFile_Finalize;
	iself->fBase.fVTable.fSetFileName = TFSExtChecksummedFile_SetFileName;
	iself->fBase.fVTable.fExist = TFSExtChecksummedFile_Exist;
	iself->fBase.fVTable.fOpen = TFSExtChecksummedFile_Open;
	iself->fBase.fVTable.fSize = TFSExtChecksummedFile_Size;
	iself->fBase.fVTable.fDeleteFile = TFSExtChecksummedFile_DeleteFile;
	iself->fBase.fVTable.fClone = TFSExtChecksummedFile_Clone;
	iself->fBase.fClsID = AMSFS_FILE_ID_FSEXTCHECKSUMMEDFILE;
	
	iself->fTransfer = in_file;
	iself->fChecksum = in_checksum;
	iself->fFileName = slim_nil;
	
	TFSExtChecksummedFile_Unlock(self);
	return SLIM_E_OK;
}

AMSFS_OVERRIDING static void
TFSExtChecksummedFile_Finalize(TFSFile self)
{
	iTFSExtChecksummedFile *iself;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSEXTCHECKSUMMEDFILE);
	
	iself = TFSExtChecksummedFile_Lock(self);
	if (iself->fFileName != slim_nil) {
		TString_Delete(iself->fFileName);
	}
	TFSFile_Delete(iself->fTransfer);
	TFSExtChecksummedFile_Unlock(self);
	return;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/fsextchecksummedfile_test.c>
#endif /* FS_TEST */
