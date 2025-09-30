/*****************************************************************************\
  Copyright (C) 2008  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h"
#include <string.h>

/* project include files */
#include "atmlib_mpl_content.h"
#include "atmlib_mpl_disk_man.h"
#include "atmlib_api.h"
#include "dpe_api.h"
#include "carman.h"
#include "campman_common.h"
#include "campman_parser.h"
#include "ingestion.h"
#include "campman_manager.h"
#include "campman_db_updater.h"
#include "campman.h"
#include "campman_debug_utils.h"
#include "carman_parser.h"
#include "file_updater.h"

/* test include files */
#ifdef ATM_TEST_ENV_
#include "atm_test_hooks_definitions.h"
#endif
#include "fusionsafec.h"

#ifdef FEATURE_EMS_TEST_FRAME_WORK
#include "ems_ldai_cmp_process.h"
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define	E_CAMPMAN_MSG_TYPE_START_INGESTION			1U
#define E_CAMPMAN_MSG_TYPE_PROCESS_NEXT_CAMPAIGN	2U
#define	E_CAMPMAN_MSG_TYPE_PROCESSING_FINISHED		3U

#define MAX_CAMPS_FOR_QMT_SECOND_PASS               5000U
#define NUMBER_OF_ASSETS_TO_BE_DELETED              10U
#define MAX_COPY_ROTATION_DESCRIPTORS               250U
#define MAX_CAMPAIGNS_SUPPORTED                     8000U

/*****************************************************************************\
  \Constants
\*****************************************************************************/
ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/** data for dynamic milestones */
typedef struct ATM_Ingestion_Milestones_tag
{
    uint32_t      selected_campaigns;
    uint32_t      total_campaigns;
    uint32_t      assets_booked;
    uint32_t      assets_deleted;
} ATM_Ingestion_Milestones_t;

static ATM_Ingestion_Milestones_t f_atmIngestionMilestones = {0U};

static CARMAN_DESCRIPTOR_HANDLE CurrentCollectionSet = CARMAN_HANDLE_INVALID;
/*session for requesting assets*/
static ATMLIB_MPL_CONTENT_SESSION_HANDLE AssetAcquisitionRequestSession = ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID;

/*session for cancelling assets*/
static ATMLIB_MPL_CONTENT_SESSION_HANDLE AssetAcquisitionCancelSession = ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID;


static uint16_t qmtSecondPassCount                                = 0U;
static bool     qmtSecondPassFlag                                 = false;
static uint16_t qmtSecondPassIndex                                = 0U;
static CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR copyRotation[MAX_COPY_ROTATION_DESCRIPTORS];
static uint32_t parentCampaignId                                  = 0U;
static bool     isValidChildCampaignFound                         = false;
static PARENT_CAMPAIGN_DESCRIPTOR_STORAGE parent_campaign_descriptors = {0U};

extern uint8_t NumberOfCampaignModules;/*Number of CMP modules present in application*/
static uint8_t NumberOfCampaignModuleProcessed = 0U;/*Number of CMP modules already processed*/
bool    FirstModuleProcessComplete      = false;/*Flag to indicate CMP module process completed*/
static bool    IsLastCmpnInFile                = false;/*Flag to indicate that last campaign information read from file*/
extern bool MultipleCmpModuleProcessingEnabled;/*Multiple campaign module feature enabling flag*/
extern bool is_next_cmpn_process_to_be_cancelled;/* to control the campaign processing while abort called */

uint32_t   ManifestProcessDynamicDebugCounter     = 0;
static int      NumCampaignsPerModule    = 0;
static int      NumNormalCampaignsForSubscriber    = 0;
static int      NumChildCampaignsForSubscriber    = 0;
static int      NumParentCampaignswithMultiChildSubscriber    = 0;
static bool   isThisParentCampaignAlreadyCounted  = 0;
static uint8_t NumCopyRotationCampaigns = 0;
static uint8_t MaxNumCopyRotationInstances = 0;
static uint8_t NumChildCampaigns = 0;
extern uint32_t Campaign_module_ver_num[CARMAN_MAX_NUM_RESOURCES];
extern bool AllowDiskRequest;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS ProcessCampaign(const CARMAN_COLLECTION *pCollection);

static SYSTEM_STATUS ProcessInstancess(const CARMAN_COLLECTION *pCollection,
                                      CARMAN_INSTANCE          *pInstance,
                                      uint32_t ParentCampaignId);

static SYSTEM_STATUS ProcessOneInstance(const CARMAN_COLLECTION *pCollection,
                                        const CARMAN_INSTANCE   *pInstance,
                                        uint32_t ParentCampaignId);

static SYSTEM_STATUS EvaluateAvContent(const CARMAN_INSTANCE        *pInstance,
                                       CAMPMAN_CONTENT_DESCRIPTOR   *pAvContent,
                                       bool                         *pIsSuitable);

static SYSTEM_STATUS ParseIdentifiers(const CARMAN_INSTANCE         *pInstance,
                                      CAMPMAN_IDENTIFIER_DESCRIPTOR *pNdsIdentifier);

static SYSTEM_STATUS CancelNotReferredAssets(void);

static SYSTEM_STATUS VerifySpaceForMoreAssets(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle,
                                              bool                              *pIsFull);

static bool CheckUnlimitedLimtations(const CAMPMAN_CAMPAIGN_PLAYOUT_CONSTRAINT_DESCRIPTOR *pPlayoutConstraints);

/* This function is based on a similar mechanism used by ProcessInstancess. */
static SYSTEM_STATUS CheckSpaceForNewAssets(uint32_t *newAssetCnt);
static SYSTEM_STATUS CheckInstancePresent(bool *isOneInstancePresent);
static SYSTEM_STATUS CheckSpecificInstancePresent(uint32_t upidInstance,bool *isInstancePresent);
static SYSTEM_STATUS DeleteAdInstance(uint32_t ad_instance_id);
/** @brief Function is used to Parse Copy Rotation Descriptor
    @param[in] position	Current position pointing to Copy Rotation Descritor
    @param[in] copyRotationIndex             Index
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
SYSTEM_STATUS ParseCopyRotationDescriptor(const CAMPMAN_POSITION position, uint32_t copyRotationIndex);

/** @brief Function is used to Update Copy Rotation Properties to Ads table
    @param[in] campaign_id	Campaign id to select from Ad table
    @param[in] copyRotationIndex             Index
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS UpdateAdTableWithCopyRotationProperties(uint32_t campaign_id,uint32_t copyRotationIndex);

/** @brief Function is used to find matching parent campaign is found
    @param[in] parentcampaignid	Parent Campaign Id
    @return TRUE if ok, FALSE otherwise
*/
static bool FindMatchingParentCampaign(uint32_t descriptorParentcampaignid);

/** @brief Function is used to Cache parent campaign information in array
    @param[in] pCollection                              Campaign structure
    @param[in] playoutConstraints	                   Playoutconstraints descriptor structure
    @param[in] extensionClass                         Extension class descriptor
    @param[in] operatorSignaling                     Operator signalling
    @param[in] promoId                                  Promo Id
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS StoreParentCampaignInformation(const CARMAN_COLLECTION* pCollection,
                                                          CAMPMAN_CAMPAIGN_PLAYOUT_CONSTRAINT_DESCRIPTOR  playoutConstraints,
                                                          CAMPMAN_CAMPAIGN_EXTENSION_DESCRIPTOR extensionClass,
                                                          uint16_t operatorSignaling,
                                                          uint16_t promoId);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_ING_ProcessStart(CARMAN_DESCRIPTOR_HANDLE collections_set)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_ING_ProcessStart)
	SYSTEM_STATUS          status               = CAMPMAN_STATUS_OK;
    QUOTA_MANAGEMENT_TABLE *qmtPtr              = NULL;
    uint8_t                numQuotaTableEntries = 0U;
    uint8_t                tableIndex;
    errno_t                rc;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG     msg={0};
    EMS_SRV_CMP_PROCESS_INFO info={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

    ATM_LOG_LOW_REPORT_0("Start Processing Manifest");
    ATM_LOG_LOW_REPORT_1("Start, collections_set = %d", collections_set);
    ATM_XERR_CHECK_RAISE(collections_set != ATMLIB_MPL_CAT_HANDLE_INVALID, status, CAMPMAN_STATUS_INVALID_PARAMS);

    ATM_LOG_MIL_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_START(Campaign_module_ver_num[NumberOfCampaignModuleProcessed])  ;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    /*Set CMP Process Info*/
    info.state = EMS_SRV_LDAI_CMP_PROCESS_STARTED;
    info.module_ver = Campaign_module_ver_num[NumberOfCampaignModuleProcessed];
    EMS_SRV_Set_CmpProcessInfo(&info);

    /*Send Msg to EMS only if EMS test is requested CMP Process states*/
    if(EMS_SRV_Get_IsCmpProcessVerifyRequested())
    {
        ATM_LOG_LOW_REPORT_1("Sending EMS_SRV_LDAI_CMP_PROCESS_STARTED Msg to EMS for Module=%u",Campaign_module_ver_num[NumberOfCampaignModuleProcessed]);
        msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_CMP_PROCESS;
        msg.info.ems_cmp_process_info.state = EMS_SRV_LDAI_CMP_PROCESS_STARTED;
        msg.info.ems_cmp_process_info.module_ver = Campaign_module_ver_num[NumberOfCampaignModuleProcessed];
        EMS_SRV_SendMessage(&msg);
    }
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

    is_next_cmpn_process_to_be_cancelled = false;
    NumCampaignsPerModule = 0;
    NumNormalCampaignsForSubscriber=0;
    NumChildCampaignsForSubscriber=0;
    NumParentCampaignswithMultiChildSubscriber=0;
    /* Process the next module if any after first module completes*/
    if(FirstModuleProcessComplete)
    {
        ATM_LOG_LOW_REPORT_0("Start Processing next module");
        CurrentCollectionSet = collections_set;
    }
    else
    {
        ATM_LOG_LOW_REPORT_0("Start Processing first module");

        /* Reset Milestone stats */
        rc = memset_s(&f_atmIngestionMilestones, sizeof(ATM_Ingestion_Milestones_t), 0, sizeof(f_atmIngestionMilestones));
        ATM_XERR_GO(rc == EOK);

        NumCopyRotationCampaigns = 0;
        MaxNumCopyRotationInstances=0;
        NumChildCampaigns = 0;
        /* Reset the variables at the end of manifest */
        qmtSecondPassFlag  = false;
        qmtSecondPassCount = 0U;
        parentCampaignId = 0U;
        isValidChildCampaignFound = false;
        NumberOfCampaignModuleProcessed = 0U;
        FirstModuleProcessComplete = false;
        IsLastCmpnInFile = false;

        DPE_GetQuotaManagementTable(&qmtPtr, &numQuotaTableEntries);

        if ((NULL != qmtPtr) && (0U < numQuotaTableEntries))
        {
            ATM_LOG_LOW_REPORT_0("QMT: New manifest, zero campaign and asset counters.");
            for (tableIndex = 0U; tableIndex < numQuotaTableEntries; tableIndex++)
            {
                qmtPtr[tableIndex].campaignCnt = 0U;
                qmtPtr[tableIndex].assetCnt    = 0U;
            }
        }

        /* Request the disk (synchronic function) */
        if(AllowDiskRequest)
        {
            status = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
            ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, CAMPMAN_STATUS_ERROR);
        }

        /* Open the second pass file to write from the disk*/
        status = OpenCampaignCacheFileForWrite();
        ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

        status = CAMPMAN_DB_UPDATER_SetCampaignsToObsolete();			ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
        status = CAMPMAN_DB_UPDATER_SetAdsToObsolete();					ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
        status = CAMPMAN_DB_UPDATER_SetCAIToObsolete();					ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
        status = CAMPMAN_DB_UPDATER_InitializeInstancesRefCount(0U);	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

        /* open asset acquisition sessions*/
        status = ATMLIB_MPL_CONTENT_StartSession(&AssetAcquisitionRequestSession, ASSET_ACQUISITION_TYPE_REQUEST);
        ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

        status = ATMLIB_MPL_CONTENT_StartSession(&AssetAcquisitionCancelSession, ASSET_ACQUISITION_TYPE_CANCEL);
        ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

        CurrentCollectionSet = collections_set;
    }

    status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_NEXT_CAMPAIGN);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

	ATM_EXIT_POINT
	ATM_LOG_FN_EXIT(status);
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_ING_ProcessNextCollection(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_ING_ProcessNextCollection)
	SYSTEM_STATUS		status = ATM_STATUS_OK;
	CARMAN_COLLECTION	collection;
    uint32_t            collsetindex = 0U;
	QUOTA_MANAGEMENT_TABLE                  *qmtPtr                         = NULL;
	uint8_t                                 numQuotaTableEntries            = 0U;
	uint8_t                                 i                               = 0U;

	ATM_LOG_FN_ENTRY();

	status = CARMAN_MoveToNextCollectionDescriptor(CurrentCollectionSet);
	ATM_XJMP_GO_S(status != CARMAN_STATUS_END_OF_LIST);		/* End of list - not an error */
	ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);

	status = CARMAN_ParseCollectionDescriptor(CurrentCollectionSet, &collection);
	ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);
	ATM_XERR_CHECK_RAISE( (collection.m_nApplicationId == CAMPMAN_CAMPAIGNS_APP_ID), status, CAMPMAN_STATUS_SYNTAX_ERROR);
	ATM_XERR_CHECK_RAISE(((collection.m_nExtensionClassId == CAMPMAN_CAMPAIGNS_EXT_CLASS_ID_1) ||
						   (collection.m_nExtensionClassId == CAMPMAN_CAMPAIGNS_EXT_CLASS_ID_2)), status, CAMPMAN_STATUS_UNSUPPORTED_EXTENSION_CLASS_ID);

	status = ProcessCampaign(&collection);
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

	ATM_EXIT_POINT
	ATM_LOG_FN_EXIT(status);
    if ((status == CAMPMAN_STATUS_OK) || (status == CAMPMAN_STATUS_UNSUPPORTED_EXTENSION_CLASS_ID))
    {
        if(GetQMTSecondPassFlagStatus() == true)
        {
            /* Get the next processing campaign data from the second pass file until maximum allowed second pass campaigns limit*/
            if(!IsLastCmpnInFile)
            {
                status = CARMAN_GetCollectionSetIndex(CurrentCollectionSet, &collsetindex);
                ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);

                status = CARMAN_GetCollectionDatafromFile(collsetindex);
                ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);
            }
            /* If maximum allowed second pass campaigns limit reached then stop processing second pass campaigns from second pass file*/
            else
            {
                ATM_LOG_LOW_REPORT_0("End of second pass campaign process");
                status = CARMAN_STATUS_END_OF_LIST;
                 GOTO_ATM_EXIT_LABEL;
            }
        }
        ATM_LOG_LOW_REPORT_0("Get next campaign");
        status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_NEXT_CAMPAIGN);
        ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
    }
    else if (status == CARMAN_STATUS_END_OF_LIST)
    {
        if(MultipleCmpModuleProcessingEnabled)
        {
            if(!IsLastCmpnInFile)
            {
                ATM_LOG_MIL_DYNAMIC_MANIFEST_CAMPAIGN_MODULE_END(Campaign_module_ver_num[NumberOfCampaignModuleProcessed], NumCampaignsPerModule,NumNormalCampaignsForSubscriber,NumChildCampaignsForSubscriber,NumParentCampaignswithMultiChildSubscriber );
                NumberOfCampaignModuleProcessed++;
            }
            /* Process the nexxt module after the first module processed*/
            if((NumberOfCampaignModules > 1U) && (NumberOfCampaignModuleProcessed != NumberOfCampaignModules))
            {
                /* free the carman handle */
                ATM_LOG_LOW_REPORT_1("Free CurrentCollectionSet 0x%x,", CurrentCollectionSet);
                status = CARMAN_FreeCollectionsSet(CurrentCollectionSet);
                ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);

                /*Change the state to idle after first manifest module completes */
                ATM_LOG_LOW_REPORT_0("Change the state to idle or waiting after manifest module completes");
                status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_END_OF_CMP_MODULE);
                ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

                FirstModuleProcessComplete = true;

                ATM_LOG_LOW_REPORT_3("NumberOfCampaignModuleProcessed = %d, NumberOfCampaignModules = %d,IsModulePendingForProcessing = %d", NumberOfCampaignModuleProcessed,NumberOfCampaignModules,FirstModuleProcessComplete);
            }
        }
        if(NumberOfCampaignModuleProcessed == NumberOfCampaignModules)
        {
            /* If on the first pass we we could not ingest a campaign according to the QM rules we will make a second pass to add campaings that are marked for second pass, in order to fill up the remaining space. */
            if (true == qmtSecondPassFlag)
            {
                /* We are here because we have made a second pass of the manifest and reached the end of the Manifest list. */
                ATM_LOG_LOW_REPORT_0("QMT: Second pass complete");
                qmtSecondPassFlag  = false;
                qmtSecondPassCount = 0U;  /* Ensure we don't successive passes and zero it. */
                ATM_LOG_MIL_DYNAMIC_MANIFEST_PASS_2_PROCESS_END (ManifestProcessDynamicDebugCounter , f_atmIngestionMilestones.total_campaigns,f_atmIngestionMilestones.assets_booked);
            }
	   else
	   {
		ATM_LOG_MIL_DYNAMIC_MANIFEST_MODULE_SUMMARY_START ( ManifestProcessDynamicDebugCounter ) ;
		/* Find matching quota id in the QMT. */
		DPE_GetQuotaManagementTable(&qmtPtr, &numQuotaTableEntries);
		if ((NULL != qmtPtr) && (0U < numQuotaTableEntries))
		{
			i = 0U;
			while( i < numQuotaTableEntries)
			{
				ATM_LOG_MIL_DYNAMIC_MANIFEST_QUOTA_PROCESS ( ManifestProcessDynamicDebugCounter,qmtPtr[i].quotaId,qmtPtr[i].campaignCnt,qmtPtr[i].assetCnt);
				i++;
			}
		}
		ATM_LOG_MIL_DYNAMIC_MANIFEST_MODULE_SUMMARY_END ( ManifestProcessDynamicDebugCounter , qmtSecondPassCount ) ;
            }

            /* The qmtSecondPassCount will be > 0 if a campaign could not be added becuase of the QM rules.  */
            if (0U != qmtSecondPassCount)
            {
                /* We are here because we have parsed the Manifest once and found that there are campaigns that require a second pass in accordance to the QM rules. */
                status = CARMAN_RestartCollectionSet(CurrentCollectionSet);
                ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);

                ATM_LOG_LOW_REPORT_1("QMT: Number of campaigns ro be reprocessed %u.", qmtSecondPassCount);
                qmtSecondPassFlag  = true;
                qmtSecondPassIndex = 0U;
                NumCampaignsPerModule = 0;
                NumNormalCampaignsForSubscriber=0;
                NumChildCampaignsForSubscriber=0;
                NumParentCampaignswithMultiChildSubscriber=0;

                /* Close the second pass file before opening the second pass file for reading the campaign data */
                status = CloseCampaignCacheFile();
                ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

                status = OpenCampaignCacheFileForRead();
                ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

                /* Get the first processing campaign data from the second pass file*/
                status = CARMAN_GetCollectionSetIndex(CurrentCollectionSet, &collsetindex);
                ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);

                status = CARMAN_GetCollectionDatafromFile(collsetindex);
                ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);

                ATM_LOG_LOW_REPORT_0("Get next campaign");
                status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_NEXT_CAMPAIGN);
                ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
                ATM_LOG_MIL_DYNAMIC_MANIFEST_PASS_2_PROCESS_START (ManifestProcessDynamicDebugCounter);
            }
            else
            {
                ATM_LOG_LOW_REPORT_0("End of list reached");
                status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_END_OF_MANIFEST);
                ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
            }
        }
    }
    else if (status == CAMPMAN_STATUS_SYNTAX_ERROR)
    {
        ATM_LOG_ERROR_0("Syntsx error - send manifest error");
        status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_MANIFEST_ERROR);
        ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
    }
    else
    {
        ATM_LOG_ERROR_1("Error, status = 0x%x. Send manifest error", status);
        status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_MANIFEST_ERROR);
        ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
    }

    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_ING_ProcessComplete(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_ING_ProcessComplete)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
    bool campaign_recovery_enabled = false;
    uint16_t msg_type = E_CAMPMAN_MSG_TYPE_MANAGER_COMPLETE;

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    EMS_SRV_MSG     msg={0};
    EMS_SRV_CMP_PROCESS_INFO info={0};
