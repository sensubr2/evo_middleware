/****************************Copyright (c) 2010  : NDS*************************
*
* P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
* The copyright of this code and related documentation together with
* any other associated intellectual property rights are vested in
* NDS Limited and may not be used except in accordance with the terms
* of the license that you have entered into with NDS Limited.
* Use of this material without an express license from NDS Limited
* shall be an infringement of copyright and any other intellectual
* property rights that may be incorporated with this material.
*******************************************************************************
*
*  Project Name        : Core-DROID
*  Task/Module Name    : dynamic_lite_ngbh testcases
*  File Name           : suite_dynamic_lite_ngbh.c
*  Author              : Reyna
*  Originated          : 21/05/2013
*
*  Description         : Gets the test case id and calls the corresponding
*                        testcase.
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apisvm.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "dynamic_lite_ngbh_testcase.h"
#include "testsuite.h"


/* MACRO DECLARATIONS */
/* none */


/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
/* none */


/* STATIC VARIABLE DECLERATIONS */
static BOOLEAN f_test_dl_bDlInitializeDone = FALSE;
/* none */


/* GLOBAL VARIABLE DECLERATIONS */
/* none */


/* STATIC FUNCTION DECLERATIONS */
/*  none */


/* GLOBAL FUNCTION IMPLEMENTATIONS */
/* none */

/*******************************************************************************
*
*  Function Name   : TestSuite_dynamic_lite_ngbh()
*
*  Description     : This function gets the testcase id and calls the
*                    corresponding testcase
*
*  Parameters      : [IN] ULONG testcase_id, gives testcase id
*
*  Returns         : STATUS - OK      - on SUCCESS
*                             NOT_OK  - on FAILURE
*
*******************************************************************************/
STATUS TestSuite_dynamic_lite_ngbh(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT index  = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
    "TestSuite_dynamic_lite_ngbh", "--------------------ENTRY.--------------------, testcase_id=[%d]",
    testcase_id));

    /***********************************************************************
    *                dl initialize 
    ***********************************************************************/
	if(!f_test_dl_bDlInitializeDone)
	{
		DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_dynamic_lite_ngbh","before ENGAPIEPGADSInitializeAdManager."));
		ENGAPIEPGADSInitializeAdManager();
		f_test_dl_bDlInitializeDone = TRUE;
		DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_dynamic_lite_ngbh","after ENGAPIEPGADSInitializeAdManager."));
	}

    /***********************************************************************
    *                input matrix related testcases
    ***********************************************************************/
    
		/* test RPN conversion*/
    if( (testcase_id >= RPN_CONVERSION_TESTCASE_ID_BASE) &&
        (testcase_id <= RPN_CONVERSION_TESTCASE_ID_END))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "TestSuite_dynamic_lite_ngbh", "--------------------ENTRY of TestRpnConversionCases--------------------, testcase_id=[%d]",
        testcase_id));
        index = (testcase_id % RPN_CONVERSION_TESTCASE_ID_BASE);
        status = TEST_DL_RpnConversionCases(index);
    }
    
		/* test Json conversion*/
    else if( (testcase_id >= JSON_CONVERSION_TESTCASE_ID_BASE) &&
        (testcase_id <= JSON_CONVERSION_TESTCASE_ID_END))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "TestSuite_dynamic_lite_ngbh", "--------------------ENTRY of TestJsonConversionCases--------------------, testcase_id=[%d]",
        testcase_id));
        index = (testcase_id % JSON_CONVERSION_TESTCASE_ID_BASE);
        status = TEST_DL_JsonConversionCases(index);
    }
        
		/* test Splash screen*/
    else if( (testcase_id >= SPLASH_SCREEN_TESTCASE_ID_BASE) &&
        (testcase_id <= SPLASH_SCREEN_TESTCASE_ID_END))
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "TestSuite_dynamic_lite_ngbh", "--------------------ENTRY of TestSplashScreenCases--------------------, testcase_id=[%d]",
        testcase_id));
        index = (testcase_id % SPLASH_SCREEN_TESTCASE_ID_BASE);
        status = TEST_DL_SplashScreenCases(index);
    }

    else
    {
        DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
        "TestSuite_dynamic_lite_ngbh", "!!!!!! INVALID TESTCASE ID, testcase=[%d]",
        testcase_id));
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
    "TestSuite_dynamic_lite_ngbh", "---------------------EXIT--------------------, status=[%d]",
    status));

    return(status);
}

/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */
