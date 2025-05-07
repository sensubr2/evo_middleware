/****************************Copyright (c) 2010  : NDS********************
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
*************************************************************************
*
*  Project Name        : Core-DROID
*  Task/Module Name    : DVBT2 Terrestrial scanning testcases
*  File Name           : dvbt2_testcase.h
*  Author              : Manjunath B
*  Originated          : 02/01/2012
*
*  Description         : function prototype and macros defined
*
**************************************************************************/
#ifndef _DVBT2_TESTCASE_H_
#define _DVBT2_TESTCASE_H_


/* MACRO DECLARATIONS */
/* Test case ID for DVBT2 Test cases. Test case ID starts from 22001 */
#define DVBT2_TESTCASE_001   (DVBT2_TESTCASE_ID_BASE + 1)   /* Testcase-ID 22001 */
#define DVBT2_TESTCASE_002   (DVBT2_TESTCASE_ID_BASE + 2)   /* Testcase-ID 22002 */
#define DVBT2_TESTCASE_003   (DVBT2_TESTCASE_ID_BASE + 3)   /* Testcase-ID 22003 */
#define DVBT2_TESTCASE_004   (DVBT2_TESTCASE_ID_BASE + 4)   /* Testcase-ID 22004 */
#define DVBT2_TESTCASE_005   (DVBT2_TESTCASE_ID_BASE + 5)   /* Testcase-ID 22005 */
#define DVBT2_TESTCASE_006   (DVBT2_TESTCASE_ID_BASE + 6)   /* Testcase-ID 22006 */
#define DVBT2_TESTCASE_007   (DVBT2_TESTCASE_ID_BASE + 7)   /* Testcase-ID 22007 */
#define DVBT2_TESTCASE_008   (DVBT2_TESTCASE_ID_BASE + 8)   /* Testcase-ID 22008 */
#define DVBT2_TESTCASE_009   (DVBT2_TESTCASE_ID_BASE + 9)   /* Testcase-ID 22009 */
#define DVBT2_TESTCASE_010   (DVBT2_TESTCASE_ID_BASE + 10)  /* Testcase-ID 22010 */
#define DVBT2_TESTCASE_011   (DVBT2_TESTCASE_ID_BASE + 11)  /* Testcase-ID 22011 */
#define DVBT2_TESTCASE_012   (DVBT2_TESTCASE_ID_BASE + 12)  /* Testcase-ID 22012 */
#define DVBT2_TESTCASE_013   (DVBT2_TESTCASE_ID_BASE + 13)  /* Testcase-ID 22013 */
#define DVBT2_TESTCASE_014   (DVBT2_TESTCASE_ID_BASE + 14)  /* Testcase-ID 22014 */
#define DVBT2_TESTCASE_015   (DVBT2_TESTCASE_ID_BASE + 15)  /* Testcase-ID 22015 */
#define DVBT2_TESTCASE_016   (DVBT2_TESTCASE_ID_BASE + 16)  /* Testcase-ID 22016 */
#define DVBT2_TESTCASE_017   (DVBT2_TESTCASE_ID_BASE + 17)  /* Testcase-ID 22017 */
#define DVBT2_TESTCASE_018   (DVBT2_TESTCASE_ID_BASE + 18)  /* Testcase-ID 22018 */
#define DVBT2_TESTCASE_019   (DVBT2_TESTCASE_ID_BASE + 19)  /* Testcase-ID 22019 */
#define DVBT2_TESTCASE_020   (DVBT2_TESTCASE_ID_BASE + 20)  /* Testcase-ID 22020 */
#define DVBT2_TESTCASE_021   (DVBT2_TESTCASE_ID_BASE + 21)  /* Testcase-ID 22021 */
#define DVBT2_TESTCASE_022   (DVBT2_TESTCASE_ID_BASE + 22)  /* Testcase-ID 22022 */
#define DVBT2_TESTCASE_023   (DVBT2_TESTCASE_ID_BASE + 23)  /* Testcase-ID 22023 */
#define DVBT2_TESTCASE_024   (DVBT2_TESTCASE_ID_BASE + 24)  /* Testcase-ID 22024 */
#define DVBT2_TESTCASE_025   (DVBT2_TESTCASE_ID_BASE + 25)  /* Testcase-ID 22025 */
#define DVBT2_TESTCASE_026   (DVBT2_TESTCASE_ID_BASE + 26)  /* Testcase-ID 22026 */
#define DVBT2_TESTCASE_027   (DVBT2_TESTCASE_ID_BASE + 27)  /* Testcase-ID 22027 */
#define DVBT2_TESTCASE_028   (DVBT2_TESTCASE_ID_BASE + 28)  /* Testcase-ID 22028 */
#define DVBT2_TESTCASE_029   (DVBT2_TESTCASE_ID_BASE + 29)  /* Testcase-ID 22029 */
#define DVBT2_TESTCASE_030   (DVBT2_TESTCASE_ID_BASE + 30)  /* Testcase-ID 22030 */
#define DVBT2_TESTCASE_031   (DVBT2_TESTCASE_ID_BASE + 31)  /* Testcase-ID 22031 */
#define DVBT2_TESTCASE_032   (DVBT2_TESTCASE_ID_BASE + 32)  /* Testcase-ID 22032 */
#define DVBT2_TESTCASE_033   (DVBT2_TESTCASE_ID_BASE + 33)  /* Testcase-ID 22033 */
#define DVBT2_TESTCASE_034   (DVBT2_TESTCASE_ID_BASE + 34)  /* Testcase-ID 22034 */
#define DVBT2_TESTCASE_035   (DVBT2_TESTCASE_ID_BASE + 35)  /* Testcase-ID 22035 */
#define DVBT2_TESTCASE_036   (DVBT2_TESTCASE_ID_BASE + 36)  /* Testcase-ID 22036 */
#define DVBT2_TESTCASE_037   (DVBT2_TESTCASE_ID_BASE + 37)  /* Testcase-ID 22037 */
#define DVBT2_TESTCASE_038   (DVBT2_TESTCASE_ID_BASE + 38)  /* Testcase-ID 22038 */
#define DVBT2_TESTCASE_039   (DVBT2_TESTCASE_ID_BASE + 39)  /* Testcase-ID 22039 */
#define DVBT2_TESTCASE_040   (DVBT2_TESTCASE_ID_BASE + 40)  /* Testcase-ID 22040 */
#define DVBT2_TESTCASE_041   (DVBT2_TESTCASE_ID_BASE + 41)  /* Testcase-ID 22041 */
#define DVBT2_TESTCASE_042   (DVBT2_TESTCASE_ID_BASE + 42)  /* Testcase-ID 22042 */
#define DVBT2_TESTCASE_043   (DVBT2_TESTCASE_ID_BASE + 43)  /* Testcase-ID 22043 */
#define DVBT2_TESTCASE_044   (DVBT2_TESTCASE_ID_BASE + 44)  /* Testcase-ID 22044 */
#define DVBT2_TESTCASE_045   (DVBT2_TESTCASE_ID_BASE + 45)  /* Testcase-ID 22045 */
#define DVBT2_TESTCASE_046   (DVBT2_TESTCASE_ID_BASE + 46)  /* Testcase-ID 22046 */
#define DVBT2_TESTCASE_047   (DVBT2_TESTCASE_ID_BASE + 47)  /* Testcase-ID 22047 */
#define DVBT2_TESTCASE_048   (DVBT2_TESTCASE_ID_BASE + 48)  /* Testcase-ID 22048 */
#define DVBT2_TESTCASE_049   (DVBT2_TESTCASE_ID_BASE + 49)  /* Testcase-ID 22049 */
#define DVBT2_TESTCASE_050   (DVBT2_TESTCASE_ID_BASE + 50)  /* Testcase-ID 22050 */
#define DVBT2_TESTCASE_051   (DVBT2_TESTCASE_ID_BASE + 51)  /* Testcase-ID 22051 */
#define DVBT2_TESTCASE_052   (DVBT2_TESTCASE_ID_BASE + 52)  /* Testcase-ID 22052 */
#define DVBT2_TESTCASE_053   (DVBT2_TESTCASE_ID_BASE + 53)  /* Testcase-ID 22053 */
#define DVBT2_TESTCASE_054   (DVBT2_TESTCASE_ID_BASE + 54)  /* Testcase-ID 22054 */
#define DVBT2_TESTCASE_055   (DVBT2_TESTCASE_ID_BASE + 55)  /* Testcase-ID 22055 */
#define DVBT2_TESTCASE_056   (DVBT2_TESTCASE_ID_BASE + 56)  /* Testcase-ID 22056 */
#define DVBT2_TESTCASE_057   (DVBT2_TESTCASE_ID_BASE + 57)  /* Testcase-ID 22057 */
#define DVBT2_TESTCASE_058   (DVBT2_TESTCASE_ID_BASE + 58)  /* Testcase-ID 22058 */
#define DVBT2_TESTCASE_059   (DVBT2_TESTCASE_ID_BASE + 59)  /* Testcase-ID 22059 */
#define DVBT2_TESTCASE_060   (DVBT2_TESTCASE_ID_BASE + 60)  /* Testcase-ID 22060 */


        /******************************************************************
        *                DVBT2 Core Droid testcases
        *******************************************************************/

