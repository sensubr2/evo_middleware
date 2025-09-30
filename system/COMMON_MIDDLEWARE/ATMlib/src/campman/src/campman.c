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
#include "system_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "atm_debug.h" 
#include <string.h>
#include "systemalarm.h"

#include <sys/types.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>


/* project include files */
#include "atmlib_os_wl.h"
#include "atmlib_common.h"
#include "atmlib_mpl_disk_man.h"
#include "atmlib_mpl_content.h"
#include "atmlib_mpl_report.h"
#include "campman_common.h"
#include "campman.h"
#include "campman_manager.h"
#include "campman_db_updater.h"
#include "campman_search.h"
#include "atmlib_mpl_cat.h"
#include "dpe_api.h"
#include "campman_daily_cap_monitor.h"
#if 0
/* ANBU TRACE: fatal error: pdm_fs.h: No such file or directory */
#include "pdm_fs.h"
#endif

#include "dpg_api.h"
#include "fusionsafec.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define DEFAULT_MIN_IMPRESSION_TIME 1 /* ad is considered as viewed if was played for at least 1 sec. */
#define MILLI_IN_SECONDS					1000U
#define DEFAULT_NORMAL_SPEED	1000 /* normal playback speed in milli */
#define DEFAULT_LIVE_CAMPAIGN_PROCESSING_ENABLED	true /* Live-Campaign processing is enabled by defaulet */
#define DEFAULT_CAMPAIGN_RECOVERY_FEATURE_ENABLED   false /* enable campaign recovery feature */
#define DEFAULT_CAMPAIGN_RECOVERABLE_PERIOD         30 /* Number of days a campaign can be recover from the Campaign Recovery Data table. */
#define DEFAULT_MAX_RECOVERY_CAMPAIGNS              256 /* Number max of entries in the Campaign Recovery Data table. */
#define DEFAULT_COPYROTATION_CHILDCAMP_FEATURE_ENABLED   false /* enable copy rotation and child campaign feature */


/*Note: first digit of type indicates message class*/
#define E_CAMPMAN_MSG_TYPE_INVALID							0U

/* E_CAMPMAN_MSG_CLASS_RUN_LEVEL (1)*/	
#define	E_CAMPMAN_MSG_TYPE_RUN_LEVEL_INIT					11U
#define	E_CAMPMAN_MSG_TYPE_RUN_LEVEL_PREPARE				12U
#define E_CAMPMAN_MSG_TYPE_RUN_LEVEL_ACTIVE					13U
#define	E_CAMPMAN_MSG_TYPE_RUN_LEVEL_PVR					14U
#define	E_CAMPMAN_MSG_TYPE_RUN_LEVEL_SHUTDOWN				15U
#define	E_CAMPMAN_MSG_TYPE_RUN_LEVEL_LOWPOWER				16U

/* E_CAMPMAN_MSG_CLASS_SYNC_BOOT (2)*/
#define	E_CAMPMAN_MSG_TYPE_SYNC_BOOT_MPL_CONTENT_READY		21U
#define	E_CAMPMAN_MSG_TYPE_SYNC_BOOT_MPL_CONTENT_ENABLED	22U
#define	E_CAMPMAN_MSG_TYPE_SYNC_BOOT_PROFILE_AVAILABLE		23U
#define E_CAMPMAN_MSG_TYPE_SYNC_BOOT_DYNAMIC_ENABLED		24U
#define	E_CAMPMAN_MSG_TYPE_SYNC_BOOT_DYNAMIC_DISABLED		25U

/*E_CAMPMAN_MSG_CLASS_IN_USE_UPDATE (5)*/
#define E_CAMPMAN_MSG_TYPE_IN_USE_UPDATE_INCREASE	51U
#define E_CAMPMAN_MSG_TYPE_IN_USE_UPDATE_DECREASE	52U 

/*E_CAMPMAN_MSG_CLASS_ASSET_ACQUISITION_NOTIFY (6)*/
#define E_CAMPMAN_MSG_TYPE_ASSET_ACQUISITION_NOTIFIY_AVAILABLE 61U
#define E_CAMPMAN_MSG_TYPE_ASSET_ACQUISITION_NOTIFIY_TO_BE_DEL 62U 
#define E_CAMPMAN_MSG_TYPE_ASSET_ACQUISITION_NOTIFIY_TO_BE_DEL_AND_REBOOK 63U

/*E_CAMPMAN_MSG_CLASS_PLAYBACK_REPORT (8)*/
#define E_CAMPMAN_MSG_TYPE_PLAYBACK_REPORT	81U

/*E_CAMPMAN_MSG_CLASS_IMPRESSION_UPDATE (11)*/
#define E_CAMPMAN_MSG_TYPE_PLAYBACK_REPORT_IMPRESSION_UPDATE	111U

#define CAMPMAN_ADS_REPORT_BUFF_SIZE			10 
#define CYCLIC_INCREMENT(num)	( ((num) + 1) % CAMPMAN_ADS_REPORT_BUFF_SIZE )
#define CYCLIC_SIZE(first,last)	( ((CAMPMAN_ADS_REPORT_BUFF_SIZE+(last))-(first)) % CAMPMAN_ADS_REPORT_BUFF_SIZE )

/* Promos */
#define DEFAULT_MAX_PROMO_IDS                       1024 /* Number max of promos handled by ATM */
#define PROMO_ID_OFFSET                             0    /* Offset of the promo ID AFTER seek in the file */
#define PROMO_LENGTH_OFFSET                         2    /* Offset of the promo length AFTER seek in the file */
#define MAXIMUM_CAMPAIGN_INTERNAL_CACHE_LIMIT 	    50U  /* Maximum number of elements in internal campaign list */
#define MAXIMUM_AVAIL_CACHE_LIMIT                   200U /*Size of the avail array for copy rotation playback*/

#define DEFAULT_MULTIPLE_CMP_MODULE_PROCESSING_ENABLED	false /* Multiple Module Campaign processing is disabled by default */

typedef void (*CAMPMAN_DPE_NOTIFER)(void);

typedef struct _CAMPMAN_ASSET_REPORT_INFO
{
	ATM_COMMON_ASSET_TYPE				asset_type;
	ATM_COMMON_AD_INFO					ad_info;
	ATM_COMMON_VIEWING_EVENT_TYPE	viewing_event_type;
	ATM_COMMON_REPORT_SESSION_TYPE		report_session_type;
	ATM_COMMON_AD_PLAYBACK_INFO		playback_info;
}CAMPMAN_ASSET_REPORT_INFO;

typedef struct _CAMPMAN_AD_VIEWED_INFO
{
	bool is_set;
	ATM_COMMON_AD_INFO				ad_info;
	SYSTEMTIME_TIMEDATE				start_viewing_time;
}CAMPMAN_AD_VIEWED_INFO;

/*Ptromo*/
typedef struct _CARMAN_PROMO
{
    uint16_t promo_id;      /*promo id*/
    uint32_t offset;        /*Offset of the promo data (including its header) in the module*/
    uint16_t length;        /*length of the promo payload*/
}CARMAN_PROMO;

typedef struct _USER_INFO
{
    uint32_t    campaign_id;  
    ATM_COMMON_REPORT_SESSION_TYPE    report_session_type;

}USER_INFO;

/*Ptromo index table*/
static CARMAN_PROMO             *Promo_Index_Table=NULL;
static uint32_t                 MaxPromoIds = DEFAULT_MAX_PROMO_IDS;

/*Internal array of campaign list structure*/
COPY_ROTATION_INTERNAL_CAMP_LIST pCamp_array[MAXIMUM_CAMPAIGN_INTERNAL_CACHE_LIMIT];

/*Internal campaign array length*/
uint32_t pcamp_array_length = 0U;

extern MEMMAN_API_Allocator *pAdInstancesAllocator;
extern MEMMAN_API_Allocator *pAdCopyRotationAllocator;
extern bool    FirstModuleProcessComplete;
extern uint8_t NumberOfCampaignModules;/*Number of CMP modules present in application*/
bool replay_rotation_instance = false;
static uint32_t  MaxNumOfCmpModulesSupported = DEFAULT_MAX_CMP_MODULES_SUPPORTED;
static MEMMAN_API_Allocator *pUserInfoAllocator=NULL;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Resources */
static bool IsCampmanStarted;		/* true if handle pvr run level state */
static bool IsDpeRegisterd;
static bool IsMplContentRegisterd;
static bool IsDbFileOpen;

static bool	IsDbInitialized;	/* use to indecate that the DB was opend at least ones */
static bool	IsMplContentReady;	/* use to indecate that the mpl content can be called */
static bool	IsDynamicEnabled;	/* Indicates that enable/disable requested */
static bool	IsDirty;			/* Indicates whether a 'dirty' boot occured */
static bool IsDirtyCheck;
bool AllowDiskRequest = true;

static bool IsDailyCapMonitoringInitialized;

static ATM_RUN_LEVEL_REQUEST_STATE  CurrentRunLevelState           = E_ATM_RUN_LEVEL_REQUEST_STATE_NONE;
static ATM_RUN_LEVEL_REQUEST_STATE  CampmanRunLevelStateLast = E_ATM_RUN_LEVEL_REQUEST_STATE_NONE;
static uint8_t						CampmanRunLevelHandle;
static CARMAN_CLIENT_HANDLE			CampaignCarmanClient = CARMAN_HANDLE_INVALID;
static CARMAN_CLIENT_HANDLE			PromoCarmanClient = CARMAN_HANDLE_INVALID;
static CARMAN_CLIENT_HANDLE         MultiplecampaignCarmanClient[DEFAULT_MAX_CMP_MODULES_SUPPORTED] = {CARMAN_HANDLE_INVALID};

static CAMPMAN_DPE_NOTIFER			DpeNotifer = NULL;	/* Function pointer */

CAMPMAN_ASSET_REPORT_INFO ReportedAdsBuff[CAMPMAN_ADS_REPORT_BUFF_SIZE];
int		 FirstReportedAd=0;
int		 LastReportedAd=0;

static CAMPMAN_AD_VIEWED_INFO last_viewed_ad;
static int32_t MinImpressionTime;
static int32_t NormalSpeed;
static bool LiveCampaignProcessingEnabled = DEFAULT_LIVE_CAMPAIGN_PROCESSING_ENABLED;
static bool CampaignRecoveryEnabled = DEFAULT_CAMPAIGN_RECOVERY_FEATURE_ENABLED;
static bool copyrotationchildcampaignfeatureenabled = DEFAULT_COPYROTATION_CHILDCAMP_FEATURE_ENABLED;


static uint32_t CampaignRecoverablePeriod = DEFAULT_CAMPAIGN_RECOVERABLE_PERIOD;
static uint32_t MaxRecoveryCampaigns = DEFAULT_MAX_RECOVERY_CAMPAIGNS;


static SYSTEMALARM_ALARM_HANDLE impression_update_alarm_handle;
static char	SaPromoFileName[ATMLIB_PROMO_FULL_FILE_NAME_LENGTH];
static char	SaPromoTempFileName[ATMLIB_PROMO_FULL_FILE_NAME_LENGTH];
static bool IsPromoPartitionOnDisk = false;

bool MultipleCmpModuleProcessingEnabled = DEFAULT_MULTIPLE_CMP_MODULE_PROCESSING_ENABLED;
static uint32_t spot_count = 0U;
static uint32_t avail_array[MAXIMUM_AVAIL_CACHE_LIMIT] = {0U};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS RunLevelRequestInitialise(void);
static SYSTEM_STATUS RunLevelRequestPrepare(void);
static SYSTEM_STATUS RunLevelRequestActive(void);
static SYSTEM_STATUS RunLevelRequestPVR(void);
static SYSTEM_STATUS RunLevelRequestLowPower(void);
/*static SYSTEM_STATUS RunLevelRequestStandby(void);*/
static SYSTEM_STATUS RunLevelRequestShutdown(void);

static void *CAMPMAN_Main(void* data);
static void HandleRunlevelMessage(const ATMLIB_MSG *msg);
static void HandleSyncBootMessage(const ATMLIB_MSG *msg);
static void HandleInUseUpdateMessage(const ATMLIB_MSG *msg);
static void HandleAssetAcquisitionNotificationMessage(const ATMLIB_MSG *msg);
static void HandlePlaybackReport(const ATMLIB_MSG *msg);

static SYSTEM_STATUS HandleRunlevelInit(void);
static SYSTEM_STATUS HandleRunlevelPrepare(void);
static SYSTEM_STATUS HandleRunlevelActive(void);
static SYSTEM_STATUS HandleRunlevelPVR(void);
static SYSTEM_STATUS HandleRunlevelLowPower(void);
static SYSTEM_STATUS HandleRunlevelShutdown(void);

static SYSTEM_STATUS HandleSyncBootMplContentReady(void);
static SYSTEM_STATUS HandleSyncBootMplContentEnabled(void);
static SYSTEM_STATUS HandleSyncBootProfileAvailable(void);
static SYSTEM_STATUS HandleSyncBootDynamicEnabled(void);
static SYSTEM_STATUS HandleSyncBootDynamicDisabled(void);

static SYSTEM_STATUS OpenDbFile(void);
static SYSTEM_STATUS SyncDbWithContent(void);

static SYSTEM_STATUS UpdateOrInsertInstance(const ATMLIB_CONTENT_ASSET_INFO * asset_info);
static SYSTEM_STATUS UpdateInstanceAndAvailability(const ATMLIB_CONTENT_ASSET_INFO * asset_info, bool * is_updated);
static SYSTEM_STATUS InsertInstanceAndAvailablity(const ATMLIB_CONTENT_ASSET_INFO * asset_info);

static SYSTEM_STATUS UpdateInstanceAvailable(uint32_t ad_instance_id);
static SYSTEM_STATUS DeleteInstanceContent(uint32_t ad_instance_id);

static SYSTEM_STATUS UpdateInUseCounter(uint32_t ad_instance_id, bool increment_in_use);
static SYSTEM_STATUS UpdateAdImpressions(uint32_t camp_id);
static SYSTEM_STATUS HandleNotifyAdInstanceInUse(uint32_t ad_instance_id);
static SYSTEM_STATUS HandleNotifyAdInstanceNotInUse(uint32_t ad_instance_id);
static SYSTEM_STATUS DeleteNotInUseInstance(uint32_t ad_instance_id, bool * is_deleted);
static SYSTEM_STATUS LogCampaignsOverCap(uint32_t campaign_id);

static void DpeNotifyFirstTime(void);
static void DpeNotifyHandleEvent(void);

static SYSTEM_STATUS ReportAssetViewingEvent(const CAMPMAN_ASSET_REPORT_INFO *ad_report_info);
static SYSTEM_STATUS CalcImpressionOnAdPlaybackStart(const CAMPMAN_ASSET_REPORT_INFO *ad_report_info);
static SYSTEM_STATUS HandleAdPlaybackStop(const CAMPMAN_ASSET_REPORT_INFO *ad_report_info);
static SYSTEM_STATUS CalcImpressionOnAdPlaybackMinTimePass(uint32_t camp_id);
static void ImpressionUpdateAlarmCallback(SYSTEMALARM_ALARM_HANDLE handle,SYSTEMALARM_API_TAG user_data_handle);

static void HandleDiskStateChangeMessage(const ATMLIB_MSG *msg);
static void ReadConfigFileValues(void);
static void ReadPartitionNameFromConfigFile(char *partition_name);
static void PromoInit(void);
static void ResetPromoIndexTable(uint32_t i);
static SYSTEM_STATUS GetPromoId(uint32_t campaign_id,uint16_t *promo_id);
static SYSTEM_STATUS GetPromoOffsetAndLengthValues(uint16_t promo_id,uint16_t *offset,uint32_t *length);
static SYSTEM_STATUS GetPromoDataFromFile(uint32_t length, uint16_t offset,uint8_t *promo_data);
static SYSTEM_STATUS GetPromoIdAndLengthFromPromoCache(uint16_t offset,uint16_t *promo_id_from_promo_cache,uint32_t *length_from_promo_cache);

/* Lowpower */
static SYSTEM_STATUS UpdateDBFileFromDiskToRam(void);
static SYSTEM_STATUS UpdateDBFileFromRamToDisk(void);
/* Notify Run Level Change*/
static void NotifyRunLevelRequestChange(ATM_RUN_LEVEL_REQUEST_STATE run_level_request);

/* Callbacks */
static void CAMPMAN_Listener(CARMAN_DESCRIPTOR_HANDLE hCollectionsSet);
static void CAMPMAN_PromoListener(CARMAN_DESCRIPTOR_HANDLE hCollectionsSet);
static void DpeNotifyFunc(DPE_NOTIFY_EVENT_TYPE event_type);
static void MplContentReadyNotifyFunc(void);
static void AssetAcquisitionEnabledNotifyFunc(void);
static void AssetAcquisitionNotifyListener(uint32_t instance_id,
								           ATMLIB_CONTENT_ASSET_ACQUISITION_STATE asset_notify_stat);
