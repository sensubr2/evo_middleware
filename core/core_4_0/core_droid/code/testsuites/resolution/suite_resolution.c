/******************************************************************************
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
*******************************************************************************
*
*  Project Name        : DROID
*  Task/Module Name    : Resolution
*  File Name           : suite_resolution.c
*  Author              : Daniel Rex
*  Originated          : 26/04/2011
*
*  Description         : Gets the test case id and calls the corresponding
*                        testcase.
*
******************************************************************************/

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
#include "resolution_testcase.h"
#include "testsuite.h"


/* MACRO DECLARATIONS */

/* Test case ID for Test cases.Test case start id for reslution is 20901 */
#define RESOLUTION_TESTCASE_001 (RESOLUTION_TESTCASE_ID_START + 0)  /* 20901 */
#define RESOLUTION_TESTCASE_002 (RESOLUTION_TESTCASE_ID_START + 1)  /* 20902 */
#define RESOLUTION_TESTCASE_003 (RESOLUTION_TESTCASE_ID_START + 2)  /* 20903 */
#define RESOLUTION_TESTCASE_004 (RESOLUTION_TESTCASE_ID_START + 3)  /* 20904 */
#define RESOLUTION_TESTCASE_005 (RESOLUTION_TESTCASE_ID_START + 4)  /* 20905 */
#define RESOLUTION_TESTCASE_006 (RESOLUTION_TESTCASE_ID_START + 5)  /* 20906 */
#define RESOLUTION_TESTCASE_007 (RESOLUTION_TESTCASE_ID_START + 6)  /* 20907 */
#define RESOLUTION_TESTCASE_008 (RESOLUTION_TESTCASE_ID_START + 7)  /* 20908 */
#define RESOLUTION_TESTCASE_009 (RESOLUTION_TESTCASE_ID_START + 8)  /* 20909 */
#define RESOLUTION_TESTCASE_010 (RESOLUTION_TESTCASE_ID_START + 9)  /* 20910 */
#define RESOLUTION_TESTCASE_011 (RESOLUTION_TESTCASE_ID_START + 10) /* 20911 */
#define RESOLUTION_TESTCASE_012 (RESOLUTION_TESTCASE_ID_START + 11) /* 20912 */
#define RESOLUTION_TESTCASE_013 (RESOLUTION_TESTCASE_ID_START + 12) /* 20913 */
#define RESOLUTION_TESTCASE_014 (RESOLUTION_TESTCASE_ID_START + 13) /* 20914 */
#define RESOLUTION_TESTCASE_015 (RESOLUTION_TESTCASE_ID_START + 14) /* 20915 */
#define RESOLUTION_TESTCASE_016 (RESOLUTION_TESTCASE_ID_START + 15) /* 20916 */
#define RESOLUTION_TESTCASE_017 (RESOLUTION_TESTCASE_ID_START + 16) /* 20917 */
#define RESOLUTION_TESTCASE_018 (RESOLUTION_TESTCASE_ID_START + 17) /* 20918 */
#define RESOLUTION_TESTCASE_019 (RESOLUTION_TESTCASE_ID_START + 18) /* 20919 */
#define RESOLUTION_TESTCASE_020 (RESOLUTION_TESTCASE_ID_START + 19) /* 20920 */
#define RESOLUTION_TESTCASE_021 (RESOLUTION_TESTCASE_ID_START + 20) /* 20921 */
#define RESOLUTION_TESTCASE_022 (RESOLUTION_TESTCASE_ID_START + 21) /* 20922 */
#define RESOLUTION_TESTCASE_023 (RESOLUTION_TESTCASE_ID_START + 22) /* 20923 */
#define RESOLUTION_TESTCASE_024 (RESOLUTION_TESTCASE_ID_START + 23) /* 20924 */
#define RESOLUTION_TESTCASE_025 (RESOLUTION_TESTCASE_ID_START + 24) /* 20925 */
#define RESOLUTION_TESTCASE_026 (RESOLUTION_TESTCASE_ID_START + 25) /* 20926 */
#define RESOLUTION_TESTCASE_027 (RESOLUTION_TESTCASE_ID_START + 26) /* 20927 */
#define RESOLUTION_TESTCASE_028 (RESOLUTION_TESTCASE_ID_START + 27) /* 20928 */
#define RESOLUTION_TESTCASE_029 (RESOLUTION_TESTCASE_ID_START + 28) /* 20929 */
#define RESOLUTION_TESTCASE_030 (RESOLUTION_TESTCASE_ID_START + 29) /* 20930 */
#define RESOLUTION_TESTCASE_031 (RESOLUTION_TESTCASE_ID_START + 30) /* 20931 */
#define RESOLUTION_TESTCASE_032 (RESOLUTION_TESTCASE_ID_START + 31) /* 20932 */
#define RESOLUTION_TESTCASE_033 (RESOLUTION_TESTCASE_ID_START + 32) /* 20933 */
#define RESOLUTION_TESTCASE_034 (RESOLUTION_TESTCASE_ID_START + 33) /* 20934 */
#define RESOLUTION_TESTCASE_035 (RESOLUTION_TESTCASE_ID_START + 34) /* 20935 */
#define RESOLUTION_TESTCASE_036 (RESOLUTION_TESTCASE_ID_START + 35) /* 20936 */
#define RESOLUTION_TESTCASE_037 (RESOLUTION_TESTCASE_ID_START + 36) /* 20937 */
#define RESOLUTION_TESTCASE_038 (RESOLUTION_TESTCASE_ID_START + 37) /* 20938 */
#define RESOLUTION_TESTCASE_039 (RESOLUTION_TESTCASE_ID_START + 38) /* 20939 */
#define RESOLUTION_TESTCASE_040 (RESOLUTION_TESTCASE_ID_START + 39) /* 20940 */
#define RESOLUTION_TESTCASE_041 (RESOLUTION_TESTCASE_ID_START + 40) /* 20941 */
#define RESOLUTION_TESTCASE_042 (RESOLUTION_TESTCASE_ID_START + 41) /* 20942 */
#define RESOLUTION_TESTCASE_043 (RESOLUTION_TESTCASE_ID_START + 42) /* 20943 */
#define RESOLUTION_TESTCASE_044 (RESOLUTION_TESTCASE_ID_START + 43) /* 20944 */
#define RESOLUTION_TESTCASE_045 (RESOLUTION_TESTCASE_ID_START + 44) /* 20945 */
#define RESOLUTION_TESTCASE_046 (RESOLUTION_TESTCASE_ID_START + 45) /* 20946 */
#define RESOLUTION_TESTCASE_047 (RESOLUTION_TESTCASE_ID_START + 46) /* 20947 */
#define RESOLUTION_TESTCASE_048 (RESOLUTION_TESTCASE_ID_START + 47) /* 20948 */
#define RESOLUTION_TESTCASE_049 (RESOLUTION_TESTCASE_ID_START + 48) /* 20949 */
#define RESOLUTION_TESTCASE_050 (RESOLUTION_TESTCASE_ID_START + 49) /* 20950 */
#define RESOLUTION_TESTCASE_051 (RESOLUTION_TESTCASE_ID_START + 50) /* 20951 */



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


