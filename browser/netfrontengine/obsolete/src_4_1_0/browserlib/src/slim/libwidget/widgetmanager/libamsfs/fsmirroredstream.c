/*
 * fsmirroredstream.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libamsfs/fsmirroredstream_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

#define iTFSMirroredStream_ChangeReadstream(iself) \
{	(iself)->fReadStream = (iself)->fSubStream; \
	(iself)->fSubStream  = slim_nil; \
}


/* Private function */
static void
TFSMirroredStream_Initialize(TFSMirroredStream  self, TFSStream in_stream1, TFSStream in_stream2, slim_int in_mode);

AMSFS_OVERRIDING static void
TFSMirroredStream_Finalize(TFSStream self);

AMSFS_OVERRIDING static slim_int
TFSMirroredStream_Read(TFSStream self, slim_byte  *out_buf, slim_int   in_len);

AMSFS_OVERRIDING static slim_int
TFSMirroredStream_Seek(TFSStream self, slim_int in_offset, slim_int in_origin);

AMSFS_OVERRIDING static slim_int
TFSMirroredStream_Write(TFSStream self, slim_byte  *in_buf, slim_int   in_len);

AMSFS_OVERRIDING static slim_int
TFSMirroredStream_Close(TFSStream self);

/**
 * @brief Creates an instance of TFSMirroredStream
 *
 * @param[in] in_stream1 Instance of stream class at transfer
 * @param[in] in_stream2 Instance of stream class at transfer clone
 * @param[in] in_mode    R/W mode
 *
 * @return  Instance of TFSMirroredStream
 */
AMSFS_PROTECTED TFSMirroredStream
FSMirroredStream_New(TFSStream in_stream1, TFSStream in_stream2, slim_int in_mode)
{
	TFSMirroredStream stream;
	
	if ((in_mode != FS_OPENMODE_READ  && in_mode != FS_OPENMODE_WRITE) ||
		(in_mode == FS_OPENMODE_READ  && (!in_stream1 && !in_stream2)) ||
		(in_mode == FS_OPENMODE_WRITE && (!in_stream1 || !in_stream2))) {
		goto escape;
	}
	
	stream = (TFSMirroredStream)fs_handle_alloc(sizeof(iTFSMirroredStream));
	if (!stream) {
		goto escape;
	}
	
	TFSMirroredStream_Initialize(stream, in_stream1, in_stream2, in_mode);
	
	return stream;
	
escape:
	return slim_nil;
}

static void
TFSMirroredStream_Initialize(TFSMirroredStream self,
							 TFSStream in_stream1,
							 TFSStream in_stream2,
							 slim_int in_mode)
{
	iTFSMirroredStream *iself;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT((in_mode == FS_OPENMODE_READ  && (in_stream1 || in_stream2)) ||
				(in_mode == FS_OPENMODE_WRITE && (in_stream1 && in_stream2)));
	
	iself = TFSMirroredStream_Lock(self);
	
	iself->fBase.fVTable.fFinalize = TFSMirroredStream_Finalize;
	iself->fBase.fVTable.fRead     = TFSMirroredStream_Read;
	iself->fBase.fVTable.fSeek     = TFSMirroredStream_Seek;
	iself->fBase.fVTable.fWrite    = TFSMirroredStream_Write;
	iself->fBase.fVTable.fClose    = TFSMirroredStream_Close;
	iself->fBase.fClsID            = AMSFS_STREAM_ID_FSMIRROREDSTREAM;
	iself->fBase.fMode             = in_mode;
	iself->fTransfer               = in_stream1;
	iself->fClone                  = in_stream2;
	iself->fReadLength             = 0;
	
	if (in_mode == FS_OPENMODE_WRITE) {
		iself->fReadStream = iself->fTransfer;
		iself->fSubStream  = iself->fClone;
	}
	else if (iself->fTransfer == slim_nil) {
		iself->fReadStream = iself->fClone;
		iself->fSubStream  = slim_nil;
	}
	else if (iself->fClone == slim_nil) {
		iself->fReadStream = iself->fTransfer;
		iself->fSubStream  = slim_nil;
	}
	else {
		SLIM_ASSERT((iself->fTransfer != slim_nil) &&
			        (iself->fClone != slim_nil));
		iself->fReadStream = iself->fTransfer;
		iself->fSubStream  = iself->fClone;
	}
	
	TFSMirroredStream_Unlock(self);
}

