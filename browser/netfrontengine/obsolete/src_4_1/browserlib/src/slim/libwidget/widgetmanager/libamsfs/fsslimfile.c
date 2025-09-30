/*
 * fsslimfile.c
 * Copyright (C) 2006-2007 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include <slim/private/widget/widgetmanager/libamsfs/fsslimfile_p.h>
#include <slim/private/widget/widgetmanager/libamsfs/fsslimstream_p.h>
#include <slim/widget/widgetmanager/libamsfs/fsslimstream.h>

#ifdef SLIM_CONFIG_USE_WIDGETMANAGER

AMSFS_OVERRIDING static slim_int
TFSSLIMFile_SetFileName(TFSFile self, const slim_char *in_filename);
AMSFS_OVERRIDING static slim_int
TFSSLIMFile_Exist(TFSFile self);
AMSFS_OVERRIDING static slim_int
TFSSLIMFile_Open(TFSFile self,slim_int in_mode, TFSStream *out_stream);
AMSFS_OVERRIDING static slim_int
TFSSLIMFile_Size(TFSFile self);
AMSFS_OVERRIDING static slim_int
TFSSLIMFile_DeleteFile(TFSFile self);
AMSFS_OVERRIDING static TFSFile
TFSSLIMFile_Clone(TFSFile self);
AMSFS_OVERRIDING static void
TFSSLIMFile_Finalize(TFSFile self);
static slim_int
TFSSLIMFile_Initialize(TFSSLIMFile self, const slim_char *in_base_dir, const slim_char *in_base_prefix);

/**
 * @brief The instance of TFSSLIMFile is generated
 *
 * @param[in] in_base_dir Directory path when real file name is generated
 *
 * @param[in] in_base_prefix Prefix when real file name is generated
 *
 * @return  Address of TFSSLIMFile
 */
AMSFS_API TFSSLIMFile
FSSLIMFile_New(const slim_char *in_base_dir, const slim_char *in_base_prefix)
{
	TFSSLIMFile self = (TFSSLIMFile)fs_handle_alloc(sizeof(iTFSSLIMFile));
	if (self == slim_nil) {
		return slim_nil;
	}
	
	if (TFSSLIMFile_Initialize(self, in_base_dir, in_base_prefix) != SLIM_E_OK) {
		fs_handle_free((slim_handle)self);
		return slim_nil;
	}
	
	return self;
}

AMSFS_OVERRIDING static slim_int
TFSSLIMFile_SetFileName(TFSFile self, const slim_char *in_filename)
{
	iTFSSLIMFile *iself;
	TStringFormatCookie cookie;
	slim_int ret;
	
	SLIM_ASSERT(self != slim_nil);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSSLIMFILE);
	
	if (in_filename == slim_nil) {
		return SLIM_E_INVAL;
	}
	if (in_filename[0] == '\0') {
		return SLIM_E_INVAL;
	}
	
	iself = TFSSLIMFile_Lock(self);
	
	if (iself->fFilepath != slim_nil) {
		ret = SLIM_FS_E_ILLEGAL_STATE;
		goto exit_0;
	}
	
	iself->fFilepath = String_NewTS(iself->fBaseDir);
	if (iself->fFilepath == slim_nil) {
		ret = SLIM_E_NOMEM;
		goto exit_0;
	}
	TString_StartFormat(iself->fFilepath, &cookie);
	if (!TString_FormatTS(iself->fFilepath, &cookie, iself->fBasePrefix)) {
		ret = SLIM_E_NOMEM;
		goto exit_1;
	}
	if (!TString_FormatCS(iself->fFilepath, &cookie, (slim_char *)in_filename)) {
		ret = SLIM_E_NOMEM;
		goto exit_1;
	}
	TString_EndFormat(iself->fFilepath, &cookie);
	ret = SLIM_E_OK;
	goto exit_0;
	
exit_1:
	TString_EndFormat(iself->fFilepath, &cookie);
	TString_Delete(iself->fFilepath);
