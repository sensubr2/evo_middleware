#ifndef __MDM_TEST_INTERNAL__
#define __MDM_TEST_INTERNAL__

#include "CUError.h"
#include "type.h"

#define MDM_MAX_CLIENTS 4
#define MDM_MAX_SESSIONS 4
#define MDM_MAX_MODULES 1

#define MDM_CUNIT_EVENT         (0x48000000 + 0x35)
#define MDM_CUNIT_TRIGGER_SUITE (0x48000000 + 0x36)

#define  MDM_APPLICATION_ID             (0x01)
#define  MDM_APPLICATION_PID            (0x7b)
#define  MDM_MAX_OPEN_FILES             (2)
#define  CUNIT_MDM_CLIENT_NAME          "TEST-CLIENT"
#define  CUNIT_MDM_MONITOR_UPDATE_FILE   NULL


#define CUNIT_MDM_SUITE_REGISTER(cunit_suite_no,suite_num) \
                snprintf(cunit_suite_no,sizeof(cunit_suite_no),"suite");


void MDM_Test_Harness_cunit_application(uint32_t n_suites, uint32_t suite_from, uint32_t suite_to);
void MDM_Run_Tests(void);

typedef enum _MDM_TEST_DYNAMIC_CHANGE_STATE_
{
    MDM_TEST_DYNAMIC_URL_CHANGES        = 1,
    MDM_TEST_DYNAMIC_SERVICE_ADDITION   = 2,
    MDM_TEST_DYNAMIC_SERVICE_DELETION   = 4,
    MDM_TEST_DYNAMIC_TOC_ERROR_MSG      = 8,
    MDM_TEST_DYNAMIC_TOC_ZERO_SERVICES  = 16,
    MDM_TEST_DYNAMIC_MIME_TYPE_CHANGES  = 32,
    MDM_TEST_TNL_ACQUISITION            = 64
}MDM_TEST_DYNAMIC_CHANGE_STATE;

typedef enum _MDM_INT_IMAGE_CATEGORY_
{
    MDM_INT_IMAGE_INVALID_START         = 0,
    MDM_INT_IMAGE_RETRY                 = 1,
    MDM_INT_IMAGE_INVALID_END           = 0xff
}MDM_INT_IMAGE_CATEGORY;


#if 0
void MDM_Test_MDA_StartDownload();
#endif /* #if 0 */
void MDM_Test_Sqlite_Functions(void);
void TEST_Configure_RequestFromIndexFile(void);
void TEST_Configure_RequestOnDemandIndexFile(void);
void TEST_Configure_RequestIndexFileANDOnDemand(void);