AMSFS_OVERRIDING static void
TFSMirroredStream_Finalize(TFSStream self)
{
	iTFSMirroredStream *iself;
	
	SLIM_ASSERT(self);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSMIRROREDSTREAM);
	
	iself = TFSMirroredStream_Lock(self);
	
	SLIM_ASSERT((iself->fBase.fMode == FS_OPENMODE_READ  && (iself->fTransfer || iself->fClone)) ||
				(iself->fBase.fMode == FS_OPENMODE_WRITE && (iself->fTransfer && iself->fClone)));
	SLIM_ASSERT(iself->fReadStream);
	
	if (iself->fTransfer) {
		TFSStream_Delete(iself->fTransfer);
	}
	if (iself->fClone) {
		TFSStream_Delete(iself->fClone);
	}
	
	TFSMirroredStream_Unlock(self);
}

AMSFS_OVERRIDING static slim_int
TFSMirroredStream_Read(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	iTFSMirroredStream *iself;
	slim_int           ret;
	
	SLIM_ASSERT(self);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSMIRROREDSTREAM);
	
	iself = TFSMirroredStream_Lock(self);
	
	SLIM_ASSERT((iself->fBase.fMode == FS_OPENMODE_READ  && (iself->fTransfer || iself->fClone)) ||
				(iself->fBase.fMode == FS_OPENMODE_WRITE && (iself->fTransfer && iself->fClone)));
	SLIM_ASSERT(iself->fReadStream);
	
	if (iself->fBase.fMode == FS_OPENMODE_WRITE) {
		ret = SLIM_E_NOTSUPPORTED;
		goto escape;
	}
	
	ret = TFSStream_Read(iself->fReadStream, out_buf, in_len);
	if (ret != SLIM_FS_E_READ) {
		SLIM_ASSERT(ret == SLIM_E_INVAL      || ret == SLIM_E_NOTSUPPORTED ||
					ret == SLIM_E_WOULDBLOCK || ret >= 0);
		
		if (ret >= 0) {
			iself->fReadLength += ret;
		}
		goto escape;
	}
	
	if (iself->fSubStream == slim_nil) {
		goto escape;
	}
	
	iTFSMirroredStream_ChangeReadstream(iself);
	
	ret = TFSStream_Seek(iself->fReadStream, iself->fReadLength, SLIM_SEEK_SET);
	if (ret < 0) {
		ret = SLIM_FS_E_READ;
		goto escape;
	}
	
	ret = TFSStream_Read(iself->fReadStream, out_buf, in_len);
	
escape:
	TFSMirroredStream_Unlock(self);
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSMirroredStream_Seek(TFSStream self, slim_int in_offset, slim_int in_origin)
{
	iTFSMirroredStream *iself;
	slim_int           ret;
	
	SLIM_ASSERT(self);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSMIRROREDSTREAM);
	
	iself = TFSMirroredStream_Lock(self);
	
	if (iself->fBase.fMode == FS_OPENMODE_WRITE) {
		ret = SLIM_E_NOTSUPPORTED;
		goto escape;
	}
	
	SLIM_ASSERT(iself->fBase.fMode == FS_OPENMODE_READ  && (iself->fTransfer || iself->fClone));
	SLIM_ASSERT(iself->fReadStream);
	
	ret = TFSStream_Seek(iself->fReadStream, in_offset, in_origin);
	if (ret >= 0) {
		iself->fReadLength = ret;
		goto escape;
	}
	
	if (iself->fSubStream == slim_nil) {
		goto escape;
	}
	
	iTFSMirroredStream_ChangeReadstream(iself);
	
	ret = TFSStream_Seek(iself->fReadStream, iself->fReadLength, SLIM_SEEK_SET);
	if (ret < 0) {
		ret = SLIM_FS_E_SEEK;
		goto escape;
	}
	
	ret = TFSStream_Seek(iself->fReadStream, in_offset, in_origin);
	if (ret >= 0) {
		iself->fReadLength = ret;
		goto escape;
	}
	
