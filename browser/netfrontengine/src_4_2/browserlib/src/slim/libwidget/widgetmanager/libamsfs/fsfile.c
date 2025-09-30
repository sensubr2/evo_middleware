/*
 * fsfile.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
 
#include <slim/private/widget/widgetmanager/libamsfs/fsfile_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/* Private function */
static void TFSFile_Finalize(TFSFile self);

/**
 * @brief It Finalize it.
 * 
 * @param[in,out] self TFSFile's instance.
 */
static void
TFSFile_Finalize(TFSFile self)
{
	iTFSFile *iself;
	void     (*finalize_proc)(TFSFile);
	
	SLIM_ASSERT(self);
	
	iself = TFSFile_Locate(self);
	finalize_proc = iself->fVTable.fFinalize;
	TFSFile_Unlocate(self);
	
	SLIM_ASSERT(finalize_proc);
	finalize_proc(self);
}

/**
 * @brief The file name is set.
 * 
 * @param[in,out] self         TFSFile's instance.
 * @param[in]     in_filename File name to set it.
 *
 * @return Return value of Override function
 */
AMSFS_API slim_int
TFSFile_SetFileName(TFSFile self, const slim_char *in_filename)
{
	iTFSFile *iself;
	slim_int (*set_file_name_proc)(TFSFile, const slim_char *);
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TFSFile_Locate(self);
	set_file_name_proc = iself->fVTable.fSetFileName;
	TFSFile_Unlocate(self);
	
	SLIM_ASSERT(set_file_name_proc);
	ret = set_file_name_proc(self, in_filename);
	
	return ret;
}

/**
 * @brief Whether the file exists is judged.
 * 
 * @param[in,out] self TFSFile's instance.
 *
 * @return Return value of Override function
 */
AMSFS_API slim_int
TFSFile_Exist(TFSFile self)
{
	iTFSFile *iself;
	slim_int (*exist_proc)(TFSFile);
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TFSFile_Locate(self);
	exist_proc = iself->fVTable.fExist;
	TFSFile_Unlocate(self);
	
	SLIM_ASSERT(exist_proc);
	ret = exist_proc(self);
	
	return ret;
}

/**
 * @brief The file is opened.
 * 
 * @param[in,out] self        TFSFile's instance.
 * @param[in]     in_mode     Mode that opens file.
 * @param[in,out] out_stream Area of got stream object
 *
 * @return Return value of Override function
 */
AMSFS_API slim_int
TFSFile_Open(TFSFile self, slim_int in_mode, TFSStream *out_stream)
{
	iTFSFile *iself;
	slim_int (*open_proc)(TFSFile, slim_int, TFSStream *);
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TFSFile_Locate(self);
	open_proc = iself->fVTable.fOpen;
	TFSFile_Unlocate(self);
	
	SLIM_ASSERT(open_proc);
	ret = open_proc(self, in_mode, out_stream);
	
	return ret;
}

/**
 * @brief A logical size of the reserved file is got.
 * 
 * @param[in,out] self TFSFile's instance.
 *
 * @return Return value of Override function
 */
AMSFS_API slim_int
TFSFile_Size(TFSFile self)
{
	iTFSFile *iself;
	slim_int (*size_proc)(TFSFile);
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TFSFile_Locate(self);
	size_proc = iself->fVTable.fSize;
	TFSFile_Unlocate(self);
	
	SLIM_ASSERT(size_proc);
	ret = size_proc(self);
	
	return ret;
}

/**
 * @brief Delete does the reserved file.
 * 
 * @param[in,out] self TFSFile's instance.
 *
 * @return Return value of Override function
 */
AMSFS_API slim_int
TFSFile_DeleteFile(TFSFile self)
{
	iTFSFile *iself;
	slim_int (*delete_file_proc)(TFSFile);
	slim_int ret;
	
	SLIM_ASSERT(self);
	
	iself = TFSFile_Locate(self);
	delete_file_proc = iself->fVTable.fDeleteFile;
	TFSFile_Unlocate(self);
	
	SLIM_ASSERT(delete_file_proc);
	ret = delete_file_proc(self);
	
	return ret;
}

/**
 * @brief The clone does the TFSFile's instance.
 * 
 * @param[in,out] self TFSFile's instance.
 *
 * @return Return value of Override function
 */
AMSFS_API TFSFile
TFSFile_Clone(TFSFile self)
{
	iTFSFile *iself;
	TFSFile  (*clone_proc)(TFSFile);
	TFSFile  clone_self;
	
	SLIM_ASSERT(self);
	
	iself = TFSFile_Locate(self);
	clone_proc = iself->fVTable.fClone;
	TFSFile_Unlocate(self);
	
	SLIM_ASSERT(clone_proc);
	clone_self = clone_proc(self);
	
	return clone_self;
}

/**
 * @brief Delete does the TFSFile's instance.
 * 
 * @param[in,out] self TFSFile's instance.
 */
AMSFS_API void
TFSFile_Delete(TFSFile self)
{
	SLIM_ASSERT(self);
	
	/* Override to inheritance class */
	TFSFile_Finalize(self);
	
	fs_handle_free((slim_handle)self);
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/fsfile_test.c>
#endif /* FS_TEST */
