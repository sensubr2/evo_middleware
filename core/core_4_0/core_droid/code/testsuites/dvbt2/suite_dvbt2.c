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
*  Project Name        : Core-DROID
*  Task/Module Name    : DVBT2 Terrestrial scanning testcases
*  File Name           : suite_dvbt2.c
*  Author              : Manjunath B
*  Originated          : 02/01/2012
*
*  Description         : Gets the testcase-id from the Engine & Calls the 
*                        corresponding testcase.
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

/* Intramodule includes */
#include "coredbg.h"
#include "dvbt2_testcase.h"
#include "testsuite.h"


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
/*  none */


/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */


/* GLOBAL FUNCTION IMPLEMENTATIONS */
/*******************************************************************************
*
*  Function Name   : TestSuite_DvbT2()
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
STATUS TestSuite_DvbT2(ULONG testcase_id)
{
    STATUS status = NOT_OK;
    UBYTE  indx   = 0;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "TestSuite_DvbT2",
    "==========================<<<<<TESTCASE-ENTRY>>>>>TC-ID=[%d]===========================",
    testcase_id));

    switch(testcase_id)
    {
        /***********************************************************************
        *                DVBT2 testcases
        ***********************************************************************/
        case DVBT2_TESTCASE_001:
        case DVBT2_TESTCASE_002:
        case DVBT2_TESTCASE_003:
        case DVBT2_TESTCASE_004:
        {
            /* 
             * Testcase to perform Home n/w scan(StepScan/ManualScan) & 
             * tune to the different TS services 
             */
            status = DVBT2_001_HomeNetworkScanAndTuneDiffTSServices(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_005:
        case DVBT2_TESTCASE_006:
        {
            /* Testcase to Abort the step scan when the search is in progress */
            status = DVBT2_005_AbortScanWhenSearchInProgress(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_007:
        {
            /* Testcase to Abort the step scan aftre the search has finished */
            status = DVBT2_007_AbortHomeNetworkScanAfterSearch();
        }
        break;

        case DVBT2_TESTCASE_008:
        case DVBT2_TESTCASE_009:
        {
            /* Testcase to start the step scan when the search is in progress */
            status = DVBT2_008_PerformHomeNetworkScanTwice(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_010:
        case DVBT2_TESTCASE_011:
        {
            /* Testcase to repeat the home network scan again */
            status = DVBT2_010_RepeatHomeNetworkScanAfterFinish(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_012:
        {
            /* Testcase to perform home network scan in standby mode */
            status = DVBT2_012_HomeNetworkScanInStandByMode();
        }
        break;
        
        case DVBT2_TESTCASE_013:
        {
            /* Goto standby mode when the search is in progress */
            status = DVBT2_013_StandByModeWhenSearchInProgress();
        }
        break;

        case DVBT2_TESTCASE_014:
        case DVBT2_TESTCASE_015:
        {
            /* 
             * Testcase to perform DVBT2 step-scanning by passing first/Last
             * parameter as HomeTS entries 
             */
            status = DVBT2_014_StepScanByFirstAndLastLockingEntries(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_016:
        {
            status = DVBT2_016_SignalLockByOtherTSParams();
        }
        break;
        
        case DVBT2_TESTCASE_017:
        {
            /* Testcase to perform the scanning for unlock frequencies */
            status = DVBT2_017_Dvbt2ScanningForUnlockFreqs();
        }
        break;

        case DVBT2_TESTCASE_018:
        {
            /* Testcase to perform normal DVBT scanning */
            status = DVBT2_018_NormalDvbtManualScanning();
        }
        break;

        case DVBT2_TESTCASE_019:
        case DVBT2_TESTCASE_020:
        {
            /* 
             * Perform DVBT scanning(both valid & Invalid entries) 
             * after DVBT2 entries got locked 
             */
            status = DVBT2_019_DvbtScanningAfterDvbt2Locked(testcase_id);
        }
        break;
            
        case DVBT2_TESTCASE_021:
        case DVBT2_TESTCASE_022:
        {
            /* 
             *  Perform DVBT2 scanning(both valid & Invalid entries) 
             *  after DVBT entries got locked 
             */
            status = DVBT2_021_Dvbt2ScanningAfterDvbtLocked(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_023:
        {
            /* 
             * Repeat the scanning with HomeTs entries after scanning by 
             * non homeTs entries 
             */
            status = DVBT2_023_RepeatScanWithHomeTsEntry();
        }
        break;

        case DVBT2_TESTCASE_024:
        case DVBT2_TESTCASE_025:
        case DVBT2_TESTCASE_026:
        {
            /* DVBT2 Scanning by set the incomplete network configs */
            status = DVBT2_024_ScanForIncompleteNetworkConfigs(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_027:
        case DVBT2_TESTCASE_028:
        case DVBT2_TESTCASE_029:
        case DVBT2_TESTCASE_030:
        case DVBT2_TESTCASE_031:
        case DVBT2_TESTCASE_032:
        case DVBT2_TESTCASE_033:
        case DVBT2_TESTCASE_034:
        case DVBT2_TESTCASE_035:
        case DVBT2_TESTCASE_036:
        case DVBT2_TESTCASE_037:
        {
            /* To generate array index value */
            indx   = (testcase_id % DVBT2_TESTCASE_027);
            /* DVBT2 scanning for various network configs */
            status = DVBT2_027_ScanForVariousNetworkSearchConfig(indx);
        }
        break;


        case DVBT2_TESTCASE_038:
        case DVBT2_TESTCASE_039:
        {
            /* Scanning by sending mis match table entry values */
            status = DVBT2_038_MisMatchInTableEntryValues(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_040:
        case DVBT2_TESTCASE_041:
        case DVBT2_TESTCASE_042:
        case DVBT2_TESTCASE_043:
        case DVBT2_TESTCASE_044:
        case DVBT2_TESTCASE_045:
        {
            /* Scanning by sending various descriptor parameters */
            status = DVBT2_040_ScanForVariousSearchTableParams(testcase_id);
        }
        break;


        case DVBT2_TESTCASE_046:
        {
            /* Initiate the DVBT2 scan without sending any parameters */
            status = DVBT2_046_ScanWithoutPassingEntryValues();
        }
        break;

        case DVBT2_TESTCASE_047:
        case DVBT2_TESTCASE_048:
        {
            /* Scanning by set network search config for invalid parameters */
            status = DVBT2_047_SetNetworkSearchConfigForInvalidParams(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_049:
        case DVBT2_TESTCASE_050:
        {
            /* DVBT2 network search for invalid parameters */
            status = DVBT2_049_NetworkSearchForInvalidParams(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_051:
        {
            /* Testcase to check the network name after DVBT2 scanning */
            status = DVBT2_051_CheckNetworkName();
        }
        break;

        case DVBT2_TESTCASE_052:
        case DVBT2_TESTCASE_053:
        case DVBT2_TESTCASE_054:
        {
            /* Testcase to check the tuner status which is locked or not */
            status = DVBT2_052_CheckTunerStatus(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_055:
        {
            /* Testcase to prepare the service list from NIT table */
            status = DVBT2_055_PrepareServiceListFromNIT();
        }
        break;

        case DVBT2_TESTCASE_056:
        {
            /* Testcase to perform MFN scanning */
            status = DVBT2_056_MFNScanning();
        }
        break;

        case DVBT2_TESTCASE_057:
        case DVBT2_TESTCASE_058:
        {
            /* Testcase to perform home network scan without smartcard */
            status = DVBT2_057_HomeNwScanWithoutSmartCard(testcase_id);
        }
        break;

        case DVBT2_TESTCASE_059:
        case DVBT2_TESTCASE_060:
        {
            /* Testcase to perform home network scan without RF connection */
            status = DVBT2_059_HomeNwScanWithoutRFConnection(testcase_id);
        }
        break;

        default:
        {
            DROID_CORE_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
            "TestSuite_DvbT2", "!!!!!! INVALID TESTCASE ID, testcase=[%d]",
            testcase_id));
        }
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TestSuite_DvbT2",
    "==========================<<<<<TESTCASE-EXIT>>>>>>STATUS=[%d]=============================",
    status));

    return(status);
}
