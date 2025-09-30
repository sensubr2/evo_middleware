/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: Contains API to Play List Generator component.

  ===========================================================================

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "string.h"

/* project include files */
#include "system_common.h"
#include "systemconfig.h"
#include "dpg_api.h"
#include "systemtime.h"
#include "atm_common.h"
#include "atmlib_os_wl.h"
#include "atm_debug.h"
#include "atmlib_api.h"
#include "campman.h"
#include "atmlib_mpl_content.h"
#include "atmlib_mpl_report.h"
#include "atmlib_mpl_blacklist_message.h"
#include "atmlib_mpl_ca_data.h"
#if 0
/* ANBU TRACE- looks file not required */
#include "uam_api.h"
#endif

#include "dpg_parser.h"
#include "dpg_clash_groups.h"
#include "dpg_context.h"
#include "semaphore.h"

#include "fusionsafec.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define SYNTAX_VERSION	   					0x1U
#define DIRECT_RULES_FORMAT 				0x00U
#define ENCODING_PROFILE_FORMAT 			0x01U
#define CAMPAIGN_RULES_FORMAT 				0x02U
#define DPG_ENCODING_PROFILE_ILLEGAL 		0x7fffffffU

/*Frame rate defines*/
#define E_FRAME_RATE_25_FPS					0U
#define E_FRAME_RATE_30_FPS					1U
#define E_FRAME_RATE_30_DROP_FRAME			2U

/*Frame rate values*/
#define FRAME_RATE_25_FPS					25U
#define FRAME_RATE_30_FPS					30U

#define MILLI_IN_SECONDS					1000U
#define TICKS_PER_MILLISECOND				90U	/* 90 KHz MPEG clock */

#define DEFAULT_MAX_AD_INSTANCES_IN_CAMPAIGN  3U  /* each campaign has one ad, and each ad has 3 instances*/
#define DEFAULT_MAX_AD_COPY_ROTATION_INSTANCES_IN_CAMPAIGN 3U /*default value set to same as 3 and it is configured for darwin as 10 */
#define DEFAULT_DURATION_DEVIATION_MS		 20U  /* when comparing accumulated duration of Ads vs. duration of payload - enable this deviation*/

#define INACTIVITY_MIN_PERIOD                       5U  /* Seconds */
#define INACTIVITY_TYPE_PRIMARY                     0U  /* Primary box. */
#define INACTIVITY_SC_ENABLED                       0U  /* Inactivity period monitoring enabled. */
#define INACTIVITY_SC_DISABLED                      1U  /* Inactivity period monitoring disabled. */


#define DEFAULT_INACTIVITY_CAPPING_ENABLED_SC_BIT 471U  /* Default smart card bit location. */
#define INACTIVITY_CAPPING_ENABLED_LENGTH           1U
#define DEFAULT_INACTIVITY_CAPPING_ENABLED          0U  /* Enabled. */

#define DEFAULT_INACTIVITY_CAPPING_RULE_SC_BIT    470U  /* Default smart card bit location. */
#define INACTIVITY_CAPPING_RULE_LENGTH              1U
#define DEFAULT_INCATIVITY_CAPPING_RULE_TYPE INACTIVITY_TYPE_PRIMARY
#define CAMPAIGN_INTERNAL_CACHE_LIMIT 50U /* Campaign internal cache limit*/

typedef struct DPG_CAMPAIGN_RULES_INFO_
{
	ATM_COMMON_HANDLE	context_handle; 	
	ATM_COMMON_HANDLE	cursor_handle; 	
	ATM_COMMON_HANDLE	evaluation_handle; 	
	uint8_t*			payload; 				/* rules_payload */	
	uint32_t			payload_length; 
	uint32_t			pos;
	uint32_t 			avail_id;
	uint32_t			encoding_profile;
	uint16_t			break_id; 
	uint16_t			live_clash_descriptor_length;
	uint8_t				*live_clash_descriptor;
    uint16_t            inactivity_period_primary;
    uint16_t            inactivity_period_secondary;
    bool                inactivity_descriptor_present;
}DPG_CAMPAIGN_RULES_INFO;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static bool DPG_Ready = false;

/* values which are read from config file */
static uint32_t MaxAdInstancesInCampaign = 0U;  /* currently, each campaign has one ad, and each ad has 3 instances*/
static uint32_t MaxCopyRotationAdInstancesInCampaign = 0U; /*This is introdunced to increase max copy rotaion copies to 10*/
static uint32_t DurationDeviationMs = 0U;		/* when comparing accumulated duration of Ads vs. duration of payload - enable this deviation*/

/* memman allocators */
MEMMAN_API_Allocator *pAdInstancesAllocator = NULL;
MEMMAN_API_Allocator *pAdCopyRotationAllocator = NULL;

sem_t g_DbengineSem;

/* Inactivity monitoring. */
static bool                     InactivityCappingFeatureEnabled         = false;
static bool                     InactivityCappingSessionAlreadyStarted  = false;
static bool                     inactivePeriodCapped                    = false;
static ATM_COMMON_CONTEXT_INFO  current_context                         = {0};
static SYSTEMTIME_TIMEDATE      tStart                                  = 0U;
static SYSTEMTIME_TIMEDATE      f_inactivity_time                       = SYSTEMTIME_TIMEDATE_INVALID;
static uint32_t                 InactivityCapEnabledScBit               = DEFAULT_INACTIVITY_CAPPING_ENABLED_SC_BIT;
static uint32_t                 InactivityCapRuleTypeScBit              = DEFAULT_INACTIVITY_CAPPING_RULE_SC_BIT;
static uint32_t                 RuleToUse                               = INACTIVITY_TYPE_PRIMARY;
static uint32_t                 InactivityCappingSCEnabled              = INACTIVITY_SC_ENABLED;
static uint32_t                 LastSelectedRRRotationInstanceIndex     = 0U;
static uint32_t                 LastSelectedCRRotationInstanceIndex     = 0U;
static uint32_t                 NumCampaignsHittingInactivityCap          = 0U;

/* Component id for debug logs */
ATM_DEFINE_LOGGING_ID
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void DPG_Init(void);

static SYSTEM_STATUS GetRulesInfo(uint8_t					*payload,
								  uint32_t					payload_length,
								  uint8_t					*rules_data_format,
								  DPG_CAMPAIGN_RULES_INFO	*rules_info);
						
/*===========================================================================*/
/**  @brief ParseCampaignRulesData
*
*  @param[in] obj			       Dpg campaign rules 
*  @param[in] sa_array			      Ad data
*  @param[in] array_size			       array size
*  @praram[in]source_locator                     Source Locator of the current tuned Adsmart service
*
*  @retval #DPG_STATUS_OK if completed successfully, other status value if an error occurred.
*/
static SYSTEM_STATUS ParseCampaignRulesData(DPG_CAMPAIGN_RULES_INFO		*obj,
											ATM_COMMON_AD_ENTRY_DATA	*sa_array,
											uint16_t					*array_size,
											SYSTEMLOCATOR_Handle   SourceLocator);

static void          InactivityProcessing(const DPG_CAMPAIGN_RULES_INFO *rules_info);
static SYSTEM_STATUS InactivityCappedReportToUAM(const DPG_CAMPAIGN_RULES_INFO *rules_info,SYSTEMLOCATOR_Handle SourceLocator);


static SYSTEM_STATUS FindSpot(DPG_CAMPAIGN_RULES_INFO	*obj,
							 uint8_t					num_spots,
							 ATM_COMMON_AD_ENTRY_DATA	*sa_array,
							 uint16_t					*array_size,
							 SYSTEMLOCATOR_Handle SourceLocator);

static SYSTEM_STATUS FindSubstOption(DPG_CAMPAIGN_RULES_INFO	*obj,
									 uint8_t					num_subst_options,
									 uint32_t					duration_in_millisec,
									 bool						exclude_live_campaign,
									 ATM_COMMON_AD_ENTRY_DATA	*sa_array,
									 uint8_t					*array_size,
									 SYSTEMLOCATOR_Handle SourceLocator);

static SYSTEM_STATUS FindSAsForSpot(DPG_CAMPAIGN_RULES_INFO		*obj,
									uint8_t						num_sa_in_spot,
									bool						exclude_live_campaign,
									uint32_t					duration_in_millisec,
									ATM_COMMON_AD_ENTRY_DATA	*sa_array,
									uint8_t						*array_size,
									SYSTEMLOCATOR_Handle SourceLocator);

static SYSTEM_STATUS FindSAFromCampList(DPG_CAMPAIGN_RULES_INFO		*obj,
										uint8_t						num_campaigns,
										bool						exclude_live_campaign,
										uint32_t					duration_in_millisec,
										uint8_t						num_sa_in_spot,
										ATM_COMMON_AD_ENTRY_DATA	*sa_info,
										SYSTEMLOCATOR_Handle SourceLocator);

static SYSTEM_STATUS GetSAInfo(const DPG_CAMPAIGN_RULES_INFO	*obj,
							   bool						exclude_live_campaign,
							   uint32_t					duration_in_millisec,
							   uint8_t						num_sa_in_spot,							   
							   const DPG_PARSER_CAMP_INFO		*campaign_info,
							   ATM_COMMON_AD_ENTRY_DATA	*sa_info,
							   SYSTEMLOCATOR_Handle sourceLocator);

/*payload-values validity functions*/
static SYSTEM_STATUS CheckSyntaxVersion(const uint8_t* payload);
static SYSTEM_STATUS GetSpotDuration(const uint8_t *payload, uint32_t *pos, uint32_t *spot_duration);
static SYSTEM_STATUS GetFrameRate(const uint8_t *payload, uint8_t *frame_rate);	
static SYSTEM_STATUS NotifyAdsInUse(const ATM_COMMON_AD_ENTRY_DATA *ad_array, uint16_t ad_array_size);
static bool CompareAccumulatedDurationWithDuration(uint32_t acc_duration, uint32_t duration);
static uint32_t DurationFromPTS(const xint64_t *in_pts, const xint64_t *out_pts);
static void TwoBytesToUshort(const uint8_t *bts, uint16_t *val);
static void FourBytesToUlong(const uint8_t *bts,uint32_t  *val);
static void PrintAdArrayData(const ATM_COMMON_AD_ENTRY_DATA *ad_array, uint16_t array_size);
static SYSTEM_STATUS CheckSAFailed(const DPG_CAMPAIGN_RULES_INFO *rules_info,SYSTEM_STATUS sa_status,uint16_t sa_array_size,SYSTEMLOCATOR_Handle SourceLocator);
static void CleanRulesInfo(DPG_CAMPAIGN_RULES_INFO *rules_info);
														