static SYSTEM_STATUS UpdateImpressionAndAdInstanceIdOnPlaybackStart(uint32_t camp_id);
static SYSTEM_STATUS UpdateAssetImpressions(uint32_t camp_id,uint32_t ad_id,bool asset_impression_flag);
static SYSTEM_STATUS UpdateLastPlayedAdIdAndAdOrder(uint32_t camp_id,uint32_t ad_instance_id,int32_t last_played_ad_order);
static bool FindCampaignPresent(uint32_t    campaign_id,uint8_t    *camp_index);
static bool FindAdPresent(uint32_t nds_content_id,uint8_t camp_index,uint8_t *ad_index);
static SYSTEM_STATUS FreeCopyRotationMemory_Cache(void);
static void CAMPMAN_MutlipleModuleListener(CARMAN_DESCRIPTOR_HANDLE hCollectionsSet);
static SYSTEM_STATUS GetSelectedAdRotationOrder(uint32_t camp_id,uint32_t ad_id,int32_t *last_played_ad_order,bool *asset_impression_flag);
static SYSTEM_STATUS DeleteAndRebookInstance(uint32_t ad_instance_id);
static bool FindAdInstanceIdPresent(uint32_t ad_instance_id);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE new_state, uint8_t handle)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_RunLevelRequest)
	SYSTEM_STATUS	status = CAMPMAN_STATUS_OK;

	ATM_LOG_LOW_REPORT_1("Start, new_state = 0x%x", new_state);
	CampmanRunLevelHandle = handle;

	switch (new_state)
	{
		case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:
			CurrentRunLevelState = new_state;
			status = RunLevelRequestInitialise();
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:
			CurrentRunLevelState = new_state;
			status = RunLevelRequestPrepare();
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE:
			CurrentRunLevelState = new_state;
			status = RunLevelRequestActive();
			break;
			
		case E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY:
			CurrentRunLevelState = new_state;
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
			CurrentRunLevelState = new_state;
			status = RunLevelRequestPVR();
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER:
			CurrentRunLevelState = new_state;
			status = RunLevelRequestLowPower();
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
			CurrentRunLevelState = new_state;
			status = RunLevelRequestShutdown();
			break;

		default :
			break;
	}

	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_ChangeEnableState(bool is_enabled)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_ChangeEnableState)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;	
	
	ATM_LOG_LOW_REPORT_1("Start, is_enabled = %d", is_enabled);
	msg.msg_class = E_CAMPMAN_MSG_CLASS_SYNC_BOOT; 
	msg.type = (is_enabled == true) ? E_CAMPMAN_MSG_TYPE_SYNC_BOOT_DYNAMIC_ENABLED : 
									  E_CAMPMAN_MSG_TYPE_SYNC_BOOT_DYNAMIC_DISABLED; 
	status = CAMPMAN_SendMessage(&msg);
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_ViewingReport(ATM_COMMON_ASSET_TYPE				asset_type,
									 const ATM_COMMON_AD_INFO			*ad_info,
									 ATM_COMMON_VIEWING_EVENT_TYPE		viewing_event_type,
									 ATM_COMMON_REPORT_SESSION_TYPE		report_session_type,
									 const ATM_COMMON_AD_PLAYBACK_INFO	*playback_info)
{	
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_ViewingReport)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	ATMLIB_MSG	  msg;	
	int				size;
    errno_t rc;

	ATM_XERR_CHECK_RAISE(playback_info!=NULL,status,CAMPMAN_STATUS_INVALID_PARAMS);

	if (asset_type == ATM_COMMON_ASSET_TYPE_SA)
	{
		/* Only SA reports contain ad_info */
		ATM_XERR_CHECK_RAISE(ad_info!=NULL,status,CAMPMAN_STATUS_INVALID_PARAMS);
		ATM_LOG_LOW_REPORT_4("SA viewing_event_type=%d report_session_type=%d avail_id=%u ad_id=%u",
			viewing_event_type,
			report_session_type,
			ad_info->avail_id,
			ad_info->ad_id);
	}
	else
	{
		ATM_LOG_LOW_REPORT_2("MAIN viewing_event_type=%d report_session_type=%d",
			viewing_event_type,
			report_session_type);
	}


	size = CYCLIC_SIZE(FirstReportedAd, LastReportedAd);
	ATM_LOG_HIGH_REPORT_3("FirstReportedAd:%d, LastReportedAd:%d, Size:%d ", FirstReportedAd, LastReportedAd, size);
	if (size >= (CAMPMAN_ADS_REPORT_BUFF_SIZE-1) )
	{
		ATM_LOG_WARNING_0("Ads report buff is full - drop Ad report container");
		status = CAMPMAN_STATUS_ERROR;
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
	}

	ReportedAdsBuff[LastReportedAd].viewing_event_type = viewing_event_type;
	ReportedAdsBuff[LastReportedAd].report_session_type = report_session_type;
	ReportedAdsBuff[LastReportedAd].asset_type = asset_type;
    if (asset_type == ATM_COMMON_ASSET_TYPE_SA)
    {
        rc = memcpy_s((void *)&(ReportedAdsBuff[LastReportedAd].ad_info),sizeof(ATM_COMMON_AD_INFO),(void *)ad_info,sizeof(ATM_COMMON_AD_INFO));
        ATM_XERR_GO(rc == EOK);
    }

    rc = memcpy_s((void *)&(ReportedAdsBuff[LastReportedAd].playback_info),sizeof(ATM_COMMON_AD_PLAYBACK_INFO),(void *)playback_info,sizeof(ATM_COMMON_AD_PLAYBACK_INFO));
    ATM_XERR_GO(rc == EOK);

	LastReportedAd = CYCLIC_INCREMENT(LastReportedAd);

	msg.msg_class = E_CAMPMAN_MSG_CLASS_PLAYBACK_REPORT; 
	msg.type = E_CAMPMAN_MSG_TYPE_PLAYBACK_REPORT; 
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	ATM_EXIT_POINT

	return ((SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR);
	
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_GetCampaignInfo(uint32_t						campaign_id, 
                                               CAMPMAN_CAMPAIGN_TYPE			*campaign_type,
                                               CAMPMAN_CAMPAIGN_LIMITATIONS	*campaign_limitations,
                                               bool                         *is_copy_rotation_campaign,
                                               uint32_t                     *last_played_ad_id,
                                               int32_t                      *last_played_ad_order)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetCampaignInfo)
	SYSTEM_STATUS	status;

	ATM_LOG_LOW_REPORT_1("Start, campaign_id = %d", campaign_id);
	status = CAMPMAN_SEARCH_GetCampaignType(campaign_id, campaign_type, campaign_limitations,is_copy_rotation_campaign,last_played_ad_id,last_played_ad_order);
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_GetCrdInfo(uint32_t						campaign_id, 
								  CAMPMAN_CRD_INFOS	*campaign_limitations)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetCrdInfo)
	SYSTEM_STATUS	status;

	ATM_LOG_LOW_REPORT_1("Start, campaign_id = %d", campaign_id);
	status = CAMPMAN_SEARCH_CampaignRecoveryDataInfo(campaign_id, campaign_limitations);
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_GetAdInstances(uint32_t campaign_id,
									 uint32_t encoding_profile,
									 uint32_t avail_id,
									 uint32_t *ads_instances_buff,
									 uint32_t *buff_size)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetAdInstances)
	SYSTEM_STATUS	status;

	ATM_LOG_LOW_REPORT_4("Start, campaign_id = %d, encoding_profile = 0x%x, avail_id = %d, buff_size = %d", campaign_id, encoding_profile, avail_id, *buff_size);
	status = CAMPMAN_SEARCH_GetAdInstances(campaign_id, encoding_profile, avail_id, ads_instances_buff, buff_size);
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_GetCopyRotationInfo(uint32_t	campaign_id,
                                                   CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR *pcopy_rotation,
                                                   uint32_t *buff_size)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetCopyRotationInfo)
    SYSTEM_STATUS	status;

    ATM_LOG_LOW_REPORT_1("Start,Copy Rotation campaign_id = %d", campaign_id);

    status = CAMPMAN_SEARCH_GetCopyRotationInfo(campaign_id,pcopy_rotation,buff_size);
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_GetAdInstancesIdBasedOnAdOrder(uint32_t campaign_id,
                                                                   uint32_t encoding_profile,
                                                                   uint32_t *ads_instances_buff,
                                                                   uint32_t *buff_size)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetAdInstancesIdBasedOnAdOrder)
    SYSTEM_STATUS	status;

    ATM_LOG_LOW_REPORT_3("Start, campaign_id = %d, encoding_profile = 0x%x, buff_size = %d", campaign_id, encoding_profile, *buff_size);
    status = CAMPMAN_SEARCH_GetAdInstancesIdBasedOnAdOrder(campaign_id, encoding_profile, ads_instances_buff, buff_size);
    return(status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_NotifyAdInstanceInUse(uint32_t ad_instance_id)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_NotifyAdInstanceInUse)
	SYSTEM_STATUS status;
	ATMLIB_MSG msg;
	
	msg.msg_class = E_CAMPMAN_MSG_CLASS_IN_USE_UPDATE; 
	msg.type = E_CAMPMAN_MSG_TYPE_IN_USE_UPDATE_INCREASE; 
	msg.info.l[0] = ad_instance_id;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	return ((status == ATM_STATUS_OK) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_NotifyAdInstanceNotInUse(uint32_t ad_instance_id)
{	
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_NotifyAdInstanceNotInUse)
	SYSTEM_STATUS status;
	ATMLIB_MSG msg;
	
	msg.msg_class = E_CAMPMAN_MSG_CLASS_IN_USE_UPDATE; 
	msg.type = E_CAMPMAN_MSG_TYPE_IN_USE_UPDATE_DECREASE; 
	msg.info.l[0] = ad_instance_id;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	return ((status == ATM_STATUS_OK) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR);
}

/*****************************************************************************/
/***********************		Public functions	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_SendMessage(const ATMLIB_MSG *msg)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_SendMessage)
	SYSTEM_STATUS status;
	
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, msg);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
	return ((status == ATM_STATUS_OK) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_RequestCurrentManifest(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_RequestCurrentManifest)
	SYSTEM_STATUS status;
    uint32_t i =0U;
    
	ATM_LOG_LOW_REPORT_0("Start");
	ATM_XERR_CHECK_RAISE(CampaignCarmanClient != CARMAN_HANDLE_INVALID, status, CAMPMAN_STATUS_ERROR);

	/* Initiate reprocess current manifest */
	status = CARMAN_RequestCurrentModule(CampaignCarmanClient);
	ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

	/* Initiate reprocessing of all CMP modules current manifests */
	if((NumberOfCampaignModules > 1U) && (MultipleCmpModuleProcessingEnabled == true))
	{
		for (i = 0U;i < (MaxNumOfCmpModulesSupported - 1U);i++)
		{
			ATM_XERR_CHECK_RAISE(MultiplecampaignCarmanClient[i] != CARMAN_HANDLE_INVALID, status, CAMPMAN_STATUS_ERROR);

			/* Initiate the reprocess of multipe module for starting the manifet process for multiple module */
			status = CARMAN_RequestCurrentModule(MultiplecampaignCarmanClient[i]);
			ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
		}
	 }
	status = CAMPMAN_STATUS_OK;

	ATM_EXIT_POINT
	return (status);
}
/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_HandleDiskStateChange(ATMLIB_MPL_DISK_MAN_STATE disk_state)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_HandleDiskStateChange)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	/* Send msg  to terminat the Campman task */
    msg.msg_class = E_CAMPMAN_MSG_CLASS_DISK_STATE;
	msg.info.l[0] = (uint32_t)disk_state;
	status = CAMPMAN_SendMessage(&msg);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
	
	return status;
}
/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_GetCampaignRecoveryEnabled(bool *campaign_recovery_enabled)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetCampaignRecoveryEnabled)
	SYSTEM_STATUS status=CAMPMAN_STATUS_OK;

    *campaign_recovery_enabled = CampaignRecoveryEnabled;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_GetCampaignRecoveryPeriod(uint32_t *campaign_recoverable_period)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetCampaignRecoveryPeriod)
	SYSTEM_STATUS status=CAMPMAN_STATUS_OK;

    *campaign_recoverable_period = CampaignRecoverablePeriod;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_GetMaxRecoveryCampaigns(uint32_t *max_recovery_campaigns)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetMaxRecoveryCampaigns)
	SYSTEM_STATUS status=CAMPMAN_STATUS_OK;

    *max_recovery_campaigns = MaxRecoveryCampaigns;
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_GetPromoData(uint32_t    campaign_id,
                                   uint8_t    *promo_data,
                                   uint32_t   *promo_data_length)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetPromoData)
	SYSTEM_STATUS status=CAMPMAN_STATUS_OK;
    uint16_t promo_id=0;
    uint16_t promo_id_from_promo_cache=0;    
    uint16_t offset=0;
    uint32_t length=0;
    uint32_t length_from_promo_cache=0;    

    
	ATM_LOG_LOW_REPORT_1("Start, campaign_id = %d", campaign_id);
    /* Check whether this campaign has promo associated with it */

    if (MaxPromoIds != 0)
    {
        status = GetPromoId(campaign_id, &promo_id);
        if (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
        {            
            status = CAMPMAN_STATUS_NOT_FOUND;
            GOTO_ATM_EXIT_LABEL;
        }
        
    	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);    
        if (promo_id != 0)
        {        
            ATM_LOG_LOW_REPORT_1("Found it in the campaign.db,promo_id = 0x%x", promo_id);
            /* This campaign has a promo associated it with it, let's get the data */
            status = GetPromoOffsetAndLengthValues(promo_id,&offset,&length);
            if (status == CAMPMAN_STATUS_NOT_FOUND)
            {            
                ATM_LOG_LOW_REPORT_0("Promo id not found in the index table");
                GOTO_ATM_EXIT_LABEL;
            }
            ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
            ATM_LOG_LOW_REPORT_3("Found it in the promo index,promo_id = 0x%x,offset=%d,length=%d", promo_id,offset,length);

            /* Let's check whether the buffer allocated by the client is big enough */
            if (*promo_data_length < length)
            {
                ATM_LOG_WARNING_2("Client buffer too small, it allocated:%d bytes and the promo is %d bytes",*promo_data_length,length);
                status = CAMPMAN_STATUS_INVALID_PARAMS;            
                GOTO_ATM_EXIT_LABEL;
            }

            /* Let's get the promoID and the promo length from the promo cache */
            status = GetPromoIdAndLengthFromPromoCache(offset,&promo_id_from_promo_cache,&length_from_promo_cache);
            ATM_LOG_LOW_REPORT_2("Found it in the promo cache ,promo_id=0x%x,length=%d", promo_id_from_promo_cache,length_from_promo_cache);        
            
            ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
            if ( (promo_id_from_promo_cache != promo_id) || ( (length_from_promo_cache+4) != length) )
            {
                ATM_LOG_ERROR_4("Mismatch in promo values,promo_id_from_promo_cache=%u,promo_id=%u length_from_promo_cache=%u,length=%u, ",promo_id_from_promo_cache,promo_id,length_from_promo_cache,length);
                status = CAMPMAN_STATUS_ERROR;            
                GOTO_ATM_EXIT_LABEL;                
            }
            
            /* Now we have the offset, let's get the data from the file */
            *promo_data_length = length_from_promo_cache;
            /* Let's add 4 bytes to the offset to get to the promo bytes */
            /* 2 bytes for the promoID and 2 bytes for Length */
            offset +=4;
            status = GetPromoDataFromFile(length_from_promo_cache,offset,promo_data);
            ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);                       
        }
        else
        {
            ATM_LOG_LOW_REPORT_0("This campaign doesn't have a promo associated to it");        
            status = CAMPMAN_STATUS_NOT_FOUND;
        }
    }
    else
    {        
        ATM_LOG_LOW_REPORT_2("Promo feature disabled", promo_id_from_promo_cache,length_from_promo_cache);
        status = CAMPMAN_STATUS_NOT_FOUND;
        GOTO_ATM_EXIT_LABEL;        
    }
    ATM_EXIT_POINT    

    return status;
}

SYSTEM_STATUS CAMPMAN_MANAGER_GetPromoIndexTable(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_MANAGER_GetPromoIndexTable)  
    uint16_t number_of_promos=0;
    SYSTEM_STATUS status = CAMPMAN_STATUS_ERROR;
    int fd;
    int seek_status;
    uint32_t readbytes=0;
    uint32_t promo_cache_offset=0;    
    uint16_t length_of_promo_index=0;
    uint16_t promo_module_bytes = 0;
    uint8_t  buffer[8];
    int i;
    
    fd = open(SaPromoFileName, O_RDONLY);
    if (fd != -1)
    {
        seek_status = lseek(fd, 1, SEEK_SET);
        if (seek_status != -1)
        {            
            /* Read promo cache offset */
            readbytes = read(fd, buffer, 4);
            if (readbytes != 4)
            {
                ATM_LOG_ERROR_1("Error reading, errno:%u",errno);            
            }
            ATM_LOG_LOW_REPORT_1("Number of bytes read:%u",readbytes);        

            promo_cache_offset = (((uint32_t)(buffer[0]) << 24) & 0xFF000000U) + (((uint32_t)(buffer[1] << 16)) &0x00FF0000U) + (((uint32_t)(buffer[2] << 8)) &0x0000FF00U) + (((uint32_t)(buffer[3])) & 0x000000FFU);
            ATM_LOG_LOW_REPORT_1("Promo cache offset:%u",promo_cache_offset);        

            /* Read number of promos */
            readbytes = read(fd, buffer, 2);
            if (readbytes != 2)
            {
                ATM_LOG_ERROR_1("Error reading, errno:%u",errno);            
            }
            ATM_LOG_LOW_REPORT_1("Number of bytes read:%u",readbytes);
            
            number_of_promos = (((uint16_t)(buffer[0]) << 8) & 0x0000FF00U) + (((uint16_t)(buffer[1])) &0x000000FFU);
            /* Let's check the number of promos is not over the max number */
            ATM_XERR_CHECK_RAISE(number_of_promos<MaxPromoIds, status, CAMPMAN_STATUS_ERROR);
            ATM_LOG_LOW_REPORT_1("Number of promos in promo index in the promo module:%d",number_of_promos);        
        }
        else
        {
            
            ATM_LOG_ERROR_0("lseek failed");
        }
    }
    else
    {
        ATM_LOG_ERROR_1("%s failed to open",SaPromoFileName);        
    }

    /* Let's store the offset from the beginning of the file for better use later */
    /* 1 come from the first byte of the table: syntax_version/reserved */
    /* 4 comes from 4 bytes for promo_cache_offset */    
    /* 2 comes from 2 bytes for numPromos */
    /* 6 comes from 2 bytes for promoID, 2 bytes for promoLength, 4 bytes for byteOffset */
    length_of_promo_index = 1 + 4 + 2 + 8 * number_of_promos;
    
    /* It should equal to promo_cache_offset unless there is not promo */
    if (number_of_promos != 0)
    {
        ATM_XERR_CHECK_RAISE( (length_of_promo_index)==promo_cache_offset, status, CAMPMAN_STATUS_ERROR);
    }
    
    for (i=0;i<number_of_promos;i++)
    {
        readbytes = (uint32_t)read(fd,buffer,8);
        ATM_XERR_GO_P(readbytes, 8);
        Promo_Index_Table[i].promo_id = (uint16_t)((((uint16_t)(buffer[0]) << (uint16_t)8U) & (uint16_t)0xFF00U) + (((uint16_t)(buffer[1])) & (uint16_t)0x00FFU));
        Promo_Index_Table[i].length = (uint16_t)((((uint16_t)(buffer[2]) << 8) & 0xFF00U) + (((uint16_t)(buffer[3])) & 0x00FFU));
        Promo_Index_Table[i].offset = (uint32_t)(length_of_promo_index + (((uint32_t)(buffer[4]) << (uint32_t)24U) & (uint32_t)0xFF000000U) +\
                                      (((uint32_t)(buffer[5] << (uint32_t)16U)) & (uint32_t)0x00F0000FU) +\
                                      (((uint32_t)(buffer[6]) << (uint32_t)8U) & (uint32_t)0x0000FF00U) +\
                                      ((uint32_t)(buffer[7]) & (uint32_t)0x000000FFU) );
        ATM_LOG_LOW_REPORT_3("Promo index, promo_id:0x%x, length:%u, offset:%u",Promo_Index_Table[i].promo_id,Promo_Index_Table[i].length,Promo_Index_Table[i].offset);
        promo_module_bytes = promo_module_bytes + Promo_Index_Table[i].length;
    }

    ATM_LOG_MIL_DYNAMIC_SUBSTPROMO_DOWNLOAD_END(number_of_promos,promo_module_bytes);

    status = CAMPMAN_STATUS_OK;
    
    ATM_EXIT_POINT

    if (fd != -1)
    {
        close(fd);
    }

    return status;
}
/*===========================================================================*/
bool CAMPMAN_IsLiveCampaignProcessingEnabled(void)
{
	return LiveCampaignProcessingEnabled;
}

bool CAMPMAN_IsCopyrotationChildcampaignFeatureEnabled(void)
{
	return copyrotationchildcampaignfeatureenabled;
}



/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_RenameTempPromoFile(void)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_RenameTempPromoFile)
    SYSTEM_STATUS status = CAMPMAN_STATUS_ERROR;
    SYSTEM_STATUS status_disk = ATMLIB_MPL_DISK_MAN_STATUS_ERROR;

    if(IsPromoPartitionOnDisk)
    {
        /* Request the disk (synchronic function) */
        status_disk = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(status_disk, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, CAMPMAN_STATUS_ERROR);
    }

    /* Delete the promo file */
    status = unlink(SaPromoFileName);
    ATM_LOG_LOW_REPORT_2("Deleting:[%s], returned status=%d", SaPromoFileName, status);
    if ( (errno != ENOENT) && (status!=0) )
    {
        /* if file does not exist not an error */
        ATM_LOG_ERROR_2("Unable to unlink file=%s errno=[%d]", SaPromoFileName, errno/*, strerror(errno)*/);
        status = CAMPMAN_STATUS_ERROR;
    }

    status = rename (SaPromoTempFileName, SaPromoFileName);

    if (status == -1)
    {
        ATM_LOG_ERROR_2("Failed to rename %s to %s",SaPromoTempFileName,SaPromoFileName);
        status = CAMPMAN_STATUS_ERROR;
    }
    else
    {
        status = CAMPMAN_STATUS_OK;
    }

    /* Release the disk */
    if(IsPromoPartitionOnDisk && status_disk==ATMLIB_MPL_DISK_MAN_STATUS_OK)
    {
        status_disk = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
        ATM_XERR_CHECK_RAISE_P(status_disk, ATMLIB_MPL_DISK_MAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
    }

    ATM_EXIT_POINT
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_GetPromoTempFileName(char *promo_file_name)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetPromoFileName)  
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
    errno_t rc;

    rc = strncpy_s(promo_file_name, ATMLIB_PROMO_FULL_FILE_NAME_LENGTH, SaPromoTempFileName, ATMLIB_PROMO_MAX_LOCATION_NAME_LENGTH);
    ATM_XERR_GO(rc == EOK);

    ATM_EXIT_POINT
    return status;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
/*===========================================================================*/


static void ReadPartitionNameFromConfigFile(char *partition_name)
{
    ATM_DEBUG_DEFINE_FUNC(ReadPartitionNameFromConfigFile)
    ATM_LOG_LOW_REPORT_0("Start ReadPartitionNameFromConfigFile");

    SYSTEM_STATUS  status = ATM_STATUS_OK;
    SYSTEMCONFIG_HANDLE  file_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t  len = 0U;

    /* Open config file */
    status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Get partition name */
        len = ATMLIB_PROMO_PARTITION_NAME_MAX_LENGTH;
        status = SYSTEMCONFIG_GetStringValue(file_handle, CAMPMAN_CONFIG_FILE_SECTION_NAME, "ADSMART_PARTITION_NAME", &len, partition_name);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            /* set the Default value */
            ATM_LOG_WARNING_3("Unable read section: %s ,Key: %s, 0x%x. Using Default", CAMPMAN_CONFIG_FILE_SECTION_NAME, "ADSMART_PARTITION_NAME", status);
            strncpy(partition_name, ATMLIB_PROMO_DEFAULT_PARTITION_NAME, ATMLIB_PROMO_PARTITION_NAME_MAX_LENGTH);
        }

        if(strcmp(partition_name, ATMLIB_PROMO_DEFAULT_PARTITION_NAME) == 0)
        {
            IsPromoPartitionOnDisk = true;
        }
        else
        {
            IsPromoPartitionOnDisk = false;
        }

        /* Close config file */
        status = SYSTEMCONFIG_CloseFile(file_handle);
        ATM_XDEBUG_CHECK_P(status, SYSTEMCONFIG_STATUS_OK);
    }
    else
    {
        /* set the Default value */
        ATM_LOG_WARNING_2("Unable to open atm config file: %s, 0x%x. Using Default", ATMLIB_CONFIG_FILE_NAME, status);
        strncpy(partition_name, ATMLIB_PROMO_DEFAULT_PARTITION_NAME, ATMLIB_PROMO_PARTITION_NAME_MAX_LENGTH);
        IsPromoPartitionOnDisk = true;
    }
}


/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static void PromoInit(void)
{
    ATM_DEBUG_DEFINE_FUNC(PromoInit)
    ATM_LOG_LOW_REPORT_0("Start PromoInit");
    MEMMAN_API_MemoryPoolHandle* CARMAN_MemPool = NULL;
    SYSTEM_STATUS status=CAMPMAN_STATUS_OK;
    int i;
    int res;
    char mount_point[ATMLIB_PROMO_MAX_LOCATION_NAME_LENGTH];
    errno_t rc;
    char partition_name[ATMLIB_PROMO_PARTITION_NAME_MAX_LENGTH];
    SYSTEM_STATUS status_disk = ATMLIB_MPL_DISK_MAN_STATUS_ERROR;

    /* Get Promo Parition Name from Config file*/
    ReadPartitionNameFromConfigFile(partition_name);
    ATM_LOG_LOW_REPORT_2("partition_name:[%s], isPartitionOnDisk = %d", partition_name, IsPromoPartitionOnDisk);

    /* Request the disk (synchronic function) */
    if(IsPromoPartitionOnDisk)
    {
        status_disk = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(status_disk, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, CAMPMAN_STATUS_ERROR);
    }

#if 0
    status = PDM_FS_GetMountPoint((uint8_t*)partition_name, (uint8_t*)mount_point, ATMLIB_PROMO_MAX_LOCATION_NAME_LENGTH);
    ATM_XERR_GO_P(status, PDM_FS_STATUS_OK);
#else
    status = ATMLIB_MPL_DISK_MAN_FS_GetMountPoint((uint8_t*)partition_name, (uint8_t*)mount_point, ATMLIB_PROMO_MAX_LOCATION_NAME_LENGTH);
    ATM_XERR_GO_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
#endif
    SaPromoFileName[0] = '\0';
    SaPromoTempFileName[0] = '\0';

    rc = strncpy_s(SaPromoFileName, ATMLIB_PROMO_FULL_FILE_NAME_LENGTH, mount_point, ATMLIB_PROMO_MAX_LOCATION_NAME_LENGTH);
    ATM_XERR_GO(rc == EOK);

    /* Make sure there is '/' at the end of mount-point */
    rc = strcat_s(SaPromoFileName,ATMLIB_PROMO_FULL_FILE_NAME_LENGTH, "/");
    ATM_XERR_GO(rc == EOK);

    rc = strncat_s(SaPromoTempFileName,ATMLIB_PROMO_FULL_FILE_NAME_LENGTH,SaPromoFileName, ATMLIB_PROMO_FULL_FILE_NAME_LENGTH);
    ATM_XERR_GO(rc == EOK);

    rc = strcat_s(SaPromoFileName, ATMLIB_PROMO_FULL_FILE_NAME_LENGTH, ATMLIB_PROMO_FILE_NAME);
    ATM_XERR_GO(rc == EOK);

    rc = strcat_s(SaPromoTempFileName, ATMLIB_PROMO_FULL_FILE_NAME_LENGTH, ATMLIB_PROMO_FILE_NAME_TEMP);
    ATM_XERR_GO(rc == EOK);

    /* Delete the promo files */
    res = unlink(SaPromoFileName);
    ATM_LOG_LOW_REPORT_2("Deleting:[%s], returned res=%d", SaPromoFileName, res);
    if ( (errno != ENOENT) && (res!=0) )
    {
        /* if file does not exist not an error */
        ATM_LOG_ERROR_2("Unable to unlink file=%s errno=[%d]", SaPromoFileName, errno/*, strerror(errno)*/);
        status = CAMPMAN_STATUS_ERROR;
    }

    res = unlink(SaPromoTempFileName);
    ATM_LOG_LOW_REPORT_2("Deleting:[%s], returned res=%d", SaPromoTempFileName, res);
    if ( (errno != ENOENT) && (res!=0) )
    {
        /* if file does not exist not an error */
        ATM_LOG_ERROR_2("Unable to unlink file=%s errno=[%d]", SaPromoTempFileName, errno/*, strerror(errno)*/);
        status = CAMPMAN_STATUS_ERROR;
    }

    /* Release the disk */
    if(IsPromoPartitionOnDisk && (status_disk==ATMLIB_MPL_DISK_MAN_STATUS_OK))
    {
        status = ATMLIB_MPL_DISK_MAN_DiskRequest(false);
        ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
    }

    /* Allocate promo memory */
    status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CAMPMAN, &CARMAN_MemPool);
    ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

    status = CAMPMAN_DB_UPDATER_ResetCampaignsPromoId();
    ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

    if (MaxPromoIds!=0)
    {
        Promo_Index_Table= MEMMAN_API_CallocStaticP(CARMAN_MemPool,
                                            MaxPromoIds,
                                            sizeof(CARMAN_PROMO));
        ATM_XERR_CHECK_RAISE( Promo_Index_Table != NULL, status, CARMAN_STATUS_ERROR);

        /*Promo index table*/
        for (i=0;i<MaxPromoIds;i++)
        {
            ResetPromoIndexTable(i);
        }
    }
    ATM_EXIT_POINT

    return;
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static void ResetPromoIndexTable(uint32_t i)
{
    Promo_Index_Table[i].promo_id = 0;
    Promo_Index_Table[i].offset = 0;
    Promo_Index_Table[i].length = 0;
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static void NotifyRunLevelRequestChange(ATM_RUN_LEVEL_REQUEST_STATE run_level_request)
{
    ATM_DEBUG_DEFINE_FUNC(NotifyRunLevelRequestChange)

    if(CampmanRunLevelHandle!= ATM_INVALID_COMP_HANDLE)
    {
        /*store last state*/
        CampmanRunLevelStateLast= run_level_request;
        ATMLIB_NotifyRunLevelChanged(run_level_request, CampmanRunLevelHandle, ATM_STATUS_OK);
    }
    else
    {
        ATM_LOG_ERROR_0("CampmanRunLevelHandle invalid");
    }
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static SYSTEM_STATUS UpdateDBFileFromDiskToRam(void)
{
    ATM_DEBUG_DEFINE_FUNC(UpdateDBFileFromDiskToRam)
    SYSTEM_STATUS  status = CAMPMAN_STATUS_OK;
    SYSTEM_STATUS  db_status;

    ATM_LOG_LOW_REPORT_0("start updating DB file from, DISK to RAM storage");

    /* Close all database connections, close database file, copy to destination path(ram), open database file from ram */
    db_status = ATMLIB_MPL_CAT_ReOpenDbFile(true, &AllowDiskRequest);
    ATM_XERR_CHECK_RAISE_P(db_status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return none
*/
static SYSTEM_STATUS UpdateDBFileFromRamToDisk(void)
{
    ATM_DEBUG_DEFINE_FUNC(UpdateDBFileFromRamToDisk)
    SYSTEM_STATUS  status = CAMPMAN_STATUS_OK;
    SYSTEM_STATUS  db_status;

    ATM_LOG_LOW_REPORT_0("start updating DB file from, RAM to DISK storage");

    /* Close all database connections, close database file, copy to destination path(disk), open database file from disk */
    db_status = ATMLIB_MPL_CAT_ReOpenDbFile(false, &AllowDiskRequest);
    ATM_XERR_CHECK_RAISE_P(db_status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

    ATM_EXIT_POINT
    return status;
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS RunLevelRequestInitialise(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestInitialise)
	SYSTEM_STATUS	status;
	ATMLIB_MSG	 	msg;

	ATM_LOG_LOW_REPORT_0("Start the Campman task");
	status = ATMLIB_OS_WL_CreateThread(E_ATMLIB_COMP_ID_CAMPMAN, CAMPMAN_Main);
	ATM_XERR_AB_P(status, ATM_STATUS_OK);

	msg.msg_class = E_CAMPMAN_MSG_CLASS_RUN_LEVEL; 
	msg.type = E_CAMPMAN_MSG_TYPE_RUN_LEVEL_INIT; 
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);
	
	ATM_EXIT_POINT
	return ((status == ATM_STATUS_OK) ? CAMPMAN_STATUS_ASYNC : CAMPMAN_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS RunLevelRequestPrepare(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestPrepare)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	msg.msg_class = E_CAMPMAN_MSG_CLASS_RUN_LEVEL; 
	msg.type = E_CAMPMAN_MSG_TYPE_RUN_LEVEL_PREPARE; 
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);

	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
	return ((status == ATM_STATUS_OK) ? CAMPMAN_STATUS_ASYNC : CAMPMAN_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS RunLevelRequestActive(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestActive)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	msg.msg_class = E_CAMPMAN_MSG_CLASS_RUN_LEVEL; 
	msg.type = E_CAMPMAN_MSG_TYPE_RUN_LEVEL_ACTIVE; 
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);

	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
	return ((status == ATM_STATUS_OK) ? CAMPMAN_STATUS_ASYNC : CAMPMAN_STATUS_ERROR);

}
/*---------------------------------------------------------------------------*/
/** @brief 
    @return none
*/
static SYSTEM_STATUS RunLevelRequestPVR(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestPVR)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	msg.msg_class = E_CAMPMAN_MSG_CLASS_RUN_LEVEL; 
	msg.type = E_CAMPMAN_MSG_TYPE_RUN_LEVEL_PVR; 
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);

	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
	return ((status == ATM_STATUS_OK) ? CAMPMAN_STATUS_ASYNC : CAMPMAN_STATUS_ERROR);
}
/*---------------------------------------------------------------------------*/
/** @brief moving the campman module to lowpower runlevel.
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise.
*/
static SYSTEM_STATUS RunLevelRequestLowPower(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestLowPower)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	msg.msg_class = E_CAMPMAN_MSG_CLASS_RUN_LEVEL;
	msg.type = E_CAMPMAN_MSG_TYPE_RUN_LEVEL_LOWPOWER;
	status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);

	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
	return ((status == ATM_STATUS_OK) ? CAMPMAN_STATUS_ASYNC : CAMPMAN_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
/** @brief Close the Campman modules and terminate the Campman task
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
	@note The function will not return before the campman thread is ended
*/
static SYSTEM_STATUS RunLevelRequestShutdown(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(RunLevelRequestShutdown)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;
    MEMMAN_API_MemoryPoolHandle* CARMAN_MemPool = NULL;

    /* release promo index table */
    if (Promo_Index_Table != NULL)
    {
        status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CAMPMAN, &CARMAN_MemPool);
        ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
    
        status = MEMMAN_API_FreeStaticP(CARMAN_MemPool, Promo_Index_Table);
        ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", CARMAN_STATUS_ERROR);
        Promo_Index_Table=NULL;
    }        

	/* Send msg  to terminat the Campman task */
    msg.msg_class = E_CAMPMAN_MSG_CLASS_RUN_LEVEL;
	msg.type = E_CAMPMAN_MSG_TYPE_RUN_LEVEL_SHUTDOWN; 
	status = CAMPMAN_SendMessage(&msg);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

	/* terminate the Campman task */
	status = ATMLIB_OS_WL_TerminateThread(E_ATMLIB_COMP_ID_CAMPMAN);
	ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);

	ATM_EXIT_POINT
	return ((status == ATM_STATUS_OK) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] data	 not used
    @return NULL
*/
static void * CAMPMAN_Main(void* data)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_Main)
	SYSTEM_STATUS 	status = ATM_STATUS_OK;
	bool			loop = true;
	ATMLIB_MSG		msg;
	USER_INFO * user_data=NULL;
	data = data; /* keep MISRA happy; we don't use 'data', but we can't define it to be const, because this should match the prototype of a thread's main function */

        ATM_LOG_LOW_REPORT_0("Start running CAMPMAN main...");

	/* This is the task's main message loop */
    while (loop == true)
	{
        /* Get a message from the queue */
		msg.msg_class = E_CAMPMAN_MSG_CLASS_INVALID;
		status = ATMLIB_OS_WL_GetMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);
		ATM_ASSERT(status == ATM_STATUS_OK);
		
		switch (msg.msg_class)
		{
			case E_CAMPMAN_MSG_CLASS_RUN_LEVEL:
				HandleRunlevelMessage(&msg);
				break;

			case E_CAMPMAN_MSG_CLASS_SYNC_BOOT:
				HandleSyncBootMessage(&msg);
				break;
			
			case E_CAMPMAN_MSG_CLASS_IN_USE_UPDATE:
				HandleInUseUpdateMessage(&msg);
				break;
				
			case E_CAMPMAN_MSG_CLASS_ASSET_ACQUISITION_NOTIFY:
				HandleAssetAcquisitionNotificationMessage(&msg);
				break;

			case E_CAMPMAN_MSG_CLASS_MANAGER:
				CAMPMAN_MANAGER_ReceiveMessage(&msg);
				break;

			case E_CAMPMAN_MSG_CLASS_PLAYBACK_REPORT:
				HandlePlaybackReport(&msg);
				break;
			case E_CAMPMAN_MSG_CLASS_IMPRESSION_UPDATE:
				user_data=(USER_INFO *)msg.info.vfp[0];
				if (user_data== NULL)
				{
					status=ATM_STATUS_ERROR;
					ATM_LOG_ERROR_0("user data is null");
					break;
				}
				ATM_LOG_LOW_REPORT_2("camp_id=%u, current_session_type = %d",user_data->campaign_id, user_data->report_session_type);

				status=CalcImpressionOnAdPlaybackMinTimePass(user_data->campaign_id);
				ATM_ASSERT(status == CAMPMAN_STATUS_OK);
				if(!replay_rotation_instance)
				{
					status=UpdateImpressionAndAdInstanceIdOnPlaybackStart(user_data->campaign_id);
					ATM_ASSERT(status == CAMPMAN_STATUS_OK);
					/*Once the ad impression is updated in DB,Free the copy rotation buffer only for live session */
					if (user_data->report_session_type==ATM_COMMON_REPORT_SESSION_TYPE_LIVE)
					{
						/*Free the memory cache */
						status=FreeCopyRotationMemory_Cache();
						ATM_ASSERT(status == CAMPMAN_STATUS_OK);
					}
				}
				if((user_data != NULL)&&(pUserInfoAllocator!=NULL))
				{
					(void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pUserInfoAllocator, user_data); 
					ATM_LOG_LOW_REPORT_0("Freeing the user data");
					user_data=NULL;
				}
				if (pUserInfoAllocator!=NULL)
				{
					(void)MEMMAN_API_DestroyAllocatorP(ATMLIB_GetMemPool(), pUserInfoAllocator);
					pUserInfoAllocator=NULL;
				}
				break;
			case E_CAMPMAN_MSG_CLASS_DISK_STATE:
				HandleDiskStateChangeMessage(&msg);
				break;
				
			case E_CAMPMAN_MSG_CLASS_TERMINATION:
				loop = false; 
				break;		

			default :
				ATM_LOG_WARNING_1("Message class unknown (%d)", msg.msg_class);
				break;
		}
	}

	ATM_LOG_LOW_REPORT_0("Terminating CAMPMAN main...");
	return NULL;
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] msg 
    @return none
*/
static void HandleRunlevelMessage(const ATMLIB_MSG *msg)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleRunlevelMessage)
	SYSTEM_STATUS status;
	
	ATM_XERR_GO_P(msg->msg_class, E_CAMPMAN_MSG_CLASS_RUN_LEVEL);
	ATM_LOG_LOW_REPORT_1("New run level - %d", msg->type);
	switch (msg->type)
	{
		case E_CAMPMAN_MSG_TYPE_RUN_LEVEL_INIT:
			status = HandleRunlevelInit();
			break;

		case E_CAMPMAN_MSG_TYPE_RUN_LEVEL_PREPARE:
			status = HandleRunlevelPrepare();
			break;
			
		case E_CAMPMAN_MSG_TYPE_RUN_LEVEL_ACTIVE:
			status = HandleRunlevelActive();
			break;
			
		case E_CAMPMAN_MSG_TYPE_RUN_LEVEL_PVR:
			status = HandleRunlevelPVR();
			break;

		case E_CAMPMAN_MSG_TYPE_RUN_LEVEL_LOWPOWER:
			status = HandleRunlevelLowPower();
			break;

		case E_CAMPMAN_MSG_TYPE_RUN_LEVEL_SHUTDOWN:
			status = HandleRunlevelShutdown();
			break;

		default :
			ATM_LOG_WARNING_1("Message type unknown (%d)", msg->type);
			break;
	}

	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] msg 
    @return none
