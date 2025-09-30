/*
 * fschecksummedfile_test.c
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

#include <slim/private/libamsfs/fschecksummedfile_p.h>
#include <slim/private/libamsfs/fsslimfile_p.h>
#include <slim/package/libamsfs/fschecksummedstream.h>
#include <unittest/amsfstest/amsfstest.h>

#define FSCHECKSUMMEDFILE_WORK_FILE_NAME "test.dat"
#define FSCHECKSUMMEDFILE_WORK_PREFIX "FSCHECKSUMMEDFile"
#define FSCHECKSUMMEDFILE_WORK_FILE_PATH AMSFS_WORK_DIR_PATH FSCHECKSUMMEDFILE_WORK_PREFIX FSCHECKSUMMEDFILE_WORK_FILE_NAME
#define FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8 8
/* Test Suite Functions */
void
JUTSuite_FSChecksummedFile_New(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the size of the file is larger than that of fBlockSize)");
		{
			TFSFile file;
			TFSFile work_file;
			iTFSChecksummedFile *ifile;
			iTFSSLIMFile *itran;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSChecksummedFile_New(work_file, FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			
			JLTUNIT_ASSERT(file != slim_nil);
			ifile = TFSChecksummedFile_Lock(file);
			JLTUNIT_ASSERT(ifile->fBase.fClsID == AMSFS_FILE_ID_FSCHECKSUMMEDFILE);
			JLTUNIT_ASSERT(ifile->fTransfer == work_file);
			JLTUNIT_ASSERT(ifile->fBlockSize == FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			itran = TFSSLIMFile_Lock(ifile->fTransfer);
			JLTUNIT_ASSERT(itran->fBase.fClsID == AMSFS_FILE_ID_FSSLIMFILE);
			
			TFSSLIMFile_Unlock(ifile->fTransfer);
			TFSChecksummedFile_Unlock(file);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When the TFSFile instance is slim_nil)");
		{
			TFSFile file;
			
			file = (TFSFile)FSChecksummedFile_New(slim_nil, FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			
			JLTUNIT_ASSERT(file == slim_nil);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When the size of the block is 0)");
		{
			TFSFile work_file;
			TFSFile file;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSChecksummedFile_New(work_file, 0);
			JLTUNIT_ASSERT(file == slim_nil);
			
			TFSFile_Delete(work_file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(In case of memory shortage)");
		{
			TFSFile work_file;
			TFSFile file;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			file = (TFSFile)FSChecksummedFile_New(work_file, FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			
			JLTUNIT_ASSERT(file == slim_nil);
			
			TFSFile_Delete(work_file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedFile_SetFileName(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSFile file;
			TFSFile work_file;
			slim_int ret;
			iTFSChecksummedFile *ifile;
			iTFSSLIMFile *itran;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			file = (TFSFile)FSChecksummedFile_New(work_file, FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			
			ret = TFSChecksummedFile_SetFileName(file, FSCHECKSUMMEDFILE_WORK_FILE_NAME);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			ifile = TFSChecksummedFile_Lock(file);
			itran = TFSSLIMFile_Lock(ifile->fTransfer);
			JLTUNIT_ASSERT(TString_EqualCS(itran->fFilepath, FSCHECKSUMMEDFILE_WORK_FILE_PATH) != slim_false);
			
			TFSSLIMFile_Unlock(ifile->fTransfer);
			TFSChecksummedFile_Unlock(file);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When in_filename is slim_nil)");
		{
			TFSFile file;
			TFSFile work_file;
			slim_int ret;
			iTFSChecksummedFile *ifile;
			iTFSSLIMFile *itran;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX);
			SLIM_ASSERT(work_file);
			file = (TFSFile)FSChecksummedFile_New(work_file, FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			
			ret = TFSChecksummedFile_SetFileName(file, slim_nil);
			
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			ifile = TFSChecksummedFile_Lock(file);
			itran = TFSSLIMFile_Lock(ifile->fTransfer);
			JLTUNIT_ASSERT(itran->fFilepath == slim_nil);
			
			TFSSLIMFile_Unlock(ifile->fTransfer);
			TFSChecksummedFile_Unlock(file);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedFile_Size(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the size of the file is larger than that of fBlockSize)");
		{
			TFSFile file;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX),
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			ret = TFSChecksummedFile_SetFileName(file, SLIM_T("11.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedFile_Size(file);
			
			JLTUNIT_ASSERT(ret == 11);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the size of the file is the same as fBlockSize)");
		{
			TFSFile file;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX),
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			ret = TFSChecksummedFile_SetFileName(file, SLIM_T("8.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedFile_Size(file);
			
			JLTUNIT_ASSERT(ret == 8);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(When the size of the file is smaller than that of fBlockSize)");
		{
			TFSFile file;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX),
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			ret = TFSChecksummedFile_SetFileName(file, SLIM_T("3.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedFile_Size(file);
			
			JLTUNIT_ASSERT(ret == 3);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When the file doesn't exist)");
		{
			TFSFile file;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX),
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			ret = TFSChecksummedFile_SetFileName(file, FSCHECKSUMMEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedFile_Size(file);
			
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When the size of the file is below the checksum size)");
		{
			slim_int f_desc;
			TFSFile file;
			slim_int ret;
			
			f_desc = slimFileOpenPeer(FSCHECKSUMMEDFILE_WORK_FILE_PATH, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
			ret = slimFileWritePeer(f_desc, "ab", 2);
			slimFileClosePeer(f_desc);
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX),
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			ret = TFSChecksummedFile_SetFileName(file, FSCHECKSUMMEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedFile_Size(file);
			
			JLTUNIT_ASSERT(ret == 2);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedFile_Open(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When opening in the reading mode)");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("8.dat"));
			
			stream = slim_nil;
			ret = TFSChecksummedFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When opening in the writing mode)");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDFILE_WORK_FILE_NAME);
			
			stream = slim_nil;
			ret = TFSChecksummedFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When in_mode is illegal)");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDFILE_WORK_FILE_NAME);
			
			stream = (TFSStream)-1;
			ret = TFSChecksummedFile_Open(file, -1, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When failing in the generation of TFSChecksummedStream)");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDFILE_WORK_FILE_NAME);
			
			stream = (TFSStream)-1;
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			ret = TFSChecksummedFile_Open(file, FS_OPENMODE_WRITE, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedFile_Exist(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the file exists)");
		{
			TFSFile file;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("8.dat"));
			
			ret = TFSChecksummedFile_Exist(file);
			JLTUNIT_ASSERT(ret > 0);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the file doesn't exist)");
		{
			TFSFile file;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDFILE_WORK_FILE_NAME);
			
			ret = TFSChecksummedFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedFile_DeleteFile(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the file exists)");
		{
			TFSFile file;
			slim_int ret;
			slim_int f_desc;
			
			f_desc = slimFileOpenPeer(FSCHECKSUMMEDFILE_WORK_FILE_PATH, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
			ret = slimFileWritePeer(f_desc, "abcdefg", 7);
			slimFileClosePeer(f_desc);

			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDFILE_WORK_FILE_NAME);
			
			ret = TFSChecksummedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Exist(file);
			JLTUNIT_ASSERT(ret == 0);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the file doesn't exist)");
		{
			TFSFile file;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDFILE_WORK_FILE_NAME);
			
			ret = TFSChecksummedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedFile_Clone(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1");
		{
			TFSFile file;
			TFSFile clone;
			iTFSChecksummedFile *ifile;
			iTFSChecksummedFile *iclone;
			iTFSSLIMFile *ifile_tran;
			iTFSSLIMFile *iclone_tran;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			
			clone = slim_nil;
			clone = TFSChecksummedFile_Clone(file);
			JLTUNIT_ASSERT(clone != slim_nil);
			
			ifile = TFSChecksummedFile_Lock(file);
			iclone = TFSChecksummedFile_Lock(clone);
			JLTUNIT_ASSERT(iclone->fBase.fClsID == ifile->fBase.fClsID);
			JLTUNIT_ASSERT(iclone->fBlockSize == ifile->fBlockSize);
			ifile_tran = TFSSLIMFile_Lock(ifile->fTransfer);
			iclone_tran = TFSSLIMFile_Lock(iclone->fTransfer);
			JLTUNIT_ASSERT(iclone_tran->fBase.fClsID == ifile_tran->fBase.fClsID);
			TFSSLIMFile_Unlock(iclone->fTransfer);
			TFSSLIMFile_Unlock(ifile->fTransfer);
			TFSChecksummedFile_Unlock(clone);
			TFSChecksummedFile_Unlock(file);
			
			TFSFile_Delete(clone);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When FSChecksummedFile_New terminates abnormally)");
		{
			TFSFile file;
			TFSFile clone;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			
			clone = (TFSFile)-1;
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			clone = TFSChecksummedFile_Clone(file);
			JLTUNIT_ASSERT(clone == slim_nil);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When TFSFile_Clone terminates abnormally)");
		{
			TFSFile file;
			TFSFile clone;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 
			       FSCHECKSUMMEDFILE_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			
			clone = (TFSFile)-1;
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			clone = TFSChecksummedFile_Clone(file);
			JLTUNIT_ASSERT(clone == slim_nil);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedFile_Finalize(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1");
		{
			TFSFile file;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDFILE_WORK_PREFIX), 8);
			
			TFSChecksummedFile_Finalize(file);
			fs_handle_free((slim_handle)file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test item registration of FSChecksummedFile class */
void
fschecksummedfile_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;

	/* FSChecksummedFile_New() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedFile", "FSChecksummedFile_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_FSChecksummedFile_New );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedFile_SetFileName() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedFile", "TFSChecksummedFile_SetFileName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSChecksummedFile_SetFileName );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedFile_Size() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedFile", "TFSChecksummedFile_Size",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSChecksummedFile_Size );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedFile_Open() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedFile", "TFSChecksummedFile_Open",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSChecksummedFile_Open );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedFile_Exist() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedFile", "TFSChecksummedFile_Exist",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSChecksummedFile_Exist );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedFile_DeleteFile() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedFile", "TFSChecksummedFile_DeleteFile",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSChecksummedFile_DeleteFile );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedFile_Clone() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedFile", "TFSChecksummedFile_Clone",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSChecksummedFile_Clone );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedFile_Finalize() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedFile", "TFSChecksummedFile_Finalize",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN,JUTSuite_TFSChecksummedFile_Finalize );
	SLIM_ASSERT(ret);
	
	return;
}

#endif /* FS_TEST */
