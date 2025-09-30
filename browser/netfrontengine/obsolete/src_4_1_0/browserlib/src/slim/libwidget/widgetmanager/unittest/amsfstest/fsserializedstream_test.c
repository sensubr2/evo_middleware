/*
 * fsserializedstream_test.c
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

#include <slim/package/libamsfs/fsfile.h>
#include <slim/package/libamsfs/fsslimfile.h>
#include <slim/private/libamsfs/fsslimstream_p.h>
#include <unittest/amsfstest/amsfstest.h>


typedef struct TFSSerializedStreamRead_TestParam_{
	slim_int cnt;
	slim_int (*fRead)(TFSStream self, slim_byte *out_buf, slim_int in_len);
}TFSSerializedStreamRead_TestParam;

typedef struct TFSSerializedStreamWrite_TestParam_{
	slim_int cnt;
	slim_int (*fWrite)(TFSStream self, slim_byte *in_buf, slim_int in_len);
}TFSSerializedStreamWrite_TestParam;


static slim_int
JUTStub_TFSSerializedStream_Read_WB(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	slim_int ret;
	TFSSerializedStreamRead_TestParam *test_param;
	test_param = (TFSSerializedStreamRead_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	if (test_param->cnt == 1) {
		ret = SLIM_E_WOULDBLOCK;
	}
	else {
		ret = test_param->fRead(self, out_buf, in_len);
	}
	test_param->cnt--;

	return ret;
}

static slim_int
JUTStub_TFSSerializedStream_Read_1byte(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	slim_int ret;
	TFSSerializedStreamRead_TestParam *test_param;
	test_param = (TFSSerializedStreamRead_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	if (test_param->cnt > 0) {
		ret =  test_param->fRead(self, out_buf, 1);
	}
	else {
		ret = test_param->fRead(self, out_buf, in_len);
	}
	test_param->cnt--;

	return ret;
}

static slim_int
JUTStub_TFSSerializedStream_Read_Error(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	slim_int ret;
	TFSSerializedStreamRead_TestParam *test_param;
	test_param = (TFSSerializedStreamRead_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	if (test_param->cnt == 1) {
		ret =  test_param->fRead(self, out_buf, -1);
	}
	else {
		ret = test_param->fRead(self, out_buf, in_len);
	}
	test_param->cnt--;

	return ret;
}

static slim_int
JUTStub_TFSSerializedStream_Read_WBandError(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	slim_int ret;
	TFSSerializedStreamRead_TestParam *test_param;
	test_param = (TFSSerializedStreamRead_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	if (test_param->cnt == 1) {
		ret = SLIM_E_WOULDBLOCK;
	}
	else {
		ret = test_param->fRead(self, out_buf, -1);
	}
	test_param->cnt--;

	return ret;
}

static slim_int
JUTStub_TFSSerializedStream_Read_1byteandError(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	slim_int ret;
	TFSSerializedStreamRead_TestParam *test_param;
	test_param = (TFSSerializedStreamRead_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	if (test_param->cnt == 1) {
		ret = test_param->fRead(self, out_buf, 1);
	}
	else if (test_param->cnt > 1){
		ret = test_param->fRead(self, out_buf, in_len);
	}
	else {
		ret = test_param->fRead(self, out_buf, -1);
	}
	test_param->cnt--;

	return ret;
}

static slim_int
JUTStub_TFSSerializedStream_Write_1byte(TFSStream self, slim_byte *in_buf, slim_int in_len)
{
	slim_int ret;
	TFSSerializedStreamWrite_TestParam *test_param;
	
	test_param = (TFSSerializedStreamWrite_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	if(test_param->cnt > 0){
		ret =  test_param->fWrite(self, in_buf, 1);
	}
	else {
		ret = test_param->fWrite(self, in_buf, in_len);
	}
	test_param->cnt--;

	return ret;
}

static slim_int
JUTStub_TFSSerializedStream_Write_Error(TFSStream self, slim_byte *in_buf, slim_int in_len)
{
	slim_int ret;
	TFSSerializedStreamWrite_TestParam *test_param;
	
	test_param = (TFSSerializedStreamWrite_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	if(test_param->cnt == 1){
		ret =  test_param->fWrite(self, in_buf, -1);
	}
	else {
		ret = test_param->fWrite(self, in_buf, in_len);
	}
	test_param->cnt--;

	return ret;
}

static slim_int
JUTStub_TFSSerializedStream_Write_1byteandError(TFSStream self, slim_byte *in_buf, slim_int in_len)
{
	slim_int ret;
	TFSSerializedStreamWrite_TestParam *test_param;
	
	test_param = (TFSSerializedStreamWrite_TestParam *)TJltUnitTest_GetCaseParam(JltUnitTest_GetInstance());
	if(test_param->cnt == 1){
		ret =  test_param->fWrite(self, in_buf, 1);
	}
	else if (test_param->cnt > 1) {
		ret =  test_param->fWrite(self, in_buf, in_len);
	}
	else {
		ret = test_param->fWrite(self, in_buf, -1);
	}
	test_param->cnt--;

	return ret;
}

static slim_int
JUTUtil_FSSerializedStream_CreateFileWrite(TFSFile *inout_file, TFSStream *stream)
{
	slim_int ret;

	*inout_file = (TFSFile)FSSLIMFile_New(SLIM_T(AMSFS_WORK_DIR_PATH), SLIM_T("FSSerializedStream"));
	SLIM_ASSERT(inout_file);
	
	ret = TFSFile_SetFileName(*inout_file, "test.dat");
	SLIM_ASSERT(ret == SLIM_E_OK);
	
	ret = TFSFile_Open(*inout_file, FS_OPENMODE_WRITE, stream);
	SLIM_ASSERT(ret == SLIM_E_OK);

	return ret;
}

static slim_int
JUTUtil_FSSerializedStream_CreateFile(slim_byte *in_buf, TFSFile *out_file, slim_int in_len)
{
	TFSStream stream;
	slim_int ret;

	JUTUtil_FSSerializedStream_CreateFileWrite(out_file, &stream);
	
	ret = TFSStream_Write(stream, in_buf, in_len);
	SLIM_ASSERT(ret == in_len);

	ret = TFSStream_Close(stream);
	SLIM_ASSERT(ret == SLIM_E_OK);
	TFSStream_Delete(stream);
	
	return ret;
}


void
JUTSuite_FSSerializedStream_New(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(return TFSSerializedStream instance)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			iTFSSerializedStream *istream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0xf};
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);

			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(ser_stream != slim_nil);

			istream = TFSSerializedStream_Lock(ser_stream);
			JLTUNIT_ASSERT(istream->fBase.fClsID == AMSFS_STREAM_ID_FSSERIALIZEDSTREAM);
			JLTUNIT_ASSERT(istream->fTransfer == stream);
			TFSSerializedStream_Unlock(ser_stream);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(in_stream == slim_nil)");
		{
			TFSSerializedStream ser_stream;
			
			ser_stream = FSSerializedStream_New(slim_nil);
			JLTUNIT_ASSERT(ser_stream == slim_nil);
			
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(memory allocation fail)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0xf};
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ser_stream = FSSerializedStream_New(stream);
			JLTUNIT_ASSERT(ser_stream == slim_nil);
			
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
JUTSuite_TFSSerializedStream_Finalize(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0xf};
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);

			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSSerializedStream_Finalize((TFSStream)ser_stream);
			
			fs_handle_free((slim_handle)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSerializedStream_Read(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0xf};
			slim_byte read_buf[4];
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_Read((TFSStream)ser_stream, read_buf, 4);
			JLTUNIT_ASSERT(ret == 4);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, buf, 4) == 0);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSerializedStream_Seek(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0xf};
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_Seek((TFSStream)ser_stream, 2, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 2);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSerializedStream_Write(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0xf};
			slim_byte read_buf[4];

			file = (TFSFile)FSSLIMFile_New(SLIM_T(AMSFS_WORK_DIR_PATH), SLIM_T("FSSerializedStream"));
			SLIM_ASSERT(file);

			ret = TFSFile_SetFileName(file, "test.dat");
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_Write((TFSStream)ser_stream, buf, 4);
			JLTUNIT_ASSERT(ret == 4);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_Read((TFSStream)ser_stream, read_buf, 4);
			JLTUNIT_ASSERT(ret == 4);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, buf, 4) == 0);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSerializedStream_ReadInt32(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(reading succeed)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret, intval;
			slim_byte buf[] = {0,0,0,0xf,0xff,0xff,0xff,0xf0,0,0,0,0,0,0,0x01,0x01};
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 16);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_ReadInt32(ser_stream, &intval);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(intval == 15);
			
			ret = TFSSerializedStream_ReadInt32(ser_stream, &intval);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(intval == -16);

			ret = TFSSerializedStream_ReadInt32(ser_stream, &intval);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(intval == 0);
			
			ret = TFSSerializedStream_ReadInt32(ser_stream, &intval);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(intval == 257);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(return value of TFSStream_Read is WB at first reading)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStream ser_stream;
			TFSSerializedStreamRead_TestParam test_param;
			slim_int ret, intval;
			slim_byte buf[] = {0,0,0,0xf};
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fRead = itransfer->fBase.fVTable.fRead;
			itransfer->fBase.fVTable.fRead = JUTStub_TFSSerializedStream_Read_WB;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);
			
			test_param.cnt = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_ReadInt32(ser_stream, &intval);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(intval == 15);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(TFSStream_Read read only 1byte at first reading)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStream ser_stream;
			TFSSerializedStreamRead_TestParam test_param;
			slim_int ret, intval;
			slim_byte buf[] = {0,0,0,0xf};
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fRead = itransfer->fBase.fVTable.fRead;
			itransfer->fBase.fVTable.fRead = JUTStub_TFSSerializedStream_Read_1byte;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);
			
			test_param.cnt = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_ReadInt32(ser_stream, &intval);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(intval == 15);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(return value of TFSStream_Read < 0 and not WB)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStream ser_stream;
			TFSSerializedStreamRead_TestParam test_param;
			slim_int ret, intval;
			slim_byte buf[] = {0,0,0,0xf};
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fRead = itransfer->fBase.fVTable.fRead;
			itransfer->fBase.fVTable.fRead = JUTStub_TFSSerializedStream_Read_Error;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);
			
			test_param.cnt = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_ReadInt32(ser_stream, &intval);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(return value of TFSStream_Read == 0)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret, intval;
			slim_byte buf[] = {0,0,0,0xf,0x1};
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 5);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);

			ret = TFSSerializedStream_ReadInt32(ser_stream, &intval);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(intval == 15);
			ret = TFSSerializedStream_ReadInt32(ser_stream, &intval);
			JLTUNIT_ASSERT(ret == SLIM_E_EOF);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(return value of TFSStream_Read is WB at first reading, and < 0 at second reading");
		{
			TFSFile file;
			TFSStream stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStream ser_stream;
			TFSSerializedStreamRead_TestParam test_param;
			slim_int ret, intval;
			slim_byte buf[] = {0,0,0,0xf};
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fRead = itransfer->fBase.fVTable.fRead;
			itransfer->fBase.fVTable.fRead = JUTStub_TFSSerializedStream_Read_WBandError;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);
			
			test_param.cnt = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_ReadInt32(ser_stream, &intval);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
			
		}
		JLTUNIT_TESTCASE_END;

	}
	JLTUNIT_TESTSUITE_END;
}



void
JUTSuite_TFSSerializedStream_ReadNewTS(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(reading succeed)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0x9,0x61,0x61,0x61,0x61,0x62,0x63,0x64,0x65,0x66};
			TString value;
			slim_char str[] = "aaaabcdef";
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 13);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_ReadNewTS(ser_stream, &value);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(value, str) != slim_false);
			
			TString_Delete(value);

			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case2(return value of TFSStream_Read is WB at first reading)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStream ser_stream;
			TFSSerializedStreamRead_TestParam test_param;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0x9,0x61,0x61,0x61,0x61,0x62,0x63,0x64,0x65,0x66};
			TString value;
			slim_char str[] = "aaaabcdef";
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 13);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fRead = itransfer->fBase.fVTable.fRead;
			itransfer->fBase.fVTable.fRead = JUTStub_TFSSerializedStream_Read_WB;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);
			
			test_param.cnt = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_ReadNewTS(ser_stream, &value);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);

			JLTUNIT_ASSERT(TString_EqualCS(value, str) != slim_false);
			
			TString_Delete(value);

			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case3(length == 0)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0x0};
			TString value;
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_ReadNewTS(ser_stream, &value);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(TString_EqualCS(value, SLIM_T("")) != slim_false);
			
			TString_Delete(value);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(return value of TFSSerializedStream_Readint32 < 0)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret, intval;
			slim_byte buf[] = {0,0,0,0xf};
			TString value;
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_ReadInt32(ser_stream, &intval);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(intval == 15);
			
			ret = TFSSerializedStream_ReadNewTS(ser_stream, &value);
			JLTUNIT_ASSERT(ret == SLIM_E_EOF);

			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case2(length < 0)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0xff,0xff,0xff,0xfd};
			TString value;
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_ReadNewTS(ser_stream, &value);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ);

			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(memory allocation fail)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0x9,0x61,0x61,0x61,0x61,0x62,0x63,0x64,0x65,0x66};
			TString value;
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 13);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ret = TFSSerializedStream_ReadNewTS(ser_stream, &value);
			JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);

			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(return value of TFSStream_Read < 0 and not WB)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStreamRead_TestParam test_param;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0x9,0x61,0x61,0x61,0x61,0x62,0x63,0x64,0x65,0x66};
			TString value;
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 9);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fRead = itransfer->fBase.fVTable.fRead;
			itransfer->fBase.fVTable.fRead = JUTStub_TFSSerializedStream_Read_Error;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);
			
			test_param.cnt = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_ReadNewTS(ser_stream, &value);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);

			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case5(return value of TFSStream_Read == 0)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0x9};
			TString value;
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_ReadNewTS(ser_stream, &value);
			JLTUNIT_ASSERT(ret == SLIM_E_EOF);

			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case6(TFSStream_Read read only 1byte at first reading by TFSStream_Read, and reading fail at more times)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStreamRead_TestParam test_param;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0x9,0x61,0x61,0x61,0x61,0x62,0x63,0x64,0x65,0x66};
			TString value;
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 13);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fRead = itransfer->fBase.fVTable.fRead;
			itransfer->fBase.fVTable.fRead = JUTStub_TFSSerializedStream_Read_1byteandError;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);
			
			test_param.cnt = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_ReadNewTS(ser_stream, &value);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);

			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case7(create TString fail)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0x9,0x61,0x61,0x61,0x61,0x62,0x63,0x64,0x65,0x66};
			TString value;
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 13);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);

			/* must rewrite in_len to -2 in String_NewSS(call from String_NewCS) in manual test */
			ret = TFSSerializedStream_ReadNewTS(ser_stream, &value);
			/*JLTUNIT_ASSERT(ret == SLIM_E_NOMEM);*/

			if (ret == SLIM_E_OK) {
				TString_Delete(value);
			}

			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
	}
	JLTUNIT_TESTSUITE_END;
}



