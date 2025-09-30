/*
 * wm_volatileappdata_test.c
 * Copyright (C) 2006-2007 ACCESS CO.,LTD.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of ACCESS CO.,LTD., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */
 #ifdef WM_TEST
 
#include <slim/private/libwidgetmgr/wm_volatileappdata_p.h>
#include <slim/private/libwidgetmgr/wm_wdf_p.h>
#include <slim/private/libwidgetmgr/wm_package_p.h>


void
JUTCase_TWMVolatileAppData_CheckCharset(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTCASE_START("JUTCase_TWMVolatileAppData_CheckCharset()");
	{
		slim_char * content;
		
		content = SLIM_T("<?xml version='1.0' encoding='UTF-8'?>");
		JLTUNIT_ASSERT(WMVolatileAppData_CheckCharset(content, slim_strlen(content)) == SLIM_E_OK);
		content = SLIM_T("<?xml version='1.0' encoding='Utf-8'?>");
		JLTUNIT_ASSERT(WMVolatileAppData_CheckCharset(content, slim_strlen(content)) == SLIM_E_OK);
		content = SLIM_T("<?xml version=\"1.0\" encoding=\"UTF-8\"?>");
		JLTUNIT_ASSERT(WMVolatileAppData_CheckCharset(content, slim_strlen(content)) == SLIM_E_OK);
		content = SLIM_T("<?xml version='1.0' encoding='Shift_JIS'?>");
		JLTUNIT_ASSERT(WMVolatileAppData_CheckCharset(content, slim_strlen(content)) == SLIM_E_GENERIC);
		content = SLIM_T("<?xml version='1.0' encoding='Foo'?>");
		JLTUNIT_ASSERT(WMVolatileAppData_CheckCharset(content, slim_strlen(content)) == SLIM_E_GENERIC);
		content = SLIM_T("<?xml version='1.0'?>");
		JLTUNIT_ASSERT(WMVolatileAppData_CheckCharset(content, slim_strlen(content)) == SLIM_E_OK);
		content = SLIM_T("<?xml version='1.0' encoding=''?>");
		JLTUNIT_ASSERT(WMVolatileAppData_CheckCharset(content, slim_strlen(content)) == SLIM_E_GENERIC);
		content = SLIM_T("<?xml version='1.0'");
		JLTUNIT_ASSERT(WMVolatileAppData_CheckCharset(content, slim_strlen(content)) == SLIM_E_OK);
		content = SLIM_T("<widget></widget>");
		JLTUNIT_ASSERT(WMVolatileAppData_CheckCharset(content, slim_strlen(content)) == SLIM_E_OK);
	}
	JLTUNIT_TESTCASE_END;
}


void
JUTSuite_TWMVolatileAppData(TJltUnitTest *in_unittest)
{
	JLTUNIT_TESTSUITE_START;
	{
		JUTCase_TWMVolatileAppData_CheckCharset(in_unittest);
	}

	JLTUNIT_TESTSUITE_END;
}

			
void wmvolatileappdata_register_test_items(TJltUnitTest *in_unittest)
{
	slim_bool ret;

	ret = TJltUnitTest_RegisterTestItem(in_unittest, "WMVolatileAppData", "JUTSuite_TWMVolatileAppData",
		JLTUNIT_TEST_EXECUTION_TYPE_MIN, JUTSuite_TWMVolatileAppData);
	
	SLIM_ASSERT(ret);
}

 #endif/* WM_TEST */
 