*/
static void HandleSyncBootMessage(const ATMLIB_MSG *msg)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleSyncBootMessage)
	SYSTEM_STATUS status;
	
	ATM_XERR_GO_P(msg->msg_class, E_CAMPMAN_MSG_CLASS_SYNC_BOOT);
	ATM_LOG_LOW_REPORT_1("Start, msg type = %d", msg->type);
	switch (msg->type)
	{
		case E_CAMPMAN_MSG_TYPE_SYNC_BOOT_MPL_CONTENT_READY:
			status = HandleSyncBootMplContentReady();
			break;

		case E_CAMPMAN_MSG_TYPE_SYNC_BOOT_MPL_CONTENT_ENABLED:
			status = HandleSyncBootMplContentEnabled();
			break;

		case E_CAMPMAN_MSG_TYPE_SYNC_BOOT_PROFILE_AVAILABLE:
			status = HandleSyncBootProfileAvailable();
			break;

		case E_CAMPMAN_MSG_TYPE_SYNC_BOOT_DYNAMIC_ENABLED:
			status = HandleSyncBootDynamicEnabled();
			break;

		case E_CAMPMAN_MSG_TYPE_SYNC_BOOT_DYNAMIC_DISABLED:
			status = HandleSyncBootDynamicDisabled();
			break;

		default :
			ATM_LOG_WARNING_1("Message type unknown (%d)", msg->type);
			break;
	}

	ATM_EXIT_POINT
	return;
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return 
*/
static void HandleInUseUpdateMessage(const ATMLIB_MSG *msg)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleInUseUpdateMessage)
	
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
		
	ATM_XERR_GO_P(msg->msg_class, E_CAMPMAN_MSG_CLASS_IN_USE_UPDATE);
	ATM_LOG_LOW_REPORT_1("In_use update type- %d", msg->type);
	switch (msg->type)
	{
		case E_CAMPMAN_MSG_TYPE_IN_USE_UPDATE_INCREASE:
			status = HandleNotifyAdInstanceInUse(msg->info.l[0]);
			break;
			
		case E_CAMPMAN_MSG_TYPE_IN_USE_UPDATE_DECREASE:
			status = HandleNotifyAdInstanceNotInUse(msg->info.l[0]);
			break;

		default :
			ATM_LOG_WARNING_1("Message type unknown (%d)", msg->type);
			break;
	}

	ATM_EXIT_POINT
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
	return;
}
/*---------------------------------------------------------------------------*/
/** @brief 
    @return 
*/
static void HandleAssetAcquisitionNotificationMessage(const ATMLIB_MSG *msg)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleAssetAcquisitionNotificationMessage)

	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
		
	ATM_XERR_GO_P(msg->msg_class, E_CAMPMAN_MSG_CLASS_ASSET_ACQUISITION_NOTIFY);
	ATM_LOG_LOW_REPORT_1("Asset acquisition notify. msg_type- %d", msg->type);
	switch (msg->type)
	{
		case E_CAMPMAN_MSG_TYPE_ASSET_ACQUISITION_NOTIFIY_AVAILABLE:
			status = UpdateInstanceAvailable(msg->info.l[0]);

			break;
		
		case E_CAMPMAN_MSG_TYPE_ASSET_ACQUISITION_NOTIFIY_TO_BE_DEL:
			status = DeleteInstanceContent(msg->info.l[0]);
			break;
		case E_CAMPMAN_MSG_TYPE_ASSET_ACQUISITION_NOTIFIY_TO_BE_DEL_AND_REBOOK:
			status = DeleteAndRebookInstance(msg->info.l[0]);
			break;
		default:
		ATM_LOG_WARNING_1("Message type unknown (%d)", msg->type);
			break;
	}
	
	ATM_EXIT_POINT
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
	return;
	
}
/*---------------------------------------------------------------------------*/
/** @brief 
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise 
*/
static SYSTEM_STATUS HandleRunlevelInit(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleRunlevelInit)
	SYSTEM_STATUS	status = CAMPMAN_STATUS_OK;
    uint32_t i = 0U;
    
	ATM_LOG_FN_ENTRY();
	/* Initialize global variables */
	IsCampmanStarted	  = false;
	IsDpeRegisterd		  = false;
	IsMplContentRegisterd = false;
	IsDbFileOpen		  = false;

	IsDbInitialized	  = false;
	IsMplContentReady = false;
	IsDynamicEnabled  = false;
	IsDirty			  = false;
	IsDirtyCheck	  = false;

	IsDailyCapMonitoringInitialized=false;

	CampaignCarmanClient = CARMAN_HANDLE_INVALID;
    PromoCarmanClient    = CARMAN_HANDLE_INVALID;

	for (i = 0U;i < (MaxNumOfCmpModulesSupported - 1U);i++)
	{
		MultiplecampaignCarmanClient[i] = CARMAN_HANDLE_INVALID;
	}

	DpeNotifer   = DpeNotifyFirstTime;

	FirstReportedAd=0;
	LastReportedAd=0;

	last_viewed_ad.is_set=false;
	FirstModuleProcessComplete = false;
	AllowDiskRequest = true;

	ReadConfigFileValues();
	CAMPMAN_MANAGER_Init();    

    NotifyRunLevelRequestChange(E_ATM_RUN_LEVEL_REQUEST_STATE_INIT);
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise 
*/
static SYSTEM_STATUS HandleRunlevelPrepare(void)
/*---------------------------------------------------------------------------*/
{/* TBD - remove this function and change for sincronize */
	ATM_DEBUG_DEFINE_FUNC(HandleRunlevelPrepare)
	SYSTEM_STATUS	status = CAMPMAN_STATUS_OK;

	ATM_LOG_LOW_REPORT_0("Start");
    NotifyRunLevelRequestChange(E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE);
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise 
*/
static SYSTEM_STATUS HandleRunlevelActive(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleRunlevelActive)
	SYSTEM_STATUS	status = CAMPMAN_STATUS_OK;
	
	ATM_LOG_LOW_REPORT_0("Start");
	/*check only the first time we enter this state*/	
	if (IsDirtyCheck == false)
	{
		status = ATMLIB_MPL_DISK_MAN_GetDirtyFlag(&IsDirty);
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
		IsDirtyCheck = true;
	}		

    NotifyRunLevelRequestChange(E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE);

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise 
*/
static SYSTEM_STATUS HandleRunlevelPVR(void)
/*---------------------------------------------------------------------------*/
{
    /* TBD - error handleing */
    ATM_DEBUG_DEFINE_FUNC(HandleRunlevelPVR)
    SYSTEM_STATUS	status;

    ATM_LOG_FN_ENTRY();
    if(IsCampmanStarted == false)
    {
        /* First time */
        IsCampmanStarted = true;
        status = CAMPMAN_SEARCH_Init();
        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

        ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_CONTENT_PVRState is called");
        status = ATMLIB_MPL_CONTENT_PvrState(MplContentReadyNotifyFunc);
        ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
    }

    if(CampmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER)
    {
        IsDbFileOpen = false;
        status = UpdateDBFileFromRamToDisk();
        ATM_LOG_LOW_REPORT_1("UpdateDBFileFromRamToDisk is called, status = 0x%x", status);
        ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
        IsDbFileOpen = true;

        /* Delete database file from ram */
        (void)ATMLIB_MPL_CAT_DeleteRamDbFile();
    }
    else
    {
        AllowDiskRequest = true;
    }

    NotifyRunLevelRequestChange(E_ATM_RUN_LEVEL_REQUEST_STATE_PVR);
    status = CAMPMAN_STATUS_OK;

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(status);
    return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS HandleRunlevelLowPower(void)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(HandleRunlevelLowPower)
    SYSTEM_STATUS	status;

    ATM_LOG_FN_ENTRY();

    if(CampmanRunLevelStateLast == E_ATM_RUN_LEVEL_REQUEST_STATE_PVR)
    {
        IsDbFileOpen = false;
        status = UpdateDBFileFromDiskToRam();
        ATM_LOG_LOW_REPORT_1("UpdateDBFileFromDiskToRam is called, status = 0x%x", status);
        ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
        IsDbFileOpen = true;
    }

    NotifyRunLevelRequestChange(E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER);
    status = CAMPMAN_STATUS_OK;

    ATM_EXIT_POINT
    ATM_LOG_FN_EXIT(status);
    return (status);
}
/*---------------------------------------------------------------------------*/
/** @brief
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS HandleRunlevelShutdown(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleRunlevelShutdown)
	SYSTEM_STATUS	status;
	ATMLIB_MSG		msg;
    MEMMAN_API_MemoryPoolHandle* CARMAN_MemPool = NULL;
    uint32_t i = 0U;

	ATM_LOG_FN_ENTRY();
	CAMPMAN_MANAGER_Term();

	if (IsCampmanStarted == true)
	{
		status = CAMPMAN_SEARCH_Term(); 
		ATM_LOG_LOW_REPORT_1("CAMPMAN_SEARCH_Term returned: 0x%x", status);
		IsCampmanStarted = false;
	}

	if (IsDpeRegisterd == true)
	{
		status = DPE_RegisterNotifyFunc(NULL);
		ATM_LOG_LOW_REPORT_1("DPE Unregister Notify Func returned: 0x%x", status);
		IsDpeRegisterd = false;
	}

	if (CampaignCarmanClient != CARMAN_HANDLE_INVALID)
	{
		status = CARMAN_Unregister(CampaignCarmanClient);
		ATM_LOG_LOW_REPORT_1("CARMAN_Unregister returned: 0x%x", status);
		CampaignCarmanClient = CARMAN_HANDLE_INVALID;
	}

	if(MultipleCmpModuleProcessingEnabled)
	{
		for (i = 0U;i < (MaxNumOfCmpModulesSupported - 1U);i++)
		{
			if (MultiplecampaignCarmanClient[i] != CARMAN_HANDLE_INVALID)
			{
				status = CARMAN_Unregister(MultiplecampaignCarmanClient[i]);
				ATM_LOG_LOW_REPORT_1("CARMAN_Unregister returned: 0x%x", status);
				MultiplecampaignCarmanClient[i] = CARMAN_HANDLE_INVALID;
			}
		}
	}

	if (PromoCarmanClient != CARMAN_HANDLE_INVALID)
	{
		status = CARMAN_Unregister(PromoCarmanClient);
		ATM_LOG_LOW_REPORT_1("CARMAN_Unregister returned: 0x%x", status);
		PromoCarmanClient = CARMAN_HANDLE_INVALID;
	}

	if (IsMplContentRegisterd == true)
	{
		status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
		ATM_LOG_LOW_REPORT_1("ATMLIB_MPL_CONTENT_DisableAssetAcquisition returned: 0x%x", status);
		IsMplContentRegisterd = false;
	}


	if (IsDailyCapMonitoringInitialized==true) 
	{
		status=CAMPMAN_DAILY_CAP_Term();
		ATM_LOG_LOW_REPORT_1("CAMPMAN_DAILY_CAP_Term returned: 0x%x", status);
		IsDailyCapMonitoringInitialized=false;
	}

	if (IsDbFileOpen == true)
	{
		status = ATMLIB_MPL_CAT_CloseDbFile();	
		ATM_LOG_LOW_REPORT_1("ATMLIB_MPL_CAT_CloseDbFile returned: 0x%x", status);
		IsDbFileOpen = false;
	}

    /* Promo memory */
    /* release promo index table */
    if (Promo_Index_Table != NULL)
    {
        status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CAMPMAN, &CARMAN_MemPool);
        ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
    
        status = MEMMAN_API_FreeStaticP(CARMAN_MemPool, Promo_Index_Table);
		ATM_LOG_LOW_REPORT_1("MEMMAN_API_FreeStaticP returned: 0x%x", status);
        Promo_Index_Table=NULL;
    } 

	FirstModuleProcessComplete = false;

    /* Send msg  to terminat the Campman task */
    msg.msg_class = E_CAMPMAN_MSG_CLASS_TERMINATION;
    status = CAMPMAN_SendMessage(&msg);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);

	ATM_LOG_FN_EXIT(status);
	/* TBD - error handleing */
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS HandleSyncBootMplContentReady(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleSyncBootMplContentReady)
	SYSTEM_STATUS status;

	ATM_LOG_FN_ENTRY();
	IsMplContentReady = true;

	if (IsDynamicEnabled == true)
	{	/* Start dynamic Enable process */
		ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_CONTENT_EnableAssetAcquisition is called");
		status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,
														   AssetAcquisitionNotifyListener);
		ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
		IsMplContentRegisterd = true;
	}

	status = CAMPMAN_STATUS_OK;

	ATM_EXIT_POINT
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS HandleSyncBootMplContentEnabled(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleSyncBootMplContentEnabled)
	SYSTEM_STATUS	status = CAMPMAN_STATUS_OK;

	ATM_LOG_FN_ENTRY();

	if ((CurrentRunLevelState != E_ATM_RUN_LEVEL_REQUEST_STATE_PVR) && (CurrentRunLevelState != E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER))
	{
		ATM_LOG_LOW_REPORT_1("***** XJMP_GO_P: campman state %d not in PVR or Lowpower state", CurrentRunLevelState);
		GOTO_ATM_EXIT_LABEL;
	}
	ATM_XJMP_GO_P(IsMplContentReady, true);
	ATM_XJMP_GO_P(IsDynamicEnabled, true);

	ATM_LOG_LOW_REPORT_0( "Open DB file");
	status = OpenDbFile();
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

    PromoInit();
	/* start monitoring for midnight and disk to reset daily caps */
	status=CAMPMAN_DAILY_CAP_Init();
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
	IsDailyCapMonitoringInitialized=true;

	ATM_LOG_LOW_REPORT_0( "DPE register notify function");
	status = DPE_RegisterNotifyFunc(DpeNotifyFunc);
	ATM_XERR_CHECK_RAISE_P(status, DPE_STATUS_OK, status, CAMPMAN_STATUS_ERROR);	
	IsDpeRegisterd = true;

	status = CAMPMAN_STATUS_OK;

	ATM_EXIT_POINT
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS HandleSyncBootProfileAvailable(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleSyncBootProfileAvailable)
	SYSTEM_STATUS	status = CAMPMAN_STATUS_OK;
	uint32_t i = 0U;
    
	ATM_LOG_FN_ENTRY();
	if ((CurrentRunLevelState != E_ATM_RUN_LEVEL_REQUEST_STATE_PVR) && (CurrentRunLevelState != E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER))
	{
		ATM_LOG_LOW_REPORT_1("***** XJMP_GO_P: campman state %d not in PVR or Lowpower state", CurrentRunLevelState);
		GOTO_ATM_EXIT_LABEL;
	}
	ATM_XJMP_GO_P(IsDynamicEnabled, true);
	ATM_XJMP_GO_P(CampaignCarmanClient, CARMAN_HANDLE_INVALID);
	ATM_XJMP_GO_P(PromoCarmanClient, CARMAN_HANDLE_INVALID);    

	ATM_LOG_LOW_REPORT_0("CARMAN_Register is called");

	status = CARMAN_Register(CARMAN_MODULE_TYPE_CAMPAIGN, CAMPMAN_Listener, &CampaignCarmanClient);
	ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);	

	if(MultipleCmpModuleProcessingEnabled)
	{
		/* Register CMP_EXT_N modules for processing as configured from config file*/
		for (i = 0U;i < (MaxNumOfCmpModulesSupported - 1U);i++)
		{
			status = CARMAN_Register((CARMAN_MODULE_TYPE_CAMPAIGN_EXT_N + i), CAMPMAN_MutlipleModuleListener, &MultiplecampaignCarmanClient[i]);
			ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR); 		 
		}
	}
    /* Register for promo modules */
    if (MaxPromoIds != 0)
    {
    	status = CARMAN_Register(CARMAN_MODULE_TYPE_PROMO, CAMPMAN_PromoListener, &PromoCarmanClient);
    	ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);	
    }
	DpeNotifer = DpeNotifyHandleEvent; /* Change the handling function */
	status = CAMPMAN_STATUS_OK;

	ATM_EXIT_POINT
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS HandleSyncBootDynamicEnabled(void)
/*---------------------------------------------------------------------------*/
{ /* TBD - Error handling*/
	ATM_DEBUG_DEFINE_FUNC(HandleSyncBootDynamicEnabled)
	SYSTEM_STATUS	status = CAMPMAN_STATUS_OK;

	ATM_LOG_FN_ENTRY();
	ATM_XJMP_GO_P(IsDynamicEnabled, false);
	IsDynamicEnabled = true;	
	status  = CAMPMAN_MANAGER_ChangeEnableState(true);
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);	

	if ((CurrentRunLevelState != E_ATM_RUN_LEVEL_REQUEST_STATE_PVR) && (CurrentRunLevelState != E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER))
	{
		ATM_LOG_LOW_REPORT_1("***** XJMP_GO_P: campman state %d not in PVR or Lowpower state", CurrentRunLevelState);
		GOTO_ATM_EXIT_LABEL;
	}
	ATM_XJMP_GO_P(IsMplContentReady, true);

	ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_CONTENT_EnableAssetAcquisition is called");
	status = ATMLIB_MPL_CONTENT_EnableAssetAcquisition(AssetAcquisitionEnabledNotifyFunc,
													   AssetAcquisitionNotifyListener);
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

	IsMplContentRegisterd = true;
	status = CAMPMAN_STATUS_OK;

	ATM_EXIT_POINT
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS HandleSyncBootDynamicDisabled(void)
/*---------------------------------------------------------------------------*/
{	/* TBD error handling */
	ATM_DEBUG_DEFINE_FUNC(HandleSyncBootDynamicDisabled)
	SYSTEM_STATUS	status = CAMPMAN_STATUS_OK;
    MEMMAN_API_MemoryPoolHandle* CARMAN_MemPool = NULL;
	uint32_t i = 0U;

	ATM_LOG_FN_ENTRY();
	ATM_XJMP_GO_P(IsDynamicEnabled, true);
	IsDynamicEnabled = false;

	status  = CAMPMAN_MANAGER_ChangeEnableState(false);
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);	
	
	if (IsDpeRegisterd == true)
	{
		ATM_LOG_LOW_REPORT_0( "DPE Unregister notify function");
		status = DPE_RegisterNotifyFunc(NULL);
		ATM_XERR_CHECK_RAISE_P(status, DPE_STATUS_OK, status, CAMPMAN_STATUS_ERROR);	
		IsDpeRegisterd = false;
		DpeNotifer = DpeNotifyFirstTime; /* Change the handling function */
	}

	if (CampaignCarmanClient != CARMAN_HANDLE_INVALID)
	{
		ATM_LOG_LOW_REPORT_0( "CARMAN_Unregister is called");
		status = CARMAN_Unregister(CampaignCarmanClient);
		ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);	
		CampaignCarmanClient = CARMAN_HANDLE_INVALID;
	}

	if(MultipleCmpModuleProcessingEnabled)
	{
	
		for (i = 0U;i < (MaxNumOfCmpModulesSupported - 1U);i++)
		{
			if (MultiplecampaignCarmanClient[i] != CARMAN_HANDLE_INVALID)
			{
				status = CARMAN_Unregister(MultiplecampaignCarmanClient[i]);
				ATM_LOG_LOW_REPORT_1("CARMAN_Unregister returned: 0x%x", status);
				MultiplecampaignCarmanClient[i] = CARMAN_HANDLE_INVALID;
			}
		}
	}
	if (PromoCarmanClient != CARMAN_HANDLE_INVALID)
	{
		ATM_LOG_LOW_REPORT_0( "CARMAN_Unregister is called");
		status = CARMAN_Unregister(PromoCarmanClient);
		ATM_XERR_CHECK_RAISE_P(status, CARMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);	
		PromoCarmanClient = CARMAN_HANDLE_INVALID;
	}

	if (IsMplContentRegisterd == true)
	{
		ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_CONTENT_DisableAssetAcquisition is called");
		status = ATMLIB_MPL_CONTENT_DisableAssetAcquisition();
		ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CONTENT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
		IsMplContentRegisterd = false;
	}

	if (IsDailyCapMonitoringInitialized==true) 
	{
		status=CAMPMAN_DAILY_CAP_Term();
		ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
		IsDailyCapMonitoringInitialized=false;
	}

	if (IsDbFileOpen == true)
	{
		ATM_LOG_LOW_REPORT_0("Close the DB file");
		status = ATMLIB_MPL_CAT_CloseDbFile();	
		ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
		IsDbFileOpen = false;
	}

    /* Promo memory */
    /* release promo index table */
    if (Promo_Index_Table != NULL)
    {
        status = ATMLIB_OS_WL_GetMemPool(E_ATMLIB_COMP_ID_CAMPMAN, &CARMAN_MemPool);
        ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
    
        status = MEMMAN_API_FreeStaticP(CARMAN_MemPool, Promo_Index_Table);
        ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", CARMAN_STATUS_ERROR);
        Promo_Index_Table=NULL;
    }

	ATM_EXIT_POINT
	/*try to delete the db file in all cases*/
	ATM_LOG_LOW_REPORT_0("Delete the DB file");
	status = ATMLIB_MPL_CAT_DeleteDbFile();	
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
    ATMLIB_API_NotifyCampmanEnableStateCompleted(false);
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief  Open the db file. Should be called after the atmlib_mpl_content is ready.
    @return  CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS OpenDbFile(void)
