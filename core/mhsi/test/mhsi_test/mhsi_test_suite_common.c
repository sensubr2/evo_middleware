/*****************************************************************************
 *	File name : mhsi_test_suite_init.c
 *	Purpose	  : This file contains functions related suite Initializations.
 *
 *
 *****************************************************************************/

#include "mhsi_test_internal.h"

/*
 * SuiteCommonInitFunc()
 */
int SuiteCommonInitFunc(void)
{
	/* As CUnit doesn't support asserts in Init and Clean-up functions,
	 * So Init and Clean-up functions have dummy functionality.
	 */
	MHSI_CUNIT_LOG_DECLARE_FN(("SuiteCommonInitFunc"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("returning 0"));
	MHSI_CUNIT_LOG_FN_EXIT(0);

	return (0);
}

/*
 * SuiteCommonCleanUpFunc()
 */
int SuiteCommonCleanUpFunc(void)
{
	/* As CUnit doesn't support asserts in Init and Clean-up functions,
	 * So Init and Clean-up functions have dummy functionality.
	 */
	MHSI_CUNIT_LOG_DECLARE_FN(("SuiteCommonCleanUpFunc"));
	MHSI_CUNIT_LOG_FN_ENTRY();
	MHSI_CUNIT_LOG_INFO(("returning 0"));
	MHSI_CUNIT_LOG_FN_EXIT(0);

	return (0);
}