void test_MRDVR_MetaDataRequestAndDestroy(void);
void test_MRDVR_CreateRequestAndDestroy(void);
void test_MRDVR_PerformBaseContentData(void);
void test_MRDVR_CallbackBaseContentData(void);
void test_MRDVR_GetCountBaseContentData(void);
void test_MRDVR_GetSubHandlesBaseContentData(void);
void test_MRDVR_RetrieveBaseContentData(void);
void test_MRDVR_GetCountForGenreInfo(void);
void test_MRDVR_GetSubHandlesForGenreInfo(void);
void test_MRDVR_RetrieveForGenreInfo(void);
void test_MRDVR_RetrieveContentDRMFlags(void);
void test_MRDVR_GetCountForPurchaseInfo(void);
void test_MRDVR_GetSubHandlesForPurchaseInfo(void);
void test_MRDVR_RetrieveForPurchaseInfo(void);
void test_MRDVR_RetrieveForBookingType(void);
void test_MRDVR_RetrieveForRecordStatus(void);
void test_MRDVR_TwoMetaDataHandleCreateAndDestroy(void);
void test_MRDVR_TwoReqestHandleCreateAndDestroy(void);
void test_MRDVR_TwoMetaDataHandleOneRequestHandleConfigure(void);
void test_MRDVR_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse(void);
void test_MRDVR_OneMetaDataHandleTwoRequestHandleConfigure(void);
void test_MRDVR_OneMetaDataOneRequestConfigureFilterTwice(void);
void test_MRDVR_OneMetaDataOneRequestConfigureFilterTwiceCancelReuse(void);
void test_MRDVR_FreeResponseHandling(void);
void test_MRDVR_RetrieveSynopsis(void);
void test_MRDVR_RetrieveContentInstanceDelievery(void);
void test_MRDVR_RetrieveObjectID(void);
void test_MRDVR_RetrieveProgramID(void);
void test_MRDVR_RetrieveChannelName(void);
void test_MRDVR_RetrieveChannelNumber(void);
void test_MRDVR_RetrieveRecordedStartTime(void);
void test_MRDVR_RetrieveContentStatus(void);
void test_MRDVR_RetrieveBookngTime(void);
void test_MRDVR_RetrieveRecordSize(void);
void test_MRDVR_RetrieveRecordDuration(void);
void test_MRDVR_RetrieveLastPlaybackPosition(void);
void test_MRDVR_RetrieveRecordExceptionCode(void);
void test_MRDVR_RetrieveReminderStatus(void);
void test_MRDVR_RetrieveDiskQuotaName(void);
void test_MRDVR_RetrieveRestrictedFlag(void);
void test_MRDVR_RetrievePlayingFlag(void);
void test_MRDVR_RetrieveKeepFlag(void);
void test_MRDVR_RetrieveLockedFlag(void);
void test_MRDVR_RetrieveViewedFlag(void);
void test_MRDVR_RetrievePlayingAvailableStatus(void);
void test_MRDVR_RetrieveIS_FULLY_ViewedFlag(void);
void test_MRDVR_RetrieveIS_HEP_PURCHASED(void);

void test_MRDVR_FailureCallback_NAV_NOT_OK(void);
void test_MRDVR_FailureCallback_NAV_EMPTY(void);
void test_MRDVR_RetrieveCRID_Info(void);
void test_MRDVR_RetrieveOPPV_Code(void);
void test_MRDVR_RetrieveContentURL(void);
void test_MRDVR_Reported_Viewed(void);
void test_MRDVR_RetrieveDownloadStatus(void);
void test_MRDVR_RetrieveDownloadExceptionCode(void);
void test_MRDVR_DiskEstimatedSize(void);
void test_MRDVR_RetrieveServiceType(void);
void test_MRDVR_RetrievePDLContentType(void);
void test_MRDVR_RetrieveOfferId(void);

void test_PCDB_PerformBaseContentData(void);
void test_PCDB_CallbackBaseContentData(void);
void test_PCDB_GetCountBaseContentData(void);
void test_PCDB_GetSubHandlesBaseContentData(void);
void test_PCDB_RetrieveBaseContentData(void);

void test_PCDB_RetrieveRestrictedFlag(void);
void test_PCDB_RetrievePlayingFlag(void);
void test_PCDB_RetrieveKeepFlag(void);
void test_PCDB_RetrieveLockedFlag(void);
void test_PCDB_RetrieveViewedFlag(void);
void test_PCDB_RetrievePlayingAvailableStatus(void);
void test_PCDB_RetrieveIS_FULLY_ViewedFlag(void);

void test_PCDB_GetCountForGenreInfo(void);
void test_PCDB_GetSubHandlesForGenreInfo(void);
void test_PCDB_RetrieveForGenreInfo(void);

void test_PCDB_GetCountForPurchaseInfo(void);
void test_PCDB_GetSubHandlesForPurchaseInfo(void);
void test_PCDB_RetrieveForPurchaseInfo(void);
void test_PCDB_RetrieveForBookingType(void);
void test_PCDB_RetrieveForRecordStatus(void);
void test_PCDB_RetrieveContentDRMFlags(void);

