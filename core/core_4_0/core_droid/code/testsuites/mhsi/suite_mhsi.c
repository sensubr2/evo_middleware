/****************************Copyright (c) 2011  : NDS*************************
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
*  Task/Module Name    : MHSI testcases
*  File Name           : suite_mhsi.c
*  Author              : Shridevi
*  Originated          : 4/3/2013
*
*  Description         : Gets the test case id and calls the corresponding
*                        testcase.
*
******************************************************************************/
/* ANSI includes */
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

/* General includes */
#include "type.h"

/* HDI includes */
/* none */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "apimhsi.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "testsuite.h"
#include "mhsi_testcase.h"


/* MACRO DECLARATIONS */
/* none */

/* ENUMS DECLERATIONS */
/* none */


/* STRUCTURE & UNION DECLERATIONS */
/* none */


/* STATIC VARIABLE DECLERATIONS */
/* none */


/* GLOBAL VARIABLE DECLERATIONS */
/* none */


/* STATIC FUNCTION DECLERATIONS */
/* none */


/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */

/* GLOBAL FUNCTION IMPLEMENTATIONS */
/*******************************************************************************
*
*  Function Name   : TestSuite_MHSI()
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
STATUS TestSuite_MHSI(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT indx = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "TestSuite_MHSI", 
        "[testcase_id]:[%u] ------ENTRY",
        testcase_id));

    switch(testcase_id)
    {       
        case MHSI_TESTCASE_001: /* Retrieve event info by start time for single event */
        case MHSI_TESTCASE_002: /* Retrieve event info by start time for multiple events */
        case MHSI_TESTCASE_003: /* Retrieve event info by event id */
        case MHSI_TESTCASE_004: /* Retrieve event info by event id, start time and end time */
        case MHSI_TESTCASE_005: /* Retrieve epg info bits */
        case MHSI_TESTCASE_006: /* Retrieve purchase info */
        case MHSI_TESTCASE_007: /* Retrieve events with record and replay option */
        case MHSI_TESTCASE_014: /* invalid service id */
        case MHSI_TESTCASE_015: /* invalid ts id */
        case MHSI_TESTCASE_016: /* invalid network id */
        case MHSI_TESTCASE_017: /* invalid service reference */
        case MHSI_TESTCASE_018: /* null request type */
        case MHSI_TESTCASE_019: /* null event input criteria */
        case MHSI_TESTCASE_020: /* null event output criteria */
        {          
            status = MHSI_001_RetrieveEventInfo(testcase_id);
        }
        break;

        case MHSI_TESTCASE_008: /* Grid window event info for 1 hr, 8 events, 1 service */
        case MHSI_TESTCASE_009: /* Grid window event info for 24 hrs, 8 events, 1 service */
        case MHSI_TESTCASE_010: /* Grid window event info for 48 hrs, 8 events, 1 service */
        case MHSI_TESTCASE_011: /* Grid window event info for 1 hr, 8 events, 5 services */
        case MHSI_TESTCASE_012: /* Grid window event info for 24 hrs, 8 events, 5 services */
        case MHSI_TESTCASE_013: /* Grid window event info for 48 hrs, 8 events, 5 services */
        {          
            /* index */
            indx = testcase_id % MHSI_TESTCASE_008;
            status = MHSI_008_RetrieveGridEventInfo(indx);
        }
        break;

        case MHSI_TESTCASE_021: /* update event deletion for non tuned services */
        case MHSI_TESTCASE_022: /* update event deletion or tuned services */
        case MHSI_TESTCASE_023: /* update event deletion for each segment */
        case MHSI_TESTCASE_024: /* update event duration for non tuned services */
        case MHSI_TESTCASE_025: /* update event duration for tunes services */
        case MHSI_TESTCASE_026: /* update event name, synopsis and parental rating */
        case MHSI_TESTCASE_027: /* update event name and synopsis for each segment */
        case MHSI_TESTCASE_029: /* day cross over update */
        case MHSI_TESTCASE_030: /* event cross over update */
        case MHSI_TESTCASE_031: /* series link event update */
        case MHSI_TESTCASE_032: /* 1 day SI in each segment */
        case MHSI_TESTCASE_033: /* 2 day SI in first segment */
        case MHSI_TESTCASE_034: /* 3 day SI in first segment */
        case MHSI_TESTCASE_035: /* all 4 day SI in first segment */
        case MHSI_TESTCASE_036: /* only 1 day SI from HE */
        case MHSI_TESTCASE_037: /* only 2 day SI from HE */
        case MHSI_TESTCASE_038: /* only 3 day SI from HE */
        case MHSI_TESTCASE_039: /* 5 min event for 4 days */
        case MHSI_TESTCASE_040: /* Event add and delete */
        case MHSI_TESTCASE_041: /* Genre Upd */
        {          
            /* index */
            indx = testcase_id % MHSI_TESTCASE_021;
            status = MHSI_021_Update(indx);
        }
        break;

        case MHSI_TESTCASE_028: /* update while on standby */
        {
            /* index */
            indx = testcase_id % MHSI_TESTCASE_021;
            status = MHSI_028_UpdateWhileOnStandBy(indx);
        }
        break;

        case MHSI_TESTCASE_042: /* search a string in an event name */
        case MHSI_TESTCASE_043: /* search a string in a synopsis */
        case MHSI_TESTCASE_044: /* search minimum character */
        case MHSI_TESTCASE_045: /* search invalid event name */
        case MHSI_TESTCASE_046: /* search complete event name */
        case MHSI_TESTCASE_047: /* search complete synopsis */
        {
            /* index */
            indx = testcase_id % MHSI_TESTCASE_042;
            status = MHSI_042_Search(indx);
        }
        break;
        
        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "TestSuite_MHSI", "!!!!!! default case, testcase:[%u]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "TestSuite_MHSI", "TC_id:[%u], status:[%u] -----Exit",
        testcase_id, status));

    return(status);
}

