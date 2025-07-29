/************************************************************************ 
*Copyright (c) 2010    : NDS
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
*  Task/Module Name    : Resolution
*  File Name           : resolution_testcase.h
*  Author              : Daniel Rex
*  Originated          : 26/04/2011
*
*  Description         : function prototype and macros defined
***************************************************************************/

#ifndef _RESOLUTION_TESTCASE_H_
#define _RESOLUTION_TESTCASE_H_

/* Test case to set the resolution to 576i for HD Port */
STATUS RESOLUTION_001_SetResolutionTo576iHDPort(ULONG testcase_id);

/* Test case to set the resolution to 576p for HD Port */
STATUS RESOLUTION_002_SetResolutionTo576pHDPort(ULONG testcase_id);

/* Test case to set the resolution to 720p for HD Port */
STATUS RESOLUTION_003_SetResolutionTo720pHDPort(ULONG testcase_id);

/* Test case to set the resolution to 1080i for HD Port */
STATUS RESOLUTION_004_SetResolutionTo1080iHDPort(ULONG testcase_id);

/* Test case to set the resolution to 576i for YPrPb Port */
STATUS RESOLUTION_005_SetResolutionTo576iYPrPbPort(ULONG testcase_id);

/* Test case to set the resolution to 576p for YPrPb Port */
STATUS RESOLUTION_006_SetResolutionTo576pYPrPbPort(ULONG testcase_id);

/* Test case to set the resolution to 720p for YPrPb Port */
STATUS RESOLUTION_007_SetResolutionTo720pYPrPbPort(ULONG testcase_id);

/* Test case to set the resolution to 1080i for YPrPb Port */
STATUS RESOLUTION_008_SetResolutionTo1080iYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 576i to 576p for HD port */
STATUS RESOLUTION_009_ChangeResolution576iTo576pInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 576i to 720p for HD port */
STATUS RESOLUTION_010_ChangeResolution576iTo720pInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 576i to 1080i for HD port */
STATUS RESOLUTION_011_ChangeResolution576iTo1080iInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 576p to 576i for HD port */
STATUS RESOLUTION_012_ChangeResolution576pTo576iInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 576p to 720p for HD port */
STATUS RESOLUTION_013_ChangeResolution576pTo720pInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 576p to 1080i for HD port */
STATUS RESOLUTION_014_ChangeResolution576pTo1080iInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 720p to 576i for HD port */
STATUS RESOLUTION_015_ChangeResolution720pTo576iInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 720p to 576p for HD port */
STATUS RESOLUTION_016_ChangeResolution720pTo576pInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 720p to 1080i for HD port */
STATUS RESOLUTION_017_ChangeResolution720pTo1080iInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 1080i to 576i for HD port */
STATUS RESOLUTION_018_ChangeResolution1080iTo576iInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 1080i to 576p for HD port */
STATUS RESOLUTION_019_ChangeResolution1080iTo576pInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 1080i to 720p for HD port */
STATUS RESOLUTION_020_ChangeResolution1080iTo720pInHDPort(ULONG testcase_id);

/* Test case to change the resolution from 576i to 576p for YPrPb port */
STATUS RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 576i to 720p for YPrPb port */
STATUS RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 576i to 1080i for YPrPb port */
STATUS RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 576p to 576i for YPrPb port */
STATUS RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 576p to 720p for YPrPb port */
STATUS RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 576p to 1080i for YPrPb port */
STATUS RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 720p to 576i for YPrPb port */
STATUS RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 720p to 576p for YPrPb port */
STATUS RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 720p to 1080i for YPrPb port */
STATUS RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 1080i to 576i for YPrPb port */
STATUS RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 1080i to 576p for YPrPb port */
STATUS RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort(ULONG testcase_id);

/* Test case to change the resolution from 1080i to 576p for YPrPb port */
STATUS RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort(ULONG testcase_id);

/* Test case to set the resolution to 576i for HD Port, go to stand by and come
 * out of stand by and check the resolution*/
STATUS RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort(ULONG testcase_id);

/* Test case to set the resolution to 576p for HD Port, go to stand by and come
 * out of stand by and check the resolution*/
STATUS RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort(ULONG testcase_id);

/* Test case to set the resolution to 720p for HD Port, go to stand by and come
 * out of stand by and check the resolution*/
STATUS RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort(ULONG testcase_id);

/* Test case to set the resolution to 1080i for HD Port, go to stand by and come
 * out of stand by and check the resolution*/
STATUS RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort(ULONG testcase_id);

/* Test case to set the resolution to 576i for YPrPb Port, go to stand by and come
 * out of stand by and check the resolution*/
STATUS RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort(ULONG testcase_id);

/* Test case to set the resolution to 576p for YPrPb Port, go to stand by and come
 * out of stand by and check the resolution*/
STATUS RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort(ULONG testcase_id);

/* Test case to set the resolution to 720p for YPrPb Port, go to stand by and come
 * out of stand by and check the resolution*/
STATUS RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort(ULONG testcase_id);

/* Test case to set the resolution to 1080i for YPrPb Port, go to stand by and come
 * out of stand by and check the resolution*/
STATUS RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort(ULONG testcase_id);

/* Test case to set the resolution to 576i for HD Port, twice */
STATUS RESOLUTION_041_SetResolTo576iTwiceInHDPort(ULONG testcase_id);

/* Test case to set the resolution to 576p for HD Port, twice */
STATUS RESOLUTION_042_SetResolTo576pTwiceInHDPort(ULONG testcase_id);

/* Test case to set the resolution to 720p for HD Port, twice */
STATUS RESOLUTION_043_SetResolTo720pTwiceInHDPort(ULONG testcase_id);

/* Test case to set the resolution to 1080i for HD Port, twice */
STATUS RESOLUTION_044_SetResolTo1080iTwiceInHDPort(ULONG testcase_id);

/* Test case to set the resolution to 576i for YPrPb Port, twice */
STATUS RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort(ULONG testcase_id);

/* Test case to set the resolution to 576p for YPrPb Port, twice */
STATUS RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort(ULONG testcase_id);

/* Test case to set the resolution to 720p for YPrPb Port, twice */
STATUS RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort(ULONG testcase_id);

/* Test case to set the resolution to 1080i for YPrPb Port, twice */
STATUS RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort(ULONG testcase_id);


#endif /* _RESOLUTION_TESTCASE_H_ */

