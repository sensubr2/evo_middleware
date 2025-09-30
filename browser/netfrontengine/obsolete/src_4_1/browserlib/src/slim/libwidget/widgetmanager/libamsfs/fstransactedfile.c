/*
 * fstransactedfile.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
*/

#include <slim/private/widget/widgetmanager/libamsfs/fstransactedfile_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

static slim_int
TFSTransactedFile_Initialize(TFSTransactedFile self, TFSFile in_file, TFSTransaction in_transaction);

AMSFS_OVERRIDING static void
TFSTransactedFile_Finalize(TFSFile self);

AMSFS_OVERRIDING static slim_int
TFSTransactedFile_SetFileName(TFSFile self, const slim_char *in_filename);

AMSFS_OVERRIDING static slim_int
TFSTransactedFile_Exist(TFSFile self);

AMSFS_OVERRIDING static slim_int
TFSTransactedFile_Open(TFSFile self, slim_int in_mode, TFSStream *out_stream);

AMSFS_OVERRIDING static slim_int
TFSTransactedFile_Size(TFSFile self);

AMSFS_OVERRIDING static slim_int
TFSTransactedFile_DeleteFile(TFSFile self);

AMSFS_OVERRIDING static TFSFile
TFSTransactedFile_Clone(TFSFile self);

/**
 * @brief Creates  Instance of TFSTransactedFile
 *
 * @param[in] in_file File Name
 *
 * @param[in] in_transaction Transaction
 *
 * @return  Address of Instance (TFSTransactedFile)
 */
AMSFS_API TFSTransactedFile
FSTransactedFile_New(TFSFile in_file, TFSTransaction in_transaction)
{
	TFSTransactedFile self;
	slim_int ret;
	
	if (in_file == slim_nil) {
		return slim_nil;
	}
	
	if (in_transaction != slim_nil) {
		ret = TFSTransaction_State(in_transaction);
		if (ret != FS_TRANSACTION_INITIAL) {
			return slim_nil;
		}
	}
	
	self = (TFSTransactedFile)fs_handle_alloc(sizeof(iTFSTransactedFile));
	if (self == slim_nil) {
		return slim_nil;
	}
	
	ret = TFSTransactedFile_Initialize(self, in_file, in_transaction);
	if (ret != SLIM_E_OK) {
		fs_handle_free((slim_handle)(self));
		return slim_nil;
	}
	
	return self;
}

AMSFS_API TFSTransactedFile
FSTransactedFile_NewWithParam(TFSFile in_file, TFSTransaction in_transaction, slim_int in_param)
{
	TFSTransactedFile self;
	iTFSTransactedFile *iself;
	
	self = FSTransactedFile_New(in_file, in_transaction);
	if (self == slim_nil) {
		return slim_nil;
	}
	
	iself = TFSTransactedFile_Lock(self);
	iself->fParam = in_param;
	TFSTransactedFile_Unlock(self);
	
	return self;
}

static slim_int
TFSTransactedFile_Initialize(TFSTransactedFile self, TFSFile in_file, TFSTransaction in_transaction)
{
	iTFSTransactedFile *iself;
	slim_int ret, ret_code;
	
	ret_code = SLIM_E_OK;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(in_file != slim_nil);
	
	iself = TFSTransactedFile_Lock(self);
	
	iself->fBase.fVTable.fFinalize    = TFSTransactedFile_Finalize;
	iself->fBase.fVTable.fSetFileName = TFSTransactedFile_SetFileName;
	iself->fBase.fVTable.fExist       = TFSTransactedFile_Exist;
	iself->fBase.fVTable.fOpen        = TFSTransactedFile_Open;
	iself->fBase.fVTable.fSize        = TFSTransactedFile_Size;
	iself->fBase.fVTable.fDeleteFile  = TFSTransactedFile_DeleteFile;
	iself->fBase.fVTable.fClone       = TFSTransactedFile_Clone;
	iself->fBase.fClsID               = AMSFS_FILE_ID_FSTRANSACTEDFILE;
	iself->fFileName                  = slim_nil;
	iself->fOldFileName               = slim_nil;
	iself->fNewFileName               = slim_nil;
	iself->fTransaction               = in_transaction;
	iself->fOldFile                   = in_file;
	iself->fNewFile                   = TFSFile_Clone(iself->fOldFile);
	iself->fParam                     = 0;
	if (iself->fNewFile == slim_nil) {
		ret_code = SLIM_E_NOMEM;
		goto exit_0;
	}
	
	if (in_transaction != slim_nil) {
		ret = TFSTransaction_AddFile(in_transaction, self);
		if (ret != SLIM_E_OK) {
			TFSFile_Delete(iself->fNewFile);
			ret_code = ret;
		}
	}
	
exit_0:
	TFSTransactedFile_Unlock(self);
	return ret_code;
}

