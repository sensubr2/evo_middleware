/*
 * fsmirroredfile.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/widget/widgetmanager/libamsfs/fsmirroredstream.h>
#include <slim/private/widget/widgetmanager/libamsfs/fsmirroredfile_p.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

/* Critical error for read mode */
#define FSMIRROREDFILE_READ_MODE_CRITICAL_ERROR(e) ((e) == SLIM_E_INVAL || (e) == SLIM_E_NOMEM || \
	(e) == SLIM_FS_E_ILLEGAL_STATE)

/* Private function */
static slim_int TFSMirroredFile_Initialize(TFSMirroredFile self, TFSFile in_file);

AMSFS_OVERRIDING static void     TFSMirroredFile_Finalize(TFSFile self);
AMSFS_OVERRIDING static slim_int TFSMirroredFile_SetFileName(TFSFile self,
															 const slim_char *in_filename);
AMSFS_OVERRIDING static slim_int TFSMirroredFile_Exist(TFSFile self);
AMSFS_OVERRIDING static slim_int TFSMirroredFile_Open(TFSFile self,
													  slim_int in_mode,
													  TFSStream *out_stream);
AMSFS_OVERRIDING static slim_int TFSMirroredFile_Size(TFSFile self);
AMSFS_OVERRIDING static slim_int TFSMirroredFile_DeleteFile(TFSFile self);
AMSFS_OVERRIDING static TFSFile  TFSMirroredFile_Clone(TFSFile self);


/**
 * @brief Creates an instance of TFSMirroredFile
 *
 * @param[in] in_file Instance of file class at transfer
 *
 * @return  Instance of TFSMirroredFile
 */
AMSFS_API TFSMirroredFile
FSMirroredFile_New(TFSFile in_file)
{
	TFSMirroredFile file;
	slim_int        ret;
	
	SLIM_ASSERT(in_file);
	
	file = (TFSMirroredFile)fs_handle_alloc(sizeof(iTFSMirroredFile));
	if (!file) {
		goto escape;
	}
	
	ret = TFSMirroredFile_Initialize(file, in_file);
	if (ret != SLIM_E_OK) {
		goto escape_1;
	}
	
	return file;
	
escape_1:
	fs_handle_free((slim_handle)file);
escape:
	return slim_nil;
}

static slim_int
TFSMirroredFile_Initialize(TFSMirroredFile self, TFSFile in_file)
{
	iTFSMirroredFile *iself;
	slim_int         ret;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_file);
	
	ret   = SLIM_E_OK;
	iself = TFSMirroredFile_Lock(self);
	
	iself->fBase.fVTable.fFinalize    = TFSMirroredFile_Finalize;
	iself->fBase.fVTable.fSetFileName = TFSMirroredFile_SetFileName;
	iself->fBase.fVTable.fExist       = TFSMirroredFile_Exist;
	iself->fBase.fVTable.fOpen        = TFSMirroredFile_Open;
	iself->fBase.fVTable.fSize        = TFSMirroredFile_Size;
	iself->fBase.fVTable.fDeleteFile  = TFSMirroredFile_DeleteFile;
	iself->fBase.fVTable.fClone       = TFSMirroredFile_Clone;
	iself->fBase.fClsID               = AMSFS_FILE_ID_FSMIRROREDFILE;
	
	iself->fTransfer = in_file;
	iself->fClone    = TFSFile_Clone(iself->fTransfer);
	if (!iself->fClone) {
		ret = SLIM_E_NOMEM;
	}
	
	TFSMirroredFile_Unlock(self);
	
	return ret;
}

AMSFS_OVERRIDING static void
TFSMirroredFile_Finalize(TFSFile self)
{
	iTFSMirroredFile *iself;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSMIRROREDFILE);
	
	iself = TFSMirroredFile_Lock(self);
	
	SLIM_ASSERT(iself->fTransfer && iself->fClone);
	
	TFSFile_Delete(iself->fTransfer);
	TFSFile_Delete(iself->fClone);
	
	TFSMirroredFile_Unlock(self);
}

AMSFS_OVERRIDING static slim_int
TFSMirroredFile_SetFileName(TFSFile self, const slim_char *in_filename)
{
	iTFSMirroredFile *iself;
	TString          org_filename;
	TString          clone_filename;
	slim_char        *s;
	slim_int         ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSMIRROREDFILE);
	
	ret = AMSFSUtil_CreateFileNamePair(in_filename,
									   SLIM_C('a'), SLIM_C('b'),
									   &org_filename, &clone_filename);
	if (ret != SLIM_E_OK) {
		goto escape;
	}
	
	iself = TFSMirroredFile_Lock(self);
	
	SLIM_ASSERT(iself->fTransfer && iself->fClone);
	
	s = TString_Lock(org_filename);
	ret = TFSFile_SetFileName(iself->fTransfer, s);
	TString_Unlock(org_filename);
	if (ret != SLIM_E_OK) {
		goto escape_1;
	}
	s = TString_Lock(clone_filename);
	ret = TFSFile_SetFileName(iself->fClone, s);
	TString_Unlock(clone_filename);
	