/* Testcase to perform Home n/w scan(StepScan/ManualScan) & 
 * tune to the different TS services
 */
STATUS DVBT2_001_HomeNetworkScanAndTuneDiffTSServices(ULONG testcase_id);

/* Testcase to Abort the step scan when the search is in progress */
STATUS DVBT2_005_AbortScanWhenSearchInProgress(ULONG testcase_id);

/* Testcase to Abort the step scan after the search is finished */
STATUS DVBT2_007_AbortHomeNetworkScanAfterSearch(void);

/* Testcase to perform home-network scan twice when previous search 
 * in progress 
 */
STATUS DVBT2_008_PerformHomeNetworkScanTwice(ULONG testcase_id);

/* Testcase to repeat the home network scan again  */
STATUS DVBT2_010_RepeatHomeNetworkScanAfterFinish(ULONG testcase_id);

/* Testcase to perform home network scan in standby mode */
STATUS DVBT2_012_HomeNetworkScanInStandByMode(void);

/* Goto standby mode when the search is in progress */
STATUS DVBT2_013_StandByModeWhenSearchInProgress(void);

/* Testcase to perform DVBT2 step-scanning by passing first/Last
 * parameter as HomeTS entries 
 */
STATUS DVBT2_014_StepScanByFirstAndLastLockingEntries(ULONG testcase_id);