void test_PCDB_TwoMetaDataHandleCreateAndDestroy(void);
void test_PCDB_TwoReqestHandleCreateAndDestroy(void);
void test_PCDB_TwoMetaDataHandleOneRequestHandleConfigure(void);
void test_PCDB_TwoMetaDataHandleOneRequestHandleConfigureCancelReuse(void);
void test_PCDB_OneMetaDataHandleTwoRequestHandleConfigure(void);
void test_PCDB_OneMetaDataOneRequestConfigureFilterTwice(void);
void test_PCDB_OneMetaDataOneRequestConfigureFilterTwiceCancelReuse(void);

void test_PCDB_RetrieveChannelNumber(void);
void test_PCDB_RetrieveRecordedStartTime(void);
void test_PCDB_RetrieveContentStatus(void);
void test_PCDB_RetrieveBookngTime(void);
void test_PCDB_RetrieveRecordSize(void);
void test_PCDB_RetrieveRecordDuration(void);
void test_PCDB_RetrieveLastPlaybackPosition(void);
void test_PCDB_RetrieveRecordExceptionCode(void);
void test_PCDB_RetrieveReminderStatus(void);
void test_PCDB_RetrieveDownloadStatus(void);
void test_PCDB_RetrieveDownloadExceptionCode(void);
void test_PCDB_DiskEstimatedSize(void);
void test_PCDB_RetrieveServiceType(void);
void test_PCDB_RetrievePDLContentType(void);

void test_PCDB_RetrieveDiskQuotaName(void);
void test_PCDB_RetrieveSynopsis(void);
void test_PCDB_RetrieveChannelName(void);

void test_PCDB_RetrieveContentInstanceDelievery(void);
void test_PCDB_RetrieveObjectID(void);

void test_PCDB_RetrieveProgramID(void);
void test_PCDB_RetrieveAssetID(void);
void test_PCDB_RetrieveGroupID(void);
void test_PCDB_RetrieveCreditList(void);
void test_PCDB_RetrieveMediaInfoList(void);
void test_PCDB_RetrieveAudioLangList(void);
void test_PCDB_RetrieveSubtitleLangList(void);
void test_PCDB_RetrieveCritcsReviewList(void);
void test_PCDB_RetrieveAwardsList(void);
void test_PCDB_RetrieveMarketingMsgList(void);
void test_PCDB_RetrieveKeywordsList(void);

void test_PCDB_RetrieveCRID_Info(void);
void test_PCDB_RetrieveOPPV_Code(void);
void test_PCDB_RetrieveContentURL(void);

void test_CMDC_PerformBaseContentData(void);
void test_CMDC_CallbackBaseContentData(void);
void test_CMDC_GetCountBaseContentData(void);
void test_CMDC_GetSubHandlesBaseContentData(void);
void test_CMDC_RetrieveBaseContentData(void);

void test_CMDC_RetrieveSynopsis(void);

void test_CMDC_RetrieveMarkingMessage(void);
void test_CMDC_RetrieveBroadcaster(void);
void test_CMDC_RetrieveSubtitleLangList(void);
void test_CMDC_RetrieveKeywordList(void);
void test_CMDC_RetrieveAwardList(void);
void test_CMDC_RetrieveCriticsReviewList(void);
void test_CMDC_RetrieveAudioLangList(void);
void test_CMDC_RetrieveLocatorProperty(void);
void test_CMDC_RetrieveCollapsingLocator(void);
void test_CMDC_RetrieveOfferFECM(void);
void test_CMDC_RetrieveClassificationDescription(void);
void test_CMDC_RetrieveClassificationSoftKeyName(void);
void test_CMDC_RetrieveContentUrl(void);
void test_CMDC_RetrieveClassificationRootType(void);
void test_CMDC_RetrieveOfferName(void);
void test_CMDC_RetrieveContentClassificationKey(void);
void test_CMDC_RetrieveContentProviderName(void);

