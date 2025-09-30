/*
 * fsslimfile_test.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifdef FS_TEST

#include <slim/private/libamsfs/fsslimfile_p.h>
#include <slim/package/libamsfs/fsstream.h>
#include <unittest/amsfstest/amsfstest.h>

#define FSSLIMFILE_WORK_FILE_NAME "test.dat"
#define FSSLIMFILE_WORK_PREFIX "FSSLIMFile"
#define FSSLIMFILE_WORK_FILE_PATH AMSFS_WORK_DIR_PATH FSSLIMFILE_WORK_PREFIX FSSLIMFILE_WORK_FILE_NAME
/* Test Utility Functions */
void
JUTUtil_CreateWorkFile(slim_byte *in_buf, slim_int in_len)
{
	slim_int desc;
	
	desc = slimFileOpenPeer(FSSLIMFILE_WORK_FILE_PATH,
	                        SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
	slimFileWritePeer(desc,in_buf, in_len);
	slimFileClosePeer(desc);
}
void
TJUTUtil_ClearTFSSLIMFile(TFSFile self)
{
	iTFSSLIMFile *iself = TFSSLIMFile_Lock(self);
	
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
	fs_handle_free((slim_handle)self);
}

/* Stub Functions */
slim_int
JUTStub_FileOpenPeer_error(slim_char *in_path, slim_int in_mode)
{
	return -1;
}

slim_int
JUTStub_FileDeletePeer_error(slim_char *in_path)
{
	return -1;
}

/* Test Suite Functions */
void
JUTSuite_FSSLIMFile_New(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSFile self;
			iTFSSLIMFile *iself;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			JLTUNIT_ASSERT(self != slim_nil);
			iself = TFSSLIMFile_Lock(self);
			JLTUNIT_ASSERT(iself->fBase.fClsID == AMSFS_FILE_ID_FSSLIMFILE);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fBaseDir, AMSFS_WORK_DIR_PATH) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fBasePrefix, FSSLIMFILE_WORK_PREFIX) != slim_false);
			JLTUNIT_ASSERT(iself->fFilepath == slim_nil);
			
			TFSSLIMFile_Unlock(self);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the argument is slim_nil)");
		{
			TFSFile self;
			iTFSSLIMFile *iself;
			
			self = (TFSFile)FSSLIMFile_New(slim_nil, slim_nil);
			JLTUNIT_ASSERT(self != slim_nil);
			iself = TFSSLIMFile_Lock(self);
			JLTUNIT_ASSERT(iself->fBase.fClsID == AMSFS_FILE_ID_FSSLIMFILE);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fBaseDir, SLIM_T("")) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fBasePrefix, SLIM_T("")) != slim_false);
			JLTUNIT_ASSERT(iself->fFilepath == slim_nil);
			
			TFSSLIMFile_Unlock(self);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When failing in slim_handle_alloc)");
		{
			TFSFile self;
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			
			JLTUNIT_ASSERT(self == slim_nil);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSLIMFile_SetFileName(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSFile self;
			slim_int ret;
			iTFSSLIMFile *iself;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			ret = TFSSLIMFile_SetFileName(self, FSSLIMFILE_WORK_FILE_NAME);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			iself = TFSSLIMFile_Lock(self);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fFilepath, FSSLIMFILE_WORK_FILE_PATH) != slim_false);
			
			TFSSLIMFile_Unlock(self);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When neither fBaseDir nor fBasePrefix are set)");
		{
			TFSFile self;
			slim_int ret;
			iTFSSLIMFile *iself;
			
			self = (TFSFile)FSSLIMFile_New(slim_nil, slim_nil);
			SLIM_ASSERT(self);
			
			ret = TFSSLIMFile_SetFileName(self, FSSLIMFILE_WORK_FILE_NAME);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			iself = TFSSLIMFile_Lock(self);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fFilepath, FSSLIMFILE_WORK_FILE_NAME) != slim_false);
			
			TFSSLIMFile_Unlock(self);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case1(When in_filename is slim_nil)");
		{
			TFSFile self;
			slim_int ret;
			iTFSSLIMFile *iself;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			ret = TFSSLIMFile_SetFileName(self, slim_nil);
			
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			iself = TFSSLIMFile_Lock(self);
			JLTUNIT_ASSERT(iself->fFilepath == slim_nil);
			
			TFSSLIMFile_Unlock(self);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When the character length of in_filename is 0)");
		{
			TFSFile self;
			slim_int ret;
			iTFSSLIMFile *iself;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			ret = TFSSLIMFile_SetFileName(self, "");
			
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			iself = TFSSLIMFile_Lock(self);
			JLTUNIT_ASSERT(iself->fFilepath == slim_nil);
			
			TFSSLIMFile_Unlock(self);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(When fFilepath has already been set)");
		{
			TFSFile self;
			slim_int ret;
			iTFSSLIMFile *iself;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			ret = TFSSLIMFile_SetFileName(self, FSSLIMFILE_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSSLIMFile_SetFileName(self, SLIM_T("hoge.dat"));
			
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE );
			iself = TFSSLIMFile_Lock(self);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fFilepath, FSSLIMFILE_WORK_FILE_PATH) != slim_false);
			
			TFSSLIMFile_Unlock(self);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSLIMFile_Size(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the file exists)");
		{
			TFSFile self;
			slim_int desc;
			slim_int ret;
			slim_int write_size;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			desc = slimFileOpenPeer(FSSLIMFILE_WORK_FILE_PATH,
			                        SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
			write_size = slimFileWritePeer(desc,"abcdefghijklmnopqrstuvwxyz",26);
			slimFileClosePeer(desc);
			TFSSLIMFile_SetFileName(self, FSSLIMFILE_WORK_FILE_NAME);
			
			ret = TFSSLIMFile_Size(self);
			
			JLTUNIT_ASSERT(ret == write_size);
			
			slimFileDeletePeer(FSSLIMFILE_WORK_FILE_PATH);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When the file doesn't exist)");
		{
			TFSFile self;
			slim_int ret;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self, FSSLIMFILE_WORK_FILE_NAME);
			
			ret = TFSSLIMFile_Size(self);
			
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When fFilepath is not set");
		{
			TFSFile self;
			slim_int ret;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			ret = TFSSLIMFile_Size(self);
			
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSLIMFile_Open(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When opening in the reading mode)");
		{
			TFSFile self;
			TFSStream stream;
			slim_int ret;
			
			JUTUtil_CreateWorkFile("abcdefghijklmnopqrstuvwxyz" ,26);
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			ret = TFSSLIMFile_Open(self, FS_OPENMODE_READ, &stream);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			TFSStream_Close(stream);
			slimFileDeletePeer(FSSLIMFILE_WORK_FILE_PATH);
			TFSStream_Delete(stream);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When opening in the writing mode(It the correspondence files and exist))");
		{
			TFSFile self;
			TFSStream stream;
			slim_int ret;
			
			JUTUtil_CreateWorkFile("abcdefghijklmnopqrstuvwxyz" ,26);
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			ret = TFSSLIMFile_Open(self, FS_OPENMODE_WRITE, &stream);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			JLTUNIT_ASSERT(TFSSLIMFile_Size(self) == 0);
			
			TFSStream_Close(stream);
			slimFileDeletePeer(FSSLIMFILE_WORK_FILE_PATH);
			TFSStream_Delete(stream);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(When opening in the writing mode(There is no pertinent file))");
		{
			TFSFile self;
			TFSStream stream;
			slim_int ret;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			ret = TFSSLIMFile_Open(self, FS_OPENMODE_WRITE, &stream);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			JLTUNIT_ASSERT(TFSSLIMFile_Size(self) == 0);
			
			TFSStream_Close(stream);
			slimFileDeletePeer(FSSLIMFILE_WORK_FILE_PATH);
			TFSStream_Delete(stream);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When in_mode is illegal)");
		{
			TFSFile self;
			TFSStream stream;
			slim_int ret;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			ret = TFSSLIMFile_Open(self, -1, &stream);
			
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When fFilepath is not set)");
		{
			TFSFile self;
			TFSStream stream;
			slim_int ret;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			ret = TFSSLIMFile_Open(self, FS_OPENMODE_READ, &stream);
			
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case3(When failing in the opening of the existing file(in_mode = FS_OPENMODE_READ))");
		{
			TFSFile self;
			TFSStream stream;
			slim_int ret;
			
			JUTUtil_CreateWorkFile("abcdefghijklmnopqrstuvwxyz" ,26);
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FileOpenPeer_error;
			
			ret = TFSSLIMFile_Open(self, FS_OPENMODE_READ, &stream);
			
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			AMSFS_GetPeerFuncTbl()->fFileClosePeer = slimFileClosePeer;
			slimFileDeletePeer(FSSLIMFILE_WORK_FILE_PATH);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(When failing in the opening of the existing file(in_mode = FS_OPENMODE_WRITE))");
		{
			TFSFile self;
			TFSStream stream;
			slim_int ret;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FileOpenPeer_error;
			
			ret = TFSSLIMFile_Open(self, FS_OPENMODE_WRITE, &stream);
			
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = slimFileOpenPeer;
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(When there is no file(in_mode = FS_OPENMODE_READ))");
		{
			TFSFile self;
			TFSStream stream;
			slim_int ret;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			ret = TFSSLIMFile_Open(self, FS_OPENMODE_READ, &stream);
			
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(When failing in the generation of TFSSLIMStream)");
		{
			TFSFile self;
			TFSStream stream;
			slim_int ret;
			
			JUTUtil_CreateWorkFile("abcdefghijklmnopqrstuvwxyz" ,26);
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TFSSLIMFile_Open(self, FS_OPENMODE_READ, &stream);
			
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			slimFileDeletePeer(FSSLIMFILE_WORK_FILE_PATH);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSLIMFile_Exist(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the file exists)");
		{
			TFSFile self;
			slim_int ret;
			
			JUTUtil_CreateWorkFile("abcdefghijklmnopqrstuvwxyz" ,26);
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			ret = TFSSLIMFile_Exist(self);
			
			JLTUNIT_ASSERT(ret == 1);
			slimFileDeletePeer(FSSLIMFILE_WORK_FILE_PATH);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the file doesn't exist)");
		{
			TFSFile self;
			slim_int ret;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			ret = TFSSLIMFile_Exist(self);
			
			JLTUNIT_ASSERT(ret == 0);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When fFilepath is not set)");
		{
			TFSFile self;
			slim_int ret;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			ret = TFSSLIMFile_Exist(self);
			
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSLIMFile_DeleteFile(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the file exists)");
		{
			TFSFile self;
			slim_int ret;
			
			JUTUtil_CreateWorkFile("abcdefghijklmnopqrstuvwxyz" ,26);
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			ret = TFSSLIMFile_DeleteFile(self);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TFSSLIMFile_Exist(self) == 0);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When the file doesn't exist)");
		{
			TFSFile self;
			slim_int ret;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			ret = TFSSLIMFile_DeleteFile(self);
			
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When fFilepath is not set)");
		{
			TFSFile self;
			slim_int ret;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			ret = TFSSLIMFile_DeleteFile(self);
			
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(When failing in the deletion of the file)");
		{
			TFSFile self;
			slim_int ret;
			
			JUTUtil_CreateWorkFile("abcdefghijklmnopqrstuvwxyz" ,26);
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileDeletePeer_error;
			
			ret = TFSSLIMFile_DeleteFile(self);
			
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;
			slimFileDeletePeer(FSSLIMFILE_WORK_FILE_PATH);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSLIMFile_Clone(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1");
		{
			TFSFile self;
			TFSFile clone;
			iTFSSLIMFile *iclone;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			clone = (TFSFile)TFSSLIMFile_Clone(self);
			
			JLTUNIT_ASSERT(clone != slim_nil);
			iclone = TFSSLIMFile_Lock(clone);
			JLTUNIT_ASSERT(iclone->fBase.fClsID == AMSFS_FILE_ID_FSSLIMFILE);
			JLTUNIT_ASSERT(TString_EqualCS(iclone->fBaseDir, AMSFS_WORK_DIR_PATH) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iclone->fBasePrefix, FSSLIMFILE_WORK_PREFIX) != slim_false);
			JLTUNIT_ASSERT(iclone->fFilepath == slim_nil);
			
			TFSSLIMFile_Unlock(clone);
			TJUTUtil_ClearTFSSLIMFile((TFSFile)clone);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When fFilepath has already been set");
		{
			TFSFile self;
			TFSFile clone;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			clone = TFSSLIMFile_Clone(self);
			
			JLTUNIT_ASSERT(clone == slim_nil);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When failing in the generation of TFSSLIMFile");
		{
			TFSFile self;
			TFSFile clone;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			clone = TFSSLIMFile_Clone(self);
			
			JLTUNIT_ASSERT(clone == slim_nil);
			TJUTUtil_ClearTFSSLIMFile(self);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSLIMFile_Finalize(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(TFSSLIMFile_SetFileName is called and the following case)");
		{
			TFSFile self;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_SetFileName(self,FSSLIMFILE_WORK_FILE_NAME);
			
			TFSSLIMFile_Finalize(self);
			
			fs_handle_free((slim_handle)self);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Situation at the previous state of TFSSLIMFile_SetFileName call)");
		{
			TFSFile self;
			
			self = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSSLIMFILE_WORK_PREFIX);
			SLIM_ASSERT(self);
			
			TFSSLIMFile_Finalize(self);
			
			fs_handle_free((slim_handle)self);
		}
		JLTUNIT_TESTCASE_END;

	}
	JLTUNIT_TESTSUITE_END;
}

/* Test item registration of FSSLIMFile class */
void
fsslimfile_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;

	/* FSSLIMFile_New() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMFile", "FSSLIMFile_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSSLIMFile_New );
	SLIM_ASSERT(ret);
	
	/* FSSLIMFile_SetFileName() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMFile", "TFSSLIMFile_SetFileName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSSLIMFile_SetFileName );
	SLIM_ASSERT(ret);
	
	/* FSSLIMFile_Size() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMFile", "TFSSLIMFile_Size",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSSLIMFile_Size );
	SLIM_ASSERT(ret);
	
	/* FSSLIMFile_Open() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMFile", "TFSSLIMFile_Open",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSSLIMFile_Open );
	SLIM_ASSERT(ret);
	
	/* FSSLIMFile_Exist() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMFile", "TFSSLIMFile_Exist",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSSLIMFile_Exist );
	SLIM_ASSERT(ret);
	
	/* FSSLIMFile_DeleteFile() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMFile", "TFSSLIMFile_DeleteFile",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSSLIMFile_DeleteFile );
	SLIM_ASSERT(ret);
	
	/* FSSLIMFile_Clone() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMFile", "TFSSLIMFile_Clone",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSSLIMFile_Clone );
	SLIM_ASSERT(ret);
	
	/* FSSLIMFile_Finalize() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMFile", "TFSSLIMFile_Finalize",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSSLIMFile_Finalize );
	SLIM_ASSERT(ret);
	
	return;
}

#endif /* FS_TEST */