/*---------------------------------------------------------------------------*/
{ /* TBD - Error handling */
	ATM_DEBUG_DEFINE_FUNC(OpenDbFile)
	bool			is_db_valid  = true;
	SYSTEM_STATUS	status;

	/*open db file*/
	ATM_LOG_LOW_REPORT_0("ATMLIB_MPL_CAT_OpenDbFile is called");
	ATM_XERR_CHECK_RAISE_P(IsDpeRegisterd, false, status, CAMPMAN_STATUS_ERROR); /* Do not open db if its open */
	status = ATMLIB_MPL_CAT_OpenDbFile();
    if (status !=ATMLIB_MPL_CAT_STATUS_OK)
    { 
        ATM_LOG_ERROR_0("DB file is corrupted");
        is_db_valid = false;
    }
	if (IsDbInitialized == false)
	{
		IsDbInitialized = true;
		ATM_LOG_LOW_REPORT_0("First time DB file Opend");
		/*if dirty boot has occured, need to check db consistency*/
		if ( (IsDirty == true) && (is_db_valid == true) )
		{
			(void)ATMLIB_MPL_CAT_CheckDbIntegrity(&is_db_valid);

			IsDirty = false;
		}

		if (is_db_valid == false)
		{
			ATM_LOG_LOW_REPORT_0("DB file is inconsistent, delete and recreate the db file");
			status = ATMLIB_MPL_CAT_CloseDbFile();	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
			status = ATMLIB_MPL_CAT_DeleteDbFile();	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
			status = ATMLIB_MPL_CAT_OpenDbFile();	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		}
		/*TBD - chack db version and Rool forword if needed
		else
		{
		will need to add version to tbl_db_ver.c
		}*/

	}

	status = SyncDbWithContent();
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

	IsDbFileOpen = true;

	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief  sync the database with the content (pcat and sbm (mpl content)).
    @return  CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/ 
static SYSTEM_STATUS SyncDbWithContent(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(SyncDbWithContent)
	ATMLIB_MPL_CONTENT_SESSION_HANDLE	session_handle = ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID;
	ATMLIB_CONTENT_ASSET_INFO			asset_info;
	SYSTEM_STATUS						status;
	SYSTEM_STATUS						temp_status;
	bool                                is_lock = false;

	ATM_LOG_LOW_REPORT_0("Start");
	/*set ref_counter -> 0 for all instances*/
	status = CAMPMAN_DB_UPDATER_InitializeInstancesRefCount(0U);
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

	/*set in_use -> 0 for all instances*/
	status = CAMPMAN_DB_UPDATER_InitializeInstancesInUse(); 
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

	/*start session for booking assets*/
	status = ATMLIB_MPL_CONTENT_StartSession(&session_handle, ASSET_ACQUISITION_TYPE_REQUEST);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	
	status = ATMLIB_MPL_CONTENT_XCATALOG_Lock();
	ATM_XERR_GO_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
	is_lock = true;

	/*get stored content from PCAT*/
	status = ATMLIB_MPL_CONTENT_SyncStart(); 
	ATM_XERR_GO_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);

	status = ATMLIB_MPL_CONTENT_SyncGetStoredContent(&asset_info);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	while (status != ATMLIB_MPL_CONTENT_STATUS_END_OF_LIST)
	{
		status = UpdateOrInsertInstance(&asset_info);
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
				
		/*book only non-recorded assets*/
		if (asset_info.asset_status == E_CONTENT_ASSET_STATUS_UNAVAILABLE)
		{
			status = ATMLIB_MPL_CONTENT_AssetRequest(session_handle, asset_info.instance_id);
			ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status); 
		}

		status = ATMLIB_MPL_CONTENT_SyncGetStoredContent(&asset_info);
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	} /*while loop*/
	
	status = ATMLIB_MPL_CONTENT_XCATALOG_UnLock();
	ATM_XERR_GO_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
	is_lock = false;

	status = CAMPMAN_DB_UPDATER_DeleteNotReferredInstances();
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
	
	ATM_EXIT_POINT
	if (session_handle != ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID)
	{	    
		temp_status = ATMLIB_MPL_CONTENT_EndSession(session_handle);	
		ATM_XDEBUG_CHECK_P(temp_status, ATMLIB_MPL_CONTENT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : CAMPMAN_STATUS_ERROR;
	}
	if(is_lock == true)
	{
		temp_status = ATMLIB_MPL_CONTENT_XCATALOG_UnLock();
		ATM_XDEBUG_CHECK_P(temp_status, ATMLIB_MPL_CONTENT_STATUS_OK);
	}

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Updates or inserts instance into database
    @param[in] asset_info 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS UpdateOrInsertInstance(const ATMLIB_CONTENT_ASSET_INFO * asset_info)
/*---------------------------------------------------------------------------*/
{	
	ATM_DEBUG_DEFINE_FUNC(UpdateOrInsertInstance)
	SYSTEM_STATUS status = ATM_STATUS_OK;
	bool is_updated = false;
	
	status = UpdateInstanceAndAvailability(asset_info, &is_updated);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	
	/*if instance does not exist in db - insert it in DB, and set encoding profile to illegal*/
	if (is_updated == false)
	{
		status = InsertInstanceAndAvailablity(asset_info);
		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	}

	ATM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief Inserts instance into database & sets availability status
    @param[in] asset_info 
    @param[out] is_updated 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS UpdateInstanceAndAvailability(const ATMLIB_CONTENT_ASSET_INFO *asset_info, bool *is_updated)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(UpdateInstanceAndAvailability)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	*is_updated = false;
	
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &hSelect);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 
										   E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, 
										   E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 
										   asset_info->instance_id);	
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &values);							
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetOperand(values, 
											E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT,  
											E_ATMLIB_MPL_CAT_OPERAND_INCREMENT);					
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(values,
										 E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, 
										 1U);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/*set availablity status*/
	status = ATMLIB_MPL_CAT_VlistSetLong(values,
										 E_ATMLIB_MPL_CAT_PROP_INST_AVAILABLE_STATUS, 
										 (uint32_t)asset_info->asset_status);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, 
								   hSelect, 
								   values);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );
	*is_updated = (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) ? false : true;

	ATM_EXIT_POINT
	if (hSelect != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	if (values != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_VlistFree(values);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Inserts instance into database & sets availability status
    @param[in] asset_info 
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS InsertInstanceAndAvailablity(const ATMLIB_CONTENT_ASSET_INFO * asset_info)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(InsertInstanceAndAvailablity)
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					status;
	SYSTEM_STATUS					status_temp;

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &values);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID,	asset_info->instance_id);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, 1U);	
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/*set availablity status*/
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_INST_AVAILABLE_STATUS, (uint32_t)asset_info->asset_status);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/* No need to set in_use, or encoding profile - since they have default values*/
	/* Note: Because encoding profile = 0 (default) it will not be in substitution until next manifest */
	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, values);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	ATM_EXIT_POINT
	if (values != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_VlistFree(values);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Updates instance to be available
    @param[in] instance_id 
 	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS UpdateInstanceAvailable(uint32_t ad_instance_id)
{
	ATM_DEBUG_DEFINE_FUNC(UpdateInstanceAvailable)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status = CAMPMAN_STATUS_OK;
	SYSTEM_STATUS					  status_temp;

	/*TBD - need to move the protection to where we handle the message */
	/*if campman is not in ready state - don't do anything*/
	if ((CurrentRunLevelState != E_ATM_RUN_LEVEL_REQUEST_STATE_PVR) && (CurrentRunLevelState != E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER))
	{
		ATM_LOG_LOW_REPORT_1("***** XJMP_GO_P: campman state %d not in PVR or Lowpower state", CurrentRunLevelState);
		GOTO_ATM_EXIT_LABEL;
	}

	ATM_LOG_LOW_REPORT_1("Got notification that instance_id:[%u] is now available", ad_instance_id);

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &hSelect);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,
										   E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, 
										   E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 
										   ad_instance_id);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &values);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/*set availablity status*/
	status = ATMLIB_MPL_CAT_VlistSetLong(values,
										 E_ATMLIB_MPL_CAT_PROP_INST_AVAILABLE_STATUS, 
										 (uint32_t)E_CONTENT_ASSET_STATUS_AVAILABLE);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, 
								   hSelect, 
								   values);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));

	ATM_EXIT_POINT
	if (hSelect != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	if (values != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_VlistFree(values);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	if (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
	{
		ATM_LOG_ERROR_1("Oops! Instance_id:[%u] NOT found.", ad_instance_id);
	}
	if (status == ATM_STATUS_NOT_READY)
	{
		ATM_LOG_ERROR_0("Campman module is NOT ready");
	}

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief Deletes instance from content  (via MPL)
    @param[in] instance_id 
 	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS DeleteInstanceContent(uint32_t ad_instance_id)
{
	SYSTEM_STATUS status;
	
	status = ATMLIB_MPL_CONTENT_DeleteAsset(ad_instance_id);
	
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief Updates 'in_use' counter

    @param[in] ad_instance_id			ad instance id 
    @param[in] increment_in_use 		if true - increment by one, else - decrement
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS UpdateInUseCounter(uint32_t ad_instance_id, bool increment_in_use)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(UpdateInUseCounter)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &hSelect);						ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, ad_instance_id);	
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &values);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	if(increment_in_use == true)
	{
		status = ATMLIB_MPL_CAT_VlistSetOperand(values, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT,  E_ATMLIB_MPL_CAT_OPERAND_INCREMENT);					
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	}
	else
	{
		status = ATMLIB_MPL_CAT_VlistSetOperand(values, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT,  E_ATMLIB_MPL_CAT_OPERAND_DECREMENT);					
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	}
	
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT, 1U);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, 
								   hSelect, 
								   values);
								   
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );
	
	ATM_EXIT_POINT
	if (hSelect != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	if (values != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_VlistFree(values);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	if (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
	{
		ATM_LOG_ERROR_1("Did not find ad_instance_id:[%u]", ad_instance_id);
	}		
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : status;
	return (status);
}


/* Logging campaigns going over cap values due to playback */
static SYSTEM_STATUS LogCampaignsOverCap(uint32_t campaign_id)
{
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE SelectCampaignsByID = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	uint32_t	max_impressions;
	uint32_t	used_impressions;
	uint32_t	max_impressions_in_time_period;
	uint32_t	used_daily_impressions;
	SYSTEM_STATUS status;
	SYSTEM_STATUS status_temp;

	ATM_DEBUG_DEFINE_FUNC(LogCampaignsOverCap);

	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);												ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS);				ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_CMP_CAMPAIGN_ID);			ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &SelectCampaignsByID);											ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_JOIN_ADS_CAI_INST);		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_ADS_CAMPAIGN);				ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN, &select_handle);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, 
						E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, SelectCampaignsByID, select_handle, &results);
	ATM_XERR_CHECK_RAISE_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND, status, CAMPMAN_STATUS_NOT_FOUND);
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

	/* Get the campaign limitations info */
	status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_MAX_IMPRESSIONS,				&max_impressions);		ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS,		&used_impressions);		ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_FREQUENCY_CAP,				&max_impressions_in_time_period);	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP,&used_daily_impressions);	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
       if((max_impressions != UNLIMITED_MAX_IMPRESSIONS ) && (used_impressions > max_impressions))
	{
	    ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_OVER_HOUSEHOLD_CAP_PLAYBACK(used_impressions -max_impressions);
	}

	if((max_impressions_in_time_period != UNLIMITED_DAILY_IMPRESSIONS) && (used_daily_impressions > max_impressions_in_time_period))
	{
	   ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_OVER_DAILY_CAP_PLAYBACK(used_daily_impressions -max_impressions_in_time_period);
	}

	ATM_EXIT_POINT

	if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
		ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	}

	status = ATMLIB_MPL_CAT_FreeView(SelectCampaignsByID);
	ATM_LOG_LOW_REPORT_1("ATMLIB_MPL_CAT_FreeView ViewCampaignsByID status = %d", status); 

	if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : ATM_STATUS_ERROR;
	}

	if (results != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_SResultsFree(results);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : ATM_STATUS_ERROR;
	}
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);

}



/*---------------------------------------------------------------------------*/
/** @brief Updates ad impressions: E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS,
E_ATMLIB_MPL_CAT_PROP_CMP_LAST_IMPRESSION_DATE, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP

    @param[in] camp_id			campaign id 
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS UpdateAdImpressions(uint32_t camp_id)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(UpdateAdImpressions)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;
	SYSTEMTIME_CLOCK_CALENDAR		clockcalendar;
	char str_date[64];

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN, &hSelect);						ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, camp_id);	
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &values);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetOperand(values, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS,  E_ATMLIB_MPL_CAT_OPERAND_INCREMENT);					
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS, 1U);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetOperand(values, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP,  E_ATMLIB_MPL_CAT_OPERAND_INCREMENT);					
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP, 1U);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_IMPRESSION_DATE, last_viewed_ad.start_viewing_time);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, 
								   hSelect, 
								   values);

	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );

	ATM_LOG_MIL_DYNAMIC_DAILY_CAP_UPDATE(camp_id,(-1));
	ATM_LOG_MIL_DYNAMIC_HOUSEHOLD_CAP_UPDATE(camp_id,(-1));

	status_temp = SYSTEMTIME_ConvertTimeDateToClockCalendar(last_viewed_ad.start_viewing_time, &clockcalendar);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status_temp), status_temp, CAMPMAN_STATUS_ERROR);
	(void)snprintf(str_date, 64U, "%02u/%02u/%04u %02u:%02u:%02u", clockcalendar.day, clockcalendar.month, clockcalendar.year, clockcalendar.hour, clockcalendar.minute, clockcalendar.second);

	ATM_LOG_MIL_DYNAMIC_HOUSEHOLD_SPACING_UPDATE(camp_id, str_date);

	ATM_EXIT_POINT
	
	if (hSelect != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	if (values != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_VlistFree(values);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	if (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
	{
		ATM_LOG_ERROR_1("Did not find camp_id:[%d]", camp_id);
	}		
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : status;
	return (status);
}


/*---------------------------------------------------------------------------*/
/** @brief Updates asset impression count: E_ATMLIB_MPL_CAT_PROP_ADS_NUMBER_OF_USED_IMPRESSIONS,

    @param[in] camp_id			campaign id 
    @param[in] ad_id			nds content id 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS UpdateAssetImpressions(uint32_t camp_id, uint32_t ad_id, bool asset_impression_flag)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(UpdateAssetImpressions)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEM_STATUS					  status;
    SYSTEM_STATUS					  status_temp;

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ADS_ADS, &hSelect);						
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, camp_id);	
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, ad_id);	
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, &values);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    if(!asset_impression_flag)
    {
        status = ATMLIB_MPL_CAT_VlistSetOperand(values, E_ATMLIB_MPL_CAT_PROP_ADS_NUM_USED_IMPRESSIONS,  E_ATMLIB_MPL_CAT_OPERAND_INCREMENT);					
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
        status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_ADS_NUM_USED_IMPRESSIONS, 1U);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    }
    else
    {        
        status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_ADS_NUM_USED_IMPRESSIONS, 1U);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);     
    }
    status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
                                   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, 
                                   hSelect, 
                                   values);

    ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );

    ATM_EXIT_POINT

    if (hSelect != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
    	status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
    	ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
    	status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (values != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
    	status_temp = ATMLIB_MPL_CAT_VlistFree(values);
    	ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
    	status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
    {
    	ATM_LOG_ERROR_2("Did not find camp_id and ad_id:[%d] [%d]", camp_id,ad_id);
    }		
    status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : status;
    return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Updates last played ad id: E_ATMLIB_MPL_CAT_PROP_CMP_LAST_PLAYED_AD_ID,

    @param[in] camp_id			campaign id 
    @param[in] ad_instance_id	instance id 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS UpdateLastPlayedAdIdAndAdOrder(uint32_t camp_id,uint32_t ad_instance_id,int32_t last_played_ad_order)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(UpdateLastPlayedAdIdAndAdOrder)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEM_STATUS					  status;
    SYSTEM_STATUS					  status_temp;

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_COPY_ROTATION, &hSelect);						
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, camp_id);	
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_CMP_IS_COPY_ROTATION_CAMPAIGN, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,(uint32_t)true);	
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &values);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_PLAYED_AD_ID, ad_instance_id);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_PLAYED_AD_ORDER, last_played_ad_order);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
                                   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, 
                                   hSelect, 
                                   values);

    ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );

    ATM_EXIT_POINT

    if (hSelect != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
    	status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
    	ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
    	status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (values != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
    	status_temp = ATMLIB_MPL_CAT_VlistFree(values);
    	ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
    	status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
    {
    	ATM_LOG_ERROR_2("Did not find camp_id and ad_instance_id:[%u]", camp_id, ad_instance_id);
    }		
    status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : status;
    return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief Retreive the Last selected Ad Order value: E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER,
    @param[in] camp_id			campaign id 
    @param[in] ad_id			nds content id 
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS GetSelectedAdRotationOrder(uint32_t camp_id, uint32_t ad_id,int32_t *last_played_ad_order, bool *asset_impression_flag)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(GetSelectedAdRotationOrder)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEM_STATUS                     status;
    SYSTEM_STATUS                     status_temp;
    ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE   view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_HANDLE        view = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_SELECT_RESULTS     select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
    uint8_t last_played_ad_order_value;
    uint32_t num_used_ad_impressions = 0U;
    uint32_t maximum_ad_impressions  = 0U;
    
    ATM_LOG_LOW_REPORT_2("GetSelectedAdRotationOrder campaign id = %d, ad_id =%d",camp_id,ad_id);

    /* Create view on Ads Table*/
    status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);										
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_ADS);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_NewView(view_spec, &view);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ADS_ADS, &hSelect);						
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, camp_id);	
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, ad_id);	
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,view,hSelect,&select_results);
    ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    if (status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
    {
        status = ATMLIB_MPL_CAT_SResultsGetChar(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER, &last_played_ad_order_value);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_NUM_USED_IMPRESSIONS, &num_used_ad_impressions);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_MAX_IMPRESSIONS, &maximum_ad_impressions);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        *last_played_ad_order = (int32_t)last_played_ad_order_value;

        ATM_LOG_LOW_REPORT_2("num_used_ad_impressions =%d, maximum_ad_impressions = %d",num_used_ad_impressions,maximum_ad_impressions);

        if(num_used_ad_impressions >= maximum_ad_impressions)
        {
            *asset_impression_flag = true;
        }
        ATM_LOG_LOW_REPORT_2("GetSelectedAdRotationOrder ad order value =%d, impressions_shown_flag = %d",*last_played_ad_order,*asset_impression_flag);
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
    if (hSelect != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : ATM_STATUS_ERROR;
    }
    if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_SResultsFree(select_results);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : ATM_STATUS_ERROR;
    }

    status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
    return (status);

}

/*---------------------------------------------------------------------------*/
/** @brief Handles 'in_use' update message - increments in_use counter
	@param[in] ad_instance_id	 
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS HandleNotifyAdInstanceInUse(uint32_t ad_instance_id)
/*---------------------------------------------------------------------------*/
{
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	
	status = UpdateInUseCounter(ad_instance_id, true);
			
	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief Handles 'in_use' update message - decrements in_use counter
	@param[in] ad_instance_id	 
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS HandleNotifyAdInstanceNotInUse(uint32_t ad_instance_id)
/*---------------------------------------------------------------------------*/
{	
	ATM_DEBUG_DEFINE_FUNC(HandleNotifyAdInstanceNotInUse)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	bool is_deleted = false;
	bool is_processing_manifest = false;
	ATMLIB_MPL_CONTENT_SESSION_HANDLE asset_acquisition_cancel_session = ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID;
	
	status = UpdateInUseCounter(ad_instance_id, false);
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
	
	/*do not delete  ad_instance during processing of campaign, it will get deleted at the end of the campaign manifest process */
	is_processing_manifest = CAMPMAN_MANAGER_IsProcessingCampaign();
	ATM_XJMP_GO_P(is_processing_manifest, false);
	ATM_LOG_LOW_REPORT_1("not in campaign manifest processing, check if ad_instance_id:[%u] can be deleted", ad_instance_id);
		
	status = DeleteNotInUseInstance(ad_instance_id, &is_deleted);
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
	
	if (is_deleted == true)
	{
		ATM_LOG_LOW_REPORT_1("Ad instance deleted from CMP DB. Cancelling acquisition for ad_instance_id:[%d]", ad_instance_id);
	
		status = ATMLIB_MPL_CONTENT_StartSession(&asset_acquisition_cancel_session, ASSET_ACQUISITION_TYPE_CANCEL);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
		
		status = ATMLIB_MPL_CONTENT_CancelAssetRequest(asset_acquisition_cancel_session, ad_instance_id);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);

		status = ATMLIB_MPL_CONTENT_EndSession(asset_acquisition_cancel_session);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
	}
		
	ATM_EXIT_POINT	
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : status;
	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief Handles 'in_use' update message - decrements in_use counter
	@param[in] ad_instance_id	 
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static void HandlePlaybackReport(const ATMLIB_MSG *msg)
/*---------------------------------------------------------------------------*/
{	
	ATM_DEBUG_DEFINE_FUNC(HandlePlaybackReport)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	int size;
	
	size = CYCLIC_SIZE(FirstReportedAd, LastReportedAd);
	ATM_LOG_LOW_REPORT_3("FirstReportedAd:%d, LastReportedAd:%d, size:%d ", FirstReportedAd, LastReportedAd, size);
	ATM_ASSERT(size>0);
	ATM_XERR_CHECK_RAISE(size>0, status, CAMPMAN_STATUS_INVALID_PARAMS);

	if (ReportedAdsBuff[FirstReportedAd].asset_type == ATM_COMMON_ASSET_TYPE_SA)
	{
		/* calculate impressions */
		switch(ReportedAdsBuff[FirstReportedAd].viewing_event_type) 
		{
		case E_ATM_COMMON_VIEWING_EVENT_TYPE_START:
			if (IsDynamicEnabled == true)
			{
				status = CalcImpressionOnAdPlaybackStart(&ReportedAdsBuff[FirstReportedAd]);
				ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			}
			else
			{
				ATM_LOG_WARNING_0("Dynamic Disabled - Impression Alarm Not Set");
			}
			break;
		case E_ATM_COMMON_VIEWING_EVENT_TYPE_STOP:
		case E_ATM_COMMON_VIEWING_EVENT_TYPE_EXCEPTION:
		case E_ATM_COMMON_VIEWING_EVENT_TYPE_SPEED_CHANGE:
			status = HandleAdPlaybackStop(&ReportedAdsBuff[FirstReportedAd]);
			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
			break;
		default:
			break;
		}
	}

	/* Report to AMS(UAM) all Main and SA Event Types */
	status = ReportAssetViewingEvent(&ReportedAdsBuff[FirstReportedAd]);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
		
	ATM_EXIT_POINT	
	
	FirstReportedAd = CYCLIC_INCREMENT(FirstReportedAd);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_1("HandlePlaybackReport failed status = 0x%x", status);
	}
	return;
	
}
static SYSTEM_STATUS ReportAssetViewingEvent (const CAMPMAN_ASSET_REPORT_INFO *ad_report_info)
{
	ATM_DEBUG_DEFINE_FUNC(ReportAssetViewingEvent)
	SYSTEM_STATUS status;
	uint32_t offsetLow;
	ATMLIB_MPL_REPORT_ASSET_INFO ad_mpl_report_info;
    uint16_t operatorSignaling = 0u;

	/* report to UAM about Viewing Event (Start/Stop/Speed Change - Main/SA - Live/Playback) */
	ad_mpl_report_info.assetType = ad_report_info->asset_type;
	ad_mpl_report_info.viewingEventType = ad_report_info->viewing_event_type;
	ad_mpl_report_info.reportSessionType = ad_report_info->report_session_type;
	/* convert offset in milli to offset in seconds and make it short */
	offsetLow = (xint64_t_low(&(ad_report_info->playback_info.offset)))/MILLI_IN_SECONDS;
	ad_mpl_report_info.nAssetStartOffset = (uint16_t)offsetLow;
	ad_mpl_report_info.nSpeed = ad_report_info->playback_info.speed;

	ATM_LOG_LOW_REPORT_3("Calling ATMLIB_MPL_REPORT_NotifyAssetState.  Asset = %d Event=%d Session=%d",
		ad_mpl_report_info.assetType,
		ad_mpl_report_info.viewingEventType,
		ad_mpl_report_info.reportSessionType);

	ATM_LOG_LOW_REPORT_1("Source Locator of the current Adsmart service:%x ",ad_report_info->ad_info.source_locator);

	if (ad_report_info->asset_type == ATM_COMMON_ASSET_TYPE_SA)
	{
		ad_mpl_report_info.nAvailID = ad_report_info->ad_info.avail_id;
		ad_mpl_report_info.nCampaignID = ad_report_info->ad_info.campaign_id;
		ad_mpl_report_info.nAdInstanceID = ad_report_info->ad_info.ad_instance_id;
		ad_mpl_report_info.nSourceLocator= ad_report_info->ad_info.source_locator;
        if (IsDynamicEnabled){
        /* get operator signalng from campain db to pass to uam */
        status = CAMPMAN_SEARCH_GetCampaignOperatorSignaling(ad_report_info->ad_info.campaign_id,&operatorSignaling);
        ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
        }
        ad_mpl_report_info.nOperatorSignaling = operatorSignaling;

		ATM_LOG_LOW_REPORT_6("nAvailID=%u CampID=%u nAdInstID=%u nAssetStartOffset=%d operatorSignaling=%d src:%d",
			ad_mpl_report_info.nAvailID,
			ad_mpl_report_info.nCampaignID,
			ad_mpl_report_info.nAdInstanceID,
			ad_mpl_report_info.nAssetStartOffset,
 	              ad_mpl_report_info.nOperatorSignaling,
 	              ad_mpl_report_info.nSourceLocator);
	}

	status=ATMLIB_MPL_REPORT_NotifyAssetState(&ad_mpl_report_info);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	ATM_EXIT_POINT

	return status;

}

static SYSTEM_STATUS CalcImpressionOnAdPlaybackStart(const CAMPMAN_ASSET_REPORT_INFO *ad_report_info)
{
	ATM_DEBUG_DEFINE_FUNC(CalcImpressionOnAdPlaybackStart)
	SYSTEM_STATUS status=CAMPMAN_STATUS_OK;
    SYSTEMTIME_TIMEDATE system_time = SYSTEMTIME_TIMEDATE_INVALID;
	SYSTEMTIME_TIMEDATE new_alarm_time;
	SYSTEMALARM_ALARM_INFO    alarm_info;
	uint32_t avail_count = 0;
	USER_INFO *data=NULL;
    errno_t rc;

	replay_rotation_instance = false;

	/* cancel the impression update alarm if not already canceled */
	(void)SYSTEMALARM_Cancel(impression_update_alarm_handle);

	ATM_XERR_CHECK_RAISE((ad_report_info!=NULL), status, CAMPMAN_STATUS_ERROR);

	ATM_LOG_LOW_REPORT_2("Session type = %d  and speed:%d",
								ad_report_info->report_session_type,
								ad_report_info->playback_info.speed);
	/* if offset is 0 and normal speed, save this ad */
	if ((IS_ZERO(&ad_report_info->playback_info.offset)) &&
		(ad_report_info->playback_info.speed==NormalSpeed)) 
	{
	       /*This part of code is added to make sure in recording playback replay for a content copy rotation asset impression won't get updated*/
		 /*We are storing the avail id in playback to an array and if avail id comes first time we will store it in same array and copy rotation impression will be updated*/
		 if (ad_report_info->report_session_type == ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK)
		{
		
			if(spot_count == 0U)
			{
				avail_array[spot_count] = ad_report_info->ad_info.avail_id;
				spot_count++;
				ATM_LOG_LOW_REPORT_2("First play for this avail= %d spot count = %d",ad_report_info->ad_info.avail_id,spot_count);
			}
			else
			{
				for(avail_count = 0;avail_count < spot_count;avail_count++)
				{
					if (ad_report_info->ad_info.avail_id == avail_array[avail_count])
					{		  
						ATM_LOG_LOW_REPORT_2("Matching availd id found in array=%d spot count =%d",ad_report_info->ad_info.avail_id,spot_count);
						replay_rotation_instance = true;
						break;
					}
				}
				if(replay_rotation_instance ==false)
				{
					avail_array[spot_count] = ad_report_info->ad_info.avail_id;
					spot_count++;
					ATM_LOG_LOW_REPORT_2("Fisrt play for this avail=%d spot count =%d",ad_report_info->ad_info.avail_id,spot_count);
				}
			}
		}
        rc = memcpy_s((void *)&last_viewed_ad.ad_info, sizeof(ATM_COMMON_AD_INFO),(void *)&ad_report_info->ad_info,sizeof(ATM_COMMON_AD_INFO));
        ATM_XERR_GO(rc == EOK);
		status = SYSTEMTIME_GetTime(&system_time);
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);
		last_viewed_ad.start_viewing_time=system_time;
		last_viewed_ad.is_set=true;
		
		/* set alarm in MinImpressionTime sec. to update impression */
		new_alarm_time=system_time;
		status=SYSTEMTIME_AddSeconds(&new_alarm_time, MinImpressionTime);
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);
		ATM_LOG_LOW_REPORT_2("Setting impression update alarm for camp_id=%u to new_alarm_time=%d",
			ad_report_info->ad_info.campaign_id,new_alarm_time);

		/*Send the campaign id for updating the impression in DB and report session type to free the copy rotation buffer only for live session*/
		pUserInfoAllocator=MEMMAN_API_CreateAllocatorP(ATMLIB_GetMemPool(),( (uint32_t)sizeof(USER_INFO) ),1U, 0U);
		data = (USER_INFO*)MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pUserInfoAllocator);
		ATM_XERR_CHECK_RAISE(data != NULL, status, ATM_STATUS_ERROR);
		data->campaign_id=ad_report_info->ad_info.campaign_id;
		data->report_session_type=ad_report_info->report_session_type;

		alarm_info.alarm_data.abs_info.callback = ImpressionUpdateAlarmCallback;
		alarm_info.alarm_data.abs_info.timeout = new_alarm_time;
		alarm_info.alarm_data.abs_info.user_data = (SYSTEMALARM_API_TAG)data;
		alarm_info.is_absolute = true;
		status = SYSTEMALARM_Set(&alarm_info, &impression_update_alarm_handle);
		ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);
	}
	else
	{
		last_viewed_ad.is_set=false;
        rc = memset_s(&last_viewed_ad,sizeof(CAMPMAN_AD_VIEWED_INFO),0,sizeof(CAMPMAN_AD_VIEWED_INFO));
        ATM_XERR_GO(rc == EOK);
	}

	ATM_EXIT_POINT	

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;

	return status;

}
/* this callback is called when MinImpressionTime seconds passed since playback start report */
static void ImpressionUpdateAlarmCallback(SYSTEMALARM_ALARM_HANDLE handle,SYSTEMALARM_API_TAG user_data_handle)
{
	ATM_DEBUG_DEFINE_FUNC(ImpressionUpdateAlarmCallback)

	SYSTEM_STATUS status;
	ATMLIB_MSG msg = {0};

	if (IsDynamicEnabled == true)
	{
		msg.msg_class = E_CAMPMAN_MSG_CLASS_IMPRESSION_UPDATE; 
		msg.type = E_CAMPMAN_MSG_TYPE_PLAYBACK_REPORT_IMPRESSION_UPDATE; 
		msg.info.vfp[0]=(void*)user_data_handle;
		status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);
		ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);
	}
	else
	{
		ATM_LOG_WARNING_0("Dynamic Disabled - Impression is not updated");
	}
	return;

}

static SYSTEM_STATUS CalcImpressionOnAdPlaybackMinTimePass(uint32_t camp_id)
{
	ATM_DEBUG_DEFINE_FUNC(CalcImpressionOnAdPlaybackMinTimePass)
		
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	
	ATM_LOG_LOW_REPORT_1("Updating impression for camp_id=%u",camp_id);
	status=UpdateAdImpressions(camp_id);
	ATM_LOG_LOW_REPORT_1("UpdateAdImpressions returned status=0x%x",status);
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	status=LogCampaignsOverCap(camp_id);
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;

	return status;

}
/* This function is used to update used impression and last played ad instance id on playback start */
static SYSTEM_STATUS UpdateImpressionAndAdInstanceIdOnPlaybackStart(uint32_t camp_id)
{
    ATM_DEBUG_DEFINE_FUNC(UpdateImpressionAndAdInstanceIdOnPlaybackStart)
    	
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
    uint32_t ad_id = last_viewed_ad.ad_info.ad_id;
    uint32_t ad_instance_id = last_viewed_ad.ad_info.ad_instance_id;
    int32_t last_played_ad_order = -1;
    bool asset_impression_flag = false;

    ATM_LOG_LOW_REPORT_3("Updating impression for camp_id = %u and ad_id=%u, ad_instance_id = %u",camp_id,ad_id,ad_instance_id);

    /* This function will increment the number of used impression property of last played asset in Ads table*/
    status= GetSelectedAdRotationOrder(camp_id,ad_id,&last_played_ad_order,&asset_impression_flag);
    ATM_LOG_LOW_REPORT_1("UpdateAssetImpressions returned status=0x%x",status);

    /* This function will increment the number of used impression property of last played asset in Ads table*/
    status=UpdateAssetImpressions(camp_id,ad_id,asset_impression_flag);
    ATM_LOG_LOW_REPORT_1("UpdateAssetImpressions returned status=0x%x",status);

    /* This function will set the last played ad id of last played asset in Camp table*/
    status=UpdateLastPlayedAdIdAndAdOrder(camp_id,ad_instance_id,last_played_ad_order);
    ATM_LOG_LOW_REPORT_1("UpdateAdInstanceIdAndAdOrder returned status=0x%x",status);

    status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;

    return status;

}
static SYSTEM_STATUS HandleAdPlaybackStop(const CAMPMAN_ASSET_REPORT_INFO *ad_report_info)
{
	ATM_DEBUG_DEFINE_FUNC(HandleAdPlaybackStop)
	SYSTEM_STATUS status=CAMPMAN_STATUS_OK;
    errno_t rc;

	ATM_XERR_CHECK_RAISE((ad_report_info!=NULL), status, CAMPMAN_STATUS_ERROR);

	/* cancel the impression update alarm if not already canceled */
	(void)SYSTEMALARM_Cancel(impression_update_alarm_handle);

	/* if this ad was saved */
	if ((last_viewed_ad.is_set) 
		&& (last_viewed_ad.ad_info.campaign_id==ad_report_info->ad_info.campaign_id)
		&& (last_viewed_ad.ad_info.ad_instance_id==ad_report_info->ad_info.ad_instance_id)
		&& (last_viewed_ad.ad_info.ad_id==ad_report_info->ad_info.ad_id)
		&& (last_viewed_ad.ad_info.avail_id==ad_report_info->ad_info.avail_id)) 
	{
		last_viewed_ad.is_set=false;
        rc = memset_s(&last_viewed_ad, sizeof(CAMPMAN_AD_VIEWED_INFO),0,sizeof(CAMPMAN_AD_VIEWED_INFO));
        ATM_XERR_GO(rc == EOK);
	}

	ATM_EXIT_POINT	

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;

	return status;

}