/*****************************************************************************\
  \Functions
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS DPG_RunLevelRequest(ATM_RUN_LEVEL_REQUEST_STATE new_state, uint8_t handle)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_RunLevelRequest)
	SYSTEM_STATUS	status = DPG_STATUS_OK;

	ATM_LOG_LOW_REPORT_1("Start, new_state = 0x%x", new_state);
	switch (new_state)
	{
		case E_ATM_RUN_LEVEL_REQUEST_STATE_INIT:	
			DPG_Init();
			DPG_CONTEXT_Init();
			DPG_CLASH_GROUPS_Init();
			break;
			
		case E_ATM_RUN_LEVEL_REQUEST_STATE_PREPARE:	
			break;		
			
		case E_ATM_RUN_LEVEL_REQUEST_STATE_PVR:
			/*since we need to access databases for rules evaluation, DPG is ready only in PVR state*/
			DPG_Ready = true;
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_STANDBY:
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_LOWPOWER:
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_ACTIVE:	
			DPG_Ready = false;
			break;

		case E_ATM_RUN_LEVEL_REQUEST_STATE_SHUTDOWN:
			ATM_LOG_LOW_REPORT_0("DPG shutdown start");
			DPG_CONTEXT_Term();
			DPG_CLASH_GROUPS_Term();
			if (pAdInstancesAllocator != NULL)
			{
				status = MEMMAN_API_DestroyAllocatorP(ATMLIB_GetMemPool(), pAdInstancesAllocator);
				pAdInstancesAllocator = NULL;
			}
			if (pAdCopyRotationAllocator != NULL)
			{
				status = MEMMAN_API_DestroyAllocatorP(ATMLIB_GetMemPool(), pAdCopyRotationAllocator);
				pAdCopyRotationAllocator = NULL;
			}
			ATM_LOG_LOW_REPORT_0("DPG shutdown end");

			DPG_Ready = false;
			break;

		default :
			break;
	}

	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CreateContext(ATM_COMMON_HANDLE		*context_handle,
								const ATM_COMMON_CONTEXT_INFO	*context_info)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CreateContext)
	SYSTEM_STATUS	    status;
    SYSTEMTIME_TIMEDATE system_time = SYSTEMTIME_TIMEDATE_INVALID;
	
    ATM_LOG_LOW_REPORT_1("Enter, context_type: %d", context_info->context_type);

	status = DPG_CONTEXT_Create(context_handle, context_info);
	ATM_XERR_GO_P(status, DPG_STATUS_OK);

    current_context.context_type = context_info->context_type;
    if (E_ATM_COMMON_CONTEXT_TYPE_GLOBAL == context_info->context_type)
    {
        if(InactivityCappingFeatureEnabled)
        {
            status = SYSTEMTIME_GetTime(&system_time);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, DPG_STATUS_ERROR);
        }
        tStart               = system_time;
        inactivePeriodCapped = false;
        DPG_InactivityCappingUpdateCaData();        

        ATM_LOG_LOW_REPORT_1("Inactivity - pre-capping state. tStart = %lu", tStart);
        ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_CONFIG(*context_handle,((InactivityCappingSCEnabled==INACTIVITY_SC_ENABLED) ? DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_ENABLED : DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_DISABLED)\
        ,((RuleToUse==INACTIVITY_TYPE_PRIMARY)? DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_PRIMARY : DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_SECONDARY));
    }
    else if (E_ATM_COMMON_CONTEXT_TYPE_LOCAL == context_info->context_type)
    {
        ATM_LOG_LOW_REPORT_0("Inactivity - not in live session, playback, not tracking, reset tStart");
        tStart = 0U;
    }
    else if (E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD == context_info->context_type)
    {
        ATM_LOG_LOW_REPORT_0("Inactivity - not in live session, record, not tracking, NOT reset tStart");
    }
    else
    {
        ATM_LOG_WARNING_1("Inactivity - not in live session, invalid context type:%u, NOT reset tStart",context_info->context_type);
    }

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_DestroyContext(ATM_COMMON_HANDLE	context_handle)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_DestroyContext)
	SYSTEM_STATUS	status;
	
    ATM_LOG_LOW_REPORT_1("Enter, context_handle: %d", context_handle);
	status = DPG_CONTEXT_Destroy(context_handle);
	ATM_XERR_GO_P(status, DPG_STATUS_OK);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_ChangeContextType(ATM_COMMON_HANDLE		context_handle,
									ATM_COMMON_CONTEXT_TYPE	new_type)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_ChangeContextType)
	SYSTEM_STATUS	    status;
    SYSTEMTIME_TIMEDATE system_time = SYSTEMTIME_TIMEDATE_INVALID;
	
	ATM_LOG_LOW_REPORT_2("Enter, context_handle: %d, context_type: %d", context_handle, new_type);
	status = DPG_CONTEXT_ChangeType(context_handle, new_type);
	ATM_XERR_GO_P(status, DPG_STATUS_OK);

    current_context.context_type = new_type;
    if (E_ATM_COMMON_CONTEXT_TYPE_GLOBAL == new_type)
    {
        if(InactivityCappingFeatureEnabled)
        {
            status = SYSTEMTIME_GetTime(&system_time);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, DPG_STATUS_ERROR);
        }
        tStart               = system_time;
        inactivePeriodCapped = false;
        DPG_InactivityCappingUpdateCaData();

        ATM_LOG_LOW_REPORT_1("Inactivity - pre-capping state. tStart = %lu", tStart);
        ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_CONFIG(context_handle,((InactivityCappingSCEnabled==INACTIVITY_SC_ENABLED)? DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_ENABLED : DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_FEATURE_DISABLED)\
            ,((RuleToUse==INACTIVITY_TYPE_PRIMARY)? DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_PRIMARY : DIAG_PMON_DYNAMIC_SESSION_INACTIVE_CAPPING_SECONDARY));
               
    }
    else if (E_ATM_COMMON_CONTEXT_TYPE_LOCAL == new_type)
    {
        ATM_LOG_LOW_REPORT_0("Inactivity - not in live session, playback, not tracking, reset tStart");
        tStart = 0U;
    }
    else if (E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD == new_type)
    {
        ATM_LOG_LOW_REPORT_0("Inactivity - not in live session, record, not tracking, NOT reset tStart");
    }
    else
    {
        ATM_LOG_WARNING_1("Inactivity - not in live session, invalid context type:%u, NOT reset tStart",new_type);
    }

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CreateEvaluationCursor(ATM_COMMON_HANDLE	*cursor_handle,
									     ATM_COMMON_HANDLE	context_handle)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CreateEvaluationCursor)
	SYSTEM_STATUS	status;
	
    ATM_LOG_LOW_REPORT_1("Enter, context_handle: %d", context_handle);
	status = DPG_CLASH_GROUPS_CreateGroups(cursor_handle, context_handle);
	ATM_XERR_GO_P(status, DPG_STATUS_OK);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_DestroyEvaluationCursor(ATM_COMMON_HANDLE	cursor_handle)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_DestroyEvaluationCursor)
	SYSTEM_STATUS	status;
	
    ATM_LOG_LOW_REPORT_1("Enter, cursor_handle: %d", cursor_handle);
	status = DPG_CLASH_GROUPS_DestroyGroups(cursor_handle);
	ATM_XERR_GO_P(status, DPG_STATUS_OK);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_EvaluateRulesData(ATM_COMMON_HANDLE			context_handle,
									ATM_COMMON_HANDLE			cursor_handle,
									ATM_COMMON_HANDLE			playlist_handle,
									uint8_t						*rules_payload,
									uint32_t					payload_length,
									ATM_COMMON_AD_ENTRY_DATA	*ad_array,
									SYSTEMLOCATOR_Handle  SourceLocator,
									uint16_t					*array_size)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_EvaluateRulesData)
	SYSTEM_STATUS			status;
	SYSTEM_STATUS			temp_status;
	DPG_CAMPAIGN_RULES_INFO	rules_info             = {0U};
	uint8_t					rules_data_format      = 0u;
  	bool					l_EvaluationInProgress = false;
	ATM_LOG_FN_ENTRY();
  	ATM_XERR_CHECK_RAISE_P(DPG_Ready, true, status, DPG_STATUS_NOT_READY);
  	ATM_XERR_CHECK_RAISE(rules_payload != NULL, status, DPG_STATUS_INVALID_PARAMS);
  	ATM_XERR_CHECK_RAISE(array_size != NULL, status, DPG_STATUS_INVALID_PARAMS);
  	ATM_XERR_CHECK_RAISE(ad_array != NULL, status, DPG_STATUS_INVALID_PARAMS);

	CleanRulesInfo(&rules_info);
	rules_info.context_handle = context_handle;
	rules_info.cursor_handle = cursor_handle;
	rules_info.evaluation_handle = playlist_handle;
	status = GetRulesInfo(rules_payload, payload_length, &rules_data_format, &rules_info);
	ATM_XERR_GO_P(status, DPG_STATUS_OK);

	switch(rules_data_format)
	{
		case CAMPAIGN_RULES_FORMAT:
			(void) sem_wait(&g_DbengineSem);
			l_EvaluationInProgress = true;
			/* Passing the source locator to be reported incase of Live campaign */
			status = ParseCampaignRulesData(&rules_info, ad_array, array_size,SourceLocator);

            if (false == inactivePeriodCapped)
            {
                if (0U == *array_size)
                {
                    ATM_LOG_LOW_REPORT_0("No substitution options found and there is user activity.");
                    ATM_LOG_MIL_DYNAMIC_RULE_EVAL_NOSUBST(rules_info.avail_id, ATM_LOG_MIL_DYNAMIC_RULE_EVAL_NOT_FOUND);
                }
                /* reset number of campaigns hitting inactivity cap */
    			NumCampaignsHittingInactivityCap          = 0U;
                /* Passing the source locator to be reported incase of failure on substitution */
    			temp_status=CheckSAFailed(&rules_info,status,*array_size,SourceLocator);
    			ATM_XERR_GO(SYSTEM_STATUS_IS_OK(temp_status));
    			ATM_XJMP_GO_P(status, DPG_STATUS_OK);
    			PrintAdArrayData(ad_array, *array_size);
            }
            else
            {
                ATM_LOG_LOW_REPORT_0("SA capped due to box inactivity.");
                NumCampaignsHittingInactivityCap++;
                ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGNS_HITTING_INACTIVITY(rules_info.avail_id, NumCampaignsHittingInactivityCap, f_inactivity_time);
                ATM_LOG_MIL_DYNAMIC_RULE_EVAL_NOSUBST(rules_info.avail_id, ATM_LOG_MIL_DYNAMIC_RULE_EVAL_DUR_CAPPED);

		        /* Passing the source locator to be reported incase of inactivity */
                status = InactivityCappedReportToUAM(&rules_info,SourceLocator);
                ATM_XERR_GO_P(status, DPG_STATUS_OK);
            }

			(void) sem_post(&g_DbengineSem);
			l_EvaluationInProgress = false;
			break;

		case DIRECT_RULES_FORMAT:
			ATM_LOG_ERROR_0("Direct rules not supported");
			status = DPG_STATUS_NOT_SUPPORTED;
			break;
	
		default:
			ATM_LOG_ERROR_0("Invalid rules data format. Rules evaluation will not be performed.");
			status = DPG_STATUS_ERROR;
			break;
	}
  
	ATM_EXIT_POINT
    if ((array_size != NULL) &&(status != DPG_STATUS_OK))
    {
        *array_size = 0U;
    }

	if (l_EvaluationInProgress == true)
	{
		(void) sem_post(&g_DbengineSem);
	}

	return status;
}

/*===========================================================================*/
void DPG_InactivityCappingUpdateCaData(void)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_InactivityCappingUpdateCaData)
	SYSTEM_STATUS status;
    uint32_t      getRuletoUse;
    uint32_t      getEnabled;


    /* Reset the session variable */
    InactivityCappingSessionAlreadyStarted = false;

    status = ATMLIB_MPL_CA_DATA_GetCARegionBits(InactivityCapEnabledScBit, INACTIVITY_CAPPING_ENABLED_LENGTH, &getEnabled);
    ATM_XJMP_GO_S(status != ATM_STATUS_NON_PAIRED_CARD);
    ATM_XERR_GO_P(status,   ATM_STATUS_OK);

    InactivityCappingSCEnabled = getEnabled; 
    
    status = ATMLIB_MPL_CA_DATA_GetCARegionBits(InactivityCapRuleTypeScBit, INACTIVITY_CAPPING_RULE_LENGTH, &getRuletoUse);
    ATM_XJMP_GO_S(status != ATM_STATUS_NON_PAIRED_CARD);
    ATM_XERR_GO_P(status,   ATM_STATUS_OK);

    ATM_LOG_LOW_REPORT_0("rule changed.");
    RuleToUse = getRuletoUse;

    ATM_LOG_LOW_REPORT_2("From smartcard - inactivity is %s, applying rule for %s box.",
                        ((INACTIVITY_SC_ENABLED   == InactivityCappingSCEnabled)?"enabled":"disabled"),
                        ((INACTIVITY_TYPE_PRIMARY == RuleToUse)               ?"primary":"secondary"));

    ATM_EXIT_POINT

    return;
}