exit_0:
	TFSSLIMFile_Unlock(self);
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSSLIMFile_Exist(TFSFile self)
{
	slim_int ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSSLIMFILE);
	
	ret = TFSSLIMFile_Size(self);
	if (ret == SLIM_E_NOTFOUND) {
		return 0;
	}
	if (ret == SLIM_FS_E_ILLEGAL_STATE) {
		return SLIM_FS_E_ILLEGAL_STATE;
	}
	SLIM_ASSERT(ret >= 0);
	return 1;
}

AMSFS_OVERRIDING static slim_int
TFSSLIMFile_Open(TFSFile self,slim_int in_mode, TFSStream *out_stream)
{
	iTFSSLIMFile *iself;
	slim_int desc;
	slim_int open_mode;
	slim_int ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSSLIMFILE);
	
	*out_stream = slim_nil;
	if ((in_mode != FS_OPENMODE_READ) && (in_mode != FS_OPENMODE_WRITE)) {
		return SLIM_E_INVAL;
	}
	iself = TFSSLIMFile_Lock(self);
	if (iself->fFilepath == slim_nil) {
		TFSSLIMFile_Unlock(self);
		return SLIM_FS_E_ILLEGAL_STATE;
	}
	
	if (in_mode == FS_OPENMODE_READ) {
		open_mode = SLIM_STREAM_READ;
	} else {
		open_mode = SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE;
	}
	desc = FS_slimFileOpenPeer(TString_Lock(iself->fFilepath), open_mode);
	TString_Unlock(iself->fFilepath);
	TFSSLIMFile_Unlock(self);
	
	if (IS_INVALID_DESC(desc)) {
		if (in_mode == FS_OPENMODE_READ) {
			ret = TFSSLIMFile_Exist(self);
			if (ret > 0) {
				return SLIM_FS_E_OPEN;
			} else if (ret == 0) {
				return SLIM_E_NOTFOUND;
			} else {
				SLIM_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
				return SLIM_FS_E_ILLEGAL_STATE;
			}
		} else {
			return SLIM_FS_E_OPEN;
		}
	}
	
	*out_stream = (TFSStream)FSSLIMStream_New(desc, in_mode);
	if (*out_stream == slim_nil) {
		FS_slimFileClosePeer(desc);
		return SLIM_E_NOMEM;
	}
	return SLIM_E_OK;
}

AMSFS_OVERRIDING static slim_int
TFSSLIMFile_Size(TFSFile self)
{
	iTFSSLIMFile *iself;
	slim_int ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSSLIMFILE);
	
	iself = TFSSLIMFile_Lock(self);
	if (iself->fFilepath == slim_nil) {
		TFSSLIMFile_Unlock(self);
		return SLIM_FS_E_ILLEGAL_STATE;
	}
	
	ret = FS_slimFileExtGetSizePeer(TString_Lock(iself->fFilepath));
	TString_Unlock(iself->fFilepath);
	TFSSLIMFile_Unlock(self);
	
	if (ret < 0) {
		SLIM_ASSERT(ret == -1);
		return SLIM_E_NOTFOUND;
	}
	return ret;
}

AMSFS_OVERRIDING static slim_int
TFSSLIMFile_DeleteFile(TFSFile self)
{
	iTFSSLIMFile *iself;
	slim_int iret;
	slim_int ret;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSSLIMFILE);
	
	iself = TFSSLIMFile_Lock(self);
	if (iself->fFilepath == slim_nil) {
		TFSSLIMFile_Unlock(self);
		return SLIM_FS_E_ILLEGAL_STATE;
	}
	
	ret = FS_slimFileDeletePeer(TString_Lock(iself->fFilepath));
	TString_Unlock(iself->fFilepath);
	TFSSLIMFile_Unlock(self);
	
	if (ret == -1) {
		iret = TFSSLIMFile_Exist(self);
		if (iret > 0) {
			return SLIM_FS_E_DELETE;
		} else if (iret == 0) {
			return SLIM_E_NOTFOUND;
		} else {
			SLIM_ASSERT(iret == SLIM_FS_E_ILLEGAL_STATE);
			return SLIM_FS_E_ILLEGAL_STATE;
		}
	}
	SLIM_ASSERT(ret == SLIM_E_OK);
	return SLIM_E_OK;
}

