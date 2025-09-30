/*
 * jltunittest_entry.c
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#include "jltunittest.h"
#include <slim/private/basis/coll.h>
static void
TJltUnitTest_ClearItemList(TJltUnitTest *self);

static void 
JltUnitTest_TestContextClear(TJltUnitTestContext *out_testcontext);

static void
JltUnitTest_TestSuiteContextClear(TJltUnitTestSuiteContext *out_suitecontext);

static void
JltUnitTest_TestMemoryClear(TJltUnitTestMemory *out_memory);

/**
 * @brief Registration to be tested
 *
 * @param[in] self Information on test case
 *
 * @param[in] in_module_name Module Name
 *
 * @param[in] in_suite_name Suite Name
 *
 * @param[in] in_type Execution type 
 *
 * @param[in] in_proc Process name
 *
 * @return Pass or fail flag
 */
slim_bool
TJltUnitTest_RegisterTestItem(TJltUnitTest *self,
							slim_char *in_module_name,
							slim_char *in_suite_name,
							slim_int in_type,
							TJltUnitTestEntryProc in_proc)
{
	TJltUnitTestContext *test_context;
	TJltUnitTestItem *item;
	TOpaqueList *list;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_module_name);
	SLIM_ASSERT(in_suite_name);
	SLIM_ASSERT((in_type >= JLTUNIT_TEST_EXECUTION_TYPE_MIN) &&
				(in_type <= JLTUNIT_TEST_EXECUTION_TYPE_ALL));
	SLIM_ASSERT(in_proc);
	
	test_context = TJltUnitTest_GetContext(self);
	
	/* create item */
	item = (TJltUnitTestItem*)slim_memory_alloc(sizeof(TJltUnitTestItem));
	if (!item) {
		JLTUNIT_DP(("***[Registration Failed] Failed to alloc memory at module=\"%s\" suite=\"%s\"",
					in_module_name, in_suite_name));
		return slim_false;
	}
	
	/* Set Module & Suite Name */
	item->fModuleName = String_NewCS(in_module_name);
	if ( !item->fModuleName ) {
		JLTUNIT_DP(("***[Registration Failed] Failed to create modulename at Module=\"%s\" Suite=\"%s\"",
					in_module_name, in_suite_name));
		return slim_false;
	}
	item->fSuiteName = String_NewCS(in_suite_name);
	if ( !item->fSuiteName ) {
		JLTUNIT_DP(("***[Registration Failed] Failed to create suitename at Module=\"%s\" Suite=\"%s\"",
					in_module_name, in_suite_name));
		return slim_false;
	}
	
	item->fProc = in_proc;
	item->fType = in_type;
	
	/* Register Item */
	list = &self->fTestItemList;
	if (!TOpaqueList_Append(list, (slim_opaque)item)) {
		slim_memory_free(item);
		JLTUNIT_DP(("***[Registration Failed] List overflow at Module=\"%s\" Suite=\"%s\"",
					in_module_name, in_suite_name));
		return slim_false;
	}
	
	return slim_true;
}

/**
 * @brief Registration deletion
 *
 * @param[in] self Information on test case
 * 
 * @param[in] in_proc Process name
 */
void
TJltUnitTest_UnregisterTestItem(TJltUnitTest *self, TJltUnitTestEntryProc in_proc)
{
	TJltUnitTestContext *test_context;
	TJltUnitTestItem *item;
	TOpaqueList *list;
	slim_pix pix;
	slim_bool found;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT(in_proc);
	
	test_context = TJltUnitTest_GetContext(self);
	
	/* The register item that goes on strike is retrieved and deleted from the list. */
	list = &self->fTestItemList;
	pix = TOpaqueList_First(list);
	found = slim_false;
	while (pix) {
		item = (TJltUnitTestItem*)TOpaqueList_GetItem(list, pix);
		if (item->fProc == in_proc) {
			if (item->fModuleName) {
				TString_Delete(item->fModuleName);
			}
			if (item->fSuiteName) {
				TString_Delete(item->fSuiteName);
			}
			slim_memory_free(item);
			TOpaqueList_Remove(list, pix);
			found = slim_true;
			break;
		}
		pix = TOpaqueList_Next(list, pix);
	}
	if (!found) {
		JLTUNIT_DP(("***[Unregistration Failed] miss match function pointer"));
		SLIM_ASSERT(0);
	}
}