/* GLOBAL FUNCTION IMPLEMENTATIONS */
/******************************************************************************
*
*  Function Name :  TestSuite_Resolution
*
*  Description   :  This function calls the testcases according to the test case
*                   id passed to the function.
*
*  Param[in]     :  ULONG testcase_id, gives test case id.
*
*  Return        :  status - OK / NOT_OK.
*                   Returns OK if the test case function returns OK else
*                   returns NOT_OK if the test case function returns NOT_OK.
*
******************************************************************************/
STATUS TestSuite_Resolution(ULONG testcase_id)
{
    STATUS status = NOT_OK;

    DROID_CORE_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, \
                     "TestSuite_Resolution",              \
                     "TestCase_ID:[%d]", testcase_id));

    switch(testcase_id)
    {
        case RESOLUTION_TESTCASE_001:
        {
            /* testcase to set the resolution to 576i for HDMI_AV_PORT */
            status = RESOLUTION_001_SetResolutionTo576iHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_002:
        {
            /* testcase to set the resolution to 576p for HDMI_AV_PORT */
            status = RESOLUTION_002_SetResolutionTo576pHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_003:
        {
            /* testcase to set the resolution to 720p for HDMI_AV_PORT */
            status = RESOLUTION_003_SetResolutionTo720pHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_004:
        {
            /* testcase to set the resolution to 1080i for HDMI_AV_PORT */
            status = RESOLUTION_004_SetResolutionTo1080iHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_005:
        {
            /* testcase to set the resolution to 576i for YPrPb_AV_PORT */
            status = RESOLUTION_005_SetResolutionTo576iYPrPbPort(testcase_id);
        }
        break;


        case RESOLUTION_TESTCASE_006:
        {
            /* testcase to set the resolution to 576p for YPrPb_AV_PORT */
            status = RESOLUTION_006_SetResolutionTo576pYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_007:
        {
            /* testcase to set the resolution to 720p for YPrPb_AV_PORT */
            status = RESOLUTION_007_SetResolutionTo720pYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_008:
        {
            /* testcase to set the resolution to 1080i for YPrPb_AV_PORT */
            status = RESOLUTION_008_SetResolutionTo1080iYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_009:
        {
            /* testcase to change the resolution from 576i to 576p for HDMI_AV_PORT */
            status = RESOLUTION_009_ChangeResolution576iTo576pInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_010:
        {
            /* testcase to change the resolution from 576i to 720p for HDMI_AV_PORT */
            status = RESOLUTION_010_ChangeResolution576iTo720pInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_011:
        {
            /* testcase to change the resolution from 576i to 1080i for HDMI_AV_PORT */
            status = RESOLUTION_011_ChangeResolution576iTo1080iInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_012:
        {
            /* testcase to change the resolution from 576p to 576i for HDMI_AV_PORT */
            status = RESOLUTION_012_ChangeResolution576pTo576iInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_013:
        {
            /* testcase to change the resolution from 576p to 720p for HDMI_AV_PORT */
            status = RESOLUTION_013_ChangeResolution576pTo720pInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_014:
        {
            /* testcase to change the resolution from 576p to 1080i for HDMI_AV_PORT */
            status = RESOLUTION_014_ChangeResolution576pTo1080iInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_015:
        {
            /* testcase to change the resolution from 720p to 576i for HDMI_AV_PORT */
            status = RESOLUTION_015_ChangeResolution720pTo576iInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_016:
        {
            /* testcase to change the resolution from 720p to 576p for HDMI_AV_PORT */
            status = RESOLUTION_016_ChangeResolution720pTo576pInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_017:
        {
            /* testcase to change the resolution from 720p to 1080i for HDMI_AV_PORT */
            status = RESOLUTION_017_ChangeResolution720pTo1080iInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_018:
        {
            /* testcase to change the resolution from 1080i to 576i for HDMI_AV_PORT */
            status = RESOLUTION_018_ChangeResolution1080iTo576iInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_019:
        {
            /* testcase to change the resolution from 1080i to 576p for HDMI_AV_PORT */
            status = RESOLUTION_019_ChangeResolution1080iTo576pInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_020:
        {
            /* testcase to change the resolution from 1080i to 720p for HDMI_AV_PORT */
            status = RESOLUTION_020_ChangeResolution1080iTo720pInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_021:
        {
            /* testcase to change the resolution from 576i to 576p for YPrPb_AV_PORT */
            status = RESOLUTION_021_ChangeResolution576iTo576pInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_022:
        {
            /* testcase to change the resolution from 576i to 720p for YPrPb_AV_PORT */
            status = RESOLUTION_022_ChangeResolution576iTo720pInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_023:
        {
            /* testcase to change the resolution from 576i to 1080i for YPrPb_AV_PORT */
            status = RESOLUTION_023_ChangeResolution576iTo1080iInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_024:
        {
            /* testcase to change the resolution from 576p to 576i for YPrPb_AV_PORT */
            status = RESOLUTION_024_ChangeResolution576pTo576iInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_025:
        {
            /* testcase to change the resolution from 576p to 720p for YPrPb_AV_PORT */
            status = RESOLUTION_025_ChangeResolution576pTo720pInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_026:
        {
            /* testcase to change the resolution from 576p to 1080i for YPrPb_AV_PORT */
            status = RESOLUTION_026_ChangeResolution576pTo1080iInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_027:
        {
            /* testcase to change the resolution from 720p to 576i for YPsrPb_AV_PORT */
            status = RESOLUTION_027_ChangeResolution720pTo576iInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_028:
        {
            /* testcase to change the resolution from 720p to 576p for YPrPb_AV_PORT */
            status = RESOLUTION_028_ChangeResolution720pTo576pInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_029:
        {
            /* testcase to change the resolution from 720p to 1080i for YPrPb_AV_PORT */
            status = RESOLUTION_029_ChangeResolution720pTo1080iInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_030:
        {
            /* testcase to change the resolution from 1080i to 576i for YPrPb_AV_PORT */
            status = RESOLUTION_030_ChangeResolution1080iTo576iInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_031:
        {
            /* testcase to change the resolution from 1080i to 576p for YPrPb_AV_PORT */
            status = RESOLUTION_031_ChangeResolution1080iTo576pInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_032:
        {
            /* testcase to change the resolution from 1080i to 720p for YPrPb_AV_PORT */
            status = RESOLUTION_032_ChangeResolution1080iTo720pInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_033:
        {
            /* Test case to set the resolution to 576i for HD Port, go to stand by and come
             * out of stand by and check the resolution*/
            status = RESOLUTION_033_SetResolTo576iGoToStandByCheckResolInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_034:
        {
            /* Test case to set the resolution to 576p for HD Port, go to stand by and come
             * out of stand by and check the resolution*/
            status = RESOLUTION_034_SetResolTo576pGoToStandByCheckResolInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_035:
        {
            /* Test case to set the resolution to 720p for HD Port, go to stand by and come
             * out of stand by and check the resolution*/
            status = RESOLUTION_035_SetResolTo720pGoToStandByCheckResolInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_036:
        {
            /* Test case to set the resolution to 1080i for HD Port, go to stand by and come
             * out of stand by and check the resolution*/
            status = RESOLUTION_036_SetResolTo1080iGoToStandByCheckResolInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_037:
        {
            /* Test case to set the resolution to 576i for YPrPb Port, go to stand by and come
             * out of stand by and check the resolution*/
            status = RESOLUTION_037_SetResolTo576iGoToStandByCheckResolInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_038:
        {
            /* Test case to set the resolution to 576p for YPrPb Port, go to stand by and come
             * out of stand by and check the resolution*/
            status = RESOLUTION_038_SetResolTo576pGoToStandByCheckResolInYPrPbPort(testcase_id);
        }
        break;


        case RESOLUTION_TESTCASE_039:
        {
            /* Test case to set the resolution to 720p for YPrPb Port, go to stand by and come
             * out of stand by and check the resolution*/
            status = RESOLUTION_039_SetResolTo720pGoToStandByCheckResolInYPrPbPort(testcase_id);
        }
        break;


        case RESOLUTION_TESTCASE_040:
        {
            /* Test case to set the resolution to 1080i for YPrPb Port, go to stand by and come
             * out of stand by and check the resolution*/
            status = RESOLUTION_040_SetResolTo1080iGoToStandByCheckResolInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_041:
        {
            /* Test case to set the resolution to 576i for HD Port, twice */
            status = RESOLUTION_041_SetResolTo576iTwiceInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_042:
        {
            /* Test case to set the resolution to 576p for HD Port, twice */
            status = RESOLUTION_042_SetResolTo576pTwiceInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_043:
        {
            /* Test case to set the resolution to 720p for HD Port, twice */
            status = RESOLUTION_043_SetResolTo720pTwiceInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_044:
        {
            /* Test case to set the resolution to 1080i for HD Port, twice */
            status = RESOLUTION_044_SetResolTo1080iTwiceInHDPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_045:
        {
            /* Test case to set the resolution to 576i for YPrPb Port, twice */
            status = RESOLUTION_045_SetResolTo576iTwiceInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_046:
        {
            /* Test case to set the resolution to 576p for YPrPb Port, twice */
            status = RESOLUTION_046_SetResolTo576pTwiceInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_047:
        {
            /* Test case to set the resolution to 720p for YPrPb Port, twice */
            status = RESOLUTION_047_SetResolTo720pTwiceInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_048:
        {
            /* Test case to set the resolution to 1080i for YPrPb Port, twice */
            status = RESOLUTION_048_SetResolTo1080iTwiceInYPrPbPort(testcase_id);
        }
        break;

        case RESOLUTION_TESTCASE_049:
        {
            /* Test case to set the resolution to 4K for HDMI  Port  */
            status = RESOLUTION_049_SetResolutionTo4KHDPort(testcase_id);
        }
        break;
		case RESOLUTION_TESTCASE_050:
        {
            /* Test case to set the EEDID Override mode to False */
            status = RESOLUTION_050_Disable_EDID_Preference(testcase_id);
        }
        break;

		case RESOLUTION_TESTCASE_051:
		{
            /* Test case to set the EEDID Override mode to TRUE */
			status = RESOLUTION_051_Enable_EDID_Preference(testcase_id);
		}
		break;

        default:
        break;
    }

    DROID_CORE_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "TestSuite_Resolution",\
                "status:[%d]", status));

    return(status);
}


/* STATIC FUNCTION IMPLEMENTATIONS */
/* none */

