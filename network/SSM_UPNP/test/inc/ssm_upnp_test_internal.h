/*****************************************************************************
 *	File name : ssm_upnp_test_internal.h
 *	Purpose	  : This file contains common declarations for MHSI Cunit.
 *
 *
 *****************************************************************************/

#ifndef __INC_SSM_UPNP_TEST_INTERNAL__
#define __INC_SSM_UPNP_TEST_INTERNAL__

#include <stdint.h>
#include <stdbool.h>
#include <CUnit.h>
/* ANSI */
#include "CUError.h"

#include "memman_api.h"
#include "ssm_upnp_private.h"
#include "ssm_upnp_test_debug.h"

#define CUNIT_SSM_UPNP_SUITE_REGISTER(cunit_suite_no,suite_num) snprintf((cunit_suite_no), sizeof(cunit_suite_no), "suite%d", (suite_num));

/* Function pointer declaration for test functions */
typedef void (*TEST_FUNCPTR)(void);

/* structure type to hold the test functions in the suite */
typedef struct
{
    const char* test_name;
    TEST_FUNCPTR test_func;
} TEST_FUNC_ENTRY;


void testcases_init(void);
void SSM_UPNP_TEST_DiagInit(void);

void Ssm_Upnp_Run_Tests(void);
void SSM_UPNP_Set_Result_Format(uint8_t* test_suite_no);
void SSM_UPNP_CUNIT_InitApplication(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to);
bool AddSsmUpnpTestSuite(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to);


/* suite declarations */
CU_ErrorCode CUNIT_Ssm_Upnp_Suite1(uint32_t suite_num);
CU_ErrorCode CUNIT_Ssm_Upnp_Suite2(uint32_t suite_num);
CU_ErrorCode CUNIT_Ssm_Upnp_Suite3(uint32_t suite_num);


/* suite init and clean-up declarations */
uint32_t SuiteCommonInitFunc(void);
uint32_t SuiteCommonCleanUpFunc(void);

uint32_t Suite1_Init_Func(void);
uint32_t Suite1_CleanUp_Func(void);

uint32_t Suite2_Init_Func(void);
uint32_t Suite2_CleanUp_Func(void);

#endif /*__INC_SSM_UPNP_TEST_INTERNAL__*/

