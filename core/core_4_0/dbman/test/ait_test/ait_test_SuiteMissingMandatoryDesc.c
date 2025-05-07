/*****************************************************************************
*  Copyright (c) 2010       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :AIT CUNIT
*  Task/Module Name    :AIT CUNIT Suite Missing Mandatory Desc Function Implementation
*  File Name           :ait_test_SuiteMssingMandatoryDesc.c
*  Author              :Tuttu Sunny
*  Originated          :29/04/2011
*
*  Description         :This file contains functions related SuiteInit.
*
******************************************************************************/
/* ANSI Includes */
#include <stdio.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

/* HDI includes */
#include "hditype.h"
#include "hdisectn.h"
#include "hdievent.h"
#include "hdifront.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "api_ait.h"

/* Intermodule includes */
#include "coredbg.h"

/* AIT Mock Includes */
#include "ait_test_internal.h"
#include "ait_mock.h"

/* C-Unit Includes */
#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "TestRun.h"

/* EXTERN VARIABLE DECLERATIONS */
extern OS_EVENT *g_ait_mock_cunit_sem;
extern UBYTE    g_table_ctrl_flags;
extern UBYTE    g_ait_mock_events; /* AIT MOCK Events Flags */


/* STATIC FUNCTION DECLERATIONS */
static int AIT_TEST_InitForSuiteMissingDesc(void);
static int AIT_TEST_CleanUpForSuiteMissingDesc(void);
static void AIT_TEST_Section_no_app_desc(void);
static void AIT_TEST_Section_no_app_name_desc(void);
static void AIT_TEST_Section_no_tp_desc(void);

/* GLOBAL FUNCTION IMPLEMENTATIONS */
/*****************************************************************************
* Function Name :  AIT_CUNIT_SuiteMissingDescriptors
*
* Description   :  This function configures the test case related to
*                  AIT Missing Mandatory Descriptors scenario's,
*                  and triggers the test case respective to this suite.
*
*                 [Test Cases]:
*                   1) [SuiteMissingDescriptors]: "Application Descriptor Absent".
*                   2) [SuiteMissingDescriptors]: "Application Name Descriptor Absent".
*                   3) [SuiteMissingDescriptors]: "Transport Protocol Descriptor Absent".
*
* Return        :  CU_ErrorCode - cunit error code
*
* Param[in]     :  suite_num - suite number
*
*****************************************************************************/
CU_ErrorCode AIT_CUNIT_SuiteMissingDescriptors(ULONG suite_num)
{
    CU_ErrorCode    error_code;

    suite_num = suite_num; /* pclint */
    /* test case for registering */
    CU_TestInfo test_err_sections[] =
        {
            { "[SuiteMissingDescriptors]:Application Descriptor Absent ",  AIT_TEST_Section_no_app_desc},
            { "[SuiteMissingDescriptors]:Application Name Descriptor Absent ",  AIT_TEST_Section_no_app_name_desc},
            { "[SuiteMissingDescriptors]:Transport Protocol Descriptor Absent ",  AIT_TEST_Section_no_tp_desc},
            CU_TEST_INFO_NULL
        };

    /* suite init and clean-up registering */
    CU_SuiteInfo suite_err_sections[] =
        {
            { "[SuiteMissingDescriptors]:Missing AIT Mandatory Descriptors ", AIT_TEST_InitForSuiteMissingDesc, AIT_TEST_CleanUpForSuiteMissingDesc, test_err_sections },
            CU_SUITE_INFO_NULL
        };

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_CUNIT_SuiteMissingDescriptors",
                "Register Suites.."));

    error_code = CU_register_suites(suite_err_sections);
    return (error_code);
}

/*****************************************************************************
 * Function Name :  AIT_TEST_InitForSuiteMissingDesc
 *
 * Description   :  This function initialize the suite, since initialization
 *                  is not required for this suite so simply return NULL
 *
 * Return        :  NULL
 *
 * Param         :  none
 *
 *****************************************************************************/
