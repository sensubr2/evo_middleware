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
*  Task/Module Name    : WIFI
*  File Name           : suite_wifi.c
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
#include "wifi_testcase.h"

/******************************************************************************
*
*  Function Name :  TestSuite_Wifi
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

STATUS TestSuite_Wifi(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_Wifi",
                     "TEST-SUITE ENTRY, TC-ID=[%u]", testcase_id));
    
    switch(testcase_id)
    {
        case WIFI_TESTCASE_001:
        {
            status = WIFI_001_GetWifiDeviceNum();
        }
        break;
        case WIFI_TESTCASE_002:
        {
            status = WIFI_002_InitWifiDongle();
        }
        break;

        case WIFI_TESTCASE_003:
        {
            status = WIFI_003_PerformScanSuccess();
        }
        break;

        case WIFI_TESTCASE_004:
        {
            status = WIFI_004_GetScanResultSuccess();
        }
        break;

        case WIFI_TESTCASE_005:
        {
            status = WIFI_005_ConnectSuccess();
        }
        break;

        case WIFI_TESTCASE_006:
        {
            status = WIFI_006_ConnectDisconnectSuccess();
        }
        break;

        case WIFI_TESTCASE_007:
        {
            status = WIFI_007_ConnectDisconnectConnectSuccess();
        }
        break;

        case WIFI_TESTCASE_008:
        {
            status = WIFI_008_ScanTimeOutSuccess();
        }
        break;

        case WIFI_TESTCASE_009 :
        {
            status = WIFI_009_GetAPInfoWithMacSuccess();
        }
        break;

        case WIFI_TESTCASE_010 :
        {
            status = WIFI_010_GetScanResultWithInvalidRange();
        }
        break;

        case WIFI_TESTCASE_011 :
        {
            status = WIFI_011_CancelScanAfterScanComplete();
        }
        break;

        case WIFI_TESTCASE_012 :
        {
            status = WIFI_012_GetAPInfoBeforeScan();
        }
        break;

        case WIFI_TESTCASE_013 :
        {
            status = WIFI_013_ConnectTimeOutSuccess();
        }
        break;

        case WIFI_TESTCASE_014 :
        {
            status = WIFI_014_ScanTimeoutWithvalueZero();
        }
        break;

        case WIFI_TESTCASE_015:
        {
            status = WIFI_015_DongleDeInitialisationSuccess();
        }
        break;

        case WIFI_TESTCASE_016:
        {
            status = WIFI_016_ConnectTimeoutWithValueZero();
        }
        break;

        case WIFI_TESTCASE_017:
        {
            status = WIFI_017_GetScanEntriesBeforeScan();
        }
        break;

        case WIFI_TESTCASE_018:
        {
            status = WIFI_018_GetScanResultBeforeScan();
        }
        break;

        case WIFI_TESTCASE_019:
        {
            status = WIFI_019_ScanInProgressGetScanResult();
        }
        break;

        case WIFI_TESTCASE_020:
        {
            status = WIFI_020_ScanInProgressCancelScan();
        }
        break;

        case WIFI_TESTCASE_021:
        {
            status = WIFI_021_GetApInfoWithInvalidMAC();
        }
        break;

        case WIFI_TESTCASE_022:
        {
            status = WIFI_022_ManualConnectSuccess();
        }
        break;

        case WIFI_TESTCASE_023:
        {
            status = WIFI_023_ConnectThroughWEP64Success();
        }
        break;

        case WIFI_TESTCASE_024:
        {
            status = WIFI_024_ConnectThroughWEP128Success();
        }
        break;

        case WIFI_TESTCASE_025:
        {
            status = WIFI_025_ConnectThroughWPASuccess();
        }
        break;

        case WIFI_TESTCASE_026:
        {
            status = WIFI_026_ConnectThroughWPA2Success();
        }

        default:
            break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TestSuite_Wifi",
                     "TEST-SUITE EXIT, STATUS=[%d]", status));

    return (status);
}