AMSFS_OVERRIDING static void
TFSTransactedFile_Finalize(TFSFile self)
{
	iTFSTransactedFile *iself;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	
	iself = TFSTransactedFile_Lock(self);
	
	SLIM_ASSERT(iself->fOldFile);
	SLIM_ASSERT(iself->fNewFile);
	
	TFSFile_Delete(iself->fOldFile);
	TFSFile_Delete(iself->fNewFile);
	if (iself->fFileName != slim_nil) {
		TString_Delete(iself->fFileName);
	}
	if (iself->fOldFileName != slim_nil) {
		TString_Delete(iself->fOldFileName);
	}
	if (iself->fNewFileName != slim_nil) {
		TString_Delete(iself->fNewFileName);
	}
	TFSTransactedFile_Unlock(self);
}

AMSFS_OVERRIDING static slim_int
TFSTransactedFile_SetFileName(TFSFile self, const slim_char *in_filename)
{
	iTFSTransactedFile *iself;
	slim_int ret_code;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	
	ret_code = SLIM_E_OK;
	
	if (in_filename == slim_nil) {
		return SLIM_E_INVAL;
	}
	if (in_filename[0] == '\0') {
		return SLIM_E_INVAL;
	}
	
	iself = TFSTransactedFile_Lock(self);
	
	if (iself->fFileName != slim_nil) {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	iself->fFileName = String_NewCS((slim_char *)(in_filename));
	if (iself->fFileName == slim_nil) {
		ret_code = SLIM_E_NOMEM;
		goto exit_0;
	}
	
	if (iself->fTransaction == slim_nil) {
		ret_code = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(self));
	}
	
exit_0:
	TFSSLIMFile_Unlock(self);
	return ret_code;
}

static slim_int
TFSTransactedFile_FileExist(TFSTransactedFile self, TString filename)
{
	iTFSTransactedFile *iself;
	TFSFile clone;
	slim_char *f;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	SLIM_ASSERT(filename != slim_nil);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	
	iself = TFSTransactedFile_Lock(self);
	
	clone = TFSFile_Clone(iself->fOldFile);
	if (clone == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_0;
	}
	
	f = TString_Lock(filename);
	ret = TFSFile_SetFileName(clone, f);
	TString_Unlock(filename);
	if (ret != SLIM_E_OK) {
		goto exit_1;
	}
	
	ret = TFSFile_Exist(clone);

exit_1:
	TFSFile_Delete(clone);
exit_0:
	TFSTransactedFile_Unlock(self);
	return ret;
}

AMSFS_PROTECTED slim_int
TFSTransactedFile_DetermineFileName(TFSTransactedFile self)
{
	iTFSTransactedFile *iself;
	TString filename_1, filename_2, n_file_name, o_file_name;
	slim_char *n_name, *o_name, *filename;
	slim_int ret, ret1, ret2, ret_code;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	
	iself = TFSTransactedFile_Lock(self);
	
	if ((iself->fFileName == slim_nil)    ||
	    (iself->fNewFileName != slim_nil) ||
	    (iself->fOldFileName != slim_nil)) {
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
		goto err_exit0;
	}
	
	filename = TString_Lock(iself->fFileName);
	ret = AMSFSUtil_CreateFileNamePair(filename,
								 SLIM_C('1'), SLIM_C('2'),
								 &filename_1, &filename_2);
	TString_Unlock(iself->fFileName);
								 
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto err_exit0;
	}
	
	ret1 = TFSTransactedFile_FileExist(self, filename_1);
	if (ret1 < 0) {
		ret_code = ret1;
		goto err_exit1;
	}
	
	ret2 = TFSTransactedFile_FileExist(self, filename_2);
	if (ret2 < 0) {
		ret_code = ret2;
		goto err_exit1;
	}

	if (ret1 == 0) {
		SLIM_ASSERT(ret2 >= 0);
		n_file_name = filename_1;
		o_file_name = filename_2;
	} else if (ret2 == 0) {
		SLIM_ASSERT(ret1 > 0);
		n_file_name = filename_2;
		o_file_name = filename_1;
	} else {
		SLIM_ASSERT((ret1 > 0) && (ret2 > 0));
		ret_code = SLIM_FS_E_EXIST;
		goto err_exit1;
	}
	
	n_name = TString_Lock(n_file_name);
	o_name = TString_Lock(o_file_name);
	
	ret = TFSFile_SetFileName(iself->fNewFile, n_name);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto err_exit2;
	}
	
	ret = TFSFile_SetFileName(iself->fOldFile, o_name);
	if (ret != SLIM_E_OK) {
		ret_code = ret;
		goto err_exit2;
	}
	
	TString_Unlock(n_file_name);
	TString_Unlock(o_file_name);
	
	iself->fNewFileName = n_file_name;
	iself->fOldFileName = o_file_name;
	
	TFSTransactedFile_Unlock(self);
	return SLIM_E_OK;

