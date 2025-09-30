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

/* project include files */
#include "atmlib_mpl_cat.h"
#include "atmlib_mpl_disk_man.h"
#include "campman_common.h"
#include "campman_db_updater.h"
#include "campman_daily_cap_monitor.h"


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

extern bool AllowDiskRequest;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static SYSTEM_STATUS InsertNewCampaign(uint32_t	campaign_id, 
                                    uint8_t     campaign_type,
                                    uint8_t     version,
									uint32_t	start_time,
									uint32_t	end_time,
									const CAMPMAN_CAMPAIGN_LIMITATIONS *campman_limitations,
                                    uint16_t operator_signaling,
                                    uint16_t promo_id,
                                    bool is_copy_rotation_campaign);

static SYSTEM_STATUS InsertNewAd(uint32_t campaign_id, uint32_t ad_id);
static SYSTEM_STATUS InsertNewCAIEntry(uint32_t	campaign_id, uint32_t ad_id, uint32_t instance_id);
static SYSTEM_STATUS InsertNewInstance(uint32_t	instance_id, uint32_t encoding_profile);
static SYSTEM_STATUS InsertNewCampaignRecoveryData( uint32_t	campaign_id, 
									                uint32_t    expiration_date,
                									uint32_t    deletion_time,
				                					uint32_t	daily_cap,
								                	uint32_t	household_cap);

static SYSTEM_STATUS InsertNewCampaignRecoveryDataDeleteOlderCampaign(uint32_t	campaign_id, 
                    									              uint32_t  expiration_date,
                                    							      uint32_t  deletion_time,
                    				                                  uint32_t	daily_cap,
                    								                  uint32_t	household_cap);



static SYSTEM_STATUS UpdateInstance(uint32_t instance_id, 
									uint32_t encoding_profile, 
									uint32_t counter_increment, 
									bool     *is_updated);

static SYSTEM_STATUS UpdateCampaign(uint32_t	campaign_id, 
									   uint8_t	campaign_type,
									   uint8_t	version,
									   uint32_t	start_time,
									   uint32_t	end_time,
									   const CAMPMAN_CAMPAIGN_LIMITATIONS *campman_limitations,
                                       uint16_t operator_signaling,
                                       uint16_t promo_id,
                                       bool        is_copy_rotation_campaign,
									   bool     *is_updated);

static SYSTEM_STATUS UpdateCampaignCapCounts(uint32_t	campaign_id, 
                                            uint32_t    daily_cap,
                                            uint32_t    household_cap,
									        bool        *is_updated);

static SYSTEM_STATUS UpdateCampaignRecoveryData(uint32_t	    campaign_id, 
			    					                uint32_t    expiration_date,
                									uint32_t    deletion_time,
				                					uint32_t	daily_cap,
								                	uint32_t	household_cap,
            	    						        bool     *is_updated);

static SYSTEM_STATUS DeleteNotRecoverableCampaigns(bool *is_space_available);

