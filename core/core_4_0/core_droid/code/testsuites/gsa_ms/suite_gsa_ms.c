/*********************************************************************
* Copyright (c) 2010   : NDS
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
**********************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : GSAMS(Global Search Aggregator)
*  File Name           : suite_gsa_ms.c
*  Author              : Gururaj Kheni
*  Originated          : 18/07/2011
*
*  Description         : This file contains GSA suite function which
*                        call GSA test cases
*
*********************************************************************/
/* ANSI includes */
/* none */

/* General includes */
#include "type.h"

/* HDI includes */
/* none */

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"
#include "gsa_api.h"

/* Intramodule includes */
#include "gsa_ms_testcase.h"
#include "testsuite.h"



/* MACRO DECLERATIONS */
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
/******************************************************************************
 * Function Name : TestSuite_GSAMS  
 *
 * Description   : This function calls the respective test case for testcase_id.  
 *                  
 * Param         : [in] testcase_id - test case id
 *
 * Return        : OK - on success
 *                 NOT_OK - on failure
 *****************************************************************************/
STATUS TestSuite_GSAMS(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    uint16_t indx = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "TestSuite_GSAMS",
        "testcase_id:[%u] --Entry", testcase_id));

    if( (testcase_id >= GSAMS_TESTCASE_001) && 
        (testcase_id <= GSAMS_TESTCASE_099))
    {
        /* search test cases index */
        indx = testcase_id % GSAMS_TESTCASE_001;
    }
    
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "TestSuite_GSAMS",
        "[indx][testcase_id]:[%u][%u]", 
        indx, testcase_id));
    
    switch(testcase_id)
    { 
        /* search operation with different string field as event title for DLNA source */
        
        case GSAMS_TESTCASE_001:
        case GSAMS_TESTCASE_002:
        case GSAMS_TESTCASE_003:
        case GSAMS_TESTCASE_004:
        case GSAMS_TESTCASE_005:
        case GSAMS_TESTCASE_006:
        case GSAMS_TESTCASE_007:
        case GSAMS_TESTCASE_008:
        case GSAMS_TESTCASE_009:
        case GSAMS_TESTCASE_010:
        case GSAMS_TESTCASE_011:
        case GSAMS_TESTCASE_012:
        case GSAMS_TESTCASE_013:
        case GSAMS_TESTCASE_014:
        case GSAMS_TESTCASE_015:
        case GSAMS_TESTCASE_016:
        case GSAMS_TESTCASE_017:
        case GSAMS_TESTCASE_018:
        case GSAMS_TESTCASE_019:
        case GSAMS_TESTCASE_020:
        case GSAMS_TESTCASE_021:
        case GSAMS_TESTCASE_022:
        case GSAMS_TESTCASE_023:
        case GSAMS_TESTCASE_024:
        case GSAMS_TESTCASE_025:
		case GSAMS_TESTCASE_028:
		case GSAMS_TESTCASE_029:
		case GSAMS_TESTCASE_030:
		case GSAMS_TESTCASE_031:
		case GSAMS_TESTCASE_032:
		case GSAMS_TESTCASE_033:
		case GSAMS_TESTCASE_034:
        {
            status = GSAMS_001_SearchWithDiffStr(indx);
        }
        break;

		case GSAMS_TESTCASE_026:
		{
			status = GSAMS_026_SearchStopInBetween(indx);
		}
		break;
		case GSAMS_TESTCASE_027:
		{
			status = GSAMS_027_SearchInLoop(indx);
		}
		break;
#if 0 /* GK: Not in the present scope */

		case GSAMS_TESTCASE_035:
		{
			status = GSAMS_035_SearchForLastNextPgAndPrevPg(indx);
		}
		break;
		
		case GSAMS_TESTCASE_036:
		{
			status = GSAMS_036_SearchForNextPgTillEndAndPrevPgTillFirstPlusExtraPrevPg(indx);
		}
		break;
#endif
		case GSAMS_TESTCASE_035:
        {
            status = GSAMS_037_SearchStopAfterCompletion(indx);
        }
        break;
		
        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                "TestSuite_GSAMS", 
                "<<<<< default testcase_id:[%u] >>>>>", 
                testcase_id));  
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "TestSuite_GSAMS",
        "testcase_id:[%u], status:[%u] --Exit", 
        testcase_id, status));

    return (status);
}