/*===========================================================================*/
bool DPG_IsInactivityPeriodState(void)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_IsInactivityPeriodState)

    return inactivePeriodCapped;
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

static void CleanRulesInfo(DPG_CAMPAIGN_RULES_INFO *rules_info)
{
	rules_info->break_id=0u;
	rules_info->context_handle=ATM_COMMON_HANDLE_INVALID;
	rules_info->cursor_handle=ATM_COMMON_HANDLE_INVALID;
	rules_info->encoding_profile=DPG_ENCODING_PROFILE_ILLEGAL;
	rules_info->evaluation_handle=ATM_COMMON_HANDLE_INVALID;
	rules_info->live_clash_descriptor_length=0u;
	rules_info->payload_length=0u;
	rules_info->pos=0u;

}

static SYSTEM_STATUS CheckSAFailed(const DPG_CAMPAIGN_RULES_INFO *rules_info,SYSTEM_STATUS sa_status,uint16_t sa_array_size,SYSTEMLOCATOR_Handle SourceLocator)
{
	ATM_DEBUG_DEFINE_FUNC(CheckSAFailed)
	SYSTEM_STATUS status=DPG_STATUS_OK;
	ATMLIB_MPL_REPORT_ASSET_INFO ad_mpl_report_info;

	/* report to UAM about failure in substitution */
	if ((sa_status!=DPG_STATUS_ABORTED) && /* in case of aborted action don't notify anything */
		((sa_status!=DPG_STATUS_OK) || (sa_array_size==0u))) /* no valid substitution */
	{
		ATM_LOG_LOW_REPORT_2("Calling ATMLIB_MPL_REPORT_NotifyAssetState(EVENT_FAILED).sa_status=0x%x sa_array_size=%u.",
			sa_status, sa_array_size);
		/* report to UAM */
		ad_mpl_report_info.nAvailID = rules_info->avail_id;
		ad_mpl_report_info.nSourceLocator=SourceLocator;
		ad_mpl_report_info.viewingEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_FAILED;
		ad_mpl_report_info.assetType = ATM_COMMON_ASSET_TYPE_SA;
		status=ATMLIB_MPL_REPORT_NotifyAssetState(&ad_mpl_report_info);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
	}
	
	ATM_EXIT_POINT	

	status = (SYSTEM_STATUS_IS_OK(status)) ? DPG_STATUS_OK : DPG_STATUS_ERROR;

	return status;
		
}
/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] payload
    @param[in] payload_length
    @param[out] rules_data_format
    @param[out] rules_info
    @return 
*/
static SYSTEM_STATUS GetRulesInfo(uint8_t					*payload,
								  uint32_t					payload_length,
								  uint8_t					*rules_data_format,
								  DPG_CAMPAIGN_RULES_INFO	*rules_info)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(GetRulesInfo)
	SYSTEM_STATUS	status = DPG_STATUS_OK;
	uint8_t			*read_payload = payload;
	uint32_t		total_bytes_read = 0U;
	uint8_t			data_format;
	uint16_t		data_len = 0U;
	uint8_t			descriptor_tag = 0U;
	uint8_t			descriptor_length = 0U;
	uint8_t			*encoding_descriptor_payload = NULL;
	uint32_t		 encoding_profile_extension = 0U;

	while (total_bytes_read < payload_length)
	{
		data_format = read_payload[0];
		read_payload +=1U;

		TwoBytesToUshort(read_payload, &data_len);
		data_len &= 0x0fffU;
		read_payload +=2U;
    
		switch(data_format)
		{
			case DIRECT_RULES_FORMAT:
			case CAMPAIGN_RULES_FORMAT:
				rules_info->payload_length = data_len;
				rules_info->payload = read_payload;
				*rules_data_format = data_format;
				break;

			case ENCODING_PROFILE_FORMAT:
				encoding_descriptor_payload = read_payload;
				
				/*descriptor_tag*/
				descriptor_tag = encoding_descriptor_payload[0];
				encoding_descriptor_payload += 1U;
				ATM_ASSERT(descriptor_tag==0x01U);
				
				/*descriptor_length*/
				descriptor_length = encoding_descriptor_payload[0];
				encoding_descriptor_payload += 1U;
				ATM_ASSERT(descriptor_length==4U);
				
				/*encoding_profile*/
				FourBytesToUlong(encoding_descriptor_payload, &(rules_info->encoding_profile));
				encoding_descriptor_payload += 4U;
				
				/*encoding_profile extension, currently not required*/
				if (((rules_info->encoding_profile) & 0x00000001U) == 0x1U)
				{
					
					FourBytesToUlong(encoding_descriptor_payload, &encoding_profile_extension);
					encoding_descriptor_payload += 4U;
				}
				break;

			default:
				status = DPG_STATUS_NOT_SUPPORTED;
				ATM_XERR_GO_ZERO("Invalid data format. Rules evaluation will not be performed.");	
				break;

		}
		read_payload    +=data_len;
		total_bytes_read += data_len;
		total_bytes_read +=3U; /* for data_format and length */
	}

	/*verify we recieved an encoding profile*/
	ATM_XERR_AB((rules_info->encoding_profile) != DPG_ENCODING_PROFILE_ILLEGAL);
	ATM_LOG_LOW_REPORT_2("Found data_format =%d, with encoding profile 0x%x",
                        *rules_data_format, rules_info->encoding_profile);
	
	ATM_EXIT_POINT
	return status;	
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] obj
    @param[out] sa_array
    @param[in,out] array_size
    @return 
*/
static SYSTEM_STATUS ParseCampaignRulesData(DPG_CAMPAIGN_RULES_INFO		*obj,
											ATM_COMMON_AD_ENTRY_DATA	*sa_array,
											uint16_t					*array_size,
											SYSTEMLOCATOR_Handle SourceLocator)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(ParseCampaignRulesData)
    SYSTEM_STATUS					status;
    SYSTEM_STATUS					temp_status;
	DPG_PARSER_MAIN_DESCRIPTOR_INFO	main_descriptor_info;
    uint8_t							num_spots;
	bool							to_commit                        = false;
	bool							is_open_clash_groups_transaction = false;
	bool							is_open_context_transaction      = false;
  
	ATM_LOG_LOW_REPORT_1("Start, array_size: %d", *array_size);
	/*initialize main_descriptor_info*/
	main_descriptor_info.break_id=0u;
	main_descriptor_info.live_clash_descriptor=0u;
	main_descriptor_info.live_clash_descriptor_length=0u;

    /*jump over version (8 bits)*/
	obj->pos += 1U;
	
	/*read availid (32 bits)*/
	obj->avail_id = ((uint32_t)obj->payload[obj->pos+0U] << 24U) +
					((uint32_t)obj->payload[obj->pos+1U] << 16U) +
					((uint32_t)obj->payload[obj->pos+2U] <<  8U) +
					 (uint32_t)obj->payload[obj->pos+3U];

    /*jump over availid (32 bits)*/
    obj->pos += 4U;

    /*read syntaxVersion (4 bits)*/
    status = CheckSyntaxVersion(&(obj->payload[obj->pos]));
    ATM_XERR_GO_P(status, DPG_STATUS_OK);

    /*jump over syntaxVersion (4 bits) and reserved (4 bits)*/
    obj->pos += 1U;
  
    /*read num of spots (8 bits)*/
    num_spots = obj->payload[obj->pos];

    /*jump over numSpots (8 bits)*/
    obj->pos += 1U;

    ATM_LOG_LOW_REPORT_1("number of spots:[%d]",num_spots);
    ATM_XERR_CHECK_RAISE((num_spots != 0U), status, DPG_STATUS_ERROR);	/*no spots. exit parser*/

	status = DPG_CLASH_GROUPS_BeginTransaction(obj->cursor_handle);
	ATM_XERR_GO_P(status, DPG_STATUS_OK);
	is_open_clash_groups_transaction = true;

	status = DPG_CONTEXT_BeginTransaction(obj->context_handle);
	ATM_XERR_GO_P(status, DPG_STATUS_OK);
	is_open_context_transaction = true;

    main_descriptor_info.inactivity_descriptor_present = false;
	DPG_PARSER_GetMainDescriptorInfo(obj->payload, &main_descriptor_info);
	obj->break_id						= main_descriptor_info.break_id; 
	obj->live_clash_descriptor_length	= main_descriptor_info.live_clash_descriptor_length;
	obj->live_clash_descriptor			= main_descriptor_info.live_clash_descriptor;
    obj->inactivity_period_primary      = main_descriptor_info.inactivity_period_primary;
    obj->inactivity_period_secondary    = main_descriptor_info.inactivity_period_secondary;
    obj->inactivity_descriptor_present  = main_descriptor_info.inactivity_descriptor_present;

    if (InactivityCappingFeatureEnabled == true)
    {
        InactivityProcessing(obj);
    }

    if ((false == inactivePeriodCapped) || (false == InactivityCappingFeatureEnabled))
    {
        ATM_LOG_LOW_REPORT_0("Box not capped due to activity, will try to find spot.");

    	status = FindSpot(obj, num_spots, sa_array, array_size,SourceLocator);
    	ATM_XERR_GO_P(status, DPG_STATUS_OK);

        status = NotifyAdsInUse(sa_array, (*array_size));
    	ATM_XERR_GO_P(status, DPG_STATUS_OK);

    	to_commit = true;
    }

	ATM_EXIT_POINT
	ATM_LOG_LOW_REPORT_2("End, status: 0x%x, array_size: %d", status, *array_size);
	if (is_open_clash_groups_transaction == true)
	{
		temp_status = DPG_CLASH_GROUPS_EndTransaction(obj->cursor_handle, to_commit); 
		ATM_XDEBUG_CHECK_P(temp_status, DPG_STATUS_OK);
		status = (status == DPG_STATUS_OK) ? temp_status : status;
	}
	if (is_open_context_transaction == true)
	{
		temp_status = DPG_CONTEXT_EndTransaction(obj->context_handle, to_commit); 
		ATM_XDEBUG_CHECK_P(temp_status, DPG_STATUS_OK);
		status = (status == DPG_STATUS_OK) ? temp_status : status;
	}

    return (status);
}


