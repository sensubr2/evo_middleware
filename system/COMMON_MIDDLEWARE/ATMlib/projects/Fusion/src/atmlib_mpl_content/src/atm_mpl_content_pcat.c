/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: This component is an implementation for campaign 
	data base so it will be called in shourt CDB (insted of ATM_MPL_CAT) 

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
#include "systemlocator.h"
#include "atmlib_mpl_content.h"
#include "content_pcat.h"
#include "pcat_view.h"
#include "pcat_cat.h"
#include "pcat_cat_ext.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_DEFINE_LOGGING_ID

#define ATMLIB_SYNC_DEL_CLIENT_NAME			"ATM1"
#define ATMLIB_PCAT_GET_INFO_CLIENT_NAME	"ATM2"

#define ATMLIB_SYNC_DEL_VIEW_NAME			"ATM_VIEW1"
#define ATMLIB_PCAT_GET_INFO_VIEW_NAME		"ATM_VIEW2"

#define NUM_ENTRIES_GET_PER_ITERATION		50U	/*number of assest to get per iteration, in sync, because trying to get 600 events at once -> can cause memory issues*/

typedef struct STORED_CONTENT_SYNC_OBJ_ 
{
	PCAT_VIEW_VALUE_LIST	value_list; 			
	uint32_t				num_items_in_view; 						  
	uint32_t				num_items_counter; 				          
	uint32_t 				iterator_pos; 						   
	uint32_t				actual_num_items;		   
}STORED_CONTENT_SYNC_OBJ;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*A view is associated with a client_id and thread_id. 
   Need 2 views: 
   (1) For sync on boot-up & deletion
   (2) For GetAdInfoByInstanceID*/

/*(1) Sync & deletion client_id & view handle*/
static PCAT_VIEW_CLIENT_ID SyncDelPcatClientId   = PCAT_VIEW_CLIENT_ID_UNDEF;
static PCAT_VIEW_HANDLE    SyncDelPcatViewHandle = PCAT_VIEW_ILLEGAL;

/*(2) GetInfo client_id & view handle*/
static PCAT_VIEW_CLIENT_ID GetInfoPcatClientId   = PCAT_VIEW_CLIENT_ID_UNDEF;
static PCAT_VIEW_HANDLE    GetInfoPcatViewHandle = PCAT_VIEW_ILLEGAL;

/* This variable used to synchronize PCAT with CMP DB. */
static STORED_CONTENT_SYNC_OBJ StoredContentSyncObj;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static SYSTEM_STATUS CreateViewForSyncAndDelete(void);

static SYSTEM_STATUS CreateViewForGetAdInfo(void);

static SYSTEM_STATUS CreateCridLocator(uint32_t instance_id, SYSTEMLOCATOR_Handle *crid_locator);

static SYSTEM_STATUS GetCridFromLocator(SYSTEMLOCATOR_Handle crid_locator, uint32_t *instance_id);

static SYSTEM_STATUS GetAssetInfoByIterator(STORED_CONTENT_SYNC_OBJ		*obj,
											ATMLIB_CONTENT_ASSET_INFO	*asset_info);
	
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_PCAT_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PCAT_Init)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
	
	status = SYSTEMLOCATOR_Init();
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
	
	status = PCAT_VIEW_Init();
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
	
	ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;  
	return status;
}
/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_PCAT_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_PCAT_Term)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;

	if (SyncDelPcatViewHandle != PCAT_VIEW_ILLEGAL)
	{
		status = PCAT_VIEW_Free(SyncDelPcatViewHandle);
		ATM_XDEBUG_CHECK_P(status, PCAT_VIEW_STATUS_OK);
		SyncDelPcatViewHandle = PCAT_VIEW_ILLEGAL;
	}
	
	if (GetInfoPcatViewHandle != PCAT_VIEW_ILLEGAL)
	{
		status = PCAT_VIEW_Free(GetInfoPcatViewHandle);
		ATM_XDEBUG_CHECK_P(status, PCAT_VIEW_STATUS_OK);
		GetInfoPcatViewHandle = PCAT_VIEW_ILLEGAL;
	}	
	
	
	if (SyncDelPcatClientId != PCAT_VIEW_CLIENT_ID_UNDEF)
	{
		status = PCAT_VIEW_UnRegisterClient(SyncDelPcatClientId);
		ATM_XDEBUG_CHECK_P(status, PCAT_VIEW_STATUS_OK);
		SyncDelPcatClientId   = PCAT_VIEW_CLIENT_ID_UNDEF;
	}
	
	if (GetInfoPcatClientId != PCAT_VIEW_CLIENT_ID_UNDEF)
	{
		status = PCAT_VIEW_UnRegisterClient(GetInfoPcatClientId);
		ATM_XDEBUG_CHECK_P(status, PCAT_VIEW_STATUS_OK);
		GetInfoPcatClientId = PCAT_VIEW_CLIENT_ID_UNDEF;
	}
	
	status = PCAT_VIEW_Term();
	ATM_XDEBUG_CHECK_P(status, PCAT_VIEW_STATUS_OK);
	
	status = SYSTEMLOCATOR_Term();
	ATM_XDEBUG_CHECK_P(status, SYSTEMLOCATOR_STATUS_OK);
	
	status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;  
	return status;
}

/*===========================================================================*/  
SYSTEM_STATUS ATMLIB_MPL_CONTENT_SyncStart(void)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_SyncStart) 
	SYSTEM_STATUS status;
	
	ATM_LOG_LOW_REPORT_0("Start");
	StoredContentSyncObj.value_list			= PCAT_VIEW_VALUE_LIST_ILLEGAL;
	StoredContentSyncObj.num_items_in_view	= 0U;
	StoredContentSyncObj.num_items_counter	= 0U;
	StoredContentSyncObj.iterator_pos		= 1U; 
	StoredContentSyncObj.actual_num_items	= 0U;

	status = CreateViewForSyncAndDelete();
	ATM_XERR_GO_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
	
	status = PCAT_VIEW_GetNumItems(SyncDelPcatViewHandle, &StoredContentSyncObj.num_items_in_view);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	ATM_LOG_LOW_REPORT_1("Num of keep ADS in PCAT:[%d]", StoredContentSyncObj.num_items_in_view);

	status = PCAT_VIEW_MoveByIndex(SyncDelPcatViewHandle, PCAT_VIEW_START);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

	status = ATMLIB_MPL_CONTENT_STATUS_OK;

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/
SYSTEM_STATUS ATMLIB_MPL_CONTENT_SyncGetStoredContent(ATMLIB_CONTENT_ASSET_INFO * asset_info)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_SyncGetStoredContent)
	STORED_CONTENT_SYNC_OBJ	*obj = &StoredContentSyncObj;
	uint32_t				num_items_get;
	bool					is_end_of_view = false;
	SYSTEM_STATUS			status;
	
	if (obj->num_items_counter >= obj->num_items_in_view) 
	{
		ATM_LOG_LOW_REPORT_0("Reached EOL");
		if (obj->value_list != PCAT_VIEW_VALUE_LIST_ILLEGAL)
		{	/* avoid memory leaks */
			status = PCAT_VIEW_VLIST_Free(obj->value_list);
			ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
			obj->value_list = PCAT_VIEW_VALUE_LIST_ILLEGAL;
		}		
		status = ATMLIB_MPL_CONTENT_STATUS_END_OF_LIST;
	}
	else
	{
		if (obj->iterator_pos == 1U)
		{	/* new iteration */
		    /*if less that 50 entries left - request remainder of entries only*/
			num_items_get = obj->num_items_in_view - obj->num_items_counter;
			num_items_get = (num_items_get > NUM_ENTRIES_GET_PER_ITERATION) ? NUM_ENTRIES_GET_PER_ITERATION : num_items_get;
			status = PCAT_VIEW_Select(SyncDelPcatViewHandle, num_items_get ,&obj->actual_num_items, &is_end_of_view, &obj->value_list);
			ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
		}

		if (obj->iterator_pos <= obj->actual_num_items)
		{	/* Get the asset */
			status = GetAssetInfoByIterator(obj, asset_info);
			ATM_XERR_GO_P(status, ATMLIB_MPL_CONTENT_STATUS_OK);
		}
		
		if (obj->iterator_pos > obj->actual_num_items)
		{	/* for next iteraion */
			status = PCAT_VIEW_VLIST_Free(obj->value_list);
			ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
			obj->value_list = PCAT_VIEW_VALUE_LIST_ILLEGAL;
			
			/*reset iterator_pos*/
			obj->iterator_pos = 1U;
			obj->actual_num_items = 0U;
					
			status = PCAT_VIEW_MoveByIndex(SyncDelPcatViewHandle, (obj->num_items_counter+1U));
			ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
		}		

		status = ATMLIB_MPL_CONTENT_STATUS_OK;
	}

	ATM_EXIT_POINT
	return status;
}

