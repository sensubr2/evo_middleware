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
*  Task/Module Name    : MDM Channel Logo
*  File Name           : suite_mdm_chlogo.c
*  Author              : Shridevi B
*  Originated          : 05/10/2012
*
*  Description         : Gets the test case id and calls the corresponding
*                        testcase.
*
******************************************************************************/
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

/* Intramodule includes */
#include "testsuite.h"
#include "mdm_chlogo_testcase.h"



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
*  Function Name   : TestSuite_MDMCHLOGO()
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
STATUS TestSuite_MDMCHLOGO(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    USHORT indx = 0;


	if(testcase_id >= MDMCHLOGO_TESTCASE_001)
		
	{
		indx = testcase_id % MDMCHLOGO_TESTCASE_001;
	}
	
    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
        "TestSuite_MDMCHLOGO", 
        "[indx][testcase_id]:[%u][%d] ------ENTRY",
        indx, testcase_id));
    
    switch(testcase_id)
    {
        case MDMCHLOGO_TESTCASE_001: 	/* Download image with a valid triplet */
		case MDMCHLOGO_TESTCASE_002:  	/* Download image On Demand */
		case MDMCHLOGO_TESTCASE_003:  	/* Download image for two valid triplets */
		case MDMCHLOGO_TESTCASE_004:  	/* Download image for two valid same triplets */
		case MDMCHLOGO_TESTCASE_005:  	/* Download image for a valid and an invalid triplet */
		case MDMCHLOGO_TESTCASE_006:  	/* Download image for two invalid triplets */
		case MDMCHLOGO_TESTCASE_007:    /* Download image for 10 valid triplets */   
		case MDMCHLOGO_TESTCASE_008:	/* Download image for two different region ids */   
		case MDMCHLOGO_TESTCASE_009:	/* Destroy Data with invalid request handle */   
		case MDMCHLOGO_TESTCASE_010:	/* Download image with null triplet */   
		{
            status = MDMCHLOGO_001_GetMetadata(indx); 
        }
        break;

		/* Download image in stand by mode */  
		case MDMCHLOGO_TESTCASE_011:	 
		{
			status = MDMCHLOGO_011_DowlInStandByMode(indx); 
		}
		break;

		/* Configure with Invalid Region Id */  
		case MDMCHLOGO_TESTCASE_012:       
		{
            status = MDMCHLOGO_012_CfgInvalidRgnId(testcase_id); 
        }
        break;

		/* Configure with Invalid Localization config Type */  
		case MDMCHLOGO_TESTCASE_013:       		
		{
            status = MDMCHLOGO_013_CfgInvalidCfgType(testcase_id); 
        }
        break;

		/* Get Image Download status */  
		case MDMCHLOGO_TESTCASE_014:       
		{
            status = MDMCHLOGO_014_GetDownloadStatus(testcase_id); 
        }
        break;

		/* Suspend and resume image downloading */  
		case MDMCHLOGO_TESTCASE_015:       
		{
            status = MDMCHLOGO_015_SuspendAndResumeDownloading(testcase_id); 
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
                "TestSuite_MDMCHLOGO", 
                "!!!!!! default case, testcase:[%d]",
                testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
        "TestSuite_MDMCHANNELLOGO", "status:[%d] -----Exit",
        status));

    return(status);
}

