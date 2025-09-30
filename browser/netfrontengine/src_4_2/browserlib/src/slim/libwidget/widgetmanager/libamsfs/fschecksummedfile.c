/*
 * fschecksummedfile.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libamsfs/fschecksummedfile_p.h>
#include <slim/widget/widgetmanager/libamsfs/fschecksummedstream.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

AMSFS_OVERRIDING static slim_int
TFSChecksummedFile_SetFileName(TFSFile self, const slim_char *in_filename);
AMSFS_OVERRIDING static slim_int
TFSChecksummedFile_Exist(TFSFile self);
AMSFS_OVERRIDING static slim_int
TFSChecksummedFile_Open(TFSFile self,slim_int in_mode, TFSStream *out_stream);
AMSFS_OVERRIDING static slim_int
TFSChecksummedFile_Size(TFSFile self);
AMSFS_OVERRIDING static slim_int
TFSChecksummedFile_DeleteFile(TFSFile self);
AMSFS_OVERRIDING static TFSFile
TFSChecksummedFile_Clone(TFSFile self);
AMSFS_OVERRIDING static void
TFSChecksummedFile_Finalize(TFSFile self);
static slim_int
TFSChecksummedFile_Initialize(TFSChecksummedFile self, TFSFile in_file, slim_int in_block_size);

/**
 * @brief Creates an instance of TFSChecksummedFile
 *
 * @param[in] in_file TFSFile instance of object that calculates checksum.
 *
 * @param[in] in_block_size Unit that puts checksum. (byte)
 *
 * @return  Address of TFSChecksummedFile
 */
AMSFS_API TFSChecksummedFile
FSChecksummedFile_New(TFSFile in_file, slim_int in_block_size)
{
	TFSChecksummedFile self;
	
	self = (TFSChecksummedFile)fs_handle_alloc(sizeof(iTFSChecksummedFile));
	if (self == slim_nil) {
		return slim_nil;
	}
	
	if (TFSChecksummedFile_Initialize(self, in_file, in_block_size) != SLIM_E_OK) {
		fs_handle_free((slim_handle)self);
		return slim_nil;
	}
	
	return self;
}

AMSFS_OVERRIDING static slim_int
TFSChecksummedFile_SetFileName(TFSFile self, const slim_char *in_filename)
{
	iTFSChecksummedFile *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSCHECKSUMMEDFILE);
	
	iself = TFSChecksummedFile_Lock(self);
	ret = TFSFile_SetFileName(iself->fTransfer, in_filename);
	TFSChecksummedFile_Unlock(self);
	
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSChecksummedFile_Exist(TFSFile self)
{
	iTFSChecksummedFile *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSCHECKSUMMEDFILE);
	
	iself = TFSChecksummedFile_Lock(self);
	ret = TFSFile_Exist(iself->fTransfer);
	TFSChecksummedFile_Unlock(self);
	
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSChecksummedFile_Open(TFSFile self,slim_int in_mode, TFSStream *out_stream)
{
	iTFSChecksummedFile *iself;
	TFSStream strm;
	slim_int ret;
	slim_int block_size;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSCHECKSUMMEDFILE);
	
	*out_stream = slim_nil;
	iself = TFSChecksummedFile_Lock(self);
	block_size = iself->fBlockSize;
	ret = TFSFile_Open(iself->fTransfer, in_mode, &strm);
	TFSChecksummedFile_Unlock(self);
	if (ret != SLIM_E_OK) {
		return ret;
	}
	*out_stream = (TFSStream)FSChecksummedStream_New(strm, block_size);
	if (*out_stream == slim_nil) {
		TFSStream_Close(strm);
		TFSStream_Delete(strm);
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

AMSFS_OVERRIDING static slim_int
TFSChecksummedFile_Size(TFSFile self)
{
	iTFSChecksummedFile *iself;
	slim_int ret;
	slim_int block_size;
	slim_int block_num;
	slim_int remainder;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSCHECKSUMMEDFILE);
	
	iself = TFSChecksummedFile_Lock(self);
	block_size = iself->fBlockSize;
	ret = TFSFile_Size(iself->fTransfer);
	TFSChecksummedFile_Unlock(self);
	if (ret < 0) {
		return ret;
	}
	
	block_num = ret / (block_size + AMSFS_CRC16_CHECKSUM_SIZE);
	remainder = ret % (block_size + AMSFS_CRC16_CHECKSUM_SIZE);
	if (remainder > AMSFS_CRC16_CHECKSUM_SIZE) {
		remainder -= AMSFS_CRC16_CHECKSUM_SIZE;
	}
	
	return (block_num * block_size) + remainder;
}

AMSFS_OVERRIDING static slim_int
TFSChecksummedFile_DeleteFile(TFSFile self)
{
	iTFSChecksummedFile *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSCHECKSUMMEDFILE);
	
	iself = TFSChecksummedFile_Lock(self);
	ret = TFSFile_DeleteFile(iself->fTransfer);
	TFSChecksummedFile_Unlock(self);
	
	return ret;
}

AMSFS_OVERRIDING static TFSFile
TFSChecksummedFile_Clone(TFSFile self)
{
	TFSFile clone;
	TFSFile work;
	iTFSChecksummedFile *iself;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSCHECKSUMMEDFILE);
	
	iself = TFSChecksummedFile_Lock(self);
	work = TFSFile_Clone(iself->fTransfer);
	if (work == slim_nil) {
		TFSChecksummedFile_Unlock(self);
		return slim_nil;
	}
	clone = (TFSFile)FSChecksummedFile_New(work, iself->fBlockSize);
	if (clone == slim_nil) {
		TFSFile_Delete(work);
	}
	TFSChecksummedFile_Unlock(self);
	return clone;
}

static slim_int
TFSChecksummedFile_Initialize(TFSChecksummedFile self, TFSFile in_file, slim_int in_block_size)
{
	iTFSChecksummedFile *iself;
	
	SLIM_ASSERT(self);
	
	if (in_file == slim_nil || in_block_size < 1) {
		return SLIM_E_INVAL;
	}
	
	iself = TFSChecksummedFile_Lock(self);
	
	iself->fBase.fVTable.fFinalize = TFSChecksummedFile_Finalize;
	iself->fBase.fVTable.fSetFileName = TFSChecksummedFile_SetFileName;
	iself->fBase.fVTable.fExist = TFSChecksummedFile_Exist;
	iself->fBase.fVTable.fOpen = TFSChecksummedFile_Open;
	iself->fBase.fVTable.fSize = TFSChecksummedFile_Size;
	iself->fBase.fVTable.fDeleteFile = TFSChecksummedFile_DeleteFile;
	iself->fBase.fVTable.fClone = TFSChecksummedFile_Clone;
	iself->fBase.fClsID = AMSFS_FILE_ID_FSCHECKSUMMEDFILE;
	
	iself->fTransfer = in_file;
	iself->fBlockSize = in_block_size;
	
	TFSChecksummedFile_Unlock(self);
	return SLIM_E_OK;
}

AMSFS_OVERRIDING static void
TFSChecksummedFile_Finalize(TFSFile self)
{
	iTFSChecksummedFile *iself;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSCHECKSUMMEDFILE);

	iself = TFSChecksummedFile_Lock(self);
	TFSFile_Delete(iself->fTransfer);
	TFSChecksummedFile_Unlock(self);
	return;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/fschecksummedfile_test.c>
#endif /* FS_TEST */