void
JUTSuite_TFSSerializedStream_WriteInt32(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(writing succeed)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0xff,0xff,0xff,0xf1};
			slim_byte read_buf[4];
			
			file = (TFSFile)FSSLIMFile_New(SLIM_T(AMSFS_WORK_DIR_PATH), SLIM_T("FSSerializedStream"));
			SLIM_ASSERT(file);

			ret = TFSFile_SetFileName(file, "test.dat");
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_WriteInt32(ser_stream, -15);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_Read((TFSStream)ser_stream, read_buf, 4);
			JLTUNIT_ASSERT(ret == 4);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, buf, 4) == 0);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(TFSStream_Write wrote only 1byte at the first writing)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStream ser_stream;
			TFSSerializedStreamWrite_TestParam test_param;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0xe};
			slim_byte read_buf[4];
			
			file = (TFSFile)FSSLIMFile_New(SLIM_T(AMSFS_WORK_DIR_PATH), SLIM_T("FSSerializedStream"));
			SLIM_ASSERT(file);

			ret = TFSFile_SetFileName(file, "test.dat");
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fWrite = itransfer->fBase.fVTable.fWrite;
			itransfer->fBase.fVTable.fWrite = JUTStub_TFSSerializedStream_Write_1byte;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);
			
			test_param.cnt = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_WriteInt32(ser_stream, 14);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_Read((TFSStream)ser_stream, read_buf, 4);
			JLTUNIT_ASSERT(ret == 4);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, buf, 4) == 0);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case1(return value of TFSStream_Write < 0)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStream ser_stream;
			TFSSerializedStreamWrite_TestParam test_param;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0xe};
			
			JUTUtil_FSSerializedStream_CreateFileWrite(&file, &stream);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fWrite = itransfer->fBase.fVTable.fWrite;
			itransfer->fBase.fVTable.fWrite = JUTStub_TFSSerializedStream_Write_Error;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);
			
			test_param.cnt = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_WriteInt32(ser_stream, 14);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		
		JLTUNIT_TESTCASE_START("illegal case2(TFSStream_Write wrote only 1byte at the first writing, and fail at second writing)");
		{
			TFSFile file;
			TFSStream stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStream ser_stream;
			TFSSerializedStreamWrite_TestParam test_param;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0xe};
			
			JUTUtil_FSSerializedStream_CreateFileWrite(&file, &stream);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fWrite = itransfer->fBase.fVTable.fWrite;
			itransfer->fBase.fVTable.fWrite = JUTStub_TFSSerializedStream_Write_1byteandError;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);
			
			test_param.cnt = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_WriteInt32(ser_stream, 14);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSerializedStream_WriteTS(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1(writing succeed)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			TString value;
			slim_byte buf[] = "abcd";
			slim_byte read_buf[8];
			slim_char str[] = {0,0,0,0x4};
			
			value = String_NewCS(buf);
			
			file = (TFSFile)FSSLIMFile_New(SLIM_T(AMSFS_WORK_DIR_PATH), SLIM_T("FSSerializedStream"));
			SLIM_ASSERT(file);

			ret = TFSFile_SetFileName(file, "test.dat");
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_WriteTS(ser_stream, value);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);

			ret = TFSSerializedStream_Read((TFSStream)ser_stream, read_buf, 8);
			JLTUNIT_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, str, 4) == 0);
			JLTUNIT_ASSERT(slim_memcmp(&read_buf[4], buf, 4) == 0);
			ret = TFSSerializedStream_Read((TFSStream)ser_stream, read_buf, 1);
			JLTUNIT_ASSERT(ret == 0);
			
			TString_Delete(value);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(TFSStream_Write wrote only 1byte at first writing)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStreamWrite_TestParam test_param;
			slim_int ret;
			TString value;
			slim_byte buf[] = "abcd";
			slim_byte read_buf[8];
			slim_char str[] = {0,0,0,0x4};
			
			value = String_NewCS(buf);
			
			file = (TFSFile)FSSLIMFile_New(SLIM_T(AMSFS_WORK_DIR_PATH), SLIM_T("FSSerializedStream"));
			SLIM_ASSERT(file);

			ret = TFSFile_SetFileName(file, "test.dat");
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fWrite = itransfer->fBase.fVTable.fWrite;
			itransfer->fBase.fVTable.fWrite = JUTStub_TFSSerializedStream_Write_1byte;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);

			test_param.cnt = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_WriteTS(ser_stream, value);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);

			ret = TFSSerializedStream_Read((TFSStream)ser_stream, read_buf, 8);
			JLTUNIT_ASSERT(ret == 8);
			JLTUNIT_ASSERT(slim_memcmp(read_buf, str, 4) == 0);
			JLTUNIT_ASSERT(slim_memcmp(&read_buf[4], buf, 4) == 0);
			ret = TFSSerializedStream_Read((TFSStream)ser_stream, read_buf, 1);
			JLTUNIT_ASSERT(ret == 0);
			
			TString_Delete(value);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(length == 0)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret, len;
			TString value;
			slim_byte buf[] = "";
			
			value = String_NewCS(buf);
			
			file = (TFSFile)FSSLIMFile_New(SLIM_T(AMSFS_WORK_DIR_PATH), SLIM_T("FSSerializedStream"));
			SLIM_ASSERT(file);

			ret = TFSFile_SetFileName(file, "test.dat");
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_WriteTS(ser_stream, value);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_ReadInt32(ser_stream, &len);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			JLTUNIT_ASSERT(len == 0);
			
			TString_Delete(value);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		
		JLTUNIT_TESTCASE_START("illegal case1(in_value == slim_nil)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = "abcd";
			
			file = (TFSFile)FSSLIMFile_New(SLIM_T(AMSFS_WORK_DIR_PATH), SLIM_T("FSSerializedStream"));
			SLIM_ASSERT(file);

			ret = TFSFile_SetFileName(file, "test.dat");
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);

			ret = TFSSerializedStream_WriteTS(ser_stream, slim_nil);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(return value of TFSStream_WriteInt32 < 0)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStreamWrite_TestParam test_param;
			slim_int ret;
			TString value;
			slim_byte buf[] = "abcd";
			
			value = String_NewCS(buf);
			
			file = (TFSFile)FSSLIMFile_New(SLIM_T(AMSFS_WORK_DIR_PATH), SLIM_T("FSSerializedStream"));
			SLIM_ASSERT(file);

			ret = TFSFile_SetFileName(file, "test.dat");
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fWrite = itransfer->fBase.fVTable.fWrite;
			itransfer->fBase.fVTable.fWrite = JUTStub_TFSSerializedStream_Write_Error;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);

			test_param.cnt = 1;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_WriteTS(ser_stream, value);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			TString_Delete(value);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("illegal case3(return value of TFSStream_Write < 0)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStreamWrite_TestParam test_param;
			slim_int ret;
			TString value;
			slim_byte buf[] = "abcd";
			
			value = String_NewCS(buf);
			
			file = (TFSFile)FSSLIMFile_New(SLIM_T(AMSFS_WORK_DIR_PATH), SLIM_T("FSSerializedStream"));
			SLIM_ASSERT(file);

			ret = TFSFile_SetFileName(file, "test.dat");
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fWrite = itransfer->fBase.fVTable.fWrite;
			itransfer->fBase.fVTable.fWrite = JUTStub_TFSSerializedStream_Write_Error;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);

			test_param.cnt = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_WriteTS(ser_stream, value);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			TString_Delete(value);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(TFSStream_Write wrote only 1byte at the first writing, and fail at the second writing)");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			iTFSSLIMStream *itransfer;
			iTFSSerializedStream *istream;
			TFSSerializedStreamWrite_TestParam test_param;
			slim_int ret;
			TString value;
			slim_byte buf[] = "abcd";
			slim_byte read_buf[4];
			
			value = String_NewCS(buf);
			
			file = (TFSFile)FSSLIMFile_New(SLIM_T(AMSFS_WORK_DIR_PATH), SLIM_T("FSSerializedStream"));
			SLIM_ASSERT(file);

			ret = TFSFile_SetFileName(file, "test.dat");
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ret = TFSFile_Open(file, FS_OPENMODE_WRITE, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			istream = TFSSerializedStream_Lock(ser_stream);
			itransfer = TFSSLIMStream_Lock(istream->fTransfer);
			test_param.fWrite = itransfer->fBase.fVTable.fWrite;
			itransfer->fBase.fVTable.fWrite = JUTStub_TFSSerializedStream_Write_1byteandError;
			TFSSLIMStream_Unlock(istream->fTransfer);
			TFSSerializedStream_Unlock(ser_stream);

			test_param.cnt = 2;
			TJltUnitTest_SetCaseParam(in_unittest, &test_param);
			ret = TFSSerializedStream_WriteTS(ser_stream, value);
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			TJltUnitTest_SetCaseParam(in_unittest, slim_nil);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_Read((TFSStream)ser_stream, read_buf, 1);
			JLTUNIT_ASSERT(ret == 1);
			JLTUNIT_ASSERT(read_buf[0] == 0x0);
			
			TString_Delete(value);
			
			ret = TFSStream_Close((TFSStream)ser_stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			
			TFSStream_Delete((TFSStream)ser_stream);
			
			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
JUTSuite_TFSSerializedStream_Close(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JLTUNIT_TESTCASE_START("normal case1");
		{
			TFSFile file;
			TFSStream stream;
			TFSSerializedStream ser_stream;
			slim_int ret;
			slim_byte buf[] = {0,0,0,0xf};
			
			JUTUtil_FSSerializedStream_CreateFile(buf, &file, 4);
			
			ret = TFSFile_Open(file, FS_OPENMODE_READ, &stream);
			SLIM_ASSERT(ret == SLIM_E_OK);
			SLIM_ASSERT(stream != slim_nil);
			
			ser_stream = FSSerializedStream_New(stream);
			SLIM_ASSERT(ser_stream != slim_nil);
			
			ret = TFSSerializedStream_Close((TFSStream)ser_stream);
			JLTUNIT_ASSERT(ret == SLIM_E_OK);

			TFSStream_Delete((TFSStream)ser_stream);

			ret = TFSFile_DeleteFile(file);
			SLIM_ASSERT(ret == SLIM_E_OK);
			TFSFile_Delete(file);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}


/* Test item registration of FSSerializedStream class */
void
fsserializedstream_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	/* FSSerializedStream_New() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSerializedStream", "FSSerializedStream_New", 
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_FSSerializedStream_New);
	SLIM_ASSERT(ret);

	/* TFSSerializedStream_Finalize() test */	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSerializedStream", "TFSSerializedStream_Finalize", 
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSSerializedStream_Finalize);
	SLIM_ASSERT(ret);
	
	/* TFSSerializedStream_Read() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSerializedStream", "TFSSerializedStream_Read", 
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSSerializedStream_Read);
	SLIM_ASSERT(ret);
	
	/* TFSSerializedStream_Seek() test */	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSerializedStream", "TFSSerializedStream_Seek", 
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSSerializedStream_Seek);
	SLIM_ASSERT(ret);

	/* TFSSerializedStream_Write() test */	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSerializedStream", "TFSSerializedStream_Write", 
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSSerializedStream_Write);
	SLIM_ASSERT(ret);
	
	/* TFSSerializedStream_ReadInt32() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSerializedStream", "TFSSerializedStream_ReadInt32", 
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSSerializedStream_ReadInt32);
	SLIM_ASSERT(ret);
	
	/* TFSSerializedStream_ReadNewTS() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSerializedStream", "TFSSerializedStream_ReadNewTS", 
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSSerializedStream_ReadNewTS);
	SLIM_ASSERT(ret);
	
	/* TFSSerializedStream_WriteInt32() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSerializedStream", "TFSSerializedStream_WriteInt32", 
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSSerializedStream_WriteInt32);
	SLIM_ASSERT(ret);

	/* TFSSerializedStream_WriteTS() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSerializedStream", "TFSSerializedStream_WriteTS", 
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSSerializedStream_WriteTS);
	SLIM_ASSERT(ret);
	
	/* TFSSerializedStream_Close() test */
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSerializedStream", "TFSSerializedStream_Close", 
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSSerializedStream_Close);
	SLIM_ASSERT(ret);
}
#endif /* FS_TEST */