/* Testcase to perform the scanning for OtherTs frequency */
STATUS DVBT2_016_SignalLockByOtherTSParams(void);

/* Testcase to perform the scanning for unlock frequency */
STATUS DVBT2_017_Dvbt2ScanningForUnlockFreqs(void);

/* Testcase to perform normal DVBT scanning */
STATUS DVBT2_018_NormalDvbtManualScanning(void);

/* Perform DVBT scanning(both valid & Invalid entries) 
 * after DVBT2 entries got locked 
 */
STATUS DVBT2_019_DvbtScanningAfterDvbt2Locked(ULONG testcase_id);

/* Perform DVBT2 scanning(both valid & Invalid entries) 
 * after DVBT entries got locked 
 */
STATUS DVBT2_021_Dvbt2ScanningAfterDvbtLocked(ULONG testcase_id);

/* Repeat the scanning with HomeTs entries after scanning by 
 * non homeTs entries 
 */
STATUS DVBT2_023_RepeatScanWithHomeTsEntry(void);

/* DVBT2 Scanning by set the incomplete network configs */
STATUS DVBT2_024_ScanForIncompleteNetworkConfigs(ULONG testcase_id);

/* DVBT2 scanning for various network configs */
STATUS DVBT2_027_ScanForVariousNetworkSearchConfig(UBYTE indx);

/* Scanning by sending mis match table entry values */
STATUS DVBT2_038_MisMatchInTableEntryValues(ULONG testcase_id);

/* Scanning by sending various descriptor parameters */
STATUS DVBT2_040_ScanForVariousSearchTableParams(ULONG testcase_id);

/* Initiate the DVBT2 scan without sending any parameters */
STATUS DVBT2_046_ScanWithoutPassingEntryValues(void);

/* Scanning by set network search config for invalid parameters */
STATUS DVBT2_047_SetNetworkSearchConfigForInvalidParams(ULONG testcase_id);

/* DVBT2 network search for invalid parameters */
STATUS DVBT2_049_NetworkSearchForInvalidParams(ULONG testcase_id);

/* Testcase to check the network name after DVBT2 scanning */
STATUS DVBT2_051_CheckNetworkName(void);

/* Testcase to check the tuner status which is locked or not */
STATUS DVBT2_052_CheckTunerStatus(ULONG testcase_id);

/* Testcase to prepare the service list from NIT table */
STATUS DVBT2_055_PrepareServiceListFromNIT(void);

/* Testcase to perform MFN scanning */
STATUS DVBT2_056_MFNScanning(void);

        /******************************************************************
        *                QC level testcases
        *******************************************************************/
/* Testcase to perform home network scan without smartcard */
STATUS DVBT2_057_HomeNwScanWithoutSmartCard(ULONG testcase_id);

/* Testcase to perform home network scan without RF connection */
STATUS DVBT2_059_HomeNwScanWithoutRFConnection(ULONG testcase_id);

#endif /* _DVBT2_TESTCASE_H_ */