escape_1:
	TFSMirroredFile_Unlock(self);
	TString_Delete(org_filename);
	TString_Delete(clone_filename);
escape:
	SLIM_ASSERT(ret == SLIM_E_OK || ret == SLIM_FS_E_ILLEGAL_STATE ||
				ret == SLIM_E_INVAL || ret == SLIM_E_NOMEM);
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSMirroredFile_Exist(TFSFile self)
{
	iTFSMirroredFile *iself;
	slim_int         ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSMIRROREDFILE);
	
	iself = TFSMirroredFile_Lock(self);
	
	SLIM_ASSERT(iself->fTransfer && iself->fClone);
	
	ret = TFSFile_Exist(iself->fTransfer);
	if (ret == 0) {
		ret = TFSFile_Exist(iself->fClone);
	}
	
	TFSMirroredFile_Unlock(self);
	
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSMirroredFile_Open(TFSFile self, slim_int in_mode, TFSStream *out_stream)
{
	iTFSMirroredFile *iself;
	TFSStream        org_strm;
	TFSStream        cln_strm;
	slim_int         org_ret = SLIM_E_GENERIC;
	slim_int         cln_ret = SLIM_E_GENERIC;
	slim_int         err_code;
	slim_int         org_size;
	slim_int         cln_size;
	slim_bool        org_flag;
	slim_bool        cln_flag;
	slim_int         ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSMIRROREDFILE);
	
	org_strm = slim_nil;
	cln_strm = slim_nil;
	err_code = SLIM_E_OK;
	
	if (in_mode != FS_OPENMODE_READ && in_mode != FS_OPENMODE_WRITE) {
		err_code = SLIM_E_INVAL;
		goto escape;
	}
	
	iself = TFSMirroredFile_Lock(self);
	
	SLIM_ASSERT(iself->fTransfer);
	SLIM_ASSERT(iself->fClone);
	
	ret = TFSFile_Size(iself->fTransfer);
	if ((ret < 0) &&
	    (ret != SLIM_E_NOTFOUND)){
		err_code = ret;
		goto escape_2;
	}
	org_size = ret;
	
	ret = TFSFile_Size(iself->fClone);
	if ((ret < 0) &&
	    (ret != SLIM_E_NOTFOUND)){
		err_code = ret;
		goto escape_2;
	}
	cln_size = ret;
	
	if ((in_mode == FS_OPENMODE_WRITE) ||
	    (org_size == cln_size)) {
		org_flag = slim_true;
		cln_flag = slim_true;
	} else if (org_size > cln_size){
		org_flag = slim_true;
		cln_flag = slim_false;
	} else {
		SLIM_ASSERT(org_size < cln_size);
		org_flag = slim_false;
		cln_flag = slim_true;
	}
	
	if (org_flag != slim_false) {
		org_ret = TFSFile_Open(iself->fTransfer, in_mode, &org_strm);
		
		if (org_ret != SLIM_E_OK) {
			err_code = org_ret;
			if (in_mode == FS_OPENMODE_WRITE) {
				goto escape_2;
			}
			else if (cln_flag == slim_false) {
				goto escape_2;
			}
			else {
				if (FSMIRROREDFILE_READ_MODE_CRITICAL_ERROR(org_ret)) {
					goto escape_2;
				}
			}
		}
		SLIM_ASSERT(org_ret == SLIM_E_OK || org_ret == SLIM_FS_E_OPEN || org_ret == SLIM_E_NOTFOUND);
	} else {
		SLIM_ASSERT(cln_flag != slim_false);
		org_ret = SLIM_FS_E_OPEN;
	}
	
	if (cln_flag != slim_false) {
		cln_ret = TFSFile_Open(iself->fClone, in_mode, &cln_strm);
		
		if (cln_ret != SLIM_E_OK) {
			err_code = cln_ret;
			if (in_mode == FS_OPENMODE_WRITE) {
				goto escape_2;
			}
			else {
				if (org_flag == slim_false) {
					goto escape_2;
				}
				if (org_ret == cln_ret || FSMIRROREDFILE_READ_MODE_CRITICAL_ERROR(cln_ret)) {
					goto escape_2;
				}
			}
		}
	} else {
		SLIM_ASSERT(org_flag != slim_false);
		cln_ret = SLIM_FS_E_OPEN;
	}
	
	SLIM_ASSERT((org_ret == SLIM_E_OK       && cln_ret == SLIM_E_OK)       ||
				(org_ret == SLIM_E_OK       && cln_ret == SLIM_FS_E_OPEN)  ||
				(org_ret == SLIM_E_OK       && cln_ret == SLIM_E_NOTFOUND) ||
				(org_ret == SLIM_FS_E_OPEN  && cln_ret == SLIM_E_OK)       ||
				(org_ret == SLIM_E_NOTFOUND && cln_ret == SLIM_E_OK));
	SLIM_ASSERT(org_strm || cln_strm);
	
	TFSMirroredFile_Unlock(self);
	*out_stream = (TFSStream)FSMirroredStream_New(org_strm, cln_strm, in_mode);
	if (!(*out_stream)) {
		err_code = SLIM_E_NOMEM;
		goto escape_1;
	}
	
	return SLIM_E_OK;
	