err_exit2:
	TString_Unlock(n_file_name);
	TString_Unlock(o_file_name);
err_exit1:
	TString_Delete(filename_1);
	TString_Delete(filename_2);
err_exit0:
	TFSTransactedFile_Unlock(self);
	return ret_code;
}

AMSFS_OVERRIDING static slim_int
TFSTransactedFile_Exist(TFSFile self)
{
	iTFSTransactedFile *iself;
	slim_int ret_code, ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	
	iself = TFSTransactedFile_Lock(self);
	
	if (iself->fTransaction == slim_nil) {
		ret_code = TFSFile_Exist(iself->fOldFile);
		goto exit_0;
	}
	
	ret = TFSTransaction_State(iself->fTransaction);
	if ((ret != FS_TRANSACTION_READBEGAN) &&
	    (ret != FS_TRANSACTION_BEGAN)){
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
	} else if (ret == FS_TRANSACTION_READBEGAN) {
		ret_code = TFSFile_Exist(iself->fOldFile);
	} else {
		SLIM_ASSERT(ret == FS_TRANSACTION_BEGAN);
		ret_code = TFSFile_Exist(iself->fNewFile);
	}
	
exit_0:
	TFSTransactedFile_Unlock(self);
	return ret_code;
}

AMSFS_OVERRIDING static slim_int
TFSTransactedFile_Open(TFSFile self, slim_int in_mode, TFSStream *out_stream)
{
	iTFSTransactedFile *iself;
	slim_int ret_code, ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	
	iself = TFSTransactedFile_Lock(self);
	
	if (iself->fTransaction == slim_nil) {
		ret_code = TFSFile_Open(iself->fOldFile, in_mode, out_stream);
		goto exit_0;
	}
	
	ret = TFSTransaction_State(iself->fTransaction);
	if ((ret != FS_TRANSACTION_READBEGAN) &&
	    (ret != FS_TRANSACTION_BEGAN)){
		*out_stream = slim_nil;
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
	} else if (ret == FS_TRANSACTION_READBEGAN) {
		ret_code = TFSFile_Open(iself->fOldFile, in_mode, out_stream);
	} else {
		SLIM_ASSERT(ret == FS_TRANSACTION_BEGAN);
		ret_code = TFSFile_Open(iself->fNewFile, in_mode, out_stream);
	}
	
exit_0:
	TFSTransactedFile_Unlock(self);
	return ret_code;
}

AMSFS_OVERRIDING static slim_int
TFSTransactedFile_Size(TFSFile self)
{
	iTFSTransactedFile *iself;
	slim_int ret_code, ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	
	iself = TFSTransactedFile_Lock(self);
	
	if (iself->fTransaction == slim_nil) {
		ret_code = TFSFile_Size(iself->fOldFile);
		goto exit_0;
	}
	
	ret = TFSTransaction_State(iself->fTransaction);
	if ((ret != FS_TRANSACTION_READBEGAN) &&
	    (ret != FS_TRANSACTION_BEGAN)){
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
	} else if (ret == FS_TRANSACTION_READBEGAN) {
		ret_code = TFSFile_Size(iself->fOldFile);
	} else {
		SLIM_ASSERT(ret == FS_TRANSACTION_BEGAN);
		ret_code = TFSFile_Size(iself->fNewFile);
	}
	
exit_0:
	TFSTransactedFile_Unlock(self);
	return ret_code;
}

