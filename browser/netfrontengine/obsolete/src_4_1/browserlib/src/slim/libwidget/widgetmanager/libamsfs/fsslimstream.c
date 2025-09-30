/*
 * fsslimstream.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
*/

#include <slim/private/widget/widgetmanager/libamsfs/fsslimstream_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

static void TFSSLIMStream_Initialize(TFSSLIMStream self, slim_int in_desc, slim_int in_mode);
AMSFS_OVERRIDING static slim_int TFSSLIMStream_Read(TFSStream self, slim_byte *out_buf, slim_int in_len);
AMSFS_OVERRIDING static slim_int TFSSLIMStream_Seek(TFSStream self, slim_int in_offset, slim_int in_origin);
AMSFS_OVERRIDING static slim_int TFSSLIMStream_Write(TFSStream self, slim_byte *in_buf, slim_int in_len);
AMSFS_OVERRIDING static slim_int TFSSLIMStream_Close(TFSStream  self);
AMSFS_OVERRIDING static void TFSSLIMStream_Finalize(TFSStream self);


/**
 * @brief Creates  Instance of TFSSLIMStream
 *
 * @param[in] in_desc File Descriptor
 *
 * @param[in] in_mode Open Mode
 *
 * @return  Address of Instance (TFSSLIMStream)
 */
TFSSLIMStream
FSSLIMStream_New(slim_int in_desc, slim_int in_mode)
{
	TFSSLIMStream ins;
	
	if (IS_INVALID_DESC(in_desc)) {
		return slim_nil;
	}
	if ((in_mode != FS_OPENMODE_READ) && 
				(in_mode != FS_OPENMODE_WRITE)) {
		return slim_nil;
	}
	ins = (TFSSLIMStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
	if (ins == slim_nil) {
		return slim_nil;
	}
	
	TFSSLIMStream_Initialize(ins, in_desc, in_mode);

	return ins;
}

static void
TFSSLIMStream_Initialize(TFSSLIMStream self, slim_int in_desc, slim_int in_mode)
{
	iTFSSLIMStream *iself;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(!IS_INVALID_DESC(in_desc));
	SLIM_ASSERT((in_mode == FS_OPENMODE_READ) ||
				(in_mode == FS_OPENMODE_WRITE));

	iself = TFSSLIMStream_Lock(self);
	iself->fBase.fVTable.fFinalize = TFSSLIMStream_Finalize;
	iself->fBase.fVTable.fRead = TFSSLIMStream_Read;
	iself->fBase.fVTable.fSeek = TFSSLIMStream_Seek;
	iself->fBase.fVTable.fWrite = TFSSLIMStream_Write;
	iself->fBase.fVTable.fClose = TFSSLIMStream_Close;
	iself->fBase.fClsID = AMSFS_STREAM_ID_FSSLIMSTREAM;
	iself->fBase.fMode = in_mode;
	iself->fDesc = in_desc;
	
	TFSSLIMStream_Unlock(self);
}

AMSFS_OVERRIDING static void
TFSSLIMStream_Finalize(TFSStream self)
{
	/* Empty function */
}

AMSFS_OVERRIDING static slim_int
TFSSLIMStream_Read(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	iTFSSLIMStream *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSLIMSTREAM);
	
	if (in_len == 0) {
		return 0;
	}

	if ((in_len < 0) ||
		(out_buf == slim_nil)) {
		return SLIM_E_INVAL;
	}
	

	iself = TFSSLIMStream_Lock(self);
	if (IS_INVALID_DESC(iself->fDesc)) {
		TFSSLIMStream_Unlock(self);
		return SLIM_FS_E_ILLEGAL_STATE;
	}

	if (iself->fBase.fMode == FS_OPENMODE_WRITE) {
		TFSSLIMStream_Unlock(self);
		return SLIM_E_NOTSUPPORTED;
	}
	ret = FS_slimFileReadPeer(iself->fDesc, out_buf, in_len);
	TFSSLIMStream_Unlock(self);
	if (ret < 0) {
		SLIM_ASSERT(ret == -1);
		return SLIM_FS_E_READ;
	}
	
	return ret;
}


AMSFS_OVERRIDING static slim_int
TFSSLIMStream_Seek(TFSStream self, slim_int in_offset, slim_int in_origin)
{
	iTFSSLIMStream *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSLIMSTREAM);
	
	switch (in_origin) {
	case SLIM_SEEK_SET:
	case SLIM_SEEK_CUR:
	case SLIM_SEEK_END:
		break;
	default:
		return SLIM_E_INVAL;
	}
	
	iself = TFSSLIMStream_Lock(self);
	if (IS_INVALID_DESC(iself->fDesc)) {
		TFSSLIMStream_Unlock(self);
		return SLIM_FS_E_ILLEGAL_STATE;
	}
	
	ret = FS_slimFileSeekPeer(iself->fDesc, in_offset, in_origin);
	TFSSLIMStream_Unlock(self);
	if (ret < 0) {
		return SLIM_FS_E_SEEK;
	}
	
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSSLIMStream_Write(TFSStream self, slim_byte *in_buf, slim_int in_len)
{
	iTFSSLIMStream *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSLIMSTREAM);
	
	if (in_len == 0) {
		return 0;
	}

	if ((in_len < 0) ||
		(in_buf == slim_nil)){
		return SLIM_E_INVAL;
	}
	
	iself = TFSSLIMStream_Lock(self);
	if (IS_INVALID_DESC(iself->fDesc)) {
		TFSSLIMStream_Unlock(self);
		return SLIM_FS_E_ILLEGAL_STATE;
	}
	
	if (iself->fBase.fMode == FS_OPENMODE_READ) {
		TFSSLIMStream_Unlock(self);
		return SLIM_E_NOTSUPPORTED;
	}
	ret = FS_slimFileWritePeer(iself->fDesc, in_buf, in_len);
	TFSSLIMStream_Unlock(self);
	if (ret < 0) {
		SLIM_ASSERT(ret == -1);
		return SLIM_FS_E_WRITE;
	}
	
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSSLIMStream_Close(TFSStream  self)
{
	iTFSSLIMStream *iself;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSLIMSTREAM);

	iself = TFSSLIMStream_Lock(self);
	if (! IS_INVALID_DESC(iself->fDesc)) {
		FS_slimFileClosePeer(iself->fDesc);
		iself->fDesc = -1;
		iself->fBase.fMode = -1;
	}
	TFSSLIMStream_Unlock(self);
	
	return SLIM_E_OK;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include "unittest/amsfstest/fsslimstream_test.c"
#endif /* FS_TEST */