static int AIT_TEST_InitForSuiteMissingDesc(void)
{
    /* As CUnit doesn't support asserts in Init and Clean-up functions,
     * So Init and Clean-up functions have dummy functionality */

    return (0); /* returning NULL if no initialization for suite */
}

/*****************************************************************************
 * Function Name :  AIT_TEST_CleanUpForSuiteMissingDesc
 *
 * Description   :  This function clean up the suite, since clean up is not
 *                  required for this suite so simply return NULL
 *
 * Return        :  NULL
 *
 * Param         :  none
 *
 *****************************************************************************/
static int AIT_TEST_CleanUpForSuiteMissingDesc(void)
{
    /* As CUnit doesn't support asserts in Init and Clean-up functions,
     * So Init and Clean-up functions have dummy functionality */

    return (0); /* returning NULL if no clean-up for suite */
}

/*****************************************************************************
 * Function Name :  AIT_TEST_Section_no_app_desc
 *
 * Description   :  This function tests the AIT API's, if the Application Desc
 *                  is not present for an Application.
 *
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
static void AIT_TEST_Section_no_app_desc(void)
{
    STATUS     ait_api_status = NOT_OK;
    AIT_CUNIT_STATUS   ait_cunit_status = AIT_CUNIT_STATUS_OK;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    UBYTE sem_err = 0;

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_Section_no_app_desc",
                "Function Entry"));

    AIT_RESET_ALL(g_ait_mock_events);

    /* Send a PMT section which doesnot contains AIT information */
    if((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITHOUT_AIT_INFO)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_desc",
                    "AITMock_SendNewVersionPMT PMT_WITHOUT_AIT_INFO Failed"));
    }


    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Test for Enabling Application Type */
    if((ait_api_status != OK) ||
        ((ait_api_status = AIT_TEST_EnableApplicationType())!= OK))
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_desc",
                    "AIT_TEST_EnableApplicationType failed with status %d",
                    ait_api_status));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* wait for the AIT_ST_NOT_PRESENT_EV event posted to Mock App Manager */
    if(ait_api_status == OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_desc",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend until post(AIT_ST_NOT_PRESENT_EV) */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_app_desc",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_app_desc",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));
            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Check if the events are received or not */
    if((ait_api_status != OK ) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NOT_PRESENT_EV)))
    {
        ait_api_status = NOT_OK;
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_desc",
                    "Failed :- AIT_ST_NOT_PRESENT_EV Events not received !!!"));
    }

    AIT_RESET_ALL(g_ait_mock_events);

    AIT_SET_STATUS(g_table_ctrl_flags, NO_APP_DESC_AIT);
    /* Send a PMT section which contains AIT information */
    if((ait_api_status != OK )
        || ((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITH_AIT_INFO)) != OK))
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_desc",
                    "AITMock_SendNewVersionPMT PMT_WITH_AIT_INFO Failed"));
    }

    if(ait_api_status == OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_desc",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend until post(after some time so that AIT_ST_PRESENT_EV and AIT_ST_NEW_EV event is posted) */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_app_desc",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_app_desc",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));

            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Check if the events are received or not */
    if((ait_api_status != OK ) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_PRESENT_EV)) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NEW_EV)) )
    {
        ait_api_status = NOT_OK;
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_desc",
                    "Failed :- Events not received !!!"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if(ait_api_status == OK)
    {
        ait_api_status = AIT_TestAll_Interfaces_err();
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if((ait_api_status != OK ) ||
        (ait_api_status = APIAITDisableApplicationType(DVB_BROADCAST_APPLICATION,
                                                            xconnection)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_desc",
                    "APIAITDisableApplicationType Failed"));
    }
    else
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_desc",
                    "APIAITDisableApplicationType Success"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    AIT_RESET_STATUS(g_table_ctrl_flags, NO_APP_DESC_AIT);
    AIT_RESET_ALL(g_ait_mock_events);

    /* test case validation */
    if((ait_api_status == OK) &&
        (ait_cunit_status == AIT_CUNIT_STATUS_OK))
    {
        TEST_PASS("=== PASSED:AIT_TEST_Section_no_app_desc ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_desc",
                    "TEST_PASS !!!"));

    }
    else
    {
        TEST_FAIL("=== FAILED:AIT_TEST_Section_no_app_desc ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_desc",
                    "TEST_FAIL !!!"));

    }

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_Section_no_app_desc",
                "TEST COMPLETED !!!"));

}