/*===========================================================================*/  
SYSTEM_STATUS ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID(uint32_t	instance_id, 
													   AD_CONTENT_INFO	*pAdInfo)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
	SYSTEM_STATUS temp_status = ATMLIB_MPL_CONTENT_STATUS_OK;
	PCAT_VIEW_FILTERSPEC_HANDLE filter_spec_handle = PCAT_VIEW_FILTERSPEC_HANDLE_ILLEGAL;
	PCAT_VIEW_VALUE_LIST value_list = PCAT_VIEW_VALUE_LIST_ILLEGAL;
	uint32_t num_items_get = 1U;
	uint32_t actual_num_items = 0U;
	bool is_end_of_view = false;
	PCAT_VIEW_OBJECT_ID object_id = 0U;
	SYSTEMLOCATOR_Handle crid_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
		
	/*create view once*/
	status = CreateViewForGetAdInfo();
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));		
		
	status = PCAT_VIEW_FILTERSPEC_New(&filter_spec_handle);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));	
	
	status = CreateCridLocator(instance_id, &crid_locator);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));	
	
	status = PCAT_VIEW_FILTERSPEC_SetFilterParameterTypeSystemLocator(filter_spec_handle,
																	  PCAT_CAT_FILTER_PARAM_TYPE_SYSTEMLOCATOR,
																	  crid_locator);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));	

	status = PCAT_VIEW_SetFilterSpecification(GetInfoPcatViewHandle, filter_spec_handle);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	status = PCAT_VIEW_MoveByIndex (GetInfoPcatViewHandle, PCAT_VIEW_START);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
	
	status = PCAT_VIEW_Select(GetInfoPcatViewHandle, num_items_get ,&actual_num_items, &is_end_of_view, &value_list);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
	
	if (actual_num_items > 0U)
	{
		pAdInfo->nAdInstanceID = instance_id;
		
		/*not sure about this casting!!!*/
		status = PCAT_VIEW_VLIST_Get64Bit(value_list, 1U, PCAT_CAT_PROP_IN_PTS, (xint64_t*)&(pAdInfo->nInPts));
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
		
		status = PCAT_VIEW_VLIST_Get64Bit(value_list, 1U, PCAT_CAT_PROP_OUT_PTS, (xint64_t*)&(pAdInfo->nOutPts));
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
                        
		status = PCAT_VIEW_VLIST_GetInt(value_list, 1U, PCAT_CAT_PROP_ACTUAL_DURATION , &(pAdInfo->nDuration));
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));						
	
		/*create system locator*/
		status = PCAT_VIEW_VLIST_GetID(value_list, 1U, &object_id);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));					
                                   
		status = PCAT_VIEW_CreateSystemLocator (object_id, &(pAdInfo->hSystemLocator));
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));	
  
	}
	else
	{
		status = ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND;
		ATM_LOG_LOW_REPORT_1("Instance:[%d] not found in PCAT DB", instance_id);

	}
	ATM_EXIT_POINT
	
	if (filter_spec_handle != PCAT_VIEW_FILTERSPEC_HANDLE_ILLEGAL)
	{
		temp_status = PCAT_VIEW_FILTERSPEC_Free(filter_spec_handle);
		ATM_XDEBUG_CHECK_P(temp_status, PCAT_VIEW_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	}
	
	if (value_list != PCAT_VIEW_VALUE_LIST_ILLEGAL)
	{
		temp_status = PCAT_VIEW_VLIST_Free(value_list);
		ATM_XDEBUG_CHECK_P(temp_status, PCAT_VIEW_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	}
	
	if (crid_locator != SYSTEMLOCATOR_ILLEGAL_HANDLE)
	{
		temp_status = SYSTEMLOCATOR_Delete(crid_locator);
		ATM_XDEBUG_CHECK_P(temp_status, SYSTEMLOCATOR_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	}
	
	if (status != ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND)
	{
		status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;  
	}
	return status;
}

/*===========================================================================*/  
SYSTEM_STATUS ATMLIB_MPL_CONTENT_DeleteAsset(uint32_t instance_id)
{
	ATM_DEBUG_DEFINE_FUNC(ATMLIB_MPL_CONTENT_DeleteAsset)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
	SYSTEM_STATUS temp_status = ATMLIB_MPL_CONTENT_STATUS_OK;
	PCAT_VIEW_FILTERSPEC_HANDLE filter_spec_handle = PCAT_VIEW_FILTERSPEC_HANDLE_ILLEGAL;
	PCAT_VIEW_VALUE_LIST value_list = PCAT_VIEW_VALUE_LIST_ILLEGAL;
	PCAT_VIEW_VALUE_LIST value_list1 = PCAT_VIEW_VALUE_LIST_ILLEGAL;
	PCAT_VIEW_VALUE_LIST value_list2 = PCAT_VIEW_VALUE_LIST_ILLEGAL;
	uint32_t num_items_get = 1U;
	uint32_t actual_num_items = 0U;
	bool is_end_of_view = false;
	PCAT_VIEW_OBJECT_ID booking_object_id = PCAT_VIEW_OBJECT_ID_ILLEGAL;
	PCAT_VIEW_OBJECT_ID event_object_id = PCAT_VIEW_OBJECT_ID_ILLEGAL;
	PCAT_VIEW_PROP prop_list1[]= {PCAT_CAT_PROP_KEEP_STATUS};
	PCAT_VIEW_PROP prop_list2[] = {PCAT_CAT_PROP_PUSH_LOCATOR};
	SYSTEMLOCATOR_Handle crid_locator_for_filter = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	SYSTEMLOCATOR_Handle crid_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
		 
	status = CreateViewForSyncAndDelete();
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
	
	status = PCAT_VIEW_FILTERSPEC_New(&filter_spec_handle);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));	

	status = CreateCridLocator(instance_id, &crid_locator_for_filter);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));		
	
	status = PCAT_VIEW_FILTERSPEC_SetFilterParameterTypeSystemLocator(filter_spec_handle,
																	  PCAT_CAT_FILTER_PARAM_TYPE_SYSTEMLOCATOR,
																	  crid_locator_for_filter);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));	

	status = PCAT_VIEW_SetFilterSpecification(SyncDelPcatViewHandle, filter_spec_handle);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
	
	status = PCAT_VIEW_MoveByIndex (SyncDelPcatViewHandle, PCAT_VIEW_START);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
		
	status = PCAT_VIEW_Select(SyncDelPcatViewHandle, num_items_get ,&actual_num_items, &is_end_of_view, &value_list);
	ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));

	if (actual_num_items > 0U)
	{
		/*for keep_status*/
		status = PCAT_VIEW_VLIST_GetPropID(value_list, 1U, PCAT_CAT_PROP_BOOKING_OBJECT_ID, &booking_object_id);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
    
		status = PCAT_VIEW_VLIST_New(PCAT_CAT_OBJECT_TYPE_BOOKING, 1U, prop_list1, 1U, &value_list1);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));                    
		
		status = PCAT_VIEW_VLIST_SetID (value_list1, 1U, booking_object_id);
        ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));  	                    		
		
		status = PCAT_VIEW_VLIST_SetBoolean(value_list1, 1U, PCAT_CAT_PROP_KEEP_STATUS, false);
        ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
		
		/*for crid*/
		status = PCAT_VIEW_VLIST_GetPropID (value_list, 1U, PCAT_CAT_PROP_ITEM_OBJECT_ID, &event_object_id);
        ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
		
		status = PCAT_VIEW_VLIST_New(PCAT_CAT_OBJECT_TYPE_BDL_ITEM, 1U, prop_list2, 1U, &value_list2);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));        
		
		status = PCAT_VIEW_VLIST_SetID (value_list2, 1U, event_object_id);
        ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));  	          

		status = CreateCridLocator(0U, &crid_locator);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));      
				
		status = PCAT_VIEW_VLIST_SetSystemLocator (value_list2, 1U, PCAT_CAT_PROP_PUSH_LOCATOR, crid_locator);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));              

		/* Update in one transaction. */
		status = PCAT_VIEW_TRANSACTION_Start(SyncDelPcatClientId);
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
		
		status = PCAT_VIEW_Update(SyncDelPcatClientId, PCAT_CAT_OBJECT_TYPE_BOOKING, value_list1);

		if (SYSTEM_STATUS_IS_OK(status))
		{
			status = PCAT_VIEW_Update(SyncDelPcatClientId, PCAT_CAT_OBJECT_TYPE_BDL_ITEM, value_list2);
		}

		if (SYSTEM_STATUS_IS_OK(status))
		{
			/* Commit */
			status = PCAT_VIEW_TRANSACTION_Commit(SyncDelPcatClientId);
		}
		else
		{
			/* Rollback, keeping the status. */
			(void)PCAT_VIEW_TRANSACTION_Rollback(SyncDelPcatClientId);
		}
		ATM_XERR_GO(SYSTEM_STATUS_IS_OK(status));
		
		ATM_LOG_LOW_REPORT_1("Instance:[%d] found in PCAT DB. Set: Keep=false, crid=0", instance_id);
	}
	else
	{
		status = ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND;
		ATM_LOG_LOW_REPORT_1("Instance:[%d] not found in PCAT DB", instance_id);

	}
	ATM_EXIT_POINT	
	
	if (filter_spec_handle != PCAT_VIEW_FILTERSPEC_HANDLE_ILLEGAL)
	{
		temp_status = PCAT_VIEW_FILTERSPEC_Free(filter_spec_handle);
		ATM_XDEBUG_CHECK_P(temp_status, PCAT_VIEW_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : ATMLIB_MPL_CONTENT_STATUS_ERROR;
		
		temp_status = PCAT_VIEW_ResetFilterSpecification(SyncDelPcatViewHandle , PCAT_VIEW_FILTERSPEC_HANDLE_ILLEGAL);	
		ATM_XDEBUG_CHECK_P(temp_status, PCAT_VIEW_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : ATMLIB_MPL_CONTENT_STATUS_ERROR;	
	}
	
	if (value_list != PCAT_VIEW_VALUE_LIST_ILLEGAL)
	{
		temp_status = PCAT_VIEW_VLIST_Free(value_list);
		ATM_XDEBUG_CHECK_P(temp_status, PCAT_VIEW_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : ATMLIB_MPL_CONTENT_STATUS_ERROR;
		
	}
	
	if (value_list1 != PCAT_VIEW_VALUE_LIST_ILLEGAL)
	{
		temp_status = PCAT_VIEW_VLIST_Free(value_list1);
		ATM_XDEBUG_CHECK_P(temp_status, PCAT_VIEW_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	}
	
	if (value_list2 != PCAT_VIEW_VALUE_LIST_ILLEGAL)
	{
		temp_status = PCAT_VIEW_VLIST_Free(value_list2);
		ATM_XDEBUG_CHECK_P(temp_status, PCAT_VIEW_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	}
	
	if (crid_locator != SYSTEMLOCATOR_ILLEGAL_HANDLE)
	{
		temp_status = SYSTEMLOCATOR_Delete(crid_locator);
		ATM_XDEBUG_CHECK_P(temp_status, SYSTEMLOCATOR_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	}
	
	if (crid_locator_for_filter != SYSTEMLOCATOR_ILLEGAL_HANDLE)
	{
		temp_status = SYSTEMLOCATOR_Delete(crid_locator_for_filter);
		ATM_XDEBUG_CHECK_P(temp_status, SYSTEMLOCATOR_STATUS_OK);
		status = (SYSTEM_STATUS_IS_OK(temp_status)) ? status : ATMLIB_MPL_CONTENT_STATUS_ERROR;
	}
	
	if (status != ATMLIB_MPL_CONTENT_STATUS_NOT_FOUND)
	{
		status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;  
	}
	return status;
}

/*****************************************************************************/
/***********************		Private functions 	   **********************/
/*****************************************************************************/
/*---------------------------------------------------------------------------*/
/** @brief  Creates PCAT client_id and view for ATMLIB_MPL_CONTENT_SyncGetStoredContent & ATMLIB_MPL_CONTENT_DeleteAsset
    @return none
*/
static SYSTEM_STATUS CreateViewForSyncAndDelete(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CreateViewForSyncAndDelete)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
	PCAT_VIEW_SPEC_HANDLE view_spec = PCAT_VIEW_SPEC_ILLEGAL;

	PCAT_VIEW_PROP prop_list[] = {PCAT_CAT_PROP_PUSH_LOCATOR,
								  PCAT_CAT_PROP_CONTENT_STATUS,
								  PCAT_CAT_PROP_RECORD_STATUS,
								  PCAT_CAT_PROP_ITEM_OBJECT_ID,
								  PCAT_CAT_PROP_BOOKING_OBJECT_ID};	
	
	/*create once only*/
	ATM_XJMP_GO_S((SyncDelPcatClientId == PCAT_VIEW_CLIENT_ID_UNDEF) && (SyncDelPcatViewHandle == PCAT_VIEW_ILLEGAL));
		
	status = PCAT_VIEW_RegisterClient (ATMLIB_SYNC_DEL_CLIENT_NAME, &SyncDelPcatClientId);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
             
	status = PCAT_VIEW_VIEWSPEC_CreateEmpty(&view_spec);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = PCAT_VIEW_VIEWSPEC_SetFilterType(view_spec, PCAT_CAT_FILTER_TYPE_ALL_KEEP_DYNAMIC_ADS);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = PCAT_VIEW_VIEWSPEC_SetSortType(view_spec, PCAT_CAT_SORT_TYPE_NONE);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = PCAT_VIEW_VIEWSPEC_SetPropertyList(view_spec, prop_list, sizeof(prop_list)/sizeof(PCAT_VIEW_PROP));
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = PCAT_VIEW_New(SyncDelPcatClientId, ATMLIB_SYNC_DEL_VIEW_NAME, view_spec, &SyncDelPcatViewHandle);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	
	ATM_EXIT_POINT
	if (view_spec != PCAT_VIEW_SPEC_ILLEGAL)
	{
		status = PCAT_VIEW_VIEWSPEC_Free(view_spec);
	}
	
	status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;  
	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief  Creates PCAT client_id and view for ATMLIB_MPL_CONTENT_GetAdInfoByInstanceID
    @return none
*/
static SYSTEM_STATUS CreateViewForGetAdInfo(void)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CreateViewForGetAdInfo)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
	PCAT_VIEW_SPEC_HANDLE view_spec = PCAT_VIEW_SPEC_ILLEGAL;

	PCAT_VIEW_PROP prop_list[] = {PCAT_CAT_PROP_PUSH_LOCATOR,
								  PCAT_CAT_PROP_ACTUAL_DURATION,
								  PCAT_CAT_PROP_IN_PTS,
								  PCAT_CAT_PROP_OUT_PTS};
								  
	/*create once only*/
	ATM_XJMP_GO_S((GetInfoPcatClientId == PCAT_VIEW_CLIENT_ID_UNDEF) && (GetInfoPcatViewHandle == PCAT_VIEW_ILLEGAL));
	
	status = PCAT_VIEW_RegisterClient (ATMLIB_PCAT_GET_INFO_CLIENT_NAME, &GetInfoPcatClientId);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
             
	status = PCAT_VIEW_VIEWSPEC_CreateEmpty(&view_spec);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = PCAT_VIEW_VIEWSPEC_SetFilterType(view_spec, PCAT_CAT_FILTER_TYPE_ALL_KEEP_DYNAMIC_ADS);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = PCAT_VIEW_VIEWSPEC_SetSortType(view_spec, PCAT_CAT_SORT_TYPE_NONE);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = PCAT_VIEW_VIEWSPEC_SetPropertyList(view_spec, prop_list, sizeof(prop_list)/sizeof(PCAT_VIEW_PROP));
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);

	status = PCAT_VIEW_New(GetInfoPcatClientId, ATMLIB_PCAT_GET_INFO_VIEW_NAME, view_spec, &GetInfoPcatViewHandle);
	ATM_XERR_GO_STR(SYSTEM_STATUS_IS_OK(status), "status", status);
	
	ATM_EXIT_POINT
	if (view_spec != PCAT_VIEW_SPEC_ILLEGAL)
	{
		status = PCAT_VIEW_VIEWSPEC_Free(view_spec);		
	}
	
	status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;  
	return status;
}
/*---------------------------------------------------------------------------*/
/** @brief  Creates SYSTEMLOCATOR_Handle for the instance_id
    @return none
*/
static SYSTEM_STATUS CreateCridLocator(uint32_t instance_id, SYSTEMLOCATOR_Handle *crid_locator)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CreateCridLocator)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
#if defined(METADATA_SI_DVB_MH_UPDATE_CAROUSEL)
    SYSTEMLOCATOR_Protocol protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
#else
    SYSTEMLOCATOR_Protocol protocol = SYSTEMLOCATOR_PROTOCOL_XSI;
#endif
 
    status = SYSTEMLOCATOR_CreateEmpty(protocol, SYSTEMLOCATOR_TYPE_PUSH_VOD_ITEM, crid_locator);
	ATM_XERR_GO_P(status, SYSTEMLOCATOR_STATUS_OK);

	status = SYSTEMLOCATOR_SetIntegerProperty(*crid_locator, SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID, instance_id);
	ATM_XERR_GO_P(status, SYSTEMLOCATOR_STATUS_OK);

    ATM_EXIT_POINT
	status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;  
	return status;
}

