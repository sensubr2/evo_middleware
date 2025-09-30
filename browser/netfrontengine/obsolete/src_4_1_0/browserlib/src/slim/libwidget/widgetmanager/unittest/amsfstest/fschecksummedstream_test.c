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
#include <slim/private/libamsfs/fsslimstream_p.h>
#include <slim/package/libamsfs/fsfile.h>
#include <slim/package/libamsfs/fsslimfile.h>
#include <slim/package/libamsfs/fsstream.h>
#include <unittest/amsfstest/amsfstest.h>

#define FSCHECKSUMMEDSTREAM_WORK_FILE_NAME "test.dat"
#define FSCHECKSUMMEDSTREAM_WORK_PREFIX "FSChecksummedStream"
#define FSCHECKSUMMEDSTREAM_WORK_FILE_PATH AMSFS_WORK_DIR_PATH FSCHECKSUMMEDSTREAM_WORK_PREFIX FSCHECKSUMMEDSTREAM_WORK_FILE_NAME
#define FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 8
#define FSCHECKSUMMEDSTREAM_WORK_DATA_136 \
		"0123456789abcdef" \
		"0123456789abcdef" \
		"0123456789abcdef" \
		"0123456789abcdef" \
		"0123456789abcdef" \
		"0123456789abcdef" \
		"0123456789abcdef" \
		"0123456789abcdef" \
		"01234567"
		
typedef struct {
	slim_int fPeerCanExecNum;
	slim_int fPeerExecCnt;
} TFSChecksummedStream_TestParam;