/**
 * @brief Unit Test Initialize
 *
 * @param[in] self Information on test case
 *
 * @return Pass or fail flag
 */
slim_bool
TJltUnitTest_Initialize(TJltUnitTest *self)
{
	TJltUnitTestContext *test_context;
	TOpaqueList *list;
	slim_bool ret;
	
	SLIM_ASSERT(self);
	
	/* Part of TJltUnitTest */
	
	self->fContext = (TJltUnitTestContext *)slim_memory_alloc(sizeof(TJltUnitTestContext));
	SLIM_ASSERT(self->fContext);	/* ZZZ */
	test_context = TJltUnitTest_GetContext(self);
	
	list = &self->fTestItemList;
	ret = TOpaqueList_Initialize(list);
	SLIM_ASSERT(ret);
	
	/* Part of TJltUnitTestContext */
	test_context->fSuiteContext =
		(TJltUnitTestSuiteContext *)slim_memory_alloc(sizeof(TJltUnitTestSuiteContext));
	SLIM_ASSERT(test_context->fSuiteContext);	/* ZZZ */
	test_context->fSuiteContext->fSuiteName = slim_nil;
	test_context->fSuiteContext->fCaseName = slim_nil;
	
	test_context->fSuiteContext->fMemory =
		(TJltUnitTestMemory *)slim_memory_alloc(sizeof(TJltUnitTestMemory));
	SLIM_ASSERT(test_context->fSuiteContext->fMemory);			/* ZZZ */
	
	list = &test_context->fSuiteContext->fInvokedCBList;
	ret = TOpaqueList_Initialize(list);
	SLIM_ASSERT(ret);

	JltUnitTest_TestContextClear(test_context);
	
	return slim_true;
}

/**
 * @brief Unit Test Finalize
 *
 * @param[in] self Information on test case
 *
 * @return Pass or fail flag
 */
void
TJltUnitTest_Finalize(TJltUnitTest *self)
{
	TJltUnitTestContext *test_context;
	
	SLIM_ASSERT(self);
	
	test_context = TJltUnitTest_GetContext(self);
	
	/* Part of TJltUnitTestSuiteContext */
	TJltUnitTest_ClearCBInfoList(self);
	TOpaqueList_Finalize(&test_context->fSuiteContext->fInvokedCBList);
	
	/* Part of TJltUnitTestContext */
	JltUnitTest_TestContextClear(test_context);
	slim_memory_free(test_context->fSuiteContext->fMemory);
	slim_memory_free(test_context->fSuiteContext);
	
	/* Part of TJltUnitTest */
	TJltUnitTest_ClearItemList(self);
	TOpaqueList_Finalize(&self->fTestItemList);
	
	slim_memory_free(test_context);
}

static void
TJltUnitTest_ClearItemList(TJltUnitTest *self)
{
	TOpaqueList *list;
	slim_pix pix, pix_next;
	TJltUnitTestItem *item;
	
	SLIM_ASSERT(self);
	
	list = &self->fTestItemList;
	pix = TOpaqueList_First(list);
	while (pix) {
		item = (TJltUnitTestItem*)TOpaqueList_GetItem(list, pix);
		pix_next = TOpaqueList_Next(list, pix);
		if (item->fModuleName) {
			TString_Delete(item->fModuleName);
		}
		if (item->fSuiteName) {
			TString_Delete(item->fSuiteName);
		}
		slim_memory_free(item);
		TOpaqueList_Remove(list, pix);
		pix = pix_next;
	}
}

/**
 * @brief Clearness of list of context
 *
 * @param[in] self Information on test case
 */