/*---------------------------------------------------------------------------*/
/** @brief     Determines whether box SAs should be capped due to user
               inactivity.
    @param[in] rules_info  inactivity_descriptor rule.
    @return    void
*/
static void InactivityProcessing(const DPG_CAMPAIGN_RULES_INFO *rules_info)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(InactivityProcessing)
    SYSTEM_STATUS               status                      = DPG_STATUS_OK;
    SYSTEMTIME_TIMEDATE         system_time                 = 0U;
    static uint16_t             inactivity_duration_rule    = 0xFFFF;
    ATM_COMMON_CONTEXT_TYPE     context_type                = E_ATM_COMMON_CONTEXT_TYPE_INVALID;

    if (INACTIVITY_SC_ENABLED == InactivityCappingSCEnabled)
    {
        status = DPG_CONTEXT_GetContextType(rules_info->context_handle,&context_type);  	ATM_XERR_GO_P(status, DPG_STATUS_OK);
        if (E_ATM_COMMON_CONTEXT_TYPE_GLOBAL == context_type)
        {
            status = SYSTEMTIME_GetTime(&system_time);
            ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, DPG_STATUS_ERROR);

            /* If we have never received a inactivity tule withing this session */
            if (InactivityCappingSessionAlreadyStarted == false)
            {
                /* Process inacivity rule (not really a rule, more like a time). */
                if (rules_info->inactivity_descriptor_present)
                {
                    /* Part 1 - Obtain and process new rule. */
                    /* Determine which household box we are. */
                    if (RuleToUse == INACTIVITY_TYPE_PRIMARY)
                    {
                        inactivity_duration_rule = rules_info->inactivity_period_primary;
                        ATM_LOG_LOW_REPORT_1("This is the primary box, the rule is %u.", inactivity_duration_rule);
                    }
                    else
                    {
                        inactivity_duration_rule = rules_info->inactivity_period_secondary;
                        ATM_LOG_LOW_REPORT_1("This is the secondary box, the rule is %u.", inactivity_duration_rule);
                    }
                    InactivityCappingSessionAlreadyStarted = true;
                    ATM_LOG_MIL_DYNAMIC_SPLICING_INACTIVITY_CAP_VALUE(RuleToUse,inactivity_duration_rule);
                    if (inactivity_duration_rule != 0xFFFF)
                    {
                        ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_STARTED(rules_info->context_handle,inactivity_duration_rule);
                    }

                }
                else
                {
                    ATM_LOG_LOW_REPORT_0("There was no inactivity rule present.");
                }
            }
            /* Part 2 - Action the rule. */

            /* If we have received an inactivty rule before within this session OR this is the first time we reveived an inactivity rule */
            if ( (InactivityCappingSessionAlreadyStarted == true) || (rules_info->inactivity_descriptor_present) )
            {
                    if (0xFFFF != inactivity_duration_rule)
                    {
                        /* Is inactivity capping enabled? Check rule, smart card and ignore a rule that is zero. */
                        if (system_time >= (tStart + (SYSTEMTIME_TIMEDATE)inactivity_duration_rule))
                        {                      
                            inactivePeriodCapped = true;                            
                            ATM_LOG_LOW_REPORT_0("Box is capped due to user inactivity.");
                            ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_STOPPED(rules_info->context_handle,inactivity_duration_rule);
                            f_inactivity_time= system_time - (tStart + (SYSTEMTIME_TIMEDATE)inactivity_duration_rule);
                        }
                        else
                        {
                            inactivePeriodCapped = false;
                            ATM_LOG_LOW_REPORT_2("Inactivity period monitoring inactive period active. rule = 0x%x, smartcard = %d", inactivity_duration_rule, InactivityCappingSCEnabled);
                        }                            
                    }
                    else
                    {
                        ATM_LOG_LOW_REPORT_0("Capping disabled due to 0xFFFF value in descriptor.");
                        ATM_LOG_MIL_DYNAMIC_INACTIVE_CAPPING_DISABLED(rules_info->context_handle);
                        /* Let's completely disable inactivty capping for this session */
                        InactivityCappingSCEnabled = INACTIVITY_SC_DISABLED;
                    }
            }
        }
        else
        {
            ATM_LOG_LOW_REPORT_0("Session not live, not processing inactivity period.");
            inactivePeriodCapped = false;
        }
    }
    else
    {
        ATM_LOG_LOW_REPORT_0("Inactivity capping disabled, not processing inactivity period.");
        inactivePeriodCapped    = false;
    }

    ATM_EXIT_POINT

    /* If status is not okay ignore capping and continue as normal. */
    if (false == SYSTEM_STATUS_IS_OK(status))
    {
        ATM_LOG_ERROR_1("status = 0x%x, disabling inactivity capping.", status);
        inactivePeriodCapped = false;
    }

    return;
}

/*---------------------------------------------------------------------------*/
/** @brief     Reports using UAM that an SA was capped due to user inacivity.
    @param[in] rules_info
    @return    status
*/
static SYSTEM_STATUS InactivityCappedReportToUAM(const DPG_CAMPAIGN_RULES_INFO *rules_info,SYSTEMLOCATOR_Handle SourceLocator)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(InactivityCappedReportToUAM)

    SYSTEM_STATUS                status             = DPG_STATUS_OK;
    ATMLIB_MPL_REPORT_ASSET_INFO ad_mpl_report_info;

    ATM_LOG_LOW_REPORT_1("Reporting to UAM box capped due to inactivity. id = %u", rules_info->avail_id);
    /* Report to UAM */
    ad_mpl_report_info.nAvailID         = rules_info->avail_id;
    ad_mpl_report_info.nSourceLocator = SourceLocator;
    ad_mpl_report_info.viewingEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_INACTIVE_NOW_CAPPED;

    status = ATMLIB_MPL_REPORT_NotifyAssetState(&ad_mpl_report_info);
    ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

    ATM_EXIT_POINT

    status = (SYSTEM_STATUS_IS_OK(status)) ? DPG_STATUS_OK : DPG_STATUS_ERROR;

    return status;
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] obj
    @param[out] sa_array
    @param[in,out] array_size
    @return 
*/
static SYSTEM_STATUS FindSpot(DPG_CAMPAIGN_RULES_INFO		*obj,
							 uint8_t						num_spots,
							 ATM_COMMON_AD_ENTRY_DATA		*sa_array,
							 uint16_t						*array_size,
							 SYSTEMLOCATOR_Handle SourceLocator)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(FindSpot)
	SYSTEM_STATUS	status = DPG_STATUS_NOT_FOUND;
	uint8_t			num_subst_options;
	bool			exclude_live_campaign;
	uint8_t			ordered_list_eval_mode;
	uint32_t		spot_duration;
	uint16_t		current_array_size = 0U;
	uint8_t			temp_array_size;
	uint8_t			i=0u;
	bool			is_found = true;

	ATM_LOG_LOW_REPORT_1("num_spots: %d", num_spots);
	while ( (i<num_spots) && (is_found == true) )
	{
		status = GetSpotDuration(obj->payload, &(obj->pos), &spot_duration);
		ATM_XERR_GO_P(status, DPG_STATUS_OK);

		/* exclude live campaign (bit# 4); (0 = false) */
		exclude_live_campaign = (((obj->payload[obj->pos] >> 4U) & 0x1U)==0u) ? false : true;

		/*ordered list eval mode (bit# 3)*/
		ordered_list_eval_mode = ((obj->payload[obj->pos] >> 3U) & 0x1U);
		/* ordered_list_eval_mode have to be 1 */
		ATM_XERR_CHECK_RAISE_P(ordered_list_eval_mode, 1U, status, DPG_STATUS_ERROR);

		/*additional 3 bits reserved - skip byte*/
		obj->pos += 1U;

		/*read num of substitutions*/
		num_subst_options = obj->payload[obj->pos];
		obj->pos += 1U;

		ATM_LOG_LOW_REPORT_4("spot:[%d], exclude_live_campaign[%d] ordered_list_eval_mode:[%d], num_subst_options:[%d]",
							  i, exclude_live_campaign, ordered_list_eval_mode, num_subst_options );

		temp_array_size = (uint8_t)((*array_size) - current_array_size);
		status = FindSubstOption(obj, num_subst_options, spot_duration, exclude_live_campaign, &(sa_array[current_array_size]), &temp_array_size,SourceLocator);
		ATM_XERR_GO_STR(((status == DPG_STATUS_OK)||(status == DPG_STATUS_NOT_FOUND)), "status", status);
		is_found = (status == DPG_STATUS_OK) ? true : false;
		current_array_size += temp_array_size;

		/*jump spot descriptor loop*/
		obj->pos += DPG_PARSER_JumpDescLoop(&(obj->payload[obj->pos]));
		i++;
	}

	*array_size = (is_found == true) ? current_array_size : 0u;

	while (i<num_spots)
	{
		obj->pos += DPG_PARSER_JumpSpot(&(obj->payload[obj->pos]));
		i++;
	}

	ATM_EXIT_POINT
    return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] obj		
    @param[in] num_campaigns		
    @param[in] exclude_live_campaign		
    @param[out] sa_array		
    @param[in, out] array_size		
    @return DPG_STATUS_OK if ok, DPG_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS FindSubstOption(DPG_CAMPAIGN_RULES_INFO	*obj,
									 uint8_t					num_subst_options,
									 uint32_t					duration_in_millisec,
									 bool						exclude_live_campaign,
									 ATM_COMMON_AD_ENTRY_DATA	*sa_array,
									 uint8_t					*array_size,
									 SYSTEMLOCATOR_Handle SourceLocator)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(FindSubstOption)
	SYSTEM_STATUS	status = DPG_STATUS_NOT_FOUND;
	uint32_t		accumulated_duration;
	uint8_t			num_sa_in_spot;
	uint8_t			temp_array_size = 0U;
	uint8_t			i = 0U;
	uint8_t			j;
	bool			is_found = false;

	ATM_LOG_LOW_REPORT_3("num_subst_options: %d, duration_in_millisec: %d, exclude_live_campaign: %d",
                          num_subst_options, duration_in_millisec, exclude_live_campaign);
	while ( (i<num_subst_options) && (is_found == false) )
	{
		num_sa_in_spot = obj->payload[obj->pos];
		obj->pos += 1U;

		temp_array_size = *array_size;
		status = FindSAsForSpot(obj, num_sa_in_spot, exclude_live_campaign, duration_in_millisec, sa_array, &temp_array_size,SourceLocator);
		ATM_XERR_GO_STR(((status == DPG_STATUS_OK)||(status == DPG_STATUS_NOT_FOUND)), "status", status);
		if (status == DPG_STATUS_OK)
		{ /* check that the sum of all SA's equals the spot duration (some deviation allowed) */
			accumulated_duration = 0U;
			for (j=0U; j<temp_array_size; j++)
			{
				if(sa_array[j].ad_type == E_ATM_COMMON_AD_TYPE_LIVE)
				{
					ATM_LOG_LOW_REPORT_1("Spot Contains Live Campaign: %d, Accumulated Duration will not be confirmed",sa_array[j].campaign_id);
					accumulated_duration = duration_in_millisec;
					break;
				}
				accumulated_duration += sa_array[j].duration;
			}
			is_found = CompareAccumulatedDurationWithDuration(accumulated_duration, duration_in_millisec);
			if (is_found == false)
			{
			       /* Clear clash groups */
				status = DPG_CLASH_GROUPS_EndTransaction(obj->cursor_handle, false);	ATM_XERR_GO_P(status, DPG_STATUS_OK);
				status = DPG_CLASH_GROUPS_BeginTransaction(obj->cursor_handle);			ATM_XERR_GO_P(status, DPG_STATUS_OK);
				/* Clear context */
				status = DPG_CONTEXT_EndTransaction(obj->context_handle, false);		ATM_XERR_GO_P(status, DPG_STATUS_OK);
				status = DPG_CONTEXT_BeginTransaction(obj->context_handle);				ATM_XERR_GO_P(status, DPG_STATUS_OK);
			}
		}
		else /* status == DPG_STATUS_NOT_FOUND */
		{
			/* commit transaction if live clash descriptor is available*/
			if(obj->live_clash_descriptor_length > 0u)
			{
				status = DPG_CLASH_GROUPS_EndTransaction(obj->cursor_handle, true);
				ATM_XERR_GO_P(status, DPG_STATUS_OK);
				status = DPG_CLASH_GROUPS_BeginTransaction(obj->cursor_handle);
				ATM_XERR_GO_P(status, DPG_STATUS_OK);
			}
			/* Clear context */
			status = DPG_CONTEXT_EndTransaction(obj->context_handle, false);
			ATM_XERR_GO_P(status, DPG_STATUS_OK);
			status = DPG_CONTEXT_BeginTransaction(obj->context_handle);
			ATM_XERR_GO_P(status, DPG_STATUS_OK);
		}
		/* jump sub descriptor loop*/
		obj->pos += DPG_PARSER_JumpDescLoop(&(obj->payload[obj->pos]));
		i++;
	}
	while (i<num_subst_options)
	{
		obj->pos += DPG_PARSER_JumpSubstOption(&(obj->payload[obj->pos]));
		i++;
	}

	ATM_EXIT_POINT
	*array_size = (is_found == true) ? temp_array_size : 0u;
	status = (is_found == true) ? status : DPG_STATUS_NOT_FOUND;
    return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] obj		
    @param[in] num_campaigns		
    @param[in] exclude_live_campaign		
    @param[out] sa_array		
    @param[in, out] array_size		
    @return DPG_STATUS_OK if ok, DPG_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS FindSAsForSpot(DPG_CAMPAIGN_RULES_INFO		*obj,
									uint8_t						num_sa_in_spot,
									bool						exclude_live_campaign,
									uint32_t					duration_in_millisec,
									ATM_COMMON_AD_ENTRY_DATA	*sa_array,
									uint8_t						*array_size,
									SYSTEMLOCATOR_Handle SourceLocator)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(FindSAsForSpot)
	SYSTEM_STATUS	status = DPG_STATUS_NOT_FOUND;
	uint8_t			num_campaigns;
	uint8_t			i=0U;
	bool			is_found = false;

	ATM_LOG_LOW_REPORT_1("num_sa_in_spot: %d", num_sa_in_spot);
	if ((*array_size) >= num_sa_in_spot)
	{
		is_found = true;
		while ( (i<num_sa_in_spot) && (is_found == true) )
		{
			num_campaigns = obj->payload[obj->pos];
			obj->pos += 1U;

			status = FindSAFromCampList(obj, num_campaigns, exclude_live_campaign, duration_in_millisec, num_sa_in_spot, &(sa_array[i]),SourceLocator);
			ATM_XERR_GO_STR(((status == DPG_STATUS_OK)||(status == DPG_STATUS_NOT_FOUND)), "status", status);
			is_found = (status == DPG_STATUS_OK) ? true : false;
			i++;
		}
	}
	while (i<num_sa_in_spot)
	{
		obj->pos += DPG_PARSER_JumpCampsLoop(&(obj->payload[obj->pos]));
		i++;
	}

	ATM_EXIT_POINT
	*array_size = (is_found == true) ? num_sa_in_spot : 0u;
    return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in, out] obj					The campaign rules info object, just the 
											pos in the payload is out param
    @param[in] num_campaigns			Number of campaigns in the list	
    @param[in] exclude_live_campaign		
    @param[out] sa_info					The substitution asset info
    @return DPG_STATUS_OK if ok, DPG_STATUS_ERROR otherwise
