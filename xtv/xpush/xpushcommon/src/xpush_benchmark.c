/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: 

\*****************************************************************************/

#ifndef XPUSH_CONFIG_DEBUG_ON	
#error "xpush benchmark is a debug only module"
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include "xdebug_ng.h" 

/* project include files */
#include "xpushcommon_common.h"
#include "xpush_benchmark.h"
#include "xsignup.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XPSH)

#define XPUSH_TESTS_START_RANGE	1

typedef enum _XPUSH_TEST_ID
{
	E_XPUSH_TEST_ID_PRINT_TESTS = XPUSH_TESTS_START_RANGE,
    E_XPUSH_TEST_ID_PRINT_IS_SIGNUP_ALLOWED,
    E_XPUSH_TEST_ID_CONTROL_SIGNUP,

	E_XPUSH_TEST_ID_LAST
} XPUSH_TEST_ID;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static const char *TestNames[] = {
	"E_XPUSH_TEST_ID_PRINT_TESTS",
    "E_XPUSH_TEST_ID_PRINT_IS_SIGNUP_ALLOWED",
    "E_XPUSH_TEST_ID_CONTROL_SIGNUP",
};

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static XBOOL IsSignupAllowed = XTRUE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void PrintTests(void);
PRVFUNC void XSIGNUP_Test_is_signup_allowed(void);
PRVFUNC void XSIGNUP_Test_Control_Signup(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
PUBFUNC void XPUSH_BENCHMARK_RunTest(_in_ unsigned long test_id)
{
	XDEBUG_DEFINE_FUNC(XPUSH_BENCHMARK_RunTest)

	if ( (test_id >= XPUSH_TESTS_START_RANGE) && (test_id < E_XPUSH_TEST_ID_LAST) )
	{
		XDEBUG_LOW_REPORT_2(0u, "[%d] %s", test_id, TestNames[test_id-XPUSH_TESTS_START_RANGE]);
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u, "[%d] out of range", test_id);
	}

	switch (test_id)
	{
		case E_XPUSH_TEST_ID_PRINT_TESTS:
			PrintTests();
			break;
		case E_XPUSH_TEST_ID_PRINT_IS_SIGNUP_ALLOWED:
			XSIGNUP_Test_is_signup_allowed();
			break;

		case E_XPUSH_TEST_ID_CONTROL_SIGNUP:
			XSIGNUP_Test_Control_Signup();
			break;

		default :
			XDEBUG_LOW_REPORT_1(0u, "[%d]Not Implemented - Do Nothing", test_id);
			break;
	}
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief 
    @return None
*/
PRVFUNC void PrintTests(void)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PrintTests)

	int i;

	XDEBUG_LOW_REPORT_0(XDEBUG_RAW_MSG_FLAG, "PrintTests:\n");
	for (i = XPUSH_TESTS_START_RANGE; i<E_XPUSH_TEST_ID_LAST; i++)
	{
		XDEBUG_LOW_REPORT_2(XDEBUG_RAW_MSG_FLAG, "\t%2d - %s\n", i, TestNames[i-XPUSH_TESTS_START_RANGE]);
	}
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XSIGNUP_Test_is_signup_allowed(void)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_Test_is_signup_allowed)

	XDEBUG_LOW_REPORT_1(0u, "IsSignupAllowed = %d", IsSignupAllowed);
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XSIGNUP_Test_Control_Signup(void)
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_Test_Control_Signup)

	XSIGNUP_LIST_HANDLE test_signup_list_handle;
	if (IsSignupAllowed)
	{
		IsSignupAllowed = XFALSE;
		XSIGNUP_Open(&test_signup_list_handle, (XSTRING)"XDEBUG");
		XSIGNUP_DeleteAll(test_signup_list_handle);
		XSIGNUP_Close(test_signup_list_handle);
		XDEBUG_ERROR_0(0u, "XPUSH is now disabled!!");
	}
	else
	{
		IsSignupAllowed = XTRUE;
		XDEBUG_ERROR_0(0u, "XPUSH is now enabled. Pull out and re-insert your SC in order to re-register!!");
	}
}

