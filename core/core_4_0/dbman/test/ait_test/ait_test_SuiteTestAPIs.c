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
*  Task/Module Name    :AIT CUNIT Suite Test API Function Implementation
*  File Name           :ait_test_SuiteTestAPIs.c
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
#include "apisvm.h"
#include "apixdbg.h"
#include "api_ait.h"


/* Intermodule includes */
#include "database.h"
#include "ca_core.h"
#include "svmevent.h"
#include "xt_t048.h"
#include "database.h"
#include "xconn.h"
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
extern UBYTE    g_ait_mock_events; /* AIT MOCK Events Flags */


/* STATIC FUNCTION DECLERATIONS */
static int AIT_TEST_InitForSuiteCheckAPI(void);
static int AIT_TEST_CleanUpForSuiteCheckAPI(void);
static void AIT_TEST_API_Set1(void);
static void AIT_TEST_API_Set2(void);
static void AIT_TEST_API_Set3(void);

/* GLOBAL FUNCTION IMPLEMENTATIONS */

/*****************************************************************************
* Function Name :  AIT_CUNIT_SuiteCheckAPIs
*
* Description   :      This function configures the test case related to
*                      AIT API's Query scenario and triggers the test case
*                      respective to this suite.
*
*                      [Test Cases]:
*                        1) [SuiteTestAPIs]: "Test Set1 API's".
*                        2) [SuiteTestAPIs]: "Test Set2 API's".
*                        3) [SuiteTestAPIs]: "Test Set3 API's".
*
* Return        :  CU_ErrorCode - cunit error code
*
* Param[in]     :  suite_num - suite number
*
*****************************************************************************/
CU_ErrorCode AIT_CUNIT_SuiteCheckAPIs(ULONG suite_num)
{
    CU_ErrorCode    error_code;

    suite_num = suite_num; /* pclint */
    /* test case for registering */
    CU_TestInfo test_check_apis[] =
        {
            { "[SuiteTestAPIs]:Test Set1 API's ",  AIT_TEST_API_Set1},
            { "[SuiteTestAPIs]:Test Set2 API's ",  AIT_TEST_API_Set2},
            { "[SuiteTestAPIs]:Test Set3 API's ",  AIT_TEST_API_Set3},
            CU_TEST_INFO_NULL
        };

    /* suite init and clean-up registering */
    CU_SuiteInfo suite_check_apis[] =
        {
            { "[SuiteTestAPIs]:Testing API's ", AIT_TEST_InitForSuiteCheckAPI, AIT_TEST_CleanUpForSuiteCheckAPI, test_check_apis },
            CU_SUITE_INFO_NULL
        };

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_CUNIT_SuiteCheckAPIs",
                "Register Suites.."));

    error_code = CU_register_suites(suite_check_apis);
    return (error_code);
}

/*****************************************************************************
 * Function Name :  AIT_TEST_InitForSuiteCheckAPI
 *
 * Description   :  This function initialize the suite, since initialization
 *                  is not required for this suite so simply return NULL
 *
 * Return        :  NULL
 *
 * Param         :  none
 *
 *****************************************************************************/
static int AIT_TEST_InitForSuiteCheckAPI(void)
{
    /* As CUnit doesn't support asserts in Init and Clean-up functions,
     * So Init and Clean-up functions have dummy functionality */

    return (0); /* returning NULL if no initialization for suite */
}

/*****************************************************************************
 * Function Name :  AIT_TEST_CleanUpForSuiteCheckAPI
 *
 * Description   :  This function clean up the suite, since clean up is not
 *                  required for this suite so simply return NULL
 *
 * Return        :  NULL
 *
 * Param         :  none
 *
 *****************************************************************************/
static int AIT_TEST_CleanUpForSuiteCheckAPI(void)
{
    /* As CUnit doesn't support asserts in Init and Clean-up functions,
     * So Init and Clean-up functions have dummy functionality */

    return (0); /* returning NULL if no clean-up for suite */
}