AMSFS_OVERRIDING static TFSFile
TFSSLIMFile_Clone(TFSFile self)
{
	TFSFile clone;
	iTFSSLIMFile *iself;
	slim_char *base_dir;
	slim_char *base_prefix;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSSLIMFILE);
	
	iself = TFSSLIMFile_Lock(self);
	if (iself->fFilepath != slim_nil) {
		TFSSLIMFile_Unlock(self);
		return slim_nil;
	}
	
	base_dir = TString_Lock(iself->fBaseDir);
	base_prefix = TString_Lock(iself->fBasePrefix);
	
	clone = (TFSFile)FSSLIMFile_New(base_dir, base_prefix);
	TString_Unlock(iself->fBaseDir);
	TString_Unlock(iself->fBasePrefix);
	TFSSLIMFile_Unlock(self);
	return clone;
}

static slim_int
TFSSLIMFile_Initialize(TFSSLIMFile self, const slim_char *in_base_dir, const slim_char *in_base_prefix)
{
	iTFSSLIMFile *iself = TFSSLIMFile_Lock(self);
	
	iself->fBase.fVTable.fFinalize = TFSSLIMFile_Finalize;
	iself->fBase.fVTable.fSetFileName = TFSSLIMFile_SetFileName;
	iself->fBase.fVTable.fExist = TFSSLIMFile_Exist;
	iself->fBase.fVTable.fOpen = TFSSLIMFile_Open;
	iself->fBase.fVTable.fSize = TFSSLIMFile_Size;
	iself->fBase.fVTable.fDeleteFile = TFSSLIMFile_DeleteFile;
	iself->fBase.fVTable.fClone = TFSSLIMFile_Clone;
	
	iself->fBase.fClsID = AMSFS_FILE_ID_FSSLIMFILE;
	
	iself->fFilepath = slim_nil;

	if (in_base_dir != slim_nil) {
		iself->fBaseDir = String_NewCS((slim_char *)in_base_dir);
		if (iself->fBaseDir == slim_nil) {
			goto error_fbase_dir;
		}
	} else {
		iself->fBaseDir = String_NewCS(SLIM_T(""));
		if (iself->fBaseDir == slim_nil) {
			goto error_fbase_dir;
		}
	}
	if (in_base_prefix != slim_nil) {
		iself->fBasePrefix = String_NewCS((slim_char *)in_base_prefix);
		if (iself->fBasePrefix == slim_nil) {
			goto error_fbase_prefix;
		}
	} else {
		iself->fBasePrefix = String_NewCS(SLIM_T(""));
		if (iself->fBasePrefix == slim_nil) {
			goto error_fbase_prefix;
		}
	}
	
	TFSSLIMFile_Unlock(self);
	return SLIM_E_OK;
	
error_fbase_prefix:
	TString_Delete(iself->fBaseDir);
error_fbase_dir:
	TFSSLIMFile_Unlock(self);
	return SLIM_E_NOMEM;
}

AMSFS_OVERRIDING static void
TFSSLIMFile_Finalize(TFSFile self)
{
	iTFSSLIMFile *iself;
	
	SLIM_ASSERT(self);
	FSFILE_ASSERT_CLASS_ID(self, AMSFS_FILE_ID_FSSLIMFILE);

	iself = TFSSLIMFile_Lock(self);
	
	if (iself->fBaseDir != slim_nil) {
		TString_Delete(iself->fBaseDir);
	}
	if (iself->fBasePrefix != slim_nil) {
		TString_Delete(iself->fBasePrefix);
	}
	if (iself->fFilepath != slim_nil) {
		TString_Delete(iself->fFilepath);
	}
	
	TFSSLIMFile_Unlock(self);
	return;
}

#endif /* SLIM_CONFIG_USE_WIDGETMANAGER */

#ifdef FS_TEST
#include <unittest/amsfstest/fsslimfile_test.c>
#endif /* FS_TEST */
