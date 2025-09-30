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

#ifndef ATM_CAMPMAN_DEBUG_ON
#error "ATM_CAMPMAN_DEBUG_ON not defined"
#endif

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "nds/xstd.h"
#include "atm_debug.h" 

/* project include files */
#include "atmlib_mpl_cat.h"
#include "campman_debug_utils.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void PrintTableCampaign(void);
static void PrintTableCampaignAds(void);
static void PrintTableInstance(void);
static void PrintTableCai(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void CAMPMAN_DEBUG_UTILS_PrintCat(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DEBUG_UTILS_PrintCat)

	ATM_LOG_MIL_0("Start");
	ATM_LOG_MIL_0("----------------------------------------");
		
	PrintTableCampaign();
	PrintTableCampaignAds();
	PrintTableInstance();
	PrintTableCai();

	ATM_LOG_MIL_0("----------------------------------------");
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static void PrintTableCampaign(void)
{
	ATM_DEBUG_DEFINE_FUNC(PrintTableCampaign)
	SYSTEM_STATUS						status;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	uint32_t							campaign_id;
	uint8_t								version;
	uint8_t								campaign_type;
	uint32_t							start_date;
	uint32_t							end_date;
	bool								is_obsolete;

	ATM_LOG_MIL_0("Campaign Table:");
	ATM_LOG_MIL_0("[campaign_id, version, campaign_type, start_date, end_date, is_obsolete]");

	/* Create view */
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);										ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &view);												ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/* Create Select Spec*/
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Run select */
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
	ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Print instances */
	while (status != ATMLIB_MPL_CAT_STATUS_END_OF_LIST)
	{
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, &campaign_id);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetChar(select_results, E_ATMLIB_MPL_CAT_PROP_CMP_VERSION,	   &version);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetChar(select_results, E_ATMLIB_MPL_CAT_PROP_CMP_TYPE,		   &campaign_type);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CMP_START_TIME,  &start_date);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CMP_END_TIME,	   &end_date);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetBool(select_results, E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, &is_obsolete);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

		ATM_LOG_MIL_6("[%d, %d, %d, %d, %d, %d]", campaign_id, version, campaign_type, start_date, end_date, is_obsolete);

		status = ATMLIB_MPL_CAT_SResultsNextRow(select_results);
		ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
	}

	ATM_EXIT_POINT
	/* Free resources */
	ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_END_OF_LIST);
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
}

/*---------------------------------------------------------------------------*/
static void PrintTableCampaignAds(void)
{
	ATM_DEBUG_DEFINE_FUNC(PrintTableCampaignAds)
	SYSTEM_STATUS						status;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	uint32_t							campaign_id;
	uint32_t							ad_id;
	bool								is_obsolete;

	ATM_LOG_MIL_0("Campaign Ads Table:");
	ATM_LOG_MIL_0("[campaign_id, ad_id, is_obsolete]");

	/* Create view */
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);										ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_ADS);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &view);												ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/* Create Select Spec*/
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Run select */
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
	ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Print instances */
	while (status != ATMLIB_MPL_CAT_STATUS_END_OF_LIST)
	{
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, &campaign_id);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, &ad_id);					ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetBool(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, &is_obsolete);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

		ATM_LOG_MIL_3("[%d, %d, %d]", campaign_id, ad_id, is_obsolete);

		status = ATMLIB_MPL_CAT_SResultsNextRow(select_results);
		ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
	}

	ATM_EXIT_POINT
	/* Free resources */
	ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_END_OF_LIST);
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
}

/*---------------------------------------------------------------------------*/
static void PrintTableInstance(void)
{
	ATM_DEBUG_DEFINE_FUNC(PrintTableInstance)
	SYSTEM_STATUS						status;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	uint32_t							instance_id;
	uint32_t							encoding_profile;
	uint32_t							reference_count;

	ATM_LOG_MIL_0("Instance Table:");
	ATM_LOG_MIL_0("[instance_id, encoding_profile, reference_count]");

	/* Create view */
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);										ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_INSTANCES);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &view);												ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/* Create Select Spec*/
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Run select */
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
	ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/* Print instances */
	while (status != ATMLIB_MPL_CAT_STATUS_END_OF_LIST)
	{
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, &instance_id);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_INST_ENCODING_PROFILE, &encoding_profile);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, &reference_count);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

		ATM_LOG_MIL_3("[%d, 0x%x, %d]", instance_id, encoding_profile, reference_count);

		status = ATMLIB_MPL_CAT_SResultsNextRow(select_results);
		ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
	}

	ATM_EXIT_POINT
	/* Free resources */
	ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_END_OF_LIST);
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
}

/*---------------------------------------------------------------------------*/
static void PrintTableCai(void)
{
	ATM_DEBUG_DEFINE_FUNC(PrintTableCai)
	SYSTEM_STATUS						status;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	uint32_t							campaign_id;
	uint32_t							ad_id;
	uint32_t							instance_id;
	bool								is_obsolete;

	ATM_LOG_MIL_0("CAI Table:");
	ATM_LOG_MIL_0("[campaign_id, ad_id, instance_id, is_obsolete]");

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

	/* Print instances */
	while (status != ATMLIB_MPL_CAT_STATUS_END_OF_LIST)
	{
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID, &campaign_id);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID, &ad_id);					ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID, &instance_id);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
		status = ATMLIB_MPL_CAT_SResultsGetBool(select_results, E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE, &is_obsolete);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

		ATM_LOG_MIL_4("[%d, %d, %d, %d]", campaign_id, ad_id, instance_id, is_obsolete);

		status = ATMLIB_MPL_CAT_SResultsNextRow(select_results);
		ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
	}

	ATM_EXIT_POINT
	/* Free resources */
	ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_CAT_STATUS_END_OF_LIST);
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
}


