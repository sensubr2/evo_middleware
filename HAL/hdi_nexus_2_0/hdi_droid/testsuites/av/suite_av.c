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
*  Task/Module Name  :   AV
*  File Name         :   suite_av.c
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
#include "suite_av.h"


/******************************************************************************
*
*  Function Name    : TestSuite_AV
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
STATUS TestSuite_AV(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AV",
    "Entry - testcase_id=[%u]", testcase_id));
    /* Gets the testcase id and calls the corresponding testcase */
    switch(testcase_id)
    {
        case AV_TESTCASE_1:
        {
            /* With SD stream type */
            status = AV_TestCase_1(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AV",
            "Frontend_TestCase_1, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case AV_TESTCASE_2:
        {
            /* With HD stream type */
            status = AV_TestCase_2(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AV",
            "Frontend_TestCase_2, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case AV_TESTCASE_3:
        {
            /* With HD stream type */
            status = AV_TestCase_3(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AV",
            "Frontend_TestCase_3, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case AV_TESTCASE_4:
        {
            /* With HD stream type */
            status = AV_TestCase_4(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AV",
            "Frontend_TestCase_3, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case AV_TESTCASE_5:
        {
            /* With 4k video + acc audio */
            status = AV_TestCase_5(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AV",
            "Frontend_TestCase_5, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case AV_TESTCASE_6:
        {
            /* With hd video + ac3 pcm audio */
            status = AV_TestCase_6(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AV",
            "Frontend_TestCase_6, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case AV_TESTCASE_7:
        {
            /* With hd video + ac3 undecoded audio */
            status = AV_TestCase_7(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AV",
            "Frontend_TestCase_7, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        default:
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_AV",
            "Invalid testcase_id, testcase_id=[%u]", testcase_id));
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_AV",
    "Exit - testcase_id=[%u], status = [%u]", testcase_id, status));
    return(status);
}