*/
static SYSTEM_STATUS FindSAFromCampList(DPG_CAMPAIGN_RULES_INFO		*obj,
										uint8_t						num_campaigns,
										bool						exclude_live_campaign,
										uint32_t					duration_in_millisec,
										uint8_t						num_sa_in_spot,										
										ATM_COMMON_AD_ENTRY_DATA	*sa_info,
										SYSTEMLOCATOR_Handle SourceLocator)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(FindSAFromCampList)
	SYSTEM_STATUS				status = DPG_STATUS_NOT_FOUND;
	DPG_PARSER_CAMP_INFO		campaign_info;
	uint8_t						i=0U;
	bool						is_found = false;
	bool						is_clashed = false;
    errno_t                     rc;

    rc = memset_s(&campaign_info,sizeof(DPG_PARSER_CAMP_INFO), 0,sizeof(DPG_PARSER_CAMP_INFO));
    ATM_XERR_GO(rc == EOK);

	ATM_LOG_LOW_REPORT_1("num_campaigns: %d", num_campaigns);
	while ( (i<num_campaigns) && (is_found == false) )
	{
		obj->pos += DPG_PARSER_ParseCampDescriptor(&(obj->payload[obj->pos]), &campaign_info);
		ATM_LOG_LOW_REPORT_1("Start handling campaign id: %u", campaign_info.campaign_id);
		if (ATMLIB_MPL_Blacklist_IsCampaignBlacklisted(campaign_info.campaign_id) == false)
		{
			status = DPG_CLASH_GROUPS_TestClashDescriptor(obj->cursor_handle, obj->break_id,
														 campaign_info.clash_descriptor_length, 
														 campaign_info.clash_descriptor, 
														 &is_clashed);
			ATM_XERR_GO_P(status, DPG_STATUS_OK);

			if (is_clashed == false)
			{
				status = GetSAInfo(obj, 
									exclude_live_campaign, 
									duration_in_millisec, 
									num_sa_in_spot, 
									&campaign_info, 
									sa_info,
									SourceLocator);
				ATM_XERR_GO_STR(((status == DPG_STATUS_OK)||(status == DPG_STATUS_NOT_FOUND)), "status", status);
				is_found = (status == DPG_STATUS_OK) ? true : false;
			}
			else
			{
			     ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_CLASHGROUP(obj->avail_id,campaign_info.campaign_id);
			}
		}
		else
		{
			ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_BLACKLISTED(obj->avail_id,campaign_info.campaign_id);
			ATM_LOG_LOW_REPORT_0("Campaign is Blacklisted");
		}
		i++;
	}
	while (i<num_campaigns)
	{
		obj->pos += DPG_PARSER_JumpCampDescriptor(&(obj->payload[obj->pos]));
		i++;
	}

	if (is_found == true)
	{	/* add clash groups info from campaign (either SA or Live campaign) */
		if ( (sa_info->ad_type == E_ATM_COMMON_AD_TYPE_SUBSTITUTION) || (sa_info->ad_type == E_ATM_COMMON_AD_TYPE_LIVE) )
		{
			status = DPG_CLASH_GROUPS_AddClashDescriptor(obj->cursor_handle, obj->break_id,
														campaign_info.clash_descriptor_length, 
														campaign_info.clash_descriptor);
			ATM_XERR_GO_P(status, DPG_STATUS_OK);
		}
		else
		{
			status = DPG_STATUS_ERROR;
		}
	}
	else
	{	
		/* live clash main descriptor - incase no campaign was selected (not even live campaign) */
		status = DPG_CLASH_GROUPS_AddClashDescriptor(obj->cursor_handle, obj->break_id,
											obj->live_clash_descriptor_length,
											obj->live_clash_descriptor);
		ATM_XERR_GO_P(status, DPG_STATUS_OK);
		status = DPG_STATUS_NOT_FOUND;
	}

	ATM_EXIT_POINT
    return (status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] obj		
    @param[in] exclude_live_campaign		
    @param[in] campaign_info		
    @param[out] sa_info		
    @return DPG_STATUS_OK if suitable substitution asset found, 
			DPG_STATUS_NOT_FOUND if suitable substitution asset was not found,
			DPG_STATUS_ABORTED if process aborted,
			DPG_STATUS_ERROR on error
*/
static SYSTEM_STATUS GetSAInfo(const DPG_CAMPAIGN_RULES_INFO	*obj,
							   bool						exclude_live_campaign,
							   uint32_t					duration_in_millisec,
							   uint8_t						num_sa_in_spot,									   
							   const DPG_PARSER_CAMP_INFO		*campaign_info,
							   ATM_COMMON_AD_ENTRY_DATA	*sa_info,
							   SYSTEMLOCATOR_Handle sourceLocator)