#endif /* FEATURE_EMS_TEST_FRAME_WORK */

	ATM_LOG_FN_ENTRY();

    /* Reset the variables at the end of manifest */
    parentCampaignId = 0U;
    isValidChildCampaignFound = false;
    NumberOfCampaignModuleProcessed = 0U;
    FirstModuleProcessComplete = false;
    IsLastCmpnInFile = false;

    is_next_cmpn_process_to_be_cancelled = false;

    /* Remove the second pass file from the disk*/
    status = RemoveCampaignCacheFile();
    ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

    status = CAMPMAN_GetCampaignRecoveryEnabled(&campaign_recovery_enabled);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

    if (campaign_recovery_enabled == true)
    {
        status =  CAMPMAN_DB_UPDATER_InsertOrUpdateCampaignRecoveryData();  ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    }

	status =  CAMPMAN_DB_UPDATER_DeleteObsoleteCampaigns();		        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
	status =  CAMPMAN_DB_UPDATER_DeleteObsoleteAds();			        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
	status =  CAMPMAN_DB_UPDATER_DeleteObsoleteCAI();			        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
	status =  CancelNotReferredAssets();

    /* If all assests have been deleted */
    if (status == CAMPMAN_STATUS_OK)
    {

    	status =  CAMPMAN_DB_UPDATER_DeleteNotReferredInstances();	        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    	status =  CAMPMAN_DB_UPDATER_SetInstancesToNotNew();		        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

    	/*close asset acquisition sessions*/
    	status = ATMLIB_MPL_CONTENT_EndSession(AssetAcquisitionRequestSession);
    	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
    	AssetAcquisitionRequestSession = ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID;
    	status = ATMLIB_MPL_CONTENT_EndSession(AssetAcquisitionCancelSession);
    	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
    	AssetAcquisitionCancelSession = ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID;

        ATM_LOG_MIL_DYNAMIC_MANIFEST_END( ManifestProcessDynamicDebugCounter , NumCopyRotationCampaigns,MaxNumCopyRotationInstances,NumChildCampaigns);
    	ATM_LOG_MIL_DYNAMIC_MANIFEST_PROCESSED(f_atmIngestionMilestones.selected_campaigns, f_atmIngestionMilestones.total_campaigns,
    	                                       f_atmIngestionMilestones.assets_booked, f_atmIngestionMilestones.assets_deleted);

#ifdef FEATURE_EMS_TEST_FRAME_WORK
    /*Set CMP Process Info*/
    info.state = EMS_SRV_LDAI_CMP_PROCESS_COMPLETED;
    info.module_ver = Campaign_module_ver_num[NumberOfCampaignModuleProcessed];
    info.cmp_total = f_atmIngestionMilestones.total_campaigns;
    info.cmp_slctd = f_atmIngestionMilestones.selected_campaigns;
    info.assets_booked = f_atmIngestionMilestones.assets_booked;
    info.assets_deleted = f_atmIngestionMilestones.assets_deleted;
    EMS_SRV_Set_CmpProcessInfo(&info);

    /*Send Msg to EMS only if EMS test is requested CMP Process states*/
    if(EMS_SRV_Get_IsCmpProcessVerifyRequested())
    {
        ATM_LOG_LOW_REPORT_1("Sending EMS_SRV_LDAI_CMP_PROCESS_COMPLETED Msg to EMS for Module=%u",Campaign_module_ver_num[NumberOfCampaignModuleProcessed]);
        msg.msg_class = E_EMS_SRV_CLASS_LDAI_VERIFY_CMP_PROCESS;
        msg.info.ems_cmp_process_info.state = EMS_SRV_LDAI_CMP_PROCESS_COMPLETED;
        msg.info.ems_cmp_process_info.module_ver = Campaign_module_ver_num[NumberOfCampaignModuleProcessed];
        msg.info.ems_cmp_process_info.cmp_total = f_atmIngestionMilestones.total_campaigns;
        msg.info.ems_cmp_process_info.cmp_slctd = f_atmIngestionMilestones.selected_campaigns;
        msg.info.ems_cmp_process_info.assets_booked = f_atmIngestionMilestones.assets_booked;
        msg.info.ems_cmp_process_info.assets_deleted = f_atmIngestionMilestones.assets_deleted;
        EMS_SRV_SendMessage(&msg);
    }
#endif /*FEATURE_EMS_TEST_FRAME_WORK*/

    	ATM_LOG_LOW_REPORT_0("Asset Acquisition Session Ended OK");
    	CAMPMAN_DEBUG_UTILS_PrintCat();
        msg_type = E_CAMPMAN_MSG_TYPE_MANAGER_COMPLETE;
    }
    else if (status == CAMPMAN_STATUS_DELETION_NOT_COMPLETED)
    {
        /* Still more assets to mark for deletion, let's send the same message to this thread to carry on*/
    	ATM_LOG_LOW_REPORT_0("Assets deletion not finished yet");
        msg_type = E_CAMPMAN_MSG_TYPE_MANAGER_END_OF_MANIFEST;
    }
    else
    {
    	ATM_LOG_ERROR_0("CancelNotReferredAssets failed");
        GOTO_ATM_EXIT_LABEL;
    }

	ATM_EXIT_POINT

	if ( ( ( (AssetAcquisitionCancelSession != ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID) ||
		 (AssetAcquisitionRequestSession != ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID) ) ) &&
		 (status != CAMPMAN_STATUS_DELETION_NOT_COMPLETED) )
	{
		ATM_LOG_LOW_REPORT_0("Asset Acquisition Sessions Did not End OK - Cancelling Sessions");
		/* Request or Cancel Sessions were not terminated successfully - Cancel asset acquisition sessions*/
		status = ATMLIB_MPL_CONTENT_CancelSession(AssetAcquisitionRequestSession);
		ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
		status = ATMLIB_MPL_CONTENT_CancelSession(AssetAcquisitionCancelSession);
		ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
	}

	status = CAMPMAN_MANAGER_SendMessage(msg_type);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

    if (msg_type == E_CAMPMAN_MSG_TYPE_MANAGER_COMPLETE)
    {
        /* Release the disk */
        if(AllowDiskRequest)
        {
            status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
            ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
        }

        /* free the carman handle */
        ATM_LOG_LOW_REPORT_1("Free CurrentCollectionSet 0x%x,", CurrentCollectionSet);
        status = CARMAN_FreeCollectionsSet(CurrentCollectionSet);
        ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);

        ATM_LOG_LOW_REPORT_0("Complete Processing Manifest");
    }
    else
    {
        status = CAMPMAN_STATUS_DELETION_NOT_COMPLETED;
    }

	ATM_LOG_FN_EXIT(status);
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_ING_ProcessRestart(void)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_ING_ProcessRestart)
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
    errno_t rc;

    ATM_LOG_FN_ENTRY();
    ATM_LOG_LOW_REPORT_0("Restart Processing Manifest");

    /* Remove the second pass file from the disk*/
    status = RemoveCampaignCacheFile();
    ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

    /* Reset Milestone stats */
    rc = memset_s(&f_atmIngestionMilestones, sizeof(ATM_Ingestion_Milestones_t), 0, sizeof(f_atmIngestionMilestones));
    ATM_XERR_GO(rc == EOK);

    qmtSecondPassFlag  = false;
    qmtSecondPassCount = 0U;
    /* Reset the variables for next processing */
    isValidChildCampaignFound = false;
    parentCampaignId = 0U;
    NumberOfCampaignModuleProcessed = 0U;
    FirstModuleProcessComplete = false;
    IsLastCmpnInFile = false;
    NumCopyRotationCampaigns = 0;
    MaxNumCopyRotationInstances=0;
    NumChildCampaigns = 0;
    NumCampaignsPerModule=0;
    NumNormalCampaignsForSubscriber=0;
    NumChildCampaignsForSubscriber=0;
    NumParentCampaignswithMultiChildSubscriber=0;
    is_next_cmpn_process_to_be_cancelled = false;

    /* Open the second pass file from the disk*/
    status = OpenCampaignCacheFileForWrite();
    ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

    status = CAMPMAN_DB_UPDATER_DeleteAllNewInstances();			ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    status = CAMPMAN_DB_UPDATER_SetCampaignsToObsolete();			ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    status = CAMPMAN_DB_UPDATER_SetAdsToObsolete();					ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    status = CAMPMAN_DB_UPDATER_SetCAIToObsolete();					ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    status = CAMPMAN_DB_UPDATER_InitializeInstancesRefCount(0U);	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

    /* Cancel asset acquisition sessions*/
    status = ATMLIB_MPL_CONTENT_CancelSession(AssetAcquisitionRequestSession);
    ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
    status = ATMLIB_MPL_CONTENT_CancelSession(AssetAcquisitionCancelSession);
    ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	/* open asset acquisition sessions*/
	status = ATMLIB_MPL_CONTENT_StartSession(&AssetAcquisitionRequestSession, ASSET_ACQUISITION_TYPE_REQUEST);
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	status = ATMLIB_MPL_CONTENT_StartSession(&AssetAcquisitionCancelSession, ASSET_ACQUISITION_TYPE_CANCEL);
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);


    /* Restart the current Collections set */
    status = CARMAN_RestartCollectionSet(CurrentCollectionSet);
    ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

    status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_RESTARTED);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(status);
    return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_ING_ProcessCanceled(void)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_ING_ProcessCanceled)
    SYSTEM_STATUS status = CAMPMAN_STATUS_ERROR;

    ATM_LOG_FN_ENTRY();
    status = CAMPMAN_DB_UPDATER_DeleteAllNewInstances();			ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    status = CAMPMAN_DB_UPDATER_InitializeInstancesRefCount(1U);	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

    ATM_EXIT_POINT

    /* Remove the second pass file from the disk*/
    status = RemoveCampaignCacheFile();
    ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

    /* Reset the variables at the end of manifest cancellation */
    qmtSecondPassFlag  = false;

    /* Reset the variables at the end of manifest */
    parentCampaignId = 0U;
    isValidChildCampaignFound = false;
    NumberOfCampaignModuleProcessed = 0U;
    FirstModuleProcessComplete = false;
    IsLastCmpnInFile = false;
    is_next_cmpn_process_to_be_cancelled = false;

    /* Cancel asset acquisition sessions*/
    status = ATMLIB_MPL_CONTENT_CancelSession(AssetAcquisitionRequestSession);
    ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
    status = ATMLIB_MPL_CONTENT_CancelSession(AssetAcquisitionCancelSession);
    ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);

    /* Release the disk */
    if(AllowDiskRequest)
    {
        status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
        ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
    }

    status = CAMPMAN_MANAGER_SendMessage(E_CAMPMAN_MSG_TYPE_MANAGER_COMPLETE);
    ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

    /* free the carman handle */
    status = CARMAN_FreeCollectionsSet(CurrentCollectionSet);
    ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);

    ATM_LOG_FN_EXIT(status);
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_ING_ProcessAbort(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_ING_ProcessAbort)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	SYSTEM_STATUS tmpStatus = CAMPMAN_STATUS_OK;

	ATM_LOG_FN_ENTRY();

    /* Remove the second pass file from the disk*/
    status = RemoveCampaignCacheFile();
    ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

    /* Reset the variables at the end of manifest Aborting */
    qmtSecondPassFlag  = false;
    /* Reset the variables at the end of manifest */
    parentCampaignId = 0U;
    isValidChildCampaignFound = false;
    NumberOfCampaignModuleProcessed = 0U;
    FirstModuleProcessComplete = false;
    IsLastCmpnInFile = false;

	/* Cancel asset acquisition sessions*/
	tmpStatus = ATMLIB_MPL_CONTENT_CancelSession(AssetAcquisitionRequestSession);
	if (tmpStatus != ATMLIB_MPL_CONTENT_STATUS_OK)
	{
		ATM_LOG_ERROR_0("Process Abort, Cancel AcqReqSession Failed");
		status = CAMPMAN_STATUS_ERROR;
	}

	tmpStatus = ATMLIB_MPL_CONTENT_CancelSession(AssetAcquisitionCancelSession);
	if (tmpStatus != ATMLIB_MPL_CONTENT_STATUS_OK)
	{
		ATM_LOG_ERROR_0("Process Abort, Cancel AcqCancelSession Failed");
		status = CAMPMAN_STATUS_ERROR;
	}

	/* Release the disk */
    if(AllowDiskRequest)
    {
        tmpStatus = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
        if (tmpStatus != ATMLIB_MPL_DISK_MAN_STATUS_OK)
        {
            ATM_LOG_ERROR_0("Process Abort, Release Disk Failed");
            status = CAMPMAN_STATUS_ERROR;
        }
    }

	/* free the carman handle */
	tmpStatus = CARMAN_FreeCollectionsSet(CurrentCollectionSet);
	if (tmpStatus != CARMAN_STATUS_OK)
	{
		ATM_LOG_ERROR_0("Process Abort, Free Collection Failed");
		status = CAMPMAN_STATUS_ERROR;
	}

	ATM_LOG_FN_EXIT(status);
	return(status);
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ProcessCampaign(const CARMAN_COLLECTION* pCollection)
{
	ATM_DEBUG_DEFINE_FUNC(ProcessCampaign)
	SYSTEM_STATUS							status;
	CAMPMAN_CAMPAIGN_PLAYOUT_CONSTRAINT_DESCRIPTOR playoutConstraints;
	CAMPMAN_CAMPAIGN_EXTENSION_DESCRIPTOR	extensionClass;
	CAMPMAN_POSITION						currentPosition = CAMPMAN_ILLEGAL_POSITION;
	uint8_t									camp_desc_type;
	uint16_t								target_profile_id;
    uint16_t                                operatorSignaling = 0u; /* if the operator signaling doesn't exit in manifest insert 0 the db */
	bool									is_fulfilled ;
	bool									is_new;
    bool                                    campaign_recovery_enabled = false;
	CARMAN_INSTANCE							instance; /* for milestones only */
	CAMPMAN_CAMPAIGN_LIMITATIONS            campman_limitations;
	bool								    is_full                         = false;
	bool								    isLiveCampaignProcessingEnabled = true;
	bool								    isAtLeastOneAssetPresent        = false;
    uint8_t                                 quotaId                         = 0U;
    uint16_t                                promoId                         = 0U;
    uint32_t                                loopCtr                         = 0U;
    QUOTA_MANAGEMENT_TABLE                  *qmtPtr                         = NULL;
    uint8_t                                 numQuotaTableEntries            = 0U;
    uint32_t                                numOfNewAssetsFound             = 0U;
    uint32_t                                numCopyRotationDesc             = 0U;
    uint32_t                                copyRotationIndex               = 0U;
	bool                                    isCopyRotationCampaign          = false;
    uint32_t                                descriptorParentcampaignid      = 0U;
    bool                                    isMatchingParentCampaignFound   = false;
    bool                                    isCampaignWithQuota             = false;
    bool                                    isPlayoutConstraintDescriptor   = false;
    bool                                    isOperatorSignallingDescriptor  = false;
    bool                                    isTargetProfileDescriptor       = false;
	bool                                    isCopyrotationChildcampEnabled  = false;
	bool                                    skipFurtherProcessingForThisChild = false;
    uint8_t*                                pCollectionData = NULL;
    uint32_t                                Collectionln=0;
    uint32_t                                recoveryTableCampaignId         = 0U;
    errno_t                                 rc;

	ATM_LOG_FN_ENTRY();
	ATM_XERR_CHECK_RAISE(pCollection != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);
	ATM_LOG_LOW_REPORT_1("Start processing campaign [%d]", pCollection->m_nCollectionID);

    rc = memset_s(&playoutConstraints,sizeof(CAMPMAN_CAMPAIGN_PLAYOUT_CONSTRAINT_DESCRIPTOR),
                  0,sizeof(CAMPMAN_CAMPAIGN_PLAYOUT_CONSTRAINT_DESCRIPTOR));
    ATM_XERR_CHECK_RAISE_P(rc, EOK, status, CAMPMAN_STATUS_ERROR);

	instance.m_nUPID = 0xffffffff;
	status = CAMPMAN_PARSER_ParseExtensionDescriptor(pCollection->m_pExtensionClass, &extensionClass);
	ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);

	if(false==qmtSecondPassFlag)
	{
	   f_atmIngestionMilestones.total_campaigns++;
	   NumCampaignsPerModule++;
	   if ( extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_CHILD )
	   {
	       NumChildCampaigns++;
	   }
	}

	/*Check to verify maximum campaigns limit*/
	if(f_atmIngestionMilestones.total_campaigns > MAX_CAMPAIGNS_SUPPORTED)
	{
		status = CAMPMAN_STATUS_OK;
		ATM_LOG_WARNING_1("Maximum number of campaigns limit reached so ignore further campaigns = %d",f_atmIngestionMilestones.total_campaigns);
		GOTO_ATM_EXIT_LABEL;
	}
	 /*Store the Collection Id */
	recoveryTableCampaignId = pCollection->m_nCollectionID;

	isLiveCampaignProcessingEnabled = CAMPMAN_IsLiveCampaignProcessingEnabled();
	if (isLiveCampaignProcessingEnabled == false)
	{
		ATM_XERR_CHECK_RAISE_S(extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_LIVE, status, CAMPMAN_STATUS_OK);
	}
	is_fulfilled = false;

	/*Adsmart L4 functionality Copy rotation and Child campaign enabling only for Darwin*/
	isCopyrotationChildcampEnabled = CAMPMAN_IsCopyrotationChildcampaignFeatureEnabled();
	if (isCopyrotationChildcampEnabled == false)
	{
	    ATM_LOG_LOW_REPORT_2("IsCopyrotationChildcampEnabled :%d AND pCollection->m_nExtensionClassId:%d", isCopyrotationChildcampEnabled,pCollection->m_nExtensionClassId);
		ATM_XERR_CHECK_RAISE_S(pCollection->m_nExtensionClassId != CAMPMAN_CAMPAIGNS_EXT_CLASS_ID_2, status, CAMPMAN_STATUS_OK);
	}
	else
	{
      ATM_LOG_LOW_REPORT_2("DARWIN isCopyrotationChildcampEnabled :%d AND pCollection->m_nExtensionClassId:%d", isCopyrotationChildcampEnabled,pCollection->m_nExtensionClassId);

	}
	while ( (status != ATM_STATUS_END_OF_LIST))
	{
		/* Find the first fulfilled target_profile descriptor */
		status = CAMPMAN_PARSER_GetNextCampaignDescriptor(&extensionClass, &currentPosition);
		ATM_XERR_CHECK_RAISE((status == ATM_STATUS_OK) || (status == ATM_STATUS_END_OF_LIST), status, CAMPMAN_STATUS_SYNTAX_ERROR);

		if (status != ATM_STATUS_END_OF_LIST)
		{
			status = CAMPMAN_PARSER_GetCampaignDescriptorType(currentPosition, &camp_desc_type);
			ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);

            ATM_LOG_HIGH_REPORT_1("Campaign descriptor type (%u)", camp_desc_type);

			/* Find the first fulfilled target_profile descriptor */
			if ((camp_desc_type == E_CAMPMAN_DESCRIPTOR_TYPE_TARGET_PROFILE) && (is_fulfilled == false))
			{
				status = CAMPMAN_PARSER_GetTargetProfileId(currentPosition, &target_profile_id);
				ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);
				ATM_LOG_HIGH_REPORT_1("Target profile found (%d)", target_profile_id);
				status = DPE_EvaluateTargetProfileExpression(target_profile_id, &is_fulfilled);
				ATM_XDEBUG_CHECK_P(status, DPE_STATUS_OK);		/* Ignore error - is_fulfilled = false */

				if (is_fulfilled == false)
				{
                    ATM_LOG_LOW_REPORT_1("Target profile id %u is fulfilled.", target_profile_id);
					ATM_LOG_MIL_DYNAMIC_CAMPAIGN_REJECTED(pCollection->m_nCollectionID, target_profile_id);
				}
				else
				{
					if (false == qmtSecondPassFlag)
					{
						if ( extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_PARENT &&
                                                 extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_CHILD )
						{
						     NumNormalCampaignsForSubscriber++;
						}
						else if ( extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_CHILD )
						{
						     NumChildCampaignsForSubscriber++;
						}
					}
				}
                isTargetProfileDescriptor = true;
			}

			if (camp_desc_type == E_CAMPMAN_DESCRIPTOR_TYPE_PLAYOUT_CONSTRAINT)
			{
				status = CAMPMAN_PARSER_ParsePlayoutConstraintDescriptor(currentPosition, &playoutConstraints);
				ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);
				if ( (extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_LIVE) && (CheckUnlimitedLimtations(&playoutConstraints) == false) )
				{
					ATM_LOG_WARNING_0("Warning, Live Campaign should not have Limitations");
				}
                isPlayoutConstraintDescriptor = true;
			}

            if (camp_desc_type == E_CAMPMAN_DESCRIPTOR_TYPE_OPERATION_SIGNALING)
			{
				status = CAMPMAN_PARSER_ParseOperatorSignalingDescriptor(currentPosition, &operatorSignaling);
				ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);
                isOperatorSignallingDescriptor = true;
			}

            if (camp_desc_type == E_CAMPMAN_DESCRIPTOR_TYPE_PROMO)
            {
				status = CAMPMAN_PARSER_ParsePromoDescriptor(currentPosition, &promoId);
				ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);
                ATM_LOG_LOW_REPORT_1("Promo: Find promo descriptor with promo_id:0x%x.",promoId);
            }

            if (camp_desc_type == E_CAMPMAN_DESCRIPTOR_TYPE_QUOTA)
			{
				status = CAMPMAN_PARSER_ParseQuotaDescriptor(currentPosition, &quotaId);
                if (ATM_STATUS_OK != status)
                {
                    quotaId = 0U;
                    ATM_LOG_WARNING_0("QMT: Unable to parse quota descriptor, will process campaign without any limitaions.");
                }
			}
            if (camp_desc_type == E_CAMPMAN_DESCRIPTOR_TYPE_COPY_ROTATION)
			{
                ATM_LOG_HIGH_REPORT_0("Parsing Copy Rotation Descriptor");

                /* If Copy Rotation Campaign is not with Extension Class Id=0x02 Ignore the Campaign */
                ATM_XERR_CHECK_RAISE((pCollection->m_nExtensionClassId == CAMPMAN_CAMPAIGNS_EXT_CLASS_ID_2),
                                       status, CAMPMAN_STATUS_UNSUPPORTED_EXTENSION_CLASS_ID);

                status = ParseCopyRotationDescriptor(currentPosition,numCopyRotationDesc);
                ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);

                numCopyRotationDesc++;
                isCopyRotationCampaign = true;
            }
            if (camp_desc_type == E_CAMPMAN_DESCRIPTOR_TYPE_PARENT_CAMPAIGN)
            {
                /* If Child Campaigns is not with Extension Class Id=0x02 Ignore the Campaign */
                ATM_XERR_CHECK_RAISE((pCollection->m_nExtensionClassId == CAMPMAN_CAMPAIGNS_EXT_CLASS_ID_2),
                                       status, CAMPMAN_STATUS_UNSUPPORTED_EXTENSION_CLASS_ID);

                /* Parsing Child campaign containing parent campaign descriptor*/
                status = CAMPMAN_PARSER_ParseParentCampaignDescriptor(currentPosition, &descriptorParentcampaignid);
                ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);
                ATM_LOG_LOW_REPORT_1("Find parent campaign descriptor with parent_campaign_id:0x%x.",descriptorParentcampaignid);
            }

		}
	}
    /* Parent Campaigns should be ignored if it has Target Profile Descriptor*/
    if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_PARENT)
    {
        if(isTargetProfileDescriptor)
        {
            status = CAMPMAN_STATUS_OK;
            ATM_LOG_WARNING_1("Parent campaign has a target profile descriptor so ignore this campaign = %d",is_fulfilled);
            GOTO_ATM_EXIT_LABEL;
        }
    }
    /* If Parent or Child type campaigns contains a copy rotation descriptor then ignore this campaign*/
    if((extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_PARENT) || (extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_CHILD))
    {
        if(isCopyRotationCampaign)
        {
            status = CAMPMAN_STATUS_OK;
            ATM_LOG_WARNING_1("Parent or Child campaign is a copy rotation campaign so ignore this campaign = %d",isCopyRotationCampaign);
            GOTO_ATM_EXIT_LABEL;
        }
    }
    if(extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_PARENT)
    {
        ATM_XERR_CHECK_RAISE_S(is_fulfilled == true, status, CAMPMAN_STATUS_OK);
    }
	/* If DB size reached MAX instances allowed and Campaing has instances (Not Live Campaign) then do not add it */
	if (extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_LIVE)
	{	/* live campaign does not contain instances */
		status = VerifySpaceForMoreAssets(AssetAcquisitionRequestSession, &is_full);
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);
        /* If there is not quota, discard the campaign */
        if ( (0U == quotaId) && (is_full == true) )
        {
            ATM_LOG_WARNING_1("Maximum assest reached and there is not quota associated to campaign:%u, let's discard it",pCollection->m_nCollectionID);
            status = CAMPMAN_STATUS_OK;
            GOTO_ATM_EXIT_LABEL;
        }
	}

    /* Code for Quota Mangement first pass processing. START */
    if ((false == qmtSecondPassFlag) && (0U != quotaId))
    {
        ATM_LOG_LOW_REPORT_1("QMT: Campaign id   %u", pCollection->m_nCollectionID);
        ATM_LOG_LOW_REPORT_1("QMT: campaign type %s", ((extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION)?"substitutuion":"live"));
        ATM_LOG_LOW_REPORT_1("QMT: Camp quotaId  %u", quotaId);

            /* Find matching quota id in the QMT. */
            DPE_GetQuotaManagementTable(&qmtPtr, &numQuotaTableEntries);

            if ((NULL != qmtPtr) && (0U < numQuotaTableEntries))
            {
                /* Try to find campaign quotaId in Quota Management Table. */
                loopCtr = 0U;
                while((qmtPtr[loopCtr].quotaId != quotaId) && (loopCtr < numQuotaTableEntries))
                {
                    loopCtr++;
                }

                if (loopCtr == numQuotaTableEntries)
                {
                    /* Could not find the campaign quota id the QMT, discarded the campaign. */

                    ATM_LOG_WARNING_1("QMT:First pass, quotaId %u not found in table, discard campaign.", quotaId);
                    ATM_XERR_CHECK_RAISE((loopCtr < numQuotaTableEntries), status, CAMPMAN_STATUS_OK);
                }
                else
                {
                    /* Campaign quotaId matches an entry in the QMT, continue with quota management. */
                    ATM_LOG_LOW_REPORT_1("QMT:First pass, found quotaId         %u", qmtPtr[loopCtr].quotaId);
                    ATM_LOG_LOW_REPORT_1("QMT:First pass, extendedQuotaFlag %s", ((qmtPtr[loopCtr].extendedQuotaFlag)?" true":"false"));
                    ATM_LOG_LOW_REPORT_1("QMT:First pass, campaignCnt           %u", qmtPtr[loopCtr].campaignCnt);
                    ATM_LOG_LOW_REPORT_1("QMT:First pass, maxCampaigns          %u", qmtPtr[loopCtr].maxCampaigns);
                    ATM_LOG_LOW_REPORT_1("QMT:First pass, assetCnt              %u", qmtPtr[loopCtr].assetCnt);
                    ATM_LOG_LOW_REPORT_1("QMT:First pass, maxAssets             %u", qmtPtr[loopCtr].maxAssets);

                    if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_PARENT)
                    {
                        /*Store the parent campaign descriptors information in structure*/
                        status = StoreParentCampaignInformation(pCollection,playoutConstraints,extensionClass,operatorSignaling,promoId);
                        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
                        /*Store the parent campaign Id*/
                        parentCampaignId = pCollection->m_nCollectionID;
                        isValidChildCampaignFound = false;
                        ATM_LOG_LOW_REPORT_1("Stored parent id = %u",parentCampaignId);
                        isCampaignWithQuota = true;
                    }
                    else if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_CHILD)
                    {
                        /*Find the suitable Parent matching Campaign is found*/
                        isMatchingParentCampaignFound = FindMatchingParentCampaign(descriptorParentcampaignid);
                        if ((isMatchingParentCampaignFound == true) && (isValidChildCampaignFound == false))
                        {
                            isValidChildCampaignFound = true;
			                isThisParentCampaignAlreadyCounted=false;
                            isCampaignWithQuota = true;
                            ATM_LOG_LOW_REPORT_1("Matching Parent Campaign Id is found in the list link the assets to the parent = %u",descriptorParentcampaignid);
                        }
                        /*If suitable Parent matching campaign is not found then ignore the child campaign*/
                        else
                        {
                            if ( isThisParentCampaignAlreadyCounted == false)
                            {
                               NumParentCampaignswithMultiChildSubscriber++;
                            }
                            isThisParentCampaignAlreadyCounted=true;
                            status = CAMPMAN_STATUS_OK;
                            ATM_LOG_WARNING_0("First targeted child matching parent campaign is already found, ignore the remaining childs matching parent");
                            GOTO_ATM_EXIT_LABEL;
                        }
                    }
                    else
                    {
                        /*Do Nothing*/
                    }
                    if ((is_full == false) || (extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_LIVE))
                    {
                        if (qmtPtr[loopCtr].campaignCnt >= qmtPtr[loopCtr].maxCampaigns)
                        {
                            ATM_LOG_WARNING_4("QMT:First pass, the quota has been reached for quotaId %u, campaign id:%u will not be ingested. Substituted type campaigns ingested %u, maxCampaigns %u",
                                               qmtPtr[loopCtr].quotaId, pCollection->m_nCollectionID,
                                               qmtPtr[loopCtr].campaignCnt, qmtPtr[loopCtr].maxCampaigns);

                            if (true == qmtPtr[loopCtr].extendedQuotaFlag)
                            {
                                ATM_LOG_HIGH_REPORT_1("QMT:First pass, campaign %u is marked for 2nd pass parse.", pCollection->m_nCollectionID);

                                /*Store the campaign information in second pass file for 2nd pass*/
                                status = CARMAN_GetCollectionInfo(&pCollectionData, &Collectionln);
                                ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);

                                status = WriteCampaignDataintoCacheFile(pCollectionData, Collectionln);
                                ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

                                if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_PARENT)
                                {
                                   ATM_LOG_HIGH_REPORT_1("QMT:First pass,Parent campaign %u is marked for 2nd pass parse.", pCollection->m_nCollectionID);
                                   qmtSecondPassCount++;
                                   if (qmtSecondPassCount >= MAX_CAMPS_FOR_QMT_SECOND_PASS)
                                   {
                                       ATM_LOG_WARNING_0("QMT:First pass, table for 2nd pass is full");
                                   }
                                }
                                if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_CHILD)
                                {
                                    if(isMatchingParentCampaignFound)
                                    {
                                        ATM_LOG_HIGH_REPORT_1("QMT:First pass,Child campaign = %u is marked for 2nd pass parse.",pCollection->m_nCollectionID);
                                       qmtSecondPassCount++;
                                       if (qmtSecondPassCount >= MAX_CAMPS_FOR_QMT_SECOND_PASS)
                                       {
                                           ATM_LOG_WARNING_0("QMT:First pass, table for 2nd pass is full");
                                       }
                                    }
                                }
                                if((extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_LIVE) || (extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION))
                                {
                                    ATM_LOG_HIGH_REPORT_1("QMT:First pass, campaign %u is marked for 2nd pass parse.", pCollection->m_nCollectionID);
                                    qmtSecondPassCount++;
                                    if (qmtSecondPassCount >= MAX_CAMPS_FOR_QMT_SECOND_PASS)
                                    {
                                        ATM_LOG_WARNING_0("QMT:First pass, table for 2nd pass is full");
                                    }
                                }
                            }
                            status = CAMPMAN_STATUS_OK;
                            ATM_XERR_GO_ZERO("QMT:First pass, campaign quota reached, not ingesting this campaign.");
                        }
                        else
                        {
                            ATM_LOG_LOW_REPORT_1("QMT:First pass, there is space for %u campaigns.", (qmtPtr[loopCtr].maxCampaigns - qmtPtr[loopCtr].campaignCnt));
                        }

                        /* If it is a live campaign there won't be any assets */
                        if ((extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_LIVE) && (extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_PARENT))
                        {
                            /* Determine if any of the assets for this campaign are not already in the database, i.e. new assets that are unkown to the STB. */
                            status = CheckSpaceForNewAssets(&numOfNewAssetsFound);
                            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_OK);  /* If there is a problem skip this campaign gracefully. */

                            ATM_LOG_LOW_REPORT_1("QMT:First pass, new assests found %u.", numOfNewAssetsFound);

                            /* Check to see if the new assets found do not break the quota limits. */
                            if ((qmtPtr[loopCtr].assetCnt + numOfNewAssetsFound) > qmtPtr[loopCtr].maxAssets)
                            {
                                ATM_LOG_WARNING_1("QMT:First pass, not enough quota to add %u new assests.", numOfNewAssetsFound);

                                if (true == qmtPtr[loopCtr].extendedQuotaFlag)
                                {
                                    /* Mark this campaign id for 2nd pass. */
                                    ATM_LOG_HIGH_REPORT_1("QMT:First pass, campaign %u is marked for 2nd pass parse.", pCollection->m_nCollectionID);

                                    /*Store the campaign information in second pass file for 2nd pass*/
                                    status = CARMAN_GetCollectionInfo(&pCollectionData, &Collectionln);
                                    ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);

                                    status = WriteCampaignDataintoCacheFile(pCollectionData, Collectionln);
                                    ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

                                    if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_PARENT)
                                    {
                                       ATM_LOG_HIGH_REPORT_1("QMT:First pass,Parent campaign %u is marked for 2nd pass parse.", pCollection->m_nCollectionID);
                                       qmtSecondPassCount++;
                                       if (qmtSecondPassCount >= MAX_CAMPS_FOR_QMT_SECOND_PASS)
                                       {
                                           ATM_LOG_WARNING_0("QMT:First pass, table for 2nd pass is full");
                                       }
                                    }
                                    if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_CHILD)
                                    {
                                        if(isMatchingParentCampaignFound)
                                        {
                                            ATM_LOG_HIGH_REPORT_1("QMT:First pass,Child campaign = %u is marked for 2nd pass parse.",pCollection->m_nCollectionID);
                                            qmtSecondPassCount++;
                                            if (qmtSecondPassCount >= MAX_CAMPS_FOR_QMT_SECOND_PASS)
                                            {
                                                ATM_LOG_WARNING_0("QMT:First pass, table for 2nd pass is full");
                                            }
                                        }
                                    }
                                    if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION)
                                    {
                                        ATM_LOG_HIGH_REPORT_1("QMT:First pass, campaign %u is marked for 2nd pass parse.", pCollection->m_nCollectionID);
                                        qmtSecondPassCount++;
                                        if (qmtSecondPassCount >= MAX_CAMPS_FOR_QMT_SECOND_PASS)
                                        {
                                            ATM_LOG_WARNING_0("QMT:First pass, table for 2nd pass is full");
                                        }
                                    }
                                }
                                status = CAMPMAN_STATUS_OK;
                                ATM_XERR_GO_ZERO("QMT:First pass, no quota remaining for these assets, not ingesting this campaign.");
                            }
                            else
                            {
                                ATM_LOG_HIGH_REPORT_2("QMT:First pass, after adding %u assets the remaining asset quota is %d", numOfNewAssetsFound, (qmtPtr[loopCtr].maxAssets - qmtPtr[loopCtr].assetCnt - numOfNewAssetsFound));
                            }
                            if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION)
                            {
                                qmtPtr[loopCtr].assetCnt += numOfNewAssetsFound;
                            }
                            /* If the first targeted child campaign matching parent campaign is found then consider this campaign assets towards quota */
                            else if(isMatchingParentCampaignFound)
                            {
                                qmtPtr[loopCtr].assetCnt += numOfNewAssetsFound;
                                ATM_LOG_LOW_REPORT_1("QMT:First targeted child matching parent is found consider this assets towards quota = %u.", pCollection->m_nCollectionID);
                            }
                            else
                            {
                                /*Do Nothing*/
                            }
                        }
                        if((extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_LIVE) || (extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION))
                        {
                            qmtPtr[loopCtr].campaignCnt += 1U;
                        }
                        /* If the first targeted child campaign matching parent campaign is found then consider this campaign towards quota */
                        else if(isMatchingParentCampaignFound)
                        {
                            qmtPtr[loopCtr].campaignCnt += 1U;
                            ATM_LOG_LOW_REPORT_1("QMT:First targeted child matching parent is found consider this campaign towards quota = %u.", pCollection->m_nCollectionID);
                        }
                        else
                        {
                            /*Do Nothing*/
                        }
                        ATM_LOG_LOW_REPORT_3("QMT:First pass, for quota id %u the Campaign count is %u and the Asset count is %u.", qmtPtr[loopCtr].quotaId, qmtPtr[loopCtr].campaignCnt, qmtPtr[loopCtr].assetCnt);
                    }
                    /* In case we reached the maximum of assets we still need to check whether a campaign can be ingested */
                    else
                    {
                        if (true == qmtPtr[loopCtr].extendedQuotaFlag)
                        {

                            /*Store the campaign information in second pass file for 2nd pass*/
                            status = CARMAN_GetCollectionInfo(&pCollectionData, &Collectionln);
                            ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);

                            status = WriteCampaignDataintoCacheFile(pCollectionData, Collectionln);
                            ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

                            if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_PARENT)
                            {
                               ATM_LOG_HIGH_REPORT_1("QMT:First pass,Parent campaign %u is marked for 2nd pass parse.", pCollection->m_nCollectionID);
                               qmtSecondPassCount++;
                               if (qmtSecondPassCount >= MAX_CAMPS_FOR_QMT_SECOND_PASS)
                               {
                                   ATM_LOG_WARNING_0("QMT:First pass, table for 2nd pass is full");
                               }
                            }
                            if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_CHILD)
                            {
                               if(isMatchingParentCampaignFound)
                               {

                                   ATM_LOG_HIGH_REPORT_1("QMT:First pass, Child campaign = %u is marked for 2nd pass parse.", pCollection->m_nCollectionID);
                                   qmtSecondPassCount++;
                                   if (qmtSecondPassCount >= MAX_CAMPS_FOR_QMT_SECOND_PASS)
                                   {
                                       ATM_LOG_WARNING_0("QMT:First pass, table for 2nd pass is full");
                                   }
                               }
                            }
                            if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION)
                            {
                               ATM_LOG_HIGH_REPORT_1("QMT:First pass, campaign %u is marked for 2nd pass parse.", pCollection->m_nCollectionID);
                               qmtSecondPassCount++;
                               if (qmtSecondPassCount >= MAX_CAMPS_FOR_QMT_SECOND_PASS)
                               {
                                   ATM_LOG_WARNING_0("QMT:First pass, table for 2nd pass is full");
                               }
                            }
                        }
                        else
                        {
                            ATM_LOG_HIGH_REPORT_1("QMT:First pass, max assests reached and campaign %u is not marked for 2nd pass", pCollection->m_nCollectionID);
                            status = CAMPMAN_STATUS_OK;
                            GOTO_ATM_EXIT_LABEL;
                        }
                    }
                }
            }
            else
            {
                ATM_LOG_WARNING_0("QMT:First pass, no Quota Management Table (ptr) means no QMT and process without limits.");
            }
    }
    else
    {
        /* Skip QM processing because either the quota descriptor id was 0, or the second pass QM processing is in action. */
        ATM_LOG_LOW_REPORT_2("QMT:First pass, skipping QMT processing: quotaId %u, qmtSecondPassFlag %d", quotaId, qmtSecondPassFlag);
    }
    /* Code for Quota Management first pass processing. END */

    /* Code for Quota Management second pass processing. START */
    if (qmtSecondPassFlag)
    {
        if ( (is_full == false) || (extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_LIVE) )
        {
            ATM_LOG_LOW_REPORT_1("QMT:Second pass adding %u.", pCollection->m_nCollectionID);
            if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_PARENT)
            {
               /*Store the parent campaign descriptors information in structure*/
                status = StoreParentCampaignInformation(pCollection,playoutConstraints,extensionClass,operatorSignaling,promoId);
                ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
                /*Store the parent campaign Id*/
                parentCampaignId = pCollection->m_nCollectionID;
                isValidChildCampaignFound = false;
                ATM_LOG_LOW_REPORT_1("QMT:Parent campaign id = %u.", parentCampaignId);
               qmtSecondPassIndex++;
               ATM_LOG_LOW_REPORT_2("Second pass idx now %d, count %d", qmtSecondPassIndex, qmtSecondPassCount);
                isCampaignWithQuota = true;
            }
            else if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_CHILD)
            {
               qmtSecondPassIndex++;

               ATM_LOG_LOW_REPORT_2("Second pass idx now %d, count %d", qmtSecondPassIndex, qmtSecondPassCount);

               /*Find the suitable Parent matching Campaign is found*/
               isMatchingParentCampaignFound = FindMatchingParentCampaign(descriptorParentcampaignid);
               if ((isMatchingParentCampaignFound == true) && (isValidChildCampaignFound == false))
               {
                   isValidChildCampaignFound = true;
                   isCampaignWithQuota = true;
                   ATM_LOG_LOW_REPORT_1("Matching Parent Campaign Id is found in the list link the assets to the parent = %u",descriptorParentcampaignid);
               }
               /*If suitable Parent matching campaign is not found then ignore the child campaign*/
               else
               {
                   status = CAMPMAN_STATUS_OK;
                   ATM_LOG_WARNING_0("First targeted child matching parent campaign is already found, ignore the remaining childs matching parent");
                   skipFurtherProcessingForThisChild = true;
               }
            }
            else
            {
               /*Do Nothing*/
            }

            if((extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_PARENT) && (extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_CHILD))
            {
                qmtSecondPassIndex++;
                ATM_LOG_LOW_REPORT_2("Second pass idx now %d, count %d", qmtSecondPassIndex, qmtSecondPassCount);
            }
            /*If number of campaings marked for second pass and number of campaigns processed in second pass are equal then stop second pass processing*/
            if(qmtSecondPassIndex == qmtSecondPassCount)
            {
                IsLastCmpnInFile = true;
                ATM_LOG_LOW_REPORT_0("Second parse campaign processing completes");
            }
            if (qmtSecondPassIndex > qmtSecondPassCount)
            {
                qmtSecondPassCount = 0U;
                status = CARMAN_STATUS_END_OF_LIST;
                ATM_XERR_GO_ZERO("QMT:There are no more campaigns for second pass to be processed");
            }

            if(skipFurtherProcessingForThisChild)
            {
                skipFurtherProcessingForThisChild = false;
                GOTO_ATM_EXIT_LABEL;
            }
        }
        else
        {
                /* We have reached the maximum number of assets, let's check whether at least one of the assets is already present */
                status = CheckInstancePresent(&isAtLeastOneAssetPresent);
                ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_OK); /* If there is a problem skip this campaign gracefully. */

                if (isAtLeastOneAssetPresent == false)
                {
                    ATM_LOG_WARNING_0("QMT:Second pass number max of assets is reached and none of the assets is already in the DB");
                    GOTO_ATM_EXIT_LABEL;
                }
                else
                {
                    ATM_LOG_LOW_REPORT_0("QMT:Second pass number max of assets is reached at least one asset is already in the DB");
                }
                if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_PARENT)
                {
                    /*Store the parent campaign descriptors information in structure*/
                     status = StoreParentCampaignInformation(pCollection,playoutConstraints,extensionClass,operatorSignaling,promoId);
                     ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
                     /*Store the parent campaign Id*/
                     parentCampaignId = pCollection->m_nCollectionID;
                     isValidChildCampaignFound = false;
                     ATM_LOG_LOW_REPORT_1("QMT:Parent campaign id = %u.", parentCampaignId);

                     qmtSecondPassIndex++;
                     ATM_LOG_LOW_REPORT_2("Second pass idx now %d, count %d", qmtSecondPassIndex, qmtSecondPassCount);
                     isCampaignWithQuota = true;
                }
                else if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_CHILD)
                {
                    qmtSecondPassIndex++;

                    ATM_LOG_LOW_REPORT_2("Second pass idx now %d, count %d", qmtSecondPassIndex, qmtSecondPassCount);

                    /*Find the suitable Parent matching Campaign is found*/
                    isMatchingParentCampaignFound = FindMatchingParentCampaign(descriptorParentcampaignid);
                    if ((isMatchingParentCampaignFound == true) && (isValidChildCampaignFound == false))
                    {
                        isValidChildCampaignFound = true;
                        isCampaignWithQuota = true;
                        ATM_LOG_LOW_REPORT_1("Matching Parent Campaign Id is found in the list link the assets to the parent = %u",descriptorParentcampaignid);
                    }
                    /*If suitable Parent matching campaign is not found then ignore the child campaign*/
                    else
                    {
                        status = CAMPMAN_STATUS_OK;
                        ATM_LOG_WARNING_0("First targeted child matching parent campaign is already found, ignore the remaining childs matching parent");
                        skipFurtherProcessingForThisChild = true;
                    }
                }
                else
                {
                    /*Do Nothing*/
                }
                ATM_LOG_LOW_REPORT_1("QMT:Second pass adding %u.", pCollection->m_nCollectionID);

                if((extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_PARENT) && (extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_CHILD))
                {
                    qmtSecondPassIndex++;
                    ATM_LOG_LOW_REPORT_2("Second pass idx now %d, count %d", qmtSecondPassIndex, qmtSecondPassCount);
                }
                /*If number of campaings marked for second pass and number of campaigns processed in second pass are equal then stop second pass processing*/
                if(qmtSecondPassIndex == qmtSecondPassCount)
                {
                    IsLastCmpnInFile = true;
                    ATM_LOG_LOW_REPORT_0("Second parse campaign processing completes.");
                }
                if (qmtSecondPassIndex > qmtSecondPassCount)
                {
                    qmtSecondPassCount = 0U;
                    status = CARMAN_STATUS_END_OF_LIST;
                    ATM_XERR_GO_ZERO("QMT:Second pass there are no more campaigns for second passing.");
                }

                if(skipFurtherProcessingForThisChild)
                {
                    skipFurtherProcessingForThisChild = false;
                    GOTO_ATM_EXIT_LABEL;
                }
        }
    }
    /* Code for Quota Management second pass processing. END */

    if((!isCampaignWithQuota))
    {
        if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_PARENT)
        {
            /*Store the parent campaign descriptors information in structure*/
            status = StoreParentCampaignInformation(pCollection,playoutConstraints,extensionClass,operatorSignaling,promoId);
            ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
            /*Store the parent campaign id*/
            parentCampaignId = pCollection->m_nCollectionID;
            isValidChildCampaignFound = false;
            ATM_LOG_LOW_REPORT_1("Stored parent id = %u",parentCampaignId);

            /*store the parent campaigns into cache file for second pass parsing irrespective of the quota id. 
            This is to handle the scenario when parent campaign comes with quota id=0 but child campaign with valid quota id (1-255) and is marked for second pass */
            status = CARMAN_GetCollectionInfo(&pCollectionData, &Collectionln);
            ATM_XDEBUG_CHECK_P(status, CARMAN_STATUS_OK);

            status = WriteCampaignDataintoCacheFile(pCollectionData, Collectionln);
            ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

            qmtSecondPassCount++;
            if (qmtSecondPassCount >= MAX_CAMPS_FOR_QMT_SECOND_PASS)
            {
                ATM_LOG_WARNING_0("QMT:First pass, table for 2nd pass is full");
            }
        }
        else if(extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_CHILD)
        {
            /*Find the suitable Parent matching Campaign*/
            isMatchingParentCampaignFound = FindMatchingParentCampaign(descriptorParentcampaignid);
            if ((isMatchingParentCampaignFound == true) && (isValidChildCampaignFound == false))
            {
                isValidChildCampaignFound = true;
                isThisParentCampaignAlreadyCounted=false;
                ATM_LOG_LOW_REPORT_1("Matching Parent Campaign Id is found in the list link the assets to the parent = %u",descriptorParentcampaignid);
            }
            /*If suitable Parent matching campaign is not found then ignore the child campaign*/
            else
            {
                if ( isThisParentCampaignAlreadyCounted == false)
                {
                   NumParentCampaignswithMultiChildSubscriber++;
                }
                isThisParentCampaignAlreadyCounted=true;
                status = CAMPMAN_STATUS_OK;
                ATM_LOG_WARNING_0("First targeted child matching parent campaign is already found, ignore the remaining childs matching parent");
                GOTO_ATM_EXIT_LABEL;
            }
        }
        else
        {
            /*Do Nothing*/
        }
    }
    /*Checking for parent descriptors overlap with child descriptors of first targeted child matching parent*/
    if(isMatchingParentCampaignFound)
    {
        /*If first targeted child matching parent containing OperatorSignallingDescriptor is not found then we need to consider parent OperatorSignallingDescriptor*/
        if(!isOperatorSignallingDescriptor)
        {
            isOperatorSignallingDescriptor = parent_campaign_descriptors.operatorSignaling;
            ATM_LOG_LOW_REPORT_0("Matching child with parent dont have OperatorSignallingDescriptor so consider parent campaign descriptor");
        }
        /*If first targeted child matching parent containing playoutconstraintdescriptor is not found then we need to consider parent playoutconstraintdescriptor*/
        if(!isPlayoutConstraintDescriptor)
        {
            campman_limitations.max_impressions_in_time_period = parent_campaign_descriptors.parent_campaign_limitation.max_impressions_in_time_period;
            campman_limitations.max_impressions                = parent_campaign_descriptors.parent_campaign_limitation.max_impressions;
            campman_limitations.min_spacing                    = parent_campaign_descriptors.parent_campaign_limitation.min_spacing;
            campman_limitations.time_period_in_days            = parent_campaign_descriptors.parent_campaign_limitation.time_period_in_days;
            ATM_LOG_LOW_REPORT_0("Matching child with parent dont have PlayoutConstraintDescriptor so consider parent campaign descriptor");
        }
        else
        {
            campman_limitations.max_impressions_in_time_period = playoutConstraints.m_nMaxImpressionsInTimePeriod;
            campman_limitations.max_impressions                = playoutConstraints.m_nMaxImpressions;
            campman_limitations.min_spacing                    = playoutConstraints.m_nSeparation;
            campman_limitations.time_period_in_days            = playoutConstraints.m_nTimePeriodInDays;
            ATM_LOG_LOW_REPORT_0("Matching child with parent has its own PlayoutConstraintDescriptor so consider child descriptor");
        }
    }
    /*Add the campaign into CMP table apart from Parent and Child campaigns */
    if((extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION) || (extensionClass.m_eCampaignType == E_CAMPMAN_CAMPAIGN_TYPE_LIVE))
    {
        /*This is the point where campaigns are added to the  DB.*/
        ATM_LOG_HIGH_REPORT_0("Campaign is suitable, add it!");
        f_atmIngestionMilestones.selected_campaigns++;

        campman_limitations.max_impressions_in_time_period = playoutConstraints.m_nMaxImpressionsInTimePeriod;
        campman_limitations.max_impressions                = playoutConstraints.m_nMaxImpressions;
        campman_limitations.min_spacing                    = playoutConstraints.m_nSeparation;
        campman_limitations.time_period_in_days            = playoutConstraints.m_nTimePeriodInDays;
        status = CAMPMAN_DB_UPDATER_InsertOrUpdateCampaign(pCollection->m_nCollectionID,
                                                          (uint8_t)(extensionClass.m_eCampaignType),
                                                           pCollection->m_nVersion,
                                                          (uint32_t)(pCollection->m_nStartDate),
                                                          (uint32_t)(pCollection->m_nEndDate),
                                                           &campman_limitations,
                                                           operatorSignaling,
                                                           promoId,
                                                           isCopyRotationCampaign,
                                                           &is_new);
        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    }
    else if(isMatchingParentCampaignFound)
    {
        /*This is the point where targeted child campaign matching parent are added to the  DB.*/
        ATM_LOG_HIGH_REPORT_0("Parent Campaign is suitable, add it!");
        f_atmIngestionMilestones.selected_campaigns++;
        status = CAMPMAN_DB_UPDATER_InsertOrUpdateCampaign(parentCampaignId,
                                                           parent_campaign_descriptors.campaign_type,
                                                           pCollection->m_nVersion,
                                                          (uint32_t)(pCollection->m_nStartDate),
                                                          (uint32_t)(pCollection->m_nEndDate),
                                                           &campman_limitations,
                                                           operatorSignaling,
                                                           promoId,
                                                           isCopyRotationCampaign,
                                                           &is_new);
        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

        /*Store the Collection Id of Parent Campaign*/
        recoveryTableCampaignId = parentCampaignId;
        ATM_LOG_LOW_REPORT_1("Parent Campaign Id = %d", recoveryTableCampaignId);
    }
    else
    {
        /*Do Nothing*/
    }
    /* No need to check Recovery table for Parent Campaign*/
    if((extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_PARENT))
    {
        status = CAMPMAN_GetCampaignRecoveryEnabled(&campaign_recovery_enabled);
        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

        if (campaign_recovery_enabled == true)
        {
            /* Update the household and daily capping counts from the Campaign Recovery Table if this campaign is present in it  */
            status = CAMPMAN_DB_UPDATER_UpdateCappingValuesFromCrd(recoveryTableCampaignId);
            ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
            /* Delete the campaign from the CRD if it was present */
            status = CAMPMAN_DB_UPDATER_DeleteCampaignFromCrd(recoveryTableCampaignId);
            ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
        }
    }
	if ((extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_LIVE) && (extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_PARENT))
	{
        /*----- This is the point where assets are added to the DB. ---------------------*/
        /* live campaign and parent campaign does not contain instances */
		status = ProcessInstancess(pCollection, &instance,descriptorParentcampaignid);
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
	}

	/* If there are too many copy rotation descriptors avoid overflow */
	if (numCopyRotationDesc > MAX_COPY_ROTATION_DESCRIPTORS)
	{
	    ATM_LOG_WARNING_1("QMT: Too many copy rotation descriptors more than %u would be ignored", MAX_COPY_ROTATION_DESCRIPTORS);
	    numCopyRotationDesc = MAX_COPY_ROTATION_DESCRIPTORS;
	}

	/* If the end time for Date time rotation method is 0 then update by the startDateTime of the
	   next rotation instance or by the end of the Campaign, whichever is the sooner*/
	if((extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_LIVE) && (isCopyRotationCampaign == true))
    {
        if ((copyRotation[numCopyRotationDesc - 1].m_nRotation_Method == DATE_TIME_ROTATION_METHOD) &&
                 (copyRotation[numCopyRotationDesc - 1].m_nEndDateTime == copyRotation[numCopyRotationDesc - 1].m_nStartDateTime))
        {
            ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_DATE_TIME_EXCEPTION ( ManifestProcessDynamicDebugCounter,copyRotation[numCopyRotationDesc - 1].m_nStartDateTime, copyRotation[numCopyRotationDesc - 1].m_nEndDateTime);
        }
	    if((copyRotation[numCopyRotationDesc - 1U].m_nRotation_Method == DATE_TIME_ROTATION_METHOD) &&
	       (copyRotation[numCopyRotationDesc - 1U].m_nEndDateTime == 0U))
        {
	        copyRotation[numCopyRotationDesc - 1U].m_nEndDateTime = pCollection->m_nEndDate;
        }

	    /* Changed the end date for last item above... Move start date to end date of previous item in a chain */
	    if (copyRotationIndex > 1U)
        {
	        for(copyRotationIndex = (numCopyRotationDesc - 2U);copyRotationIndex >= 0;copyRotationIndex--)
            {
	            if(copyRotation[copyRotationIndex].m_nRotation_Method == DATE_TIME_ROTATION_METHOD)
                {
	                if(copyRotation[copyRotationIndex].m_nEndDateTime == 0U)
	                {
	                    copyRotation[copyRotationIndex].m_nEndDateTime = copyRotation[copyRotationIndex + 1U].m_nStartDateTime;
	                }
                }
            }
        }

        copyRotationIndex = 0U;
    }

    if( isCopyRotationCampaign == true )
    {
        if ( numCopyRotationDesc == 0 )
        {
            ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_NO_INSTANCE_EXCEPTION(ManifestProcessDynamicDebugCounter);
        }
        else
        {
            for(copyRotationIndex= 0;copyRotationIndex < numCopyRotationDesc -1;copyRotationIndex++ )
            {
                if((copyRotation[copyRotationIndex].m_nOrder == copyRotation[numCopyRotationDesc-1].m_nOrder) &&
                     (copyRotation[copyRotationIndex].m_nRotation_Method == copyRotation[numCopyRotationDesc-1].m_nRotation_Method))
                {
                    ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_NO_UNIQUE_ORDER(ManifestProcessDynamicDebugCounter,copyRotation[numCopyRotationDesc-1].m_nRotation_Method,copyRotation[numCopyRotationDesc-1].m_nOrder);
                }
            }
            NumCopyRotationCampaigns++;
            if ( MaxNumCopyRotationInstances < numCopyRotationDesc )
            {
              MaxNumCopyRotationInstances = numCopyRotationDesc;
            }
        }
    }

    if ((extensionClass.m_eCampaignType != E_CAMPMAN_CAMPAIGN_TYPE_LIVE) && (isCopyRotationCampaign == true))
    {
        for(copyRotationIndex= 0;copyRotationIndex < numCopyRotationDesc;copyRotationIndex++ )
        {
            /*This is the point where Copy rotation information are added to the DB.*/
            status = UpdateAdTableWithCopyRotationProperties(pCollection->m_nCollectionID,copyRotationIndex);
            ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
            ATM_LOG_HIGH_REPORT_0("Adding copy rotation properties to Ad table");
        }
    }
	ATM_LOG_MIL_DYNAMIC_CAMPAIGN_INFO_1(pCollection->m_nCollectionID,
                                        pCollection->m_nStartDate,
                                        pCollection->m_nEndDate,
                                        instance.m_nUPID);

	ATM_LOG_MIL_DYNAMIC_CAMPAIGN_INFO_2(pCollection->m_nCollectionID,
                                        campman_limitations.max_impressions_in_time_period,
                                        1,
                                        campman_limitations.max_impressions,
                                        campman_limitations.min_spacing);

    ATM_EXIT_POINT
	ATM_LOG_FN_EXIT(status);
	return status;
}

/*---------------------------------------------------------------------------*/


static SYSTEM_STATUS ProcessInstancess(const CARMAN_COLLECTION* pCollection, CARMAN_INSTANCE	*pInstance,uint32_t ParentCampaignId)
{
	ATM_DEBUG_DEFINE_FUNC(ProcessInstancess)
	SYSTEM_STATUS	status;

	ATM_LOG_FN_ENTRY();
	ATM_XERR_CHECK_RAISE(pCollection != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);

	status = CARMAN_MoveToNextInstanceDescriptor(CurrentCollectionSet);
	while(status == CARMAN_STATUS_OK)
	{
		status = CARMAN_ParseInstanceDescriptor(CurrentCollectionSet, pInstance);
		ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);

		status = ProcessOneInstance(pCollection, pInstance,ParentCampaignId);
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

		status = CARMAN_MoveToNextInstanceDescriptor(CurrentCollectionSet);
	}
	status = (status == CARMAN_STATUS_END_OF_LIST) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_SYNTAX_ERROR;

	ATM_EXIT_POINT
	ATM_LOG_FN_EXIT(status);
	return(status);
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ProcessOneInstance(const CARMAN_COLLECTION	*pCollection,
                                            const CARMAN_INSTANCE	*pInstance,
                                            uint32_t ParentCampaignId)
{
	ATM_DEBUG_DEFINE_FUNC(ProcessOneInstance)
	CAMPMAN_CONTENT_DESCRIPTOR		av_content;
	CAMPMAN_IDENTIFIER_DESCRIPTOR	identifier;
	bool			is_suitable = false;
	bool			is_new;
	bool 			is_full = false;
    bool            is_instance_present=false;
	SYSTEM_STATUS	status;
    uint32_t CampaignId = 0U;

	ATM_LOG_FN_ENTRY();
	ATM_XERR_CHECK_RAISE(pCollection != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(pInstance != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);

	status = EvaluateAvContent(pInstance, &av_content, &is_suitable);
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
	ATM_XJMP_GO_S(is_suitable == true);

	ATM_LOG_HIGH_REPORT_0("Instance is suitable");
	status = ParseIdentifiers(pInstance, &identifier);
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

    status = CheckSpecificInstancePresent(pInstance->m_nUPID,&is_instance_present);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);
    if (is_instance_present == false)
    {
	status = VerifySpaceForMoreAssets(AssetAcquisitionRequestSession, &is_full);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);
	ATM_XJMP_GO_S(is_full == false);
    }

    /* If descriptor parent campaign == 0U then assign the campaign id with current collection id*/
    if(ParentCampaignId == 0U)
    {
        CampaignId = pCollection->m_nCollectionID;
        ATM_LOG_LOW_REPORT_1("Normal campaign id = %u", CampaignId);
    }
    /* If descriptor parent campaign  != 0U then assign the campaign id with parent campaign id to link the child to the parent*/
    else
    {
        CampaignId = ParentCampaignId;
        ATM_LOG_LOW_REPORT_1("Child campaign id = %u", CampaignId);
    }
    /* Insert the entry to the ads table */
    status = CAMPMAN_DB_UPDATER_InsertOrUpdateAd(CampaignId, 				                /* campaign id */
                                                 identifier.m_uIdentifier.m_nNdsIdentifier,	/* ad id */
                                                 &is_new);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

    /* Insert the entry to the CAI table */
    status = CAMPMAN_DB_UPDATER_InsertOrUpdateCAIEntry(CampaignId,				                    /* campaign id */
                                                       identifier.m_uIdentifier.m_nNdsIdentifier,	/* ad id */
                                                       pInstance->m_nUPID,							/* instance id */
                                                       &is_new);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

    /* Insert the entry to the Instances table */
    status = CAMPMAN_DB_UPDATER_InsertOrUpdateInstance(pInstance->m_nUPID, 										/* instance id */
    											   av_content.m_uContent.m_AvContent.m_nEncodingProfile,	/* Encoding Profile */
    											   &is_new);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);


    ATM_LOG_HIGH_REPORT_1("Asset id %u", pInstance->m_nUPID);

    if (is_new == true)
    {
        ATM_LOG_LOW_REPORT_1("Request new asset. Instance id = %d", pInstance->m_nUPID);
        status = ATMLIB_MPL_CONTENT_AssetRequest(AssetAcquisitionRequestSession, pInstance->m_nUPID);
        ATM_XERR_CHECK_RAISE((SYSTEM_STATUS_IS_OK(status)), status, CAMPMAN_STATUS_ERROR);
        f_atmIngestionMilestones.assets_booked++;
        status = CAMPMAN_STATUS_OK;
    }

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	ATM_LOG_FN_EXIT(status);
	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS EvaluateAvContent(const CARMAN_INSTANCE* pInstance,
									   CAMPMAN_CONTENT_DESCRIPTOR* pAvContent,
									   bool* pIsSuitable)
{
	ATM_DEBUG_DEFINE_FUNC(EvaluateAvContent)
	SYSTEM_STATUS					status = ATM_STATUS_OK;
	CAMPMAN_POSITION				position = CAMPMAN_ILLEGAL_POSITION;
	CAMPMAN_CONTENT_DESCRIPTOR_TYPE content_desc_type = E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_NONE;

	while ( (status != ATM_STATUS_END_OF_LIST) && (content_desc_type != E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_AV_CONTENT) )
	{	/* Find the first AV content descriptor */
		status = CAMPMAN_PARSER_GetNextContentDescriptor(pInstance, &position);
		ATM_XERR_CHECK_RAISE((status == ATM_STATUS_OK) || (status == ATM_STATUS_END_OF_LIST),
								status, CAMPMAN_STATUS_SYNTAX_ERROR);

		if (status != ATM_STATUS_END_OF_LIST)
		{
			status = CAMPMAN_PARSER_GetContentDescriptorType(position, &content_desc_type);
			ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);
		}
	}
	ATM_XERR_CHECK_RAISE(status != ATM_STATUS_END_OF_LIST, status, CAMPMAN_STATUS_SYNTAX_ERROR); /* ATM_STATUS_MISSING_DATA */

	status = CAMPMAN_PARSER_ParseContentDescriptor(position, pAvContent);
	ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);

	*pIsSuitable = true;
	status = CAMPMAN_STATUS_OK;
	/* TBD - status = check STB capabilities (pAvContent->m_uContent.m_AvContent.m_nEncodingProfile, pIsSuitable); */

	ATM_EXIT_POINT
	ATM_LOG_FN_EXIT(status);
	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS ParseIdentifiers(const CARMAN_INSTANCE* pInstance,
									  CAMPMAN_IDENTIFIER_DESCRIPTOR* pNdsIdentifier)
{
	ATM_DEBUG_DEFINE_FUNC(ParseIdentifiers)
	SYSTEM_STATUS						status = ATM_STATUS_OK;
	CAMPMAN_CONTENT_DESCRIPTOR			identifiers_set;
	CAMPMAN_POSITION					position = CAMPMAN_ILLEGAL_POSITION;
	CAMPMAN_CONTENT_DESCRIPTOR_TYPE		content_desc_type = E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_NONE;
	CAMPMAN_IDENTIFIER_TYPE				identifier_desc_type = E_CAMPMAN_IDENTIFIER_TYPE_LAST;

	while ( (status != ATM_STATUS_END_OF_LIST) && (content_desc_type != E_CAMPMAN_CONTENT_DESCRIPTOR_TYPE_IDENTIFIER) )
	{	/* Find the first identifier descriptor */
		status = CAMPMAN_PARSER_GetNextContentDescriptor(pInstance, &position);
		ATM_XERR_CHECK_RAISE((status == ATM_STATUS_OK) || (status == ATM_STATUS_END_OF_LIST),
								status, CAMPMAN_STATUS_SYNTAX_ERROR);

		if (status != ATM_STATUS_END_OF_LIST)
		{
			status = CAMPMAN_PARSER_GetContentDescriptorType(position, &content_desc_type);
			ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);
		}
	}
	ATM_XERR_CHECK_RAISE(status != ATM_STATUS_END_OF_LIST, status, CAMPMAN_STATUS_SYNTAX_ERROR); /*ATM_STATUS_MISSING_DATA*/

	status = CAMPMAN_PARSER_ParseContentDescriptor(position, &identifiers_set);
	ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);
	position = CAMPMAN_ILLEGAL_POSITION;

	while ( (status != ATM_STATUS_END_OF_LIST) && (identifier_desc_type != E_CAMPMAN_IDENTIFIER_TYPE_NDS) )
	{	/* Find the first nds descriptor */
		status = CAMPMAN_PARSER_GetNextIdentifierDescriptor(&identifiers_set, &position);
		ATM_XERR_CHECK_RAISE((status == ATM_STATUS_OK) || (status == ATM_STATUS_END_OF_LIST),
								status, CAMPMAN_STATUS_SYNTAX_ERROR);

		if (status != ATM_STATUS_END_OF_LIST)
		{
			status = CAMPMAN_PARSER_GetIdentifierDescriptorType(position, &identifier_desc_type);
			ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);
		}
	}
	ATM_XERR_CHECK_RAISE(status != ATM_STATUS_END_OF_LIST, status, CAMPMAN_STATUS_SYNTAX_ERROR); /*ATM_STATUS_MISSING_DATA*/

	status = CAMPMAN_PARSER_ParseIdentifierDescriptor(position, pNdsIdentifier);
	ATM_XERR_CHECK_RAISE_P(status, ATM_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);
	status = CAMPMAN_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}
/*---------------------------------------------------------------------------*/
SYSTEM_STATUS ParseCopyRotationDescriptor(const CAMPMAN_POSITION position, uint32_t copyRotationIndex)
{
    ATM_DEBUG_DEFINE_FUNC(ParseCopyRotationDescriptor)
    SYSTEM_STATUS	status = ATM_STATUS_OK;
    uint8_t			descriptor_type;
    uint8_t			descriptor_length;
    errno_t         rc;

    rc = memset_s(&copyRotation[copyRotationIndex], sizeof(CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR),
                  0,sizeof(CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR));
    ATM_XERR_GO(rc == EOK);

    descriptor_type = (uint8_t)position[0];
    descriptor_length = (uint8_t)position[1];

    ATM_XERR_CHECK_RAISE(&(copyRotation[copyRotationIndex]) != NULL, status, ATM_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE_P(descriptor_type, E_CAMPMAN_DESCRIPTOR_TYPE_COPY_ROTATION, status, ATM_STATUS_ERROR);

    copyRotation[copyRotationIndex].m_nRotation_Method = (uint8_t)position[2];

    ATM_LOG_HIGH_REPORT_3("CRD: rotation method %u, descriptortype %u, descriptorlength %u", copyRotation[copyRotationIndex].m_nRotation_Method, descriptor_type, descriptor_length);

    /* Rotation Method 0x00 is for Round Robin Rotation Method*/
    if (copyRotation[copyRotationIndex].m_nRotation_Method == ROUND_ROBIN_ROTATION_METHOD)
    {
        /* Descriptor Length for Round Robin Rotation Method = 0x07*/
        ATM_XERR_CHECK_RAISE_P(descriptor_length, 7U, status, ATM_STATUS_ERROR);

        copyRotation[copyRotationIndex].m_nOrder = (uint8_t)position[3];

        /* extract enforceallcopy 1 bit and 7 bits reserved*/
        copyRotation[copyRotationIndex].m_nEnforceAllCopy = ((position[4] & 0x80U));

        /*NdsContentId: #5-8 byte*/
        copyRotation[copyRotationIndex].m_nNdsContentId = ((uint32_t)position[5]<<24) +
                                                           ((uint32_t)position[6]<<16) +
                                                           ((uint32_t)position[7]<<8)  +
                                                           (uint32_t)position[8];

        ATM_LOG_HIGH_REPORT_3("CRD: order value %u, enforce all copy value %u, m_nNdsContentId value %u", copyRotation[copyRotationIndex].m_nOrder, copyRotation[copyRotationIndex].m_nEnforceAllCopy, copyRotation[copyRotationIndex].m_nNdsContentId);
    }
    /* Rotation Method 0x01 is for Round Capped Rotation Method*/
    else if(copyRotation[copyRotationIndex].m_nRotation_Method == CAPPED_ROTATION_METHOD)
    {
        /* Descriptor Length for Capped Rotation Method = 0x09*/
        ATM_XERR_CHECK_RAISE_P(descriptor_length, 9U, status, ATM_STATUS_ERROR);

        copyRotation[copyRotationIndex].m_nOrder = (uint8_t)position[3];

        copyRotation[copyRotationIndex].m_nNumImpressions = (uint16_t)((((uint32_t)position[4] & 0xffU) << 8) +
                                                                        ((uint32_t)position[5] & 0xffU));
        /* extract enforceallcopy 1 bit and 7 bits reserved*/
        copyRotation[copyRotationIndex].m_nEnforceAllCopy = ((position[6] & 0x80U));

        /*NdsContentId: #7-10 byte*/
        copyRotation[copyRotationIndex].m_nNdsContentId = ((uint32_t)position[7]<<24) +
                                                           ((uint32_t)position[8]<<16) +
                                                           ((uint32_t)position[9]<<8)  +
                                                           (uint32_t)position[10];

        ATM_LOG_HIGH_REPORT_4("CRD: order value %u, enforce all copy value %u, m_nNdsContentId value %u m_nNumImpressions %u", copyRotation[copyRotationIndex].m_nOrder, copyRotation[copyRotationIndex].m_nEnforceAllCopy, copyRotation[copyRotationIndex].m_nNdsContentId,copyRotation[copyRotationIndex].m_nNumImpressions);
    }
    /* Rotation Method 0x02 is for Date Time Rotation Method*/
    else if (copyRotation[copyRotationIndex].m_nRotation_Method == DATE_TIME_ROTATION_METHOD)
    {
        /* Descriptor Length for Date Time Rotation Method = 0x15*/
        ATM_XERR_CHECK_RAISE_P(descriptor_length, 15U, status, ATM_STATUS_ERROR);

        /*startDateTime: #3-7 byte*/
        CARMAN_ConvertDVBTimeToSystemTime(&(position[3]), &(copyRotation[copyRotationIndex].m_nStartDateTime));

        /*endDateTime: #8-12 byte*/
        CARMAN_ConvertDVBTimeToSystemTime(&(position[8]), &(copyRotation[copyRotationIndex].m_nEndDateTime));

        /*NdsContentId: #13-16 byte*/
        copyRotation[copyRotationIndex].m_nNdsContentId = ((uint32_t)position[13]<<24) +
                                                           ((uint32_t)position[14]<<16) +
                                                           ((uint32_t)position[15]<<8)  +
                                                           (uint32_t)position[16];
        ATM_LOG_LOW_REPORT_2("CRD: start date time %u, end date time %u", copyRotation[copyRotationIndex].m_nStartDateTime,copyRotation[copyRotationIndex].m_nEndDateTime);
    }
    else
    {
        ATM_LOG_MIL_DYNAMIC_MANIFEST_CR_METHOD_EXCEPTION( ManifestProcessDynamicDebugCounter, copyRotation[copyRotationIndex].m_nRotation_Method );
        ATM_LOG_ERROR_1("Unsupported Rotation Method = %d",copyRotation[copyRotationIndex].m_nRotation_Method);
    }

    ATM_EXIT_POINT
    return(status);

}
/*---------------------------------------------------------------------------                                                                  */
static SYSTEM_STATUS UpdateAdTableWithCopyRotationProperties(uint32_t campaign_id,uint32_t copyRotationIndex)
{
    ATM_DEBUG_DEFINE_FUNC(UpdateAdTableWithCopyRotationProperties)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEM_STATUS					  status;
    SYSTEM_STATUS					  status_temp;


    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ADS_ADS, &hSelect);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,
                                           E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID,
                                           E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
                                           copyRotation[copyRotationIndex].m_nNdsContentId);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,
                                           E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID,
                                           E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
                                           campaign_id);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    ATM_LOG_HIGH_REPORT_3("Inserting based on Campaign id = %u and Nds content id = %u and rotation method = %u",campaign_id,copyRotation[copyRotationIndex].m_nNdsContentId,copyRotation[copyRotationIndex].m_nRotation_Method);


    status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, &values);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistSetChar(values, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ROTATION_METHOD,copyRotation[copyRotationIndex].m_nRotation_Method);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    /* Rotation Method 0x00 is for Round Robin Rotation Method*/
    if(copyRotation[copyRotationIndex].m_nRotation_Method == ROUND_ROBIN_ROTATION_METHOD)
    {
        status = ATMLIB_MPL_CAT_VlistSetChar(values, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER,copyRotation[copyRotationIndex].m_nOrder);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_ADS_ENFORCE_ALL_COPY, copyRotation[copyRotationIndex].m_nEnforceAllCopy);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        ATM_LOG_HIGH_REPORT_2("Rotation method round robin order value = %u and enforce all copy = %u",copyRotation[copyRotationIndex].m_nOrder,copyRotation[copyRotationIndex].m_nEnforceAllCopy);
    }
    /* Rotation Method 0x01 is for Round Capped Rotation Method*/
    else if (copyRotation[copyRotationIndex].m_nRotation_Method == CAPPED_ROTATION_METHOD)
    {
        status = ATMLIB_MPL_CAT_VlistSetChar(values, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER,copyRotation[copyRotationIndex].m_nOrder);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_ADS_ENFORCE_ALL_COPY,copyRotation[copyRotationIndex].m_nEnforceAllCopy);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_VlistSetShort(values, E_ATMLIB_MPL_CAT_PROP_ADS_MAX_IMPRESSIONS,copyRotation[copyRotationIndex].m_nNumImpressions);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        ATM_LOG_HIGH_REPORT_3("Rotation method Capped order value = %u and enforce all copy = %u, max impressions = %u",copyRotation[copyRotationIndex].m_nOrder,copyRotation[copyRotationIndex].m_nEnforceAllCopy,copyRotation[copyRotationIndex].m_nNumImpressions);
    }
    /* Rotation Method 0x02 is for Date Time Rotation Method*/
    else if (copyRotation[copyRotationIndex].m_nRotation_Method == DATE_TIME_ROTATION_METHOD)
    {
        status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE,copyRotation[copyRotationIndex].m_nStartDateTime);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_ADS_END_DATE,copyRotation[copyRotationIndex].m_nEndDateTime);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        ATM_LOG_HIGH_REPORT_2("Rotation method Date Time SDT = %u and EDT = %u",copyRotation[copyRotationIndex].m_nStartDateTime,copyRotation[copyRotationIndex].m_nEndDateTime);
    }
    else
    {
        ATM_LOG_ERROR_1("Unsupported Rotation Method = %d",copyRotation[copyRotationIndex].m_nRotation_Method);
    }
    status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
                                   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS,
                                   hSelect,
                                   values);
    ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));

    ATM_EXIT_POINT

    if (values != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_VlistFree(values);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }

    if (hSelect != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
    return (status);
}
/*---------------------------------------------------------------------------                                                                  */
static SYSTEM_STATUS StoreParentCampaignInformation(const CARMAN_COLLECTION* pCollection,
                                                          CAMPMAN_CAMPAIGN_PLAYOUT_CONSTRAINT_DESCRIPTOR  playoutConstraints,
                                                          CAMPMAN_CAMPAIGN_EXTENSION_DESCRIPTOR extensionClass,
                                                          uint16_t operatorSignaling,
                                                          uint16_t promoId)
{
    ATM_DEBUG_DEFINE_FUNC(StoreParentCampaignInformation)
    SYSTEM_STATUS   status = CAMPMAN_STATUS_OK;

    parent_campaign_descriptors.parent_campaign_limitation.max_impressions_in_time_period = playoutConstraints.m_nMaxImpressionsInTimePeriod;
    parent_campaign_descriptors.parent_campaign_limitation.max_impressions = playoutConstraints.m_nMaxImpressions;
    parent_campaign_descriptors.parent_campaign_limitation.min_spacing = playoutConstraints.m_nSeparation;
    parent_campaign_descriptors.parent_campaign_limitation.time_period_in_days = playoutConstraints.m_nTimePeriodInDays;
    parent_campaign_descriptors.operatorSignaling = operatorSignaling;
    parent_campaign_descriptors.promoId = promoId;
    parent_campaign_descriptors.campaign_type = extensionClass.m_eCampaignType;

    ATM_LOG_LOW_REPORT_4("time period = %u,max impressions = %u,min spacing = %u, time period in days = %u",parent_campaign_descriptors.parent_campaign_limitation.max_impressions_in_time_period,parent_campaign_descriptors.parent_campaign_limitation.max_impressions,parent_campaign_descriptors.parent_campaign_limitation.min_spacing,parent_campaign_descriptors.parent_campaign_limitation.time_period_in_days);
    ATM_LOG_LOW_REPORT_2("operator signalling = %u,promo id = %u",parent_campaign_descriptors.operatorSignaling,parent_campaign_descriptors.promoId);
    ATM_LOG_LOW_REPORT_1("campaign type = %u",parent_campaign_descriptors.campaign_type);

    return(status);

}
/*---------------------------------------------------------------------------                                                                  */
static bool FindMatchingParentCampaign(uint32_t descriptorParentcampaignid)
{
    ATM_DEBUG_DEFINE_FUNC(FindMatchingParentCampaign)
    bool    if_found = false;

    if(parentCampaignId == descriptorParentcampaignid)
    {
        if_found = true;
        ATM_LOG_LOW_REPORT_2("Matching parent campaign is found :parent campaign id = %u, parent campaign id in descritor = %u",parentCampaignId,descriptorParentcampaignid);
    }

    return(if_found);
}
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CancelNotReferredAssets(void)
{
	ATM_DEBUG_DEFINE_FUNC(CancelNotReferredAssets)
	SYSTEM_STATUS						status;
	SYSTEM_STATUS						status_temp;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	uint32_t							instance_id;
	uint32_t							available_status;
    uint32_t                            asset_index = 0;
    bool                                end_of_list = false;

    ATM_LOG_LOW_REPORT_0("Enter");

	/* Create view */
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);										ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_INSTANCES);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &view);												ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Create Select Spec*/
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &select_handle);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/*cancel asset, only if ref_count & in_use_count are  == 0*/
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 0U);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 0U);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Run select */
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
	ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Cancel instances */
	while ( (status != ATMLIB_MPL_CAT_STATUS_END_OF_LIST) && (asset_index <NUMBER_OF_ASSETS_TO_BE_DELETED))
	{
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, &instance_id);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_INST_AVAILABLE_STATUS, &available_status);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

		if(available_status == (uint32_t)E_CONTENT_ASSET_STATUS_AVAILABLE)
		{
			status = ATMLIB_MPL_CONTENT_DeleteAsset(instance_id);
			ATM_XERR_GO((SYSTEM_STATUS_IS_OK(status)));
            if (status == ATMLIB_MPL_CONTENT_STATUS_OK)
            {
                ATM_LOG_LOW_REPORT_0("Asset deleted from PCAT");
                asset_index++;
                f_atmIngestionMilestones.assets_deleted++;
                status = DeleteAdInstance(instance_id);
                ATM_XERR_GO((SYSTEM_STATUS_IS_OK(status)));
            }
		}
		else
		{
			ATM_LOG_LOW_REPORT_1("Cancel asset request. Instance id = %d", instance_id);
			status = ATMLIB_MPL_CONTENT_CancelAssetRequest(AssetAcquisitionCancelSession, instance_id);
			ATM_XERR_GO((SYSTEM_STATUS_IS_OK(status)));
		}

		status = ATMLIB_MPL_CAT_SResultsNextRow(select_results);
		ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
        ATM_LOG_LOW_REPORT_3("Instance id = %u, asset_index=%u, status:0x%x", instance_id,asset_index,status);
	}

    if (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST)
    {
        ATM_LOG_LOW_REPORT_0("status is end_of_list");
        end_of_list = true;
    }
	ATM_EXIT_POINT
	/* Free resources */
	if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : ATM_STATUS_ERROR;
	}
	if (view != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_FreeView(view);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : ATM_STATUS_ERROR;
	}
	if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : ATM_STATUS_ERROR;
	}
	if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_SResultsFree(select_results);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : ATM_STATUS_ERROR;
	}

    if ((SYSTEM_STATUS_IS_OK(status)) && (end_of_list==false) && (asset_index != 0))
    {
        ATM_LOG_LOW_REPORT_0("Not completed");
    	status = CAMPMAN_STATUS_DELETION_NOT_COMPLETED;
    }
    else
    {
        ATM_LOG_LOW_REPORT_0("Completed");
    	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
    }
	return (status);
}

