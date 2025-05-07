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
*  Task/Module Name     : AspectRatio
*  File Name            : suite_AspectRatio.c
*  Author               : Manjunath B
*  Originated           : 02/09/2010
*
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
#include "suite_AspectRatio.h"


/******************************************************************************
*
*  Function Name    : TestSuite_AspectRatio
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
STATUS TestSuite_AspectRatio(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AspectRatio",
                             "Entry - testcase_id=[%u]", testcase_id));
    /* Gets the testcase id and calls the corresponding testcase */
    switch(testcase_id)
    {

        case ASPECT_RATIO_TESTCASE_1:
        {
            /* Invalid TV Aspect Ratio should be applied on 4:3 or 16:9 Input video for HDTV */
            status = AspectRatio_TestCase_1(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AspectRatio",
                             "Aspect_Ratio_TestCase_1, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case ASPECT_RATIO_TESTCASE_2:
        {
            /* Invalid Display modes should be applied on 4:3 and 16:9 Input video for HDTV */
            status = AspectRatio_TestCase_2(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AspectRatio",
                             "Aspect_Ratio_TestCase_2, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case ASPECT_RATIO_TESTCASE_3:
        {
            /* Invalid TV Aspect Ratio should be applied on 4:3 or 16:9 Input video for SDTV */
            status = AspectRatio_TestCase_3(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AspectRatio",
                             "Aspect_Ratio_TestCase_3, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case ASPECT_RATIO_TESTCASE_4:
        {
            /* Invalid Display modes should be applied on 4:3 or 16:9 Input video for SDTV-4:3 */
            status = AspectRatio_TestCase_4(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AspectRatio",
                             "Aspect_Ratio_TestCase_4, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case ASPECT_RATIO_TESTCASE_5:
        {
            /* Invalid Display modes should be applied on 4:3 or 16:9 Input video for SDTV-16:9 */
            status = AspectRatio_TestCase_5(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AspectRatio",
                             "Aspect_Ratio_TestCase_5, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case ASPECT_RATIO_TESTCASE_6:
        {
            /* Invalid display formats and TV aspect ratio should be applied on 4:3 or 16:9 Input video for SDTV */
            status = AspectRatio_TestCase_6(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_AspectRatio",
                             "Aspect_Ratio_TestCase_6, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        default:
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_AspectRatio",
                             "Invalid testcase_id, testcase_id=[%u]", testcase_id));
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_AspectRatio",
                             "Exit - testcase_id=[%u], status = [%u]", testcase_id, status));
    return(status);
}