void
TJltUnitTest_ClearCBInfoList(TJltUnitTest *self)
{
	TJltUnitTestContext *test_context;
	TOpaqueList *list;
	slim_pix pix, pix_next;
	TJltUnitTestCBInfo *cb_info;
	
	SLIM_ASSERT(self);
	
	test_context = TJltUnitTest_GetContext(self);
	
	list = &test_context->fSuiteContext->fInvokedCBList;
	pix = TOpaqueList_First(list);
	while (pix) {
		cb_info = (TJltUnitTestCBInfo*)TOpaqueList_GetItem(list, pix);
		pix_next = TOpaqueList_Next(list, pix);
		slim_memory_free(cb_info);
		TOpaqueList_Remove(list, pix);
		pix = pix_next;
	}
}

/**
 * @brief Unit Test Execute
 *
 * @param[in,out] self Process name
 *
 * @param[in] in_module_name Module Name
 *
 * @param[in] in_type Execution type
 */
void
TJltUnitTest_Execute(TJltUnitTest *self,
					 slim_char *in_module_name,
					 slim_int in_type)
{
	TJltUnitTestContext *test_context;
	TJltUnitTestItem *item;
	TOpaqueList *list;
	slim_pix pix;
	
	SLIM_ASSERT(self);
	SLIM_ASSERT((in_type >= JLTUNIT_TEST_EXECUTION_TYPE_MIN) &&
				(in_type <= JLTUNIT_TEST_EXECUTION_TYPE_ALL));
	
	test_context = TJltUnitTest_GetContext(self);
	
	/* register item search and execute */
	list = &self->fTestItemList;
	pix = TOpaqueList_First(list);
	while (pix) {
		item = (TJltUnitTestItem*)TOpaqueList_GetItem(list, pix);
		if ((in_module_name) && (TString_EqualCS(item->fModuleName, in_module_name) == slim_false)) {
			pix = TOpaqueList_Next(list, pix);
			continue;
		}
		if (item->fType > in_type) {
			pix = TOpaqueList_Next(list, pix);
			continue;
		}
		test_context->fSuiteContext->fSuiteName = item->fSuiteName;
		SLIM_ASSERT(test_context->fSuiteContext->fSuiteName);
		(item->fProc)(self);
		test_context->fSuiteContext->fSuiteName = slim_nil;
		test_context->fExecuteCount++;
		pix = TOpaqueList_Next(list, pix);
	}
	
	/* Output Log */
	JLTUNIT_DP(("::::JltUnitTest::::     <<<<<RESULT>>>>> : %d / %d failed", \
			   test_context->fFailCount, test_context->fTotalCount));
	
	/* result */
	if (test_context->fExecuteCount == 0) {
		JLTUNIT_DP(("***[Execution Failed] Registered test was never executed"));
		SLIM_ASSERT(0);
	}
}

static void 
JltUnitTest_TestContextClear(TJltUnitTestContext *out_testcontext)
{
	
	SLIM_ASSERT(out_testcontext);
	
	out_testcontext->fExecuteCount = 0;
	out_testcontext->fTotalCount = 0;
	out_testcontext->fFailCount = 0;
	
	JltUnitTest_TestSuiteContextClear(out_testcontext->fSuiteContext);

	JltUnitTest_TestMemoryClear(out_testcontext->fSuiteContext->fMemory);
	
}

static void
JltUnitTest_TestSuiteContextClear(TJltUnitTestSuiteContext *out_suitecontext)
{	
	SLIM_ASSERT(out_suitecontext);

	/* Part of TJltUnitTestSuiteContext */
	if ( out_suitecontext->fSuiteName ) {
		TString_Delete(out_suitecontext->fSuiteName);
		out_suitecontext->fSuiteName = slim_nil;
	}
	if ( out_suitecontext->fCaseName ) {
		TString_Delete(out_suitecontext->fCaseName);
		out_suitecontext->fCaseName = slim_nil;
	}

	out_suitecontext->fStep = 0;	
}

static void
JltUnitTest_TestMemoryClear(TJltUnitTestMemory *out_memory)
{
	
	SLIM_ASSERT(out_memory);
	
	/* Part of TJltUnitTestMemory */
	out_memory->fMallocList = slim_nil;
	out_memory->fMallocCheckStatus = slim_false;
	out_memory->fMallocRestCount = -1;
}
