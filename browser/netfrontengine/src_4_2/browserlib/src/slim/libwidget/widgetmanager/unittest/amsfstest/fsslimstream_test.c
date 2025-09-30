/*
 * fsslimstream_test.c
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
#include <unittest/amsfstest/amsfstest.h>

#define FSSLIMSTREAM_WORK_READ_FILE_NAME "TFSSLIMStream_Read.txt"
#define FSSLIMSTREAM_WORK_SEEK_FILE_NAME "TFSSLIMStream_Seek.txt"
#define FSSLIMSTREAM_WORK_SEEK_WRITE_FILE_NAME "TFSSLIMStream_Seek_Write.txt"
#define FSSLIMSTREAM_WORK_WRITE_FILE_NAME "TFSSLIMStream_Write.txt"
#define FSSLIMSTREAM_WORK_WRITE_CASE2_FILE_NAME "TFSSLIMStream_Write_case2.txt"
#define FSSLIMSTREAM_WORK_CLOSE_FILE_NAME "TFSSLIMStream_Close.txt"
#define FSSLIMSTREAM_WORK_READ_TXT AMSFS_WORK_DIR_PATH FSSLIMSTREAM_WORK_READ_FILE_NAME
#define FSSLIMSTREAM_WORK_SEEK_TXT AMSFS_WORK_DIR_PATH FSSLIMSTREAM_WORK_SEEK_FILE_NAME
#define FSSLIMSTREAM_WORK_SEEK_WRITE_TXT AMSFS_WORK_DIR_PATH FSSLIMSTREAM_WORK_SEEK_WRITE_FILE_NAME
#define FSSLIMSTREAM_WORK_WRITE_TXT AMSFS_WORK_DIR_PATH FSSLIMSTREAM_WORK_WRITE_FILE_NAME
#define FSSLIMSTREAM_WORK_WRITE_CASE2_TXT AMSFS_WORK_DIR_PATH FSSLIMSTREAM_WORK_WRITE_CASE2_FILE_NAME
#define FSSLIMSTREAM_WORK_CLOSE_TXT AMSFS_WORK_DIR_PATH FSSLIMSTREAM_WORK_CLOSE_FILE_NAME

#define FSSLIMSTREAM_WORK_COMP "abcdefghijklmnopqrstuvwxyz"
#define FSSLIMSTREAM_WORK_WRITE "TFSSLIMStream_Write"
#define FSSLIMSTREAM_WORK_WRITE_CASE3 "TFSSLIMStream_WriteTFSSLIMStream_WriteTFSSLIMStream_Write"

static void
JUTUtil_TFSSLIMStream_File_Create(slim_char *in_filename, slim_char *in_content, slim_int in_len)
{
	slim_int desc, ret;
	
	desc = slimFileOpenPeer(in_filename, SLIM_STREAM_WRITE|SLIM_STREAM_CREATE);
	SLIM_ASSERT(desc >= 0);
	ret = slimFileWritePeer(desc, in_content, in_len);
	SLIM_ASSERT(ret == in_len);
	slimFileClosePeer(desc);
}

static void
JUTUtil_TFSSLIMStream_AssertFileContentCheck(slim_char *in_filename, slim_char *in_content, slim_int in_len)
{
	slim_int desc, ret;
	TFSSLIMStream ins;
	slim_char *out_buf;
	
	desc = slimFileOpenPeer(in_filename, SLIM_STREAM_READ);
	SLIM_ASSERT(desc >= 0);
	ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
	SLIM_ASSERT(ins != slim_nil);
	out_buf = fs_memory_alloc(in_len+1);
	SLIM_ASSERT(out_buf != slim_nil);

	slim_memset(out_buf, 0x00, in_len+1);

	ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, in_len);
	JLTUNIT_ASSERT(ret == in_len);
	JLTUNIT_ASSERT(slim_strncmp(out_buf, in_content, in_len) == 0);
	SLIM_ASSERT(out_buf[in_len] == '\0');

	ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, 1);
	JLTUNIT_ASSERT(ret == 0);
	
	slimFileClosePeer(desc);
	fs_handle_free((slim_handle)ins);
	fs_memory_free(out_buf);
}

/* Stub Functions */
slim_int
JUTStub_FileReadPeer_error(slim_int in_mode, slim_byte *out_buf, slim_int in_len)
{
	return -1;
}