static SYSTEM_STATUS UpdateAd(uint32_t campaign_id, 
                                 uint32_t ad_id,
                                 bool     *is_updated);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InitializeInstancesInUse(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_InitializeInstancesInUse)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &hSelect);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &values);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT, 0U);ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, hSelect, values);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InitializeInstancesRefCount(uint32_t ref_count)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_InitializeInstancesRefCount)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &hSelect);					ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &values);					ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, ref_count);ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, hSelect, values);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_SetInstancesToNotNew(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_SetInstancesToNotNew)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &hSelect);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &values);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_INST_IS_NEW, false);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, hSelect, values);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_SetCampaignsToObsolete(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_SetCampaignsToObsolete)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &hSelect);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &values);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, true);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, hSelect, values);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_SetAdsToObsolete(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_SetAdsToObsolete)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL,  &hSelect);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, &values);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, true);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, hSelect, values);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_SetCAIToObsolete(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_SetCAIToObsolete)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &hSelect);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, &values);					ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE, true);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, hSelect, values);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteObsoleteCampaigns(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_DeleteObsoleteCampaigns)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, (uint32_t)true);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, select_handle);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );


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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteObsoleteAds(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_DeleteObsoleteAds)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, (uint32_t)true);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, select_handle);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );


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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteObsoleteCAI(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_DeleteObsoleteCAI)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, (uint32_t)true);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, select_handle);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );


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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteNotReferredInstances(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_DeleteNotReferredInstances)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 0U);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	/*remove instances only if they are NOT 'in_use'*/
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_IN_USE_COUNT, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 0U);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, select_handle);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );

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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteAllNewInstances(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_DeleteAllNewInstances)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_IS_NEW, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, (uint32_t)true);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, select_handle);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );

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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InsertOrUpdateCampaign(uint32_t	campaign_id, 
														uint8_t		campaign_type,
														uint8_t		version,
														uint32_t	start_time,
														uint32_t	end_time,
														const CAMPMAN_CAMPAIGN_LIMITATIONS *campman_limitations,
                                                        uint16_t    operator_signaling,
                                                        uint16_t    promo_id,
                                                        bool        is_copy_rotation_campaign,
														bool		*is_new)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_InsertOrUpdateCampaign)
	SYSTEM_STATUS	status;
	bool			is_updated = false;

	ATM_LOG_LOW_REPORT_5("New Campaign [%u, %d, %d, %u, %u]", campaign_id, campaign_type, version, start_time, end_time);
	ATM_LOG_LOW_REPORT_4("max_impressions_in_time_period=%d, max_impressions=%d, min_spacing=%d time_period_in_days=%d]", campman_limitations->max_impressions_in_time_period, campman_limitations->max_impressions, campman_limitations->min_spacing, campman_limitations->time_period_in_days);

	*is_new = false;
	status = UpdateCampaign(campaign_id, campaign_type, version, start_time, end_time, campman_limitations, operator_signaling, promo_id,is_copy_rotation_campaign,&is_updated);
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

	if (is_updated == false)
	{
		status = InsertNewCampaign(campaign_id, campaign_type, version, start_time, end_time, campman_limitations, operator_signaling, promo_id,is_copy_rotation_campaign);
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
		*is_new = true;
	}	
	
	ATM_EXIT_POINT
	return (status);
}
													
/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InsertOrUpdateAd(uint32_t	campaign_id, 
                                                                 uint32_t	ad_id,
                                                                 bool		*is_new)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_InsertOrUpdateAd)
    SYSTEM_STATUS	status;
    bool			is_updated = false;

    ATM_LOG_LOW_REPORT_2("New Ad [%u, %u]", campaign_id, ad_id);

    *is_new = false;

    status = UpdateAd(campaign_id, ad_id,&is_updated);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    
    if (is_updated == false)
    {
        status = InsertNewAd(campaign_id, ad_id);
        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
        *is_new = true;
    }
    ATM_EXIT_POINT
    return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InsertOrUpdateCAIEntry(uint32_t	campaign_id, 
                                                                        uint32_t	ad_id,
                                                                        uint32_t	instance_id,
                                                                        bool		*is_new)
{
    ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_InsertOrUpdateCAIEntry)
    SYSTEM_STATUS	status;

    ATM_LOG_LOW_REPORT_3("New CAI Entry [%u, %u, %u]", campaign_id, ad_id, instance_id);

    status = InsertNewCAIEntry(campaign_id, ad_id ,instance_id);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    *is_new = true;
    
    ATM_EXIT_POINT
    return (status);
}


/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InsertOrUpdateInstance(uint32_t	instance_id,
														uint32_t	encoding_profile,
														bool		*is_new)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_InsertOrUpdateInstance)
	SYSTEM_STATUS	status;
	bool			is_updated = false;

	ATM_LOG_LOW_REPORT_2("New Instance [%u, 0x%x]", instance_id, encoding_profile);

	*is_new = false;
	status = UpdateInstance(instance_id, encoding_profile, 1U, &is_updated);
	ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

	if (is_updated == false)
	{
		status = InsertNewInstance(instance_id, encoding_profile);
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
		*is_new = true;
	}

	ATM_EXIT_POINT
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_UpdateCappingValuesFromCrd(uint32_t campaign_id)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_UpdateCappingValuesFromCrd)
	SYSTEM_STATUS	status;
	SYSTEM_STATUS	status_temp;
	bool			is_updated = false;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEMTIME_TIMEDATE                 current_time = SYSTEMTIME_TIMEDATE_INVALID;
    SYSTEMTIME_TIMEDATE                 expiration_date,deletion_time;
    uint16_t                            daily_cap,household_cap;
    uint32_t                            campaign_recovery_period;
    uint32_t                            daily_cap_reset_hour;
	SYSTEMTIME_CLOCK_CALENDAR		    clockcalendar;
    

	status = SYSTEMTIME_GetTime(&current_time);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);
    
	status = SYSTEMTIME_ConvertTimeDateToClockCalendar(current_time, &clockcalendar);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

    /* Get at what time the daily cap is reset */
    CAMPMAN_DAILY_CAP_GetDailyCapResetHour(&daily_cap_reset_hour);
   
	/* Create view on CRD table */
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);										ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CRD);   		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &view);												ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/* Create Select Spec*/
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/* Get the campaign */
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    /* SELECT FROM the CRD table */
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
	ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);    
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    if ( status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
    {
           
        status = ATMLIB_MPL_CAT_SResultsGetShort(select_results, E_ATMLIB_MPL_CAT_PROP_CRD_DAILY_CAP, &daily_cap);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
        
        status = ATMLIB_MPL_CAT_SResultsGetShort(select_results, E_ATMLIB_MPL_CAT_PROP_CRD_HOUSEHOLD_CAP, &household_cap);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
        
        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME, &deletion_time);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
        
        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, &expiration_date);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        /* Get how many days the recovery data is valid */
        status = CAMPMAN_GetCampaignRecoveryPeriod(&campaign_recovery_period);
		ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);         

        ATM_LOG_LOW_REPORT_3("Current_time:%d,campaign_recovery_period:%d,expiration_date:%d", current_time, campaign_recovery_period, expiration_date);

        /* Let's check whether the campaign is still valid */
        if (current_time < (expiration_date + campaign_recovery_period * SYSTEMTIME_SECS_IN_DAY) )
        {
            /* If the campaign was deleted more than a day ago or if the time is after the daily reset hour, we set daily cap count to zero */
            if ( ((deletion_time  + SYSTEMTIME_SECS_IN_DAY) < current_time) || (clockcalendar.hour < daily_cap_reset_hour) )
            {
                ATM_LOG_LOW_REPORT_5("New Campaign recovery data[%u, %d, %d, %u, %u]", campaign_id, expiration_date, deletion_time, 0, household_cap);
                /* Let's free the select spec as the following function needs one and we are limited !*/
                if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
                {
                    status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
                    select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
                    ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
                }
                /* Now we have the campaigns that are going to be deleted, let's insert them into the Data Recovery Table */
                status = UpdateCampaignCapCounts(campaign_id, 0, household_cap, &is_updated);
                ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);                
            }
            else
            {
                ATM_LOG_LOW_REPORT_5("New Campaign recovery data[%u, %d, %d, %u, %u]", campaign_id, expiration_date, deletion_time, daily_cap, household_cap);
                /* Let's free the select spec as the following function needs one and we are limited !*/
                if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
                {
                    status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
                    select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
                    ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
                }
                /* Now we have the campaigns that are going to be deleted, let's insert them into the Data Recovery Table */
                status = UpdateCampaignCapCounts(campaign_id, daily_cap, household_cap, &is_updated);
                ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
            }
        }
        else
        {
            status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,select_handle);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);            
            ATM_LOG_LOW_REPORT_1("Delete campaign:%d from CRD", campaign_id);
        }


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

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
	
}


