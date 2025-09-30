/*
 * fstransactedfile_test.c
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
#include <slim/private/libamsfs/fsslimstream_p.h>
#include <slim/private/libamsfs/fsfile_p.h>
#include <slim/private/libamsfs/fsslimfile_p.h>
#include <slim/private/libamsfs/fstransactedfile_p.h>
#include <slim/private/libamsfs/fstransaction_p.h>
#include <unittest/amsfstest/amsfstest.h>


#define FSTRANSACTEDFILE_WORK_PREFIX "FSTransactedFile"
#define FSTRANSACTEDFILE_WORK_FILE_NAME "test.txt"
#define FSTRANSACTEDFILE_WORK_FILE_NAME_1 "test1.txt"
#define FSTRANSACTEDFILE_WORK_FILE_NAME_2 "test2.txt"
#define FSTRANSACTEDFILE_WORK_LOCK_FILE_F "LockFile.F"
#define FSTRANSACTEDFILE_WORK_LOCK_FILE_B "LockFile.B"

#define FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT AMSFS_WORK_DIR_PATH FSTRANSACTEDFILE_WORK_PREFIX FSTRANSACTEDFILE_WORK_FILE_NAME_1
#define FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT AMSFS_WORK_DIR_PATH FSTRANSACTEDFILE_WORK_PREFIX FSTRANSACTEDFILE_WORK_FILE_NAME_2
#define FSTRANSACTEDFILE_WORK_LOCK_FILE_F_TXT AMSFS_WORK_DIR_PATH FSTRANSACTEDFILE_WORK_LOCK_FILE_F
#define FSTRANSACTEDFILE_WORK_LOCK_FILE_B_TXT AMSFS_WORK_DIR_PATH FSTRANSACTEDFILE_WORK_LOCK_FILE_B

#define FSTRANSACTEDFILE_WORK_COMP "abcdefghijklmnopqrstuvwxyz"
#define FSTRANSACTEDFILE_WORK_COMP2 "1234567890"

static void
JUTUtil_FSTransactedFile_File_Create(slim_char *in_filename, slim_char *in_content, slim_int in_len)
{
	slim_int desc, ret;
	
	desc = slimFileOpenPeer(in_filename, SLIM_STREAM_WRITE|SLIM_STREAM_CREATE);
	SLIM_ASSERT(desc >= 0);
	ret = slimFileWritePeer(desc, in_content, in_len);
	SLIM_ASSERT(ret == in_len);
	slimFileClosePeer(desc);
}

static TFSTransaction
JUTUtil_FSTransactedFile_Create_Transaction(TFSFile *out_lockf, TFSFile *out_lockb)
{
	TFSTransaction tra;
	
	*out_lockf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_WORK_PREFIX);
	SLIM_ASSERT(out_lockf != slim_nil);
	*out_lockb = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_WORK_PREFIX);
	SLIM_ASSERT(out_lockb != slim_nil);
			
	tra = FSTransaction_New(*out_lockf, *out_lockb);
	SLIM_ASSERT(tra != slim_nil);
			
	return tra;
}

static void
JUTUtil_FSTransactedFile_SetFileName(TFSFile inout_file)
{
	slim_int ret;
	
	ret = TFSFile_SetFileName(inout_file, FSTRANSACTEDFILE_WORK_FILE_NAME);
	SLIM_ASSERT(ret == SLIM_E_OK);
			
	ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(inout_file));
	SLIM_ASSERT(ret == SLIM_E_OK);
}

static TFSFile
JUTUtil_FSTransactedFile_Create_TransactedFile(TFSTransaction in_tra)
{
	TFSFile file, tmpf;
	
	tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_WORK_PREFIX);
	SLIM_ASSERT(tmpf != slim_nil);
	file = tmpf;
	
	tmpf = (TFSFile)FSTransactedFile_New(file, in_tra);
	SLIM_ASSERT(tmpf != slim_nil);
	return tmpf;
}

/* Stub Functions */
static slim_int
JUTStub_FileOpenPeer_error(slim_char *in_fname, slim_int in_flag)
{
	return -1;
}

