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
#include "systemtime.h"
#include "atm_debug.h" 

/* project include files */
#include "campman_common.h"
#include "atmlib_common.h"
#include "campman.h"
#include "campman_search.h"
#include "atmlib_mpl_cat.h"
#include "atmlib_mpl_content.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ENCODING_PROFILE_VIDEO_MASK				0xFFFF0000U
#define ENCODING_PROFILE_AUDIO_CODEC1_MASK 		0x0000E000U
#define ENCODING_PROFILE_AUDIO_CODEC2_MASK 		0x00001C00U

/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static ATMLIB_MPL_CAT_VIEW_HANDLE ViewCampaignsByID		            = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE ViewJoinByCampaignAds             = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE ViewCrdByID		                = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE ViewAdsOrder		                = ATMLIB_MPL_CAT_HANDLE_INVALID;
static ATMLIB_MPL_CAT_VIEW_HANDLE ViewJoinByCampaignAdsOrder		= ATMLIB_MPL_CAT_HANDLE_INVALID;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS FindCampaignByID(uint32_t						campaign_id,
									  ATMLIB_MPL_CAT_SELECT_RESULTS	*results);
static SYSTEM_STATUS FindCrdByID(uint32_t						campaign_id,
									  ATMLIB_MPL_CAT_SELECT_RESULTS	*results);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_SEARCH_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_SEARCH_Init)
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE view_spec_crd = ATMLIB_MPL_CAT_HANDLE_INVALID;    
	SYSTEM_STATUS	status;
	SYSTEM_STATUS	status_temp;

	ATM_LOG_FN_ENTRY();
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);												ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS);				ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_CMP_CAMPAIGN_ID);			ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewCampaignsByID);											ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_JOIN_ADS_CAI_INST);		ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_ADS_CAMPAIGN);				ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewJoinByCampaignAds);										ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_ADS);	                ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_ORDER);	                    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewAdsOrder);											    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_JOIN_ADS_CAI_INST);	    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_ADS_ROTATION_ORDER);	    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &ViewJoinByCampaignAdsOrder);	                            ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

    /* View on Campaign Recovery Data table */
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec_crd);											ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec_crd, ATMLIB_MPL_CAT_FILTER_TYPE_CRD);			    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec_crd, ATMLIB_MPL_CAT_SORT_TYPE_NONE);			        ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	status = ATMLIB_MPL_CAT_NewView(view_spec_crd, &ViewCrdByID);											    ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);


	ATM_EXIT_POINT	
	if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	/* free view_spec if needed */
		status_temp = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}

	if (view_spec_crd != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	/* free view_spec if needed */
		status_temp = ATMLIB_MPL_CAT_FreeViewspec(view_spec_crd);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
    
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;

	ATM_LOG_FN_EXIT(status);
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_SEARCH_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_SEARCH_Term)
	SYSTEM_STATUS	status;

	ATM_LOG_FN_ENTRY();

	status = ATMLIB_MPL_CAT_FreeView(ViewCampaignsByID);
	ATM_LOG_LOW_REPORT_1("ATMLIB_MPL_CAT_FreeView ViewCampaignsByID status = %d", status); 
	ViewCampaignsByID = ATMLIB_MPL_CAT_HANDLE_INVALID;

	status = ATMLIB_MPL_CAT_FreeView(ViewJoinByCampaignAds);		
	ATM_LOG_LOW_REPORT_1("ATMLIB_MPL_CAT_FreeView ViewJoinByCampaignAds status = %d", status); 
	ViewJoinByCampaignAds = ATMLIB_MPL_CAT_HANDLE_INVALID;

	status = ATMLIB_MPL_CAT_FreeView(ViewCrdByID);		
	ATM_LOG_LOW_REPORT_1("ATMLIB_MPL_CAT_FreeView ViewCrdByID status = %d", status); 
	ViewCrdByID = ATMLIB_MPL_CAT_HANDLE_INVALID;

	status = ATMLIB_MPL_CAT_FreeView(ViewAdsOrder);
	ATM_LOG_LOW_REPORT_1("ATMLIB_MPL_CAT_FreeView ViewAdsOrder status = %d", status); 
	ViewAdsOrder = ATMLIB_MPL_CAT_HANDLE_INVALID;

	status = ATMLIB_MPL_CAT_FreeView(ViewJoinByCampaignAdsOrder);
	ATM_LOG_LOW_REPORT_1("ATMLIB_MPL_CAT_FreeView ViewJoinByCampaignAdsOrder status = %d", status); 
	ViewJoinByCampaignAdsOrder = ATMLIB_MPL_CAT_HANDLE_INVALID;

	ATM_LOG_FN_EXIT(status);
	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_SEARCH_GetCampaignType(uint32_t						campaign_id, 
                                                            CAMPMAN_CAMPAIGN_TYPE			*campaign_type,
                                                            CAMPMAN_CAMPAIGN_LIMITATIONS	*campaign_limitations,
                                                            bool                            *is_copy_rotation_campaign,
                                                            uint32_t                        *last_played_ad_id,
                                                            int32_t                         *last_played_ad_order)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_SEARCH_GetCampaignType)
	SYSTEM_STATUS					status;
	SYSTEM_STATUS					temp_status;
	ATMLIB_MPL_CAT_SELECT_RESULTS	results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEMTIME_TIMEDATE				system_time;
	SYSTEMTIME_TIMEDATE				campaign_start_time;
	SYSTEMTIME_TIMEDATE				campaign_end_time;
	uint8_t							camp_type;
	uint32_t						campaign_time;
	bool						    is_copy_rotation_camp;
	uint32_t						last_played_ad_instance_id;
	int32_t						    last_played_ad_order_value;

	ATM_LOG_FN_ENTRY();
	ATM_XERR_CHECK_RAISE((campaign_type != NULL), status, CAMPMAN_STATUS_INVALID_PARAMS);
	*campaign_type = E_CAMPMAN_CAMPAIGN_TYPE_NONE;

	status = FindCampaignByID(campaign_id, &results);

	ATM_XERR_GO_S(status != CAMPMAN_STATUS_NOT_FOUND);
	ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	
	status = SYSTEMTIME_GetTime(&system_time);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

	status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_START_TIME, &campaign_time);	
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	campaign_start_time = (SYSTEMTIME_TIMEDATE)campaign_time;

	status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_END_TIME, &campaign_time);	
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	campaign_end_time = (SYSTEMTIME_TIMEDATE)campaign_time;

	if( (system_time >= campaign_start_time) && (system_time <= campaign_end_time) )
	{
		status = ATMLIB_MPL_CAT_SResultsGetChar(results, E_ATMLIB_MPL_CAT_PROP_CMP_TYPE, &camp_type);
		ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
		*campaign_type = (CAMPMAN_CAMPAIGN_TYPE)camp_type;

		/* Get the campaign limitations info */
		status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_MAX_IMPRESSIONS,				&campaign_limitations->max_impressions);		ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
		status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS,		&campaign_limitations->used_impressions);		ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
		status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_FREQUENCY_CAP,				&campaign_limitations ->max_impressions_in_time_period);	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
		status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP,&campaign_limitations->used_daily_impressions);	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
		status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_IMPRESSION_DATE,		&campaign_limitations->last_impression_date);	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
		status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_SPACING,						&campaign_limitations->min_spacing);			ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
		status = ATMLIB_MPL_CAT_SResultsGetBool(results, E_ATMLIB_MPL_CAT_PROP_CMP_IS_COPY_ROTATION_CAMPAIGN,   &is_copy_rotation_camp);
        ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
        *is_copy_rotation_campaign = is_copy_rotation_camp;

        status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_PLAYED_AD_ID,   &last_played_ad_instance_id);		
        ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
        *last_played_ad_id = last_played_ad_instance_id;

        status = ATMLIB_MPL_CAT_SResultsGetSignedLong(results, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_PLAYED_AD_ORDER,   &last_played_ad_order_value);		
        ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
        *last_played_ad_order = last_played_ad_order_value;

        status = CAMPMAN_STATUS_OK;
	}
	else
	{
		status = CAMPMAN_STATUS_NOT_FOUND;
	}

	ATM_EXIT_POINT
	if (results != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	/* Free value list handle */
		temp_status = ATMLIB_MPL_CAT_SResultsFree(results);
		ATM_XDEBUG_CHECK_P(temp_status, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : CAMPMAN_STATUS_ERROR;
	}
	ATM_LOG_FN_EXIT(status);
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_SEARCH_CampaignRecoveryDataInfo(uint32_t			campaign_id, 
        									          CAMPMAN_CRD_INFOS	*crd_limitations)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_SEARCH_CampaignRecoveryDataInfo)
	SYSTEM_STATUS					status;
	SYSTEM_STATUS					temp_status;
	ATMLIB_MPL_CAT_SELECT_RESULTS	results = ATMLIB_MPL_CAT_HANDLE_INVALID;

	ATM_LOG_FN_ENTRY();
	status = FindCrdByID(campaign_id, &results);
	ATM_XERR_GO_S(status != CAMPMAN_STATUS_NOT_FOUND);
	ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	
	/* Get the campaign limitations info */
	status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, &crd_limitations->expiration_date);	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME,	&crd_limitations->deletion_time);	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_SResultsGetShort(results, E_ATMLIB_MPL_CAT_PROP_CRD_DAILY_CAP,		&crd_limitations ->daily_cap);	    ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	status = ATMLIB_MPL_CAT_SResultsGetShort(results, E_ATMLIB_MPL_CAT_PROP_CRD_HOUSEHOLD_CAP,  &crd_limitations->house_hold_cap);	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

	ATM_EXIT_POINT
	if (results != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	/* Free value list handle */
		temp_status = ATMLIB_MPL_CAT_SResultsFree(results);
		ATM_XDEBUG_CHECK_P(temp_status, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : CAMPMAN_STATUS_ERROR;
	}
	ATM_LOG_FN_EXIT(status);
	return (status);
}


