/*
 * fsmirroredstream_test.c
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
#include <slim/private/libamsfs/fsslimstream_p.h>
#include <slim/private/libamsfs/fsmirroredfile_p.h>
#include <slim/private/libamsfs/fsmirroredstream_p.h>

#define FSMIRROREDSTREAM_PREFIX      "FSMirroredStream"
#define FSMIRROREDSTREAM_FILE_NAME   "test"
#define FSMIRROREDSTREAM_FILE_PATH_A AMSFS_WORK_DIR_PATH FSMIRROREDSTREAM_PREFIX \
									 FSMIRROREDSTREAM_FILE_NAME "a"
#define FSMIRROREDSTREAM_FILE_PATH_B AMSFS_WORK_DIR_PATH FSMIRROREDSTREAM_PREFIX \
									 FSMIRROREDSTREAM_FILE_NAME "b"

typedef struct {
	slim_int fFilePeerCallCount;
} TFSMirroredStream_TestParam;

static slim_int
JUTStub_FSMirroredStream_FileReadPeer(slim_int in_desc, slim_byte *out_buf, slim_int in_len)
{
	TFSMirroredStream_TestParam *test_param;
	
	test_param = (TFSMirroredStream_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	if (test_param->fFilePeerCallCount == 0) {
		return slimFileReadPeer(in_desc, out_buf, in_len);
	}
	return -1;
}

static slim_int
JUTStub_FSMirroredStream_FileSeekPeer(slim_int in_desc, slim_int in_offset, slim_int in_origin)
{
	return -1;
}

static slim_int
JUTStub_FSMirroredStream_FileSeekPeer_2(slim_int in_desc, slim_int in_offset, slim_int in_origin)
{
	TFSMirroredStream_TestParam *test_param;
	
	test_param = (TFSMirroredStream_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	if (test_param->fFilePeerCallCount == 0) {
		return -1;
	}
	return  slimFileSeekPeer(in_desc, in_offset, in_origin);
}
static slim_int
JUTStub_FSMirroredStream_FileWritePeer(slim_int in_desc, slim_byte *in_buf, slim_int in_len)
{
	TFSMirroredStream_TestParam *test_param;
	
	test_param = (TFSMirroredStream_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	if (test_param->fFilePeerCallCount == 0) {
		return slimFileWritePeer(in_desc, in_buf, in_len);
	}
	return -1;
}

static slim_int
JUTStub_FSMirroredStream_FileWritePeer2(slim_int in_desc, slim_byte *in_buf, slim_int in_len)
{
	TFSMirroredStream_TestParam *test_param;
	
	test_param = (TFSMirroredStream_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	
	test_param->fFilePeerCallCount--;
	if (test_param->fFilePeerCallCount == 0) {
		return slimFileWritePeer(in_desc, in_buf, in_len);
	}
	return slimFileWritePeer(in_desc, in_buf, 1);
}

static slim_int
JUTStub_TFSMirroredStream_Read_WB(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	return SLIM_E_WOULDBLOCK;
}

static slim_int
JUTStub_TFSMirroredStream_Write_Size_0(TFSStream self, slim_byte *in_buf, slim_int in_len)
{
	return 0;
}

static slim_int
JUTStub_TFSMirroredStream_Close_E(TFSStream self)
{
	return -1;
}

static slim_int
JUTUtil_FSMirroredStream_CreateFile(slim_char *in_path, slim_char *in_buf)
{
	slim_int f_desc;
	slim_int ret;
	
	f_desc = slimFileOpenPeer(in_path, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
	ret = slimFileWritePeer(f_desc, in_buf, slim_strlen(in_buf));
	SLIM_ASSERT(ret == slim_strlen(in_buf));
	slimFileClosePeer(f_desc);
	
	return ret;
}

/* Test for FSMirroredStream_New() */
static void
JUTSuite_FSMirroredStream_New(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile            file;
		TFSFile            work_file;
		iTFSMirroredFile   *ifile;
		TFSStream          stream;
		TFSStream          transfer;
		TFSStream          clone;
		iTFSMirroredStream *istream;
		iTFSSLIMStream     *itransfer;
		iTFSSLIMStream     *iclone;
		slim_int           ret;
		
		JLTUNIT_TESTCASE_START("normal case_01(read mode, main stream is transfer, clone is !slim_nil)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ifile = TFSMirroredFile_Lock(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &transfer);
			TFSFile_Open(ifile->fClone, FS_OPENMODE_READ, &clone);
			
			TFSMirroredFile_Unlock(file);
			
			stream = (TFSStream)FSMirroredStream_New(transfer, clone, FS_OPENMODE_READ);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fBase.fVTable.fFinalize == TFSMirroredStream_Finalize);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fRead == TFSMirroredStream_Read);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fSeek == TFSMirroredStream_Seek);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fWrite == TFSMirroredStream_Write);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fClose == TFSMirroredStream_Close);
			JLTUNIT_ASSERT(istream->fBase.fClsID == AMSFS_STREAM_ID_FSMIRROREDSTREAM);
			JLTUNIT_ASSERT(istream->fBase.fMode == FS_OPENMODE_READ);
			JLTUNIT_ASSERT(istream->fTransfer != slim_nil);
			JLTUNIT_ASSERT(istream->fClone != slim_nil);
			JLTUNIT_ASSERT(istream->fReadLength == 0);
			JLTUNIT_ASSERT(istream->fReadStream == istream->fTransfer);
			JLTUNIT_ASSERT(istream->fSubStream  == istream->fClone);
			
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			iclone    = TFSSLIMStream_Lock(istream->fClone);
			
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fFinalize == itransfer->fBase.fVTable.fFinalize);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fRead == itransfer->fBase.fVTable.fRead);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fSeek == itransfer->fBase.fVTable.fSeek);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fWrite == itransfer->fBase.fVTable.fWrite);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fClose == itransfer->fBase.fVTable.fClose);
			JLTUNIT_ASSERT(iclone->fBase.fClsID == itransfer->fBase.fClsID);
			JLTUNIT_ASSERT(iclone->fBase.fMode  == itransfer->fBase.fMode);
			
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSLIMStream_Unlock(istream->fClone);
			
			TFSStream_Close(istream->fTransfer);
			TFSStream_Close(istream->fClone);
			
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(read mode, main stream is transfer, clone is slim_nil)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ifile = TFSMirroredFile_Lock(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &transfer);
			
			TFSMirroredFile_Unlock(file);
			
			stream = (TFSStream)FSMirroredStream_New(transfer, slim_nil, FS_OPENMODE_READ);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fBase.fVTable.fFinalize == TFSMirroredStream_Finalize);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fRead == TFSMirroredStream_Read);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fSeek == TFSMirroredStream_Seek);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fWrite == TFSMirroredStream_Write);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fClose == TFSMirroredStream_Close);
			JLTUNIT_ASSERT(istream->fBase.fClsID == AMSFS_STREAM_ID_FSMIRROREDSTREAM);
			JLTUNIT_ASSERT(istream->fBase.fMode == FS_OPENMODE_READ);
			JLTUNIT_ASSERT(istream->fTransfer != slim_nil);
			JLTUNIT_ASSERT(istream->fClone == slim_nil);
			JLTUNIT_ASSERT(istream->fReadLength == 0);
			JLTUNIT_ASSERT(istream->fReadStream == istream->fTransfer);
			JLTUNIT_ASSERT(istream->fSubStream  == slim_nil);
			
			TFSStream_Close(istream->fTransfer);
			
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(read mode, main stream is clone)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ifile = TFSMirroredFile_Lock(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Open(ifile->fClone, FS_OPENMODE_READ, &clone);
			
			TFSMirroredFile_Unlock(file);
			
			stream = (TFSStream)FSMirroredStream_New(slim_nil, clone, FS_OPENMODE_READ);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fBase.fVTable.fFinalize == TFSMirroredStream_Finalize);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fRead == TFSMirroredStream_Read);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fSeek == TFSMirroredStream_Seek);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fWrite == TFSMirroredStream_Write);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fClose == TFSMirroredStream_Close);
			JLTUNIT_ASSERT(istream->fBase.fClsID == AMSFS_STREAM_ID_FSMIRROREDSTREAM);
			JLTUNIT_ASSERT(istream->fBase.fMode == FS_OPENMODE_READ);
			JLTUNIT_ASSERT(istream->fTransfer == slim_nil);
			JLTUNIT_ASSERT(istream->fClone != slim_nil);
			JLTUNIT_ASSERT(istream->fReadLength == 0);
			JLTUNIT_ASSERT(istream->fReadStream == istream->fClone);
			JLTUNIT_ASSERT(istream->fSubStream  == slim_nil);
			
			TFSStream_Close(istream->fClone);
			
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_04(write mode, main stream is transfer)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ifile = TFSMirroredFile_Lock(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Open(ifile->fTransfer, FS_OPENMODE_WRITE, &transfer);
			TFSFile_Open(ifile->fClone, FS_OPENMODE_WRITE, &clone);
			
			TFSMirroredFile_Unlock(file);
			
			stream = (TFSStream)FSMirroredStream_New(transfer, clone, FS_OPENMODE_WRITE);
			JLTUNIT_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fBase.fVTable.fFinalize == TFSMirroredStream_Finalize);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fRead == TFSMirroredStream_Read);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fSeek == TFSMirroredStream_Seek);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fWrite == TFSMirroredStream_Write);
			JLTUNIT_ASSERT(istream->fBase.fVTable.fClose == TFSMirroredStream_Close);
			JLTUNIT_ASSERT(istream->fBase.fClsID == AMSFS_STREAM_ID_FSMIRROREDSTREAM);
			JLTUNIT_ASSERT(istream->fBase.fMode == FS_OPENMODE_WRITE);
			JLTUNIT_ASSERT(istream->fTransfer != slim_nil);
			JLTUNIT_ASSERT(istream->fClone != slim_nil);
			JLTUNIT_ASSERT(istream->fReadLength == 0);
			JLTUNIT_ASSERT(istream->fReadStream == istream->fTransfer);
			JLTUNIT_ASSERT(istream->fSubStream  == istream->fClone);
			
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			iclone    = TFSSLIMStream_Lock(istream->fClone);
			
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fFinalize == itransfer->fBase.fVTable.fFinalize);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fRead == itransfer->fBase.fVTable.fRead);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fSeek == itransfer->fBase.fVTable.fSeek);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fWrite == itransfer->fBase.fVTable.fWrite);
			JLTUNIT_ASSERT(iclone->fBase.fVTable.fClose == itransfer->fBase.fVTable.fClose);
			JLTUNIT_ASSERT(iclone->fBase.fClsID == itransfer->fBase.fClsID);
			JLTUNIT_ASSERT(iclone->fBase.fMode  == itransfer->fBase.fMode);
			
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSLIMStream_Unlock(istream->fClone);
			
			TFSStream_Close(istream->fTransfer);
			TFSStream_Close(istream->fClone);
			
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(mode error)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ifile = TFSMirroredFile_Lock(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Open(ifile->fTransfer,FS_OPENMODE_READ, &transfer);
			TFSFile_Open(ifile->fClone, FS_OPENMODE_READ, &clone);
			
			TFSMirroredFile_Unlock(file);
			
			stream = (TFSStream)FSMirroredStream_New(transfer, clone, -1);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSStream_Close(transfer);
			TFSStream_Close(clone);
			
			TFSStream_Delete(transfer);
			TFSStream_Delete(clone);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(read mode, original and clone are slim_nil)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ifile = TFSMirroredFile_Lock(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSMirroredFile_Unlock(file);
			
			stream = (TFSStream)FSMirroredStream_New(slim_nil, slim_nil, FS_OPENMODE_READ);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(write mode, original is slim_nil)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ifile = TFSMirroredFile_Lock(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Open(ifile->fClone, FS_OPENMODE_WRITE, &clone);
			
			TFSMirroredFile_Unlock(file);
			
			stream = (TFSStream)FSMirroredStream_New(slim_nil, clone, FS_OPENMODE_WRITE);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSStream_Close(clone);
			
			TFSStream_Delete(clone);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04(write mode, clone is slim_nil)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ifile = TFSMirroredFile_Lock(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Open(ifile->fTransfer, FS_OPENMODE_WRITE, &transfer);
			
			TFSMirroredFile_Unlock(file);
			
			stream = (TFSStream)FSMirroredStream_New(transfer, slim_nil, FS_OPENMODE_WRITE);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSStream_Close(transfer);
			
			TFSStream_Delete(transfer);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_05(read mode, create fails)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ifile = TFSMirroredFile_Lock(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Open(ifile->fTransfer,FS_OPENMODE_READ, &transfer);
			TFSFile_Open(ifile->fClone, FS_OPENMODE_READ, &clone);
			
			TFSMirroredFile_Unlock(file);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			stream = (TFSStream)FSMirroredStream_New(transfer, clone, FS_OPENMODE_READ);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSStream_Close(transfer);
			TFSStream_Close(clone);
			
			TFSStream_Delete(transfer);
			TFSStream_Delete(clone);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_06(write mode, create fails)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ifile = TFSMirroredFile_Lock(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSFile_Open(ifile->fTransfer,FS_OPENMODE_WRITE, &transfer);
			TFSFile_Open(ifile->fClone, FS_OPENMODE_WRITE, &clone);
			
			TFSMirroredFile_Unlock(file);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			stream = (TFSStream)FSMirroredStream_New(transfer, clone, FS_OPENMODE_WRITE);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSStream_Close(transfer);
			TFSStream_Close(clone);
			
			TFSStream_Delete(transfer);
			TFSStream_Delete(clone);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSMirroredStream_Close() */
static void
JUTSuite_TFSMirroredStream_Close(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile            file;
		TFSFile            work_file;
		TFSStream          stream;
		iTFSMirroredStream *istream;
		iTFSSLIMStream     *itransfer;
		iTFSSLIMStream     *iclone;
		slim_int           ret;
		slim_int           (*org_close_proc)(TFSStream);
		slim_int           (*cln_close_proc)(TFSStream);
		
		JLTUNIT_TESTCASE_START("normal case_01(transfer isn't slim_nil, clone isn't slim_nil)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(transfer isn't slim_nil, clone is slim_nil)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(transfer is slim_nil, clone isn't slim_nil)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(transfer is close error)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			org_close_proc = itransfer->fBase.fVTable.fClose;
			itransfer->fBase.fVTable.fClose = JUTStub_TFSMirroredStream_Close_E;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret != SLIM_E_OK);
			
			istream = TFSMirroredStream_Lock(stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			itransfer->fBase.fVTable.fClose = org_close_proc;
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(clone is close error)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			iclone = TFSSLIMStream_Lock(istream->fClone);
			cln_close_proc = iclone->fBase.fVTable.fClose;
			iclone->fBase.fVTable.fClose = JUTStub_TFSMirroredStream_Close_E;
			TFSSLIMStream_Unlock(istream->fClone);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret != SLIM_E_OK);
			
			istream = TFSMirroredStream_Lock(stream);
			iclone = TFSSLIMStream_Lock(istream->fClone);
			iclone->fBase.fVTable.fClose = cln_close_proc;
			ret = TFSStream_Close(istream->fClone);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSSLIMStream_Unlock(istream->fClone);
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(transfer and clone are close error)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			org_close_proc = itransfer->fBase.fVTable.fClose;
			itransfer->fBase.fVTable.fClose = JUTStub_TFSMirroredStream_Close_E;
			TFSSLIMStream_Unlock(istream->fTransfer);
			iclone = TFSSLIMStream_Lock(istream->fClone);
			cln_close_proc = iclone->fBase.fVTable.fClose;
			iclone->fBase.fVTable.fClose = JUTStub_TFSMirroredStream_Close_E;
			TFSSLIMStream_Unlock(istream->fClone);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret != SLIM_E_OK);
			
			istream = TFSMirroredStream_Lock(stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			itransfer->fBase.fVTable.fClose = org_close_proc;
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSSLIMStream_Unlock(istream->fTransfer);
			iclone = TFSSLIMStream_Lock(istream->fClone);
			iclone->fBase.fVTable.fClose = cln_close_proc;
			ret = TFSStream_Close(istream->fClone);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSSLIMStream_Unlock(istream->fClone);
			TFSMirroredStream_Unlock(stream);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSMirroredStream_Read() */
static void
JUTSuite_TFSMirroredStream_Read(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile            file;
		TFSFile            work_file;
		TFSStream          stream;
		iTFSMirroredStream *istream;
		iTFSSLIMStream     *itransfer;
		iTFSSLIMStream     *iclone;
		slim_int           ret;
		slim_int           write_size;
		slim_char          *out_buf;
		slim_char          *top_addr;
		
		JLTUNIT_TESTCASE_START("normal case_01(transfer was read)");
		{
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			top_addr = out_buf;
			
			do {
				ret = TFSStream_Read(stream, out_buf, write_size);
				out_buf += ret;
			} while (ret > 0);
			out_buf = top_addr;
			
			JLTUNIT_ASSERT(slim_strncmp(out_buf, "abcdefg", write_size) == 0);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == write_size);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			fs_memory_free(out_buf);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(clone was read)");
		{
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			top_addr = out_buf;
			
			do {
				ret = TFSStream_Read(stream, out_buf, write_size);
				out_buf += ret;
			} while (ret > 0);
			out_buf = top_addr;
			
			JLTUNIT_ASSERT(slim_strncmp(out_buf, "1234567", write_size) == 0);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == write_size);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			fs_memory_free(out_buf);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(transfer was read twice)");
		{
			slim_int remain_size;
			
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			top_addr = out_buf;
			
			remain_size = write_size - 3;
			do {
				ret = TFSStream_Read(stream, out_buf, remain_size);
				out_buf += ret;
				remain_size -= ret;
			} while (remain_size > 0);
			
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == write_size - 3);
			TFSMirroredStream_Unlock(stream);
			
			remain_size = 3;
			do {
				ret = TFSStream_Read(stream, out_buf, remain_size);
				out_buf = top_addr;
				remain_size -= ret;
			} while (remain_size > 0);
			
			JLTUNIT_ASSERT(slim_strncmp(out_buf, "abcdefg", write_size) == 0);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == write_size);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			fs_memory_free(out_buf);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_04(transfer is SLIM_E_WOULDBLOCK)");
		{
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			itransfer->fBase.fVTable.fRead = JUTStub_TFSMirroredStream_Read_WB;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSMirroredStream_Unlock(stream);
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			
			ret = TFSStream_Read(stream, out_buf, write_size);
			JLTUNIT_ASSERT(ret == SLIM_E_WOULDBLOCK);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == 0);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			fs_memory_free(out_buf);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case_05(transfe is SLIM_FS_E_READ, clone was read)");
		{
			TFSMirroredStream_TestParam test_param;
			
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FSMirroredStream_FileReadPeer;
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			top_addr = out_buf;
			
			do {
				ret = TFSStream_Read(stream, out_buf, write_size);
				out_buf += ret;
			} while (ret > 0);
			out_buf = top_addr;
			
			JLTUNIT_ASSERT(slim_strncmp(out_buf, "1234567", write_size) == 0);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			amsfs_peer_functbl_default();
			
			fs_memory_free(out_buf);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_06(transfer is SLIM_FS_E_READ, clone is SLIM_E_WOULDBLOCK)");
		{
			TFSMirroredStream_TestParam test_param;
			
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			test_param.fFilePeerCallCount = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FSMirroredStream_FileReadPeer;
			
			istream = TFSMirroredStream_Lock(stream);
			iclone = TFSSLIMStream_Lock(istream->fClone);
			iclone->fBase.fVTable.fRead = JUTStub_TFSMirroredStream_Read_WB;
			TFSSLIMStream_Unlock(istream->fClone);
			TFSMirroredStream_Unlock(stream);
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			
			ret = TFSStream_Read(stream, out_buf, write_size);
			JLTUNIT_ASSERT(ret == SLIM_E_WOULDBLOCK);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == 0);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			amsfs_peer_functbl_default();
			
			fs_memory_free(out_buf);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case_07(stream changed in order to original, clone and original)");
		{
			TFSMirroredStream_TestParam test_param;
			slim_int remain_size;
			
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			top_addr = out_buf;
			
			ret = TFSStream_Read(stream, out_buf, 1);
			out_buf += ret;
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FSMirroredStream_FileReadPeer;
			
			remain_size = 6;
			do {
				test_param.fFilePeerCallCount = 2;
				TJltUnitTest_SetCaseParam(in_unittest, &test_param);
				
				ret = TFSStream_Read(stream, out_buf, remain_size);
				out_buf += ret;
				remain_size -= ret;
			} while (remain_size > 0);
			out_buf = top_addr;
			
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(slim_strncmp(out_buf, "a234567", write_size) == 0);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			amsfs_peer_functbl_default();
			
			fs_memory_free(out_buf);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(stream is SLIM_E_INVAL)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "abcdefg");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Read(stream, slim_nil, -1);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == 0);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(stream is SLIM_E_NOTSUPPORTED)");
		{
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			
			ret = TFSStream_Read(stream, out_buf, write_size);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTSUPPORTED);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == 0);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			fs_memory_free(out_buf);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(transfer is SLIM_FS_E_READ, clone is SLIM_FS_E_READ)");
		{
			TFSMirroredStream_TestParam test_param;
			
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			test_param.fFilePeerCallCount = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FSMirroredStream_FileReadPeer;
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			
			ret = TFSStream_Read(stream, out_buf, write_size);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == 0);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			amsfs_peer_functbl_default();
			
			fs_memory_free(out_buf);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04(seek error)");
		{
			TFSMirroredStream_TestParam test_param;
			
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			test_param.fFilePeerCallCount = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FSMirroredStream_FileReadPeer;
			AMSFS_GetPeerFuncTbl()->fFileSeekPeer = JUTStub_FSMirroredStream_FileSeekPeer;
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			
			ret = TFSStream_Read(stream, out_buf, write_size);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			amsfs_peer_functbl_default();
			
			fs_memory_free(out_buf);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSMirroredStream_Write() */
static void
JUTSuite_TFSMirroredStream_Write(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile            file;
		TFSFile            work_file;
		TFSStream          stream;
		iTFSMirroredStream *istream;
		iTFSSLIMStream     *itransfer;
		iTFSSLIMStream     *iclone;
		slim_int           ret;
		slim_int           write_size;
		slim_int           fdesc;
		slim_char          *org_out_buf;
		slim_char          *cln_out_buf;
		slim_char          *org_top_addr;
		slim_char          *cln_top_addr;
		
		JLTUNIT_TESTCASE_START("normal case_01(transfer was written, clone was written)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			write_size = TFSStream_Write(stream, "abcdefg", 7);
			JLTUNIT_ASSERT(write_size == 7);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			org_out_buf = fs_memory_alloc(write_size);
			slim_memset(org_out_buf, 0x00, write_size);
			org_top_addr = org_out_buf;
			
			cln_out_buf = fs_memory_alloc(write_size);
			slim_memset(cln_out_buf, 0x00, write_size);
			cln_top_addr = cln_out_buf;
			
			fdesc = slimFileOpenPeer(FSMIRROREDSTREAM_FILE_PATH_A, SLIM_STREAM_READ);
			SLIM_ASSERT(fdesc >= 0);
			do {
				slimFileReadPeer(fdesc, org_out_buf, write_size);
				org_out_buf += ret;
			} while (ret > 0);
			slimFileClosePeer(fdesc);
			org_out_buf = org_top_addr;
			
			fdesc = slimFileOpenPeer(FSMIRROREDSTREAM_FILE_PATH_B, SLIM_STREAM_READ);
			SLIM_ASSERT(fdesc >= 0);
			do {
				slimFileReadPeer(fdesc, cln_out_buf, write_size);
				cln_out_buf += ret;
			} while (ret > 0);
			slimFileClosePeer(fdesc);
			cln_out_buf = cln_top_addr;
			
			JLTUNIT_ASSERT(slim_strncmp(org_out_buf, "abcdefg", write_size) == 0);
			JLTUNIT_ASSERT(slim_strncmp(cln_out_buf, "abcdefg", write_size) == 0);
			JLTUNIT_ASSERT(slim_strncmp(org_out_buf, cln_out_buf, write_size) == 0);
			
			fs_memory_free(org_out_buf);
			fs_memory_free(cln_out_buf);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(transfer is SLIM_E_WOULDBLOCK, clone is SLIM_E_WOULDBLOCK)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			istream = TFSMirroredStream_Lock(stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			itransfer->fBase.fVTable.fWrite = JUTStub_TFSMirroredStream_Write_Size_0;
			TFSSLIMStream_Unlock(istream->fTransfer);
			iclone = TFSSLIMStream_Lock(istream->fClone);
			iclone->fBase.fVTable.fWrite = JUTStub_TFSMirroredStream_Write_Size_0;
			TFSSLIMStream_Unlock(istream->fClone);
			TFSMirroredStream_Unlock(stream);
			
			write_size = TFSStream_Write(stream, "abcdefg", 7);
			JLTUNIT_ASSERT(write_size == 0);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_03(size written in transfer is larger than clone one)");
		{
			TFSMirroredStream_TestParam test_param;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSMirroredStream_FileWritePeer2;
			
			write_size = TFSStream_Write(stream, "abcdefg", 7);
			JLTUNIT_ASSERT(write_size == 7);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			org_out_buf = fs_memory_alloc(write_size);
			slim_memset(org_out_buf, 0x00, write_size);
			org_top_addr = org_out_buf;
			
			cln_out_buf = fs_memory_alloc(write_size);
			slim_memset(cln_out_buf, 0x00, write_size);
			cln_top_addr = cln_out_buf;
			
			fdesc = slimFileOpenPeer(FSMIRROREDSTREAM_FILE_PATH_A, SLIM_STREAM_READ);
			SLIM_ASSERT(fdesc >= 0);
			do {
				slimFileReadPeer(fdesc, org_out_buf, write_size);
				org_out_buf += ret;
			} while (ret > 0);
			slimFileClosePeer(fdesc);
			org_out_buf = org_top_addr;
			
			fdesc = slimFileOpenPeer(FSMIRROREDSTREAM_FILE_PATH_B, SLIM_STREAM_READ);
			SLIM_ASSERT(fdesc >= 0);
			do {
				slimFileReadPeer(fdesc, cln_out_buf, write_size);
				cln_out_buf += ret;
			} while (ret > 0);
			slimFileClosePeer(fdesc);
			cln_out_buf = cln_top_addr;
			
			JLTUNIT_ASSERT(slim_strncmp(org_out_buf, "abcdefg", write_size) == 0);
			JLTUNIT_ASSERT(slim_strncmp(cln_out_buf, "abcdefg", write_size) == 0);
			JLTUNIT_ASSERT(slim_strncmp(org_out_buf, cln_out_buf, write_size) == 0);
			
			fs_memory_free(org_out_buf);
			fs_memory_free(cln_out_buf);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_04(size written in clone is larger than transfer one)");
		{
			TFSMirroredStream_TestParam test_param;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSMirroredStream_FileWritePeer2;
			
			write_size = TFSStream_Write(stream, "abcdefg", 7);
			JLTUNIT_ASSERT(write_size == 7);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			
			org_out_buf = fs_memory_alloc(write_size);
			slim_memset(org_out_buf, 0x00, write_size);
			org_top_addr = org_out_buf;
			
			cln_out_buf = fs_memory_alloc(write_size);
			slim_memset(cln_out_buf, 0x00, write_size);
			cln_top_addr = cln_out_buf;
			
			fdesc = slimFileOpenPeer(FSMIRROREDSTREAM_FILE_PATH_A, SLIM_STREAM_READ);
			SLIM_ASSERT(fdesc >= 0);
			do {
				slimFileReadPeer(fdesc, org_out_buf, write_size);
				org_out_buf += ret;
			} while (ret > 0);
			slimFileClosePeer(fdesc);
			org_out_buf = org_top_addr;
			
			fdesc = slimFileOpenPeer(FSMIRROREDSTREAM_FILE_PATH_B, SLIM_STREAM_READ);
			SLIM_ASSERT(fdesc >= 0);
			do {
				slimFileReadPeer(fdesc, cln_out_buf, write_size);
				cln_out_buf += ret;
			} while (ret > 0);
			slimFileClosePeer(fdesc);
			cln_out_buf = cln_top_addr;
			
			JLTUNIT_ASSERT(slim_strncmp(org_out_buf, "abcdefg", write_size) == 0);
			JLTUNIT_ASSERT(slim_strncmp(cln_out_buf, "abcdefg", write_size) == 0);
			JLTUNIT_ASSERT(slim_strncmp(org_out_buf, cln_out_buf, write_size) == 0);
			
			fs_memory_free(org_out_buf);
			fs_memory_free(cln_out_buf);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(stream is SLIM_E_INVAL)");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Write(stream, slim_nil, -1);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(stream is SLIM_E_NOTSUPPORTED)");
		{
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Write(stream, "abcdefg", 7);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTSUPPORTED);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(transfer is SLIM_FS_E_WRITE)");
		{
			TFSMirroredStream_TestParam test_param;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			test_param.fFilePeerCallCount = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSMirroredStream_FileWritePeer;
			
			ret = TFSStream_Write(stream, "abcdefg", 7);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			amsfs_peer_functbl_default();
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_04(transfer is SLIM_E_WOULDBLOCK, clone is SLIM_FS_E_WRITE)");
		{
			TFSMirroredStream_TestParam test_param;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			test_param.fFilePeerCallCount = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSMirroredStream_FileWritePeer;
			
			istream = TFSMirroredStream_Lock(stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			itransfer->fBase.fVTable.fWrite = JUTStub_TFSMirroredStream_Write_Size_0;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Write(stream, "abcdefg", 7);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			amsfs_peer_functbl_default();
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_05(transfer was written, clone is SLIM_FS_E_WRITE)");
		{
			TFSMirroredStream_TestParam test_param;
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			test_param.fFilePeerCallCount = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSMirroredStream_FileWritePeer;
			
			ret = TFSStream_Write(stream, "abcdefg", 7);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			amsfs_peer_functbl_default();
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
#ifdef FS_TEST_MANUAL
		JLTUNIT_TESTCASE_START("manual test_01");
		{
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Write(stream, "abcdefg", 7);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
#endif /* FS_TEST_MANUAL */
	}
	JLTUNIT_TESTSUITE_END;
}


/* Test for TFSMirroredStream_Seek() */
static void
JUTSuite_TFSMirroredStream_Seek(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSFile            file;
		TFSFile            work_file;
		TFSStream          stream;
		slim_int           ret;
		slim_int           write_size;
		
		JLTUNIT_TESTCASE_START("normal case_01(Read after seek)");
		{
			iTFSMirroredStream *istream;
			slim_char          *out_buf;
			slim_char          *top_addr;
		
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Seek(stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 2);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == 2);
			TFSMirroredStream_Unlock(stream);
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			top_addr = out_buf;
			
			do {
				ret = TFSStream_Read(stream, out_buf, write_size);
				out_buf += ret;
			} while (ret > 0);
			
			out_buf = top_addr;
			JLTUNIT_ASSERT(slim_strncmp(out_buf, "cdefg", write_size - 2) == 0);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == write_size);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			fs_memory_free(out_buf);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case_02(stream changed in order to original, clone and original)");
		{
			TFSMirroredStream_TestParam test_param;
			iTFSMirroredStream *istream;
			slim_char          *out_buf;
			slim_char          *top_addr;
		
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			test_param.fFilePeerCallCount = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileSeekPeer = JUTStub_FSMirroredStream_FileSeekPeer_2;
			
			ret = TFSStream_Seek(stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 2);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == 2);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Seek(stream, 1, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 3);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == 3);
			TFSMirroredStream_Unlock(stream);
			
			out_buf = fs_memory_alloc(write_size);
			slim_memset(out_buf, 0x00, write_size);
			top_addr = out_buf;
			
			do {
				ret = TFSStream_Read(stream, out_buf, write_size);
				out_buf += ret;
			} while (ret > 0);
			
			out_buf = top_addr;
			JLTUNIT_ASSERT(slim_strncmp(out_buf, "4567", write_size - 3) == 0);
			istream = TFSMirroredStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fReadLength == write_size);
			TFSMirroredStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			fs_memory_free(out_buf);
			
			amsfs_peer_functbl_default();
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_01(The mode is illegal(OPENMODE_WRITE))");
		{
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Seek(stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTSUPPORTED);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_02(It moves behind the terminal of the file)");
		{
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			ret = TFSStream_Seek(stream, 1, SLIM_SEEK_END);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_SEEK);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case_03(Seek Error When fSubStream is slim_nil)");
		{
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "12345");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);

			AMSFS_GetPeerFuncTbl()->fFileSeekPeer = JUTStub_FSMirroredStream_FileSeekPeer;
			
			ret = TFSStream_Seek(stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_SEEK);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			amsfs_peer_functbl_default();
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case_04(fSubStream file pointer seek error)");
		{
			write_size = JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_A, "abcdefg");
			JUTUtil_FSMirroredStream_CreateFile(FSMIRROREDSTREAM_FILE_PATH_B, "1234567");
			
			work_file = (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSMIRROREDSTREAM_PREFIX);
			SLIM_ASSERT(work_file);
			
			file = (TFSFile)FSMirroredFile_New(work_file);
			SLIM_ASSERT(file);
			
			ret = TFSFile_SetFileName(file, FSMIRROREDSTREAM_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			stream = slim_nil;
			TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(stream != slim_nil);
			
			AMSFS_GetPeerFuncTbl()->fFileSeekPeer = JUTStub_FSMirroredStream_FileSeekPeer;
			
			ret = TFSStream_Seek(stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_SEEK);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
			
			amsfs_peer_functbl_default();
			
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_A);
			slimFileDeletePeer(FSMIRROREDSTREAM_FILE_PATH_B);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
fsmirroredstream_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredStream", "JUTSuite_FSMirroredStream_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_FSMirroredStream_New);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredStream", "TFSMirroredStream_Close",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSMirroredStream_Close);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredStream", "JUTSuite_TFSMirroredStream_Read",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSMirroredStream_Read);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredStream", "JUTSuite_TFSMirroredStream_Write",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSMirroredStream_Write);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSMirroredStream", "JUTSuite_TFSMirroredStream_Seek",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSMirroredStream_Seek);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