slim_int
JUTStub_FileWritePeer_error(slim_int in_mode, slim_byte *in_buf, slim_int in_len)
{
	return -1;
}

static void
TJUTSuite_FSSLIMStream_New(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		iTFSSLIMStream *slimstream;
		TFSSLIMStream ins;
		slim_int desc;
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value (in_mode = FS_OPENMODE_READ))");
		{
			desc = 1;
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			
			JLTUNIT_ASSERT(ins != slim_nil);

			slimstream = TFSSLIMStream_Lock(ins);
			JLTUNIT_ASSERT(slimstream->fDesc == desc);
			JLTUNIT_ASSERT(slimstream->fBase.fMode == FS_OPENMODE_READ);
			
			TFSSLIMStream_Unlock(ins);
			
			fs_handle_free((slim_handle)ins);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the argument is a normal value (in_mode = FS_OPENMODE_WRITE))");
		{
			desc = 1;
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			
			JLTUNIT_ASSERT(ins != slim_nil);

			slimstream = TFSSLIMStream_Lock(ins);
			JLTUNIT_ASSERT(slimstream->fDesc == desc);
			JLTUNIT_ASSERT(slimstream->fBase.fMode == FS_OPENMODE_WRITE);
			
			TFSSLIMStream_Unlock(ins);
			
			fs_handle_free((slim_handle)ins);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When failing in slim_handle_alloc)");
		{
			desc = 1;
			JLTUNIT_SET_CAN_ALLOC_COUNT(0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			
			JLTUNIT_ASSERT(ins == slim_nil);

			JLTUNIT_SET_CAN_ALLOC_COUNT(-1);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(The argument is illegal(in_desc is invalid)");
		{
			desc = -1;
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			
			JLTUNIT_ASSERT(ins == slim_nil);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(The argument is illegal(in_mode = -1 ))");
		{
			desc = 1;
			ins = FSSLIMStream_New(desc, -1);
			
			JLTUNIT_ASSERT(ins == slim_nil);
		}
		JLTUNIT_TESTCASE_END;
		
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSSLIMStream_Read(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		slim_char *out_buf;
		slim_int desc, ret;
		TFSSLIMStream ins;

		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value(in_len = 26))");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_READ_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_READ_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			out_buf = fs_memory_alloc(27);
			SLIM_ASSERT(out_buf != slim_nil);
			
			slim_memset(out_buf, 0x00, 27);

			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, 26);

			JLTUNIT_ASSERT(ret == 26);
			JLTUNIT_ASSERT(slim_strncmp(out_buf, FSSLIMSTREAM_WORK_COMP, 26) == 0);
			JLTUNIT_ASSERT(out_buf[26]=='\0');
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			fs_memory_free(out_buf);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_READ_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case2(When the argument is a normal value(in_len = 27))");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_READ_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_READ_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			out_buf = fs_memory_alloc(28);
			SLIM_ASSERT(out_buf != slim_nil);

			slim_memset(out_buf, 0x00, 28);

			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, 27);

			JLTUNIT_ASSERT(ret == 26);
			JLTUNIT_ASSERT(slim_strncmp(out_buf, FSSLIMSTREAM_WORK_COMP, 26) == 0);
			JLTUNIT_ASSERT(out_buf[26] == '\0');
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			fs_memory_free(out_buf);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_READ_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case3(Two or more time call)");
		{
			slim_char *out_buf1;
			slim_char *out_buf2;
			slim_char *out_buf3;
			
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_READ_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_READ_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			out_buf1 = fs_memory_alloc(6);
			SLIM_ASSERT(out_buf1 != slim_nil);
			out_buf2 = fs_memory_alloc(6);
			SLIM_ASSERT(out_buf2 != slim_nil);
			out_buf3 = fs_memory_alloc(6);
			SLIM_ASSERT(out_buf3 != slim_nil);
			slim_memset(out_buf1, 0x00, 6);
			slim_memset(out_buf2, 0x00, 6);
			slim_memset(out_buf3, 0x00, 6);

			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf1, 5);
			SLIM_ASSERT(ret == 5);
			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf2, 5);
			SLIM_ASSERT(ret == 5);
			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf3, 5);

			JLTUNIT_ASSERT(ret == 5);
			JLTUNIT_ASSERT(slim_strncmp(out_buf1, "abcde", 5) == 0);
			JLTUNIT_ASSERT(slim_strncmp(out_buf2, "fghij", 5) == 0);
			JLTUNIT_ASSERT(slim_strncmp(out_buf3, "klmno", 5) == 0);
			JLTUNIT_ASSERT(out_buf1[5] == '\0');
			JLTUNIT_ASSERT(out_buf2[5] == '\0');
			JLTUNIT_ASSERT(out_buf3[5] == '\0');

			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			fs_memory_free(out_buf1);
			fs_memory_free(out_buf2);
			fs_memory_free(out_buf3);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_READ_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case4(After the terminal of the file reaches, TFSSLIMStream_Read is called)");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_READ_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_READ_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			out_buf = fs_memory_alloc(27);
			SLIM_ASSERT(out_buf != slim_nil);

			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, 26);
			SLIM_ASSERT(ret == 26);
			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, 1);

			JLTUNIT_ASSERT(ret == 0);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			fs_memory_free(out_buf);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_READ_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case5(When the argument a normal value (in_len = 0))");
		{
			desc = 10;
			out_buf = slim_nil;
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, 0);

			JLTUNIT_ASSERT(ret == 0);
			
			fs_handle_free((slim_handle)ins);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("normal case6(Combination examination TFSStream_Read) ");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_READ_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_READ_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			out_buf = fs_memory_alloc(15);
			SLIM_ASSERT(out_buf != slim_nil);

			ret = TFSStream_Read((TFSStream)ins, out_buf, 15);

			JLTUNIT_ASSERT(ret == 15);
			JLTUNIT_ASSERT(slim_strncmp(out_buf, FSSLIMSTREAM_WORK_COMP, 15) == 0);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			fs_memory_free(out_buf);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_READ_TXT);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case1(When mode is illegal)");
		{
			desc = 10;
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);
			out_buf = fs_memory_alloc(5);
			SLIM_ASSERT(out_buf != slim_nil);

			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, 5);

			JLTUNIT_ASSERT(ret == SLIM_E_NOTSUPPORTED);
			
			fs_handle_free((slim_handle)ins);
			fs_memory_free(out_buf);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case2(The argument is illegal(in_len = -1))");
		{
			desc = 10;
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			out_buf = fs_memory_alloc(30);
			SLIM_ASSERT(out_buf != slim_nil);

			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, -1);

			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			fs_handle_free((slim_handle)ins);
			fs_memory_free(out_buf);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case3(The argument is illegal(out_buf = slim_nil))");
		{
			desc = 10;
			out_buf = slim_nil;
			
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, 1);

			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			fs_handle_free((slim_handle)ins);
		}
		JLTUNIT_TESTCASE_END;

		JLTUNIT_TESTCASE_START("illegal case4(When Call function error)	");
		{
			desc = 0;
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = JUTStub_FileReadPeer_error;
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			out_buf = fs_memory_alloc(10);
			SLIM_ASSERT(out_buf != slim_nil);
			slim_memset(out_buf, 0x00, 10);

			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, 10);

			JLTUNIT_ASSERT(ret == SLIM_FS_E_READ );
			
			fs_handle_free((slim_handle)ins);
			fs_memory_free(out_buf);
			AMSFS_GetPeerFuncTbl()->fFileReadPeer = slimFileReadPeer;
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case5(Read after Close)	");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_READ_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_READ_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			out_buf = fs_memory_alloc(15);
			SLIM_ASSERT(out_buf != slim_nil);

			ret = TFSSLIMStream_Close((TFSStream)ins);
			SLIM_ASSERT(ret == SLIM_E_OK);

			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf, 10);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			fs_handle_free((slim_handle)ins);
			fs_memory_free(out_buf);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_READ_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSSLIMStream_Seek(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		slim_int desc, ret;
		TFSSLIMStream ins;

		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value (in_origin = SLIM_SEEK_SET))");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Seek((TFSStream)ins, 1, SLIM_SEEK_SET);
			
			JLTUNIT_ASSERT(ret == 1);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the argument is a normal value (in_origin = SLIM_SEEK_CUR))");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Seek((TFSStream)ins, 5, SLIM_SEEK_SET);
			SLIM_ASSERT(ret == 5);

			ret = TFSSLIMStream_Seek((TFSStream)ins, 5, SLIM_SEEK_CUR);
			
			JLTUNIT_ASSERT(ret == 10);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(When the argument is a normal value (in_origin = SLIM_SEEK_END))");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Seek((TFSStream)ins, -1, SLIM_SEEK_END);
			
			JLTUNIT_ASSERT(ret == 25);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(When the argument is a normal value (in_offset =0))");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Seek((TFSStream)ins, 0, SLIM_SEEK_SET);
			
			JLTUNIT_ASSERT(ret == 0);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case5(Read after Seek)");
		{
			slim_char *out_buf;

			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			out_buf = fs_memory_alloc(5);
			SLIM_ASSERT(out_buf != slim_nil);

			ret = TFSSLIMStream_Seek((TFSStream)ins, 5, SLIM_SEEK_SET);
			SLIM_ASSERT(ret == 5);
			ret = TFSSLIMStream_Read((TFSStream)ins, out_buf,5);
			
			JLTUNIT_ASSERT(ret == 5);
			JLTUNIT_ASSERT(slim_strncmp(out_buf, "fghij", 5) == 0);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			fs_memory_free(out_buf);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case6(Write after Seek)");
		{
			slim_char *in_buf;
			
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_WRITE_TXT, FSSLIMSTREAM_WORK_COMP, 10);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_WRITE_TXT, SLIM_STREAM_WRITE);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);
			in_buf = SLIM_T("Seek");

			ret = TFSSLIMStream_Seek((TFSStream)ins, -4, SLIM_SEEK_END);
			SLIM_ASSERT(ret == 6);
			ret = TFSSLIMStream_Write((TFSStream)ins, in_buf, 4);
			
			JLTUNIT_ASSERT(ret == 4);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			
			JUTUtil_TFSSLIMStream_AssertFileContentCheck(FSSLIMSTREAM_WORK_SEEK_WRITE_TXT, "abcdefSeek", 10);
			
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_WRITE_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case7(Combination examination TFSStream_Seek) ");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSStream_Seek((TFSStream)ins, 1, SLIM_SEEK_SET);

			JLTUNIT_ASSERT(ret == 1);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case7(Compound examination)");
				{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Seek((TFSStream)ins, 5, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == 5);
			
			ret = TFSSLIMStream_Seek((TFSStream)ins, 0, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 5);
			
			ret = TFSSLIMStream_Seek((TFSStream)ins, 0, SLIM_SEEK_END);
			JLTUNIT_ASSERT(ret == 26);
			
			ret = TFSSLIMStream_Seek((TFSStream)ins, -15, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(ret == 11);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(The argument is illegal(in_origin=-1))");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Seek((TFSStream)ins, 0, -1);
			
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case2(When Movement from terminal of file to back)");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSSLIMStream_Seek((TFSStream)ins, 1, SLIM_SEEK_END);
			
			JLTUNIT_ASSERT(ret == SLIM_FS_E_SEEK);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(When Movement from head of file ahead)");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSSLIMStream_Seek((TFSStream)ins, -1, SLIM_SEEK_SET);
			
			JLTUNIT_ASSERT(ret == SLIM_FS_E_SEEK);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(Seek after Close)	");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_SEEK_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_SEEK_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Close((TFSStream)ins);
			SLIM_ASSERT(ret == SLIM_E_OK);

			ret = TFSSLIMStream_Seek((TFSStream)ins, 1, SLIM_SEEK_SET);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_SEEK_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}
static void
TJUTSuite_TFSSLIMStream_Write(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		slim_int desc, ret;
		slim_char *in_buf;
		TFSSLIMStream ins;
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			in_buf = FSSLIMSTREAM_WORK_WRITE;
			
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_WRITE_TXT, SLIM_STREAM_WRITE|SLIM_STREAM_CREATE);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSSLIMStream_Write((TFSStream)ins, in_buf, 19);
			
			JLTUNIT_ASSERT(ret == 19);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			
			JUTUtil_TFSSLIMStream_AssertFileContentCheck(FSSLIMSTREAM_WORK_WRITE_TXT, FSSLIMSTREAM_WORK_WRITE, 19);
			
			slimFileDeletePeer(FSSLIMSTREAM_WORK_WRITE_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When the file exists)");
		{
			in_buf = FSSLIMSTREAM_WORK_WRITE;
			
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_WRITE_CASE2_TXT, FSSLIMSTREAM_WORK_COMP, 7);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_WRITE_CASE2_TXT, SLIM_STREAM_WRITE|SLIM_STREAM_CREATE);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSSLIMStream_Write((TFSStream)ins, in_buf, 19);
			
			JLTUNIT_ASSERT(ret == 19);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			
			JUTUtil_TFSSLIMStream_AssertFileContentCheck(FSSLIMSTREAM_WORK_WRITE_CASE2_TXT, FSSLIMSTREAM_WORK_WRITE, 19);
			
			slimFileDeletePeer(FSSLIMSTREAM_WORK_WRITE_CASE2_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(Two or more time call)");
		{
			in_buf = FSSLIMSTREAM_WORK_WRITE;
			
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_WRITE_TXT, SLIM_STREAM_WRITE|SLIM_STREAM_CREATE);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSSLIMStream_Write((TFSStream)ins, in_buf, 19);
			SLIM_ASSERT(ret == 19);
			ret = TFSSLIMStream_Write((TFSStream)ins, in_buf, 19);
			SLIM_ASSERT(ret == 19);
			ret = TFSSLIMStream_Write((TFSStream)ins, in_buf, 19);
			
			JLTUNIT_ASSERT(ret == 19);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			
			JUTUtil_TFSSLIMStream_AssertFileContentCheck(FSSLIMSTREAM_WORK_WRITE_TXT, FSSLIMSTREAM_WORK_WRITE_CASE3, 19*3);
			
			slimFileDeletePeer(FSSLIMSTREAM_WORK_WRITE_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(When the argument is a normal value (in_len = 0)");
		{
			in_buf = FSSLIMSTREAM_WORK_WRITE;
			
			desc = 1;
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Write((TFSStream)ins, in_buf, 0);
			
			JLTUNIT_ASSERT(ret == 0);
			
			fs_handle_free((slim_handle)ins);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case5(Combination examination TFSStream_Write)");
		{
			in_buf = FSSLIMSTREAM_WORK_WRITE;
			
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_WRITE_TXT, SLIM_STREAM_WRITE|SLIM_STREAM_CREATE);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSStream_Write((TFSStream)ins, in_buf, 19);
			
			JLTUNIT_ASSERT(ret == 19);
			
			slimFileClosePeer(desc);
			fs_handle_free((slim_handle)ins);
			
			JUTUtil_TFSSLIMStream_AssertFileContentCheck(FSSLIMSTREAM_WORK_WRITE_TXT, FSSLIMSTREAM_WORK_WRITE, 19);
			
			slimFileDeletePeer(FSSLIMSTREAM_WORK_WRITE_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case1(When mode is illegal)");
		{
			in_buf = FSSLIMSTREAM_WORK_WRITE;
			desc = 0;
			
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSSLIMStream_Write((TFSStream)ins, in_buf, 1);
			
			JLTUNIT_ASSERT(ret == SLIM_E_NOTSUPPORTED);
			
			fs_handle_free((slim_handle)ins);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("The argument is illegal(in_len = -1)");
		{
			in_buf = FSSLIMSTREAM_WORK_WRITE;
			desc = 0;
			
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSSLIMStream_Write((TFSStream)ins, in_buf, -1);
			
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			fs_handle_free((slim_handle)ins);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case3(The argument is illegal(in_buf = slim_nil))");
		{
			in_buf = slim_nil;
			desc = 0;
			
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSSLIMStream_Write((TFSStream)ins, in_buf, 1);
			
			JLTUNIT_ASSERT(ret == SLIM_E_INVAL);
			
			fs_handle_free((slim_handle)ins);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("illegal case4(When Call function error))");
		{
			in_buf = FSSLIMSTREAM_WORK_WRITE;
			desc = 0;
			
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = JUTStub_FileWritePeer_error;
			
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);
			
			ret = TFSSLIMStream_Write((TFSStream)ins, in_buf, 1);
			
			JLTUNIT_ASSERT(ret == SLIM_FS_E_WRITE);
			
			fs_handle_free((slim_handle)ins);
			AMSFS_GetPeerFuncTbl()->fFileWritePeer = slimFileWritePeer;
		}
		JLTUNIT_TESTCASE_END;

		
		JLTUNIT_TESTCASE_START("illegal case5(Write after Close)	");
		{
			in_buf = FSSLIMSTREAM_WORK_WRITE;
			
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_WRITE_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_WRITE_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Close((TFSStream)ins);
			SLIM_ASSERT(ret == SLIM_E_OK);

			ret = TFSStream_Write((TFSStream)ins, in_buf, 19);
			JLTUNIT_ASSERT(ret == SLIM_FS_E_ILLEGAL_STATE);
			
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_WRITE_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSSLIMStream_Close(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		slim_int desc, ret;
		TFSSLIMStream ins;
		iTFSSLIMStream *slimstream;
		JLTUNIT_TESTCASE_START("normal case1(When the argument is a normal value)");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_CLOSE_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_CLOSE_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Close((TFSStream)ins);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			slimstream = TFSSLIMStream_Lock(ins);
			JLTUNIT_ASSERT(slimstream->fDesc == -1);
			JLTUNIT_ASSERT(slimstream->fBase.fMode == -1);
			
			TFSSLIMStream_Unlock(ins);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_CLOSE_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case2(When The same function is called twice)");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_CLOSE_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_CLOSE_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Close((TFSStream)ins);
			SLIM_ASSERT(ret == SLIM_E_OK);
			ret = TFSSLIMStream_Close((TFSStream)ins);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			slimstream = TFSSLIMStream_Lock(ins);
			JLTUNIT_ASSERT(slimstream->fDesc == -1);
			JLTUNIT_ASSERT(slimstream->fBase.fMode == -1);
			TFSSLIMStream_Unlock(ins);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_CLOSE_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case3(mode=FS_OPENMODE_WRITE)");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_CLOSE_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_CLOSE_TXT, FS_OPENMODE_WRITE);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_WRITE);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSSLIMStream_Close((TFSStream)ins);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			slimstream = TFSSLIMStream_Lock(ins);
			JLTUNIT_ASSERT(slimstream->fDesc == -1);
			JLTUNIT_ASSERT(slimstream->fBase.fMode == -1);
			
			TFSSLIMStream_Unlock(ins);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_CLOSE_TXT);
		}
		JLTUNIT_TESTCASE_END;
		
		JLTUNIT_TESTCASE_START("normal case4(Combination examination TFSStream_Close)");
		{
			JUTUtil_TFSSLIMStream_File_Create(FSSLIMSTREAM_WORK_CLOSE_TXT, FSSLIMSTREAM_WORK_COMP, 26);
			desc = slimFileOpenPeer(FSSLIMSTREAM_WORK_CLOSE_TXT, SLIM_STREAM_READ);
			SLIM_ASSERT(desc >= 0);
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);
			SLIM_ASSERT(ins != slim_nil);

			ret = TFSStream_Close((TFSStream)ins);
			
			JLTUNIT_ASSERT(ret == SLIM_E_OK);
			
			slimstream = TFSSLIMStream_Lock(ins);
			JLTUNIT_ASSERT(slimstream->fDesc == -1);
			JLTUNIT_ASSERT(slimstream->fBase.fMode == -1);
			
			TFSSLIMStream_Unlock(ins);
			fs_handle_free((slim_handle)ins);
			slimFileDeletePeer(FSSLIMSTREAM_WORK_CLOSE_TXT);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

static void
TJUTSuite_TFSSLIMStream_Finalize(TJltUnitTest *in_unittest) 
{
	JLTUNIT_TESTSUITE_START;
	{
		slim_int desc;
		TFSSLIMStream ins;
		JLTUNIT_TESTCASE_START("Manual examination TFSSLIMStream_Finalize");
		{
			desc=2000;
			ins = FSSLIMStream_New(desc, FS_OPENMODE_READ);

			/* expects that TFSSLIMStream_Finalize is called. */
			TFSStream_Delete((TFSStream)ins);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
fsslimstream_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMStream", "FSSLIMStream_New",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_FSSLIMStream_New);
	SLIM_ASSERT(ret);


	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMStream", "TFSSLIMStream_Read",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSSLIMStream_Read);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMStream", "TFSSLIMStream_Seek",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSSLIMStream_Seek);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMStream", "TFSSLIMStream_Write",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSSLIMStream_Write);
	SLIM_ASSERT(ret);

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMStream", "TFSSLIMStream_Close",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSSLIMStream_Close);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSSLIMStream", "TFSSLIMStream_Finalize",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, TJUTSuite_TFSSLIMStream_Finalize);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