/*---------------------------------------------------------------------------*/
{
    ATM_DEBUG_DEFINE_FUNC(GetSAInfo)
    SYSTEM_STATUS                   status = DPG_STATUS_OK;
    uint32_t                        *ad_instances_array=NULL;
    uint32_t                        num_ad_instances = MaxAdInstancesInCampaign;
    uint32_t                        num_copy_rotation_ad_instances =MaxCopyRotationAdInstancesInCampaign;
    CAMPMAN_CAMPAIGN_TYPE           campaign_type; 
    CAMPMAN_CAMPAIGN_LIMITATIONS    campaign_limitations;
    AD_CONTENT_INFO                 content_info;
    int                             i=0;
    bool                            is_found = false;
    bool                            is_aborted;
    DPG_CONTEXT_CAMPAIGN_LIMITATION_CHECK		limitation_check;
    bool                            duration_equal; 
    ATMLIB_MPL_REPORT_ASSET_INFO    ad_mpl_report_info;
    bool                            is_copy_rotation_campaign = false;
    CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR   *copy_rotation = NULL;
    uint32_t                        num_copy_rotation_desc = 0U;
    uint32_t                        rotation_method_index = 0U;      /*This is used to store the current order Index of the asset selected*/
    SYSTEMTIME_TIMEDATE             system_time;
    int                             select_index = -1;
    uint32_t                        last_played_ad_id = 0U;
    uint32_t                        internal_selected_instance_id = 0U;
    uint32_t                        internal_selected_ad_id = 0U;
    int32_t                         last_played_ad_order = -1;
    int32_t                         internal_selected_ad_order = -1;
    uint32_t                        ad_instance_id_index = 0U;
    uint32_t                        stored_ad_id_index = 0U;
    uint32_t                        ad_instance_id_array[MaxCopyRotationAdInstancesInCampaign];
    uint32_t                        num_selected_ad_instances = 0U;
    bool                            is_matching_instanceid_found = false;
    bool                            is_live_session = false;
    uint32_t                        selected_ad_id = 0U;
    uint8_t                         selected_ad_instance_id_index = 0U;
    bool                            is_instance_found = false;
    errno_t                         rc;

    /*before calling MPL's - check that request has not been aborted*/
    is_aborted = ATMLIB_API_IsRulesDataEvaluationAborted(obj->evaluation_handle);
    ATM_XERR_CHECK_RAISE_S(is_aborted == false, status, DPG_STATUS_ABORTED);
    
    status = CAMPMAN_GetCampaignInfo(campaign_info->campaign_id, &campaign_type, &campaign_limitations, &is_copy_rotation_campaign,&last_played_ad_id,&last_played_ad_order);
    ATM_XERR_CHECK_RAISE_S(status != CAMPMAN_STATUS_NOT_FOUND, status, DPG_STATUS_NOT_FOUND);
    ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, DPG_STATUS_ERROR);

    ATM_LOG_LOW_REPORT_5("campaign_id:[%ld], type:[%d] is_copy_rotation_camp = %d, last_played_ad_id = %u, last_played_ad_order = %u", campaign_info->campaign_id, campaign_type,is_copy_rotation_campaign,last_played_ad_id,last_played_ad_order);

    if (campaign_type == E_CAMPMAN_CAMPAIGN_TYPE_LIVE)
    {
        ATM_XERR_CHECK_RAISE_S(exclude_live_campaign == false, status, DPG_STATUS_NOT_FOUND);
        sa_info->campaign_id = campaign_info->campaign_id;
        sa_info->ad_type = E_ATM_COMMON_AD_TYPE_LIVE;
        sa_info->duration = duration_in_millisec;

        ATM_LOG_MIL_DYNAMIC_RULE_EVAL_NOSUBST(obj->avail_id, ATM_LOG_MIL_DYNAMIC_RULE_EVAL_LIVE_CAMPAIGN);
        
        ATM_LOG_LOW_REPORT_1("Reporting to UAM No-Substitution on Live-Campaign. campaign_id=%d", sa_info->campaign_id);
        /* Reporting Live-Campaign to UAM */
        ad_mpl_report_info.nAvailID = obj->avail_id;
        ad_mpl_report_info.viewingEventType = E_ATM_COMMON_VIEWING_EVENT_TYPE_LIVE_CAMPAIGN;
        ad_mpl_report_info.assetType = ATM_COMMON_ASSET_TYPE_MAIN;
        ad_mpl_report_info.nCampaignID = sa_info->campaign_id;
        ad_mpl_report_info.nSourceLocator=sourceLocator;
        is_found = true;
        status=ATMLIB_MPL_REPORT_NotifyAssetState(&ad_mpl_report_info);
        ATM_XERR_CHECK_RAISE_S(SYSTEM_STATUS_IS_OK(status), status, DPG_STATUS_ERROR);

    }
    else
    {
        status = DPG_CONTEXT_CheckLimitations(obj->context_handle, campaign_info->campaign_id, &campaign_limitations, &limitation_check, &is_live_session);
        ATM_XERR_CHECK_RAISE_P(status, DPG_STATUS_OK, status, DPG_STATUS_ERROR);

        switch(limitation_check)
        {
            case DPG_CAMPAIGN_LIMITATION_MAX_HOUSEHOLD_IMPRESSIONS:
                ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_HOUSEHOLD_CAP(obj->avail_id,campaign_info->campaign_id);
                break;

            case DPG_CAMPAIGN_LIMITATION_MAX_DAILY_IMPRESSIONS:
                ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_DAILY_CAP(obj->avail_id,campaign_info->campaign_id);
                break;

            case DPG_CAMPAIGN_LIMITATION_SPACING:
                ATM_LOG_MIL_DYNAMIC_SPLICING_CAMPAIGN_SPACING_CAP(obj->avail_id,campaign_info->campaign_id);
                break;

            case DPG_CAMPAIGN_LIMITATION_NONE:
                ATM_LOG_LOW_REPORT_1("No Capping limitation for campaign %d", campaign_info->campaign_id);
                break;

            default:
                    ATM_LOG_WARNING_1("Unknown limitation_check type: %d", limitation_check);
                break;

        }

        ATM_XERR_CHECK_RAISE_S(limitation_check == DPG_CAMPAIGN_LIMITATION_NONE, status, DPG_STATUS_NOT_FOUND);
        ATM_XERR_CHECK_RAISE(((campaign_type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION) || (campaign_type == E_CAMPMAN_CAMPAIGN_TYPE_PARENT)), status, DPG_STATUS_ERROR);
        if (campaign_info->content_id_flag == true)
        {   /*TBD - if content_id_flag ==1,  content_id is the ad_instance_id we should be using */
            ATM_LOG_LOW_REPORT_2("content_id_flag is set for campaign_id:[%ld]. content_id:[%d]",
                                  campaign_info->campaign_id, campaign_info->content_id);
        }
        /*before calling MPL's - check that request has not been aborted*/
        is_aborted = ATMLIB_API_IsRulesDataEvaluationAborted(obj->evaluation_handle);
        ATM_XERR_CHECK_RAISE_S(is_aborted == false, status, DPG_STATUS_ABORTED);
        /*For Normal campaigns there is no change in logic*/
        if (!is_copy_rotation_campaign)
        {
            ad_instances_array = (uint32_t*)MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pAdInstancesAllocator);
            ATM_XERR_CHECK_RAISE(ad_instances_array != NULL, status, ATM_STATUS_ERROR);

            status = CAMPMAN_GetAdInstances(campaign_info->campaign_id, obj->encoding_profile, obj->avail_id,
                                            ad_instances_array, &num_ad_instances); 
            ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, DPG_STATUS_ERROR);

            ATM_LOG_LOW_REPORT_2("Number of instances for campaign_id:[%ld] is [%ld]", campaign_info->campaign_id, num_ad_instances);

            while ( (i<num_ad_instances) && (is_found == false) )
            {
                /*before calling MPL's - check that request has not been aborted*/
                is_aborted = ATMLIB_API_IsRulesDataEvaluationAborted(obj->evaluation_handle);
                ATM_XERR_CHECK_RAISE_S(is_aborted == false, status, DPG_STATUS_ABORTED);
                status = ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID(ad_instances_array[i], 
                                  &content_info);
                if (status == ATMLIB_MPL_CONTENT_STATUS_OK)
                    
                {
                    ATM_LOG_LOW_REPORT_1("Found suitable ad info for ad instance:[%d]", ad_instances_array[i]); 
                    sa_info->campaign_id    = campaign_info->campaign_id;
                    /*  sa_info->ad_id          = 0;        not needed*/
                    sa_info->ad_instance_id = content_info.nAdInstanceID;
                    sa_info->duration       = DurationFromPTS(&(content_info.nInPts), &(content_info.nOutPts));
                    sa_info->ad_type        = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
                    rc = memcpy_s(&(sa_info->syslocator_handle), sizeof(SYSTEMLOCATOR_Handle), &(content_info.hSystemLocator), sizeof(SYSTEMLOCATOR_Handle));
                    ATM_XERR_GO(rc == EOK);
                    rc = memcpy_s(&(sa_info->in_pts), sizeof(xint64_t), &(content_info.nInPts), sizeof(xint64_t));
                    ATM_XERR_GO(rc == EOK);
                    rc = memcpy_s(&(sa_info->out_pts), sizeof(xint64_t), &(content_info.nOutPts), sizeof(xint64_t));
                    ATM_XERR_GO(rc == EOK);
                    is_found = true;
                }
                i++;
            }   /* while */
        }
        else
        {
            if (is_live_session)
            {
                /*Retreive the Instances and Copy Rotation information based on order value in Live and Recording*/
                status = CAMPMAN_GetAdInstancesAndCopyRotationInfo_cache_Live(campaign_info->campaign_id,&copy_rotation,&num_copy_rotation_desc,obj->encoding_profile,&ad_instances_array,&num_copy_rotation_ad_instances,&last_played_ad_id,&last_played_ad_order);
                ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, DPG_STATUS_ERROR);
            }
            else
            {
                /*Retreive the Instances and Copy Rotation information based on order value*/
                status = CAMPMAN_GetAdInstancesAndCopyRotationInfo_cache(campaign_info->campaign_id,&copy_rotation,&num_copy_rotation_desc,obj->encoding_profile,&ad_instances_array,&num_copy_rotation_ad_instances,&last_played_ad_id,&last_played_ad_order);
                ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, DPG_STATUS_ERROR);
            }
            ATM_LOG_LOW_REPORT_3("Number of instances for Copy Rotation campaign_id:[%ld] is [%ld] total rotation instaces [%ld]", campaign_info->campaign_id, num_copy_rotation_ad_instances,num_copy_rotation_desc);

            while ( (i<num_copy_rotation_ad_instances) && (is_found == false))
            {
                /*If the Rotation Method is Round Robin then the flow is as below*/
                if(copy_rotation[i].m_nRotation_Method == ROUND_ROBIN_ROTATION_METHOD)
                {
                    if(copy_rotation[i].m_nEnforceAllCopy == 1)
                    {
                        /*If the Enforce All copy set for campaign then check whether all the assets are downloaded of that campaign */
                        if(num_copy_rotation_ad_instances != num_copy_rotation_desc)
                        {
                            ATM_LOG_ERROR_0("All the assets are not downloaded for the targeted campaign");
                            break;
                        }
                    }
                    for(rotation_method_index = 0; rotation_method_index < num_copy_rotation_ad_instances; rotation_method_index++)
                    {
                        /*Based on the last played ad instance id select the next order value*/
                        if(last_played_ad_id == ad_instances_array[rotation_method_index])
                        {
                            select_index = rotation_method_index + 1U;
                            i = select_index;
                            is_instance_found = true;
                            ATM_LOG_LOW_REPORT_2("Last played ad_id = %u, found instance id = %u",last_played_ad_id,ad_instances_array[rotation_method_index]);
                            /*Selected asset is the last asset of campaign then again start with the first asset (Round Robin)*/
                            if(i >= num_copy_rotation_ad_instances)
                            {
                                i = 0U;
                                is_instance_found = true;
                                ATM_LOG_LOW_REPORT_0("Looping back to the first asset");
                            }
                            break;
                        }
				/* Default value for last_playsed_ad_order  is -1 */
                        else if((last_played_ad_order != -1 ) && ((uint8_t)last_played_ad_order == copy_rotation[rotation_method_index].m_nOrder))
                        {
                            select_index = rotation_method_index + 1U;
                            i = select_index;
                            is_instance_found = true;
                            ATM_LOG_LOW_REPORT_2("Last played ad_order = %u, found order value = %u",last_played_ad_order,copy_rotation[rotation_method_index].m_nOrder);
                            /*Selected asset is the last asset of campaign then again start with the first asset (Round Robin)*/
                            if(i >= num_copy_rotation_ad_instances)
                            {
                                i = 0U;
                                is_instance_found = true;
                                ATM_LOG_LOW_REPORT_0("Looping back to the first asset");
                            }
                            break;
                        }
                        else
                        {
                            /* Do Nothing*/
                        }
                    }
                    /*If the last played ad id = 0 then start from the first asset */
                    if(select_index == -1)
                    {
                        if (last_played_ad_id == 0)
                        {
                            i = 0U;
                            is_instance_found = true;
                            ATM_LOG_LOW_REPORT_0("select the first asset in the instances list");
                        }
                    }

                    if(!is_instance_found)
                    {
                        i = LastSelectedRRRotationInstanceIndex; 
                        if(i >= num_copy_rotation_ad_instances)
                        {
                            i = 0U;
                            ATM_LOG_LOW_REPORT_0("Looping back to the first asset");
                        }
                        ATM_LOG_LOW_REPORT_1("Previous Selected Order is removed from manifest = %d",LastSelectedRRRotationInstanceIndex);
                    }
                    LastSelectedRRRotationInstanceIndex = i;
                              
                }
                /*If the Rotation Method is Capped Rotation the flow is as below*/
                else if(copy_rotation[i].m_nRotation_Method == CAPPED_ROTATION_METHOD)
                {
                    if(copy_rotation[i].m_nEnforceAllCopy == 1)
                    {
                        /*If the Enforce All copy set for campaign then check whether all the assets are downloaded of that campaign */
                        if(num_copy_rotation_ad_instances != num_copy_rotation_desc)
                        {
                            ATM_LOG_ERROR_0("All the assets are not downloaded for the targeted campaign");
                            break;
                        }
                    }
                      
                    for(rotation_method_index = 0; rotation_method_index < num_copy_rotation_desc; rotation_method_index++)
                    {
                        ATM_LOG_LOW_REPORT_2("Number of used impressions = %d, maximum impression = %d",copy_rotation[rotation_method_index].m_nNumUsedImpressions,copy_rotation[rotation_method_index].m_nNumImpressions);
                        if((last_played_ad_order != -1 ) && ((uint8_t)last_played_ad_order == copy_rotation[rotation_method_index].m_nOrder) && ((copy_rotation[rotation_method_index].m_nNumUsedImpressions) < (copy_rotation[rotation_method_index].m_nNumImpressions)))
                        {
                           select_index = rotation_method_index;
                           i = select_index;
                           is_instance_found = true;
                           ATM_LOG_LOW_REPORT_3("Selecting same ad with Number of used impressions = %d, maximum impression = %d, select_index = %d",
                                                 copy_rotation[rotation_method_index].m_nNumUsedImpressions,copy_rotation[rotation_method_index].m_nNumImpressions,select_index);

                           /*If all the assets are not in available state for selected campaign then for the asset selected should check for the asset downloaded or not */
                           if(num_copy_rotation_desc != num_copy_rotation_ad_instances)
                           {
                                status = GetselectedAdInstancesId(copy_rotation[i].m_nNdsContentId,campaign_info->campaign_id,ad_instance_id_array,&num_selected_ad_instances);
                                ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
                           
                                for(ad_instance_id_index=0;ad_instance_id_index<num_selected_ad_instances;ad_instance_id_index++)
                                {
                                    for(stored_ad_id_index=0;stored_ad_id_index<num_copy_rotation_ad_instances;stored_ad_id_index++)
                                    {
                                        if(ad_instance_id_array[ad_instance_id_index] == ad_instances_array[stored_ad_id_index])
                                        {
                                           i = stored_ad_id_index;
                                           ATM_LOG_LOW_REPORT_3("ad_instance_of_selected = %u, ad_instance_id = %u, ad_id_index = %u",ad_instance_id_array[ad_instance_id_index],ad_instances_array[stored_ad_id_index],stored_ad_id_index);
                                           is_matching_instanceid_found = true;
                                           break;
                                        }
                                    }
                                    if(is_matching_instanceid_found)
                                    {
                                        break;
                                    }
                                 }
                            }
                            break;
                            
                        }
                    }
                    /*If the last played ad id = 0 then start from the first asset */
                    if(select_index == -1)
                    {
                        if (last_played_ad_id == 0)
                        {
                            i = 0U;
                            is_instance_found = true;
                            ATM_LOG_LOW_REPORT_0("select the first asset in the instances list");
                        }
                        else
                        {
                            /*Else select the next asset as per capped rotation method*/
                            for(rotation_method_index = 0; rotation_method_index < num_copy_rotation_ad_instances; rotation_method_index++)
                            {
                                if(last_played_ad_id == ad_instances_array[rotation_method_index])
                                {
                                    i = rotation_method_index + 1U;
                                    is_instance_found = true;
                                    /*Selected asset is the last asset of campaign then again start with the first asset (Round Robin)*/
                                    if(i >= num_copy_rotation_ad_instances)
                                    {
                                        i = 0U;
                                        is_instance_found = true;
                                        ATM_LOG_LOW_REPORT_0("Looping back to the first asset");
                                    }
                                    break;
                                }
                                else if((last_played_ad_order != -1 ) && ((uint8_t)last_played_ad_order == copy_rotation[rotation_method_index].m_nOrder))
                                {
                                    i = rotation_method_index + 1U;
                                    is_instance_found = true;
                                    ATM_LOG_LOW_REPORT_2("Last played ad_order = %u, found order value = %u",last_played_ad_order,copy_rotation[rotation_method_index].m_nOrder);
                                    /*Selected asset is the last asset of campaign then again start with the first asset (Round Robin)*/
                                    if(i >= num_copy_rotation_ad_instances)
                                    {
                                        i = 0U;
                                        is_instance_found = true;
                                        ATM_LOG_LOW_REPORT_0("Looping back to the first asset");
                                    }
                                    break;
                                }
                                else
                                {
                                    /* Do Nothing*/
                                }
                            }
                        }
                    }
                    if(!is_instance_found)
                    {
                        i = LastSelectedCRRotationInstanceIndex;    
                        if(i >= num_copy_rotation_ad_instances)
                        {
                            i = 0U;
                            ATM_LOG_LOW_REPORT_0("Looping back to the first asset");
                        }
                        ATM_LOG_LOW_REPORT_1("Previous Selected Order is removed from manifest = %d",LastSelectedCRRotationInstanceIndex);
                    }

                    LastSelectedCRRotationInstanceIndex = i;
                    
                }
                else if(copy_rotation[i].m_nRotation_Method == DATE_TIME_ROTATION_METHOD)
                {
                    /*If the Rotation Method is Date Time Rotation the flow is as below*/
                    status = SYSTEMTIME_GetTime(&system_time);
                    ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

                    ATM_LOG_LOW_REPORT_1("Current system time = %u",system_time);

                    for(rotation_method_index = 0; rotation_method_index < num_copy_rotation_desc; rotation_method_index++)
                    {
                        if((system_time >= copy_rotation[rotation_method_index].m_nStartDateTime) && (system_time <= copy_rotation[rotation_method_index].m_nEndDateTime))
                        {
                            if((select_index == -1))
                            {
                                select_index = rotation_method_index;
                            }
                            /*If two assets are in the specified boundary then select the latest start time asset*/
                            else if(copy_rotation[select_index].m_nStartDateTime < copy_rotation[rotation_method_index].m_nStartDateTime)
                            {
                                 select_index = rotation_method_index;
                            }
                            else
                            {
                             /*Do Nothing*/
                            }
                        }
                        
                    }
                    i = select_index;

                   /*If all the assets are not in available state for selected campaign then for the asset selected matching boundary should check for the asset downloaded or not */
                   if(num_copy_rotation_desc != num_copy_rotation_ad_instances)
                   {
                        status = GetselectedAdInstancesId(copy_rotation[i].m_nNdsContentId,campaign_info->campaign_id,ad_instance_id_array,&num_selected_ad_instances);
                        ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

                        for(ad_instance_id_index=0;ad_instance_id_index<num_selected_ad_instances;ad_instance_id_index++)
                        {
                            for(stored_ad_id_index=0;stored_ad_id_index<num_copy_rotation_ad_instances;stored_ad_id_index++)
                            {
                                if(ad_instance_id_array[ad_instance_id_index] == ad_instances_array[stored_ad_id_index])
                                {
                                   i = stored_ad_id_index;
                                   ATM_LOG_LOW_REPORT_3("ad_instance_of_selected = %u, ad_instance_id = %u, ad_id_index = %u",ad_instance_id_array[ad_instance_id_index],ad_instances_array[stored_ad_id_index],stored_ad_id_index);
                                   is_matching_instanceid_found = true;
                                   break;
                                }
                                else
                                {
                                    i = -1;
                                }
                            }
                            if(is_matching_instanceid_found)
                            {
                                break;
                            }
                         }
                    }
                    /*If none of the assets are in the specified time boundary then move to the next targeted campaign in the rule*/
                    if(i == -1)
                    {
                        ATM_LOG_LOW_REPORT_0("None of the instance are in specified range for the targeted campaign move to next campaign");
                        break;
                    }
                }
                else
                {
                    ATM_LOG_ERROR_1("Unsupported Rotation Method = %d",copy_rotation[i].m_nRotation_Method);
                }
                /*before calling MPL's - check that request has not been aborted*/
                is_aborted = ATMLIB_API_IsRulesDataEvaluationAborted(obj->evaluation_handle);
                ATM_XERR_CHECK_RAISE_S(is_aborted == false, status, DPG_STATUS_ABORTED);
                status = ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID(ad_instances_array[i], 
                                                                  &content_info);
                if (status == ATMLIB_MPL_CONTENT_STATUS_OK)
                {
                    ATM_LOG_LOW_REPORT_1("Found suitable ad info for ad instance:[%d]", ad_instances_array[i]); 
                    if(copy_rotation[i].m_nRotation_Method == DATE_TIME_ROTATION_METHOD)
                    {
                        if(num_copy_rotation_desc != num_copy_rotation_ad_instances)
                        {
                            i = select_index;
                        }
                    }
                    if((copy_rotation[i].m_nRotation_Method == CAPPED_ROTATION_METHOD) || (copy_rotation[i].m_nRotation_Method == ROUND_ROBIN_ROTATION_METHOD))
                    {
                        if(num_copy_rotation_desc != num_copy_rotation_ad_instances)
                        {
                            status = GetselectedAdId(campaign_info->campaign_id,content_info.nAdInstanceID,&selected_ad_id);
                            ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);  

                            ATM_LOG_LOW_REPORT_2("selected_ad_id using instance id = %u, ad_instance_id = %u",selected_ad_id,content_info.nAdInstanceID);

                            for(selected_ad_instance_id_index = 0U;selected_ad_instance_id_index < num_copy_rotation_desc;selected_ad_instance_id_index++)
                            {
                                if(copy_rotation[selected_ad_instance_id_index].m_nNdsContentId == selected_ad_id)
                                {
                                   i = selected_ad_instance_id_index;                             
                                   ATM_LOG_LOW_REPORT_2("selected_ad_id = %u, ad_id_index = %u",selected_ad_id,selected_ad_instance_id_index);
                                   break;
                                }
                            }
                            
                        }
                    }
                    sa_info->campaign_id    = campaign_info->campaign_id;
                    sa_info->ad_id          = copy_rotation[i].m_nNdsContentId;
                    sa_info->ad_instance_id = content_info.nAdInstanceID;
                    sa_info->duration       = DurationFromPTS(&(content_info.nInPts), &(content_info.nOutPts));
                    sa_info->ad_type        = E_ATM_COMMON_AD_TYPE_SUBSTITUTION;
                    rc = memcpy_s(&(sa_info->syslocator_handle), sizeof(SYSTEMLOCATOR_Handle), &(content_info.hSystemLocator), sizeof(SYSTEMLOCATOR_Handle));
                    ATM_XERR_GO(rc == EOK);
                    rc = memcpy_s(&(sa_info->in_pts), sizeof(xint64_t), &(content_info.nInPts), sizeof(xint64_t));
                    ATM_XERR_GO(rc == EOK);
                    rc = memcpy_s(&(sa_info->out_pts), sizeof(xint64_t), &(content_info.nOutPts), sizeof(xint64_t));
                    ATM_XERR_GO(rc == EOK);
                    is_found = true;
                    /*Store the selected instance id ,nds content idand selected ad order to update in local campaign list*/
                    internal_selected_instance_id = content_info.nAdInstanceID;
                    internal_selected_ad_id = copy_rotation[i].m_nNdsContentId;
                    internal_selected_ad_order = (int32_t)copy_rotation[i].m_nOrder;
                }
                i++;
            }   /* while */
        }
        /* in case of one sa per spot we need to check spot duration against sa duration and to continue the search for proper campaign in the case durations does not match.
        This will not work for multiple sa per spot as in this case we will need accumulative duration of all sa's to validate duration (this is done in the substitution option loop) */
        if ((is_found == true) && (num_sa_in_spot == 1U))   
        {
            duration_equal = CompareAccumulatedDurationWithDuration(duration_in_millisec, sa_info->duration);
            if (duration_equal == false)
            {
                ATM_LOG_WARNING_2("duration of sa [%u] is different from total spot duration [%u]", sa_info->duration, duration_in_millisec);
                ATM_LOG_MIL_DYNAMIC_SPLICING_DURATION_MISMATCH(obj->avail_id,sa_info->ad_instance_id);
                is_found = false;
            }
        }   
        if (is_found == true)
        {
            ATM_LOG_MIL_DYNAMIC_SPLICING_SELECTED_INSTANCE_INFO(obj->avail_id,sa_info->ad_instance_id,sa_info->campaign_id);
            /* add context limitations */
            status = DPG_CONTEXT_AddLimitations(obj->context_handle, campaign_info->campaign_id, &campaign_limitations);
            ATM_XERR_GO_P(status, DPG_STATUS_OK);

            /*Updates Internal last played Ad id and Number of used impressions in the list*/
            status = CAMPMAN_UpdateLocalImpressionsAndLastPlayedAdIdAndAdOrder(campaign_info->campaign_id,internal_selected_ad_id,internal_selected_instance_id,internal_selected_ad_order);
            ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, DPG_STATUS_ERROR);
        }
    }

    status = (is_found == true) ? DPG_STATUS_OK : DPG_STATUS_NOT_FOUND;

    ATM_EXIT_POINT
    
    if ((ad_instances_array != NULL)&&(is_copy_rotation_campaign == 0U))
    {
        (void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pAdInstancesAllocator, (void*)(ad_instances_array)); 
    }
    return (status);
}