/*---------------------------------------------------------------------------*/
/** @brief  Retrieves instance_id from SYSTEMLOCATOR_Handle
    @return none
*/
static SYSTEM_STATUS GetCridFromLocator(SYSTEMLOCATOR_Handle crid_locator, uint32_t *instance_id)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(GetCridFromLocator)
	SYSTEM_STATUS status = ATMLIB_MPL_CONTENT_STATUS_OK;
	
	status = SYSTEMLOCATOR_GetIntegerProperty(crid_locator, SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID, instance_id);
	ATM_LOG_LOW_REPORT_2("status=%d status=0x%x",status,status);
	
	status = (SYSTEM_STATUS_IS_OK(status))? ATMLIB_MPL_CONTENT_STATUS_OK : ATMLIB_MPL_CONTENT_STATUS_ERROR;  
	return status;                
}

/*---------------------------------------------------------------------------*/
/** @brief  
    @return 
*/
static SYSTEM_STATUS GetAssetInfoByIterator(STORED_CONTENT_SYNC_OBJ		*obj,
											ATMLIB_CONTENT_ASSET_INFO	*asset_info)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(GetAssetInfoByIterator)
	uint32_t				crid;
	SYSTEMLOCATOR_Handle	crid_locator;
	uint32_t				content_status;
	uint32_t				record_status;
	SYSTEM_STATUS			status;
	
	/*Note: no need to free crid_locator, because PCAT_VIEW_VLIST_Free() frees all locators*/
	status = PCAT_VIEW_VLIST_GetSystemLocator(obj->value_list, obj->iterator_pos, PCAT_CAT_PROP_PUSH_LOCATOR, &crid_locator);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
	
	status = GetCridFromLocator(crid_locator, &crid);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);
	asset_info->instance_id = crid;
	
	status = PCAT_VIEW_VLIST_GetInt(obj->value_list, obj->iterator_pos, PCAT_CAT_PROP_CONTENT_STATUS, &content_status);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

	status = PCAT_VIEW_VLIST_GetInt(obj->value_list, obj->iterator_pos, PCAT_CAT_PROP_RECORD_STATUS, &record_status);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATMLIB_MPL_CONTENT_STATUS_ERROR);

	if ((content_status == (uint32_t)PCAT_CAT_CONTENT_STATUS_ALL) && (record_status == (uint32_t)PCAT_CAT_RECORD_STATUS_ENDED))
	{
		asset_info->asset_status = E_CONTENT_ASSET_STATUS_AVAILABLE;	
	}
	else
	{
		asset_info->asset_status = E_CONTENT_ASSET_STATUS_UNAVAILABLE;	
	}
		
	obj->iterator_pos++;
	obj->num_items_counter++;
	status = ATMLIB_MPL_CONTENT_STATUS_OK;

	ATM_EXIT_POINT
	return(status);
}