escape_2:
	TFSMirroredFile_Unlock(self);
escape_1:
	if(cln_ret == SLIM_E_OK) {
		TFSStream_Close(cln_strm);
		TFSStream_Delete(cln_strm);
	}
	if(org_ret == SLIM_E_OK) {
		TFSStream_Close(org_strm);
		TFSStream_Delete(org_strm);
	}
escape:
	*out_stream = slim_nil;
	SLIM_ASSERT(err_code != SLIM_E_OK);
	return err_code;
}

AMSFS_OVERRIDING static slim_int
TFSMirroredFile_Size(TFSFile self)
{
	iTFSMirroredFile *iself;
	slim_int         ret;
	slim_int         cln_ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSMIRROREDFILE);
	
	iself = TFSMirroredFile_Lock(self);
	
	SLIM_ASSERT(iself->fTransfer);
	
	ret = TFSFile_Size(iself->fTransfer);
	
	TFSMirroredFile_Unlock(self);
	
	if (ret == SLIM_FS_E_ILLEGAL_STATE) {
		goto escape;
	}
	
	iself = TFSMirroredFile_Lock(self);
	
	SLIM_ASSERT(iself->fClone);
	
	cln_ret = TFSFile_Size(iself->fClone);
	
	TFSMirroredFile_Unlock(self);
	
	SLIM_ASSERT(cln_ret != SLIM_FS_E_ILLEGAL_STATE);
	
	if (ret < cln_ret) {
		ret = cln_ret;
	}
	
	SLIM_ASSERT(ret >= 0 || ret == SLIM_E_NOTFOUND);
	
	return ret;
	
escape:
	return SLIM_FS_E_ILLEGAL_STATE;
}

AMSFS_OVERRIDING static slim_int
TFSMirroredFile_DeleteFile(TFSFile self)
{
	iTFSMirroredFile *iself;
	slim_int         ret;
	slim_int         cln_ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSMIRROREDFILE);
	
	iself = TFSMirroredFile_Lock(self);
	
	SLIM_ASSERT(iself->fTransfer);
	
	ret = TFSFile_DeleteFile(iself->fTransfer);
	
	TFSMirroredFile_Unlock(self);
	
	if (ret == SLIM_FS_E_ILLEGAL_STATE) {
		goto escape;
	}
	
	iself = TFSMirroredFile_Lock(self);
	
	SLIM_ASSERT(iself->fClone);
	
	cln_ret = TFSFile_DeleteFile(iself->fClone);
	
	TFSMirroredFile_Unlock(self);
	
	SLIM_ASSERT(cln_ret != SLIM_FS_E_ILLEGAL_STATE);
	
	if (ret != cln_ret) {
		SLIM_ASSERT(cln_ret == SLIM_E_OK ||
					cln_ret == SLIM_E_NOTFOUND ||
					cln_ret == SLIM_FS_E_DELETE);
		
		if (ret == SLIM_FS_E_DELETE || cln_ret == SLIM_FS_E_DELETE) {
			ret = SLIM_FS_E_DELETE;
		}
		else if (ret == SLIM_E_OK || cln_ret == SLIM_E_OK) {
			ret = SLIM_E_OK;
		}
		else {
			SLIM_ASSERT(1);
		}
	}
	
	SLIM_ASSERT(ret == SLIM_E_OK || ret == SLIM_E_NOTFOUND || ret == SLIM_FS_E_DELETE);
	
	return ret;
	
escape:
	return SLIM_FS_E_ILLEGAL_STATE;
}

AMSFS_OVERRIDING static TFSFile
TFSMirroredFile_Clone(TFSFile self)
{
	SLIM_ASSERT(self);
	
	/* Clone of TFSMirroredFile is not supported */
	return slim_nil;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/fsmirroredfile_test.c>
#endif /* FS_TEST */
