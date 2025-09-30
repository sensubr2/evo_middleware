/*
 * fsmirroredfile_test.c
 * Copyright (C) 2006 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO.,LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
 
#ifdef FS_TEST

#include <unittest/jltunittest.h>
#include <unittest/amsfstest/amsfstest.h>
#include <slim/private/libamsfs/fsslimfile_p.h>
#include <slim/private/libamsfs/fsmirroredfile_p.h>
#include <slim/private/libamsfs/fsslimstream_p.h>
#include <slim/private/libamsfs/fsmirroredstream_p.h>

#define FSMIRROREDFILE_PREFIX          "FSMirroredFile"
#define FSMIRROREDFILE_FILE_NAME       "test"
#define FSMIRROREDFILE_EXT_NAME        ".dat"
#define FSMIRROREDFILE_FILE_NAME_EXT   FSMIRROREDFILE_FILE_NAME FSMIRROREDFILE_EXT_NAME
#define FSMIRROREDFILE_FILE_PATH_A     AMSFS_WORK_DIR_PATH FSMIRROREDFILE_PREFIX \
									   FSMIRROREDFILE_FILE_NAME "a"
#define FSMIRROREDFILE_FILE_PATH_B     AMSFS_WORK_DIR_PATH FSMIRROREDFILE_PREFIX \
									   FSMIRROREDFILE_FILE_NAME "b"
#define FSMIRROREDFILE_FILE_PATH_EXT_A FSMIRROREDFILE_FILE_PATH_A FSMIRROREDFILE_EXT_NAME
#define FSMIRROREDFILE_FILE_PATH_EXT_B FSMIRROREDFILE_FILE_PATH_B FSMIRROREDFILE_EXT_NAME

typedef struct {
	slim_int fFilePeerCallCount;
} TFSMirroredFile_TestParam;

static slim_int
JUTStub_FSMirroredFile_FileOpenPeer(slim_char *in_path, slim_int in_mode)
{
	TFSMirroredFile_TestParam *test_param;
	
	test_param = (TFSMirroredFile_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	if (test_param->fFilePeerCallCount == 0) {
		return slimFileOpenPeer(in_path, in_mode);
	}
	return -1;
}

static slim_int
JUTStub_FSMirroredFile_FileDeletePeer(slim_char *in_path)
{
	TFSMirroredFile_TestParam *test_param;
	
	test_param = (TFSMirroredFile_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	if (test_param->fFilePeerCallCount == 0) {
		return slimFileDeletePeer(in_path);
	}
	return -1;
}

static slim_int
JUTUtil_FSMirroredFile_CreateFile(slim_char *in_path, slim_char *in_buf)
{
	slim_int f_desc;
	slim_int ret;
	
	f_desc = slimFileOpenPeer(in_path, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
	ret = slimFileWritePeer(f_desc, in_buf, slim_strlen(in_buf));
	slimFileClosePeer(f_desc);
	
	return ret;
}

/* Test for FSMirroredFile_New() */
static void
JUTSuite_FSMirroredFile_New(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile          file;
		TFSFile          work_file;
		iTFSSLIMFile     *transfer;
		iTFSSLIMFile     *clone;
		iTFSMirroredFile *iself;
		
		JLTUNIT_TESTCASE_START("normal case_01(create success)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			JLTUNIT_ASSERT(file != slim_nil);
			
			iself = TFSMirroredFile_Lock(file);
			
			JLTUNIT_ASSERT(iself->fBase.fVTable.fFinalize == TFSMirroredFile_Finalize);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fSetFileName == TFSMirroredFile_SetFileName);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fExist == TFSMirroredFile_Exist);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fOpen == TFSMirroredFile_Open);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fSize == TFSMirroredFile_Size);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fDeleteFile == TFSMirroredFile_DeleteFile);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fClone == TFSMirroredFile_Clone);
			JLTUNIT_ASSERT(iself->fBase.fClsID == AMSFS_FILE_ID_FSMIRROREDFILE);
			JLTUNIT_ASSERT(iself->fTransfer == work_file);
			
			transfer = TFSSLIMFile_Lock(iself->fTransfer);
			clone = TFSSLIMFile_Lock(iself->fClone);
			
			JLTUNIT_ASSERT(clone->fBase.fVTable.fFinalize == transfer->fBase.fVTable.fFinalize);
			JLTUNIT_ASSERT(clone->fBase.fVTable.fSetFileName == transfer->fBase.fVTable.fSetFileName);
			JLTUNIT_ASSERT(clone->fBase.fVTable.fExist == transfer->fBase.fVTable.fExist);
			JLTUNIT_ASSERT(clone->fBase.fVTable.fOpen == transfer->fBase.fVTable.fOpen);
			JLTUNIT_ASSERT(clone->fBase.fVTable.fSize == transfer->fBase.fVTable.fSize);
			JLTUNIT_ASSERT(clone->fBase.fVTable.fDeleteFile == transfer->fBase.fVTable.fDeleteFile);
			JLTUNIT_ASSERT(clone->fBase.fVTable.fClone == transfer->fBase.fVTable.fClone);
			JLTUNIT_ASSERT(clone->fBase.fClsID == transfer->fBase.fClsID);
			JLTUNIT_ASSERT(TString_EqualTS(clone->fBaseDir, transfer->fBaseDir) != slim_false);
			JLTUNIT_ASSERT(TString_EqualTS(clone->fBasePrefix, transfer->fBasePrefix) != slim_false);
			JLTUNIT_ASSERT(clone->fFilepath == transfer->fFilepath && clone->fFilepath == slim_nil);
			
			TFSSLIMFile_Unlock(iself->fTransfer);
			TFSSLIMFile_Unlock(iself->fClone);
			TFSMirroredFile_Unlock(file);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(create fails)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			file = (TFSFile)FSMirroredFile_New(work_file);
			JLTUNIT_ASSERT(file == slim_nil);
			
			TFSFile_Delete(work_file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(initialize fails)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			file = (TFSFile)FSMirroredFile_New(work_file);
			JLTUNIT_ASSERT(file == slim_nil);
			
			TFSFile_Delete(work_file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSMirroredFile_SetFileName() */
static void
JUTSuite_TFSMirroredFile_SetFileName(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile          file;
		TFSFile          work_file;
		iTFSSLIMFile     *transfer;
		iTFSSLIMFile     *clone;
		iTFSMirroredFile *iself;
		slim_int         ret;
		
		JLTUNIT_TESTCASE_START("normal case_01(the file name with the extension is set)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME_EXT);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSMirroredFile_Lock(file);
			transfer = TFSSLIMFile_Lock(iself->fTransfer);
			clone = TFSSLIMFile_Lock(iself->fClone);
			
			JLTUNIT_ASSERT(TString_EqualCS(transfer->fFilepath, FSMIRROREDFILE_FILE_PATH_EXT_A) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(clone->fFilepath, FSMIRROREDFILE_FILE_PATH_EXT_B) != slim_false);
			
			TFSSLIMFile_Unlock(iself->fTransfer);
			TFSSLIMFile_Unlock(iself->fClone);
			TFSMirroredFile_Unlock(file);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(the file name without the extension is set)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself    = TFSMirroredFile_Lock(file);
			transfer = TFSSLIMFile_Lock(iself->fTransfer);
			clone    = TFSSLIMFile_Lock(iself->fClone);
			
			JLTUNIT_ASSERT(TString_EqualCS(transfer->fFilepath, FSMIRROREDFILE_FILE_PATH_A) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(clone->fFilepath, FSMIRROREDFILE_FILE_PATH_B) != slim_false);
			
			TFSSLIMFile_Unlock(iself->fTransfer);
			TFSSLIMFile_Unlock(iself->fClone);
			TFSMirroredFile_Unlock(file);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(the file name is slim_nil)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(the file name length is 0)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, "");
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(the file name has already been set. )");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME_EXT);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME_EXT);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
#ifdef FS_TEST_MANUAL
		JLTUNIT_TESTCASE_START("manual test_01");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME_EXT);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
#endif /* FS_TEST_MANUAL */
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSMirroredFile_Exist() */
static void
JUTSuite_TFSMirroredFile_Exist(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile          file;
		TFSFile          work_file;
		slim_int         ret;
		
		JLTUNIT_TESTCASE_START("normal case_01(original file exists)");
		{
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(clone file exists)");
		{
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(original & clone files exists)");
		{
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(Neither original nor clone exist)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(The file name is not set)");
		{
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSMirroredFile_Open() */
static void
JUTSuite_TFSMirroredFile_Open(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile            file;
		TFSFile            work_file;
		slim_int           ret;
		iTFSMirroredStream *istream;
		
		JLTUNIT_TESTCASE_START("normal case_01(org succeeds open file, clone succeeds open file, by read mode)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			TFSStream_Close(istream->fTransfer);
			TFSStream_Close(istream->fClone);
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(org succeeds open file, file of clone is not found, by read mode)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			TFSStream_Close(istream->fTransfer);
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(org succeeds open file, clone fails open file, by read mode)");
		{
			TFSStream stream;
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FSMirroredFile_FileOpenPeer;
			
			stream = slim_nil;
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			amsfs_peer_functbl_default();
			
			istream = TFSMirroredStream_Lock(stream);
			TFSStream_Close(istream->fTransfer);
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_04(file of org is not found, clone succeeds open file, by read mode)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			TFSStream_Close(istream->fClone);
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_05(org fails open file, clone succeeds open file, by read mode)");
		{
			TFSStream stream;
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FSMirroredFile_FileOpenPeer;
			
			stream = slim_nil;
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			amsfs_peer_functbl_default();
			
			istream = TFSMirroredStream_Lock(stream);
			TFSStream_Close(istream->fClone);
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_06(org succeeds open file, clone succeeds open file, by write mode)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			TFSStream_Close(istream->fTransfer);
			TFSStream_Close(istream->fClone);
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_07(File opening when size of file is different(org > clone))");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdef");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fTransfer != slim_nil);
			JLTUNIT_ASSERT(istream->fClone == slim_nil);
			JLTUNIT_ASSERT(istream->fReadStream == istream->fTransfer);
			TFSStream_Close(istream->fTransfer);
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);

			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_08(File opening when size of file is different(org < clone))");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdef");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fTransfer == slim_nil);
			JLTUNIT_ASSERT(istream->fClone != slim_nil);
			JLTUNIT_ASSERT(istream->fReadStream == istream->fClone);
			TFSStream_Close(istream->fClone);
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);

			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(org succeeds open file, clone is memory shrtage, by read mode)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(file of org is not found,  file of clone is not found, by read mode)");
		{
			TFSStream stream;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(file of org is not found, clone is memory shrtage, by read mode)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04(file of org is not found, clone fails open file, by read mode)");
		{
			TFSStream stream;
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FSMirroredFile_FileOpenPeer;
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			amsfs_peer_functbl_default();
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_05(org and clone are mode error)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, -1, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_06(org is memory shrtage, by read mode)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_07((org fails open file, file of clone is not found, by read mode)");
		{
			TFSStream stream;
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FSMirroredFile_FileOpenPeer;
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			amsfs_peer_functbl_default();
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_08(org fails open file, clone is memory shrtage, by read mode)");
		{
			TFSStream stream;
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FSMirroredFile_FileOpenPeer;
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			amsfs_peer_functbl_default();
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_09(org fails open file, clone fails open file, by read mode)");
		{
			TFSStream stream;
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FSMirroredFile_FileOpenPeer;
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			amsfs_peer_functbl_default();
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_10(filename of instance is not set, by read mode)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_11(org succeeds open file, clone is memory shrtage, by write mode)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_12(org succeeds open file, , clone fails open file, by write mode)");
		{
			TFSStream stream;
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FSMirroredFile_FileOpenPeer;
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			amsfs_peer_functbl_default();
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_13(org is memory shrtage, by write mode)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_14(org fails open file, by write mode)");
		{
			TFSStream stream;
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FSMirroredFile_FileOpenPeer;
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			amsfs_peer_functbl_default();
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_15(filename of instance is not set, by write mode)");
		{
			TFSStream stream;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("illegal case_16(clone not set file)");
		{
			iTFSMirroredFile *iself;
			TFSStream stream;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			iself = TFSMirroredFile_Lock(file);
			ret = TFSFile_SetFileName(iself->fTransfer, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSMirroredFile_Unlock(file);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSMirroredFile_Size() */
static void
JUTSuite_TFSMirroredFile_Size(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile      file;
		TFSFile      work_file;
		slim_int     ret;
		slim_int     write_size_org;
		slim_int     write_size_clone;
		
		JLTUNIT_TESTCASE_START("normal case_01(original file size > clone file size)");
		{
			write_size_org   = JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			write_size_clone = JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abc");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == write_size_org);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(original file size == sign clone file size)");
		{
			write_size_org   = JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			write_size_clone = JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == write_size_org);
			JLTUNIT_ASSERT(ret == write_size_clone);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(original file size < sign clone file size)");
		{
			write_size_org   = JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abc");
			write_size_clone = JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Size(file);
			SLIM_ASSERT(ret == write_size_clone);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_04(only original file can get the size)");
		{
			write_size_org = JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == write_size_org);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_05(only clone file can get the size)");
		{
			write_size_clone = JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == write_size_clone);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(Neither original nor clone size can be gotten)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(The file name is not set)");
		{
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_Size(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSMirroredFile_DeleteFile() */
static void
JUTSuite_TFSMirroredFile_DeleteFile(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile      file;
		TFSFile      work_file;
		slim_int     ret;
		
		JLTUNIT_TESTCASE_START("normal case_01(org succeeds delete file, clone succeeds delete file)");
		{
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(org succeeds delete file, file of clone is not found)");
		{
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(file of org is not found, clone succeeds delete file)");
		{
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(org succeeds delete file, clone fails delete file)");
		{
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FSMirroredFile_FileDeletePeer;
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			
			amsfs_peer_functbl_default();
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(org fails delete file, file of clone is not found)");
		{
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FSMirroredFile_FileDeletePeer;
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			
			amsfs_peer_functbl_default();
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(file of org is not found, clone fails delete file)");
		{
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FSMirroredFile_FileDeletePeer;
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			
			amsfs_peer_functbl_default();
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04(file of org is not found, file of clone is not found)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_05(org fails delete file, clone succeeds delete file)");
		{
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FSMirroredFile_FileDeletePeer;
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			
			amsfs_peer_functbl_default();
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_06(org succeeds delete file, clone fails delete file)");
		{
			TFSMirroredFile_TestParam test_param;
			
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDFILE_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FSMirroredFile_FileDeletePeer;
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			
			amsfs_peer_functbl_default();
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_07(filename of instance is not set)");
		{
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredFile_CreateFile(FSMIRROREDFILE_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDFILE_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSMirroredFile_Clone() */
static void
JUTSuite_TFSMirroredFile_Clone(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile file;
		TFSFile work_file;
		TFSFile ret;
		
		JLTUNIT_TESTCASE_START("normal case_01(retval is slim_nil)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDFILE_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSMirroredFile_Clone(file);
			JLTUNIT_ASSERT(ret == slim_nil);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
fsmirroredfile_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredFile", "JUTSuite_FSMirroredFile_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_FSMirroredFile_New);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredFile", "JUTSuite_TFSMirroredFile_SetFileName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSMirroredFile_SetFileName);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredFile", "JUTSuite_TFSMirroredFile_Exist",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSMirroredFile_Exist);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredFile", "JUTSuite_TFSMirroredFile_Open",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSMirroredFile_Open);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredFile", "JUTSuite_TFSMirroredFile_Size",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSMirroredFile_Size);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredFile", "JUTSuite_TFSMirroredFile_DeleteFile",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSMirroredFile_DeleteFile);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredFile", "JUTSuite_TFSMirroredFile_Clone",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSMirroredFile_Clone);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
