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
*  Project Name        : DROID
*  Task/Module Name    : WIFI Country Code
*  File Name           : suite_wifi_country_code.c
*  Author              : goutam Hegde
*  Originated          : 17/01/2011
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
#include "device.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"

/* Intramodule includes */
#include "testsuite.h"
#include "wifi_country_code_testcase.h"

/******************************************************************************
*
*  Function Name :  TestSuite_Wifi_CC
*
*  Description   :  This function gets the testcase id and calls the   
*                   corresponding testcase.
*
*  Parameters    :  [IN] ULONG testcase_id, gives test case id.
*
*  Changes       :  None.
*
*  Returns       :  status - OK / NOT_OK.
*
******************************************************************************/

STATUS TestSuite_Wifi_CC(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Wifi_CC",
                     "TEST-SUITE ENTRY, TC-ID=[%u]", testcase_id));
    
    switch(testcase_id)
    {
        case WIFI_CC_TESTCASE_001:
        {
            status = WIFI_CC_001_GetWifiDeviceNum();
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TestSuite_Wifi_CC",
                             "WIFI_CC_TESTCASE_001, STATUS=[%d]", status));
        }
        break;
        case WIFI_CC_TESTCASE_002:
        {
            status = WIFI_CC_002_SetCountryCode();
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TestSuite_Wifi_CC",
                             "WIFI_CC_TESTCASE_002, STATUS=[%d]", status));

        }
        break;
        case WIFI_CC_TESTCASE_003:
        {
            status = WIFI_CC_003_SetCountryCode();
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TestSuite_Wifi_CC",
                             "WIFI_CC_TESTCASE_003, STATUS=[%d]", status));

        }
        break;
        case WIFI_CC_TESTCASE_004:
        {
            status = WIFI_CC_004_SetCountryCode();
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TestSuite_Wifi_CC",
                             "WIFI_CC_TESTCASE_004, STATUS=[%d]", status));

        }
        break;
        case WIFI_CC_TESTCASE_005:
        {
            /* Fetches the Country code set via EPGE */
            /* Returns NOT_OK if the wifi device not configured or configuration failed or country code not mapped in client.h */
            status = WIFI_CC_005_GetCountryCode();
            DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TestSuite_Wifi_CC",
                             "WIFI_CC_TESTCASE_005, STATUS=[%d]", status));

        }
        break;

        default:
            break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TestSuite_Wifi_CC",
                     "TEST-SUITE EXIT, STATUS=[%d]", status));

    return (status);
}

