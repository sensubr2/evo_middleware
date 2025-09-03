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
*  Task/Module Name  :   Demux
*  File Name         :   Suite_demux.c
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
#include "suite_demux.h"


/******************************************************************************
*
*  Function Name    : TestSuite_Demux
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
STATUS TestSuite_Demux(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Demux",
    "Entry - testcase_id=[%u]", testcase_id));

    /* Gets the testcase id and calls the corresponding testcase */
    switch(testcase_id)
    {
        case DEMUX_TESTCASE_1:
        {
            /* verify demux data with valid data*/
            status = Demux_TestCase_1(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Demux",
            "Demux_TestCase_1, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;

        case DEMUX_TESTCASE_2:
        {
            /* verify demux data with invalid data*/
            status = Demux_TestCase_2(testcase_id);
            DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Demux",
            "Demux_TestCase_2, testcase_id=[%u], status=[%u]", testcase_id, status));
        }
        break;
        
        default:
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_Demux",
            "Invalid testcase_id, testcase_id=[%u]", testcase_id));
        break;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE, "TestSuite_Demux",
    "Exit - testcase_id=[%u], status = [%u]", testcase_id, status));
    return(status);
}

