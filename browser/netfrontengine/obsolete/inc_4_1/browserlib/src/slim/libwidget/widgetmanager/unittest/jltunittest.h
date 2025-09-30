/*
 * jltunittest.h
 * Copyright (C) 2006 ACCESS Co.,Ltd.
 * All rights are reserved by ACCESS CO.,LTD.,
 * whether the whole or part of the source code
 * including any modifications is concerned.
 *
 * This is an unpublished source code of Access Co., Ltd., and must be
 * treated as confidential material.  The above copyright notice does
 * not evidence any actual or intended publication of this source code.
 */

#ifndef JLT_UNIT_TEST_H
#define JLT_UNIT_TEST_H

#include <slim/libcore.h>

SLIM_BEGIN_C_LINKAGE

/**
 * @code
 * JLTUNIT_DP(("hello %d", i));
 * @endcode
 * @brief Debug printf
 * @param[in] y parameters for printf
 */
#define JLTUNIT_DP(y) SLIM_DP(y)

/**
 * @brief Assert test result
 * 
 * @param[in] y expression to be asserted
 */
#define JLTUNIT_ASSERT(y) TJltUnitTest_Assert(JltUnitTest_GetInstance(), (y), (#y)) 

/**
 * @brief Declare start of test
 */
#define JLTUNIT_TEST_START JltUnitTest_Start()

/**
 * @brief Declare end of test
 */
#define JLTUNIT_TEST_END JltUnitTest_End()

/**
 * @brief Declare start of test suite
 */
#define JLTUNIT_TESTSUITE_START TJltUnitTest_TestSuiteStart(JltUnitTest_GetInstance(), __FILE__, __LINE__)

/**
 * @brief Declare end of test suite
 */
#define JLTUNIT_TESTSUITE_END TJltUnitTest_TestSuiteEnd(JltUnitTest_GetInstance())

/**
 * @brief Declare start of test case (with memory check)
 * 
 * @param[in] y name of test case (c string)
 */
#define JLTUNIT_TESTCASE_START(y) TJltUnitTest_TestCaseStart(JltUnitTest_GetInstance(), (y), __FILE__, __LINE__)

/**
 * @brief Declare start of test case (without memory check)
 * 
 * @param[in] y name of test case (c string)
 */
#define JLTUNIT_TESTCASE_START_WITHOUT_MALLOC_CHECK(y)	JLTUNIT_TESTCASE_START(y); \
														TJltUnitTest_EnableMallocCheck(JltUnitTest_GetInstance(), slim_false)

/**
 * @brief Declare end of test case
 */
#define JLTUNIT_TESTCASE_END TJltUnitTest_TestCaseEnd(JltUnitTest_GetInstance())

/**
 * @brief Make memory allocation fail after the number of allocations
 * 
 * @param[in] n slim_memory_alloc or slim_handle_alloc fails at (n+1)th call
 */
#define JLTUNIT_SET_CAN_ALLOC_COUNT(n)	TJltUnitTest_SetCanMallocCount(JltUnitTest_GetInstance(), n)

/**
 * @brief Record that the function is called
 * 
 * @param[in] y pointer to callback function
 */
#define JLTUNIT_INVOKED(y) TJltUnitTest_Invoked(JltUnitTest_GetInstance(), (void (*)(TJltUnitTest*))(y))

/**
 * @brief Judge wheter callback function is called
 * 
 * @param[in] y pointer to callback function
 */
#define JLTUNIT_ASSERT_INVOKED(y) TJltUnitTest_AssertInvoked(JltUnitTest_GetInstance(), (void (*)(TJltUnitTest*))(y))

enum {
	JLTUNIT_TEST_EXECUTION_TYPE_MIN,
	JLTUNIT_TEST_EXECUTION_TYPE_DAILY,
	JLTUNIT_TEST_EXECUTION_TYPE_ALL,
	JLTUNIT_TEST_EXECUTION_TYPES
};

typedef struct TJltUnitTest_ TJltUnitTest;
typedef void (*TJltUnitTestEntryProc)(TJltUnitTest *self);

typedef struct TJltUnitTestItem_{
	TString fModuleName;
	TString fSuiteName;
	slim_int fType;
	TJltUnitTestEntryProc fProc;
}TJltUnitTestItem;

typedef struct TJltUnitTestParam_ {
	slim_int fDummy;
}TJltUnitTestParam;

typedef struct TJltUnitTestCaseParam_ {
	slim_int fDummy;
}TJltUnitTestCaseParam;

typedef struct TJltUnitTestCBInfo_ {
	TJltUnitTestEntryProc fProc;
}TJltUnitTestCBInfo;