/*---------------------------------------------------------------------------*/
static bool CheckUnlimitedLimtations(const CAMPMAN_CAMPAIGN_PLAYOUT_CONSTRAINT_DESCRIPTOR *pPlayoutConstraints)
{
	bool isUnlimited = true;
	if ( (pPlayoutConstraints->m_nMaxImpressions != UNLIMITED_MAX_IMPRESSIONS) ||
		 (pPlayoutConstraints->m_nMaxImpressionsInTimePeriod != UNLIMITED_DAILY_IMPRESSIONS) ||
		 (pPlayoutConstraints->m_nSeparation != UNLIMITED_MIN_SPACING) )

	{
		isUnlimited = false;
	}
	return isUnlimited;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS VerifySpaceForMoreAssets(ATMLIB_MPL_CONTENT_SESSION_HANDLE session_handle, bool *pIsFull)
{
	ATM_DEBUG_DEFINE_FUNC(VerifySpaceForMoreAssets)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;

	uint32_t	maxAssetsAllowed = 0;
	int			num_of_instances_in_db = 0;

	ATM_XERR_CHECK_RAISE(pIsFull != NULL, status, ATM_STATUS_INVALID_PARAMS);

	status = ATMLIB_MPL_CONTENT_IsSessionFull(AssetAcquisitionRequestSession, &maxAssetsAllowed, pIsFull);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);
	ATM_XJMP_GO(*pIsFull == false);

	status = ATMLIB_MPL_CAT_CheckDbInstanceEntries(&num_of_instances_in_db);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

	if (num_of_instances_in_db >= maxAssetsAllowed)
	{
		*pIsFull = true;
		ATM_LOG_LOW_REPORT_0("DB is full. Can not insert new instances");
	}
	status = CAMPMAN_STATUS_OK;

	ATM_EXIT_POINT

	return status;
}