/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_InsertOrUpdateCampaignRecoveryData(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_InsertOrUpdateCampaignRecoveryData)
	SYSTEM_STATUS	status;
	SYSTEM_STATUS	status_temp;    
	bool			is_updated = false;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;    
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEMTIME_TIMEDATE				    deletion_time;
    uint32_t	                        campaign_id,expiration_date,max_recovery_campaigns,number_of_rows;
    uint16_t                            daily_cap,household_cap;
    bool                                is_space_available = false;

    ATM_LOG_LOW_REPORT_0("Enter");

    /* let's check if we can make some room and delete not recoverable campaigns */
    status = DeleteNotRecoverableCampaigns(&is_space_available);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);

	status = SYSTEMTIME_GetTime(&deletion_time);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

	/* Create view on CAMPAIGN table */
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);										ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CAMPAIGNS);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &view);												ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/* Create Select Spec*/
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/* Get the obsolete campaigns*/
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, (uint32_t)true);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    /* Exclude live campaigns */
	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CMP_TYPE, E_ATMLIB_MPL_CAT_COMPARISON_DIFFERENT, E_CAMPMAN_CAMPAIGN_TYPE_LIVE);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);    
    /* SELECT FROM the CAMPAIGNS table */
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
	ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	while (status != ATMLIB_MPL_CAT_STATUS_END_OF_LIST)
	{
        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, &campaign_id);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
            
        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CMP_END_TIME, &expiration_date);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
               
        status = ATMLIB_MPL_CAT_SResultsGetShort(select_results, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP, &daily_cap);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
        
        status = ATMLIB_MPL_CAT_SResultsGetShort(select_results, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS, &household_cap);
		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

        ATM_LOG_LOW_REPORT_5("New Campaign recovery data[%u, %d, %d, %u, %u]", campaign_id, expiration_date, deletion_time, daily_cap, household_cap);

        /* Now we have the campaigns that are going to be deleted, let's insert them into the Data Recovery Table */
        status = UpdateCampaignRecoveryData(campaign_id, expiration_date, deletion_time, daily_cap, household_cap, &is_updated);
        
        ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
        
        if (is_updated == false)
        {
            /* Check whether the table is full */
            /* Fist get the maximum number of allowed row in the CRD table */
            status = CAMPMAN_GetMaxRecoveryCampaigns(&max_recovery_campaigns);
            ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
            /* Get the number of rows in the CRD table */
            status = ATMLIB_MPL_CAT_Count(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,&number_of_rows);
            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

            
            ATM_LOG_LOW_REPORT_2("Number max of rows allowed in CRD:%d,number of rows in CRD:%d", max_recovery_campaigns, number_of_rows);

            if (number_of_rows < max_recovery_campaigns)
            {
                status = InsertNewCampaignRecoveryData(campaign_id, expiration_date, deletion_time, daily_cap, household_cap);
                ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
            }
            else
            {

                /* We have made some space, we can intert it now */
                if (is_space_available == false)
                {

                    /* There weren't any not recoverable campaigns, let's try to insert if a campaign with 
                    an older expiraton date is in the table */
                    status = InsertNewCampaignRecoveryDataDeleteOlderCampaign(campaign_id, expiration_date, deletion_time, daily_cap, household_cap);
                    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);                
                }

            }
        }   


		status = ATMLIB_MPL_CAT_SResultsNextRow(select_results);
		ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_END_OF_LIST));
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

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
	
}