void test_CMDC_RetrieveCopyProtection(void);
void test_CMDC_RetrieveScoreProperty(void);
void test_CMDC_RetrieveOrderNum(void);
void test_CMDC_RetrieveContentUsage(void);
void test_CMDC_RetrieveClassificationNoOfContents(void);
void test_CMDC_RetrieveOfferPriority(void);

void test_CMDC_RetrieveHDCP(void);
void test_CMDC_RetrieveMacrovision(void);
void test_CMDC_RetrieveAudioDescription(void);
void test_CMDC_RetrieveMixSource(void);
void test_CMDC_RetrieveMicContentID(void);
void test_CMDC_RetrieveSubtiteHOH(void);
void test_CMDC_RetrieveClassificationLeafInfo(void);

void test_CMDC_RetrieveContentDRMFlags(void);

void test_CMDC_RetrieveCreditMediaList(void);
void test_CMDC_RetrieveMediaInfoList(void);

void test_CMDC_RetrieveContentIdExpiry(void);
void test_CMDC_RetrieveSeriesIdExpiry(void);

void test_CMDC_RetrieveCreditList(void);

void test_CMDC_RetrieveForGenreInfo(void);

void test_CMDC_RetrieveRelatedMaterialList(void);

void test_CMDC_RetrieveContentInstanceDelivery(void);

void test_CMDC_RetrieveBaseOffer(void);

void test_CMDC_RetrieveBaseClassification(void);

void test_CMDC_RetrieveOfferDRMFlags(void);

void test_CMDC_ConfigureFilterTwice(void);

void test_CMDC_ConfigureSortTwice(void);

void test_CMDC_ConfigurePerformTwice(void);

void test_CMDC_ConfigureRequestTwice(void);

void test_CMDC_TwoParallelRequest(void);

void test_CMDC_OneMetaDataHandleTwoRequestHandlePerform(void);

void test_CMDC_RetrieveOfferLastBuy(void);

CU_ErrorCode CUNIT_MDM_Suite1(void);
CU_ErrorCode CUNIT_MDM_Suite2(void);
CU_ErrorCode CUNIT_MDM_Suite3(void);
CU_ErrorCode CUNIT_MDM_Suite4(void);
CU_ErrorCode CUNIT_MDM_Suite5(void);
CU_ErrorCode CUNIT_MDM_Suite6(void);
CU_ErrorCode CUNIT_MDM_Suite7(void);
CU_ErrorCode CUNIT_MDM_Suite8(void);
CU_ErrorCode CUNIT_MDM_Suite9(void);
CU_ErrorCode CUNIT_MDM_Suite10(void);
CU_ErrorCode CUNIT_MDM_Suite11(void);

CU_ErrorCode CUNIT_MDM_PCDB_Suite1(void);
CU_ErrorCode CUNIT_MDM_PCDB_Suite2(void);
CU_ErrorCode CUNIT_MDM_PCDB_Suite3(void);


int suite1_init_func(void);
int suite1_cleanup_func(void);

int suite2_init_func(void);
int suite2_cleanup_func(void);

int suite3_init_func(void);
int suite3_cleanup_func(void);

int suite4_init_func(void);
int suite4_cleanup_func(void);

int suite5_init_func(void);
int suite5_cleanup_func(void);

int suite6_init_func(void);
int suite6_cleanup_func(void);

int suite7_init_func(void);
int suite7_cleanup_func(void);

int suite8_init_func(void);
int suite8_cleanup_func(void);

int suite9_init_func(void);
int suite9_cleanup_func(void);

int suite10_init_func(void);
int suite10_cleanup_func(void);

int suite11_init_func(void);
int suite11_cleanup_func(void);

int suite12_init_func(void);
int suite12_cleanup_func(void);

int suite13_init_func(void);
int suite13_cleanup_func(void);

int suite14_init_func(void);
int suite14_cleanup_func(void);

