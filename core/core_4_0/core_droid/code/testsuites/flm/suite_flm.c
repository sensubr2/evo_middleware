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
*  Project Name        : CORE DROID
*  Task/Module Name    : FLM Suite
*  File Name           : suite_flm.c
*  Author              : Babu Gowda
*  Originated          : 20/01/2011
*
*  Description         : Gets the test case id and calls the corresponding
*                        testcase for FLM.
*
******************************************************************************/

/* General includes */
#include "type.h"

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coredbg.h"

/* Intramodule includes */
#include "suite_flm.h"


/******************************************************************************
*
*  Function Name : TestSuite_flm
*
*  Description   : This function gets the testcase id and calls the
*                  corresponding testcase.
*
*  Param[IN]     : ULONG testcase_id, gives test case id.
*
*  Returns       : OK - on success
*                  NOT_OK - on failure
*
******************************************************************************/
STATUS TestSuite_flm(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,\
                    "TestSuite_flm"," testcase_id - %d", testcase_id));
    
    switch(testcase_id)
    {
        case FLM_0001:
        {
            status = FLM_0001_OpenWithValidParam(testcase_id);
        }
        break;
        
        case FLM_0002:
        {
            status = FLM_0002_SetOptWithValidParam(testcase_id);
        }
        break;

        case FLM_0003:
        {
            status = FLM_0003_SetOptWithValueListOpts(testcase_id);
        }
        break;
        
        case FLM_0004:
        {
            status = FLM_0004_OpenMultipleSessions(testcase_id);
        }
        break;
        
        case FLM_0005:
        {
            status = FLM_0005_OpenCloseInLoop(testcase_id);
        }
        break;
        
        case FLM_0006:
        {
            status = FLM_0006_ReadData(testcase_id);
        }
        break;
        
        case FLM_0007:
        {
            status = FLM_0007_OpenWithCBobjNull(testcase_id);
        }
        break;
        
        case FLM_0008:
        {
            status = FLM_0008_OpenWithNullCB(testcase_id);
        }
        break;
        
        case FLM_0009:
        {
            status = FLM_0009_GetInfoWithOptListNull(testcase_id);
        }
        break;
        
        case FLM_0010:
        {
            status = FLM_0010_SetOptWithValueNull(testcase_id);
        }
        break;
        
        case FLM_0011:
        {
            status = FLM_0011_SetOptWithNullPtr(testcase_id);
        }
        break;
        
        case FLM_0012:
        {
            status = FLM_0012_CloseWithNullCB(testcase_id);
        }
        break;
        
        case FLM_0013:
        {
            status = FLM_0013_ReadDataWithNullBuf(testcase_id);
        }
        break;

        case FLM_0014:
        {
            status = FLM_0014_ReadDataRange(testcase_id);
        }
        break;
	 case FLM_0015:
        {
            status = FLM_0015_ReadDataRangeContentLength(testcase_id);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,\
            "TestSuite_flm","testcase_id- %d, deafult case****", testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,\
                    "TestSuite_flm"," status - %d", status));
        
    return(status);
}