/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_ResetCampaignsDailyCaps(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_ResetCampaignsDailyCaps)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;
	SYSTEM_STATUS					  status_disk;

    /* Request the disk (synchronic function) */
    if(AllowDiskRequest)
    {
        status_disk = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(status_disk, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, CAMPMAN_STATUS_ERROR);
    }

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &hSelect);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &values);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP, 0u);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, hSelect, values);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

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
	/* Release the disk */
	if(AllowDiskRequest && (status_disk==ATMLIB_MPL_DISK_MAN_STATUS_OK))
	{
		status = ATMLIB_MPL_DISK_MAN_DiskRequest(false); 
        ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_DeleteCampaignFromCrd(uint32_t campaign_id)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_DeleteCampaignFromCrd)
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST      values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE   hselect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEM_STATUS                       status;
    SYSTEM_STATUS                       status_temp;
        
    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &hselect);                     ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_AddSelectParam(hselect, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, 
                                            E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);                    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &values);                                  ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
            
    status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, campaign_id);           ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
        
    status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, hselect);
    ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );

    if (status == ATMLIB_MPL_CAT_STATUS_OK)
    {
        ATM_LOG_LOW_REPORT_1("Campaign:%u removed from CRD", campaign_id);        
    }
    else if (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND)
    {
        ATM_LOG_LOW_REPORT_1("Campaign:%u was not in CRD", campaign_id);                
    }
    else
    {
        /* Cannot happen, keep misra happy */
    }
    
    ATM_EXIT_POINT
        
    if (hselect != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {   
        status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hselect);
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

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_SetPromoId(uint32_t campaign_id,uint16_t promo_id)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_SetPromoId)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST    values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEM_STATUS                     status;
    SYSTEM_STATUS                     status_temp;
    SYSTEM_STATUS                     status_disk;

    /* Request the disk (synchronic function) */
    if(AllowDiskRequest)
    {
        status_disk = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(status_disk, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, CAMPMAN_STATUS_ERROR);
    }

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &hSelect);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &values);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(values, E_ATMLIB_MPL_CAT_PROP_CMP_PROMO_ID, promo_id);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, hSelect, values);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));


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
    /* Release the disk */
    if(AllowDiskRequest && (status_disk==ATMLIB_MPL_DISK_MAN_STATUS_OK))
    {
        status = ATMLIB_MPL_DISK_MAN_DiskRequest(false); 
        ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
    }

    status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
    return (status);

}