/*---------------------------------------------------------------------------*/
/** @brief Deletes instance if in_use == 0 && ref_counter == 0
	@param[in] ad_instance_id	 
	@param[out] is_deleted	 
	@return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS DeleteNotInUseInstance(uint32_t ad_instance_id, bool * is_deleted)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(DeleteNotInUseInstance)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	*is_deleted = false;
	
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, ad_instance_id);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/*remove instances only if ref_counter == 0*/
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 0U);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/*remove instances only if they are NOT 'in_use'*/
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 0U);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, 
								   ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, 
								   select_handle);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));
	*is_deleted = (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) ? false : true;
	
	if(*is_deleted)
	{
	    /*delete instances from PCAT*/
	    status = ATMLIB_MPL_CONTENT_DeleteAsset(ad_instance_id);
	    ATM_XERR_GO((SYSTEM_STATUS_IS_OK(status)));
	}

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
/** @brief 
    @return None
*/
static void DpeNotifyFirstTime(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(DpeNotifyFirstTime)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	ATM_LOG_FN_ENTRY();
	msg.msg_class = E_CAMPMAN_MSG_CLASS_SYNC_BOOT; 
	msg.type = E_CAMPMAN_MSG_TYPE_SYNC_BOOT_PROFILE_AVAILABLE; 
	status = CAMPMAN_SendMessage(&msg);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return None
*/
static void DpeNotifyHandleEvent(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(DpeNotifyHandleEvent)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	ATM_LOG_FN_ENTRY();
	msg.msg_class = E_CAMPMAN_MSG_CLASS_MANAGER;
	msg.type = E_CAMPMAN_MSG_TYPE_MANAGER_NEW_PROFILE;
	status = CAMPMAN_SendMessage(&msg);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return None
*/
static void HandleDiskStateChangeMessage(const ATMLIB_MSG *msg)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(HandleDiskStateChangeMessage)
	SYSTEM_STATUS status;
	ATMLIB_MPL_DISK_MAN_STATE disk_state;
	
	disk_state = (ATMLIB_MPL_DISK_MAN_STATE)msg->info.l[0];
	status  = CAMPMAN_DAILY_CAP_DiskStateChange(disk_state);
	ATM_LOG_LOW_REPORT_1("CAMPMAN_DAILY_CAP_DiskStateChange status: %d", status);
}
/*---------------------------------------------------------------------------*/
/** @brief 
    @return None
*/
static void ReadConfigFileValues(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(ReadConfigFileValues)
	SYSTEM_STATUS		  status = ATM_STATUS_OK;
	SYSTEMCONFIG_HANDLE	  file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	ATM_LOG_LOW_REPORT_0("start open file");

	/* read values from config */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);	


	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
										  CAMPMAN_CONFIG_FILE_SECTION_NAME, 
										  "MIN_IMPRESSION_TIME",
										  (uint32_t*)&MinImpressionTime);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MIN_IMPRESSION_TIME from config, using default ");
		MinImpressionTime = DEFAULT_MIN_IMPRESSION_TIME;
	}

	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
										  CAMPMAN_CONFIG_FILE_SECTION_NAME, 
										  "NORMAL_SPEED",
										  (uint32_t*)&NormalSpeed);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read NORMAL_SPEED from config, using default ");
		NormalSpeed = DEFAULT_NORMAL_SPEED;
	}


	status = SYSTEMCONFIG_GetBooleanValue(file_handle,
												  CAMPMAN_CONFIG_FILE_SECTION_NAME, 
												  "ENABLE_LIVE_CAMPAIGN_PROCESSING",
												  &LiveCampaignProcessingEnabled);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_ERROR_0("failed to read ENABLE_LIVE_CAMPAIGN_PROCESSING from config, using default ");
			LiveCampaignProcessingEnabled = DEFAULT_LIVE_CAMPAIGN_PROCESSING_ENABLED;
		}


	status = SYSTEMCONFIG_GetBooleanValue(file_handle,
											  CAMPMAN_CONFIG_FILE_SECTION_NAME, 
											  "CAMPAIGN_RECOVERY_FEATURE_ENABLED",
											  &CampaignRecoveryEnabled);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read CAMPAIGN_RECOVERY_FEATURE_ENABLED from config, using default ");
		CampaignRecoveryEnabled = DEFAULT_CAMPAIGN_RECOVERY_FEATURE_ENABLED;
	}

	ATM_LOG_LOW_REPORT_1("Campaign recovery feature enabled:%d",CampaignRecoveryEnabled);

	if (CampaignRecoveryEnabled == true)
	{
		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
												  CAMPMAN_CONFIG_FILE_SECTION_NAME, 
												  "CAMPAIGN_RECOVERABLE_PERIOD",
												  &CampaignRecoverablePeriod);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_ERROR_0("failed to read CAMPAIGN_RECOVERABLE_PERIOD from config, using default ");
			CampaignRecoverablePeriod = DEFAULT_CAMPAIGN_RECOVERABLE_PERIOD;
		}

		status = SYSTEMCONFIG_GetIntegerValue(file_handle,
											  CAMPMAN_CONFIG_FILE_SECTION_NAME, 
											  "MAX_RECOVERY_CAMPAIGNS",
											  &MaxRecoveryCampaigns);
		if (!SYSTEM_STATUS_IS_OK(status))
		{
			ATM_LOG_ERROR_0("failed to read CAMPAIGN_RECOVERABLE_PERIOD from config, using default ");
			MaxRecoveryCampaigns = DEFAULT_MAX_RECOVERY_CAMPAIGNS;
		}
	}

	/* PROMOS */
	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
										  CAMPMAN_CONFIG_FILE_SECTION_NAME, 
										  "MAX_PROMO_IDS",
										  &MaxPromoIds);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_PROMO_IDS from config, using default ");
		MaxPromoIds = DEFAULT_MAX_PROMO_IDS;
	}

	ATM_LOG_LOW_REPORT_1("Max promo IDs:%d",MaxPromoIds);
	/*Adsmart L4 Copy rotation child campaign feature enable configuration*/
	status = SYSTEMCONFIG_GetBooleanValue(file_handle,
										  CAMPMAN_CONFIG_FILE_SECTION_NAME, 
										  "COPYROTATION_CHILDCAMP_FEATURE_ENABLED",
										  &copyrotationchildcampaignfeatureenabled);

	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read COPYROTATION_CHILDCAMP_FEATURE_ENABLED from config, using default ");
		copyrotationchildcampaignfeatureenabled = DEFAULT_COPYROTATION_CHILDCAMP_FEATURE_ENABLED;
	}

	ATM_LOG_LOW_REPORT_1("Copy rotation child campaign feature enabled:%d",copyrotationchildcampaignfeatureenabled);
	/* read Multiple Module campaign processing enabling value from Config file*/
	status = SYSTEMCONFIG_GetBooleanValue(file_handle,
										  CAMPMAN_CONFIG_FILE_SECTION_NAME, 
										  "ENABLE_MULTIPLE_MODULE_CAMPAIGN_PROCESSING",
										  &MultipleCmpModuleProcessingEnabled);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read ENABLE_MULTIPLE_MODULE_CAMPAIGN_PROCESSING from config, using default ");
		MultipleCmpModuleProcessingEnabled = DEFAULT_MULTIPLE_CMP_MODULE_PROCESSING_ENABLED;
	}
	/* Read Number of Multiple Modules value from Config file*/
	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
										  CARMAN_CONFIG_SECTION_NAME, 
										  "MAX_NUM_OF_CAMPAIGN_MODULES_SUPPORTED",
										  &MaxNumOfCmpModulesSupported);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_NUM_OF_CAMPAIGN_MODULES_SUPPORTED from config, using default ");
		MaxNumOfCmpModulesSupported = DEFAULT_MAX_CMP_MODULES_SUPPORTED;
	}

	ATM_LOG_LOW_REPORT_1("MAX_NUM_OF_CAMPAIGN_MODULES_SUPPORTED:%d",MaxNumOfCmpModulesSupported);

	ATM_EXIT_POINT
	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
        (void)SYSTEMCONFIG_CloseFile(file_handle);
	}
	return;
}

/*****************************************************************************/
/***********************	Callbacks functions	  	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] hCollectionsSet 
    @return None
*/

static void CAMPMAN_Listener(CARMAN_DESCRIPTOR_HANDLE hCollectionsSet)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_Listener)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	ATM_LOG_FN_ENTRY();
	msg.msg_class = E_CAMPMAN_MSG_CLASS_MANAGER;
	msg.type = E_CAMPMAN_MSG_TYPE_MANAGER_NEW_MANIFEST;
	msg.info.l[0] = hCollectionsSet;

	status = CAMPMAN_SendMessage(&msg);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] hCollectionsSet 
    @return None
*/
static void CAMPMAN_PromoListener(CARMAN_DESCRIPTOR_HANDLE hCollectionsSet)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_PromoLitener)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	ATM_LOG_FN_ENTRY();
	msg.msg_class = E_CAMPMAN_MSG_CLASS_MANAGER;
	msg.type = E_CAMPMAN_MSG_TYPE_MANAGER_NEW_PROMO_MODULE;
	msg.info.l[0] = hCollectionsSet;

	status = CAMPMAN_SendMessage(&msg);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
/** @brief function is used to notify the new module
    @param[in] hCollectionsSet 
    @return None
*/
static void CAMPMAN_MutlipleModuleListener(CARMAN_DESCRIPTOR_HANDLE hCollectionsSet)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_MutlipleModuleListener)
	SYSTEM_STATUS status;
	ATMLIB_MSG	  msg;

	ATM_LOG_FN_ENTRY();
	msg.msg_class = E_CAMPMAN_MSG_CLASS_MANAGER;
	msg.type = E_CAMPMAN_MSG_TYPE_MANAGER_NEW_MANIFEST;
	msg.info.l[0] = hCollectionsSet;

	status = CAMPMAN_SendMessage(&msg);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
/** @brief Notify events from the dpe.
			Initiate reprocess current manifest when new ADT+PAM arrives.
    @param[in] event_type 
    @return None
*/
static void DpeNotifyFunc(DPE_NOTIFY_EVENT_TYPE event_type)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(DpeNotifyFunc)

	ATM_LOG_LOW_REPORT_1("start, event_type = %d", event_type);
	if ( (event_type == E_DPE_NOTIFY_EVENT_TYPE_NEW_PROFILE) ||
		 (event_type == E_DPE_NOTIFY_EVENT_TYPE_PROFILE_AVAILABLE) )
	{
		DpeNotifer();
	}
}

/*---------------------------------------------------------------------------*/
/** @brief Notifies when the Mpl Content is Ready (post PVR run level)
     @return None
*/
static void MplContentReadyNotifyFunc(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(MplContentReadyNotifyFunc)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	ATMLIB_MSG	  msg;
	
	msg.msg_class = E_CAMPMAN_MSG_CLASS_SYNC_BOOT; 
	msg.type = E_CAMPMAN_MSG_TYPE_SYNC_BOOT_MPL_CONTENT_READY; 
	status = CAMPMAN_SendMessage(&msg);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);	
}

/*---------------------------------------------------------------------------*/
/** @brief Notifies when asset acquisition is allowed
     @return None
*/
static void AssetAcquisitionEnabledNotifyFunc(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(AssetAcquisitionEnabledNotifyFunc)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	ATMLIB_MSG	  msg;
	
	msg.msg_class = E_CAMPMAN_MSG_CLASS_SYNC_BOOT; 
	msg.type = E_CAMPMAN_MSG_TYPE_SYNC_BOOT_MPL_CONTENT_ENABLED; 
	status = CAMPMAN_SendMessage(&msg);
	ATM_XDEBUG_CHECK_P(status, CAMPMAN_STATUS_OK);	
}

/*---------------------------------------------------------------------------*/
/** @brief  Called when an instance is available (i.e. recorded)
     @param[in] instance_id 
    @return None
*/
static void AssetAcquisitionNotifyListener(uint32_t instance_id,
								           ATMLIB_CONTENT_ASSET_ACQUISITION_STATE asset_notify_stat)
/*---------------------------------------------------------------------------*/
{

	ATM_DEBUG_DEFINE_FUNC(AssetAcquisitionNotifyListener)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	ATMLIB_MSG	  msg;

	msg.msg_class = E_CAMPMAN_MSG_CLASS_ASSET_ACQUISITION_NOTIFY; 

	switch (asset_notify_stat)
	{
	case E_CONTENT_ASSET_ACQUISITION_STATE_AVAILABLE:
		msg.type = E_CAMPMAN_MSG_TYPE_ASSET_ACQUISITION_NOTIFIY_AVAILABLE; 
		msg.info.l[0] = instance_id;
		break;

	case E_CONTENT_ASSET_ACQUISITION_STATE_TO_BE_DEL:
		msg.type = E_CAMPMAN_MSG_TYPE_ASSET_ACQUISITION_NOTIFIY_TO_BE_DEL; 
		msg.info.l[0] = instance_id;
		break;

	case E_CONTENT_ASSET_ACQUISITION_STATE_TO_BE_DEL_AND_REBOOK:
		msg.type = E_CAMPMAN_MSG_TYPE_ASSET_ACQUISITION_NOTIFIY_TO_BE_DEL_AND_REBOOK;
		msg.info.l[0] = instance_id;
		break;

	default:
		break;
	}

    status = ATMLIB_OS_WL_SendMsg(E_ATMLIB_COMP_ID_CAMPMAN, &msg);
    ATM_XDEBUG_CHECK_P(status, ATM_STATUS_OK);	
}

