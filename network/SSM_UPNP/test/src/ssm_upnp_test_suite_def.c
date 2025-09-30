/*****************************************************************************
 *	File name : ssm_upnp_test_suite_def.c
 *	Purpose	  : This file contains suite definitions.
 *
 *
 *****************************************************************************/

/* ANSI */
#include <string.h>
#include <stdlib.h>

/* C-Unit */
#include "CUnit.h"

/* ssm_upnp test */
#include "ssm_upnp_test_internal.h"
#include "ssm_upnp_client.h"
#include "ssm_upnp_test_common.h"
#include "ssm_upnp_test_suite_upnp.h"
#include "ssm_upnp_test_suite_def.h"
#include "last_ssm_upnp_version.h"

static TEST_FUNC_ENTRY f_aSuiteUPNPTests[]  = SSM_UPNP_TESTS;
static TEST_FUNC_ENTRY f_aSuite2UPNPTests[] = SSM_UPNP_TESTS_SUITE_2;
static TEST_FUNC_ENTRY f_aSuite3UPNPTests[] = SSM_UPNP_TESTS_SUITE_3;


extern int SSM_test_suite_UPNP_Init(void);
extern int SSM_test_suite_UPNP_Cleanup(void);

static CU_pSuite f_pTestSuiteUPNP;

char * SSM_UPNP_GetVersion ( void );

void SSM_UPNP_TEST_NewVersion(void);

/*---------------------------------------------------------------------------------
 * CUNIT_SSM_UPNP_Suite1 for different API's
  *--------------------------------------------------------------------------------*/
CU_ErrorCode CUNIT_Ssm_Upnp_Suite1(uint32_t suite_num)
{
	CU_ErrorCode	error_code = CUE_SUCCESS;
    CU_pTest pTest = NULL;
    uint32_t i;
    char test_name[256];

	SSM_UPNP_TEST_DBG_FN_ENTRY("CUNIT_Ssm_Upnp_Suite1");

    f_pTestSuiteUPNP = CU_add_suite("[S0]: CUNIT_SSM_UPNP_Suite0", NULL, NULL);

    if (NULL == f_pTestSuiteUPNP)
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to add f_pTestSuiteServerUPNP"));

        CU_cleanup_registry();
        error_code = CU_get_error();
    }
    else
    {
        pTest = CU_add_test(f_pTestSuiteUPNP, "Suite0_Ssm_Upnp_TestCase_0 SSM UPNP New Version", SSM_UPNP_TEST_NewVersion );
        if(pTest == NULL)
        {
            SSM_UPNP_TEST_DBG_ERROR(("Failed to add f_aSuiteUPNPTests - Test 0"));
            CU_cleanup_registry();
            error_code = CU_get_error();
        }
        else
        {
            f_pTestSuiteUPNP = CU_add_suite("[S1]: CUNIT_SSM_UPNP_Suite1",
                        SSM_test_suite_UPNP_Init, SSM_test_suite_UPNP_Cleanup);

            if (NULL == f_pTestSuiteUPNP)
            {
                SSM_UPNP_TEST_DBG_ERROR(("Failed to add f_pTestSuiteServerUPNP"));

                CU_cleanup_registry();
                error_code = CU_get_error();
            }
            else
            {
                /* Add the tests to the suite */
                for(i=0U; i < (sizeof(f_aSuiteUPNPTests) / sizeof(TEST_FUNC_ENTRY)); i++)
                {
                    snprintf(test_name, 255, "Suite1_Ssm_Upnp_TestCase_%s", f_aSuiteUPNPTests[i].test_name);
                    pTest = CU_add_test(f_pTestSuiteUPNP,
                                        test_name,
                                        f_aSuiteUPNPTests[i].test_func);
                    if(pTest == NULL)
                    {
                        SSM_UPNP_TEST_DBG_ERROR(("Failed to add f_aSuiteUPNPTests - Test %d", i));
                        CU_cleanup_registry();
                        error_code = CU_get_error();
                        break;
                    }
                }
            }
        }
    }

	SSM_UPNP_TEST_DBG_INFO(("error_code:[%d]", error_code));
	SSM_UPNP_TEST_DBG_FN_EXIT(error_code);

	return (error_code);
}

/*---------------------------------------------------------------------------------
 * CUNIT_SSM_UPNP_Suite2
  *--------------------------------------------------------------------------------*/
CU_ErrorCode CUNIT_Ssm_Upnp_Suite2(uint32_t suite_num)
{
    CU_ErrorCode    error_code = CUE_SUCCESS;
    CU_pTest pTest = NULL;
    uint32_t i;
    char test_name[256];

    SSM_UPNP_TEST_DBG_FN_ENTRY("CUNIT_Ssm_Upnp_Suite2");

    f_pTestSuiteUPNP = CU_add_suite("[S2]: CUNIT_SSM_UPNP_Suite2", SSM_test_suite_UPNP_Init, SSM_test_suite_UPNP_Cleanup);

    if (NULL == f_pTestSuiteUPNP)
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to add f_pTestSuiteServerUPNP"));

        CU_cleanup_registry();
        error_code = CU_get_error();
    }
    else
    {
        /* Add the tests to the suite */
        for(i=0U; i < (sizeof(f_aSuite2UPNPTests) / sizeof(TEST_FUNC_ENTRY)); i++)
        {
            snprintf(test_name, 255, "Suite2_Ssm_Upnp_TestCase_%s", f_aSuite2UPNPTests[i].test_name);
            pTest = CU_add_test(f_pTestSuiteUPNP,
                    test_name,
                    f_aSuite2UPNPTests[i].test_func);
            if(pTest == NULL)
            {
                SSM_UPNP_TEST_DBG_ERROR(("Failed to add f_aSuite2UPNPTests - Test %d", i));
                CU_cleanup_registry();
                error_code = CU_get_error();
                break;
            }
        }
    }

    SSM_UPNP_TEST_DBG_INFO(("error_code:[%d]", error_code));
    SSM_UPNP_TEST_DBG_FN_EXIT(error_code);

    return (error_code);
}

