/*
 * fsstream_test.c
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
#include <slim/private/libamsfs/fsfile_p.h>
#include <slim/private/libamsfs/fsstream_p.h>
#include <slim/private/libamsfs/fsslimfile_p.h>
#include <slim/private/libamsfs/fsslimstream_p.h>

const slim_byte gConstBuffer1[] = { 0x48, 0x65, 0x6C, 0x6C, 0x6F };
const slim_byte gConstBuffer2[] = { 0x57, 0x4F, 0x52, 0x4C, 0x44 };

/* CallBack for TFSStream_Finalize() */
static void
JUTCallBack_TFSStream_Finalize(TFSStream self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSStream_Finalize);
}

/* CallBack for TFSStream_Read() */
static slim_int
JUTCallBack_TFSStream_Read_Normal(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	JLTUNIT_ASSERT(in_len == sizeof(gConstBuffer1));
	slim_memcpy(out_buf, (slim_byte *)gConstBuffer1, in_len);
	JLTUNIT_INVOKED(JUTCallBack_TFSStream_Read_Normal);
	
	return SLIM_E_OK;
}

static slim_int
JUTCallBack_TFSStream_Read_Error(TFSStream self, slim_byte *out_buf, slim_int in_len)
{
	JLTUNIT_ASSERT(in_len == sizeof(gConstBuffer2));
	JLTUNIT_INVOKED(JUTCallBack_TFSStream_Read_Error);
	
	return SLIM_E_NOMEM;
}

/* CallBack for TFSStream_Seek() */
static slim_int
JUTCallBack_TFSStream_Seek_Normal(TFSStream self, slim_int in_offset, slim_int in_origin)
{
	JLTUNIT_ASSERT(in_offset == 0x10);
	JLTUNIT_ASSERT(in_origin == SLIM_SEEK_CUR);
	JLTUNIT_INVOKED(JUTCallBack_TFSStream_Seek_Normal);
	
	return 0x100;
}

static slim_int
JUTCallBack_TFSStream_Seek_Error(TFSStream self, slim_int in_offset, slim_int in_origin)
{
	JLTUNIT_ASSERT(in_offset == 0x20);
	JLTUNIT_ASSERT(in_origin == SLIM_SEEK_END);
	JLTUNIT_INVOKED(JUTCallBack_TFSStream_Seek_Error);
	
	return SLIM_E_NOMEM;
}

/* CallBack for TFSStream_Write() */
static slim_int
JUTCallBack_TFSStream_Write_Normal(TFSStream self, slim_byte *in_buf, slim_int in_len)
{
	JLTUNIT_ASSERT(slim_memcmp(in_buf, (slim_byte *)gConstBuffer1, in_len) == 0);
	JLTUNIT_ASSERT(in_len == sizeof(gConstBuffer1));
	JLTUNIT_INVOKED(JUTCallBack_TFSStream_Write_Normal);
	
	return 0x100;
}

static slim_int
JUTCallBack_TFSStream_Write_Error(TFSStream self, slim_byte *in_buf, slim_int in_len)
{
	JLTUNIT_ASSERT(slim_memcmp(in_buf, (slim_byte *)gConstBuffer2, in_len) == 0);
	JLTUNIT_ASSERT(in_len == sizeof(gConstBuffer2));
	JLTUNIT_INVOKED(JUTCallBack_TFSStream_Write_Error);
	
	return SLIM_E_NOTSUPPORTED;
}

/* CallBack for TFSStream_Close() */
static slim_int
JUTCallBack_TFSStream_Close_Normal(TFSStream self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSStream_Close_Normal);
	
	return SLIM_E_OK;
}

static slim_int
JUTCallBack_TFSStream_Close_Error(TFSStream self)
{
	JLTUNIT_INVOKED(JUTCallBack_TFSStream_Close_Error);
	
	return -1;
}