/*****************************************************************************
 * Function Name :  AIT_TEST_Section_no_app_name_desc
 *
 * Description   :  This function tests the AIT API's, if the Application Name Desc
 *                  is not present for an Application.
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
static void AIT_TEST_Section_no_app_name_desc(void)
{
    STATUS     ait_api_status = NOT_OK;
    AIT_CUNIT_STATUS   ait_cunit_status = AIT_CUNIT_STATUS_OK;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    UBYTE sem_err = 0;

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_Section_no_app_name_desc",
                "Function Entry"));

    AIT_RESET_ALL(g_ait_mock_events);

    /* Send a PMT section which doesnot contains AIT information */
    if((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITHOUT_AIT_INFO)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_name_desc",
                    "AITMock_SendNewVersionPMT PMT_WITHOUT_AIT_INFO Failed"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Test for Enabling Application Type */
    if((ait_api_status != OK) ||
        ((ait_api_status = AIT_TEST_EnableApplicationType())!= OK))
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_name_desc",
                    "AIT_TEST_EnableApplicationType failed with status %d",
                    ait_api_status));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* wait for the AIT_ST_NOT_PRESENT_EV event posted to Mock App Manager */
    if(ait_api_status == OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_name_desc",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend until post(AIT_ST_NOT_PRESENT_EV) */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_app_name_desc",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_app_name_desc",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));
            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Check if the events are received or not */
    if((ait_api_status != OK ) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NOT_PRESENT_EV)))
    {
        ait_api_status = NOT_OK;
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_name_desc",
                    "Failed :- AIT_ST_NOT_PRESENT_EV Events not received !!!"));
    }

    AIT_RESET_ALL(g_ait_mock_events);

    AIT_SET_STATUS(g_table_ctrl_flags, NO_APP_NAME_DESC_AIT);
    /* Send a PMT section which contains AIT information */
    if((ait_api_status != OK )
        || ((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITH_AIT_INFO)) != OK))
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_name_desc",
                    "AITMock_SendNewVersionPMT PMT_WITH_AIT_INFO Failed"));
    }

    if(ait_api_status == OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_name_desc",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend until post(after some time so that AIT_ST_PRESENT_EV and AIT_ST_NEW_EV event is posted) */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_app_name_desc",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_app_name_desc",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));

            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Check if the events are received or not */
    if((ait_api_status != OK ) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_PRESENT_EV)) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NEW_EV)) )
    {
        ait_api_status = NOT_OK;
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_name_desc",
                    "Failed :- Events not received !!!"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if(ait_api_status == OK)
    {
        ait_api_status = AIT_TestAll_Interfaces_err();
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if((ait_api_status != OK ) ||
        (ait_api_status = APIAITDisableApplicationType(DVB_BROADCAST_APPLICATION,
                                                            xconnection)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_name_desc",
                    "APIAITDisableApplicationType Failed"));
    }
    else
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_name_desc",
                    "APIAITDisableApplicationType Success"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    AIT_RESET_STATUS(g_table_ctrl_flags, NO_APP_NAME_DESC_AIT);
    AIT_RESET_ALL(g_ait_mock_events);

    /* test case validation */
    if((ait_api_status == OK) &&
        (ait_cunit_status == AIT_CUNIT_STATUS_OK))
    {
        TEST_PASS("=== PASSED:AIT_TEST_Section_no_app_name_desc ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_name_desc",
                    "TEST_PASS !!!"));

    }
    else
    {
        TEST_FAIL("=== FAILED:AIT_TEST_Section_no_app_name_desc ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_app_name_desc",
                    "TEST_FAIL !!!"));

    }

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_Section_no_app_name_desc",
                "TEST COMPLETED !!!"));

}


