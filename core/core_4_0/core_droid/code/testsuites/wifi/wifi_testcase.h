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
*  Project Name        : DROID
*  Task/Module Name    : WIFI
*  File Name           : wifi_testcase.h
*  Author              : Goutamh
*  Originated          : 16/11/2011
*
*  Description         : function prototype and macros defined
*
**************************************************************************/

#ifndef _WIFI_TESTCASE_H_
#define _WIFI_TESTCASE_H_

#define WIFI_TESTCASE_001    (WIFI_TESTCASE_ID_BASE + 1)      /* 22101 */
#define WIFI_TESTCASE_002    (WIFI_TESTCASE_ID_BASE + 2)      /* 22102 */
#define WIFI_TESTCASE_003    (WIFI_TESTCASE_ID_BASE + 3)      /* 22103 */
#define WIFI_TESTCASE_004    (WIFI_TESTCASE_ID_BASE + 4)      /* 22104 */
#define WIFI_TESTCASE_005    (WIFI_TESTCASE_ID_BASE + 5)      /* 22105 */
#define WIFI_TESTCASE_006    (WIFI_TESTCASE_ID_BASE + 6)      /* 22106 */
#define WIFI_TESTCASE_007    (WIFI_TESTCASE_ID_BASE + 7)      /* 22107 */
#define WIFI_TESTCASE_008    (WIFI_TESTCASE_ID_BASE + 8)      /* 22108 */
#define WIFI_TESTCASE_009    (WIFI_TESTCASE_ID_BASE + 9)      /* 22109 */
#define WIFI_TESTCASE_010    (WIFI_TESTCASE_ID_BASE + 10)      /* 22110 */
#define WIFI_TESTCASE_011    (WIFI_TESTCASE_ID_BASE + 11)      /* 22111 */
#define WIFI_TESTCASE_012    (WIFI_TESTCASE_ID_BASE + 12)      /* 22112 */
#define WIFI_TESTCASE_013    (WIFI_TESTCASE_ID_BASE + 13)      /* 22113 */
#define WIFI_TESTCASE_014    (WIFI_TESTCASE_ID_BASE + 14)      /* 22114 */
#define WIFI_TESTCASE_015    (WIFI_TESTCASE_ID_BASE + 15)      /* 22115 */
#define WIFI_TESTCASE_016    (WIFI_TESTCASE_ID_BASE + 16)      /* 22116 */
#define WIFI_TESTCASE_017    (WIFI_TESTCASE_ID_BASE + 17)      /* 22117 */
#define WIFI_TESTCASE_018    (WIFI_TESTCASE_ID_BASE + 18)      /* 22118 */
#define WIFI_TESTCASE_019    (WIFI_TESTCASE_ID_BASE + 19)      /* 22119 */
#define WIFI_TESTCASE_020    (WIFI_TESTCASE_ID_BASE + 20)      /* 22120 */
#define WIFI_TESTCASE_021    (WIFI_TESTCASE_ID_BASE + 21)      /* 22121 */
#define WIFI_TESTCASE_022    (WIFI_TESTCASE_ID_BASE + 22)      /* 22122 */
#define WIFI_TESTCASE_023    (WIFI_TESTCASE_ID_BASE + 23)      /* 22123 */
#define WIFI_TESTCASE_024    (WIFI_TESTCASE_ID_BASE + 24)      /* 22124 */
#define WIFI_TESTCASE_025    (WIFI_TESTCASE_ID_BASE + 25)      /* 22125 */
#define WIFI_TESTCASE_026    (WIFI_TESTCASE_ID_BASE + 26)      /* 22126 */

STATUS WIFI_001_GetWifiDeviceNum(void);
STATUS WIFI_002_InitWifiDongle(void);
STATUS WIFI_003_PerformScanSuccess(void);
STATUS WIFI_004_GetScanResultSuccess(void);
STATUS WIFI_005_ConnectSuccess(void);
STATUS WIFI_006_ConnectDisconnectSuccess(void);
STATUS WIFI_007_ConnectDisconnectConnectSuccess(void);
STATUS WIFI_008_ScanTimeOutSuccess(void);
STATUS WIFI_009_GetAPInfoWithMacSuccess(void);
STATUS WIFI_010_GetScanResultWithInvalidRange(void);
STATUS WIFI_011_CancelScanAfterScanComplete(void);
STATUS WIFI_012_GetAPInfoBeforeScan(void);
STATUS WIFI_013_ConnectTimeOutSuccess(void);
STATUS WIFI_014_ScanTimeoutWithvalueZero(void);
STATUS WIFI_015_DongleDeInitialisationSuccess(void);
STATUS WIFI_016_ConnectTimeoutWithValueZero(void);
STATUS WIFI_017_GetScanEntriesBeforeScan(void);
STATUS WIFI_018_GetScanResultBeforeScan(void);
STATUS WIFI_019_ScanInProgressGetScanResult(void);
STATUS WIFI_020_ScanInProgressCancelScan(void);
STATUS WIFI_021_GetApInfoWithInvalidMAC(void);
STATUS WIFI_022_ManualConnectSuccess(void);
STATUS WIFI_023_ConnectThroughWEP64Success(void);
STATUS WIFI_024_ConnectThroughWEP128Success(void);
STATUS WIFI_025_ConnectThroughWPASuccess(void);
STATUS WIFI_026_ConnectThroughWPA2Success(void);

#endif /* _WIFI_TESTCASE_H_ */