/* Test for TFSStream_Finalize() */
static void
JUTSuite_TFSStream_Finalize(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSStream	   stream;
		iTFSSLIMStream *iself;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			stream = (TFSStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
			SLIM_ASSERT(stream != slim_nil);
			
			iself = TFSSLIMStream_Lock(stream);
			iself->fBase.fVTable.fFinalize = JUTCallBack_TFSStream_Finalize;
			TFSSLIMStream_Unlock(stream);
			TFSStream_Finalize(stream);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSStream_Finalize);
			
			fs_handle_free((slim_handle)stream);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSStream_Read() */
static void
JUTSuite_TFSStream_Read(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSStream	   stream;
		iTFSSLIMStream *iself;
		slim_int	   i_ret;
		slim_int	   buffer1_length;
		slim_int	   buffer2_length;
		slim_byte	   buffer[256];
		
		buffer1_length = sizeof(gConstBuffer1);
		buffer2_length = sizeof(gConstBuffer2);
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			stream = (TFSStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
			SLIM_ASSERT(stream != slim_nil);
			
			iself = TFSSLIMStream_Lock(stream);
			iself->fBase.fVTable.fRead = JUTCallBack_TFSStream_Read_Normal;
			TFSSLIMStream_Unlock(stream);
			slim_memset(buffer, 0x00, sizeof(buffer));
			i_ret = TFSStream_Read(stream, buffer, buffer1_length);
			JLTUNIT_ASSERT(i_ret == SLIM_E_OK);
			JLTUNIT_ASSERT(slim_memcmp(buffer, (slim_byte *)gConstBuffer1, buffer1_length) == 0);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSStream_Read_Normal);
			
			fs_handle_free((slim_handle)stream);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("callback test error case");
		{
			stream = (TFSStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
			SLIM_ASSERT(stream != slim_nil);
			
			iself = TFSSLIMStream_Lock(stream);
			iself->fBase.fVTable.fRead = JUTCallBack_TFSStream_Read_Error;
			TFSSLIMStream_Unlock(stream);
			slim_memset(buffer, 0x00, sizeof(buffer));
			i_ret = TFSStream_Read(stream, buffer, buffer2_length);
			JLTUNIT_ASSERT(i_ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSStream_Read_Error);
			
			fs_handle_free((slim_handle)stream);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSStream_Seek() */
static void
JUTSuite_TFSStream_Seek(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSStream	   stream;
		iTFSSLIMStream *iself;
		slim_int	   i_ret;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			stream = (TFSStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
			SLIM_ASSERT(stream != slim_nil);
			
			iself = TFSSLIMStream_Lock(stream);
			iself->fBase.fVTable.fSeek = JUTCallBack_TFSStream_Seek_Normal;
			TFSSLIMStream_Unlock(stream);
			i_ret = TFSStream_Seek(stream, 0x10, SLIM_SEEK_CUR);
			JLTUNIT_ASSERT(i_ret == 0x100);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSStream_Seek_Normal);
			
			fs_handle_free((slim_handle)stream);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("callback test error case");
		{
			stream = (TFSStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
			SLIM_ASSERT(stream != slim_nil);
			
			iself = TFSSLIMStream_Lock(stream);
			iself->fBase.fVTable.fSeek = JUTCallBack_TFSStream_Seek_Error;
			TFSSLIMStream_Unlock(stream);
			i_ret = TFSStream_Seek(stream, 0x20, SLIM_SEEK_END);
			JLTUNIT_ASSERT(i_ret == SLIM_E_NOMEM);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSStream_Seek_Error);
			
			fs_handle_free((slim_handle)stream);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSStream_Write() */
static void
JUTSuite_TFSStream_Write(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSStream	   stream;
		iTFSSLIMStream *iself;
		slim_int	   i_ret;
		slim_int	   buffer1_length;
		slim_int	   buffer2_length;
		slim_byte	   buffer[256];
		
		buffer1_length = sizeof(gConstBuffer1);
		buffer2_length = sizeof(gConstBuffer2);
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			stream = (TFSStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
			SLIM_ASSERT(stream != slim_nil);
			
			iself = TFSSLIMStream_Lock(stream);
			iself->fBase.fVTable.fWrite = JUTCallBack_TFSStream_Write_Normal;
			TFSSLIMStream_Unlock(stream);
			slim_memset(buffer, 0x00, sizeof(buffer));
			slim_memcpy(buffer, (slim_byte *)gConstBuffer1, buffer1_length);
			i_ret = TFSStream_Write(stream, buffer, buffer1_length);
			JLTUNIT_ASSERT(i_ret == 0x100);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSStream_Write_Normal);
			
			fs_handle_free((slim_handle)stream);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("callback test error case");
		{
			stream = (TFSStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
			SLIM_ASSERT(stream != slim_nil);
			
			iself = TFSSLIMStream_Lock(stream);
			iself->fBase.fVTable.fWrite = JUTCallBack_TFSStream_Write_Error;
			TFSSLIMStream_Unlock(stream);
			slim_memset(buffer, 0x00, sizeof(buffer));
			slim_memcpy(buffer, (slim_byte *)gConstBuffer2, buffer2_length);
			i_ret = TFSStream_Write(stream, buffer, buffer2_length);
			JLTUNIT_ASSERT(i_ret == SLIM_E_NOTSUPPORTED);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSStream_Write_Error);
			
			fs_handle_free((slim_handle)stream);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSStream_Close() */
static void
JUTSuite_TFSStream_Close(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSStream	   stream;
		iTFSSLIMStream *iself;
		slim_int	   i_ret;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			stream = (TFSStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
			SLIM_ASSERT(stream != slim_nil);
			
			iself = TFSSLIMStream_Lock(stream);
			iself->fBase.fVTable.fClose = JUTCallBack_TFSStream_Close_Normal;
			TFSSLIMStream_Unlock(stream);
			i_ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(i_ret == SLIM_E_OK);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSStream_Close_Normal);
			
			fs_handle_free((slim_handle)stream);
		}
		JLTUNIT_TESTCASE_END;
		JLTUNIT_TESTCASE_START("callback test error case");
		{
			stream = (TFSStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
			SLIM_ASSERT(stream != slim_nil);
			
			iself = TFSSLIMStream_Lock(stream);
			iself->fBase.fVTable.fClose = JUTCallBack_TFSStream_Close_Error;
			TFSSLIMStream_Unlock(stream);
			i_ret = TFSStream_Close(stream);
			JLTUNIT_ASSERT(i_ret == -1);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSStream_Close_Error);
			
			fs_handle_free((slim_handle)stream);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

/* Test for TFSStream_Delete() */
static void
JUTSuite_TFSStream_Delete(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		TFSStream	   stream;
		iTFSSLIMStream *iself;
		
		JLTUNIT_TESTCASE_START("callback test normal case");
		{
			stream = (TFSStream)fs_handle_alloc(sizeof(iTFSSLIMStream));
			SLIM_ASSERT(stream != slim_nil);
			
			iself = TFSSLIMStream_Lock(stream);
			iself->fBase.fVTable.fFinalize = JUTCallBack_TFSStream_Finalize;
			TFSSLIMStream_Unlock(stream);
			TFSStream_Delete(stream);
			JLTUNIT_ASSERT_INVOKED(JUTCallBack_TFSStream_Finalize);
		}
		JLTUNIT_TESTCASE_END;
	}
	JLTUNIT_TESTSUITE_END;
}

void
fsstream_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSStream", "TFSStream_Finalize",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSStream_Finalize);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSStream", "TFSStream_Read",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSStream_Read);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSStream", "TFSStream_Seek",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSStream_Seek);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSStream", "TFSStream_Write",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSStream_Write);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSStream", "TFSStream_Close",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSStream_Close);
	SLIM_ASSERT(ret);
	
	ret = TJltUnitTest_RegisterTestItem(in_unittest, "FSStream", "TFSStream_Delete",
										JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TFSStream_Delete);
	SLIM_ASSERT(ret);
}

#endif /* FS_TEST */