/*===========================================================================*/
SYSTEM_STATUS CAMPMAN_DB_UPDATER_ResetCampaignsPromoId(void)
{
	ATM_DEBUG_DEFINE_FUNC(CAMPMAN_DB_UPDATER_ResetCampaignsPromoId)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;
	SYSTEM_STATUS					  status_disk;

    /* Request the disk (synchronic function) */
    if(AllowDiskRequest)
    {
        status_disk = ATMLIB_MPL_DISK_MAN_DiskRequest(true);
        ATM_XERR_CHECK_RAISE_P(status_disk, ATMLIB_MPL_DISK_MAN_STATUS_OK ,status, CAMPMAN_STATUS_ERROR);
    }

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &hSelect);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &values);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_PROMO_ID, 0u);	    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, hSelect, values);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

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
	/* Release the disk */
	if(AllowDiskRequest && (status_disk==ATMLIB_MPL_DISK_MAN_STATUS_OK))
	{
		status = ATMLIB_MPL_DISK_MAN_DiskRequest(false); 
        ATM_XDEBUG_CHECK_P(status, ATMLIB_MPL_DISK_MAN_STATUS_OK);
        status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : CAMPMAN_STATUS_ERROR;
	}

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static SYSTEM_STATUS InsertNewCampaign(uint32_t	campaign_id, 
									   uint8_t	campaign_type,
									   uint8_t	version,
									   uint32_t	start_time,
									   uint32_t	end_time,
									   const CAMPMAN_CAMPAIGN_LIMITATIONS *campman_limitations,
                                       uint16_t operator_signaling,
                                       uint16_t promo_id,
                                       bool is_copy_rotation_campaign)
{
	ATM_DEBUG_DEFINE_FUNC(InsertNewCampaign)
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST		values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS						status;
	SYSTEM_STATUS						status_temp;
	int32_t                           last_played_ad_order = -1;
	
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &values);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, campaign_id);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetChar(values, E_ATMLIB_MPL_CAT_PROP_CMP_VERSION,		version);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_START_TIME,  start_time);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_END_TIME,	end_time);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetChar(values, E_ATMLIB_MPL_CAT_PROP_CMP_TYPE,		campaign_type);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, false);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_MAX_IMPRESSIONS,	campman_limitations->max_impressions);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_SPACING,	campman_limitations->min_spacing);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_FREQUENCY_CAP,	campman_limitations->max_impressions_in_time_period);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(values, E_ATMLIB_MPL_CAT_PROP_CMP_OPERATOR_SIGNALING, operator_signaling);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);    
	status = ATMLIB_MPL_CAT_VlistSetShort(values, E_ATMLIB_MPL_CAT_PROP_CMP_PROMO_ID, promo_id);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_CMP_IS_COPY_ROTATION_CAMPAIGN, is_copy_rotation_campaign);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_LAST_PLAYED_AD_ORDER,  last_played_ad_order);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
    status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, values);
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
static SYSTEM_STATUS InsertNewAd(uint32_t campaign_id, 
								 uint32_t ad_id)
{
	ATM_DEBUG_DEFINE_FUNC(InsertNewAd)
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					status;
	SYSTEM_STATUS					status_temp;

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, &values);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID,	campaign_id);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID,		ad_id);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE,	false);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, values);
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
static SYSTEM_STATUS InsertNewCAIEntry(uint32_t	campaign_id, 
									   uint32_t ad_id, 
									   uint32_t instance_id)
{
	ATM_DEBUG_DEFINE_FUNC(InsertNewCAIEntry)
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					status;
	SYSTEM_STATUS					status_temp;

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, &values);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CAI_CAMPAIGN_ID,		campaign_id);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CAI_AD_ID,			ad_id);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CAI_AD_INSTANCE_ID,	instance_id);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_CAI_IS_OBSOLETE,		false);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAI, values);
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
static SYSTEM_STATUS InsertNewInstance(uint32_t	instance_id, 
									   uint32_t encoding_profile)
{
	ATM_DEBUG_DEFINE_FUNC(InsertNewInstance)
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					status;
	SYSTEM_STATUS					status_temp;

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &values);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID,		instance_id);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_INST_ENCODING_PROFILE,	encoding_profile);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT,	1U);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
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
static SYSTEM_STATUS InsertNewCampaignRecoveryData(uint32_t	    campaign_id, 
									                uint32_t    expiration_date,
                									uint32_t    deletion_time,
				                					uint32_t	daily_cap,
								                	uint32_t	household_cap)
{
	ATM_DEBUG_DEFINE_FUNC(InsertNewCampaignRecoveryData)
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST		values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS						status;
	SYSTEM_STATUS						status_temp;

    ATM_LOG_LOW_REPORT_5("Insert in CRD: Campaign:%d,expiration date:%d,deletiontime:%d,daily cap:%d,household_cap:%d", campaign_id,expiration_date,deletion_time,daily_cap,household_cap);

	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &values);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

   
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, campaign_id);		    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE,expiration_date);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME,deletion_time);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(values, E_ATMLIB_MPL_CAT_PROP_CRD_DAILY_CAP,daily_cap);			    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(values, E_ATMLIB_MPL_CAT_PROP_CRD_HOUSEHOLD_CAP,household_cap);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, values);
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
static SYSTEM_STATUS UpdateInstance(uint32_t instance_id, 
									uint32_t encoding_profile, 
									uint32_t counter_increment, 
									bool     *is_updated)
{
	ATM_DEBUG_DEFINE_FUNC(UpdateInstance)
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS					  status;
	SYSTEM_STATUS					  status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &hSelect);													ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, instance_id);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, &values);																ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetOperand(values, E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT,  E_ATMLIB_MPL_CAT_OPERAND_INCREMENT);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values,	E_ATMLIB_MPL_CAT_PROP_INST_REFERENCE_COUNT,  counter_increment);								ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values,	E_ATMLIB_MPL_CAT_PROP_INST_ENCODING_PROFILE, encoding_profile);									ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_AD_INSTANCE, hSelect, values);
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
static SYSTEM_STATUS UpdateCampaign(uint32_t	campaign_id, 
									   uint8_t	campaign_type,
									   uint8_t	version,
									   uint32_t	start_time,
									   uint32_t	end_time,
									   const CAMPMAN_CAMPAIGN_LIMITATIONS *campman_limitations,
                                       uint16_t operator_signaling,
                                       uint16_t promo_id,
                                       bool is_copy_rotation_campaign,
									   bool     *is_updated)
{
	ATM_DEBUG_DEFINE_FUNC(UpdateCampaign)
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST		values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE 	hselect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS						status;
	SYSTEM_STATUS						status_temp;


	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN, &hselect);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_AddSelectParam(hselect, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, 
											E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &values);						ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, campaign_id);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetChar(values, E_ATMLIB_MPL_CAT_PROP_CMP_VERSION,		version);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_START_TIME,  start_time);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_END_TIME,	end_time);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetChar(values, E_ATMLIB_MPL_CAT_PROP_CMP_TYPE,		campaign_type);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_CMP_IS_OBSOLETE, false);				ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_MAX_IMPRESSIONS,	campman_limitations->max_impressions);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_SPACING,	campman_limitations->min_spacing);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_FREQUENCY_CAP,	campman_limitations->max_impressions_in_time_period);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_VlistSetShort(values, E_ATMLIB_MPL_CAT_PROP_CMP_OPERATOR_SIGNALING, operator_signaling);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);    
    status = ATMLIB_MPL_CAT_VlistSetShort(values, E_ATMLIB_MPL_CAT_PROP_CMP_PROMO_ID, promo_id);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_CMP_IS_COPY_ROTATION_CAMPAIGN, is_copy_rotation_campaign);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, hselect, values);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );
	*is_updated = (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) ? false : true;

	ATM_EXIT_POINT

	if (hselect != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hselect);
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
static SYSTEM_STATUS UpdateAd(uint32_t campaign_id, 
                                 uint32_t ad_id,
                                 bool     *is_updated)
{
    ATM_DEBUG_DEFINE_FUNC(UpdateAd)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEM_STATUS					  status;
    SYSTEM_STATUS					  status_temp;

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ADS_ADS, &hSelect);													
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);	
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,	 E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, ad_id);	
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, &values);																
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID, campaign_id);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID, ad_id);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistSetBool(values, E_ATMLIB_MPL_CAT_PROP_ADS_IS_OBSOLETE, false);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN_ADS, hSelect, values);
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
static SYSTEM_STATUS UpdateCampaignRecoveryData(uint32_t	    campaign_id, 
			    					                uint32_t    expiration_date,
                									uint32_t    deletion_time,
				                					uint32_t	daily_cap,
								                	uint32_t	household_cap,
            	    						        bool        *is_updated)
{
	ATM_DEBUG_DEFINE_FUNC(UpdateCampaignRecoveryData)
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST		values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE 	hselect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS						status;
	SYSTEM_STATUS						status_temp;

	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &hselect);		                ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_AddSelectParam(hselect, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, 
											E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);			        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &values);						            ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, campaign_id);		    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE,expiration_date);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME,deletion_time);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(values, E_ATMLIB_MPL_CAT_PROP_CRD_DAILY_CAP,daily_cap);			    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetShort(values, E_ATMLIB_MPL_CAT_PROP_CRD_HOUSEHOLD_CAP,household_cap);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, hselect, values);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );
	*is_updated = (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) ? false : true;

	ATM_EXIT_POINT

	if (hselect != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hselect);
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
static SYSTEM_STATUS UpdateCampaignCapCounts(uint32_t	campaign_id, 
                                            uint32_t    daily_cap,
                                            uint32_t    household_cap,
									        bool        *is_updated)
{
	ATM_DEBUG_DEFINE_FUNC(UpdateCampaignCapCounts)
	ATMLIB_MPL_CAT_VIEW_VALUE_LIST		values = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE 	hselect = ATMLIB_MPL_CAT_HANDLE_INVALID;
	SYSTEM_STATUS						status;
	SYSTEM_STATUS						status_temp;


	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN, &hselect);		ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_AddSelectParam(hselect, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, 
											E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &values);						ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID, campaign_id);		                ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS,household_cap);		        ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP,	daily_cap);	    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, hselect, values);
	ATM_XERR_GO((status == ATMLIB_MPL_CAT_STATUS_OK) || (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) );
	*is_updated = (status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND) ? false : true;

	ATM_EXIT_POINT

	if (hselect != ATMLIB_MPL_CAT_HANDLE_INVALID)
	{	
		status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(hselect);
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
static SYSTEM_STATUS DeleteNotRecoverableCampaigns(bool *is_space_available)
{
	ATM_DEBUG_DEFINE_FUNC(DeleteNotRecoverableCampaigns)
	SYSTEM_STATUS	status;
	SYSTEM_STATUS	status_temp;    
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;    
    SYSTEMTIME_TIMEDATE current_time = SYSTEMTIME_TIMEDATE_INVALID;
    uint32_t	                        campaign_recovery_period, not_recoverable_time;


    /* Get how many days the recovery data is valid */
    status = CAMPMAN_GetCampaignRecoveryPeriod(&campaign_recovery_period);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);         

    /* Get the current time */
	status = SYSTEMTIME_GetTime(&current_time);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, CAMPMAN_STATUS_ERROR);

    not_recoverable_time = current_time - campaign_recovery_period * SYSTEMTIME_SECS_IN_DAY;
    	
	/* Create Select Spec*/
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_EXPIRED_CRD, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, 
											E_ATMLIB_MPL_CAT_COMPARISON_LESS, not_recoverable_time);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    
    /* Delete FROM the CRD table ALL the items returned by the filter */
    status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,select_handle);
    if (status == ATMLIB_MPL_CAT_STATUS_OK)
    {
        *is_space_available = true;
    }
    else
    {
        *is_space_available = false;
    }   
	ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	ATM_EXIT_POINT      
        /* Free resources */
        if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
        {
            status_temp = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
            ATM_XDEBUG_CHECK_P(status_temp, ATMLIB_MPL_CAT_STATUS_OK);
            status = (SYSTEM_STATUS_IS_OK(status)) ? status_temp : ATM_STATUS_ERROR;
        }

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
	
}