AMSFS_OVERRIDING static slim_int
TFSTransactedFile_DeleteFile(TFSFile self)
{
	iTFSTransactedFile *iself;
	slim_int ret_code, ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	
	iself = TFSTransactedFile_Lock(self);
	
	if (iself->fTransaction == slim_nil) {
		ret_code = TFSFile_DeleteFile(iself->fOldFile);
		goto exit_0;
	}
	
	ret = TFSTransaction_State(iself->fTransaction);
	if ((ret != FS_TRANSACTION_READBEGAN) &&
	    (ret != FS_TRANSACTION_BEGAN)){
		ret_code = SLIM_FS_E_ILLEGAL_STATE;
	} else if (ret == FS_TRANSACTION_READBEGAN) {
		ret_code = TFSFile_DeleteFile(iself->fOldFile);
	} else {
		SLIM_ASSERT(ret == FS_TRANSACTION_BEGAN);
		ret_code = TFSFile_DeleteFile(iself->fNewFile);
	}
	
exit_0:
	TFSTransactedFile_Unlock(self);
	return ret_code;
}

AMSFS_OVERRIDING static TFSFile
TFSTransactedFile_Clone(TFSFile self)
{
	TFSTransactedFile trafileclone;
	iTFSTransactedFile *iself;
	TFSFile fsfileclone;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	
	trafileclone = slim_nil;
	
	iself = TFSTransactedFile_Lock(self);
	
	if (iself->fFileName != slim_nil) {
		goto exit_0;
	}
	
	fsfileclone = TFSFile_Clone(iself->fOldFile);
	if (fsfileclone == slim_nil) {
		goto exit_0;
	}
	
	trafileclone = FSTransactedFile_NewWithParam(fsfileclone , iself->fTransaction, iself->fParam);

	if (trafileclone == slim_nil) {
		TFSFile_Delete(fsfileclone);
	}
	
exit_0:
	TFSTransactedFile_Unlock(self);
	return (TFSFile)(trafileclone);
}

AMSFS_PROTECTED slim_int
TFSTransactedFile_DeleteOldFile(TFSTransactedFile self)
{
	iTFSTransactedFile *iself;
	slim_int ret, ret_code;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	FSTRANSACTEDFILE_ASSERT_TRANSACTION(self);
	
	iself = TFSTransactedFile_Lock(self);
	ret = TFSTransaction_State(iself->fTransaction);
	SLIM_ASSERT (ret == FS_TRANSACTION_BEGAN);
		
	ret_code = TFSFile_DeleteFile(iself->fOldFile);

	TFSTransactedFile_Unlock(self);
	return ret_code;
}

AMSFS_PROTECTED slim_int
TFSTransactedFile_DeleteNewFile(TFSTransactedFile self)
{
	iTFSTransactedFile *iself;
	slim_int ret, ret_code;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	FSTRANSACTEDFILE_ASSERT_TRANSACTION(self);
	
	iself = TFSTransactedFile_Lock(self);
	
	ret = TFSTransaction_State(iself->fTransaction);
	SLIM_ASSERT (ret == FS_TRANSACTION_BEGAN);
	
	ret_code = TFSFile_DeleteFile(iself->fNewFile);
	
	TFSTransactedFile_Unlock(self);
	return ret_code;
}

AMSFS_PROTECTED TString
TFSTransactedFile_NewFileName(TFSTransactedFile self)
{
	iTFSTransactedFile *iself;
	TString filename;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	FSTRANSACTEDFILE_ASSERT_TRANSACTION(self);
	
	iself = TFSTransactedFile_Locate(self);
	filename = iself->fNewFileName;
	TFSTransactedFile_Unlocate(self);
	
	return filename;
}

AMSFS_PROTECTED TString
TFSTransactedFile_OldFileName(TFSTransactedFile self)
{
	iTFSTransactedFile *iself;
	TString filename;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	FSTRANSACTEDFILE_ASSERT_TRANSACTION(self);
	
	iself = TFSTransactedFile_Locate(self);
	filename = iself->fOldFileName;
	TFSTransactedFile_Unlocate(self);
	
	return filename;
}

AMSFS_PROTECTED slim_int
TFSTransactedFile_Param(TFSTransactedFile self)
{
	iTFSTransactedFile *iself;
	slim_int param;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSTRANSACTEDFILE);
	FSTRANSACTEDFILE_ASSERT_TRANSACTION(self);
	
	iself = TFSTransactedFile_Locate(self);
	param = iself->fParam;
	TFSTransactedFile_Unlocate(self);
	
	return param;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include "unittest/amsfstest/fstransactedfile_test.c"
#endif /* FS_TEST */