/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_SEARCH_GetCampaignOperatorSignaling(uint32_t			campaign_id, 
											              uint16_t			*operator_signaling)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_SEARCH_GetCampaignType)
	SYSTEM_STATUS					status;
	SYSTEM_STATUS					temp_status;
	ATMLIB_MPL_CAT_SELECT_RESULTS	results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	

	ATM_LOG_FN_ENTRY();
	ATM_XERR_CHECK_RAISE((operator_signaling != NULL), status, CAMPMAN_STATUS_INVALID_PARAMS);

	status = FindCampaignByID(campaign_id, &results);
	ATM_XERR_GO_S(status != CAMPMAN_STATUS_NOT_FOUND);
	ATM_XERR_CHECK_RAISE_P(status, CAMPMAN_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

    status = ATMLIB_MPL_CAT_SResultsGetShort(results, E_ATMLIB_MPL_CAT_PROP_CMP_OPERATOR_SIGNALING, operator_signaling);	
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);
	
	

	ATM_EXIT_POINT
	if (results != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	/* Free value list handle */
		temp_status = ATMLIB_MPL_CAT_SResultsFree(results);
		ATM_XDEBUG_CHECK_P(temp_status, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : CAMPMAN_STATUS_ERROR;
	}
	ATM_LOG_FN_EXIT(status);
	return (status);
}
/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_SEARCH_GetAdInstances(uint32_t campaign_id,
											uint32_t encoding_profile,
											uint32_t avail_id,
											uint32_t *ads_instances_buff,
											uint32_t *buff_size)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_SEARCH_GetAdInstances)
	SYSTEM_STATUS						status;
	SYSTEM_STATUS						status_temp;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	uint32_t							max_buff_size;
	uint32_t							instance_id;
	uint32_t							stored_encoding_profile;
	uint32_t							ads_instances_buff_index;
	uint32_t							results_index;

	ATM_LOG_FN_ENTRY();
	ATM_XERR_CHECK_RAISE(ads_instances_buff != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(buff_size != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);
	ATM_XERR_CHECK_RAISE(*buff_size > 0U, status, CAMPMAN_STATUS_INVALID_PARAMS);
	max_buff_size = *buff_size;
	*buff_size = 0U;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_JOIN_CAMPAIGN, &select_handle);	
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID,	
											E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);			
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/*select only ads that are 'available' i.e. recorded*/
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_AVAILABLE_STATUS, 
											E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, (uint32_t)E_CONTENT_ASSET_STATUS_AVAILABLE);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewJoinByCampaignAds, select_handle, &results);
	ATM_XERR_CHECK_RAISE_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND, status, CAMPMAN_STATUS_OK);
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

	ads_instances_buff_index = 0U;
	results_index=0U;
	while ( (status != ATMLIB_MPL_CAT_STATUS_END_OF_LIST) && (ads_instances_buff_index < max_buff_size) )
	{
		/* check if encoding profile suits */
		status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_INST_ENCODING_PROFILE, &stored_encoding_profile);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		
		ATM_LOG_LOW_REPORT_2("stored_encoding_profile =0x%x, i =%u", stored_encoding_profile, results_index); 
		status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, &instance_id);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		/* video encoding should be equal, and one of audio codecs should be equal */
		if (((stored_encoding_profile & ENCODING_PROFILE_VIDEO_MASK)==(encoding_profile & ENCODING_PROFILE_VIDEO_MASK)) 
			&&
			(((stored_encoding_profile & ENCODING_PROFILE_AUDIO_CODEC1_MASK)==(encoding_profile & ENCODING_PROFILE_AUDIO_CODEC1_MASK)) ||
			((stored_encoding_profile & ENCODING_PROFILE_AUDIO_CODEC2_MASK)==(encoding_profile & ENCODING_PROFILE_AUDIO_CODEC2_MASK)) ||
			((stored_encoding_profile & ENCODING_PROFILE_AUDIO_CODEC1_MASK)==(encoding_profile & ENCODING_PROFILE_AUDIO_CODEC2_MASK)) ||
			((stored_encoding_profile & ENCODING_PROFILE_AUDIO_CODEC2_MASK)==(encoding_profile & ENCODING_PROFILE_AUDIO_CODEC1_MASK)))) 
		{
			ads_instances_buff[ads_instances_buff_index] = instance_id;
			ads_instances_buff_index++;
		}
		else
		{
		    results_index++;
		}
		status = ATMLIB_MPL_CAT_SResultsNextRow(results);
		ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
		
		
	}
	*buff_size = ads_instances_buff_index;
	ATM_LOG_HIGH_REPORT_1( "Num instances = %d", *buff_size);

    /* Only log a format mismatch if nothing matched & there was at least 1 asset returned from the campaign.db */
    if ((*buff_size==0) && (results_index>0))
    {
        ATM_LOG_MIL_DYNAMIC_SPLICING_FORMAT_MISMATCH(avail_id,campaign_id);
    }

    ATM_EXIT_POINT

	if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	/* free select_handle if needed */
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}
	if (results != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	/* free results if needed */
		status_temp = ATMLIB_MPL_CAT_SResultsFree(results);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	ATM_LOG_FN_EXIT(status);
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_SEARCH_GetCopyRotationInfo(uint32_t campaign_id,
                                                              CAMPMAN_CAMPAIGN_COPY_ROTATION_DESCRIPTOR *copy_rotation,
                                                              uint32_t *buff_size)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_SEARCH_GetCopyRotationInfo)
    SYSTEM_STATUS						status;
    SYSTEM_STATUS						status_temp;
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_SELECT_RESULTS		results = ATMLIB_MPL_CAT_HANDLE_INVALID;
    uint32_t							i;
    uint8_t							    stored_rotation_method;
    uint8_t							    stored_ad_order;
    bool							    stored_enforce_all_copy;
    uint16_t							stored_number_of_impressions;
    uint32_t							stored_ad_start_date;
    uint32_t							stored_ad_end_date;
    uint16_t							stored_number_of_used_impressions;
    uint32_t							stored_ad_id;

    ATM_LOG_FN_ENTRY();
    ATM_XERR_CHECK_RAISE(copy_rotation != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE(buff_size != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);
    *buff_size = 0U;

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ADS_CAMPAIGN, &select_handle);	
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID,	
    										E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);			
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    	
    status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewAdsOrder, select_handle, &results);
    ATM_XERR_CHECK_RAISE_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND, status, CAMPMAN_STATUS_OK);
    ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

    ATM_LOG_LOW_REPORT_1("Campaign Id = %u", campaign_id); 

    i = 0U;
    while ((status != ATMLIB_MPL_CAT_STATUS_END_OF_LIST))
    {
        /* Get the rotation method */
        status = ATMLIB_MPL_CAT_SResultsGetChar(results, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ROTATION_METHOD, &stored_rotation_method);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        /* Get the nds content id */
        status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, &stored_ad_id);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        ATM_LOG_LOW_REPORT_3("stored_rotation_method = %u, i =%u, stored_ad_id = %u", stored_rotation_method, i,stored_ad_id); 

        copy_rotation[i].m_nRotation_Method = stored_rotation_method;
        copy_rotation[i].m_nNdsContentId = stored_ad_id;

        if (stored_rotation_method == ROUND_ROBIN_ROTATION_METHOD)
        {
            status = ATMLIB_MPL_CAT_SResultsGetChar(results, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER, &stored_ad_order);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

            status = ATMLIB_MPL_CAT_SResultsGetBool(results, E_ATMLIB_MPL_CAT_PROP_ADS_ENFORCE_ALL_COPY, &stored_enforce_all_copy);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

            status = ATMLIB_MPL_CAT_SResultsGetShort(results, E_ATMLIB_MPL_CAT_PROP_ADS_NUM_USED_IMPRESSIONS, &stored_number_of_used_impressions);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

            copy_rotation[i].m_nOrder = stored_ad_order;
            copy_rotation[i].m_nEnforceAllCopy = stored_enforce_all_copy;
            copy_rotation[i].m_nNumUsedImpressions = stored_number_of_used_impressions;

            ATM_LOG_LOW_REPORT_3("stored_ad_order = %u, stored_enforce_all_copy = %u, number of used impressions = %u", stored_ad_order, stored_enforce_all_copy, stored_number_of_used_impressions); 
        }
        else if(stored_rotation_method == CAPPED_ROTATION_METHOD)
        {
            status = ATMLIB_MPL_CAT_SResultsGetChar(results, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER, &stored_ad_order);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
        
            status = ATMLIB_MPL_CAT_SResultsGetBool(results, E_ATMLIB_MPL_CAT_PROP_ADS_ENFORCE_ALL_COPY, &stored_enforce_all_copy);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

            status = ATMLIB_MPL_CAT_SResultsGetShort(results, E_ATMLIB_MPL_CAT_PROP_ADS_MAX_IMPRESSIONS, &stored_number_of_impressions);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

            status = ATMLIB_MPL_CAT_SResultsGetShort(results, E_ATMLIB_MPL_CAT_PROP_ADS_NUM_USED_IMPRESSIONS, &stored_number_of_used_impressions);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

            copy_rotation[i].m_nOrder = stored_ad_order;
            copy_rotation[i].m_nEnforceAllCopy = stored_enforce_all_copy;
            copy_rotation[i].m_nNumImpressions = stored_number_of_impressions;
            copy_rotation[i].m_nNumUsedImpressions = stored_number_of_used_impressions;
        }
        else if (stored_rotation_method == DATE_TIME_ROTATION_METHOD)
        {
            status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE, &stored_ad_start_date);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
        
            status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_ADS_END_DATE, &stored_ad_end_date);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
        
            copy_rotation[i].m_nStartDateTime = stored_ad_start_date;
            copy_rotation[i].m_nEndDateTime = stored_ad_end_date;
        }
        else
        {
            ATM_LOG_ERROR_1("Invalid Rotation Method = %d",stored_rotation_method);
        }
        status = ATMLIB_MPL_CAT_SResultsNextRow(results);
        ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
        i++;
    }
    *buff_size = i;
    ATM_LOG_HIGH_REPORT_1("Num of copy rotation instances = %d", *buff_size);

    ATM_EXIT_POINT
    if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {	
        /* free select_handle if needed */
        status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (results != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {	
        /* free results if needed */
        status_temp = ATMLIB_MPL_CAT_SResultsFree(results);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
    ATM_LOG_FN_EXIT(status);
    return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_SEARCH_GetAdInstancesIdBasedOnAdOrder(uint32_t campaign_id,
                                                                              uint32_t encoding_profile,
                                                                              uint32_t *ads_instances_buff,
                                                                              uint32_t *buff_size)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_SEARCH_GetAdInstancesIdBasedOnAdOrder)
    SYSTEM_STATUS						status;
    SYSTEM_STATUS						status_temp;
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_SELECT_RESULTS		results = ATMLIB_MPL_CAT_HANDLE_INVALID;
    uint32_t							max_buff_size;
    uint32_t							instance_id;
    uint32_t							stored_encoding_profile;
    uint32_t							i;

    ATM_LOG_FN_ENTRY();
    ATM_XERR_CHECK_RAISE(ads_instances_buff != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE(buff_size != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);
    ATM_XERR_CHECK_RAISE(*buff_size > 0U, status, CAMPMAN_STATUS_INVALID_PARAMS);
    max_buff_size = *buff_size;
    *buff_size = 0U;

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_JOIN_CAMPAIGN, &select_handle);	
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID,	
    										E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);			
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    	
    /*select events that ref_counter > 0 in order to avoid selecting instances that might be candidates for deletion */
    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, 
    										E_ATMLIB_MPL_CAT_COMPARISON_GREATER, 0U);		
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    /*select only ads that are 'available' i.e. recorded*/
    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_AVAILABLE_STATUS, 
    										E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, (uint32_t)E_CONTENT_ASSET_STATUS_AVAILABLE);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewJoinByCampaignAdsOrder, select_handle, &results);
    ATM_XERR_CHECK_RAISE_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND, status, CAMPMAN_STATUS_OK);
    ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

    i = 0U;
    while ( (status != ATMLIB_MPL_CAT_STATUS_END_OF_LIST) && (i < max_buff_size) )
    {
        /* check if encoding profile suits */
        status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_INST_ENCODING_PROFILE, &stored_encoding_profile);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        ATM_LOG_LOW_REPORT_2("stored_encoding_profile =0x%x, i =%u", stored_encoding_profile, i); 
	    status = ATMLIB_MPL_CAT_SResultsGetLong(results, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, &instance_id);
        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
        /* video encoding should be equal, and one of audio codecs should be equal */
        if (((stored_encoding_profile & ENCODING_PROFILE_VIDEO_MASK)==(encoding_profile & ENCODING_PROFILE_VIDEO_MASK)) 
            &&
            (((stored_encoding_profile & ENCODING_PROFILE_AUDIO_CODEC1_MASK)==(encoding_profile & ENCODING_PROFILE_AUDIO_CODEC1_MASK)) ||
            ((stored_encoding_profile & ENCODING_PROFILE_AUDIO_CODEC2_MASK)==(encoding_profile & ENCODING_PROFILE_AUDIO_CODEC2_MASK)) ||
            ((stored_encoding_profile & ENCODING_PROFILE_AUDIO_CODEC1_MASK)==(encoding_profile & ENCODING_PROFILE_AUDIO_CODEC2_MASK)) ||
            ((stored_encoding_profile & ENCODING_PROFILE_AUDIO_CODEC2_MASK)==(encoding_profile & ENCODING_PROFILE_AUDIO_CODEC1_MASK)))) 
        {
            ads_instances_buff[i] = instance_id;
            i++;
        }
	else
	{
	    ATM_LOG_MIL_DYNAMIC_SPLICING_FORMAT_MISMATCH(0,instance_id);
	}
        status = ATMLIB_MPL_CAT_SResultsNextRow(results);
        ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
    }
    *buff_size = i;
    ATM_LOG_HIGH_REPORT_1( "Num instances = %d", *buff_size);

    ATM_EXIT_POINT
    if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {	
        /* free select_handle if needed */
        status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    if (results != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {	
        /* free results if needed */
        status_temp = ATMLIB_MPL_CAT_SResultsFree(results);
        ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }
    status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
    ATM_LOG_FN_EXIT(status);
    return (status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief 
    @brief [in] campaign_id
    @brief [out] results
    @return none
*/
static SYSTEM_STATUS FindCampaignByID(uint32_t						campaign_id,
									  ATMLIB_MPL_CAT_SELECT_RESULTS	*results)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(FindCampaignByID)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS status_temp;
	SYSTEM_STATUS status;

	ATM_XERR_CHECK_RAISE(results != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);
	
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN, &select_handle);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, 
											E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewCampaignsByID, select_handle, results);
	ATM_XERR_CHECK_RAISE_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND, status, CAMPMAN_STATUS_NOT_FOUND);
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

	status = CAMPMAN_STATUS_OK;

	ATM_EXIT_POINT
	if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	/* free select_handle if needed */
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = ((SYSTEM_STATUS_IS_OK(status))&&(!SYSTEM_STATUS_IS_OK(status_temp))) ? CAMPMAN_STATUS_ERROR : status;
	}
	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @brief [in] campaign_id
    @brief [out] results
    @return none
*/
static SYSTEM_STATUS FindCrdByID(uint32_t campaign_id,
							     ATMLIB_MPL_CAT_SELECT_RESULTS	*results)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(FindCrdByID)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS status_temp;
	SYSTEM_STATUS status;

	ATM_XERR_CHECK_RAISE(results != NULL, status, CAMPMAN_STATUS_INVALID_PARAMS);
	
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &select_handle);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, 
											E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_RULE_EVALUATE, ViewCrdByID, select_handle, results);
	ATM_XERR_CHECK_RAISE_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND, status, CAMPMAN_STATUS_NOT_FOUND);
	ATM_XERR_CHECK_RAISE_P(status, ATMLIB_MPL_CAT_STATUS_OK, status, CAMPMAN_STATUS_ERROR);

	status = CAMPMAN_STATUS_OK;

	ATM_EXIT_POINT
	if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	/* free select_handle if needed */
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
		ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
		status = ((SYSTEM_STATUS_IS_OK(status))&&(!SYSTEM_STATUS_IS_OK(status_temp))) ? CAMPMAN_STATUS_ERROR : status;
	}
	return status;
}

