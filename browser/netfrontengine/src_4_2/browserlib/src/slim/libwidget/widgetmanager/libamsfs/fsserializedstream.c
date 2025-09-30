/*
 * fsserializedstream.c
 * Copyright (C) 2010 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
 
 
#include <slim/private/widget/widgetmanager/libamsfs/fsserializedstream_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

#define FSSERIALIZED_INTSIZE 4

static void TFSSerializedStream_Initialize(TFSSerializedStream self, TFSStream in_stream);
AMSFS_OVERRIDING static void TFSSerializedStream_Finalize(TFSStream self);
AMSFS_OVERRIDING static slim_int TFSSerializedStream_Read(TFSStream self, slim_byte *out_buf, slim_int in_len);
AMSFS_OVERRIDING static slim_int TFSSerializedStream_Seek(TFSStream self, slim_int in_offset, slim_int in_origin);
AMSFS_OVERRIDING static slim_int TFSSerializedStream_Write(TFSStream self, slim_byte *in_buf, slim_int in_len);
AMSFS_OVERRIDING static slim_int TFSSerializedStream_Close(TFSStream self);


AMSFS_API TFSSerializedStream
FSSerializedStream_New(TFSStream in_stream)
{
	TFSSerializedStream stream;
	
	if (in_stream == slim_nil) {
		return slim_nil;
	}
	
	stream = (TFSSerializedStream)fs_handle_alloc(sizeof(iTFSSerializedStream));
	if (stream == slim_nil) {
		return slim_nil;
	}

	TFSSerializedStream_Initialize(stream, in_stream);
	
	return stream;
}


static void
TFSSerializedStream_Initialize(TFSSerializedStream self, TFSStream in_stream)
{
	iTFSSerializedStream *iself;
	iTFSStream *itrans;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_stream != slim_nil);
	
	iself = TFSSerializedStream_Lock(self);

	iself->fBase.fVTable.fFinalize = TFSSerializedStream_Finalize;
	iself->fBase.fVTable.fRead     = TFSSerializedStream_Read;
	iself->fBase.fVTable.fSeek     = TFSSerializedStream_Seek;
	iself->fBase.fVTable.fWrite    = TFSSerializedStream_Write;
	iself->fBase.fVTable.fClose    = TFSSerializedStream_Close;
	iself->fBase.fClsID            = AMSFS_STREAM_ID_FSSERIALIZEDSTREAM;
	iself->fTransfer               = in_stream;

	itrans = TFSStream_Locate(iself->fTransfer);
	iself->fBase.fMode = itrans->fMode;
	TFSStream_Unlocate(iself->fTransfer);
	
	TFSSerializedStream_Unlock(self);
	
}


AMSFS_OVERRIDING static void
TFSSerializedStream_Finalize(TFSStream self)
{
	iTFSSerializedStream *iself;

	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSERIALIZEDSTREAM);
	
	iself = TFSSerializedStream_Lock(self);

	TFSStream_Delete(iself->fTransfer);
	
	TFSSerializedStream_Unlock(self);
}


AMSFS_OVERRIDING static slim_int
TFSSerializedStream_Read(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	iTFSSerializedStream *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSERIALIZEDSTREAM);
	
	iself = TFSSerializedStream_Lock(self);
	
	ret = TFSStream_Read(iself->fTransfer, out_buf, in_len);
	
	TFSSerializedStream_Unlock(self);
	
	return ret;
}


AMSFS_OVERRIDING static slim_int
TFSSerializedStream_Seek(TFSStream self, slim_int in_offset, slim_int in_origin)
{
	iTFSSerializedStream *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSERIALIZEDSTREAM);
	
	iself = TFSSerializedStream_Lock(self);
	
	ret = TFSStream_Seek(iself->fTransfer, in_offset, in_origin);
	
	TFSSerializedStream_Unlock(self);
	
	return ret;
}


AMSFS_OVERRIDING static slim_int
TFSSerializedStream_Write(TFSStream self, slim_byte *in_buf, slim_int in_len)
{
	iTFSSerializedStream *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSERIALIZEDSTREAM);
	
	iself = TFSSerializedStream_Lock(self);
	
	ret = TFSStream_Write(iself->fTransfer, in_buf, in_len);
	
	TFSSerializedStream_Unlock(self);
	
	return ret;
}


AMSFS_API slim_int
TFSSerializedStream_ReadInt32(TFSSerializedStream self, slim_int *out_value)
{
	iTFSSerializedStream *iself;
	slim_byte buf[FSSERIALIZED_INTSIZE];
	slim_int ret;
	slim_int remainder = FSSERIALIZED_INTSIZE;
	
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSERIALIZEDSTREAM);
	
	iself = TFSSerializedStream_Lock(self);
	
	for ( ; ; ) {
		ret = TFSStream_Read(iself->fTransfer, &buf[FSSERIALIZED_INTSIZE - remainder], remainder);
		if (ret < 0 &&  ret != SLIM_E_WOULDBLOCK) {
			break;
		}
		else if (ret == 0) {
			ret = SLIM_E_EOF;
			break;
		}
		else if (ret == remainder) {
			*out_value = 0;
			*out_value = *out_value | (buf[0] << 24);
			*out_value = *out_value | (buf[1] << 16);
			*out_value = *out_value | (buf[2] << 8);
			*out_value = *out_value | buf[3];
			ret = SLIM_E_OK;
			break;
		}
		else if (0 < ret) {
			SLIM_ASSERT(ret < remainder);
			remainder = remainder - ret;
		}
	}
	
	TFSSerializedStream_Unlock(self);
	return ret;
}


AMSFS_API slim_int
TFSSerializedStream_ReadNewTS(TFSSerializedStream self, TString *out_value)
{
	iTFSSerializedStream *iself;
	slim_int length;
	slim_char *str;
	slim_int ret;
	slim_int remainder;
	TString temp_value;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSERIALIZEDSTREAM);

	
	ret = TFSSerializedStream_ReadInt32(self, &length);
	if (ret < 0) {
		return ret;
	}
	
	if (length < 0) {
		return SLIM_FS_E_READ;
	}
	else if (length == 0) {
		temp_value = String_NewSS(SLIM_T(""), 0);
		if (!temp_value) {
			return SLIM_E_NOMEM;
		}
		else {
			*out_value = temp_value;
			return SLIM_E_OK;
		}
	}
	
	str = fs_memory_alloc(length);
	if (str == slim_nil) {
		return SLIM_E_NOMEM;
	}

	iself = TFSSerializedStream_Lock(self);
	
	remainder = length;
	for( ; ; ){
		ret = TFSStream_Read(iself->fTransfer, &str[length - remainder], remainder);
		if (ret < 0 &&  ret != SLIM_E_WOULDBLOCK) {
			break;
		}
		else if (ret == 0) {
			ret = SLIM_E_EOF;
			break;
		}
		else if (ret == remainder) {
			temp_value = String_NewSS(str, length);
			if (!temp_value) {
				ret = SLIM_E_NOMEM;
			}
			else {
				*out_value = temp_value;
				ret = SLIM_E_OK;
			}
			break;
		}
		else if (0 < ret) {
			SLIM_ASSERT(ret < remainder);
			remainder = remainder - ret;
		}
	}
	
	TFSSerializedStream_Unlock(self);
	fs_memory_free(str);
	return ret;
}


AMSFS_API slim_int
TFSSerializedStream_WriteInt32(TFSSerializedStream self, slim_int in_value)
{
	iTFSSerializedStream *iself;
	slim_byte buf[FSSERIALIZED_INTSIZE];
	slim_int ret;
	slim_int remainder = FSSERIALIZED_INTSIZE;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSERIALIZEDSTREAM);

	buf[0] = (slim_byte)(in_value >> 24);
	buf[1] = (slim_byte)(in_value >> 16);
	buf[2] = (slim_byte)(in_value >> 8);
	buf[3] = (slim_byte)(in_value);
	
	iself = TFSSerializedStream_Lock(self);
	
	for ( ; ; ) {
		ret = TFSStream_Write(iself->fTransfer, &buf[FSSERIALIZED_INTSIZE - remainder], remainder);
		if (ret < 0) {
			break;
		}
		else if (ret == remainder) {
			ret = SLIM_E_OK;
			break;
		}
		else {
			SLIM_ASSERT(0 <= ret && ret < remainder);
			remainder = remainder - ret;
		}
	}
	
	TFSSerializedStream_Unlock(self);
	return ret;
}


AMSFS_API slim_int
TFSSerializedStream_WriteTS(TFSSerializedStream self, TString in_value)
{
	iTFSSerializedStream *iself;
	slim_int ret;
	slim_int length;
	slim_char *str;
	slim_int remainder;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSERIALIZEDSTREAM);
	
	if (in_value == slim_nil) {
		return SLIM_E_INVAL;
	}
	
	length = TString_Length(in_value);
	
	ret = TFSSerializedStream_WriteInt32(self, length);
	if (ret != SLIM_E_OK || (ret == SLIM_E_OK && length == 0)) {
		return ret;
	}
	
	str = TString_Lock(in_value);
	iself = TFSSerializedStream_Lock(self);

	remainder = length;
	for ( ; ; ) {
		ret = TFSStream_Write(iself->fTransfer, &str[length - remainder], remainder);
		if (ret < 0) {
			break;
		}
		else if (ret == remainder) {
			ret = SLIM_E_OK;
			break;
		}
		else {
			SLIM_ASSERT(0 <= ret && ret < remainder);
			remainder = remainder - ret;
		}
	}

	TFSSerializedStream_Unlock(self);
	TString_Unlock(in_value);
	return ret;
}


AMSFS_OVERRIDING static slim_int
TFSSerializedStream_Close(TFSStream self)
{
	iTFSSerializedStream *iself;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	FSSTREAM_ASSERT_CLASS_ID(self, AMSFS_STREAM_ID_FSSERIALIZEDSTREAM);
	
	iself = TFSSerializedStream_Lock(self);
	
	ret = TFSStream_Close(iself->fTransfer);
	
	TFSSerializedStream_Unlock(self);
	
	return ret;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/fsserializedstream_test.c>
#endif /* FS_TEST */