static SYSTEM_STATUS InsertNewCampaignRecoveryDataDeleteOlderCampaign(uint32_t	campaign_id, 
									                                uint32_t    expiration_date,
                                									uint32_t    deletion_time,
				                                					uint32_t	daily_cap,
								                                	uint32_t	household_cap)
{
	ATM_DEBUG_DEFINE_FUNC(InsertNewCampaignRecoveryDataDeleteOlderCampaign)
	SYSTEM_STATUS	status;
	SYSTEM_STATUS	status_temp;    
	ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;    
	ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
	ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
    uint32_t	                        campaign_id_in_table,campaign_recovery_period;


    /* Get how many days the recovery data is valid */
    status = CAMPMAN_GetCampaignRecoveryPeriod(&campaign_recovery_period);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);         

    
	/* Create view on CRD table */
	status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);										    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_CRD);   		    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_CRD_EXPIRATION_DATE);	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	status = ATMLIB_MPL_CAT_NewView(view_spec, &view);												    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
	
	/* Create Select Spec*/
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_EXPIRED_CRD, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, 
											E_ATMLIB_MPL_CAT_COMPARISON_LESS, expiration_date);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    
	
    /* SELECT FROM the CAMPAIGNS table */
	status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
	ATM_XJMP_GO_S(status != ATMLIB_MPL_CAT_STATUS_NOT_FOUND);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);


    status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, &campaign_id_in_table);
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    
    /* Free this view and filter */
    status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);                                                    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
    status = ATMLIB_MPL_CAT_FreeView(view);                                                             ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    view = ATMLIB_MPL_CAT_HANDLE_INVALID;
    status = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);                                              ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
    status = ATMLIB_MPL_CAT_SResultsFree(select_results);                                               ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;    

    /* Set a new select specification to delete only ONE campaign */
	/* Create Select Spec*/
	status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &select_handle);		
	ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);

	status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, 
											E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, campaign_id_in_table);			ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    
    status = ATMLIB_MPL_CAT_Delete(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,select_handle);
    ATM_XERR_GO_P(status, ATMLIB_MPL_CAT_STATUS_OK);
    ATM_LOG_LOW_REPORT_1("Campaign:%d deleted from Campaign Recovery Data table", campaign_id_in_table);

    status = InsertNewCampaignRecoveryData(campaign_id, expiration_date, deletion_time, daily_cap, household_cap);
    ATM_XERR_GO_P(status, CAMPMAN_STATUS_OK);
    ATM_LOG_LOW_REPORT_1("Campaign:%d inserted to Campaign Recovery Data table", campaign_id);
            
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

	status = (SYSTEM_STATUS_IS_OK(status)) ? CAMPMAN_STATUS_OK : CAMPMAN_STATUS_ERROR;
	return (status);
	
}