/*****************************************************************************
 * Function Name :  AIT_TEST_API_Set1
 *
 * Description   :  This function tests the basic set of AIT API's
 *
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
static void AIT_TEST_API_Set1(void)
{
    STATUS     ait_api_status = NOT_OK;
    AIT_CUNIT_STATUS   ait_cunit_status = AIT_CUNIT_STATUS_OK;
    XCONNECTION xconnection ;
    UBYTE sem_err = 0, counter = 2;

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_ReturnStatus_Set1",
                "Function Entry"));

    AIT_RESET_ALL(g_ait_mock_events);

    /* Send a PMT section which doesnot contains AIT information */
    if((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITHOUT_AIT_INFO)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_ReturnStatus_Set1",
                    "AITMock_SendNewVersionPMT PMT_WITHOUT_AIT_INFO Failed"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Test for Enabling Application Type */

    xconnection = XCGetLiveXconnectionValue();

    /* Enable/Set an Application Type from the Application Layer */
    ait_api_status = APIAITEnableApplicationType(DVB_INVALID_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITEnableApplicationType(DVB_INVALID_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITEnableApplicationType(DVB_HTML_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Adding Same App type again */
    ait_api_status = APIAITEnableApplicationType(DVB_HTML_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITEnableApplicationType(DVB_BROADCAST_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);


    /* wait for the AIT_ST_NOT_PRESENT_EV event posted 2 times to Mock App Manager */
    if(ait_api_status == OK)
    {
        while(counter)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_ReturnStatus_Set1",
                        "SEM WAIT g_ait_mock_cunit_sem"));

            /* Semaphore pend until post(AIT_ST_NOT_PRESENT_EV) */
            OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
            if(sem_err == OS_NO_ERR)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_TEST_ReturnStatus_Set1",
                            "SEM GOT g_ait_mock_cunit_sem"));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_TEST_ReturnStatus_Set1",
                            "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                            sem_err));
                ait_api_status = NOT_OK;
                ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
            }
            counter--;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    AIT_RESET_ALL(g_ait_mock_events);
    /* Send a PMT section which contains AIT information */
    if((ait_api_status != OK )
        || ((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITH_AIT_INFO)) != OK))
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_ReturnStatus_Set1",
                    "AITMock_SendNewVersionPMT PMT_WITH_AIT_INFO Failed"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if(ait_api_status == OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_ReturnStatus_Set1",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend for event AIT_ST_PRESENT_EV and AIT_ST_NEW_EV event is posted) */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_ReturnStatus_Set1",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_ReturnStatus_Set1",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));

            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_ReturnStatus_Set1",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend for event AIT_ST_NOT_PRESENT_EV */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_ReturnStatus_Set1",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_ReturnStatus_Set1",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));

            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Check if the events are received or not */
    if((ait_api_status != OK ) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NOT_PRESENT_EV)) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_PRESENT_EV)) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NEW_EV)) )
    {
        ait_api_status = NOT_OK;
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_ReturnStatus_Set1",
                    "Failed :- Events not received !!!"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    if(ait_api_status == OK)
    {
        ait_api_status = AIT_Test_Interfaces_Set1();
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITDisableApplicationType(DVB_INVALID_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITDisableApplicationType(DVB_ALL_APPLICATIONS,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* Disable a service which is not enabled */
    ait_api_status = APIAITDisableApplicationType(DVB_J_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_SERVICE_NOT_DISABLED);

    ait_api_status = APIAITDisableApplicationType(DVB_HTML_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITDisableApplicationType(DVB_BROADCAST_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITDisableApplicationType(DVB_BROADCAST_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_SERVICE_NOT_DISABLED);

    AIT_RESET_ALL(g_ait_mock_events);

    /* test case validation */
    if((ait_api_status != OK) &&
        (ait_cunit_status == AIT_CUNIT_STATUS_OK))
    {
        TEST_PASS("=== PASSED:AIT_TEST_ReturnStatus_Set1 ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_ReturnStatus_Set1",
                    "TEST_PASS !!!"));

    }
    else
    {
        TEST_FAIL("=== FAILED:AIT_TEST_ReturnStatus_Set1 ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_ReturnStatus_Set1",
                    "TEST_FAIL !!!"));

    }

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_ReturnStatus_Set1",
                "TEST COMPLETED !!!"));

}
/*****************************************************************************
 * Function Name :  AIT_TEST_API_Set2
 *
 * Description   :  This function tests the HBBTV supported descriptor AIT API's
 *
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
static void AIT_TEST_API_Set2(void)
{
    STATUS     ait_api_status = NOT_OK;
    AIT_CUNIT_STATUS   ait_cunit_status = AIT_CUNIT_STATUS_OK;
    XCONNECTION xconnection;
    UBYTE sem_err = 0;
    UBYTE counter = 2;

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_API_Set2",
                "Function Entry"));

    AIT_RESET_ALL(g_ait_mock_events);

    /* Send a PMT section which doesnot contains AIT information */
    if((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITHOUT_AIT_INFO)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set2",
                    "AITMock_SendNewVersionPMT PMT_WITHOUT_AIT_INFO Failed"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Test for Enabling Application Type */

    xconnection = XCGetLiveXconnectionValue();

    /* Enable/Set an Application Type from the Application Layer */
    ait_api_status = APIAITEnableApplicationType(DVB_INVALID_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITEnableApplicationType(DVB_INVALID_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITEnableApplicationType(DVB_HTML_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Adding Same App type again */
    ait_api_status = APIAITEnableApplicationType(DVB_HTML_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITEnableApplicationType(DVB_BROADCAST_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);


    /* wait for the AIT_ST_NOT_PRESENT_EV event posted 2 times to Mock App Manager */
    if(ait_api_status == OK)
    {
        while(counter)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_API_Set2",
                        "SEM WAIT g_ait_mock_cunit_sem"));

            /* Semaphore pend until post(AIT_ST_NOT_PRESENT_EV) */
            OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
            if(sem_err == OS_NO_ERR)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_TEST_API_Set2",
                            "SEM GOT g_ait_mock_cunit_sem"));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_TEST_API_Set2",
                            "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                            sem_err));
                ait_api_status = NOT_OK;
                ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
            }
            counter--;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    AIT_RESET_ALL(g_ait_mock_events);
    /* Send a PMT section which contains AIT information */
    if((ait_api_status != OK )
        || ((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITH_AIT_INFO)) != OK))
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set2",
                    "AITMock_SendNewVersionPMT PMT_WITH_AIT_INFO Failed"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if(ait_api_status == OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set2",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend for event AIT_ST_PRESENT_EV and AIT_ST_NEW_EV event is posted) */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_API_Set2",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_API_Set2",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));

            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set2",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend for event AIT_ST_NOT_PRESENT_EV */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_API_Set2",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_API_Set2",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));

            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Check if the events are received or not */
    if((ait_api_status != OK ) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NOT_PRESENT_EV)) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_PRESENT_EV)) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NEW_EV)) )
    {
        ait_api_status = NOT_OK;
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set2",
                    "Failed :- Events not received !!!"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    if(ait_api_status == OK)
    {
        ait_api_status = AIT_Test_Interfaces_Set2();
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITDisableApplicationType(DVB_INVALID_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITDisableApplicationType(DVB_ALL_APPLICATIONS,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* Disable a service which is not enabled */
    ait_api_status = APIAITDisableApplicationType(DVB_J_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_SERVICE_NOT_DISABLED);

    ait_api_status = APIAITDisableApplicationType(DVB_HTML_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITDisableApplicationType(DVB_BROADCAST_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITDisableApplicationType(DVB_BROADCAST_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_SERVICE_NOT_DISABLED);

    AIT_RESET_ALL(g_ait_mock_events);

    /* test case validation */
    if((ait_api_status != OK) &&
        (ait_cunit_status == AIT_CUNIT_STATUS_OK))
    {
        TEST_PASS("=== PASSED:AIT_TEST_API_Set2 ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set2",
                    "TEST_PASS !!!"));

    }
    else
    {
        TEST_FAIL("=== FAILED:AIT_TEST_API_Set2 ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set2",
                    "TEST_FAIL !!!"));

    }

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_API_Set2",
                "TEST COMPLETED !!!"));

}

/*****************************************************************************
 * Function Name :  AIT_TEST_API_Set3
 *
 * Description   :  This function tests the HBBTV nonsupported descriptor AIT API's
 *
 *
 * Return        :  none
 *
 * Param         :  none
 *
 *****************************************************************************/
static void AIT_TEST_API_Set3(void)
{
    STATUS     ait_api_status = NOT_OK;
    AIT_CUNIT_STATUS   ait_cunit_status = AIT_CUNIT_STATUS_OK;
    XCONNECTION xconnection;
    UBYTE sem_err = 0;
    UBYTE counter = 2;

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_API_Set3",
                "Function Entry"));

    AIT_RESET_ALL(g_ait_mock_events);

    /* Send a PMT section which doesnot contains AIT information */
    if((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITHOUT_AIT_INFO)) != OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set3",
                    "AITMock_SendNewVersionPMT PMT_WITHOUT_AIT_INFO Failed"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Test for Enabling Application Type */

    xconnection = XCGetLiveXconnectionValue();

    /* Enable/Set an Application Type from the Application Layer */
    ait_api_status = APIAITEnableApplicationType(DVB_INVALID_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITEnableApplicationType(DVB_INVALID_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITEnableApplicationType(DVB_HTML_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    /* Adding Same App type again */
    ait_api_status = APIAITEnableApplicationType(DVB_HTML_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITEnableApplicationType(DVB_BROADCAST_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);


    /* wait for the AIT_ST_NOT_PRESENT_EV event posted 2 times to Mock App Manager */
    if(ait_api_status == OK)
    {
        while(counter)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_API_Set3",
                        "SEM WAIT g_ait_mock_cunit_sem"));

            /* Semaphore pend until post(AIT_ST_NOT_PRESENT_EV) */
            OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
            if(sem_err == OS_NO_ERR)
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_TEST_API_Set3",
                            "SEM GOT g_ait_mock_cunit_sem"));
            }
            else
            {
                AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                            INS_FILE_LINE,
                            "AIT_TEST_API_Set3",
                            "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                            sem_err));
                ait_api_status = NOT_OK;
                ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
            }
            counter--;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    AIT_RESET_ALL(g_ait_mock_events);
    /* Send a PMT section which contains AIT information */
    if((ait_api_status != OK )
        || ((ait_api_status = AITMock_SendNewVersionPMT(PMT_WITH_AIT_INFO)) != OK))
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set3",
                    "AITMock_SendNewVersionPMT PMT_WITH_AIT_INFO Failed"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    if(ait_api_status == OK)
    {
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set3",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend for event AIT_ST_PRESENT_EV and AIT_ST_NEW_EV event is posted) */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_API_Set3",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_API_Set3",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));

            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set3",
                    "SEM WAIT g_ait_mock_cunit_sem"));

        /* Semaphore pend for event AIT_ST_NOT_PRESENT_EV */
        OSSemPend(g_ait_mock_cunit_sem, AIT_CUNIT_EV_TIMEOUT, &sem_err);
        if(sem_err == OS_NO_ERR)
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_API_Set3",
                        "SEM GOT g_ait_mock_cunit_sem"));
        }
        else
        {
            AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                        INS_FILE_LINE,
                        "AIT_TEST_API_Set3",
                        "SEM GET g_ait_mock_cunit_sem Failed with err = %d",
                        sem_err));

            ait_api_status = NOT_OK;
            ait_cunit_status = AIT_CUNIT_STATUS_NOT_OK;
        }
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);
    /* Check if the events are received or not */
    if((ait_api_status != OK ) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NOT_PRESENT_EV)) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_PRESENT_EV)) ||
        (!AIT_STATUS_SET(g_ait_mock_events, AIT_ST_NEW_EV)) )
    {
        ait_api_status = NOT_OK;
        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set3",
                    "Failed :- Events not received !!!"));
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    if(ait_api_status == OK)
    {
        ait_api_status = AIT_Test_Interfaces_Set3();
    }

    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITDisableApplicationType(DVB_INVALID_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    ait_api_status = APIAITDisableApplicationType(DVB_ALL_APPLICATIONS,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, ILLEGAL_PARAMETER);

    /* Disable a service which is not enabled */
    ait_api_status = APIAITDisableApplicationType(DVB_J_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_SERVICE_NOT_DISABLED);

    ait_api_status = APIAITDisableApplicationType(DVB_HTML_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITDisableApplicationType(DVB_BROADCAST_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, OK);

    ait_api_status = APIAITDisableApplicationType(DVB_BROADCAST_APPLICATION,
                                                      xconnection);
    TEST_ASSERT_EQUAL(ait_api_status, AIT_SERVICE_NOT_DISABLED);

    AIT_RESET_ALL(g_ait_mock_events);

    /* test case validation */
    if((ait_api_status != OK) &&
        (ait_cunit_status == AIT_CUNIT_STATUS_OK))
    {
        TEST_PASS("=== PASSED:AIT_TEST_API_Set3 ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set3",
                    "TEST_PASS !!!"));

    }
    else
    {
        TEST_FAIL("=== FAILED:AIT_TEST_API_Set3 ===");

        AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                    INS_FILE_LINE,
                    "AIT_TEST_API_Set3",
                    "TEST_FAIL !!!"));

    }

    AIT_CUNIT_DBG((CORE_SEVERITY_NONE,
                INS_FILE_LINE,
                "AIT_TEST_API_Set3",
                "TEST COMPLETED !!!"));

}

