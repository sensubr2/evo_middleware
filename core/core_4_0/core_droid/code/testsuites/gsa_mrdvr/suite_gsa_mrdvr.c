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
*  Task/Module Name    : GSA MRDVR
*  File Name           : suite_gsa_mrdvr.c
*  Author              : Sandesh Reddy
*  Originated          : 17/04/2012

*
*  Description         : This file contains GSA MRDVR suite function which
*                        call MRDVR GSA test cases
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
#include "gsa_mrdvr_testcase.h"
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
 * Function Name : TestSuite_GSAMRDVR  
 *
 * Description   : This function calls the respective test case for testcase_id.  
 *                  
 * Param         : [in] testcase_id - test case id
 *
 * Return        : OK - on success
 *                 NOT_OK - on failure
 *****************************************************************************/
STATUS TestSuite_GSAMRDVR(ULONG testcase_id)
{

	STATUS status = NOT_OK;
    uint16_t indx = 0;


    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "TestSuite_GSAMRDVR",
        "testcase_id:[%u] --Entry", testcase_id)); 

    if( (testcase_id >= GSAMRDVR_TESTCASE_001) &&  
        (testcase_id <= GSAMRDVR_TESTCASE_200))
    {
        /* search test cases index */
        indx = testcase_id % GSAMRDVR_TESTCASE_001;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, 
        "TestSuite_GSAMRDVR",
        "[indx][testcase_id]:[%u][%u]", 
        indx, testcase_id));


	/* SEARCH OPERATION TEST CASES */

	switch(testcase_id)
	{
		case GSAMRDVR_TESTCASE_001:  
		case GSAMRDVR_TESTCASE_002: 
		case GSAMRDVR_TESTCASE_003:
		case GSAMRDVR_TESTCASE_004:
		case GSAMRDVR_TESTCASE_005:
		case GSAMRDVR_TESTCASE_006:
		case GSAMRDVR_TESTCASE_007:
		case GSAMRDVR_TESTCASE_008:
		case GSAMRDVR_TESTCASE_009:
		{							
			status = GSAMRDVR_001_SearchWithDiffFilters(indx);
		}
		break;
	
		case GSAMRDVR_TESTCASE_010:
		case GSAMRDVR_TESTCASE_011:
		case GSAMRDVR_TESTCASE_012:
		case GSAMRDVR_TESTCASE_013:
		{
			status = GSAMRDVR_010_SearchWithSeriesFilters(indx);
		}
		break;

		case GSAMRDVR_TESTCASE_014:
		case GSAMRDVR_TESTCASE_015: 
		case GSAMRDVR_TESTCASE_016: 
		case GSAMRDVR_TESTCASE_017:
		case GSAMRDVR_TESTCASE_018:
		{
			status = GSAMRDVR_001_SearchWithDiffFilters(indx);
		}
		break;

			

		case GSAMRDVR_TESTCASE_019:	
		{
			status = GSAMRDVR_010_SearchWithSeriesFilters(indx);
		}
		break;	

		case GSAMRDVR_TESTCASE_089:
		case GSAMRDVR_TESTCASE_090:
		case GSAMRDVR_TESTCASE_091:
		{
			status = GSAMRDVR_001_SearchWithDiffFilters(indx);
		}
		break;	

		case GSAMRDVR_TESTCASE_092:
		{
			status = GSAMRDVR_092_SearchTillLastPgPlusExtraNextPg(indx);
		}
		break;	
			
		case GSAMRDVR_TESTCASE_093:
		{
			status = GSAMRDVR_093_SearchWithPrevPageRetrvOnFirstPage(indx);
		}
		break;	

		case GSAMRDVR_TESTCASE_094:
		{
			status = GSAMRDVR_094_SearchTillLastPgAndBackToFirstPg(indx);
		}
		break;	

		case GSAMRDVR_TESTCASE_095:
		{
			status = GSAMRDVR_095_SearchWithRetrCnt5(indx);
		}
		break;	

		case GSAMRDVR_TESTCASE_096:
		{
			status = GSAMRDVR_096_SearchWithRetrCnt10(indx);
		}
		break;	

		case GSAMRDVR_TESTCASE_097:
		{
			status = GSAMRDVR_097_SearchWithRetrCnt15(indx);
		}
		break;	

		case GSAMRDVR_TESTCASE_098:
		{
			status = GSAMRDVR_098_SearchWithPageRetrvFwdAndRevMulLoops(indx);
		}
		break;

		
		default:
		{
			DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
		        "TestSuite_GSAMRDVR",
		        "default testcase. testcase_id:[%u]", 
		        testcase_id));
		}
		break;
	}

	if ((testcase_id >= GSAMRDVR_TESTCASE_020)&&
		(testcase_id <= GSAMRDVR_TESTCASE_068))
	{
		status = GSAMRDVR_001_SearchWithDiffFilters(indx);
	}

	/* multiple testcases with same udn and object handles */
	if ((testcase_id >= GSAMRDVR_TESTCASE_069)&&
		(testcase_id <= GSAMRDVR_TESTCASE_078))
	{
		status = GSAMRDVR_069_SearchWithSameUDN(indx);
	}

	/* Testcases with 2 servers */	
	if ((testcase_id >= GSAMRDVR_TESTCASE_079)&&
		(testcase_id <= GSAMRDVR_TESTCASE_088))
	{
		status = GSAMRDVR_001_SearchWithDiffFilters(indx);
	}
	
	DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, 
        "TestSuite_GSAMRDVR",
        "testcase_id:[%u], status:[%u] --Exit", 
        testcase_id, status));

    return (status);
}