typedef struct  TJltUnitTestMemory_ {
	struct malloc_entry_t *fMallocList;
	slim_bool fMallocCheckStatus;
	slim_int fMallocRestCount;
} TJltUnitTestMemory;

typedef struct TJltUnitTestSuiteContext_ {
	TString fSuiteName;
	TString fCaseName;
	slim_int fStep;
	TJltUnitTestMemory *fMemory;
	TOpaqueList fInvokedCBList;
}TJltUnitTestSuiteContext;

typedef struct TJltUnitTestContext_ {
	TJltUnitTestSuiteContext *fSuiteContext;
	slim_int fExecuteCount;
	slim_int fTotalCount;
	slim_int fFailCount;
}TJltUnitTestContext;

struct TJltUnitTest_ {
	TJltUnitTestParam *fParam;
	TJltUnitTestCaseParam *fCaseParam;
	TJltUnitTestContext *fContext;
	TOpaqueList fTestItemList;
};

TJltUnitTest* JltUnitTest_GetInstance(void);
TJltUnitTestContext* TJltUnitTest_GetContext(TJltUnitTest *self);
void TJltUnitTest_Assert(TJltUnitTest *self, slim_int in_verbosity, slim_char* in_msg);
void JltUnitTest_Start(void);
void JltUnitTest_End(void);
void TJltUnitTest_TestSuiteStart(TJltUnitTest *self, slim_char *in_filename, slim_int in_line);
void TJltUnitTest_TestSuiteEnd(TJltUnitTest *self);
void TJltUnitTest_TestCaseStart(TJltUnitTest *self, slim_char *in_testname, slim_char *in_filename, slim_int in_line);
void TJltUnitTest_TestCaseEnd(TJltUnitTest *self);
void TJltUnitTest_SetCanMallocCount(TJltUnitTest *self, slim_int in_n);
void TJltUnitTest_EnableMallocCheck(TJltUnitTest *self, slim_bool in_flg);
void TJltUnitTest_Invoked(TJltUnitTest *self, TJltUnitTestEntryProc in_proc);
void TJltUnitTest_AssertInvoked(TJltUnitTest *self, TJltUnitTestEntryProc in_proc);
void *TJltUnitTest_Malloc(TJltUnitTest *self, slim_int in_size);
void *TJltUnitTest_ZeroMalloc(TJltUnitTest *self, slim_int in_size);
void *TJltUnitTest_Realloc(TJltUnitTest *self, void *in_ptr, slim_int in_size);
void TJltUnitTest_Free(TJltUnitTest *self, void *in_ptr);
slim_int TJltUnitTest_MallocDump(TJltUnitTest *self, slim_bool in_Dump);
slim_handle TJltUnitTest_HandleAlloc(TJltUnitTest *self, slim_int in_size);
void *TJltUnitTest_HandleLock(TJltUnitTest *self, slim_handle in_h);
void TJltUnitTest_HandleUnlock(TJltUnitTest *self, slim_handle in_h);
void *TJltUnitTest_HandleLocate(TJltUnitTest *self, slim_handle in_h);
void TJltUnitTest_HandleUnlocate(TJltUnitTest *self, slim_handle in_h);
void TJltUnitTest_HandleFree(TJltUnitTest *self, slim_handle in_h);
slim_bool TJltUnitTest_RegisterTestItem(TJltUnitTest *self,
										slim_char *in_module_name,
										slim_char *in_suite_name,
										slim_int in_type,
										TJltUnitTestEntryProc in_proc);
void TJltUnitTest_UnregisterTestItem(TJltUnitTest *self, TJltUnitTestEntryProc in_proc);
slim_bool TJltUnitTest_Initialize(TJltUnitTest *self);
void TJltUnitTest_Finalize(TJltUnitTest *self);
void TJltUnitTest_ClearCBInfoList(TJltUnitTest *self);
void TJltUnitTest_Execute(TJltUnitTest *self, slim_char *in_module_name, slim_int in_type);
void *TJltUnitTest_GetParam(TJltUnitTest *self);
void TJltUnitTest_SetParam(TJltUnitTest *self, void *in_param);
void *TJltUnitTest_GetCaseParam(TJltUnitTest *self);
void TJltUnitTest_SetCaseParam(TJltUnitTest *self, void *in_param);

SLIM_END_C_LINKAGE

#endif /* JLT_UNIT_TEST_H */
/*
Local Variables:
mode: c
tab-width: 4
c-basic-offset: 4
indent-tabs-mode: t
End:
*/