escape:
	TFSMirroredStream_Unlock(self);
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSMirroredStream_Write(TFSStream self, slim_byte *in_buf, slim_int in_len)
{
	iTFSMirroredStream *iself;
	TFSStream          stream;
	slim_int           org_ret;
	slim_int           cln_ret;
	slim_int           ret;
	slim_int           remain_size;
	slim_int           write_size;
	slim_int           offset;
	slim_byte          *work_buf;
	
	SLIM_ASSERT(self);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSMIRROREDSTREAM);
	
	iself = TFSMirroredStream_Lock(self);
	
	SLIM_ASSERT((iself->fBase.fMode == FS_OPENMODE_READ  && (iself->fTransfer || iself->fClone)) ||
				(iself->fBase.fMode == FS_OPENMODE_WRITE && (iself->fTransfer && iself->fClone)));
	SLIM_ASSERT(iself->fReadStream);
	
	if (iself->fBase.fMode == FS_OPENMODE_READ) {
		ret = SLIM_E_NOTSUPPORTED;
		goto escape;
	}
	
	ret = 0;
	
	org_ret = TFSStream_Write(iself->fTransfer, in_buf, in_len);
	if (org_ret < 0) {
		ret = org_ret;
		goto escape;
	}
	
	cln_ret = TFSStream_Write(iself->fClone, in_buf, in_len);
	if ((org_ret == cln_ret) || (cln_ret < 0)) {
		ret = cln_ret;
		goto escape;
	}
	
	SLIM_ASSERT((org_ret >= 0) &&
				(cln_ret >= 0));
	
	if (org_ret < cln_ret) {
		ret    = cln_ret;
		stream = iself->fTransfer;
		offset = org_ret;
	}
	else {
		ret    = org_ret;
		stream = iself->fClone;
		offset = cln_ret;
	}
	work_buf   = in_buf + offset;
	remain_size = ret    - offset;
	
	while (remain_size > 0) {
		write_size = TFSStream_Write(stream, work_buf, remain_size);
		if (write_size == 0) {
			continue;
		}
		if (write_size < 0) {
			ret = write_size;
			goto escape;
		}
		work_buf   += write_size;
		remain_size -= write_size;
	}
	
escape:
	TFSMirroredStream_Unlock(self);
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSMirroredStream_Close(TFSStream self)
{
	iTFSMirroredStream *iself;
	slim_int           ret;
	slim_int           work_ret;
	
	SLIM_ASSERT(self);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSMIRROREDSTREAM);
	
	iself = TFSMirroredStream_Lock(self);
	
	SLIM_ASSERT((iself->fBase.fMode == FS_OPENMODE_READ  && (iself->fTransfer || iself->fClone)) ||
				(iself->fBase.fMode == FS_OPENMODE_WRITE && (iself->fTransfer && iself->fClone)));
	SLIM_ASSERT(iself->fReadStream);
	
	ret = SLIM_E_OK;
	
	if (iself->fTransfer) {
		work_ret = TFSStream_Close(iself->fTransfer);
		if (work_ret != SLIM_E_OK) {
			ret = work_ret;
		}
	}
	if (iself->fClone) {
		work_ret = TFSStream_Close(iself->fClone);
		if (work_ret != SLIM_E_OK) {
			ret = work_ret;
		}
	}
	
	TFSMirroredStream_Unlock(self);
	
	return ret;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/fsmirroredstream_test.c>
#endif /* FS_TEST */