int suite15_init_func(void);
int suite15_cleanup_func(void);

int suite16_init_func(void);
int suite16_cleanup_func(void);

int suite17_init_func(void);
int suite17_cleanup_func(void);

int suite18_init_func(void);
int suite18_cleanup_func(void);

int suite19_init_func(void);
int suite19_cleanup_func(void);

int suite20_init_func(void);
int suite20_cleanup_func(void);

int suite21_init_func(void);
int suite21_cleanup_func(void);

int suite22_init_func(void);
int suite22_cleanup_func(void);

int suite23_init_func(void);
int suite23_cleanup_func(void);

int suite24_init_func(void);
int suite24_cleanup_func(void);

int suite25_init_func(void);
int suite25_cleanup_func(void);

int suite26_init_func(void);
int suite26_cleanup_func(void);

int suite27_init_func(void);
int suite27_cleanup_func(void);

int suite28_init_func(void);
int suite28_cleanup_func(void);

int suite29_init_func(void);
int suite29_cleanup_func(void);

int suite30_init_func(void);
int suite30_cleanup_func(void);

int suite31_init_func(void);
int suite31_cleanup_func(void);

int suite32_init_func(void);
int suite32_cleanup_func(void);

int suite33_init_func(void);
int suite33_cleanup_func(void);

int suite34_init_func(void);
int suite34_cleanup_func(void);

int suite35_init_func(void);
int suite35_cleanup_func(void);

int suite36_init_func(void);
int suite36_cleanup_func(void);

int suite37_init_func(void);
int suite37_cleanup_func(void);

int suite38_init_func(void);
int suite38_cleanup_func(void);

int suite39_init_func(void);
int suite39_cleanup_func(void);

int suite40_init_func(void);
int suite40_cleanup_func(void);

int suite41_init_func(void);
int suite41_cleanup_func(void);

int suite42_init_func(void);
int suite42_cleanup_func(void);

int suite43_init_func(void);
int suite43_cleanup_func(void);

int suite44_init_func(void);
int suite44_cleanup_func(void);

int suite45_init_func(void);
int suite45_cleanup_func(void);

int suite46_init_func(void);
int suite46_cleanup_func(void);

int suite47_init_func(void);
int suite47_cleanup_func(void);

int suite48_init_func(void);
int suite48_cleanup_func(void);

int suite49_init_func(void);
int suite49_cleanup_func(void);

int suite50_init_func(void);
int suite50_cleanup_func(void);

int suite51_init_func(void);
int suite51_cleanup_func(void);

int suite52_init_func(void);
int suite52_cleanup_func(void);

int suite53_init_func(void);
int suite53_cleanup_func(void);

int suite54_init_func(void);
int suite54_cleanup_func(void);


int suite55_init_func(void);
int suite55_cleanup_func(void);

int suite56_init_func(void);
int suite56_cleanup_func(void);

int suite57_init_func(void);
int suite57_cleanup_func(void);

int suite58_init_func(void);
int suite58_cleanup_func(void);

int suite59_init_func(void);
int suite59_cleanup_func(void);

int suite60_init_func(void);
int suite60_cleanup_func(void);

int suite61_init_func(void);
int suite61_cleanup_func(void);

int suite62_init_func(void);
int suite62_cleanup_func(void);

int suite63_init_func(void);
int suite63_cleanup_func(void);


/* Suite 1 Function Prototypes */
void TEST_MDM_DB_Query_IndexFile(void);

void TEST_MDM_DB_BuildIndexFile(void);

void TEST_MDM_DB_Open_IndexFile(void);

void TEST_MDM_DB_Close_IndexFile(void);

void TEST_MDM_DB_Delete_database(void);

void TEST_MDM_DB_Get_RowCount(void);

void TEST_MDM_DB_Insert_IndexFile(void);

void TEST_MDM_DB_Retrive_data(void);