static slim_int
JUTStub_FileFileDeletePeer_error(slim_char *in_fname)
{
	return -1;
}

static slim_int
JUTCallBack_SetFileNameError(TFSFile self, const slim_char *in_filename)
{
	return -1;
}


static void
TJUTSuite_FSTransactedFile_New(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value（in_transaction!=slim_nil）))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file, tmpf;
			iTFSTransactedFile *iself;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			
			tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_WORK_PREFIX);
			SLIM_ASSERT(tmpf != slim_nil);
			
			file = tmpf;
			
			tmpf = (TFSFile)FSTransactedFile_New(file, tra);
			JLTUNIT_ASSERT(tmpf != slim_nil);
			
			iself = TFSTransactedFile_Lock(tmpf);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fFinalize    != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fSetFileName != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fExist       != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fOpen        != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fSize        != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fDeleteFile  != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fClone       != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fClsID               == AMSFS_FILE_ID_FSTRANSACTEDFILE);
			JLTUNIT_ASSERT(iself->fFileName                  == slim_nil);
			JLTUNIT_ASSERT(iself->fOldFileName               == slim_nil);
			JLTUNIT_ASSERT(iself->fNewFileName               == slim_nil);
			JLTUNIT_ASSERT(iself->fTransaction               != slim_nil);
			JLTUNIT_ASSERT(iself->fOldFile                   != slim_nil);
			JLTUNIT_ASSERT(iself->fNewFile                   != slim_nil);
			TFSTransactedFile_Unlock(tmpf);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 1);
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(tmpf);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the argument is a normal value（in_transaction==slim_nil）))");
		{
			TFSFile file, tmpf;
			iTFSTransactedFile *iself;
						
			tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_WORK_PREFIX);
			SLIM_ASSERT(tmpf != slim_nil);
			file = tmpf;
			
			tmpf = (TFSFile)FSTransactedFile_New(file, slim_nil);
			JLTUNIT_ASSERT(tmpf != slim_nil);
			
			iself = TFSTransactedFile_Lock(tmpf);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fFinalize    != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fSetFileName != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fExist       != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fOpen        != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fSize        != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fDeleteFile  != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fVTable.fClone       != slim_nil);
			JLTUNIT_ASSERT(iself->fBase.fClsID               == AMSFS_FILE_ID_FSTRANSACTEDFILE);
			JLTUNIT_ASSERT(iself->fFileName                  == slim_nil);
			JLTUNIT_ASSERT(iself->fOldFileName               == slim_nil);
			JLTUNIT_ASSERT(iself->fNewFileName               == slim_nil);
			JLTUNIT_ASSERT(iself->fTransaction               == slim_nil);
			JLTUNIT_ASSERT(iself->fOldFile                   != slim_nil);
			JLTUNIT_ASSERT(iself->fNewFile                   != slim_nil);
			TFSTransactedFile_Unlock(tmpf);
			
			TFSFile_Delete(tmpf);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case1(Instance generation failure)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file, tmpf;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			
			tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_WORK_PREFIX);
			SLIM_ASSERT(tmpf != slim_nil);
			file = tmpf;
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			tmpf = (TFSFile)FSTransactedFile_New(file, tra);
			JLTUNIT_ASSERT(tmpf == slim_nil);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case2(Clone failure)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file, tmpf;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			
			tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_WORK_PREFIX);
			SLIM_ASSERT(tmpf != slim_nil);
			file = tmpf;
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			tmpf = (TFSFile)FSTransactedFile_New(file, tra);
			JLTUNIT_ASSERT(tmpf == slim_nil);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case3(The argument is illegal(in_file=slim_nil))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, tmpf;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			
			tmpf = (TFSFile)FSTransactedFile_New(slim_nil, tra);
			JLTUNIT_ASSERT(tmpf == slim_nil);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(Transaction beginning)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file, tmpf;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			
			tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_WORK_PREFIX);
			SLIM_ASSERT(tmpf != slim_nil);
			file = tmpf;
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			tmpf = (TFSFile)FSTransactedFile_New(file, tra);
			JLTUNIT_ASSERT(tmpf == slim_nil);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 0);
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(Transaction stat (FS_TRANSACTION_END))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file, tmpf;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			
			tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_WORK_PREFIX);
			SLIM_ASSERT(tmpf != slim_nil);
			file = tmpf;
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_END;
			TFSTransaction_Unlocate(tra);
			
			tmpf = (TFSFile)FSTransactedFile_New(file, tra);
			JLTUNIT_ASSERT(tmpf == slim_nil);
			
			itra = TFSTransaction_Lock(tra);
			
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 0);
			
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(manual test)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file, tmpf;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			
			tmpf = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSTRANSACTEDFILE_WORK_PREFIX);
			SLIM_ASSERT(tmpf != slim_nil);
			
			file = tmpf;
			
			tmpf = (TFSFile)FSTransactedFile_New(file, tra);
			
			TFSFile_Delete(tmpf);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedFile_Finalize(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Memory leak check)");
		{
			TFSFile file;
			slim_int ret;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSTransactedFile_Finalize(file);
			
			fs_handle_free((slim_handle)(file));
			
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Memory leak check(Not SetFileName))");
		{
			TFSFile file;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			
			TFSTransactedFile_Finalize(file);
			
			fs_handle_free((slim_handle)(file));
			
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedFile_SetFileName(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Normal examination(Transaction Participation))");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			iTFSTransactedFile *iself;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fFileName, FSTRANSACTEDFILE_WORK_FILE_NAME) != slim_false);
			JLTUNIT_ASSERT(iself->fOldFileName               == slim_nil);
			JLTUNIT_ASSERT(iself->fNewFileName               == slim_nil);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case2(Normal examination(Transaction Not Participation))");
		{
			TFSFile file;
			slim_int ret;
			iTFSTransactedFile *iself;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fFileName, FSTRANSACTEDFILE_WORK_FILE_NAME) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fOldFileName, FSTRANSACTEDFILE_WORK_FILE_NAME_2) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fNewFileName, FSTRANSACTEDFILE_WORK_FILE_NAME_1) != slim_false);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(The argument is illegal(in_filename=slim_nil))");
		{
			TFSFile file;
			slim_int ret;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			
			ret = TFSFile_SetFileName(file, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(The argument is illegal(in_filename length 0))");
		{
			TFSFile file;
			slim_int ret;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			
			ret = TFSFile_SetFileName(file, SLIM_T(""));
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(Two TFSFile_SetFileName)");
		{
			TFSFile file;
			slim_int ret;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);

			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(manual test)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedFile_FileExist(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value(File exist))");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			TString file_name;
			slim_int ret;
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			file_name = String_NewCS(FSTRANSACTEDFILE_WORK_FILE_NAME_1);
			
			ret = TFSTransactedFile_FileExist((TFSTransactedFile)(file), file_name);
			JLTUNIT_ASSERT(ret == 1);
			
			TString_Delete(file_name);
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value(File Not Hound))");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			TString file_name;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			file_name = String_NewCS(FSTRANSACTEDFILE_WORK_FILE_NAME_1);
			
			ret = TFSTransactedFile_FileExist((TFSTransactedFile)(file), file_name);
			JLTUNIT_ASSERT(ret == 0);
			
			TString_Delete(file_name);
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(Instance generation failure)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			TString file_name;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			file_name = String_NewCS(FSTRANSACTEDFILE_WORK_FILE_NAME_1);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TFSTransactedFile_FileExist((TFSTransactedFile)(file), file_name);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			TString_Delete(file_name);
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(TFSFile_SetFileName Error)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			TString file_name;
			slim_char *f;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			f = SLIM_T("");
			file_name = String_NewCS(f);
			
			ret = TFSTransactedFile_FileExist((TFSTransactedFile)(file), file_name);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TString_Delete(file_name);
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedFile_DetermineFileName(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(File1 not exist File2 exist)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransactedFile *iself;
			slim_int ret;
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fOldFileName, FSTRANSACTEDFILE_WORK_FILE_NAME_2) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fNewFileName, FSTRANSACTEDFILE_WORK_FILE_NAME_1) != slim_false);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(File1 not exist File2 not exist)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransactedFile *iself;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fOldFileName, FSTRANSACTEDFILE_WORK_FILE_NAME_2) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fNewFileName, FSTRANSACTEDFILE_WORK_FILE_NAME_1) != slim_false);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(File1 exist File2 not exist)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransactedFile *iself;
			slim_int ret;
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fOldFileName, FSTRANSACTEDFILE_WORK_FILE_NAME_1) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fNewFileName, FSTRANSACTEDFILE_WORK_FILE_NAME_2) != slim_false);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(fTransaction = slim_nil)");
		{
			TFSFile file;
			iTFSTransactedFile *iself;
			slim_int ret;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			
			iself = TFSTransactedFile_Lock(file);
			iself->fFileName = String_NewCS(FSTRANSACTEDFILE_WORK_FILE_NAME);
			TFSTransactedFile_Unlock(file);
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fOldFileName, FSTRANSACTEDFILE_WORK_FILE_NAME_2) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(iself->fNewFileName, FSTRANSACTEDFILE_WORK_FILE_NAME_1) != slim_false);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(File1 exist File2 exist)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			slim_int ret;

			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_FS_E_EXIST);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(Memory shortage（File name 1 generation failure）)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;


		JLTUNIT_TESTCASE_START("illegal case3(Memory shortage（File name 2 generation failure）)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case4(File name generation failure)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransactedFile *iself;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			iself = TFSTransactedFile_Lock(file);
			iself->fFileName = String_NewCS(SLIM_T(""));
			TFSTransactedFile_Unlock(file);
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(TFSTransactedFile_DetermineFileName call twice)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(Not TFSFIle_SetFileName)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case7(TFSFileSetFileName Error(New file name))");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransactedFile *iself;
			iTFSFile *ifile;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedFile_Lock((TFSTransactedFile)(file));
			ifile = TFSFile_Lock(iself->fNewFile);
			ifile->fVTable.fSetFileName = JUTCallBack_SetFileNameError;
			TFSFile_Unlock(iself->fNewFile);
			TFSTransactedFile_Unlock((TFSTransactedFile)(file));
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == -1);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case8(TFSFileSetFileName Error(Old file name))");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransactedFile *iself;
			iTFSFile *ifile;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedFile_Lock((TFSTransactedFile)(file));
			ifile = TFSFile_Lock(iself->fOldFile);
			ifile->fVTable.fSetFileName = JUTCallBack_SetFileNameError;
			TFSFile_Unlock(iself->fOldFile);
			TFSTransactedFile_Unlock((TFSTransactedFile)(file));
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == -1);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