/*****************************************************************************
 * Function Name :  AIT_TEST_Section_no_tp_desc
 *
 * Description   :  This function tests the AIT API's, if the Transport Protocol Desc
 *                  is not present for an Application.
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
static void AIT_TEST_Section_no_tp_desc(void)
{
    STATUS     ait_api_status = NOT_OK;
    AIT_CUNIT_STATUS   ait_cunit_status = AIT_CUNIT_STATUS_OK;
    XCONNECTION xconnection = XCONNECTION_INVALID;
    UBYTE sem_err = 0;

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_Section_no_tp_desc",
                "Function Entry"));

    AIT_RESET_ALL(g_ait_mock_events);

    /* Send a PMT section which doesnot contains AIT information */
    if((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITHOUT_AIT_INFO)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_tp_desc",
                    "AITMock_SendNewVersionPMT PMT_WITHOUT_AIT_INFO Failed"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Test for Enabling Application Type */
    if((ait_api_status != OK) ||
        ((ait_api_status = AIT_TEST_EnableApplicationType())!= OK))
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_tp_desc",
                    "AIT_TEST_EnableApplicationType failed with status %d",
                    ait_api_status));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* wait for the AIT_ST_NOT_PRESENT_EV event posted to Mock App Manager */
    if(ait_api_status == OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_tp_desc",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend until post(AIT_ST_NOT_PRESENT_EV) */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_tp_desc",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_tp_desc",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));
            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Check if the events are received or not */
    if((ait_api_status != OK ) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NOT_PRESENT_EV)))
    {
        ait_api_status = NOT_OK;
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_tp_desc",
                    "Failed :- AIT_ST_NOT_PRESENT_EV Events not received !!!"));
    }

    AIT_RESET_ALL(g_ait_mock_events);

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    AIT_SET_STATUS(g_table_ctrl_flags, NO_TP_DESC_AIT);
    /* Send a PMT section which contains AIT information */
    if((ait_api_status != OK )
        || ((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITH_AIT_INFO)) != OK))
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_tp_desc",
                    "AITMock_SendNewVersionPMT PMT_WITH_AIT_INFO Failed"));
    }

    if(ait_api_status == OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_tp_desc",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend until post(after some time so that AIT_ST_PRESENT_EV and AIT_ST_NEW_EV event is posted) */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_tp_desc",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_Section_no_tp_desc",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));

            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Check if the events are received or not */
    if((ait_api_status != OK ) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_PRESENT_EV)) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NEW_EV)) )
    {
        ait_api_status = NOT_OK;
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_tp_desc",
                    "Failed :- Events not received !!!"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if(ait_api_status == OK)
    {
        ait_api_status = AIT_TestAll_Interfaces_err();
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if((ait_api_status != OK ) ||
        (ait_api_status = APIAITDisableApplicationType(DVB_BROADCAST_APPLICATION,
                                                            xconnection)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_tp_desc",
                    "APIAITDisableApplicationType Failed"));
    }
    else
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_tp_desc",
                    "APIAITDisableApplicationType Success"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    AIT_RESET_STATUS(g_table_ctrl_flags, NO_TP_DESC_AIT);
    AIT_RESET_ALL(g_ait_mock_events);

    /* test case validation */
    if((ait_api_status == OK) &&
        (ait_cunit_status == AIT_CUNIT_STATUS_OK))
    {
        TEST_PASS("=== PASSED:AIT_TEST_Section_no_tp_desc ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_tp_desc",
                    "TEST_PASS !!!"));

    }
    else
    {
        TEST_FAIL("=== FAILED:AIT_TEST_Section_no_tp_desc ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_Section_no_tp_desc",
                    "TEST_FAIL !!!"));

    }

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_Section_no_tp_desc",
                "TEST COMPLETED !!!"));

}