void TEST_MDM_DB_Update_data(void);

void TEST_MDM_DB_Delete_data(void);


/* Suite 2 Function Prototypes */
void TEST_MDM_DB_Config_Query_IndexFile(void);

void TEST_MDM_DB_Config_BuildIndexFile(void);

void TEST_MDM_DB_Config_Open_IndexFile(void);

void TEST_MDM_DB_Config_Close_IndexFile(void);

void TEST_MDM_DB_Config_Delete_database(void);

void TEST_MDM_DB_Config_Get_RowCount(void);

void TEST_MDM_DB_Config_Insert_IndexFile(void);

void TEST_MDM_DB_Config_Double_Insert_IndexFile(void);

void TEST_MDM_DB_Config_Retrive_data(void);

void TEST_MDM_DB_Config_Update_data(void);

void TEST_MDM_DB_Config_Delete_data(void);


void Test_MDM_Scenario_Listener(uint32_t event);

void Test_APIConfigDataAcqParam_InvalidRetriveType(void);

void Test_APIConfigDataAcqParam_InvalidAssetType(void);

void Test_APIConfigDataAcqParam_InvalidAssetProperty(void);

void Test_APIConfigDataAcqParam_InvalidLocalizationType(void);

void Test_APIConfigDataAcqParam_InvalidRegionCofig(void);

void Test_APIConfigDataAcqParam_NULLParams(void);

void Test_APIConfigDataAcqParam_MismatchSrcType(void);

void Test_APIConfigDataAcqParam_ProperValue(void);

void Test_APIClearDataAcqParam_NULLParam(void);

void Test_APIClearDataAcqParam_InvalidSrcType(void);

void Test_APIClearDataAcqParam_InvalidAssetType(void);

void Test_APIClearDataAcqParam_InvalidAssetProperty(void);

void Test_APIClearDataAcqParam(void);

void Test_APIMdmRequestMetaData_NULLDataConfig(void);

void Test_APIMdmRequestMetaData_NULLDataInfo(void);

void Test_APIMdmRequestMetaData_NULLLocatorDetails(void);

void Test_APIMdmRequestMetaData_NULLParam2(void);

void Test_APIMdmRequestMetaData_InvalidSrcType(void);

void Test_APIMdmRequestMetaData_InvalidAssetType(void);

void Test_APIMdmRequestMetaData_InvalidAssetProperty(void);

void Test_APIMdmRequestMetaData_NULLLocatorHandle(void);

void Test_APIMdmRequestMetaData_NULLListner(void);

void Test_APIMdmRequestMetaData_NULLRequestHandle(void);

void Test_APIMdmRequestMetaData_InvalidLocatorType(void);

void Test_APIMdmDestroyData_InvalidHandle(void);

void Test_APIMdmGetDownloadStatus_InvalidAssetType(void);

void Test_APIMdmGetDownloadStatus_InvalidAssetProperty(void);

void Test_APIMdmGetDownloadStatus_properValue(void);


/* Boot UP Scenarios */
void Test_ValidateIndexFile_CFGFileNotExist(void);

void Test_ValidateIndexFile_CFGFileExist_TableNotExist(void);

void Test_ValidateIndexFile_CFGFileExist_ZeroCount(void);

void Test_ValidateIndexFile_TOCFileNotExist(void);

void Test_ValidateIndexFile_TOCFileExist_TableNotExist(void);

void Test_ValidateIndexFile_TOCFileExist_ZeroCount(void);

void Test_ValidateIndexFile_BothFilesExist(void);


void TEST_Normal_Build(void);

void TEST_Normal_SuspendResumeBuild(void);

void TEST_Normal_SuspendResumeCatalougeID(void);

void TEST_Normal_SuspendResumeReqCMLProgress(void);

void TEST_Normal_SuspendResumeImageDownload(void);

void TEST_Normal_SuspendResumeHouseKeeping(void);