/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CheckSpaceForNewAssets(uint32_t *newAssetCnt)
{
    ATM_DEBUG_DEFINE_FUNC(CheckSpaceForNewAssets)
    SYSTEM_STATUS                     status;
    CARMAN_INSTANCE                   instance;
    uint32_t                          notInDbCnt     = 0U;
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle  = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE   view_spec      = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_HANDLE        view           = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_SELECT_RESULTS     select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
    uint32_t                          refCount       = 0U;

    *newAssetCnt = 0U;

    status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);

    status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_INSTANCES);
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);

    status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);

    status = ATMLIB_MPL_CAT_NewView(view_spec, &view);
    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);


    status = CARMAN_MoveToNextInstanceDescriptor(CurrentCollectionSet);

    while(status == CARMAN_STATUS_OK)
    {
        status = CARMAN_ParseInstanceDescriptor(CurrentCollectionSet, &instance);
        ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);

        status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &select_handle);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);


        status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, instance.m_nUPID);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);

        status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);

        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, &refCount);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);


        if (0U == refCount)
        {
            notInDbCnt++;
            *newAssetCnt = notInDbCnt;
            ATM_LOG_LOW_REPORT_2("QMT: Found new asset %u, total %u.", instance.m_nUPID, *newAssetCnt);
        }

        if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
            select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }

        if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_SResultsFree(select_results);
            select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }

        status = CARMAN_MoveToNextInstanceDescriptor(CurrentCollectionSet);
    }

    if (status != CARMAN_STATUS_END_OF_LIST)
    {
        ATM_LOG_ERROR_1("Expected end of list, but got status 0x%x.", status);
    }

    ATM_EXIT_POINT

    if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
    }

    if (view != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_FreeView(view);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
    }

    if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
        select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
    }

    if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_SResultsFree(select_results);
        select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
    }

    return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CheckInstancePresent(bool *isOneInstancePresent)
    {
        ATM_DEBUG_DEFINE_FUNC(CheckInstancePresent)
        SYSTEM_STATUS                     status;
        CARMAN_INSTANCE                   instance;
        ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle  = ATMLIB_MPL_CAT_HANDLE_INVALID;
        ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE   view_spec      = ATMLIB_MPL_CAT_HANDLE_INVALID;
        ATMLIB_MPL_CAT_VIEW_HANDLE        view           = ATMLIB_MPL_CAT_HANDLE_INVALID;
        ATMLIB_MPL_CAT_SELECT_RESULTS     select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
        uint32_t                          refCount       = 0U;

        *isOneInstancePresent = false;

        status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);

        status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_INSTANCES);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);

        status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);

        status = ATMLIB_MPL_CAT_NewView(view_spec, &view);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);


        status = CARMAN_MoveToNextInstanceDescriptor(CurrentCollectionSet);

        while (status == CARMAN_STATUS_OK)
        {
            status = CARMAN_ParseInstanceDescriptor(CurrentCollectionSet, &instance);
            ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_SYNTAX_ERROR);

            status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &select_handle);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);


            status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, instance.m_nUPID);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);

            status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);

            status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, &refCount);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);


            if (0U != refCount)
            {
                *isOneInstancePresent = true;
                ATM_LOG_LOW_REPORT_1("QMT: Asset:%u, already present in the CDB", instance.m_nUPID);
            }

            if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
            {
                status = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
                select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
                ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
            }

            if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
            {
                status = ATMLIB_MPL_CAT_SResultsFree(select_results);
                select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
                ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
            }

            status = CARMAN_MoveToNextInstanceDescriptor(CurrentCollectionSet);
        }

        if (status != CARMAN_STATUS_END_OF_LIST)
        {
            ATM_LOG_ERROR_1("Expected end of list, but got status 0x%x.", status);
        }

        ATM_EXIT_POINT

        if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }

        if (view != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_FreeView(view);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }

        if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
            select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }

        if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_SResultsFree(select_results);
            select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }

        return(status);
    }

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CheckSpecificInstancePresent(uint32_t upidInstance,bool *isInstancePresent)
{
        ATM_DEBUG_DEFINE_FUNC(CheckSpecificInstancePresent)
        SYSTEM_STATUS                     status;
        ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle  = ATMLIB_MPL_CAT_HANDLE_INVALID;
        ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE   view_spec      = ATMLIB_MPL_CAT_HANDLE_INVALID;
        ATMLIB_MPL_CAT_VIEW_HANDLE        view           = ATMLIB_MPL_CAT_HANDLE_INVALID;
        ATMLIB_MPL_CAT_SELECT_RESULTS     select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
        uint32_t                          refCount       = 0U;

        ATM_LOG_LOW_REPORT_1("Check whether asset:%u is present in the CDB", upidInstance);

        *isInstancePresent = false;
        status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_INSTANCES);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        status = ATMLIB_MPL_CAT_NewView(view_spec, &view);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &select_handle);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, upidInstance);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, &refCount);
        ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        if (0U != refCount)
        {
            *isInstancePresent = true;
            ATM_LOG_LOW_REPORT_1("QMT: Asset:%u, already present in the CDB", upidInstance);
        }
        if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
            select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }
        if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_SResultsFree(select_results);
            select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }
        ATM_EXIT_POINT
        if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }
        if (view != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_FreeView(view);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }
        if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
            select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }
        if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status = ATMLIB_MPL_CAT_SResultsFree(select_results);
            select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_SYNTAX_ERROR);
        }
        return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS DeleteAdInstance(uint32_t ad_instance_id)
{
	ATM_DEBUG_DEFINE_FUNC(DeleteAdInstance)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;


    ATM_LOG_LOW_REPORT_1("Delete asset, instance_id:%u", ad_instance_id);

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &select_handle);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, ad_instance_id);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
								   ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE,
								   select_handle);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));

	ATM_EXIT_POINT
	if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
}
/*---------------------------------------------------------------------------*/
/** @brief function is used to return the second pass flag status
    @return qmtSecondPassFlag
*/
bool GetQMTSecondPassFlagStatus()
{
    ATM_DEBUG_DEFINE_FUNC(GetQMTSecondPassFlagStatus)

    return qmtSecondPassFlag;
}


/*EOF*/


