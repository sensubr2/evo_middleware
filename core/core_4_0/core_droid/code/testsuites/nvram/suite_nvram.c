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
*  Project Name         : DROID
*  Task/Module Name     : NVRAM
*  File Name            : suite_nvram.c
*  Author               : Manjunath B
*  Originated           : 08/10/2010
*  Description          : Gets the testcase id and calls the corresponding testcase.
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
#include "suite_nvram.h"


/******************************************************************************
*
*  Function Name    : TestSuite_NVRAM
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

STATUS TestSuite_NVRAM(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "Entry - testcase_id=[%u]\n", testcase_id));

    /* Gets the testcase id and calls the corresponding testcase */
    switch(testcase_id)
    {

        case NVRAM_TESTCASE_1:
        {
            status = NVRAM_TestCase_1(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_1, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_2:
        {
            status = NVRAM_TestCase_2(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_2, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_3:
        {
            status = NVRAM_TestCase_3(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_3, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_4:
        {
            status = NVRAM_TestCase_4(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_4, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_5:
        {
            status = NVRAM_TestCase_5(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_5, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_6:
        {
            status = NVRAM_TestCase_6(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_6, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_7:
        {
            status = NVRAM_TestCase_7(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_7, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_8:
        {
            status = NVRAM_TestCase_8(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_8, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_9:
        {
            status = NVRAM_TestCase_9(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_9, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_10:
        {
            status = NVRAM_TestCase_10(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_10, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_11:
        {
            status = NVRAM_TestCase_11(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_11, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_12:
        {
            status = NVRAM_TestCase_12(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_12, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_13:
        {
            status = NVRAM_TestCase_13(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_13, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_14:
        {
            status = NVRAM_TestCase_14(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_14, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_15:
        {
            status = NVRAM_TestCase_15(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_15, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_16:
        {
            status = NVRAM_TestCase_16(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_16, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_17:
        {
            status = NVRAM_TestCase_17(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_17, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_18:
        {
            status = NVRAM_TestCase_18(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_18, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_19:
        {
            status = NVRAM_TestCase_19(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_19, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_20:
        {
            status = NVRAM_TestCase_20(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_20, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_21:
        {
            status = NVRAM_TestCase_21(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_21, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_22:
        {
            status = NVRAM_TestCase_22(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_22, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_23:
        {
            status = NVRAM_TestCase_23(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_23, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_24:
        {
            status = NVRAM_TestCase_24(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_24, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_25:
        {
            status = NVRAM_TestCase_25(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_25, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_26:
        {
            status = NVRAM_TestCase_26(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_26, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_27:
        {
            status = NVRAM_TestCase_27(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_27, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_28:
        {
            status = NVRAM_TestCase_28(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_28, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_29:
        {
            status = NVRAM_TestCase_29(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_29, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        case NVRAM_TESTCASE_30:
        {
            status = NVRAM_TestCase_30(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_NVRAM",
                             "NVRAM_TestCase_30, testcase_id=[%u], status=[%u]\n", testcase_id, status));
        }
        break;

        default:
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_NVRAM",
                             "Invalid testcase_id, testcase_id=[%u]\n", testcase_id));
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_NVRAM",
                     "Exit - testcase_id=[%u], status = [%u]\n", testcase_id, status));
    return(status);
}