/* for channel logo */
void Test_CHL_APIConfigDataAcqParam_InvalidRetriveType(void);
void Test_CHL_APIConfigDataAcqParam_InvalidAssetType(void);
void Test_CHL_APIConfigDataAcqParam_InvalidAssetProperty(void);
void Test_CHL_APIConfigDataAcqParam_InvalidLocalizationType(void);
void Test_CHL_APIConfigDataAcqParam_NULLParams(void);
void Test_CHL_APIConfigDataAcqParam_MismatchSrcType(void);
void Test_CHL_APIConfigDataAcqParam_InvalidInstance(void);
void Test_APIMdmSingleRegionConfig(void);
void Test_APIMdmSingleRegionConfigWithBoxBootUp(void);
void Test_APIMdmSingleRegionConfigWithMonitorTimeOut(void);
void Test_APIMdmMultipleRegionConfig(void);
void Test_APIMdmRegionIdChanged(void);
void Test_APIMdmRegionIdRemoved(void);
void Test_APIMdmSingleRegionConfigAndMonitoring(void);
void Test_APIMdmMultiRegionConfigAndMonitoring(void);
void Test_APIMdmUrlChangesDuringMonitor(void);
void Test_APIMdmChannelAddedDuringMonitoring(void);
void Test_APIMdmChannelRemovedDuringMonitoring(void);
void Test_APIMdmChannelAddedRemoveddDuringMonitoring(void);
void Test_APIMdmRetryMode(void);
void Test_CHL_APIMdmRequestMetaData_NULLDataConfig(void);
void Test_CHL_APIMdmRequestMetaData_NULLDataInfo(void);
void Test_CHL_APIMdmRequestMetaData_NULLLocatorDetails(void);
void Test_CHL_APIMdmRequestMetaData_InvalidAssetType(void);
void Test_CHL_APIMdmRequestMetaData_InvalidAssetProperty(void);
void Test_CHL_APIMdmRequestMetaData_NULLListner(void);
void Test_CHL_APIMdmRequestMetaData_NULLRequestHandle(void);
void Test_CHL_APIMdmRequestMetaData_validServices(void);
void Test_CHL_APIMdmRequestMetaData_ViaOnDemand(void);
void Test_CHL_APIMdmRequestMetaData_ViaOnDemandNoStorage(void);
void Test_CHL_APIMdmRequestMetaData_OnDemandNoServicesMatches(void);
void Test_CHL_APIMdmRequestMetaData_OnDemandFailure(void);
void Test_CHL_APIMdmSuspendAndResumeDuringTocRequest(void);
void SuspendAndResumeDuringImageDownloading(void);
void StorageSuspendAndResumeDuringImageDownloading(void);
void StorageSuspendAndResumeDuringOnDemand(void);
void Test_CHL_APIMdmTocErrorResponseFromCMDC(void);
void Test_CHL_APIMdmZeroServicesFromCmdc(void);
void Test_APIMdmMimeTypeChangedDuringMonitor(void);
void Test_CHL_APIMdmDestroyDataInvalidHandle(void);
void Test_CHL_APIMdmDestroyDataValidHanlde(void);
void Test_APIMdmChlOneWayConfig(void);
void Test_APIMdmGetUrls(void);

void Test_TNL_APIMdmSuspendAndResumeDuringTocRequest(void);
void Test_TNL_SuspendAndResumeDuringImageDownloading(void);
void StorageSuspendAndResumeDuringImageDownloading(void);
void TEST_Version_Build(void);

void Test_TNL_RequestMetaData_FGData_NoStorage(void);

void Test_TNL_RequestMetaData_FDDataAvailable_Storage(void);
void Test_TNL_RequestMetaData_FDDataUnAvailable_Storage(void);

void MDM_Test_CACHE_BookingStatus(void);
void MDM_Test_CACHE_FriendlyName(void);

#endif /* __MDM_TEST_INTERNAL__ */

