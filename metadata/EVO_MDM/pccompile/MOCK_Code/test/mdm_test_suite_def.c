/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : MDM
*  Task/Module Name     :
*  File Name            : mdm_test_suite_def.c
*  Author               : Mahind PG
*  Originated           : 25/12/11
*
*  Description          : This file has all suites definations.
*
*******************************************************************************/
/* ANSI Includes */
#include <string.h>
#include <stdio.h>
#include <nds/xstd.h>
#include <stdlib.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"


/* MDM API Includes */
#include "apimdm.h"
#include "apitype.h"
#include "apiofs.h"
#include "sqlite3.h"

#include "CUnit.h"
#include "Basic.h"
#include "Automated.h"
#include "mdm_test_internal.h"
#include "mdm_mock_download.h"
#include "semaphore.h"



CU_ErrorCode CUNIT_MDM_Suite1(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIConfigDataAcqParam_Invalid[] = {
        { "1 :-Invalid Retrival Type", Test_APIConfigDataAcqParam_InvalidRetriveType},
        { "2 :-Invalid Asset Type", Test_APIConfigDataAcqParam_InvalidAssetType},
        { "3 :-Invalid Asset Property", Test_APIConfigDataAcqParam_InvalidAssetProperty},
        { "4 :-Invalid Localization Type", Test_APIConfigDataAcqParam_InvalidLocalizationType},
        { "5 :-Invalid Region ID", Test_APIConfigDataAcqParam_InvalidRegionCofig},
        { "6 :-NULL Param", Test_APIConfigDataAcqParam_NULLParams},
        { "7 :-Mismatch Src Type", Test_APIConfigDataAcqParam_MismatchSrcType},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite1[] = {
        { "1 :-APIMdmConfigureDataAcquisitionParam", suite3_init_func, suite3_cleanup_func,
                                                    Test_APIConfigDataAcqParam_Invalid },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite1);
    suite_num = 1;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_MDM_Suite2(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIConfigDataAcqParam_Proper[] = {
        { "1 :-Proper Values", Test_APIConfigDataAcqParam_ProperValue},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite2[] = {
        { "2 :-APIMdmConfigureDataAcquisitionParam", suite4_init_func, suite4_cleanup_func,
                                                    Test_APIConfigDataAcqParam_Proper },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite2);
    suite_num = 2;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_MDM_Suite3(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo TestAPIMdmClearDataAcquisitionParam[] = {
        { "1 :-NULL Param", Test_APIClearDataAcqParam_NULLParam},
        { "2 :-Invalid Src Type", Test_APIClearDataAcqParam_InvalidSrcType},
        { "3 :-Invalid Asset Type", Test_APIClearDataAcqParam_InvalidAssetType},
        { "4 :-Invalid Asset Property", Test_APIClearDataAcqParam_InvalidAssetProperty},
        { "5 :-Proper Values", Test_APIClearDataAcqParam},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite3[] = {
        { "5:APIMdmClearDataAcquisitionParam", suite5_init_func, suite5_cleanup_func,
                                                    TestAPIMdmClearDataAcquisitionParam },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite3);
    suite_num = 3;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;

}


CU_ErrorCode CUNIT_MDM_Suite4(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIMdmRequestMetaData[] = {
        { "1 :-NULL DataConfig", Test_APIMdmRequestMetaData_NULLDataConfig},
        { "2 :-NULL DataInfo", Test_APIMdmRequestMetaData_NULLDataInfo},
        { "3 :-NULL LocatorDetails", Test_APIMdmRequestMetaData_NULLDataInfo},
        { "4 :-Invalid Asset Type", Test_APIMdmRequestMetaData_InvalidAssetType},
        { "5 :-Invalid Asset Property", Test_APIMdmRequestMetaData_InvalidAssetProperty},
        { "6 :-NULL Locator Handle", Test_APIMdmRequestMetaData_NULLLocatorHandle},
        { "7 :-NULL Listner", Test_APIMdmRequestMetaData_NULLListner},
        { "8 :-NULL RequestHandle", Test_APIMdmRequestMetaData_NULLRequestHandle},
        { "9 :-Invalid Locator Type", Test_APIMdmRequestMetaData_InvalidLocatorType},
        { "10 :--ondemand image Type- NoStorage", Test_TNL_RequestMetaData_FGData_NoStorage},
        { "11 :--ondemand image Type-FDDataAvailable", Test_TNL_RequestMetaData_FDDataAvailable_Storage},
        { "12 :--ondemand image Type- FDDataUnAvailable", Test_TNL_RequestMetaData_FDDataUnAvailable_Storage},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite4[] = {
        { "4:-APIMdmRequestMetaData", suite6_init_func, suite6_cleanup_func,
                                                    Test_APIMdmRequestMetaData },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite4);
    suite_num = 4;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_MDM_Suite5(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIMdmDestroyData[] = {
        { "1 :-Invalid Handle", Test_APIMdmDestroyData_InvalidHandle},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite5[] = {
        { "5 :-APIMdmDestroyData", suite7_init_func, suite7_cleanup_func,
                                                    Test_APIMdmDestroyData },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite5);
    suite_num = 5;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;

}

CU_ErrorCode CUNIT_MDM_Suite6(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIMdmGetDownloadStatus[] = {
        { "1 :-Invalid Asset Type", Test_APIMdmGetDownloadStatus_InvalidAssetType},
        { "2 :-Invalid Asset Property", Test_APIMdmGetDownloadStatus_InvalidAssetProperty},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite6[] = {
        { "6 :-APIMdmGetDownloadStatus", suite8_init_func, suite8_cleanup_func,
                                                    Test_APIMdmGetDownloadStatus },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite6);
    suite_num = 6;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_Suite7(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_BootUpScenario_struct[] = {
        { "1 :-TOC BUILD AND IMAGE DOWNLOAD", TEST_Normal_Build},
        { "2 :-SuspendResumeBuild", TEST_Normal_SuspendResumeBuild},
        { "3 :-SuspendAndResumeDuringTocRequest", Test_TNL_APIMdmSuspendAndResumeDuringTocRequest},
        { "4 :-SuspendAndResumeDuringImageDownloading", Test_TNL_SuspendAndResumeDuringImageDownloading},
        { "5 :-Version-Updates", TEST_Version_Build},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite7[] = {
        { "7 :-BG Scenarios", suite9_init_func, suite9_cleanup_func,
                                                    Test_BootUpScenario_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite7);
    suite_num = 7;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_MRDVR_Suite1(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR MetaData Request And Destroy", test_MRDVR_MetaDataRequestAndDestroy},
        { "2: MRDVR Create Request And Destroy", test_MRDVR_CreateRequestAndDestroy},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite14[] = {
        { "MRDVR 1 : MRDVR_BasicDataFlow",
                                suite14_init_func, suite14_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite14);
    suite_num = 14;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}




CU_ErrorCode CUNIT_MDM_MRDVR_Suite2(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR TWO MetaData Handle Create And Destroy", test_MRDVR_TwoMetaDataHandleCreateAndDestroy},
        { "2: MRDVR TWO Request Handle Create And Destroy", test_MRDVR_TwoReqestHandleCreateAndDestroy},
        { "3: MRDVR TWO MetaData Handle ONE Request Configure", test_MRDVR_TwoMetaDataHandleOneRequestHandleConfigure},
        { "4: MRDVR TWO MetaData Handle ONE Request Configure Cancel Reuse", test_MRDVR_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse},
        { "5: MRDVR ONE MetaData Handle TWO Request Configure", test_MRDVR_OneMetaDataHandleTwoRequestHandleConfigure},
        { "6: MRDVR ONE MetaData Handle ONE Request Configure Filter Twice", test_MRDVR_OneMetaDataOneRequestConfigureFilterTwice},
        { "7: MRDVR ONE MetaData Handle ONE Request Configure Filter TwiceCancel Reuse", test_MRDVR_OneMetaDataOneRequestConfigureFilterTwiceCancelReuse},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite15[] = {
        { "MRDVR 2 : MRDVR Multi MetaData AND RequestHandles",
                                suite15_init_func, suite15_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite15);
    suite_num = 15;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_MRDVR_Suite3(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR Perform Base ContentData", test_MRDVR_PerformBaseContentData},
        { "2: MRDVR Callback Base ContentData", test_MRDVR_CallbackBaseContentData},
        { "3: MRDVR Get Count Base ContentData", test_MRDVR_GetCountBaseContentData},
        { "4: MRDVR Get Sub Handles Base ContentData", test_MRDVR_GetSubHandlesBaseContentData},
        { "5: MRDVR Retrieve Base ContentData", test_MRDVR_RetrieveBaseContentData},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite16[] = {
        { "MRDVR 3 : MRDVR_Retrieve Base Content Data",
                                suite16_init_func, suite16_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite16);
    suite_num = 16;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}



CU_ErrorCode CUNIT_MDM_MRDVR_Suite4(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR Get Count ForGenreInfo", test_MRDVR_GetCountForGenreInfo},
        { "2: MRDVR Get Sub Handles ForGenreInfo", test_MRDVR_GetSubHandlesForGenreInfo},
        { "3: MRDVR Retrieve ForGenreInfo", test_MRDVR_RetrieveForGenreInfo},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite17[] = {
        { "MRDVR 4 : MRDVR_Retrieve Get Genre Info",
                                suite17_init_func, suite17_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite17);
    suite_num = 17;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_MRDVR_Suite5(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR Get Count For PurchaseInfo", test_MRDVR_GetCountForPurchaseInfo},
        { "2: MRDVR Get Sub Handles For PurchaseInfo", test_MRDVR_GetSubHandlesForPurchaseInfo},
        { "3: MRDVR Retrieve For PurchaseInfo", test_MRDVR_RetrieveForPurchaseInfo},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite18[] = {
        { "MRDVR 5 : MRDVR_Retrieve Get PurchaseInfo",
                                suite18_init_func, suite18_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite18);
    suite_num = 18;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_MRDVR_Suite6(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR Retrieve Data For BookingType", test_MRDVR_RetrieveForBookingType},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite19[] = {
        { "MRDVR 6 : MRDVR_Retrieve Get BookingType",
                                suite19_init_func, suite19_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite19);
    suite_num = 19;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_MRDVR_Suite7(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR Retrieve Data For Record Status", test_MRDVR_RetrieveForRecordStatus},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite20[] = {
        { "MRDVR 7 : MRDVR_Retrieve Get Record Status",
                                suite20_init_func, suite20_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite20);
    suite_num = 20;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}



CU_ErrorCode CUNIT_MDM_MRDVR_Suite8(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR Free Response Handling", test_MRDVR_FreeResponseHandling},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite21[] = {
        { "MRDVR 8 : MRDVR Response Handling",
                                suite21_init_func, suite21_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite21);
    suite_num = 21;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}



CU_ErrorCode CUNIT_MDM_MRDVR_Suite9(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR Retrieve Synopsis", test_MRDVR_RetrieveSynopsis},
        { "2: MRDVR Retrieve Content Instance Delievery", test_MRDVR_RetrieveContentInstanceDelievery},
        { "3: MRDVR Retrieve Object ID", test_MRDVR_RetrieveObjectID},
        { "4: MRDVR Retrieve Channel Name", test_MRDVR_RetrieveChannelName},
        { "5: MRDVR Retrieve Disk Quota Name", test_MRDVR_RetrieveDiskQuotaName},
        { "6: MRDVR Retrieve CRID Info", test_MRDVR_RetrieveCRID_Info},
        { "7: MRDVR Retrieve OPPV Code", test_MRDVR_RetrieveOPPV_Code},
        { "8: MRDVR Retrieve Content URL", test_MRDVR_RetrieveContentURL},
        { "9: MRDVR Retrieve Reported_Viewed", test_MRDVR_Reported_Viewed},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite22[] = {
        { "MRDVR 9 : MRDVR Retrieve [SYSTEM STRING] Properties",
                                suite22_init_func, suite22_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite22);
    suite_num = 22;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}




CU_ErrorCode CUNIT_MDM_MRDVR_Suite10(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1 : MRDVR Retrieve Program ID", test_MRDVR_RetrieveProgramID},
//        { "4: MRDVR Retrieve PDL Properties", test_MRDVR_RetrievePDLProperties},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite23[] = {
        { "MRDVR 10 : MRDVR Retrieve [SYSTEM LOCATOR] Properties",
                                suite23_init_func, suite23_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite23);
    suite_num = 23;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}




CU_ErrorCode CUNIT_MDM_MRDVR_Suite11(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1 : MRDVR Retrieve Recorded Start Time", test_MRDVR_RetrieveRecordedStartTime},
        { "2 : MRDVR Retrieve Booking Time", test_MRDVR_RetrieveBookngTime},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite24[] = {
        { "MRDVR 11 : MRDVR Retrieve [SYSTEM START DATE TIME] Properties",
                                suite24_init_func, suite24_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite24);
    suite_num = 24;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}





CU_ErrorCode CUNIT_MDM_MRDVR_Suite12(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1 : MRDVR Retrieve Channel Numer", test_MRDVR_RetrieveChannelNumber},
        { "2 : MRDVR Retrieve Content Status", test_MRDVR_RetrieveContentStatus},
        { "3 : MRDVR Retrieve Record Size", test_MRDVR_RetrieveRecordSize},
        { "4 : MRDVR Retrieve Record Duration", test_MRDVR_RetrieveRecordDuration},
        { "5 : MRDVR Retrieve Last Playback Position", test_MRDVR_RetrieveLastPlaybackPosition},
        { "6 : MRDVR Retrieve Record Exception Code", test_MRDVR_RetrieveRecordExceptionCode},
        { "7 : MRDVR Retrieve Reminder Status", test_MRDVR_RetrieveReminderStatus},
        { "8 : MRDVR Retrieve Download Status", test_MRDVR_RetrieveDownloadStatus},
        { "9 : MRDVR Retrieve Download Exception Code", test_MRDVR_RetrieveDownloadExceptionCode},
        { "10: MRDVR Retrieve Disk Estimated Size", test_MRDVR_DiskEstimatedSize},
        { "11 : MRDVR Retrieve Service Type", test_MRDVR_RetrieveServiceType},
        { "12: MRDVR Retrieve PDL Content Type", test_MRDVR_RetrievePDLContentType},
        { "13: MRDVR Retrieve OfferId", test_MRDVR_RetrieveOfferId},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite25[] = {
        { "MRDVR 12 : MRDVR Retrieve [ULONG] Properties",
                                suite25_init_func, suite25_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite25);
    suite_num = 25;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}




CU_ErrorCode CUNIT_MDM_MRDVR_Suite13(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR Retrieve RESTRICTED Flag", test_MRDVR_RetrieveRestrictedFlag},
        { "2: MRDVR Retrieve PLAYING Flag", test_MRDVR_RetrievePlayingFlag},
        { "3: MRDVR Retrieve KEEP Flag", test_MRDVR_RetrieveKeepFlag},
        { "4: MRDVR Retrieve LOCKED Flag", test_MRDVR_RetrieveLockedFlag},
        { "5: MRDVR Retrieve VIEWED Flag", test_MRDVR_RetrieveViewedFlag},
        { "6: MRDVR Retrieve Playback Available Status", test_MRDVR_RetrievePlayingAvailableStatus},
        { "7: MRDVR Retrieve IS_FULLY_VIEWED Flag", test_MRDVR_RetrieveIS_FULLY_ViewedFlag},
        { "8: MRDVR Retrieve IS_HEP_PURCHASED Flag", test_MRDVR_RetrieveIS_HEP_PURCHASED},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite26[] = {
        { "MRDVR 13 : MRDVR Retrieve [BOOL] Properties",
                                suite26_init_func, suite26_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite26);
    suite_num = 26;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}





CU_ErrorCode CUNIT_MDM_MRDVR_Suite14(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR NOT OK Callback ", test_MRDVR_FailureCallback_NAV_NOT_OK},
        { "2: MRDVR EMPTY Callback ", test_MRDVR_FailureCallback_NAV_EMPTY},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite27[] = {
        { "MRDVR 14 : MRDVR FAILURE Callback",
                                suite27_init_func, suite27_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite27);
    suite_num = 27;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}





CU_ErrorCode CUNIT_MDM_MRDVR_Suite15(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_MRDVR_struct[] = {
        { "1: MRDVR Retrieve Content DRM Flags ", test_MRDVR_RetrieveContentDRMFlags},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite28[] = {
        { "MRDVR 15 : MRDVR Retrieve Content DRM Flags",
                                suite28_init_func, suite28_cleanup_func,
                                test_MRDVR_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite28);
    suite_num = 28;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_PCDB_Suite1(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_PCDB_struct[] = {
        { "1: PCDB Perform Base ContentData", test_PCDB_PerformBaseContentData},
        { "2: PCDB Callback Base ContentData", test_PCDB_CallbackBaseContentData},
        { "3: PCDB Get Count Base ContentData", test_PCDB_GetCountBaseContentData},
        { "4: PCDB Get Sub Handles Base ContentData", test_PCDB_GetSubHandlesBaseContentData},
        { "5: PCDB Retrieve Base ContentData", test_PCDB_RetrieveBaseContentData},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite29[] = {
        { "PCDB 1 : PCDB_Retrieve Base Content Data",
                                suite29_init_func, suite29_cleanup_func,
                                test_PCDB_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite29);
    suite_num = 29;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_PCDB_Suite2(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_PCDB_struct[] = {
#if 0
        { "1: PCDB Retrieve RESTRICTED Flag", test_PCDB_RetrieveRestrictedFlag},
#endif /* #if 0 */
        { "2: PCDB Retrieve PLAYING Flag", test_PCDB_RetrievePlayingFlag},
        { "3: PCDB Retrieve KEEP Flag", test_PCDB_RetrieveKeepFlag},
        { "4: PCDB Retrieve LOCKED Flag", test_PCDB_RetrieveLockedFlag},
        { "5: PCDB Retrieve VIEWED Flag", test_PCDB_RetrieveViewedFlag},
#if 0
        { "6: PCDB Retrieve Playback Available Status", test_PCDB_RetrievePlayingAvailableStatus},
#endif /* #if 0 */
        { "7: PCDB Retrieve IS_FULLY_VIEWED Flag", test_PCDB_RetrieveIS_FULLY_ViewedFlag},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite30[] = {
        { "PCDB 2 : PCDB Retrieve [BOOL] Properties",
                                suite30_init_func, suite30_cleanup_func,
                                test_PCDB_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite30);
    suite_num = 30;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_PCDB_Suite3(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_PCDB_struct[] = {
        { "1: PCDB Get Count ForGenreInfo", test_PCDB_GetCountForGenreInfo},
        { "2: PCDB Get Sub Handles ForGenreInfo", test_PCDB_GetSubHandlesForGenreInfo},
        { "3: PCDB Retrieve ForGenreInfo", test_PCDB_RetrieveForGenreInfo},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite31[] = {
        { "PCDB 3 : PCDB Retrieve Get Genre Info",
                                suite31_init_func, suite31_cleanup_func,
                                test_PCDB_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite31);
    suite_num = 31;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_PCDB_Suite4(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_PCDB_struct[] = {
        { "1: PCDB Get Count For PurchaseInfo", test_PCDB_GetCountForPurchaseInfo},
        { "2: PCDB Get Sub Handles For PurchaseInfo", test_PCDB_GetSubHandlesForPurchaseInfo},
        { "3: PCDB Retrieve For PurchaseInfo", test_PCDB_RetrieveForPurchaseInfo},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite32[] = {
        { "PCDB 4 : PCDB Retrieve Get PurchaseInfo",
                                suite32_init_func, suite32_cleanup_func,
                                test_PCDB_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite32);
    suite_num = 32;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_PCDB_Suite5(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_PCDB_struct[] = {
        { "1: PCDB Retrieve Data For BookingType", test_PCDB_RetrieveForBookingType},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite33[] = {
        { "PCDB 5 : PCDB Retrieve Get BookingType",
                                suite33_init_func, suite33_cleanup_func,
                                test_PCDB_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite33);
    suite_num = 33;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_PCDB_Suite6(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_PCDB_struct[] = {
        { "1: PCDB Retrieve Data For Record Status", test_PCDB_RetrieveForRecordStatus},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite34[] = {
        { "PCDB 6 : PCDB Retrieve Get Record Status",
                                suite34_init_func, suite34_cleanup_func,
                                test_PCDB_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite34);
    suite_num = 34;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_PCDB_Suite7(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_PCDB_struct[] = {
        { "1: PCDB Retrieve Content DRM Flags ", test_PCDB_RetrieveContentDRMFlags},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite35[] = {
        { "PCDB 7 : PCDB Retrieve Content DRM Flags",
                                suite35_init_func, suite35_cleanup_func,
                                test_PCDB_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite35);
    suite_num = 35;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_PCDB_Suite8(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_PCDB_struct[] = {
        { "1: PCDB TWO MetaData Handle Create And Destroy", test_PCDB_TwoMetaDataHandleCreateAndDestroy},
        { "2: PCDB TWO Request Handle Create And Destroy", test_PCDB_TwoReqestHandleCreateAndDestroy},
        { "3: PCDB TWO MetaData Handle ONE Request Configure", test_PCDB_TwoMetaDataHandleOneRequestHandleConfigure},
        { "4: PCDB TWO MetaData Handle ONE Request Configure Cancel Reuse", test_PCDB_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse},
        { "5: PCDB ONE MetaData Handle TWO Request Configure", test_PCDB_OneMetaDataHandleTwoRequestHandleConfigure},
        { "6: PCDB ONE MetaData Handle ONE Request Configure Filter Twice", test_PCDB_OneMetaDataOneRequestConfigureFilterTwice},
        { "7: PCDB ONE MetaData Handle ONE Request Configure Filter TwiceCancel Reuse", test_PCDB_OneMetaDataOneRequestConfigureFilterTwiceCancelReuse},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite36[] = {
        { "PCDB 8 : PCDB Multi MetaData AND RequestHandles",
                                suite36_init_func, suite36_cleanup_func,
                                test_PCDB_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite36);
    suite_num = 36;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_PCDB_Suite9(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_PCDB_struct[] = {
        { "1 : PCDB Retrieve Channel Numer", test_PCDB_RetrieveChannelNumber},
        { "2 : PCDB Retrieve Content Status", test_PCDB_RetrieveContentStatus},
        { "3 : PCDB Retrieve Record Size", test_PCDB_RetrieveRecordSize},
        { "4 : PCDB Retrieve Record Duration", test_PCDB_RetrieveRecordDuration},
        { "5 : PCDB Retrieve Last Playback Position", test_PCDB_RetrieveLastPlaybackPosition},
        { "6 : PCDB Retrieve Record Exception Code", test_PCDB_RetrieveRecordExceptionCode},
        { "7 : PCDB Retrieve Reminder Status", test_PCDB_RetrieveReminderStatus},
        { "8 : PCDB Retrieve Download Status", test_PCDB_RetrieveDownloadStatus},
        { "9 : PCDB Retrieve Download Exception Code", test_PCDB_RetrieveDownloadExceptionCode},
        { "10: PCDB Retrieve Disk Estimated Size", test_PCDB_DiskEstimatedSize},
        { "11 : PCDB Retrieve Service Type", test_PCDB_RetrieveServiceType},
        { "12: PCDB Retrieve PDL Content Type", test_PCDB_RetrievePDLContentType},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite37[] = {
        { "PCDB 9 : PCDB Retrieve [ULONG] Properties",
                                suite37_init_func, suite37_cleanup_func,
                                test_PCDB_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite37);
    suite_num = 37;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_PCDB_Suite10(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_PCDB_struct[] = {
        { "1: PCDB Retrieve Synopsis", test_PCDB_RetrieveSynopsis},
        { "2: PCDB Retrieve Content Instance Delievery", test_PCDB_RetrieveContentInstanceDelievery},
        { "3: PCDB Retrieve Object ID", test_PCDB_RetrieveObjectID},
        { "4: PCDB Retrieve Channel Name", test_PCDB_RetrieveChannelName},
        { "5: PCDB Retrieve Disk Quota Name", test_PCDB_RetrieveDiskQuotaName},
#if 0
        { "6: PCDB Retrieve CRID Info", test_PCDB_RetrieveCRID_Info},
#endif /* #if 0 */
        { "7: PCDB Retrieve OPPV Code", test_PCDB_RetrieveOPPV_Code},
#if 0
        { "8: PCDB Retrieve Content URL", test_PCDB_RetrieveContentURL},
#endif /* #if 0 */
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite38[] = {
        { "PCDB 10 : PCDB Retrieve [SYSTEM STRING] Properties",
                                suite38_init_func, suite38_cleanup_func,
                                test_PCDB_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite38);
    suite_num = 38;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_PCDB_Suite11(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_PCDB_struct[] = {
        { "1 : PCDB Retrieve Program ID", test_PCDB_RetrieveProgramID},
        { "2 : PCDB Retrieve Asset ID", test_PCDB_RetrieveAssetID},
        { "3 : PCDB Retrieve Group ID", test_PCDB_RetrieveGroupID},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite39[] = {
        { "PCDB 11 : PCDB Retrieve [SYSTEM LOCATOR] Properties",
                                suite39_init_func, suite39_cleanup_func,
                                test_PCDB_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite39);
    suite_num = 39;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_PCDB_Suite12(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_pcdb_struct[] = {
        { "1: PCDB Retrieve CREDIT_LIST", test_PCDB_RetrieveCreditList},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite12[] = {
        { "PCDB 12 : PCDB_Retrieve CREDIT_LIST",
                                suite39_init_func, suite39_init_func,
                                test_pcdb_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite12);
    suite_num = 12;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_PCDB_Suite13(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_pcdb_struct[] = {
        { "1: PCDB Retrieve MEDIA LIST", test_PCDB_RetrieveMediaInfoList},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite13[] = {
        { "PCDB 13 : PCDB_Retrieve MEDIA LIST",
                                suite39_init_func, suite39_init_func,
                                test_pcdb_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite13);
    suite_num = 13;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_PCDB_Suite14(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_pcdb_struct[] = {
        { "1: PCDB Retrieve AUDIO_LANG List", test_PCDB_RetrieveAudioLangList},
        { "1: PCDB Retrieve SUBTITLE_LANG List", test_PCDB_RetrieveSubtitleLangList},
        { "1: PCDB Retrieve CRITICS_REVIEW List", test_PCDB_RetrieveCritcsReviewList},
        { "1: PCDB Retrieve AWARDS List", test_PCDB_RetrieveAwardsList},
        { "1: PCDB Retrieve MARKETING_MSG List", test_PCDB_RetrieveMarketingMsgList},
        { "1: PCDB Retrieve KEYWORDS List", test_PCDB_RetrieveKeywordsList},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite14[] = {
        { "PCDB 14 : PCDB_Retrieve Retrieve Multi-String Properties",
                                suite39_init_func, suite39_init_func,
                                test_pcdb_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite14);
    suite_num = 14;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_CMDC_Suite1(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Perform Base ContentData", test_CMDC_PerformBaseContentData},
        { "2: CMDC Callback Base ContentData", test_CMDC_CallbackBaseContentData},
        { "3: CMDC Get Count Base ContentData", test_CMDC_GetCountBaseContentData},
        { "4: CMDC Get Sub Handles Base ContentData", test_CMDC_GetSubHandlesBaseContentData},
        { "5: CMDC Retrieve Base ContentData", test_CMDC_RetrieveBaseContentData},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite40[] = {
        { "CMDC 1 : CMDC_Retrieve Base Content Data",
                                suite40_init_func, suite40_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite40);
    suite_num = 40;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_CMDC_Suite2(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve SYNOPSIS", test_CMDC_RetrieveSynopsis},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite41[] = {
        { "CMDC 2 : CMDC_Retrieve SYNOPSIS",
                                suite41_init_func, suite41_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite41);
    suite_num = 41;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_CMDC_Suite3(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1 : CMDC Retrieve MARKETING_MSG", test_CMDC_RetrieveMarkingMessage},
        { "2 : CMDC Retrieve BROADCASTER", test_CMDC_RetrieveBroadcaster},
        { "3 : CMDC Retrieve SUBTITLE_LANG_LIST", test_CMDC_RetrieveSubtitleLangList},
        { "4 : CMDC Retrieve KEYWORDS_LIST", test_CMDC_RetrieveKeywordList},
        { "5 : CMDC Retrieve AWARDS_LIST", test_CMDC_RetrieveAwardList},
        { "6 : CMDC Retrieve CRITICS_REVIEW_LIST", test_CMDC_RetrieveCriticsReviewList},
        { "7 : CMDC Retrieve AUDIO_LANG_LIST", test_CMDC_RetrieveAudioLangList},
        { "8 : CMDC Retrieve LOCATOR", test_CMDC_RetrieveLocatorProperty},
        { "9 : CMDC Retrieve COLLAPSING_LOCATOR", test_CMDC_RetrieveCollapsingLocator},
        { "10: CMDC Retrieve OFFER_FECM", test_CMDC_RetrieveOfferFECM},
        { "11: CMDC Retrieve CLASSIFICATION_DEC", test_CMDC_RetrieveClassificationDescription},
        { "12: CMDC Retrieve CLASS_SOFT_KEY_NAME", test_CMDC_RetrieveClassificationSoftKeyName},
        { "13: CMDC Retrieve CONTENT_URL", test_CMDC_RetrieveContentUrl},
        { "14: CMDC Retrieve CLASS_ROOT_TYPE", test_CMDC_RetrieveClassificationRootType},
        { "15: CMDC Retrieve OFFER_S_NAME", test_CMDC_RetrieveOfferName},
        { "16: CMDC Retrieve CONTENT_CLASSIFICATION_KEYS", test_CMDC_RetrieveContentClassificationKey},
        { "17: CMDC Retrieve CONTENT_S_PROVIDER", test_CMDC_RetrieveContentProviderName},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite42[] = {
        { "CMDC 3 : CMDC_Retrieve SYSTEM STRING Properties",
                                suite42_init_func, suite42_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite42);
    suite_num = 42;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_CMDC_Suite4(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve COPY_PROTECTION", test_CMDC_RetrieveCopyProtection},
        { "2: CMDC Retrieve SCORE", test_CMDC_RetrieveScoreProperty},
        { "3: CMDC Retrieve ORDERNUM", test_CMDC_RetrieveOrderNum},
//        { "4: CMDC Retrieve CONTENT_USAGE", test_CMDC_RetrieveContentUsage},
        { "5: CMDC Retrieve CLASS_NUM_OF_CONTENTS", test_CMDC_RetrieveClassificationNoOfContents},
        { "6: CMDC Retrieve OFFER_PRIORITY", test_CMDC_RetrieveOfferPriority},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite43[] = {
        { "CMDC4 : CMDC_Retrieve INTEGER Properties",
                                suite43_init_func, suite43_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite43);
    suite_num = 43;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite5(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve HDCP", test_CMDC_RetrieveHDCP},
        { "2: CMDC Retrieve MACROVISION", test_CMDC_RetrieveMacrovision},
        { "3: CMDC Retrieve AUDIO_DECRIPTION", test_CMDC_RetrieveAudioDescription},
        { "4: CMDC Retrieve MIXSOURCE", test_CMDC_RetrieveMixSource},
        { "5: CMDC Retrieve MIXCONTENTID", test_CMDC_RetrieveMicContentID},
        { "6: CMDC Retrieve SUBTITLE_HOH", test_CMDC_RetrieveSubtiteHOH},
        { "7: CMDC Retrieve CLASS_LEAF_INFO", test_CMDC_RetrieveClassificationLeafInfo},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite44[] = {
        { "CMDC 5 : CMDC_Retrieve BOOL Properties",
                                suite44_init_func, suite44_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite44);
    suite_num = 44;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite6(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve Content DRM_FLAGS", test_CMDC_RetrieveContentDRMFlags},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite45[] = {
        { "CMDC 6 : CMDC_Retrieve Content DRM_FLAGS",
                                suite45_init_func, suite45_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite45);
    suite_num = 45;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite7(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

        CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve CREDIT_MEDIALIST", test_CMDC_RetrieveCreditMediaList},
        { "2: CMDC Retrieve MEDIA_INFO_LIST", test_CMDC_RetrieveMediaInfoList},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite46[] = {
        { "CMDC 7 : CMDC_Retrieve MEDIA LIST",
                                suite46_init_func, suite46_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite46);
    suite_num = 46;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite8(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve CONTENT_ID_EXPIRY", test_CMDC_RetrieveContentIdExpiry},
        { "2: CMDC Retrieve SERIES_ID_EXPIRY", test_CMDC_RetrieveSeriesIdExpiry},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite47[] = {
        { "CMDC 8 : CMDC_Retrieve 64_BIT Value",
                                suite47_init_func, suite47_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite47);
    suite_num = 47;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite9(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve CREDIT_LIST", test_CMDC_RetrieveCreditList},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite48[] = {
        { "CMDC 9 : CMDC_Retrieve CREDIT_LIST",
                                suite48_init_func, suite48_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite48);
    suite_num = 48;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite10(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve GENRE", test_CMDC_RetrieveForGenreInfo},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite49[] = {
        { "CMDC 10 : CMDC_Retrieve GENRE Property",
                                suite49_init_func, suite49_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite49);
    suite_num = 49;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite11(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve RELATED_MATERIAL_LIST", test_CMDC_RetrieveRelatedMaterialList},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite50[] = {
        { "CMDC 11 : CMDC_Retrieve RELATED_MATERIAL_LIST",
                                suite50_init_func, suite50_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite50);
    suite_num = 50;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite12(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve CONTENT_INSTANCE_DELIVERY", test_CMDC_RetrieveContentInstanceDelivery},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite51[] = {
        { "CMDC 12 : CMDC_Retrieve CONTENT_INSTANCE_DELIVERY",
                                suite51_init_func, suite51_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite51);
    suite_num = 51;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite13(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve BASE_OFFER", test_CMDC_RetrieveBaseOffer},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite52[] = {
        { "CMDC 13 : CMDC_Retrieve BASE_OFFER",
                                suite52_init_func, suite52_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite52);
    suite_num = 52;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite14(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve BASE_CLASSIFICATION", test_CMDC_RetrieveBaseClassification},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite53[] = {
        { "CMDC 14 : CMDC_Retrieve BASE_CLASSIFICATION",
                                suite53_init_func, suite53_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite53);
    suite_num = 53;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite15(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Retrieve OFFER_DRM_FLAGS", test_CMDC_RetrieveOfferDRMFlags},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite54[] = {
        { "CMDC 15 : CMDC_Retrieve OFFER_DRM_FLAGS",
                                suite54_init_func, suite54_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite54);
    suite_num = 54;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_CMDC_Suite16(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC Configure Filter Twice", test_CMDC_ConfigureFilterTwice},
        { "2: CMDC Configure Sort Twice", test_CMDC_ConfigureSortTwice},
        { "3: CMDC Configure Perform Twice", test_CMDC_ConfigurePerformTwice},
        { "4: CMDC Configure Request Twice", test_CMDC_ConfigureRequestTwice},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite16[] = {
        { "CMDC 16 : CMDC Configure Twice",
                                suite16_init_func, suite16_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite16);
    suite_num = 16;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_CMDC_Suite17(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC TWO Parallel Request", test_CMDC_TwoParallelRequest},
        { "2: One MetaData Handle Two Request Handle", test_CMDC_OneMetaDataHandleTwoRequestHandlePerform},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite17[] = {
        { "CMDC 17 : CMDC TWO Parallel Request",
                                suite16_init_func, suite16_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite17);
    suite_num = 17;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CMDC_Suite18(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo test_cmdc_struct[] = {
        { "1: CMDC retrieve Last Data time for offer", test_CMDC_RetrieveOfferLastBuy},
       CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite18[] = {
        { "CMDC 18 :  CMDC retrieve Last Data time for offer",
                                suite63_init_func, suite63_cleanup_func,
                                test_cmdc_struct },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite18);
    suite_num = 18;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_CHL_Suite1(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIMdmChannelLogoInvalidCases[] = {
        { "1 :Invalid Retrieve type",Test_CHL_APIConfigDataAcqParam_InvalidRetriveType},
        { "2 :Invalid Asset type",Test_CHL_APIConfigDataAcqParam_InvalidAssetType},
        { "3 :Invalid property type",Test_CHL_APIConfigDataAcqParam_InvalidAssetProperty},
        { "4 :data config NULL",Test_CHL_APIConfigDataAcqParam_NULLParams},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite29[] = {
        { "29 :Channel logo Invalid cases", suite29_init_func, suite29_cleanup_func,
                                                    Test_APIMdmChannelLogoInvalidCases },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite29);
    suite_num = 29;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CHL_Suite2(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;
    CU_TestInfo Test_APIMdmChannelLogoCollection[] = {
    { "1 :Single Region Id collection", Test_APIMdmSingleRegionConfig},
    { "2 :Single Region Id collection with box bootup", Test_APIMdmSingleRegionConfigWithBoxBootUp},
    { "3 :Single Region Id collection, Monitor With TimedOut", Test_APIMdmSingleRegionConfigWithMonitorTimeOut},
    { "4 :Region id changed", Test_APIMdmRegionIdChanged},
    { "5 :Multiple(2) Region Id collection", Test_APIMdmMultipleRegionConfig},
    { "6 :Region id Removed", Test_APIMdmRegionIdRemoved},
    { "7 :Single Region Id collection and Monitoring", Test_APIMdmSingleRegionConfigAndMonitoring},
    { "8 :Multi Region Id collection and Monitoring", Test_APIMdmMultiRegionConfigAndMonitoring},
    { "9 :URL Changes", Test_APIMdmUrlChangesDuringMonitor},
    { "10 :Service added during Monitor", Test_APIMdmChannelAddedDuringMonitoring},
    { "11 :Service Removed during Monitor", Test_APIMdmChannelRemovedDuringMonitoring},
    { "12 :Service Added and Removed during Monitor", Test_APIMdmChannelAddedRemoveddDuringMonitoring},
    { "13 :Retry Mode checking", Test_APIMdmRetryMode},
    { "14 :Get urls", Test_APIMdmGetUrls},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite30[] = {
        { "30 :channel logo collection", suite30_init_func, suite30_cleanup_func,
                                                    Test_APIMdmChannelLogoCollection },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite30);
    suite_num = 30;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CHL_Suite3(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIMdmChannelLogoRequestMetadata[] = {
        { "1 : Null data config", Test_CHL_APIMdmRequestMetaData_NULLDataConfig},
        { "2 : Null data info", Test_CHL_APIMdmRequestMetaData_NULLDataInfo},
        { "3 : Null locator details", Test_CHL_APIMdmRequestMetaData_NULLLocatorDetails},
        { "4 : Invalid asset type", Test_CHL_APIMdmRequestMetaData_InvalidAssetType},
        { "5 : Invalid asset property", Test_CHL_APIMdmRequestMetaData_InvalidAssetProperty},
        { "6 : Null listener config", Test_CHL_APIMdmRequestMetaData_NULLListner},
        { "7 : Null Request handle config", Test_CHL_APIMdmRequestMetaData_NULLRequestHandle},
        { "8 : Request Images(already downloaded)", Test_CHL_APIMdmRequestMetaData_validServices},
        { "9 : Request Images(via OnDemand)With Store", Test_CHL_APIMdmRequestMetaData_ViaOnDemand},
        { "10: Request Images(via OnDemand)Without Store", Test_CHL_APIMdmRequestMetaData_ViaOnDemandNoStorage},
        { "11: Request Images(via OnDemand)No Service match in TOC",Test_CHL_APIMdmRequestMetaData_OnDemandNoServicesMatches},
        { "12: Request Images(via OnDemand)Failure case",Test_CHL_APIMdmRequestMetaData_OnDemandFailure},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite31[] = {
        { "31 :Channel Logo Request Metadata", suite31_init_func, suite31_cleanup_func,
                                                    Test_APIMdmChannelLogoRequestMetadata },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite31);
    suite_num = 31;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CHL_Suite4(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIMdmChannelLogoSuspendAndResume[] = {
        { "1 : Source SuspendAndResumeDuringTocRequest", Test_CHL_APIMdmSuspendAndResumeDuringTocRequest},
        { "2 : Source SuspendAndResumeDuringImageDownloading", SuspendAndResumeDuringImageDownloading},
        { "3 : Storage SuspendAndResumeDuringImageDownloading", StorageSuspendAndResumeDuringImageDownloading},
        { "4 : Storage SuspendAndResumeDuringOnDemand", StorageSuspendAndResumeDuringOnDemand},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite32[] = {
        { "32 :Channel Logo Suspend And Resume", suite32_init_func, suite32_cleanup_func,
                                                        Test_APIMdmChannelLogoSuspendAndResume },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite32);
    suite_num = 32;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_CHL_Suite5(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIMdmChannelLogoTOCErrorCases[] = {
        { "1 : TOC Response as Error from CMDC", Test_CHL_APIMdmTocErrorResponseFromCMDC},
        { "2 : Zero Services from CMDC", Test_CHL_APIMdmZeroServicesFromCmdc},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite33[] = {
        { "33 :TOC Error Cases", suite33_init_func, suite33_cleanup_func,
                                                    Test_APIMdmChannelLogoTOCErrorCases },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite33);
    suite_num = 33;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CHL_Suite6(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIMdmChannelLogoMimeTypeChanged[] = {
        { "1 : MIME Type changed During Monior", Test_APIMdmMimeTypeChangedDuringMonitor},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite34[] = {
        { "34 :MIME type changed", suite34_init_func, suite34_cleanup_func,
                                                    Test_APIMdmChannelLogoMimeTypeChanged },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite34);
    suite_num = 34;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}


CU_ErrorCode CUNIT_MDM_CHL_Suite7(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIMdmDestroyData[] = {
        { "1 : OnDemand Destroy with Invalid Handle", Test_CHL_APIMdmDestroyDataInvalidHandle},
        { "2 : OnDemand Destroy with Valid Handle", Test_CHL_APIMdmDestroyDataValidHanlde},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite35[] = {
        { "35 :OnDemand Destroy Destroy", suite35_init_func, suite35_cleanup_func,
                                                    Test_APIMdmDestroyData },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite35);
    suite_num = 353;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CHL_Suite8(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APIMdmChannelLogoOneWayUseCases[] = {
        { "1 : One way Image Collection", Test_APIMdmChlOneWayConfig},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite36[] = {
        { "35 :One Way Collection", suite62_init_func, suite62_cleanup_func,
                                                    Test_APIMdmChannelLogoOneWayUseCases},
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite36);
    suite_num = 353;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}

CU_ErrorCode CUNIT_MDM_CACHE_Suite1(void)
{
    CU_ErrorCode    error;
    char            cunit_suite_no[10];
    USHORT          suite_num;

    CU_TestInfo Test_APICache[] = {
        { "1 : Retrieval Cache Booking Status", MDM_Test_CACHE_BookingStatus},
        { "2 : Retrieval Cache Friendly Name", MDM_Test_CACHE_FriendlyName},
        CU_TEST_INFO_NULL,
    };

    CU_SuiteInfo suite61[] = {
        { "1 :Cache Retrieval", suite61_init_func, suite61_cleanup_func,
                                                    Test_APICache },
        CU_SUITE_INFO_NULL,
    };

    error = CU_register_suites(suite61);
    suite_num = 501;
    CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num);
    MDM_Set_Result_Format(cunit_suite_no);
    return error;
}