/*===========================================================================*/
static void DPG_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_Init)
	SYSTEM_STATUS		  status = ATM_STATUS_OK;
	SYSTEMCONFIG_HANDLE	  file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	ATM_LOG_LOW_REPORT_0("start open file");

	/* read values from config */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);	


	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          DPG_CONFIG_FILE_SECTION_NAME, 
										  "MAX_AD_INSTANCES_IN_CAMPAIGN",
										  &MaxAdInstancesInCampaign);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_AD_INSTANCES_IN_CAMPAIGN from config, using default ");
		MaxAdInstancesInCampaign = DEFAULT_MAX_AD_INSTANCES_IN_CAMPAIGN;
	}
	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          DPG_CONFIG_FILE_SECTION_NAME, 
										  "MAX_AD_COPY_ROTATION_INSTANCES_IN_CAMPAIGN",
										  &MaxCopyRotationAdInstancesInCampaign);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_AD_COPY_ROTATION_INSTANCES_IN_CAMPAIGN from config, using default ");
		MaxCopyRotationAdInstancesInCampaign = DEFAULT_MAX_AD_COPY_ROTATION_INSTANCES_IN_CAMPAIGN;
	}

	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          DPG_CONFIG_FILE_SECTION_NAME, 
										  "DURATION_DEVIATION_MS",
										  &DurationDeviationMs);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read DURATION_DEVIATION_MS from config, using default ");
		DurationDeviationMs = DEFAULT_DURATION_DEVIATION_MS;
	}

	ATM_LOG_LOW_REPORT_0("set memory");

	pAdInstancesAllocator = MEMMAN_API_CreateAllocatorP(
										ATMLIB_GetMemPool(),
										( (uint32_t)sizeof(uint32_t) * MaxCopyRotationAdInstancesInCampaign),
										CAMPAIGN_INTERNAL_CACHE_LIMIT, 0U);

	ATM_XERR_CHECK_RAISE(pAdInstancesAllocator != NULL, status, ATM_STATUS_ERROR);	

	pAdCopyRotationAllocator = MEMMAN_API_CreateAllocatorP(
										ATMLIB_GetMemPool(),
										( (uint32_t)sizeof(CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR) * MaxCopyRotationAdInstancesInCampaign),
										CAMPAIGN_INTERNAL_CACHE_LIMIT, 0U);

	ATM_XERR_CHECK_RAISE(pAdCopyRotationAllocator != NULL, status, ATM_STATUS_ERROR);	


    /* Determine if inactivity capping feature is enabled in the config file. */
    status = SYSTEMCONFIG_GetBooleanValue(file_handle,
                                          DPG_CONFIG_FILE_SECTION_NAME, 
                                          "INACTIVITY_CAPPING_FEATURE_ENABLED",
                                          &InactivityCappingFeatureEnabled);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        ATM_LOG_ERROR_0("Failed to read INACTIVITY_CAPPING_FEATURE_ENABLED from config, using default.");
        InactivityCappingFeatureEnabled = true;
    }

    if (InactivityCappingFeatureEnabled)
    {
        ATM_LOG_LOW_REPORT_0("Inactivity feature enabled in config file.");

        /* Get from config file the smart card region bit used to detemine whether the incativity capping functionality is enabled. */
        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              "ATMLIB_CA_CONFIGURATION",
                                              "INACTIVITY_CAPPING_ENABLED_SC_BIT_START_LOCATION",
                                              &InactivityCapEnabledScBit);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("Failed to read INACTIVITY_CAPPING_ENABLED_SC_BIT_START_LOCATION from config, using default.");
            InactivityCapEnabledScBit = DEFAULT_INACTIVITY_CAPPING_ENABLED_SC_BIT;
        }


        /* Get from config file the smart card region bit used to detemine which rule to use for incativity capping functionality. */
        status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                              "ATMLIB_CA_CONFIGURATION",
                                              "INACTIVITY_CAPPING_RULE_SC_BIT_START_LOCATION",
                                              &InactivityCapRuleTypeScBit);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            ATM_LOG_ERROR_0("Failed to read INACTIVITY_CAPPING_RULE_SC_BIT_START_LOCATION from config, using default.");
            InactivityCapRuleTypeScBit = DEFAULT_INACTIVITY_CAPPING_RULE_SC_BIT;
        }
    }
    else
    {
        ATM_LOG_LOW_REPORT_0("Inactivity feature disabled in config file.");
    }


	ATM_EXIT_POINT
	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
        (void)SYSTEMCONFIG_CloseFile(file_handle);
	}
	return;

}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS CheckSyntaxVersion(const uint8_t * payload)
{
	ATM_DEBUG_DEFINE_FUNC(CheckSyntaxVersion)
	SYSTEM_STATUS status = DPG_STATUS_OK;
  
	ATM_LOG_LOW_REPORT_1("syntax version:[0x%x]",  (payload[0] >> 4));
	/*compare with syntax version*/
	if ((payload[0] >> 4U) != SYNTAX_VERSION)
	{
		ATM_LOG_ERROR_2("Syntax version:[0x%x] is NOT supported. Should be:[0x%x]",
								(payload[0] >> 4), (SYNTAX_VERSION));
		status = DPG_STATUS_NOT_SUPPORTED;
	}
	return(status);
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS GetSpotDuration(const uint8_t *payload, uint32_t *pos, uint32_t *spot_duration)
{
	ATM_DEBUG_DEFINE_FUNC(GetSpotDuration)
	SYSTEM_STATUS	status = DPG_STATUS_OK;
	uint16_t		duration_in_seconds;
	uint8_t			duration_in_frames;
	uint8_t			frame_rate;
	uint32_t		duration_in_millisec;
	uint32_t		i = *pos;

	/*read duration in seconds*/
	duration_in_seconds = (uint16_t)((uint16_t)(((uint16_t)payload[i]) << 8U) +
						   (uint16_t)(payload[i+1U]));
	i += 2U;

    /*read duration in frames*/
	duration_in_frames = payload[i];
	i++;
	*pos = i;

    /*frames per second (bit# 7, 6, 5)*/
    status = GetFrameRate(&(payload[i]), &frame_rate);
    ATM_XERR_GO_P(status, DPG_STATUS_OK);

	/*calculate duration in milli because we want to compare it with total duration of all Ads we added to the playlist array*/
	duration_in_millisec = (duration_in_seconds * MILLI_IN_SECONDS) + 
						   (((duration_in_frames % frame_rate) * MILLI_IN_SECONDS)/frame_rate); /*lint !e960 complex expression is OK */ 
	*spot_duration = duration_in_millisec;

	ATM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS GetFrameRate(const uint8_t *payload, uint8_t *frame_rate)
{
	ATM_DEBUG_DEFINE_FUNC(GetFrameRate)
	SYSTEM_STATUS status = DPG_STATUS_OK;
	uint8_t frame_rate_def;
	
	frame_rate_def = payload[0] >> 5U;
	
	switch(frame_rate_def)
	{
        case E_FRAME_RATE_25_FPS:
            *frame_rate = FRAME_RATE_25_FPS;
            break;
        case E_FRAME_RATE_30_FPS:
        case E_FRAME_RATE_30_DROP_FRAME:
            *frame_rate = FRAME_RATE_30_FPS;
            break;
        default:
            ATM_LOG_ERROR_1("Frame rate:[%d] is NOT supported", (frame_rate_def));
            status = DPG_STATUS_ERROR;
            break;
	}

	return status;
}
        		       
/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS NotifyAdsInUse(const ATM_COMMON_AD_ENTRY_DATA *ad_array, uint16_t ad_array_size)
{	
	ATM_DEBUG_DEFINE_FUNC(NotifyAdsInUse)
	SYSTEM_STATUS status;
	uint16_t	  i;
	
	for(i=0U; i<ad_array_size; i++)
	{
		status = CAMPMAN_NotifyAdInstanceInUse(ad_array[i].ad_instance_id);
		ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, DPG_STATUS_ERROR);
	}
	status = DPG_STATUS_OK;
		
	ATM_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static bool CompareAccumulatedDurationWithDuration(uint32_t acc_duration, uint32_t duration)
{
	uint32_t deviation;
	bool	 ret_val;
	
	if (acc_duration > duration)
	{
		deviation = acc_duration - duration;
	}
	else
	{
		deviation = duration - acc_duration;
	}
	
	ret_val = (deviation > DurationDeviationMs) ? false : true;
	return (ret_val);
}

/*---------------------------------------------------------------------------*/
static uint32_t DurationFromPTS(const xint64_t *in_pts, const xint64_t *out_pts)
{
	ATM_DEBUG_DEFINE_FUNC(DurationFromPTS)
	int32_t	 one_long = 0;
	uint32_t one_ulong = 0u;
	xint64_t wrap;
	xint64_t temp;
	xint64_t result;
	uint32_t duration = 0U;
	
	/*TBD - if PTS is 32 bits -> one_long=0*/
	/* wrap around after 33 bits */
	one_ulong = 0xFFFFFFFFU;
	one_long = 0x00000001;
	
	ATM_LOG_LOW_REPORT_4("in_pts:[%d,%u], out_pts:[%d,%u]", xint64_t_high(in_pts),  xint64_t_low(in_pts),
															 xint64_t_high(out_pts), xint64_t_low(out_pts));
	
	wrap = i32_to_xint64_t(one_long, one_ulong);
	
	if (xint64_t_cmp(in_pts, out_pts) > 0)
	{
		temp = xint64_t_sub(&wrap, in_pts);
		result = xint64_t_add(&temp, out_pts);
	}
	else
	{
		result = xint64_t_sub(out_pts, in_pts);
	}

	/* Convert Duration From Mpeg 90KHz clock to milliseconds */
	duration = (uint32_t)(xint64_t_low(&result) / TICKS_PER_MILLISECOND);

	ATM_LOG_LOW_REPORT_1("duration from PTS:[%d]", duration);
	return (duration);
}

/*---------------------------------------------------------------------------*/
static void TwoBytesToUshort(const uint8_t *bts, uint16_t *val)
{
  *val = ((uint16_t)((uint16_t)bts[0]<<8) + (uint16_t)bts[1]);
}

/*---------------------------------------------------------------------------*/
static void FourBytesToUlong(const uint8_t *bts, uint32_t  *val)
{
  *val = (uint32_t)(((uint32_t)bts[0]<<24U) +
    ((uint32_t)bts[1]<<16U) +
    ((uint32_t)bts[2]<<8U) +
    (uint32_t)bts[3]);
}

/*---------------------------------------------------------------------------*/
static void PrintAdArrayData(const ATM_COMMON_AD_ENTRY_DATA *ad_array, uint16_t array_size)
{
	ATM_DEBUG_DEFINE_FUNC(PrintAdArrayData)
	uint16_t i;

	ATM_LOG_FN_ENTRY(); 
	ATM_LOG_LOW_REPORT_1("**** Ad array data size =%d ****\n", array_size);
	for (i = 0U; i < array_size; i++)
	{
		ATM_LOG_LOW_REPORT_10("AD:[%d]=ad_id:[%d],ad_instance_id:[%d],duration:[%d],syslocator_handle:[%d],ad_type:[%d],out_pts:[0x%x,0x%x],in_pts:[0x%x,0x%x]", 
			i,
			ad_array[i].ad_id,
			ad_array[i].ad_instance_id,
			ad_array[i].duration,
			ad_array[i].syslocator_handle,
			ad_array[i].ad_type,
			xint64_t_high((xint64_t*)&ad_array[i].out_pts),
			xint64_t_low((xint64_t*)&ad_array[i].out_pts),
			xint64_t_high((xint64_t*)&ad_array[i].in_pts),
			xint64_t_low((xint64_t*)&ad_array[i].in_pts));
	}
}
/*EOF*/