/*---------------------------------------------------------------------------------
 * CUNIT_SSM_UPNP_Suite3
  *--------------------------------------------------------------------------------*/
CU_ErrorCode CUNIT_Ssm_Upnp_Suite3(uint32_t suite_num)
{
    CU_ErrorCode    error_code = CUE_SUCCESS;
    CU_pTest pTest = NULL;
    uint32_t i;
    char test_name[256];

    SSM_UPNP_TEST_DBG_FN_ENTRY("CUNIT_Ssm_Upnp_Suite3");

    f_pTestSuiteUPNP = CU_add_suite("[S2]: CUNIT_SSM_UPNP_Suite3", SSM_test_suite_UPNP_Init, SSM_test_suite_UPNP_Cleanup);

    if (NULL == f_pTestSuiteUPNP)
    {
        SSM_UPNP_TEST_DBG_ERROR(("Failed to add f_pTestSuiteServerUPNP"));

        CU_cleanup_registry();
        error_code = CU_get_error();
    }
    else
    {
        /* Add the tests to the suite */
        for(i=0U; i < (sizeof(f_aSuite3UPNPTests) / sizeof(TEST_FUNC_ENTRY)); i++)
        {
            snprintf(test_name, 255, "Suite3_Ssm_Upnp_TestCase_%s", f_aSuite3UPNPTests[i].test_name);
            pTest = CU_add_test(f_pTestSuiteUPNP,
                    test_name,
                    f_aSuite3UPNPTests[i].test_func);
            if(pTest == NULL)
            {
                SSM_UPNP_TEST_DBG_ERROR(("Failed to add f_aSuite3UPNPTests - Test %d", i));
                CU_cleanup_registry();
                error_code = CU_get_error();
                break;
            }
        }
    }

    SSM_UPNP_TEST_DBG_INFO(("error_code:[%d]", error_code));
    SSM_UPNP_TEST_DBG_FN_EXIT(error_code);

    return (error_code);
}

void SSM_UPNP_TEST_NewVersion(void)
{
    const char* current_version = SSM_UPNP_GetVersion();
    const char* last_version = SSM_UPNP_LAST_VERSION;
    char* end_ptr;
    uint32_t cur_v1 = 0U;
    uint32_t cur_v2 = 0U;
    uint32_t cur_v3 = 0U;
    uint32_t last_v1 = 0U;
    uint32_t last_v2 = 0U;
    uint32_t last_v3 = 0U;
    bool valid = true;

    cur_v1 = (uint32_t)strtol(current_version, &end_ptr, 10);
    if(end_ptr == current_version)
    {
        valid = false;
    }
    if(*end_ptr != '.')
    {
        valid = false;
    }
    if(valid)
    {
        end_ptr++;
        cur_v2 = (uint32_t)strtol((const char*)end_ptr, &end_ptr, 10);
        if(end_ptr == current_version)
        {
            valid = false;
        }
        if(*end_ptr != '.')
        {
            valid = false;
        }
        if(valid)
        {
            end_ptr++;
            cur_v3 = (uint32_t)strtol((const char*)end_ptr, &end_ptr, 10);
            if(end_ptr == current_version)
            {
                valid = false;
            }
            if(*end_ptr != '\0')
            {
                valid = false;
            }
        }
    }
    CU_ASSERT(valid);

    if(valid)
    {
        last_v1 = (uint32_t)strtol(last_version, &end_ptr, 10);
        if(end_ptr == current_version)
        {
            valid = false;
        }
        if(*end_ptr != '.')
        {
            valid = false;
        }
        if(valid)
        {
            end_ptr++;
            last_v2 = (uint32_t)strtol((const char*)end_ptr, &end_ptr, 10);
            if(end_ptr == current_version)
            {
                valid = false;
            }
            if(*end_ptr != '.')
            {
                valid = false;
            }
            if(valid)
            {
                end_ptr++;
                last_v3 = (uint32_t)strtol((const char*)end_ptr, &end_ptr, 10);
                if(end_ptr == current_version)
                {
                    valid = false;
                }
                if(*end_ptr != '\0')
                {
                    valid = false;
                }
            }
        }
        CU_ASSERT(valid);

        if(valid)
        {
            valid = false;
            if(cur_v1 > last_v1)
            {
                valid = true;
            }
            if((cur_v1 == last_v1) && (cur_v2 > last_v2))
            {
                valid = true;
            }
            if((cur_v1 == last_v1) && (cur_v2 == last_v2) && (cur_v3 > last_v3))
            {
                valid = true;
            }
            if(SSM_UPNP_FILES_CHANGED > 0)
            {
                CU_ASSERT(valid);
            }
        }
    }
}

