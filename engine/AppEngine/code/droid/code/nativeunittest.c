/******************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*
*  Project Name        :  Droid support for native
*  File Name           :  NativeUnitTest.c
*  Author              :  ashwinn
*  Originated          :
*
*  Description         :

******************************************************************************/

#include "type.h"
#include "apitype.h"
#include "applog.h"

#include <apievent.h>
#include <droidapi.h>
#include "nativeunittest.h"
#include "droidqtest.h"
#ifdef FEATURE_GIRGIT_MANAGER
#include "gimtypes.h"
#ifdef FEATURE_GiM_UNIT_TEST
#include "gimunittest.h"
#endif
#endif

/*CQ:ULive01459795 : Clone of ULive00894157 - Ad's DROID test case removed temporary for compilation issue */
#if 0
#ifdef FEATURE_EPG_ADS
#include "dltypes.h"
#include "dlunittest.h"
#endif
#endif

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/*API to execute droid SHIM testcases*/
#ifdef ENABLE_ANDROID_DROID_SETUP
extern STATUS  Execute_SHIM_TestCase(ULONG testcase_id);
#endif /*ENABLE_ANDROID_DROID_SETUP*/

static void NotifyToEngine(ULONG testcaseID, STATUS testcaseStatus);


/*The calllback object for the notification */
static NativeTestCaseStatusClBk
    f_notify_testcase_status_handler = NULL;

/* Function to start the testcase */
STATUS ENGAPINativeUnitTest_ExecuteTestCase(_in_ ULONG testcase_id, DROID_PARAM *droid_param, UBYTE size)
{
    STATUS status = ERROR;

   /* int loop_index = 0;

    void *data[15] = {0};

    if ( droid_param != NULL)
    {
    	for ( loop_index = 0; loop_index < size; loop_index++ )
    	{
    		data[loop_index] = &droid_param[loop_index].value;
    	}
    }   */

    EPGE_ENTRY_DBG(("ENGAPINativeUnitTest_ExecuteTestCase"));

    if ((testcase_id >= APPENGINE_TESTCASE_START_ID) && (testcase_id <= APPENGINE_TESTCASE_END_ID))
    {
        /* Execute_AppEngine_TestCase() */
        status = DroidQTestNotifyStartTest();
        EPGE_DBG(("DroidQTestNotifyStartTest exit with status:%d",status));
    }
    else if ((testcase_id >= GIM_TESTCASE_START_ID) && (testcase_id <= GIM_TESTCASE_END_ID))
    {
#ifdef FEATURE_GiM_UNIT_TEST
        status = Execute_GiM_TestCase(testcase_id);
#endif
    }
    else if ((testcase_id >= CORE_TEST_CASE_START_ID) && (testcase_id <= CORE_TEST_CASE_END_ID))
    {
        status = DROID_API_Execute_TestSuite(testcase_id, NULL, 0);
    }
    else if ((testcase_id >= SHIM_TEST_CASE_START_ID) && (testcase_id <= SHIM_TEST_CASE_END_ID))
    {
    #ifdef ENABLE_ANDROID_DROID_SETUP
        status = Execute_SHIM_TestCase(testcase_id);
    #endif /*ENABLE_ANDROID_DROID_SETUP*/
    }
	else if((testcase_id >= DL_TEST_CASE_START_ID) && (testcase_id <= DL_TEST_CASE_END_ID))
	{
		EPGE_ERROR_DBG(("ENGAPINativeUnitTest_ExecuteTestCase : testcase_id = %d",testcase_id));
/*CQ:ULive00894157 - Ad's DROID test case removed temporary for development purpose*/
#if 0
#ifdef FEATURE_EPG_ADS
			status = DROID_AD_Execute_TestSuite(testcase_id);
#endif
#endif /* NEVER */
	}
#ifndef STB_ZAPPER
    /* XTV DROID Unit testcase have to be updated based on new/current interface */
#ifdef ENABLE_XTV_DROID_TEST_SUITE
	else if ((testcase_id >=XTV_TEST_CASE_START_ID ) && (testcase_id <= XTV_TEST_CASE_END_ID))
    {
        status = DROID_API_Execute_XTVTestSuite(testcase_id);
    }
#endif /* ENABLE_XTV_DROID_TEST_SUITE */
#endif
    else
    {
        EPGE_DBG(("This Range of testcase is not supported"));
    }

    EPGE_EXIT_DBG(("ENGAPINativeUnitTest_ExecuteTestCase"));

    return status;
}

/* Function to stop the testcase */
void ENGAPINativeUnitTest_StopTestCase(_in_ ULONG testcase_id)
{
    EPGE_ENTRY_DBG(("ENGAPINativeUnitTest_StopTestCase"));
    if ((testcase_id >= APPENGINE_TESTCASE_START_ID) && (testcase_id <= APPENGINE_TESTCASE_END_ID))
    {
        /* Uninit_AppEngine_TestCase() */
    }
    else if ((testcase_id >= GIM_TESTCASE_START_ID) && (testcase_id <= GIM_TESTCASE_END_ID))
    {
        /* Uninit_GIM_TestCase() */
    }
    else if ((testcase_id >= CORE_TEST_CASE_START_ID) && (testcase_id <= CORE_TEST_CASE_END_ID))
    {
        /* Uninit_CORE_TestCase() */
    }
    if ((testcase_id >= SHIM_TEST_CASE_START_ID) && (testcase_id <= SHIM_TEST_CASE_END_ID))
    {
        /* Uninit_SHIM_TestCase() */
    }
	if ((testcase_id >= DL_TEST_CASE_START_ID) && (testcase_id <= DL_TEST_CASE_END_ID))
    {
        /* Uninit_DL_TestCase() */
    }
    else
    {
        EPGE_DBG(("This Range of testcase is not supported"));
    }
    EPGE_EXIT_DBG(("ENGAPINativeUnitTest_StopTestCase"));
}

/* Register the Test Case Status Handler */

void ENGAPINativeUnitTest_TestCaseStatusRegisterHandler(_in_ NativeTestCaseStatusClBk clbkFunc)
{
    EPGE_ENTRY_DBG(("ENGAPINativeUnitTest_TestCaseStatusRegisterHandler"));
    EPGE_DBG(("ENGAPINativeUnitTest_TestCaseStatusRegisterHandler Registered"));

    f_notify_testcase_status_handler = clbkFunc;

    EPGE_EXIT_DBG(("ENGAPINativeUnitTest_TestCaseStatusRegisterHandler"));
}

/* Handler to handle EVENT_DROID_TEST */
STATUS DROID_Event_Handler(_in_ ULONG event, _in_ void *payload)
{
    DROID_EVENT *pay_load =(DROID_EVENT *) payload;

    NotifyToEngine(pay_load->testcase_id, pay_load->status);

    return OK;
}

/* Function to notify engine status of asynchronous testcase */
static void NotifyToEngine(_in_ ULONG testcaseID, _in_ STATUS testcaseStatus)
{
    if(f_notify_testcase_status_handler != NULL)
    {
        f_notify_testcase_status_handler(testcaseID, testcaseStatus);
    }
}


