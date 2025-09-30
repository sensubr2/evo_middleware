/*
 * fsstream.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
 
#include <slim/private/widget/widgetmanager/libamsfs/fsstream_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/* Private function */
static void TFSStream_Finalize(TFSStream self);

/**
 * @brief It Finalize it.
 * 
 * @param[in,out] self TFSStream's instance.
 */
static void
TFSStream_Finalize(TFSStream self)
{
	iTFSStream *iself;
	void       (*finalize_proc)(TFSStream);
	
	SLIM_ASSERT(self);
	
	iself = TFSStream_Locate(self);
	finalize_proc = iself->fVTable.fFinalize;
	TFSStream_Unlocate(self);
	
	SLIM_ASSERT(finalize_proc);
	finalize_proc(self);
	
}

/**
 * @brief The stream is read.
 * 
 * @param[in,out] self     TFSStream's instance.
 * @param[out]    out_buf Pointer to read byte.
 * @param[in]     in_len   Length to read.
 *
 * @return Return value of Override function
 */
AMSFS_API slim_int
TFSStream_Read(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	iTFSStream *iself;
	slim_int (*read_proc)(TFSStream , slim_byte *, slim_int);
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TFSStream_Locate(self);
	read_proc = iself->fVTable.fRead;
	TFSStream_Unlocate(self);
	
	SLIM_ASSERT(read_proc);
	ret = read_proc(self, out_buf, in_len);
	
	return ret;
}

/**
 * @brief The stream is seek.
 * 
 * @param[in,out] self      TFSStream's instance.
 * @param[in]     in_offset Amount of seek.
 * @param[in]     in_origin Starting position for seek.
 *
 * @return Return value of Override function
 */
AMSFS_API slim_int
TFSStream_Seek(TFSStream self, slim_int in_offset, slim_int in_origin)
{
	iTFSStream *iself;
	slim_int (*seek_proc)(TFSStream, slim_int, slim_int);
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TFSStream_Locate(self);
	seek_proc = iself->fVTable.fSeek;
	TFSStream_Unlocate(self);
	
	SLIM_ASSERT(seek_proc);
	ret = seek_proc(self, in_offset, in_origin);
	
	return ret;
}

/**
 * @brief The stream is write.
 * 
 * @param[in,out] self    TFSStream's instance.
 * @param[in]     in_buf Pointer to written byte.
 * @param[in]     in_len  Length to write.
 *
 * @return Return value of Override function
 */
AMSFS_API slim_int
TFSStream_Write(TFSStream self, slim_byte *in_buf, slim_int in_len)
{
	iTFSStream *iself;
	slim_int (*write_proc)(TFSStream, slim_byte *, slim_int);
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TFSStream_Locate(self);
	write_proc = iself->fVTable.fWrite;
	TFSStream_Unlocate(self);
	
	SLIM_ASSERT(write_proc);
	ret = write_proc(self, in_buf, in_len);
	
	return ret;
}

/**
 * @brief The stream is close.
 * 
 * @param[in,out] self TFSStream's instance.
 *
 * @return Return value of Override function
 */
AMSFS_API slim_int
TFSStream_Close(TFSStream self)
{
	iTFSStream *iself;
	slim_int (*close_proc)(TFSStream);
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TFSStream_Locate(self);
	close_proc = iself->fVTable.fClose;
	TFSStream_Unlocate(self);
	
	SLIM_ASSERT(close_proc);
	ret = close_proc(self);
	
	return ret;
}

/**
 * @brief Delete does the TFSStream's instance.
 * 
 * @param[in,out] self TFSStream's instance.
 */
AMSFS_API void
TFSStream_Delete(TFSStream self)
{
	SLIM_ASSERT(self);
	
	/* Override to inheritance class */
	TFSStream_Finalize(self);
	
	fs_handle_free((slim_handle)self);
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/fsstream_test.c>
#endif /* FS_TEST */