TJUTSuite_TFSTransactedFile_Exist(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(fTransaction=slim_nil)");
		{
			TFSFile file;
			slim_int ret;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			
			ret = TFSTransactedFile_Exist(file);
			JLTUNIT_ASSERT(ret == 1);
			
			TFSFile_Delete(file);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(TFSTransaction_ReadBegin After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_READBEGAN;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			
			ret = TFSTransactedFile_Exist(file);
			JLTUNIT_ASSERT(ret == 1);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(TFSTransaction_Begin After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 10);
			
			ret = TFSTransactedFile_Exist(file);
			JLTUNIT_ASSERT(ret == 1);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(TFSTransaction_ReadBegin and TFSTransaction_Begin Unexecution)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_INITIAL;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 10);
			
			ret = TFSTransactedFile_Exist(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(TFSTransaction_Commit After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_END;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 10);
			
			ret = TFSTransactedFile_Exist(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(TFSTransaction_ReadBegin After it executes it. TFSTransactedFile_Exist Error)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_READBEGAN;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			
			ret = TFSTransactedFile_Exist(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(TFSTransaction_Begin After it executes it. TFSTransactedFile_Exist Error)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 10);
			
			ret = TFSTransactedFile_Exist(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
TJUTSuite_TFSTransactedFile_Open(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(fTransaction=slim_nil)");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret, remain_size, file_size;
			slim_char *buf, *w_buf;
			
			stream = slim_nil;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP2, 10);
			
			ret = TFSTransactedFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			buf = fs_memory_alloc(10 + 1);
			SLIM_ASSERT(buf != slim_nil);
			slim_memset(buf, 0x00, 10 + 1);
			w_buf = buf;
			remain_size = 10;
			file_size = 0;
			while (remain_size > 0) {
				ret =TFSStream_Read(stream, w_buf, remain_size);
				w_buf += ret;
				remain_size -= ret;
				file_size += ret;
			}
			SLIM_ASSERT(file_size == 10);
			JLTUNIT_ASSERT(slim_strcmp(buf, FSTRANSACTEDFILE_WORK_COMP2) == 0);
			
			fs_memory_free(buf);
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(TFSTransaction_ReadBegin After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSStream stream;
			slim_int ret, remain_size, file_size;
			slim_char *buf, *w_buf;
			
			stream = slim_nil;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_READBEGAN;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP2, 10);
			
			ret = TFSTransactedFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			buf = fs_memory_alloc(10 + 1);
			SLIM_ASSERT(buf != slim_nil);
			slim_memset(buf, 0x00, 10 + 1);
			w_buf = buf;
			remain_size = 10;
			file_size = 0;
			while (remain_size > 0) {
				ret =TFSStream_Read(stream, w_buf, remain_size);
				w_buf += ret;
				remain_size -= ret;
				file_size += ret;
			}
			SLIM_ASSERT(file_size == 10);
			JLTUNIT_ASSERT(slim_strcmp(buf, FSTRANSACTEDFILE_WORK_COMP2) == 0);
			
			fs_memory_free(buf);
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(TFSTransaction_Begin After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSStream stream;
			slim_int ret, remain_size, file_size;
			slim_char *buf, *w_buf;
			
			stream = slim_nil;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP2, 10);
			
			ret = TFSTransactedFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			buf = fs_memory_alloc(26 + 1);
			SLIM_ASSERT(buf != slim_nil);
			slim_memset(buf, 0x00, 26 + 1);
			w_buf = buf;
			remain_size = 26;
			file_size = 0;
			while (remain_size > 0) {
				ret =TFSStream_Read(stream, w_buf, remain_size);
				w_buf += ret;
				remain_size -= ret;
				file_size += ret;
			}
			SLIM_ASSERT(file_size == 26);
			JLTUNIT_ASSERT(slim_strcmp(buf, FSTRANSACTEDFILE_WORK_COMP) == 0);
			
			fs_memory_free(buf);
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(TFSTransaction_ReadBegin and TFSTransaction_Begin Unexecution)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			TFSStream stream;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP2, 10);
			
			ret = TFSTransactedFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case2(TFSTransaction_Commit After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSStream stream;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_END;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP2, 10);
			
			ret = TFSTransactedFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case3(TFSTransaction_ReadBegin After it executes it. TFSTransactedFile_Open Error)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSStream stream;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_READBEGAN;
			TFSTransaction_Unlocate(tra);
			
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FileOpenPeer_error;
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP2, 10);
			
			ret = TFSTransactedFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			JLTUNIT_ASSERT(stream == slim_nil);
						
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = slimFileOpenPeer;
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(TFSTransaction_Begin After it executes it. TFSTransactedFile_Open Error)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			TFSStream stream;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = JUTStub_FileOpenPeer_error;
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP2, 10);
			
			ret = TFSTransactedFile_Open(file, FS_OPENMODE_READ, &stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_OPEN);
			JLTUNIT_ASSERT(stream == slim_nil);
						
			AMSFS_GetPeerFuncTbl()->fFileOpenPeer = slimFileOpenPeer;
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedFile_Size(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(fTransaction=slim_nil)");
		{
			TFSFile file;
			slim_int ret;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_Size(file);
			JLTUNIT_ASSERT(ret == 15);
			
			TFSFile_Delete(file);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case2(TFSTransaction_ReadBegin After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_READBEGAN;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_Size(file);
			JLTUNIT_ASSERT(ret == 15);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case3(TFSTransaction_Begin After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);

			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_Size(file);
			JLTUNIT_ASSERT(ret == 5);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case1(TFSTransaction_ReadBegin and TFSTransaction_Begin Unexecution)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_INITIAL;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_Size(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(TFSTransaction_Commit After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_END;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_Size(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case3(TFSTransaction_ReadBegin After it executes it. TFSTransactedFile_Size Error)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_READBEGAN;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_Size(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case4(TFSTransaction_Begin After it executes it. TFSTransactedFile_Size Error)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);

			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_Size(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedFile_DeleteFile(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(fTransaction=slim_nil)");
		{
			TFSFile file;
			slim_int ret;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT) == 5);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT) < 0);
			
			TFSFile_Delete(file);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case2(TFSTransaction_ReadBegin After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_READBEGAN;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT) == 5);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT) < 0);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case3(TFSTransaction_Begin After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);

			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT) < 0);
			JLTUNIT_ASSERT(FS_slimFileExtGetSizePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT) == 15);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case1(TFSTransaction_ReadBegin and TFSTransaction_Begin Unexecution)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_INITIAL;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(TFSTransaction_Commit After it executes it)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_END;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case3(TFSTransaction_ReadBegin After it executes it. TFSTransactedFile_DeleteFile Error)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_READBEGAN;
			TFSTransaction_Unlocate(tra);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case4(TFSTransaction_Begin After it executes it. TFSTransactedFile_DeleteFile Error)");
		{
			TFSFile lock_f, lock_b, file;
			TFSTransaction tra;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);

			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 5);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 15);
			
			ret = TFSTransactedFile_DeleteFile(file);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedFile_Clone(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(fTransaction!=slim_nil)");
		{
			TFSFile lock_f, lock_b, file, clone;
			TFSTransaction tra;
			iTFSTransactedFile *iclone;
			iTFSTransaction *itra;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			clone = TFSTransactedFile_Clone(file);
			JLTUNIT_ASSERT(clone != slim_nil);
			
			iclone = TFSTransactedFile_Lock(clone);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fFinalize    != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fSetFileName != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fExist       != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fOpen        != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fSize        != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fDeleteFile  != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fClone       != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fClsID               == AMSFS_FILE_ID_FSTRANSACTEDFILE);
			JLTUNIT_ASSERT(iclone->fFileName                  == slim_nil);
			JLTUNIT_ASSERT(iclone->fOldFileName               == slim_nil);
			JLTUNIT_ASSERT(iclone->fNewFileName               == slim_nil);
			JLTUNIT_ASSERT(iclone->fTransaction               != slim_nil);
			JLTUNIT_ASSERT(iclone->fOldFile                   != slim_nil);
			JLTUNIT_ASSERT(iclone->fNewFile                   != slim_nil);
			TFSTransactedFile_Unlock(clone);
			
			itra = TFSTransaction_Lock(tra);
			JLTUNIT_ASSERT(TSpecList_Length(&itra->fMemberList) == 2);
			TFSTransaction_Unlock(tra);
			
			TFSFile_Delete(file);
			TFSFile_Delete(clone);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case2(fTransaction=slim_nil)");
		{
			TFSFile file, clone;
			iTFSTransactedFile *iclone;
			
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(slim_nil);
			
			clone = TFSTransactedFile_Clone(file);
			JLTUNIT_ASSERT(clone != slim_nil);
			
			iclone = TFSTransactedFile_Lock(clone);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fFinalize    != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fSetFileName != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fExist       != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fOpen        != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fSize        != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fDeleteFile  != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fClone       != slim_nil);
			JLTUNIT_ASSERT(iclone->fBase.fClsID               == AMSFS_FILE_ID_FSTRANSACTEDFILE);
			JLTUNIT_ASSERT(iclone->fFileName                  == slim_nil);
			JLTUNIT_ASSERT(iclone->fOldFileName               == slim_nil);
			JLTUNIT_ASSERT(iclone->fNewFileName               == slim_nil);
			JLTUNIT_ASSERT(iclone->fTransaction               == slim_nil);
			JLTUNIT_ASSERT(iclone->fOldFile                   != slim_nil);
			JLTUNIT_ASSERT(iclone->fNewFile                   != slim_nil);
			TFSTransactedFile_Unlock(clone);
			
			TFSFile_Delete(file);
			TFSFile_Delete(clone);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(fOldFile is SetFileName)");
		{
			TFSFile lock_f, lock_b, file, clone;
			TFSTransaction tra;
			iTFSTransactedFile *iself;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			iself = TFSTransactedFile_Lock(file);
			ret = TFSFile_SetFileName(iself->fOldFile, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSTransactedFile_Unlock(file);

			clone = TFSTransactedFile_Clone(file);
			JLTUNIT_ASSERT(clone == slim_nil);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case2(Memory shortage(Clone Error))");
		{
			TFSFile lock_f, lock_b, file, clone;
			TFSTransaction tra;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			clone = TFSTransactedFile_Clone(file);
			JLTUNIT_ASSERT(clone == slim_nil);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(Memory shortage(TFStransactedFile Error))");
		{
			TFSFile lock_f, lock_b, file, clone;
			TFSTransaction tra;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			clone = TFSTransactedFile_Clone(file);
			JLTUNIT_ASSERT(clone == slim_nil);
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case4(Set TFSFile_SetFileName)");
		{
			TFSFile lock_f, lock_b, file, clone;
			TFSTransaction tra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			clone = TFSTransactedFile_Clone(file);
			JLTUNIT_ASSERT(clone == slim_nil);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedFile_DeleteOldFile(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			iTFSTransactedFile *iself;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_SetFileName(file);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			
			itra = TFSTransaction_Lock(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlock(tra);
			
			ret = TFSTransactedFile_DeleteOldFile((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(TFSFile_Exist(iself->fOldFile) == 0);
			JLTUNIT_ASSERT(TFSFile_Exist(iself->fNewFile) > 0);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Delete File NotFound)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			ret = TFSTransactedFile_DeleteOldFile((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(Not TFSFile_SetFileName)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			ret = TFSTransactedFile_DeleteOldFile((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(File Delete Error)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileFileDeletePeer_error;
			ret = TFSTransactedFile_DeleteOldFile((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedFile_DeleteNewFile(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			iTFSTransactedFile *iself;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_SetFileName(file);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			ret = TFSTransactedFile_DeleteNewFile((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(TFSFile_Exist(iself->fOldFile) > 0);
			JLTUNIT_ASSERT(TFSFile_Exist(iself->fNewFile) == 0);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(Delete File NotFound)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			ret = TFSTransactedFile_DeleteNewFile((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_E_NOTFOUND);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(Not TFSFile_SetFileName)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			ret = TFSTransactedFile_DeleteNewFile((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(File Delete Error)");
		{
			TFSTransaction tra;
			TFSFile lock_f, lock_b, file;
			iTFSTransaction *itra;
			slim_int ret;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			JUTUtil_FSTransactedFile_SetFileName(file);
			JUTUtil_FSTransactedFile_File_Create(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT, FSTRANSACTEDFILE_WORK_COMP, 26);
			
			itra = TFSTransaction_Locate(tra);
			itra->fTranState = FS_TRANSACTION_BEGAN;
			TFSTransaction_Unlocate(tra);
			
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = JUTStub_FileFileDeletePeer_error;
			ret = TFSTransactedFile_DeleteNewFile((TFSTransactedFile)(file));
			JLTUNIT_ASSERT(ret == SLIM_FS_E_DELETE);
			AMSFS_GetPeerFuncTbl()->fFileDeletePeer = slimFileDeletePeer;
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_1_TXT);
			slimFileDeletePeer(FSTRANSACTEDFILE_WORK_FILE_NAME_2_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedFile_NewFileName(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSTransaction tra;
			TFSFile file, lock_f, lock_b;
			iTFSTransactedFile *iself;
			TString filename;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			JUTUtil_FSTransactedFile_SetFileName(file);
			
			filename = TFSTransactedFile_NewFileName((TFSTransactedFile)(file));
			
			JLTUNIT_ASSERT(TString_EqualCS(filename, FSTRANSACTEDFILE_WORK_FILE_NAME_1) != slim_false);
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(TString_EqualTS(iself->fNewFileName, filename) != slim_false);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(fNewFileName=slim_nil)");
		{
			TFSTransaction tra;
			TFSFile file, lock_f, lock_b;
			iTFSTransactedFile *iself;
			TString filename;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			filename = TFSTransactedFile_NewFileName((TFSTransactedFile)(file));
			
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(filename == slim_nil);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSTransactedFile_OldFileName(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			TFSTransaction tra;
			TFSFile file, lock_f, lock_b;
			iTFSTransactedFile *iself;
			slim_int ret;
			TString filename;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			ret = TFSFile_SetFileName(file, FSTRANSACTEDFILE_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSTransactedFile_DetermineFileName((TFSTransactedFile)(file));
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			filename = TFSTransactedFile_OldFileName((TFSTransactedFile)(file));
			
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(TString_EqualTS(iself->fOldFileName, filename) != slim_false);
			JLTUNIT_ASSERT(TString_EqualCS(filename, FSTRANSACTEDFILE_WORK_FILE_NAME_2) != slim_false);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(fOldFileName=slim_nil)");
		{
			TFSTransaction tra;
			TFSFile file, lock_f, lock_b;
			iTFSTransactedFile *iself;
			TString filename;
			
			tra = JUTUtil_FSTransactedFile_Create_Transaction(&lock_f, &lock_b);
			file = JUTUtil_FSTransactedFile_Create_TransactedFile(tra);
			
			filename = TFSTransactedFile_OldFileName((TFSTransactedFile)(file));
			
			iself = TFSTransactedFile_Lock(file);
			JLTUNIT_ASSERT(filename == slim_nil);
			TFSTransactedFile_Unlock(file);
			
			TFSFile_Delete(file);
			TFSTransaction_Delete(tra);
			TFSFile_Delete(lock_f);
			TFSFile_Delete(lock_b);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
fstransactedfile_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "FSTransactedFile_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSTransactedFile_New);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_Finalize",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_Finalize);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_SetFileName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_SetFileName);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_FileExist",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_FileExist);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_DetermineFileName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_DetermineFileName);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_Exist",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_Exist);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_Open",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_Open);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_Size",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_Size);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_DeleteFile",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_DeleteFile);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_Clone",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_Clone);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_DeleteOldFile",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_DeleteOldFile);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_DeleteNewFile",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_DeleteNewFile);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_NewFileName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_NewFileName);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSTransactedFile", "TFSTransactedFile_OldFileName",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSTransactedFile_OldFileName);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
