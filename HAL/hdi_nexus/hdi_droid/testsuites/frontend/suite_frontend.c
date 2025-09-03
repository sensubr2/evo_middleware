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
*  Project Name      :   DROID
*  Task/Module Name  :   Frontend
*  File Name         :   suite_frontend.c
*  Author            :   abhisgu6
*  Originated        :   18/05/2017
*
*  Description       : Gets the testcase id and calls the corresponding testcase.
*
******************************************************************************/

/*ANSI Includes*/
#include <stdio.h>

/* General includes */
#include "type.h"


/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intramodule includes */
#include "coredbg.h"
#include "suite_frontend.h"


/******************************************************************************
*
*  Function Name    : TestSuite_Frontend
*
*  Description      : This function gets the testcase id and calls the
*                     corresponding testcase.
*
*  Parameters       : [IN] ULONG testcase_id, gives test case id.
*
*  Changes          : None.
*
*  Returns          : status - OK / NOT_OK.
*
******************************************************************************/
STATUS TestSuite_Frontend(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
    "Entry - testcase_id=[%u]", testcase_id));

    /* Gets the testcase id and calls the corresponding testcase */
    switch(testcase_id)
    {
        case FRONTEND_TESTCASE_1:
        {
            /* With all frontend types and with invalid polarisation */
            status = Frontend_TestCase_1(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_1, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_2:
        {
            /* With invalid frontend type and with all polarisation type */
            status = Frontend_TestCase_2(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_2, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_3:
        {
            /* With valid (SAT) frontend type and with all polarisation type */
            status = Frontend_TestCase_3(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_3, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_4:
        {
            /* With all frontend types and with invalid tone */
            status = Frontend_TestCase_4(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_4, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_5:
        {
            /* With invalid frontend type and with all tone types */
            status = Frontend_TestCase_5(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_5, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_6:
        {
            /* With valid (SAT) frontend type and with all tone types */
            status = Frontend_TestCase_6(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_6, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_7:
        {
            /* With all modulation params and with invalid rate params */
            status = Frontend_TestCase_7(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_7, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_8:
        {
            /* With invalid modulation params and with valid rate params */
            status = Frontend_TestCase_8(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_8, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_9:
        {
            /* With valid modulation params and with valid rate params */
            status = Frontend_TestCase_9(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_9, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_10:
        {
            /* With all LNB type;Polarisation - VERTICAL; Tone - OFF */
            status = Frontend_TestCase_10(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_10, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_11:
        {
            /* With all LNB type; Polarisation - HORIZONTAL; Tone - OFF */
            status = Frontend_TestCase_11(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_11, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_12:
        {
            /* With all LNB type; Polarisation - VERTICAL; Tone - ON */
            status = Frontend_TestCase_12(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_12, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        case FRONTEND_TESTCASE_13:
        {
            /* With all LNB type; Polarisation - HORIZONTAL; Tone - ON */
            status = Frontend_TestCase_13(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Frontend",
            "Frontend_TestCase_13, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        default:
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_Frontend",
            "Invalid testcase_id, testcase_id=[%u]", testcase_id));
        break;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_Frontend",
    "Exit - testcase_id=[%u], status = [%u]", testcase_id, status));
    return(status);
}

