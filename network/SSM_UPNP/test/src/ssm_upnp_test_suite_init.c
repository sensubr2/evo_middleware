/*****************************************************************************
 *	File name : ssm_upnp_test_suite_init.c
 *	Purpose	  : This file contains functions related suite Initializations.
 *
 *
 *****************************************************************************/

#include "ssm_upnp_test_internal.h"

/*
 * SuiteCommonInitFunc()
 */
uint32_t SuiteCommonInitFunc(void)
{
	/* As CUnit doesn't support asserts in Init and Clean-up functions,
	 * So Init and Clean-up functions have dummy functionality.
	 */
	SSM_UPNP_TEST_DBG_FN_ENTRY("SuiteCommonInitFunc");
	SSM_UPNP_TEST_DBG_INFO(("returning 0"));
	SSM_UPNP_TEST_DBG_FN_EXIT(0);

	return (0);
}

/*
 * SuiteCommonCleanUpFunc()
 */
uint32_t SuiteCommonCleanUpFunc(void)
{
	/* As CUnit doesn't support asserts in Init and Clean-up functions,
	 * So Init and Clean-up functions have dummy functionality.
	 */
	SSM_UPNP_TEST_DBG_FN_ENTRY("SuiteCommonCleanUpFunc");
	SSM_UPNP_TEST_DBG_INFO(("returning 0"));
	SSM_UPNP_TEST_DBG_FN_EXIT(0);

	return (0);
}


uint32_t Suite1_Init_Func(void)
{
	return (SuiteCommonInitFunc());
}

uint32_t Suite1_CleanUp_Func(void)
{
	return (SuiteCommonCleanUpFunc());
}

uint32_t Suite2_Init_Func(void)
{
	return (SuiteCommonInitFunc());
}

uint32_t Suite2_CleanUp_Func(void)
{
	return (SuiteCommonCleanUpFunc());
}