/* Stub Functions */
slim_int
JUTStub_FSChecksummedStream_FileWritePeer_error(slim_int in_desc, slim_byte *in_buf, slim_int in_len)
{
	TFSChecksummedStream_TestParam *test_param;
	slim_int ret;
	
	test_param = (TFSChecksummedStream_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	if (test_param->fPeerExecCnt >= test_param->fPeerCanExecNum) {
		return -1;
	}
	ret = slimFileWritePeer(in_desc, in_buf, in_len);
	SLIM_ASSERT(ret >= 0);
	test_param->fPeerExecCnt++;
	return ret;
}
slim_int
JUTStub_FSChecksummedStream_FileWritePeer_1byte(slim_int in_desc, slim_byte *in_buf, slim_int in_len)
{
	TFSChecksummedStream_TestParam *test_param;
	slim_int ret;
	
	test_param = (TFSChecksummedStream_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	if (test_param->fPeerExecCnt >= test_param->fPeerCanExecNum) {
		ret = slimFileWritePeer(in_desc, in_buf, 1);
		SLIM_ASSERT(ret >= 0);
		return ret;
	}
	ret = slimFileWritePeer(in_desc, in_buf, in_len);
	SLIM_ASSERT(ret >= 0);
	test_param->fPeerExecCnt++;
	return ret;
}
slim_int
JUTStub_FSChecksummedStream_FileReadPeer_error(slim_int in_desc, slim_byte *out_buf, slim_int in_len)
{
	return -1;
}
slim_int
JUTStub_FSChecksummedStream_FileSeekPeer_error(slim_int in_desc, slim_int in_offset, slim_int in_origin)
{
	TFSChecksummedStream_TestParam *test_param;
	slim_int ret;
	
	test_param = (TFSChecksummedStream_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	if (test_param->fPeerExecCnt >= test_param->fPeerCanExecNum) {
		return -1;
	}
	ret = slimFileSeekPeer(in_desc, in_offset, in_origin);
	SLIM_ASSERT(ret >= 0);
	test_param->fPeerExecCnt++;
	return ret;
}

/* Test Suite Functions */
void
JUTSuite_FSChecksummedStream_New(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value(OPENMODE = READ))");
		{
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream transfer;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("8.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedFile_Unlock(file);
			
			stream = (TFSStream)FSChecksummedStream_New(transfer, FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			JLTUNIT_ASSERT(stream != slim_nil);
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fBase.fClsID == AMSFS_STREAM_ID_FSCHECKSUMMEDSTREAM);
			JLTUNIT_ASSERT(istream->fTransfer == transfer);
			JLTUNIT_ASSERT(istream->fBlockSize == FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			JLTUNIT_ASSERT(istream->fChecksumBuf != slim_nil);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fReadBlockNum == -1);
			JLTUNIT_ASSERT(istream->fChecksumDataLen == 0);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fFileSize == -1);
			
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the argument is a normal value(OPENMODE = WRITE))");
		{
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream transfer;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_WRITE, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedFile_Unlock(file);
			
			stream = (TFSStream)FSChecksummedStream_New(transfer, FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			JLTUNIT_ASSERT(stream != slim_nil);
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fBase.fClsID == AMSFS_STREAM_ID_FSCHECKSUMMEDSTREAM);
			JLTUNIT_ASSERT(istream->fTransfer == transfer);
			JLTUNIT_ASSERT(istream->fBlockSize == FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			JLTUNIT_ASSERT(istream->fChecksumBuf != slim_nil);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fReadBlockNum == -1);
			JLTUNIT_ASSERT(istream->fChecksumDataLen == 0);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fFileSize == -1);
			
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Close(stream);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When the TFSStream instance is slim_nil)");
		{
			TFSStream stream;
			
			stream = (TFSStream)FSChecksummedStream_New(slim_nil, FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			JLTUNIT_ASSERT(stream == slim_nil);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When the size of the block is 0)");
		{
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream transfer;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_WRITE, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedFile_Unlock(file);
			
			stream = (TFSStream)FSChecksummedStream_New(transfer, 0);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			TFSStream_Close(transfer);
			TFSStream_Delete(transfer);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(At the instance generation failure)");
		{
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream transfer;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_WRITE, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedFile_Unlock(file);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			stream = (TFSStream)FSChecksummedStream_New(transfer, FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			TFSStream_Close(transfer);
			TFSStream_Delete(transfer);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(At the checksum buffer securing failure)");
		{
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream transfer;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_WRITE, &transfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedFile_Unlock(file);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(1);
			stream = (TFSStream)FSChecksummedStream_New(transfer, FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			JLTUNIT_ASSERT(stream == slim_nil);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
			TFSStream_Close(transfer);
			TFSStream_Delete(transfer);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedStream_Finalize(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSChecksummedStream_Finalize(stream);
			
			fs_handle_free((slim_handle)stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedStream_Write(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(For writing size < fBlockSize)");
		{
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buff[128];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Write(stream, SLIM_T("abcd"), 4);
			JLTUNIT_ASSERT(ret == 4);
			
			istream = TFSChecksummedStream_Lock(stream);
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Delete(stream);
			
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ret == 4);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			TFSChecksummedFile_Unlock(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 4);
			SLIM_ASSERT(ret == 4);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("abcd"), 4) == 0);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(For writing size = fBlockSize)");
		{
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buff[128];
			slim_half checksum_val;
			slim_half read_cs_val;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Write(stream, SLIM_T("abcdefgh"), 8);
			JLTUNIT_ASSERT(ret == 8);
			
			istream = TFSChecksummedStream_Lock(stream);
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Delete(stream);
			
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ret == 10);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			TFSChecksummedFile_Unlock(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 8);
			SLIM_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("abcdefgh"), 8) == 0);
			
			checksum_val = FSChecksummedStream_ChecksumCalc(read_buff, 8);
			ret = TFSStream_Read(stream, read_buff, AMSFS_CRC16_CHECKSUM_SIZE);
			SLIM_ASSERT(ret == AMSFS_CRC16_CHECKSUM_SIZE);
			read_cs_val = FSChecksummedStream_Byte2Half(read_buff);
			JLTUNIT_ASSERT(checksum_val == read_cs_val);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(For writing size > fBlockSize)");
		{
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buff[128];
			slim_half checksum_val;
			slim_half read_cs_val;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Write(stream, SLIM_T("abcdefghij"), 10);
			JLTUNIT_ASSERT(ret == FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			ret = TFSChecksummedStream_Write(stream, SLIM_T("ij"), 2);
			JLTUNIT_ASSERT(ret == 2);
			
			istream = TFSChecksummedStream_Lock(stream);
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Delete(stream);
			
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ret == 12);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			TFSChecksummedFile_Unlock(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 8);
			SLIM_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("abcdefgh"), 8) == 0);
			
			checksum_val = FSChecksummedStream_ChecksumCalc(read_buff, 8);
			ret = TFSStream_Read(stream, read_buff, AMSFS_CRC16_CHECKSUM_SIZE);
			SLIM_ASSERT(ret == AMSFS_CRC16_CHECKSUM_SIZE);
			read_cs_val = FSChecksummedStream_Byte2Half(read_buff);
			JLTUNIT_ASSERT(checksum_val == read_cs_val);
			
			ret = TFSStream_Read(stream, read_buff, 2);
			SLIM_ASSERT(ret == 2);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("ij"), 2) == 0);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(When writing it two or more times)");
		{
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buff[128];
			slim_half checksum_val;
			slim_half read_cs_val;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Write(stream, SLIM_T("abc"), 3);
			JLTUNIT_ASSERT(ret == 3);
			ret = TFSChecksummedStream_Write(stream, SLIM_T("def"), 3);
			JLTUNIT_ASSERT(ret == 3);
			ret = TFSChecksummedStream_Write(stream, SLIM_T("ghi"), 3);
			JLTUNIT_ASSERT(ret == 2);
			ret = TFSChecksummedStream_Write(stream, SLIM_T("ijk"), 3);
			JLTUNIT_ASSERT(ret == 3);
			
			istream = TFSChecksummedStream_Lock(stream);
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Delete(stream);
			
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ret == 13);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			TFSChecksummedFile_Unlock(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 8);
			SLIM_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("abcdefgh"), 8) == 0);
			
			checksum_val = FSChecksummedStream_ChecksumCalc(read_buff, 8);
			ret = TFSStream_Read(stream, read_buff, AMSFS_CRC16_CHECKSUM_SIZE);
			SLIM_ASSERT(ret == AMSFS_CRC16_CHECKSUM_SIZE);
			read_cs_val = FSChecksummedStream_Byte2Half(read_buff);
			JLTUNIT_ASSERT(checksum_val == read_cs_val);
			
			ret = TFSStream_Read(stream, read_buff, 3);
			SLIM_ASSERT(ret == 3);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("ijk"), 3) == 0);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case5(When you can write checksum only by 1byte)");
		{
			TFSChecksummedStream_TestParam test_param;
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_byte read_buff[128];
			slim_byte checksum_byte[2];
			slim_half checksum_val;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fPeerCanExecNum = 1;
			test_param.fPeerExecCnt = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSChecksummedStream_FileWritePeer_1byte;
			
			ret = TFSChecksummedStream_Write(stream, SLIM_T("abcdefgh"), 8);
			JLTUNIT_ASSERT(ret == 8);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			istream = TFSChecksummedStream_Lock(stream);
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Delete(stream);
			
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ret == 9);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			TFSChecksummedFile_Unlock(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 8);
			SLIM_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("abcdefgh"), 8) == 0);
			
			checksum_val = FSChecksummedStream_ChecksumCalc(read_buff, 8);
			FSChecksummedStream_Half2Byte(checksum_byte, checksum_val);
			ret = TFSStream_Read(stream, read_buff, 1);
			SLIM_ASSERT(ret == 1);
			JLTUNIT_ASSERT(read_buff[0] == checksum_byte[0]);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case6(Writing after checksum was able to be written only by 1byte)");
		{
			TFSChecksummedStream_TestParam test_param;
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_byte read_buff[128];
			slim_half checksum_val;
			slim_half read_cs_val;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fPeerCanExecNum = 1;
			test_param.fPeerExecCnt = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSChecksummedStream_FileWritePeer_1byte;
			
			ret = TFSChecksummedStream_Write(stream, SLIM_T("abcdefghij"), 10);
			JLTUNIT_ASSERT(ret == 8);
			ret = TFSChecksummedStream_Write(stream, SLIM_T("ij"), 2);
			JLTUNIT_ASSERT(ret == 0);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			istream = TFSChecksummedStream_Lock(stream);
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Delete(stream);
			
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ret == 10);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			TFSChecksummedFile_Unlock(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 8);
			SLIM_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("abcdefgh"), 8) == 0);
			
			checksum_val = FSChecksummedStream_ChecksumCalc(read_buff, 8);
			ret = TFSStream_Read(stream, read_buff, AMSFS_CRC16_CHECKSUM_SIZE);
			SLIM_ASSERT(ret == AMSFS_CRC16_CHECKSUM_SIZE);
			read_cs_val = FSChecksummedStream_Byte2Half(read_buff);
			JLTUNIT_ASSERT(checksum_val == read_cs_val);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When failing in the real data writing)");
		{
			TFSChecksummedStream_TestParam test_param;
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fPeerCanExecNum = 0;
			test_param.fPeerExecCnt = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSChecksummedStream_FileWritePeer_error;
			
			ret = TFSChecksummedStream_Write(stream, SLIM_T("abcdefghij"), 10);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			istream = TFSChecksummedStream_Lock(stream);
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Delete(stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When failing in the checksum writing)");
		{
			TFSChecksummedStream_TestParam test_param;
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fPeerCanExecNum = 1;
			test_param.fPeerExecCnt = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSChecksummedStream_FileWritePeer_error;
			
			ret = TFSChecksummedStream_Write(stream, SLIM_T("abcdefghij"), 10);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			istream = TFSChecksummedStream_Lock(stream);
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Delete(stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(When in_len is illegal)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Write(stream, SLIM_T("abcdefghij"), -1);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			istream = TFSChecksummedStream_Lock(stream);
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Delete(stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedStream_Close(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When OPENMODE is READ)");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX), 
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("8.dat"));
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When CurrentPos is 0)");
		{
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream stream;
			slim_int ret;
			slim_byte read_buff[128];
			slim_half checksum_val;
			slim_half read_cs_val;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Write(stream, SLIM_T("abcdefgh"), 8);
			SLIM_ASSERT(ret == 8);
			
			ret = TFSChecksummedStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ret == 10);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			TFSChecksummedFile_Unlock(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 8);
			SLIM_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("abcdefgh"), 8) == 0);
			
			checksum_val = FSChecksummedStream_ChecksumCalc(read_buff, 8);
			ret = TFSStream_Read(stream, read_buff, AMSFS_CRC16_CHECKSUM_SIZE);
			SLIM_ASSERT(ret == AMSFS_CRC16_CHECKSUM_SIZE);
			read_cs_val= FSChecksummedStream_Byte2Half(read_buff);
			JLTUNIT_ASSERT(checksum_val == read_cs_val);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(CurrentPos is numbers except 0)");
		{
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream stream;
			slim_int ret;
			slim_byte read_buff[128];
			slim_half checksum_val;
			slim_half read_cs_val;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Write(stream, SLIM_T("abcde"), 5);
			SLIM_ASSERT(ret == 5);
			
			ret = TFSChecksummedStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ret == 7);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			TFSChecksummedFile_Unlock(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 5);
			SLIM_ASSERT(ret == 5);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("abcde"), 5) == 0);
			
			checksum_val = FSChecksummedStream_ChecksumCalc(read_buff, 5);
			ret = TFSStream_Read(stream, read_buff, AMSFS_CRC16_CHECKSUM_SIZE);
			read_cs_val = FSChecksummedStream_Byte2Half(read_buff);
			SLIM_ASSERT(ret == AMSFS_CRC16_CHECKSUM_SIZE);
			JLTUNIT_ASSERT(checksum_val == read_cs_val);

			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(Close after checksum was able to be written only by 1byte)");
		{
			TFSChecksummedStream_TestParam test_param;
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream stream;
			slim_byte read_buff[128];
			slim_half checksum_val;
			slim_half read_cs_val;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			test_param.fPeerCanExecNum = 1;
			test_param.fPeerExecCnt = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSChecksummedStream_FileWritePeer_1byte;
			
			ret = TFSStream_Write(stream, SLIM_T("abcdefgh"), 8);
			SLIM_ASSERT(ret == 8);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ret == 10);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			TFSChecksummedFile_Unlock(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 8);
			SLIM_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("abcdefgh"), 8) == 0);
			
			checksum_val = FSChecksummedStream_ChecksumCalc(read_buff, 8);
			ret = TFSStream_Read(stream, read_buff, AMSFS_CRC16_CHECKSUM_SIZE);
			SLIM_ASSERT(ret == AMSFS_CRC16_CHECKSUM_SIZE);
			read_cs_val = FSChecksummedStream_Byte2Half(read_buff);
			JLTUNIT_ASSERT(checksum_val == read_cs_val);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case5(When you can write checksum only by 1byte when closing)");
		{
			TFSChecksummedStream_TestParam test_param;
			TFSFile file;
			iTFSChecksummedFile *ifile;
			TFSStream stream;
			slim_byte read_buff[128];
			slim_half checksum_val;
			slim_half read_cs_val;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Write(stream, SLIM_T("abcde"), 5);
			SLIM_ASSERT(ret == 5);
			
			test_param.fPeerCanExecNum = 0;
			test_param.fPeerExecCnt = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSChecksummedStream_FileWritePeer_1byte;
			
			ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			TFSStream_Delete(stream);
			
			ifile = TFSChecksummedFile_Lock(file);
			ret = TFSFile_Size(ifile->fTransfer);
			JLTUNIT_ASSERT(ret == 7);
			
			ret = TFSFile_Open(ifile->fTransfer, FS_OPENMODE_READ, &stream);
			TFSChecksummedFile_Unlock(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 5);
			SLIM_ASSERT(ret == 5);
			JLTUNIT_ASSERT(slim_memcmp(read_buff, SLIM_T("abcde"), 5) == 0);
			
			checksum_val = FSChecksummedStream_ChecksumCalc(read_buff, 5);
			ret = TFSStream_Read(stream, read_buff, AMSFS_CRC16_CHECKSUM_SIZE);
			SLIM_ASSERT(ret == AMSFS_CRC16_CHECKSUM_SIZE);
			read_cs_val = FSChecksummedStream_Byte2Half(read_buff);
			JLTUNIT_ASSERT(checksum_val == read_cs_val);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(At the TFSChecksummedStream_Write failure)");
		{
			TFSChecksummedStream_TestParam test_param;
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Write(stream, SLIM_T("abcde"), 5);
			SLIM_ASSERT(ret == 5);
			
			test_param.fPeerCanExecNum = 0;
			test_param.fPeerExecCnt = 0;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FSChecksummedStream_FileWritePeer_error;
			
			ret = TFSChecksummedStream_Close(stream);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			istream = TFSChecksummedStream_Lock(stream);
			ret = TFSStream_Close(istream->fTransfer);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSChecksummedStream_Unlock(stream);
			TFSStream_Delete(stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedStream_Read(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(For reading the first time)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_handle checksum_buf;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("26.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 5);
			JLTUNIT_ASSERT(ret == 5);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "abcde", 5) == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			checksum_buf = fs_handle_lock(istream->fChecksumBuf);
			JLTUNIT_ASSERT(slim_memcmp(checksum_buf, "abcdefgh", 8) == 0);
			fs_handle_unlock(istream->fChecksumBuf);
			
			JLTUNIT_ASSERT(istream->fCurrentPos == 5);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 0);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fChecksumDataLen == 10);
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(For reading in the same block)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("26.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 3);
			JLTUNIT_ASSERT(ret == 3);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "abc", 3) == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 3);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 0);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 3);
			JLTUNIT_ASSERT(ret == 3);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "def", 3) == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 6);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 0);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 2);
			JLTUNIT_ASSERT(ret == 2);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "gh", 2) == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 0);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(The block for reading over which it extends)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("26.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 5);
			JLTUNIT_ASSERT(ret == 5);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "abcde", 5) == 0);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 5);
			JLTUNIT_ASSERT(ret == 3);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "fgh", 3) == 0);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 2);
			JLTUNIT_ASSERT(ret == 2);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "ij", 2) == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 2);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 1);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(When the reading size is the same as the size of the block)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("26.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 8);
			JLTUNIT_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "abcdefgh", 8) == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 0);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case5(When the reading size is larger than the size of the block)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("26.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 10);
			JLTUNIT_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "abcdefgh", 8) == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 0);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 2);
			JLTUNIT_ASSERT(ret == 2);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "ij", 2) == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 2);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 1);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case6(When you read EOF at the end of the file (less than size of the block))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("10.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 8);
			JLTUNIT_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "abcdefgh", 8) == 0);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 8);
			JLTUNIT_ASSERT(ret == SLIM_E_WOULDBLOCK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 8);
			JLTUNIT_ASSERT(ret == 2);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "ij", 2) == 0);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 8);
			JLTUNIT_ASSERT(ret == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 1);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 2);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case7(For in_len=0)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("10.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 0);
			JLTUNIT_ASSERT(ret == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 0);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case8(When the size of the block is 1)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			slim_int i;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX), 1);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("10-1.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 10);
			JLTUNIT_ASSERT(ret == 1);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 0);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			TFSChecksummedStream_Unlock(stream);
			
			for (i = 1;i < 10;i++) {
				ret = TFSChecksummedStream_Read(stream, &read_buf[i], 10);
				JLTUNIT_ASSERT(ret == 1);
			}
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 9);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 10);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSChecksummedStream_Read(stream, &read_buf[10], 10);
			JLTUNIT_ASSERT(ret == 0);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, "abcdefghij", 10) == 0);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case9(When the size of the block is 128)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX), 128);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("136.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 136);
			JLTUNIT_ASSERT(ret == 128);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 0);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSChecksummedStream_Read(stream, &read_buf[128], 136);
			JLTUNIT_ASSERT(ret == SLIM_E_WOULDBLOCK);
			
			ret = TFSChecksummedStream_Read(stream, &read_buf[128], 136);
			JLTUNIT_ASSERT(ret == 8);
			
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fReadBlockNum == 1);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 2);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSChecksummedStream_Read(stream, &read_buf[136], 136);
			JLTUNIT_ASSERT(ret == 0);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, FSCHECKSUMMEDSTREAM_WORK_DATA_136, 136) == 0);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When in_len is -1)");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("26.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, -1);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When out_buf is slim_nil)");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("26.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, slim_nil, 8);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(When TFSStream_Read terminates abnormally)");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("26.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FSChecksummedStream_FileReadPeer_error;
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 8);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = slimFileReadPeer;
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegel case4(When the value of checksum is illegal)");
		{
			slim_int f_desc;
			
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			slim_byte read_buf[256];
			
			f_desc = slimFileOpenPeer(FSCHECKSUMMEDSTREAM_WORK_FILE_PATH, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
			ret = slimFileWritePeer(f_desc, "abcdefghij", 10);
			slimFileClosePeer(f_desc);

			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 8);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegel case5(When the size of the file is below the checksum size)");
		{
			slim_int f_desc;
			
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			slim_byte read_buf[256];
			
			f_desc = slimFileOpenPeer(FSCHECKSUMMEDSTREAM_WORK_FILE_PATH, SLIM_STREAM_WRITE | SLIM_STREAM_CREATE | SLIM_STREAM_TRUNCATE);
			ret = slimFileWritePeer(f_desc, "ab", 2);
			slimFileClosePeer(f_desc);

			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Read(stream, read_buf, 8);
			JLTUNIT_ASSERT(ret == SLIM_E_WOULDBLOCK);
			ret = TFSChecksummedStream_Read(stream, read_buf, 8);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSChecksummedStream_Seek(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(Movement in the same block)-case1(The first movement:in_origin = SLIM_SEEK_SET)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 2);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 2);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case1(Movement in the same block)-case2(The first movement:in_origin = SLIM_SEEK_CUR(Movement forward))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buf, 5);
			SLIM_ASSERT(ret == 5);
			
			ret = TFSChecksummedStream_Seek(stream, -2, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 3);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 3);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case1(Movement in the same block)-case3(The first movement:in_origin = SLIM_SEEK_CUR(Rear movement))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buf, 3);
			SLIM_ASSERT(ret == 3);
			
			ret = TFSChecksummedStream_Seek(stream, 2, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 5);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 5);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case1(Movement in the same block)-case4(Movement since the second times:in_origin = SLIM_SEEK_SET)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 2);
			
			ret = TFSChecksummedStream_Seek(stream, 5, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 5);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 5);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case1(Movement in the same block)-case5(Movement since the second times:in_origin = SLIM_SEEK_CUR(Movement forward))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 5, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 5);
			
			ret = TFSChecksummedStream_Seek(stream, -3, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 2);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 2);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case1(Movement in the same block)-case6(Movement since the second times:in_origin = SLIM_SEEK_CUR(Rear movement))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 1, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 1);
			
			ret = TFSChecksummedStream_Seek(stream, 3, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 4);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 4);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case1(Movement in the same block)-case7(Movement to head on the way:in_origin = SLIM_SEEK_CUR)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 6, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 6);
			
			ret = TFSChecksummedStream_Seek(stream, -6, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case1(Movement in the same block)-case8(Movement from the final block:in_origin = SLIM_SEEK_CUR)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("27.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 0, SLIM_SEEK_END);
			JLTUNIT_ASSERT(ret == 27);
			
			ret = TFSChecksummedStream_Seek(stream, -2, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 25);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 3);
			JLTUNIT_ASSERT(istream->fCurrentPos == 1);
			JLTUNIT_ASSERT(istream->fFileSize == 27);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case1(The first movement:in_origin = SLIM_SEEK_SET)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 15, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 15);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			JLTUNIT_ASSERT(istream->fCurrentPos == 7);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case2(The first movement:in_origin = SLIM_SEEK_CUR(Movement forward))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buf, 8);
			SLIM_ASSERT(ret == 8);
			ret = TFSStream_Read(stream, read_buf, 5);
			SLIM_ASSERT(ret == 5);
			
			ret = TFSChecksummedStream_Seek(stream, -8, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 5);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 5);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case3(The first movement:in_origin = SLIM_SEEK_CUR(Rear movement))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buf, 3);
			SLIM_ASSERT(ret == 3);
			
			ret = TFSChecksummedStream_Seek(stream, 10, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 13);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			JLTUNIT_ASSERT(istream->fCurrentPos == 5);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case4(The first movement:in_origin = SLIM_SEEK_END)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("27.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, -2, SLIM_SEEK_END);
			JLTUNIT_ASSERT(ret == 25);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 3);
			JLTUNIT_ASSERT(istream->fCurrentPos == 1);
			JLTUNIT_ASSERT(istream->fFileSize == 27);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case5(Movement since the second times:in_origin = SLIM_SEEK_SET)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 2);
			
			ret = TFSChecksummedStream_Seek(stream, 10, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 10);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			JLTUNIT_ASSERT(istream->fCurrentPos == 2);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case6(Movement since the second times:in_origin = SLIM_SEEK_CUR(Movement forward))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 15, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 15);
			
			ret = TFSChecksummedStream_Seek(stream, -8, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 7);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 7);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case7(Movement since the second times:in_origin = SLIM_SEEK_CUR(Rear movement))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 5, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 5);
			
			ret = TFSChecksummedStream_Seek(stream, 8, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 13);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			JLTUNIT_ASSERT(istream->fCurrentPos == 5);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case8(Movement since the second times:in_origin = SLIM_SEEK_END)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 5, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 5);
			
			ret = TFSChecksummedStream_Seek(stream, -2, SLIM_SEEK_END);
			JLTUNIT_ASSERT(ret == 23);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 2);
			JLTUNIT_ASSERT(istream->fCurrentPos == 7);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case9(Movement of the next block to head:in_origin = SLIM_SEEK_SET)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 5, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 5);
			
			ret = TFSChecksummedStream_Seek(stream, 8, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 8);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case10(Movement of the next block to head:in_origin = SLIM_SEEK_CUR)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 5, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 5);
			
			ret = TFSChecksummedStream_Seek(stream, 3, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 8);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case11(Movement of pre-block to head:in_origin = SLIM_SEEK_CUR)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 22, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 22);
			
			ret = TFSChecksummedStream_Seek(stream, -14, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 8);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case12(Movement of pre-block to head:in_origin = SLIM_SEEK_END)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 2);
			
			ret = TFSChecksummedStream_Seek(stream, -9, SLIM_SEEK_END);
			JLTUNIT_ASSERT(ret == 16);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 2);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(1block at the movement over which it extends)-case13(Movement from the final block:in_origin = SLIM_SEEK_CUR)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 0, SLIM_SEEK_END);
			JLTUNIT_ASSERT(ret == 25);
			
			ret = TFSChecksummedStream_Seek(stream, -3, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 22);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 2);
			JLTUNIT_ASSERT(istream->fCurrentPos == 6);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Two or more blocks at the movement over which it extends)-case1(The first movement:in_origin = SLIM_SEEK_SET)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 18, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 18);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 2);
			JLTUNIT_ASSERT(istream->fCurrentPos == 2);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Two or more blocks at the movement over which it extends)-case2(The first movement:in_origin = SLIM_SEEK_CUR(Movement forward))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buf, 8);
			SLIM_ASSERT(ret == 8);
			ret = TFSStream_Read(stream, read_buf, 8);
			SLIM_ASSERT(ret == 8);
			
			ret = TFSChecksummedStream_Seek(stream, -10, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 6);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 6);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Two or more blocks at the movement over which it extends)-case3(The first movement:in_origin = SLIM_SEEK_CUR(Rear movement))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buf[256];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buf, 3);
			SLIM_ASSERT(ret == 3);
			
			ret = TFSChecksummedStream_Seek(stream, 15, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 18);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 2);
			JLTUNIT_ASSERT(istream->fCurrentPos == 2);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Two or more blocks at the movement over which it extends)-case4(The first movement:in_origin = SLIM_SEEK_END)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, -12, SLIM_SEEK_END);
			JLTUNIT_ASSERT(ret == 13);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			JLTUNIT_ASSERT(istream->fCurrentPos == 5);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Two or more blocks at the movement over which it extends)-case5(Movement since the second times:in_origin = SLIM_SEEK_SET)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 2);
			
			ret = TFSChecksummedStream_Seek(stream, 17, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 17);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 2);
			JLTUNIT_ASSERT(istream->fCurrentPos == 1);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Two or more blocks at the movement over which it extends)-case6(Movement since the second times:in_origin = SLIM_SEEK_CUR(Movement forward))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 19, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 19);
			
			ret = TFSChecksummedStream_Seek(stream, -17, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 2);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 2);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Two or more blocks at the movement over which it extends)-case7(Movement since the second times:in_origin = SLIM_SEEK_CUR(Rear movement))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 4, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 4);
			
			ret = TFSChecksummedStream_Seek(stream, 16, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 20);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 2);
			JLTUNIT_ASSERT(istream->fCurrentPos == 4);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Two or more blocks at the movement over which it extends)-case8(Movement since the second times:in_origin = SLIM_SEEK_END)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 8, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 8);
			
			ret = TFSChecksummedStream_Seek(stream, -20, SLIM_SEEK_END);
			JLTUNIT_ASSERT(ret == 5);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 5);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Two or more blocks at the movement over which it extends)-case9(Movement from the final block:in_origin = SLIM_SEEK_CUR)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 0, SLIM_SEEK_END);
			JLTUNIT_ASSERT(ret == 25);
			
			ret = TFSChecksummedStream_Seek(stream, -19, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 6);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 6);
			JLTUNIT_ASSERT(istream->fFileSize == 25);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(in_offset is 0)-case1(in_origin = SLIM_SEEK_SET)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSChecksummedStream_Seek(stream, 15, SLIM_SEEK_SET);
			SLIM_ASSERT(ret == 15);
			
			ret = TFSChecksummedStream_Seek(stream, 0, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 0);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 0);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(in_offset is 0)-case2(in_origin = SLIM_SEEK_CUR)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSChecksummedStream_Seek(stream, 15, SLIM_SEEK_SET);
			SLIM_ASSERT(ret == 15);
			
			ret = TFSChecksummedStream_Seek(stream, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 15);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			JLTUNIT_ASSERT(istream->fCurrentPos == 7);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(in_offset is 0)-case3(in_origin = SLIM_SEEK_END)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSChecksummedStream_Seek(stream, 15, SLIM_SEEK_SET);
			SLIM_ASSERT(ret == 15);
			
			ret = TFSChecksummedStream_Seek(stream, 0, SLIM_SEEK_END);
			JLTUNIT_ASSERT(ret == 25);
			
			istream = TFSChecksummedStream_Lock(stream);
			
			JLTUNIT_ASSERT(istream->fRealBlockNum == 3);
			JLTUNIT_ASSERT(istream->fCurrentPos == 1);
			
			ret = TFSStream_Seek(istream->fTransfer, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == istream->fRealBlockNum * (FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8 + AMSFS_CRC16_CHECKSUM_SIZE));
			
			TFSChecksummedStream_Unlock(stream);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(mode is write)");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, FSCHECKSUMMEDSTREAM_WORK_FILE_NAME);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 15, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == SLIM_E_NOTSUPPORTED);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			ret = TFSFile_DeleteFile(file);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(in_origin is illegal)");
		{
			TFSFile file;
			TFSStream stream;
			slim_int ret;
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSChecksummedStream_Seek(stream, 15, -1);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(Abnormal termination of slimFileSeekPeer)");
		{
			TFSChecksummedStream_TestParam test_param;
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buff[128];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 3);
			SLIM_ASSERT(ret == 3);
			
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			AMSFS_GetPeerFuncTbl()->fFileSeekPeer = JUTStub_FSChecksummedStream_FileSeekPeer_error;
			
			test_param.fPeerCanExecNum = 0;
			test_param.fPeerExecCnt = 0;
			ret = TFSChecksummedStream_Seek(stream, 5, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_SEEK);
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 3);
			TFSChecksummedStream_Unlock(stream);
			
			test_param.fPeerCanExecNum = 1;
			test_param.fPeerExecCnt = 0;
			ret = TFSChecksummedStream_Seek(stream, 5, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_SEEK);
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 3);
			TFSChecksummedStream_Unlock(stream);
			
			test_param.fPeerCanExecNum = 0;
			test_param.fPeerExecCnt = 0;
			ret = TFSChecksummedStream_Seek(stream, 5, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_SEEK);
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 3);
			TFSChecksummedStream_Unlock(stream);
			
			AMSFS_GetPeerFuncTbl()->fFileSeekPeer = slimFileSeekPeer;
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(In_offset is abnormal. (The head of the file is exceeded.))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buff[128];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 4);
			SLIM_ASSERT(ret == 4);
			
			ret = TFSChecksummedStream_Seek(stream, -10, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 4);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(In_offset is abnormal. (The terminal of the file is exceeded.))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buff[128];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("25.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 4);
			SLIM_ASSERT(ret == 4);
			
			ret = TFSChecksummedStream_Seek(stream, 100, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 0);
			JLTUNIT_ASSERT(istream->fCurrentPos == 4);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(In_offset is abnormal (The movement origin the final blocks it))");
		{
			TFSFile file;
			TFSStream stream;
			iTFSChecksummedStream *istream;
			slim_int ret;
			slim_byte read_buff[128];
			
			file = (TFSFile)FSChecksummedFile_New(
			       (TFSFile)FSSLIMFile_New(AMSFS_WORK_DIR_PATH, FSCHECKSUMMEDSTREAM_WORK_PREFIX),
			       FSCHECKSUMMEDSTREAM_CHECKSUM_BLOCK_SIZE_8);
			SLIM_ASSERT(file);
			ret = TFSFile_SetFileName(file, SLIM_T("10.dat"));
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSStream_Read(stream, read_buff, 8);
			ret = TFSStream_Read(stream, &read_buff[8], 8);
			ret = TFSStream_Read(stream, &read_buff[8], 1);
			SLIM_ASSERT(slim_memcmp(read_buff, "abcdefghi", 9) == 0);
			
			ret = TFSChecksummedStream_Seek(stream, 2, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			istream = TFSChecksummedStream_Lock(stream);
			JLTUNIT_ASSERT(istream->fRealBlockNum == 1);
			JLTUNIT_ASSERT(istream->fCurrentPos == 1);
			TFSChecksummedStream_Unlock(stream);
			
			ret = TFSStream_Close(stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete(stream);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_FSChecksummedStream_ChecksumCalc(TJltUnitTest *in_unittest)
{
/* Expectation (expected_val) of check sum mentioned in this test cord                     */
/* uses the sample program that I acquired from the following homepages and calculates it. */
/*  http://kone.vis.ne.jp/program/#sample31                                                */
/*  http://oku.edu.mie-u.ac.jp/~okumura/algo/                                              */
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(When the argument is normal)");
		{
			slim_half ret;
			slim_half expected_val;
			
			expected_val = 0xAD2D;
			ret = FSChecksummedStream_ChecksumCalc("Hello, world!", 13);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : CRC16 = %04X(%s)", ret, "Hello, world!"));
			JLTUNIT_ASSERT(ret == expected_val);
			
			expected_val = 0xAC1D;
			ret = FSChecksummedStream_ChecksumCalc("abcdefghijklmnopqrstuvwxyz", 26);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : CRC16 = %04X(%s)", ret, "abcdefghijklmnopqrstuvwxyz"));
			JLTUNIT_ASSERT(ret == expected_val);
		
			expected_val = 0xD3E0;
			ret = FSChecksummedStream_ChecksumCalc("0123456789ABCDEF", 16);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : CRC16 = %04X(%s)", ret, "0123456789ABCDEF"));
			JLTUNIT_ASSERT(ret == expected_val);
		
			expected_val = 0x0000;
			ret = FSChecksummedStream_ChecksumCalc("", 0);
			JLTUNIT_DP(("::::JltUnitTest::::     [STATUS DUMP] : CRC16 = %04X(%s)", ret, ""));
			JLTUNIT_ASSERT(ret == expected_val);
		
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test item registration of FSChecksummedStream class */
void
fschecksummedstream_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;

	/* FSChecksummedStream_New() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedStream", "FSChecksummedStream_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_FSChecksummedStream_New );
	SLIM_ASSERT(ret);
	
	/* TFSChecksummedStream_Finalize() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedStream", "TFSChecksummedStream_Finalize",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSChecksummedStream_Finalize );
	SLIM_ASSERT(ret);
	
	/* TFSChecksummedStream_Write() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedStream", "TFSChecksummedStream_Write",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSChecksummedStream_Write );
	SLIM_ASSERT(ret);
	
	/* TFSChecksummedStream_Close() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedStream", "TFSChecksummedStream_Close",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSChecksummedStream_Close );
	SLIM_ASSERT(ret);
	
	/* TFSChecksummedStream_Read() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedStream", "TFSChecksummedStream_Read",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSChecksummedStream_Read );
	SLIM_ASSERT(ret);
	
	/* TFSChecksummedStream_Seek() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedStream", "TFSChecksummedStream_Seek",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSChecksummedStream_Seek );
	SLIM_ASSERT(ret);
	
	/* FSChecksummedStream_ChecksumCalc() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSChecksummedStream", "FSChecksummedStream_ChecksumCalc",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_FSChecksummedStream_ChecksumCalc );
	SLIM_ASSERT(ret);
	
	return;
}

#endif /* FS_TEST */