/*---------------------------------------------------------------------------*/
/** @brief  CGet promo id associated with the campaign id, if any
     @param[in]     campaign_id 
     @param[out]    *promo_id      
    @return None
*/
static SYSTEM_STATUS GetPromoId(uint32_t campaign_id,uint16_t *promo_id)
{
	ATM_DEBUG_DEFINE_FUNC(GetPromoId)
	SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
	SYSTEM_STATUS status_temp;        
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;    
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;

    /* Create view on CAMPAIGN table */
    status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);                                       ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS);     ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);              ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_NewView(view_spec, &view);                                              ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    /* Create Select Spec*/
    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN, &select_handle);       
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    /* Get the campaign*/
    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    
    /* SELECT FROM the CAMPAIGNS table */
    status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
    if (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
    {       
        ATM_LOG_LOW_REPORT_0("Promo id not found in the campaign.db");
        *promo_id = 0;
        GOTO_ATM_EXIT_LABEL;
    }
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_SResultsGetShort(select_results, E_ATMLIB_MPL_CAT_PROP_CMP_PROMO_ID, promo_id);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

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
    if (status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
    {
        status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
    }
    return (status);

}

static SYSTEM_STATUS GetPromoOffsetAndLengthValues(uint16_t promo_id,uint16_t *offset,uint32_t *length)
{
	ATM_DEBUG_DEFINE_FUNC(GetPromoOffsetAndLengthValues)
	SYSTEM_STATUS status = CAMPMAN_STATUS_NOT_FOUND;
    int i;
	ATM_XERR_CHECK_RAISE((offset!=NULL), status, CAMPMAN_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE((length!=NULL), status, CAMPMAN_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE((promo_id!=0), status, CAMPMAN_STATUS_INVALID_PARAMS);    
    

    if (MaxPromoIds != 0)
    {
        for (i=0;i<MaxPromoIds;i++)
        {
            if (Promo_Index_Table[i].promo_id == promo_id)
            {
                *offset=Promo_Index_Table[i].offset;
                *length=Promo_Index_Table[i].length;
                status = CAMPMAN_STATUS_OK;
                break;
            }
        }
    }
    else
    {        
        ATM_LOG_LOW_REPORT_0("Max promo id is 0, promo feature disabled");        
        status = CAMPMAN_STATUS_NOT_FOUND;
    }
    
    ATM_EXIT_POINT
    return status;
}

static SYSTEM_STATUS GetPromoDataFromFile(uint32_t length, uint16_t offset,uint8_t *promo_data)
{    
	ATM_DEBUG_DEFINE_FUNC(GetPromoDataFromFile)
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
    int fd=-1;
    uint32_t readbytes=0;
	ATM_XERR_CHECK_RAISE((promo_data!=NULL), status, CAMPMAN_STATUS_INVALID_PARAMS);
    
    fd = open(SaPromoFileName, O_RDONLY);
    if (fd != -1)
    {
        if (lseek(fd, offset, SEEK_SET) == -1)
        {
            ATM_LOG_ERROR_0(("Failed to lseek correctly"));
            status = CAMPMAN_STATUS_ERROR;
        }

        if (status == CAMPMAN_STATUS_OK)
        {
            /* Let's read the promo_module_byte */
            readbytes = (uint32_t)read(fd, promo_data, length);
            ATM_XERR_GO_P(readbytes,length);
        }
    }

    ATM_EXIT_POINT
    if (fd != -1)
        close (fd);

    return status;
}

static SYSTEM_STATUS GetPromoIdAndLengthFromPromoCache(uint16_t offset,uint16_t *promo_id_from_promo_cache,uint32_t *length_from_promo_cache)
{
	ATM_DEBUG_DEFINE_FUNC(GetPromoIdAndLengthFromPromoCache)
    SYSTEM_STATUS status = CAMPMAN_STATUS_OK;
    int fd=-1;
    uint32_t readbytes=0;
    uint8_t  buffer[4];
	ATM_XERR_CHECK_RAISE((promo_id_from_promo_cache!=NULL), status, CAMPMAN_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE((length_from_promo_cache!=NULL), status, CAMPMAN_STATUS_INVALID_PARAMS);

    fd = open(SaPromoFileName, O_RDONLY);
    if (fd != -1)
    {
        if (lseek(fd, offset, SEEK_SET) == -1)
        {    
            ATM_LOG_ERROR_0(("Failed to lseek correctly"));
            status = CAMPMAN_STATUS_ERROR;
        }

        if (status == CAMPMAN_STATUS_OK)
        {
            /* Read the first 4 bytes of the promo cache where we set the seek */
            /* We want to read the promo_id and the length, 2 bytes each */
            readbytes = (uint32_t)read(fd, buffer, 4);
            ATM_XERR_GO_P(readbytes, 4);
            /* Check the promo ids match */   
            *promo_id_from_promo_cache = (uint16_t)((((uint16_t)(buffer[PROMO_ID_OFFSET]) << (uint16_t)(8U)) & (uint16_t)(0xFF00U)) + (((uint16_t)(buffer[PROMO_ID_OFFSET+1])) &(uint16_t)(0x00FFU)));
        
           /* Length read from the promo cache */
           *length_from_promo_cache = (uint16_t)((((uint32_t)(buffer[PROMO_LENGTH_OFFSET]) << (uint16_t)(8U)) & (uint16_t)(0xFF00U)) + (((uint32_t)(buffer[PROMO_LENGTH_OFFSET+1])) &(uint16_t)(0x00FFU)));
        }
    }
    
    ATM_EXIT_POINT
    if (fd != -1)
        close (fd);
        
    return status;
}
/*===================================================================================================*/
SYSTEM_STATUS CAMPMAN_GetAdInstancesAndCopyRotationInfo_cache_Live(uint32_t	campaign_id,
   	                                                                               CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR **pcopy_rotation,
   	                                                                               uint32_t *num_copy_rotation_desc,
   	                                                                               uint32_t encoding_profile,
   	                                                                               uint32_t **ads_instances_buff,
   	                                                                               uint32_t *num_ad_instances,
   	                                                                               uint32_t    *last_played_ad_id,
   	                                                                               int32_t    *last_played_ad_order)
{
   
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetAdInstancesAndCopyRotationInfo_cache_Live)
    SYSTEM_STATUS		status = CAMPMAN_STATUS_OK;
    uint32_t            num_copy_rotation_descriptor = 0U;
	bool                if_campaign_found  = false;
	uint8_t             buffer_index = 0U;


    /*Assign the memory for Copy Rotation Structure */
    *pcopy_rotation = (CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR*)MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pAdCopyRotationAllocator);
     ATM_XERR_CHECK_RAISE(pcopy_rotation != NULL, status, ATM_STATUS_ERROR);

     /*Assign the memory for Instances Id Buffer*/
    *ads_instances_buff = (uint32_t*)MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pAdInstancesAllocator);
    ATM_XERR_CHECK_RAISE(ads_instances_buff != NULL, status, ATM_STATUS_ERROR);

    /*Retreive the Instances information based on order value*/			
    status = CAMPMAN_GetCopyRotationInfo(campaign_id,*pcopy_rotation,&num_copy_rotation_descriptor);
    ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

    /*Retreive the Copy Rotation Info stored in Ads Table*/
    status = CAMPMAN_GetAdInstancesIdBasedOnAdOrder(campaign_id,encoding_profile,*ads_instances_buff,num_ad_instances);
    ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

    if(*num_ad_instances > 0)
    {
        while((buffer_index < pcamp_array_length) && (if_campaign_found == false))
		{
			if(pCamp_array[buffer_index].campaign_id == campaign_id)
			{
				/*Store all the information in the campaign list structure*/
				pCamp_array[buffer_index].copy_rotation = *pcopy_rotation;
				pCamp_array[buffer_index].ad_instances_array = *ads_instances_buff;
				pCamp_array[buffer_index].internal_number_of_copy_rotation_desc = num_copy_rotation_descriptor;
				pCamp_array[buffer_index].internal_number_of_ad_instances_elements = *num_ad_instances;
				pCamp_array[buffer_index].campaign_id = campaign_id;
				ATM_LOG_LOW_REPORT_4("1last_played_ad_id = %d,number of copy rotation descriptor = %u,campaign id = %u, number of instances = %u",pCamp_array[buffer_index].internal_last_played_ad_id,pCamp_array[buffer_index].internal_number_of_copy_rotation_desc,pCamp_array[buffer_index].campaign_id,pCamp_array[buffer_index].internal_number_of_ad_instances_elements);
               *num_copy_rotation_desc = num_copy_rotation_descriptor;
			   if_campaign_found = true;
			}
			buffer_index++;
		}
		if(if_campaign_found == false)
		{
        /*Store all the information in the campaign list structure*/
        pCamp_array[pcamp_array_length].copy_rotation = *pcopy_rotation;
        pCamp_array[pcamp_array_length].ad_instances_array = *ads_instances_buff;
        pCamp_array[pcamp_array_length].internal_number_of_copy_rotation_desc = num_copy_rotation_descriptor;
        pCamp_array[pcamp_array_length].internal_number_of_ad_instances_elements = *num_ad_instances;
        pCamp_array[pcamp_array_length].campaign_id = campaign_id;
        ATM_LOG_LOW_REPORT_4("last_played_ad_id = %d,number of copy rotation descriptor = %u,campaign id = %u, number of instances = %u",pCamp_array[pcamp_array_length].internal_last_played_ad_id,pCamp_array[pcamp_array_length].internal_number_of_copy_rotation_desc,pCamp_array[pcamp_array_length].campaign_id,pCamp_array[pcamp_array_length].internal_number_of_ad_instances_elements);
        *num_copy_rotation_desc = num_copy_rotation_descriptor;
        ++pcamp_array_length;
    }
    }

    ATM_EXIT_POINT

    return(status);
        
}
/*===================================================================================================*/
SYSTEM_STATUS CAMPMAN_GetAdInstancesAndCopyRotationInfo_cache(uint32_t	campaign_id,
                                                                             CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR **pcopy_rotation,
                                                                             uint32_t *num_copy_rotation_desc,
                                                                             uint32_t encoding_profile,
                                                                             uint32_t **ads_instances_buff,
                                                                             uint32_t *num_ad_instances,
                                                                             uint32_t    *last_played_ad_id,
                                                                             int32_t    *last_played_ad_order)
{
   
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_GetAdInstancesAndCopyRotationInfo_cache)
    SYSTEM_STATUS		status = CAMPMAN_STATUS_OK;
    bool                if_found = false;
    uint8_t             camp_index = 0U;
    uint32_t            num_copy_rotation_descriptor = 0U;

    if_found = FindCampaignPresent(campaign_id, &camp_index);
    ATM_LOG_LOW_REPORT_1("if_found=%d",if_found);

    /*If Campaign is already present in the list just use the stored value*/
    if (if_found == true)
    {
        *last_played_ad_id = pCamp_array[camp_index].internal_last_played_ad_id;
        *pcopy_rotation = pCamp_array[camp_index].copy_rotation;
        *ads_instances_buff = pCamp_array[camp_index].ad_instances_array;
        *num_copy_rotation_desc = pCamp_array[camp_index].internal_number_of_copy_rotation_desc;
        *num_ad_instances = pCamp_array[camp_index].internal_number_of_ad_instances_elements;
        *last_played_ad_order = pCamp_array[camp_index].internal_last_played_ad_order;

        ATM_LOG_LOW_REPORT_4("last_played_ad_id = %u, campaign id = %u, number of ad instances = %u,last_played_ad_order = %d ",*last_played_ad_id,campaign_id,*num_ad_instances,*last_played_ad_order);
    }
    else
    {
        /*Assign the memory for Copy Rotation Structure */
        *pcopy_rotation = (CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR*)MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pAdCopyRotationAllocator);
         ATM_XERR_CHECK_RAISE(pcopy_rotation != NULL, status, ATM_STATUS_ERROR);

         /*Assign the memory for Instances Id Buffer*/
        *ads_instances_buff = (uint32_t*)MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pAdInstancesAllocator);
        ATM_XERR_CHECK_RAISE(ads_instances_buff != NULL, status, ATM_STATUS_ERROR);

        /*Retreive the Instances information based on order value*/			
        status = CAMPMAN_GetCopyRotationInfo(campaign_id,*pcopy_rotation,&num_copy_rotation_descriptor);
        ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

        /*Retreive the Copy Rotation Info stored in Ads Table*/
        status = CAMPMAN_GetAdInstancesIdBasedOnAdOrder(campaign_id,encoding_profile,*ads_instances_buff,num_ad_instances);
        ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

        if(*num_ad_instances > 0)
        {
            /*Store all the information in the campaign list structure*/
            pCamp_array[pcamp_array_length].copy_rotation = *pcopy_rotation;
            pCamp_array[pcamp_array_length].ad_instances_array = *ads_instances_buff;
            pCamp_array[pcamp_array_length].internal_number_of_copy_rotation_desc = num_copy_rotation_descriptor;
            pCamp_array[pcamp_array_length].internal_number_of_ad_instances_elements = *num_ad_instances;
            pCamp_array[pcamp_array_length].campaign_id = campaign_id;
            ATM_LOG_LOW_REPORT_4("last_played_ad_id = %d,number of copy rotation descriptor = %u,campaign id = %u, number of instances = %u",pCamp_array[pcamp_array_length].internal_last_played_ad_id,pCamp_array[pcamp_array_length].internal_number_of_copy_rotation_desc,pCamp_array[pcamp_array_length].campaign_id,pCamp_array[pcamp_array_length].internal_number_of_ad_instances_elements);
            *num_copy_rotation_desc = num_copy_rotation_descriptor;
            ++pcamp_array_length;
        }
    }

    ATM_EXIT_POINT

    return(status);
        
}
/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_UpdateLocalImpressionsAndLastPlayedAdIdAndAdOrder(uint32_t  campaign_id,
                                                                                          uint32_t  internal_selected_ad_id,
                                                                                          uint32_t  internal_selected_instance_id,
                                                                                          int32_t   internal_selected_ad_order)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_UpdateLocalImpressionsAndLastPlayedAdIdAndAdOrder)

    SYSTEM_STATUS               status = CAMPMAN_STATUS_OK;
    uint8_t                     camp_index = 0U;
    bool                        if_found = false;
    uint8_t                     ad_index =0U;

    /*Check whether campaign is present in the list */
    if_found = FindCampaignPresent(campaign_id,&camp_index);

    if(if_found)
    {
        /*Check whether Ad is present in the list */
        if_found = FindAdPresent(internal_selected_ad_id,camp_index,&ad_index);
    }

    if (if_found)
    {
        /*Update the internal last played id last played ad order and number of used impressions in the list*/
        pCamp_array[camp_index].internal_last_played_ad_id = internal_selected_instance_id;
        if(pCamp_array[camp_index].copy_rotation[ad_index].m_nNumUsedImpressions >= pCamp_array[camp_index].copy_rotation[ad_index].m_nNumImpressions)
        {
            pCamp_array[camp_index].copy_rotation[ad_index].m_nNumUsedImpressions = 1U;      
        }
        else
        {
            pCamp_array[camp_index].copy_rotation[ad_index].m_nNumUsedImpressions += 1U;        
        }
        pCamp_array[camp_index].internal_last_played_ad_order = internal_selected_ad_order;

        ATM_LOG_LOW_REPORT_3("internal last_played_ad_id = %d internal number of used impressions = %u, internal last_played_ad_order = %d",pCamp_array[camp_index].internal_last_played_ad_id,pCamp_array[camp_index].copy_rotation[ad_index].m_nNumUsedImpressions,pCamp_array[camp_index].internal_last_played_ad_order);
    }

    return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief Checks whether campaign is present in list or not
    @param[in] campaign_id
    @param[out] index
    @return true if Campaign found
    @return 
*/
/*---------------------------------------------------------------------------*/
static bool FindCampaignPresent(uint32_t    campaign_id,
                                     uint8_t    *camp_index)
{
    ATM_DEBUG_DEFINE_FUNC(FindCampaignPresent)

    bool	if_found = false;
    uint8_t	i = 0U;

    *camp_index = 0U;

    while ((i<pcamp_array_length) && (if_found == false))
    {
        if(pCamp_array[i].campaign_id == campaign_id)
        {
            *camp_index = i;
            if_found = true;
        }
        i++;
    }
    return(if_found);	
}
/*---------------------------------------------------------------------------*/
/** @brief Checks whether Ad is present in list or not
    @param[in] nds_content_id
    @param[in] campaign index
    @param[out] Ad index
    @return true if Ad found
    @return 
*/
/*---------------------------------------------------------------------------*/
static bool FindAdPresent(uint32_t   nds_content_id,
                             uint8_t    camp_index,
                             uint8_t    *ad_index)
{
    ATM_DEBUG_DEFINE_FUNC(FindAdPresent)

    bool	if_found = false;
    uint8_t	i = 0U;

    *ad_index = 0U;
    while ( (i<pCamp_array[camp_index].internal_number_of_copy_rotation_desc) && (if_found == false) )
    {
        if (pCamp_array[camp_index].copy_rotation[i].m_nNdsContentId == nds_content_id)
        {
            *ad_index = i;
            if_found = true;
        }
        i++;
    }
    return(if_found);	
}
/*---------------------------------------------------------------------------*/
/** @brief Free the copy rotation memory 
    @return status.
    @return 
*/
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS FreeCopyRotationMemory_Cache(void)
{
    ATM_DEBUG_DEFINE_FUNC(FreeCopyRotationMemory_Cache)
    uint16_t i = 0U;
    SYSTEM_STATUS    status = CAMPMAN_STATUS_OK;

    for(i = 0;i<pcamp_array_length;i++)
    {
        if(pCamp_array[i].ad_instances_array != NULL)
        {
            (void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pAdInstancesAllocator, (void*)(pCamp_array[i].ad_instances_array)); 
            ATM_LOG_LOW_REPORT_0("Freeing the ad instances memory");
        }
        if(pCamp_array[i].copy_rotation != NULL)
        {
            (void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pAdCopyRotationAllocator, (void*)(pCamp_array[i].copy_rotation)); 
            ATM_LOG_LOW_REPORT_0("Freeing the copy rotation memory");
        }
        pCamp_array[i].campaign_id = 0U;
        pCamp_array[i].internal_last_played_ad_id = 0U;
        pCamp_array[i].internal_number_of_copy_rotation_desc = 0U;
        pCamp_array[i].internal_number_of_ad_instances_elements = 0U;
    }

    pcamp_array_length = 0;
    return(status);

}

/*---------------------------------------------------------------------------*/
/** @brief  Get selected ad instances ids associated with the campaign id and ad id, if any
     @param[in]     campaign_id 
     @param[in]     ad_id 
     @param[out]    ad_instances_id_buffer 
     @param[out]    buffer size      
    @return None
*/
SYSTEM_STATUS GetselectedAdInstancesId(uint32_t ad_id,uint32_t campaign_id,uint32_t *ad_instance_id_buff,uint32_t *buff_size)
{

    ATM_DEBUG_DEFINE_FUNC(GetselectedAdInstancesId)

    SYSTEM_STATUS                       status;
    SYSTEM_STATUS						status_temp;
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE   select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE     view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_HANDLE          view = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_SELECT_RESULTS       select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
    uint32_t                            instance_id;
    uint32_t                            i = 0U;

    /* Create view */
    status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CAI);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_NewView(view_spec, &view);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    /* Create Select Spec*/
    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN_ADS, &select_handle);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID,	
                                           E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);			
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID,	
                                           E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, ad_id);			
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    ATM_LOG_LOW_REPORT_2( "campaign id = %u and ad_id = %u", campaign_id,ad_id);

    /* Run select */
    status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, view, select_handle, &select_results);
    ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    /* Print instances */
    while ((status != ATMLIB_MPL_CAT_STATUS_END_OF_LIST))
    {

        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID, &instance_id);	
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        ad_instance_id_buff[i] = instance_id;

        ATM_LOG_LOW_REPORT_1( "Num instances for DT = %u", ad_instance_id_buff[i]);

        i++;

        status = ATMLIB_MPL_CAT_SResultsNextRow(select_results);
        ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
    }
    *buff_size = i;
    ATM_LOG_LOW_REPORT_1( "Num instances for DT = %d", *buff_size);

    ATM_EXIT_POINT

    if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (view != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_FreeView(view);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_SResultsFree(select_results);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }

    status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
    ATM_LOG_FN_EXIT(status);
    return (status);

}

/*---------------------------------------------------------------------------*/
/** @brief  Get selected ad nds content id associated with the campaign id and ad instance id, if any
     @param[in]     campaign_id 
     @param[in]     ad_instance_id 
     @param[out]    ad_instances_id_buffer 
     @param[out]    buffer size      
    @return None
*/
SYSTEM_STATUS GetselectedAdId(uint32_t campaign_id,uint32_t ad_instance_id,uint32_t *selected_ad_id)
{

    ATM_DEBUG_DEFINE_FUNC(GetselectedAdId)

    SYSTEM_STATUS                       status;
    SYSTEM_STATUS						status_temp;
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE   select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE     view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_HANDLE          view = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_SELECT_RESULTS       select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
    uint32_t                            nds_content_id;

    /* Create view */
    status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CAI);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_NewView(view_spec, &view);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    /* Create Select Spec*/
    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CAI_CAMPAIGN_INSTANCE, &select_handle);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID,	
                                           E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);			
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID,	
                                           E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, ad_instance_id);			
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    ATM_LOG_LOW_REPORT_2( "campaign id = %u and ad_instance_id = %u", campaign_id,ad_instance_id);

    /* Run select */
    status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, view, select_handle, &select_results);
    ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    /* Print ad id */
    if((status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND))
    {

        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID, &nds_content_id);	
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        *selected_ad_id = nds_content_id;

        ATM_LOG_LOW_REPORT_1( "Selected Ad Id = %u", *selected_ad_id);

    }

    ATM_EXIT_POINT

    if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (view != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_FreeView(view);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status_temp = ATMLIB_MPL_CAT_SResultsFree(select_results);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }

    status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
    ATM_LOG_FN_EXIT(status);
    return (status);

}

SYSTEM_STATUS CAMPMAN_Free_avail_cache(void)
{

    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_Free_avail_cache)

    SYSTEM_STATUS   status = CAMPMAN_STATUS_OK;
    uint8_t i = 0U;

    for(i = 0;i < MAXIMUM_AVAIL_CACHE_LIMIT;i++)
    {
        avail_array[i] = 0U;
    }
    spot_count = 0U;
    replay_rotation_instance = false;

    ATM_LOG_LOW_REPORT_1( "Clearing the avail Id array = %u", spot_count);

    ATM_LOG_LOW_REPORT_0("Freeing the buffer memory");
    /*Free the memory cache */
    status=FreeCopyRotationMemory_Cache();
    ATM_ASSERT(status == CAMPMAN_STATUS_OK);
    
    return (status);

}

/*---------------------------------------------------------------------------*/
/** @brief Checks whether ad instance ID is present in campaign ID or not
    @param[in] ad_instance_id
    @return true if Ad Instance ID found
    @return
*/
/*---------------------------------------------------------------------------*/
static bool FindAdInstanceIdPresent(uint32_t ad_instance_id)
{
	ATM_DEBUG_DEFINE_FUNC(FindAdInstanceIdPresent)
	SYSTEM_STATUS						status;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE		view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	uint32_t				instance_id;
	bool    			if_found = false;

	/* Create view */
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);										ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CAI);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &view);												ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Create Select Spec*/
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &select_handle);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Run select */
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
	ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Get instance ID from campaign.db */
	while ((status != ATMLIB_MPL_CAT_STATUS_END_OF_LIST) && (if_found == false))
	{
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID, &instance_id);
                ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		if(ad_instance_id == instance_id)
		{
			ATM_LOG_MIL_1("Matching found for instance_id:[%u]", ad_instance_id);
			if_found = true;
		}
		status = ATMLIB_MPL_CAT_SResultsNextRow(select_results);
		ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
	}

	ATM_EXIT_POINT
	/* Free resources */
	if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
		ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	}
	if (view != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeView(view);
		ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	}
	if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
		ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	}
	if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status = ATMLIB_MPL_CAT_SResultsFree(select_results);
		ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	}

	return if_found;
}

/*---------------------------------------------------------------------------*/
/** @brief Delete and rebook the requested AD instance
    @param[in] instance_id
    @return CAMPMAN_STATUS_OK if ok, CAMPMAN_STATUS_ERROR otherwise
*/
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS DeleteAndRebookInstance(uint32_t ad_instance_id)
{
	ATM_DEBUG_DEFINE_FUNC(DeleteAndRebookInstance)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CONTENT_SESSION_HANDLE	session_handle = ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID;
	SYSTEM_STATUS						temp_status;
	SYSTEM_STATUS					  status = CAMPMAN_STATUS_OK;
	SYSTEM_STATUS					  status_temp;
	bool                                is_instance_found = false;

	/*if campman is not in ready state - don't do anything*/
	if ((CurrentRunLevelState != E_ATM_RUN_LEVEL_REQUEST_STATE_PVR) && (CurrentRunLevelState != E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER))
	{
		ATM_LOG_LOW_REPORT_1("***** XJMP_GO_P: campman state %d not in PVR or Lowpower state", CurrentRunLevelState);
		GOTO_ATM_EXIT_LABEL;
	}

	ATM_LOG_MIL_1("Got notification that instance_id:[%u] to be mark it as unavailable and book it again", ad_instance_id);

	is_instance_found = FindAdInstanceIdPresent(ad_instance_id);
	ATM_XERR_GO_P(is_instance_found, true);

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &hSelect);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,
										   E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID,
										   E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
										   ad_instance_id);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &values);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/*set availablity status to unavailable*/
	status = ATMLIB_MPL_CAT_VlistSetLong(values,
										 E_ATMLIB_MPL_CAT_PROP_INST_AVAILABLE_STATUS,
										 (uint32_t)E_CONTENT_ASSET_STATUS_UNAVAILABLE);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
								   ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE,
								   hSelect,
								   values);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND));

	/*start session for booking assets*/
	status = ATMLIB_MPL_CONTENT_StartSession(&session_handle, ASSET_ACQUISITION_TYPE_REQUEST);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    	/*Rebook the same instance ID*/
	status = ATMLIB_MPL_CONTENT_AssetRequest(session_handle, ad_instance_id);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	ATM_EXIT_POINT
	if (hSelect != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	if (values != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{
		status_temp = ATMLIB_MPL_CAT_VlistFree(values);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	if (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
	{
		ATM_LOG_ERROR_1("Oops! Instance_id:[%d] NOT found.", ad_instance_id);
	}
	if (status == ATM_STATUS_NOT_READY)
	{
		ATM_LOG_ERROR_0("Campman module is NOT ready");
	}

	if (session_handle != ATMLIB_MPL_CONTENT_SESSION_HANDLE_INVALID)
	{
		temp_status = ATMLIB_MPL_CONTENT_EndSession(session_handle);
		ATM_XDEBUG_CHECK_P(temp_status, ATMLIB_MPL_CONTENT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : CAMPMAN_STATUS_ERROR;
	}

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return status;
}
