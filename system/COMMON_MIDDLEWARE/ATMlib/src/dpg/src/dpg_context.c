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
#include "systemtime.h"
#include "systemconfig.h"
#include <string.h>

/* project include files */
#include "dpg_context.h"

#include "fusionsafec.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

#define MAX_HANDLE_SEQ_NUM					0xffffffffU
#define SECONDS_IN_MINUTE					60U
#define CONTEXT_LIST_POOL_SIZE						2U

#define DEFAULT_CAMPAIGNS_CAMP_LIST				200U
#define DEFAULT_MAX_CONTEXTS_OBJECTS			5U

typedef struct DPG_CONTEXT_INTERNAL_CAP_NODE_
{
	uint32_t		campaign_id;
	uint32_t		internal_cap;
	uint32_t		internal_daily_cap;
	uint32_t		internal_last_impression_date;
}DPG_CONTEXT_INTERNAL_CAP_NODE; 

typedef struct DPG_CONTEXT_CAMP_LIST_
{
	DPG_CONTEXT_INTERNAL_CAP_NODE	*pCamp_array;
	uint8_t							num_campaigns;
	uint8_t							last_selected_index;
	uint32_t						last_selected_campaign_id;
}DPG_CONTEXT_CAMP_LIST; 

typedef struct DPG_CONTEXT_CONTEXT_CLASS_
{
	DPG_CONTEXT_CAMP_LIST	list_pool[CONTEXT_LIST_POOL_SIZE];
	DPG_CONTEXT_CAMP_LIST	*master_list;
	DPG_CONTEXT_CAMP_LIST	*test_list;

	ATM_COMMON_HANDLE		context_handle;
	ATM_COMMON_CONTEXT_TYPE	context_type;
}DPG_CONTEXT_CONTEXT_CLASS; 

/*****************************************************************************\
  \Constants
\*****************************************************************************/
ATM_DEFINE_LOGGING_ID

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static DPG_CONTEXT_CONTEXT_CLASS *pObjArray;

/* memman allocators */
static MEMMAN_API_Allocator *pCampListAllocator = NULL;
static MEMMAN_API_Allocator *pContextObjectAllocator = NULL;
static uint32_t MaxCampaignsInCampList = 0U;
static uint32_t MaxContextObjects = 0U;	

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static DPG_CONTEXT_CONTEXT_CLASS* FindContextObject(ATM_COMMON_HANDLE	context_handle);
static DPG_CONTEXT_CONTEXT_CLASS* GetNewContextObject(void);

static SYSTEM_STATUS CheckGlobalLimitations(const CAMPMAN_CAMPAIGN_LIMITATIONS	*limitations, 
											DPG_CONTEXT_CAMPAIGN_LIMITATION_CHECK	*limitation_check);

static SYSTEM_STATUS CheckLocalLimitations(DPG_CONTEXT_CAMP_LIST		*list,
										   uint32_t						campaign_id,
										   const CAMPMAN_CAMPAIGN_LIMITATIONS	*limitations, 
										   DPG_CONTEXT_CAMPAIGN_LIMITATION_CHECK		*limitation_check);

static void CheckLimitations(const CAMPMAN_CAMPAIGN_LIMITATIONS	 *limitations,
						 uint32_t				used_impressions,
						 uint32_t				used_daily_impressions,
						 uint32_t				time_delta,
						 DPG_CONTEXT_CAMPAIGN_LIMITATION_CHECK			*limitation_check);

static bool FindCampaign(const DPG_CONTEXT_CAMP_LIST	*list,
						 uint32_t				campaign_id,
						 uint8_t				*camp_index);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		API functions	  	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void DPG_CONTEXT_Init(void)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CONTEXT_Init)
	uint8_t i;
	SYSTEM_STATUS	status = DPG_STATUS_OK;
	SYSTEMCONFIG_HANDLE	  file_handle = SYSTEMCONFIG_HANDLE_INVALID;

	ATM_LOG_LOW_REPORT_0("start open file");

	/* read values from config */
	status = SYSTEMCONFIG_OpenFile(ATMLIB_CONFIG_FILE_NAME, &file_handle);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, ATM_STATUS_ERROR);	

	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          DPG_CONFIG_FILE_SECTION_NAME, 
										  "MAX_CONTEXTS_OBJECTS",
										  &MaxContextObjects);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_CONTEXTS_OBJECTS from config, using default ");
		MaxContextObjects = DEFAULT_MAX_CONTEXTS_OBJECTS;
	}	
	
	status = SYSTEMCONFIG_GetIntegerValue(file_handle,
                                          DPG_CONFIG_FILE_SECTION_NAME, 
										  "MAX_CAMPAIGNS_IN_CAMP_LIST",
										  &MaxCampaignsInCampList);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ATM_LOG_ERROR_0("failed to read MAX_CAMPAIGNS_IN_CAMP_LIST from config, using default ");
		MaxCampaignsInCampList = DEFAULT_CAMPAIGNS_CAMP_LIST;
	}	

	ATM_LOG_LOW_REPORT_0("set dpg context memory");
	
	pContextObjectAllocator = MEMMAN_API_CreateAllocatorP(

										ATMLIB_GetMemPool(),

										( (uint32_t)sizeof(DPG_CONTEXT_CONTEXT_CLASS)*MaxContextObjects),

										1U, 0U);	
	
	ATM_XERR_CHECK_RAISE(pContextObjectAllocator != NULL, status, ATM_STATUS_ERROR);											
	
	pCampListAllocator = MEMMAN_API_CreateAllocatorP(

										ATMLIB_GetMemPool(),

										( (uint32_t)sizeof(DPG_CONTEXT_INTERNAL_CAP_NODE) * MaxCampaignsInCampList ),

										MaxContextObjects * CONTEXT_LIST_POOL_SIZE, 0U);

	ATM_XERR_CHECK_RAISE(pCampListAllocator != NULL, status, ATM_STATUS_ERROR);		
	
	pObjArray = MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pContextObjectAllocator);
	ATM_XERR_CHECK_RAISE(pObjArray != NULL, status, ATM_STATUS_ERROR);
	
	for (i=0u; i<MaxContextObjects; i++) 
	{
		pObjArray[i].context_handle	= ATM_COMMON_HANDLE_INVALID;
		pObjArray[i].list_pool[0].pCamp_array = MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pCampListAllocator);
		ATM_XERR_CHECK_RAISE(pObjArray[i].list_pool[0].pCamp_array != NULL, status, ATM_STATUS_ERROR);
		pObjArray[i].list_pool[1].pCamp_array = MEMMAN_API_AllocElementP(ATMLIB_GetMemPool(), pCampListAllocator);		
		ATM_XERR_CHECK_RAISE(pObjArray[i].list_pool[1].pCamp_array != NULL, status, ATM_STATUS_ERROR);
		pObjArray[i].master_list		= &(pObjArray[i].list_pool[0]);
		pObjArray[i].test_list		= &(pObjArray[i].list_pool[1]);
	}
	
	ATM_EXIT_POINT
	if (file_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
        (void)SYSTEMCONFIG_CloseFile(file_handle);
	}
	return;		
}

/*===========================================================================*/
void DPG_CONTEXT_Term(void)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CONTEXT_Term)
    uint32_t i;

	ATM_LOG_LOW_REPORT_0("Enter");	
	
	for (i=0u; i<MaxContextObjects; i++) 
	{
		if ( pObjArray[i].list_pool[0].pCamp_array != NULL )
		{
			(void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pCampListAllocator, (void*)(pObjArray[i].list_pool[0].pCamp_array));	
		}	
		if ( pObjArray[i].list_pool[1].pCamp_array != NULL )
		{
			(void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pCampListAllocator, (void*)(pObjArray[i].list_pool[1].pCamp_array));	
		}	
	}
	
	if ( pObjArray != NULL )
	{
		(void)MEMMAN_API_FreeElementP(ATMLIB_GetMemPool(), pContextObjectAllocator, (void*)(pObjArray));	
	}		
	if (pCampListAllocator != NULL)
	{
		(void)MEMMAN_API_DestroyAllocatorP(ATMLIB_GetMemPool(), pCampListAllocator);
		pCampListAllocator = NULL;
	}	
	if (pContextObjectAllocator != NULL)
	{
		(void)MEMMAN_API_DestroyAllocatorP(ATMLIB_GetMemPool(), pContextObjectAllocator);
		pContextObjectAllocator = NULL;
	}	
	MaxCampaignsInCampList = 0U;
	MaxContextObjects = 0U;		
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CONTEXT_Create(ATM_COMMON_HANDLE			*context_handle,
								 const ATM_COMMON_CONTEXT_INFO	*context_info)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CONTEXT_Create)
	static uint32_t				handle_seq_num = 1U; 
	DPG_CONTEXT_CONTEXT_CLASS	*obj;
	SYSTEM_STATUS				status = DPG_STATUS_OK;

	obj = GetNewContextObject();
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_ERROR);

	if(handle_seq_num == MAX_HANDLE_SEQ_NUM)
	{	/*if we've reached the max seq num, reset the seq_nem*/
		handle_seq_num = 1U;
	}
	*context_handle = (ATM_COMMON_HANDLE)handle_seq_num;
	handle_seq_num++;	

	obj->context_handle = *context_handle;
	obj->context_type = context_info->context_type;
	ATM_LOG_LOW_REPORT_2("context_handle: 0x%x, context_type: %d", obj->context_handle,obj->context_type);

	ATM_EXIT_POINT
	return(status);	
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CONTEXT_Destroy(ATM_COMMON_HANDLE	context_handle)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CONTEXT_Destroy)
	DPG_CONTEXT_CONTEXT_CLASS *obj;
	uint8_t i;
    errno_t rc;

	ATM_LOG_LOW_REPORT_1("Enter, context_handle: 0x%x", context_handle);
	obj = FindContextObject(context_handle);
	if (obj != NULL)
	{
		obj->context_handle = ATM_COMMON_HANDLE_INVALID;
		ATM_LOG_LOW_REPORT_0("reset dpg context datastructure to default value");
		for (i=0U; i<CONTEXT_LIST_POOL_SIZE; i++)
		{
			obj->list_pool[i].num_campaigns = 0U;
			obj->list_pool[i].last_selected_campaign_id = 0U;
			obj->list_pool[i].last_selected_index = 0U;
            rc = memset_s (obj->list_pool[i].pCamp_array, (sizeof(DPG_CONTEXT_INTERNAL_CAP_NODE) * MaxCampaignsInCampList ),
                    0U,(sizeof(DPG_CONTEXT_INTERNAL_CAP_NODE) * MaxCampaignsInCampList ));
            if(rc != EOK)
            {
               ATM_LOG_ERROR_0("memset_s failed");
            }
		}
	}

	return(DPG_STATUS_OK);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CONTEXT_ChangeType(ATM_COMMON_HANDLE			context_handle,
									 ATM_COMMON_CONTEXT_TYPE	new_type)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CONTEXT_ChangeType)
	DPG_CONTEXT_CONTEXT_CLASS	*obj;
	SYSTEM_STATUS				status = DPG_STATUS_OK;

	obj = FindContextObject(context_handle);
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_INVALID_PARAMS);
	
	ATM_LOG_LOW_REPORT_3("Enter, context_handle: 0x%x, new type: %d, old type: %d", context_handle, new_type, obj->context_type);

	if (obj->context_type != new_type)
	{
		obj->context_type = new_type;
		obj->master_list->num_campaigns = 0u;
	}

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CONTEXT_BeginTransaction(ATM_COMMON_HANDLE	context_handle)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CONTEXT_BeginTransaction)
	SYSTEM_STATUS			status = DPG_STATUS_OK;
	DPG_CONTEXT_CONTEXT_CLASS	*obj;
    errno_t rc;

	ATM_LOG_LOW_REPORT_1("context_handle: 0x%x", context_handle);
	obj = FindContextObject(context_handle);
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_INVALID_PARAMS);

	if (obj->context_type == E_ATM_COMMON_CONTEXT_TYPE_LOCAL)
	{	/* Only for local context - copy CAMP_LIST */
		obj->test_list->num_campaigns = obj->master_list->num_campaigns;
		obj->test_list->last_selected_index = obj->master_list->last_selected_index;
		obj->test_list->last_selected_campaign_id = obj->master_list->last_selected_campaign_id;
        rc = memcpy_s(obj->test_list->pCamp_array, sizeof(DPG_CONTEXT_INTERNAL_CAP_NODE)*MaxCampaignsInCampList,
                      obj->master_list->pCamp_array, sizeof(DPG_CONTEXT_INTERNAL_CAP_NODE)*MaxCampaignsInCampList);
        ATM_XERR_GO(rc == EOK);
	}

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CONTEXT_EndTransaction(ATM_COMMON_HANDLE	context_handle,
										bool				to_commit)
{	
	ATM_DEBUG_DEFINE_FUNC(SYSTEM_STATUSDPG_CONTEXT_EndTransaction)
	SYSTEM_STATUS				status = DPG_STATUS_OK;
	DPG_CONTEXT_CONTEXT_CLASS	*obj;
	DPG_CONTEXT_CAMP_LIST		*temp;

	ATM_LOG_LOW_REPORT_1("context_handle: 0x%x", context_handle);
	ATM_XJMP_GO_S(to_commit == true);
	obj = FindContextObject(context_handle);
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_INVALID_PARAMS);

	if (obj->context_type == E_ATM_COMMON_CONTEXT_TYPE_LOCAL)
	{	/* Only for local context - swap master and test */
		temp = obj->test_list;
		obj->test_list = obj->master_list;
		obj->master_list = temp;
	}

	ATM_EXIT_POINT
	return(status);	
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CONTEXT_CheckLimitations(ATM_COMMON_HANDLE			context_handle,
										   uint32_t						campaign_id,
										   const CAMPMAN_CAMPAIGN_LIMITATIONS *limitations,
										   DPG_CONTEXT_CAMPAIGN_LIMITATION_CHECK		*limitation_check,
													bool                         *is_live_session)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CONTEXT_CheckLimitations)
	DPG_CONTEXT_CONTEXT_CLASS	*obj;
	SYSTEM_STATUS				status = DPG_STATUS_OK;

	*limitation_check = DPG_CAMPAIGN_LIMITATION_NONE;
	obj = FindContextObject(context_handle);
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_INVALID_PARAMS);

	ATM_LOG_LOW_REPORT_7("campaign_id[%u], limitations[%d, %d, %d, %d, %d, %d]", campaign_id,
							limitations->used_impressions, limitations->max_impressions, limitations->used_daily_impressions,
							limitations->max_impressions_in_time_period, limitations->last_impression_date, limitations->min_spacing);
	switch (obj->context_type)
	{
		case E_ATM_COMMON_CONTEXT_TYPE_GLOBAL:	
		case E_ATM_COMMON_CONTEXT_TYPE_GLOBAL_RECORD:
			status = CheckGlobalLimitations(limitations, limitation_check);
			*is_live_session = true;
			ATM_LOG_LOW_REPORT_2("Live or Record session :camp id: [%u],Is Live session = %d", campaign_id, *is_live_session);
			break;		
				
		case E_ATM_COMMON_CONTEXT_TYPE_LOCAL:	
			status = CheckLocalLimitations(obj->test_list, campaign_id, limitations, limitation_check);
			ATM_LOG_LOW_REPORT_2("playback session:camp id: [%u],Is Live session = %d", campaign_id, *is_live_session);
			break;	

		default :
			ATM_LOG_ERROR_1("context_type:[%d] is NOT supported", obj->context_type);
			status = DPG_STATUS_INVALID_PARAMS;
			break;
	}

	ATM_LOG_LOW_REPORT_2("campaign_id: %u, limitation_check: %d", campaign_id, *limitation_check);

	ATM_EXIT_POINT
	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CONTEXT_AddLimitations(ATM_COMMON_HANDLE				context_handle,
										   uint32_t						campaign_id,
										   const CAMPMAN_CAMPAIGN_LIMITATIONS *limitations)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CONTEXT_AddLimitations)
	SYSTEM_STATUS				status = DPG_STATUS_OK;
	DPG_CONTEXT_CONTEXT_CLASS	*obj;
	uint8_t						camp_index;
	bool						if_found;
    SYSTEMTIME_TIMEDATE         system_time = SYSTEMTIME_TIMEDATE_INVALID;

	obj = FindContextObject(context_handle);
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_INVALID_PARAMS);
	ATM_XJMP_GO_S(obj->context_type == E_ATM_COMMON_CONTEXT_TYPE_LOCAL);
	
	ATM_LOG_LOW_REPORT_7("campaign_id[%d], limitations[%d, %d, %d, %d, %d, %d]", campaign_id,
							limitations->used_impressions, limitations->max_impressions, limitations->used_daily_impressions,
							limitations->max_impressions_in_time_period, limitations->last_impression_date, limitations->min_spacing);
	
	/* Check if the campaign is the same as the last selected campaign */
	if (campaign_id == obj->test_list->last_selected_campaign_id)
	{
		camp_index = obj->test_list->last_selected_index;
	}
	else
	{
		if_found = FindCampaign(obj->test_list, campaign_id, &camp_index);
		camp_index = (if_found == true) ? camp_index : obj->test_list->num_campaigns;
	}

	status = SYSTEMTIME_GetTime(&system_time);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, DPG_STATUS_ERROR);
	status = DPG_STATUS_OK;
	/* Add the campaign */
	if (camp_index == obj->test_list->num_campaigns)
	{	/* new campaign*/
		obj->test_list->pCamp_array[camp_index].campaign_id = campaign_id;
		obj->test_list->pCamp_array[camp_index].internal_cap = limitations->used_impressions + 1U;
		obj->test_list->pCamp_array[camp_index].internal_daily_cap = limitations->used_daily_impressions + 1U;
		obj->test_list->pCamp_array[camp_index].internal_last_impression_date=(uint32_t)system_time;
		obj->test_list->num_campaigns  += 1U;
	}
	else
	{	/* update existing campaign */
		obj->test_list->pCamp_array[camp_index].internal_cap += 1U;
		obj->test_list->pCamp_array[camp_index].internal_daily_cap += 1U;
		obj->test_list->pCamp_array[camp_index].internal_last_impression_date=(uint32_t)system_time;
	}

	ATM_EXIT_POINT

	return(status);
}

/*===========================================================================*/
SYSTEM_STATUS DPG_CONTEXT_GetContextType(ATM_COMMON_HANDLE		        context_handle,
										 ATM_COMMON_CONTEXT_TYPE        *context_type)
{
	ATM_DEBUG_DEFINE_FUNC(DPG_CONTEXT_GetContextOject)
	SYSTEM_STATUS				status = DPG_STATUS_OK;
	DPG_CONTEXT_CONTEXT_CLASS	*obj;

	obj = FindContextObject(context_handle);
	ATM_XERR_CHECK_RAISE(obj != NULL, status, DPG_STATUS_INVALID_PARAMS);
    *context_type = obj->context_type;

	ATM_EXIT_POINT

	return(status);
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] context_handle
    @return 
*/
static DPG_CONTEXT_CONTEXT_CLASS* FindContextObject(ATM_COMMON_HANDLE	context_handle)
/*---------------------------------------------------------------------------*/
{
	DPG_CONTEXT_CONTEXT_CLASS	*obj = NULL;
	uint8_t						i=0U;

	while ( (i<MaxContextObjects) && (obj == NULL) )
	{
		obj = (pObjArray[i].context_handle == context_handle) ? &(pObjArray[i]) : NULL;
		i++;
	}

	return(obj);	
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @return 
*/
static DPG_CONTEXT_CONTEXT_CLASS* GetNewContextObject(void)
/*---------------------------------------------------------------------------*/
{
	DPG_CONTEXT_CONTEXT_CLASS	*obj = NULL;
	uint8_t						i=0U;

	while ( (i<MaxContextObjects) && (obj == NULL) )
	{
		obj = (pObjArray[i].context_handle == ATM_COMMON_HANDLE_INVALID) ? &(pObjArray[i]) : NULL;
		i++;
	}

	return(obj);	
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] limitations
    @param[out] limitation_check
    @return 
*/
static SYSTEM_STATUS CheckGlobalLimitations(const CAMPMAN_CAMPAIGN_LIMITATIONS	*limitations, 
											DPG_CONTEXT_CAMPAIGN_LIMITATION_CHECK	*limitation_check)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CheckGlobalLimitations)
	SYSTEM_STATUS		status;
	SYSTEMTIME_TIMEDATE system_time = SYSTEMTIME_TIMEDATE_INVALID;
	uint32_t			time_delta;

	status = SYSTEMTIME_GetTime(&system_time);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, DPG_STATUS_ERROR);
	status = DPG_STATUS_OK;

	time_delta = ((uint32_t)system_time) - limitations->last_impression_date;
	
	ATM_LOG_LOW_REPORT_1("min_spacing=%u",limitations->min_spacing);
	ATM_LOG_LOW_REPORT_3("time_delta=%u system_time=%u internal_last_impression_date=%u",
		time_delta,(uint32_t)system_time,limitations->last_impression_date);
	ATM_LOG_LOW_REPORT_2("used_impressions=%u max_impressions=%u",
		limitations->used_impressions,limitations->max_impressions);
	ATM_LOG_LOW_REPORT_2("used_daily_impressions=%u max_impressions_in_time_period=%u",
		limitations->used_daily_impressions, limitations->max_impressions_in_time_period);

	CheckLimitations(limitations,
					limitations->used_impressions, 
					limitations->used_daily_impressions,
					time_delta,
					limitation_check);

	ATM_LOG_LOW_REPORT_1("limitation_check=%d",*limitation_check);

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] list
    @param[in] campaign_id
    @param[in] limitations
    @param[out] limitation_check
    @return 
*/
static SYSTEM_STATUS CheckLocalLimitations(DPG_CONTEXT_CAMP_LIST		*list,
										   uint32_t						campaign_id,
										   const CAMPMAN_CAMPAIGN_LIMITATIONS	*limitations, 
										   DPG_CONTEXT_CAMPAIGN_LIMITATION_CHECK		*limitation_check)
/*---------------------------------------------------------------------------*/
{
	ATM_DEBUG_DEFINE_FUNC(CheckLocalLimitations)
	SYSTEM_STATUS		status;
	bool				if_found;
	uint8_t				camp_index;
	SYSTEMTIME_TIMEDATE system_time = SYSTEMTIME_TIMEDATE_INVALID;
	uint32_t			time_delta;

	status = SYSTEMTIME_GetTime(&system_time);
	ATM_XERR_CHECK_RAISE(SYSTEM_STATUS_IS_OK(status), status, DPG_STATUS_ERROR);
	status = DPG_STATUS_OK;

	if_found = FindCampaign(list, campaign_id, &camp_index);
	ATM_LOG_LOW_REPORT_1("if_found=%d",if_found);
	if (if_found == true)
	{
		list->last_selected_index = camp_index;
		list->last_selected_campaign_id = campaign_id;
		time_delta = ((uint32_t)system_time) - list->pCamp_array[camp_index].internal_last_impression_date;
		ATM_LOG_LOW_REPORT_3("time_delta=%u system_time=%u internal_last_impression_date=%u",
			time_delta,(uint32_t)system_time,list->pCamp_array[camp_index].internal_last_impression_date);
		ATM_LOG_LOW_REPORT_1("min_spacing=%u",limitations->min_spacing);
		ATM_LOG_LOW_REPORT_2("internal_cap=%u max_impressions=%u",
			list->pCamp_array[camp_index].internal_cap,limitations->max_impressions);
		ATM_LOG_LOW_REPORT_2("internal_daily_cap=%u max_impressions_in_time_period=%u",
			list->pCamp_array[camp_index].internal_daily_cap,limitations->max_impressions_in_time_period);

		CheckLimitations(limitations,
						list->pCamp_array[camp_index].internal_cap, 
						list->pCamp_array[camp_index].internal_daily_cap,
						time_delta,
						limitation_check);
	}
	else
	{
		list->last_selected_index = list->num_campaigns;
		list->last_selected_campaign_id = campaign_id;
		time_delta = ((uint32_t)system_time) - limitations->last_impression_date;
		ATM_LOG_LOW_REPORT_1("min_spacing=%u",limitations->min_spacing);
		ATM_LOG_LOW_REPORT_3("time_delta=%u system_time=%u internal_last_impression_date=%u",
			time_delta,(uint32_t)system_time,limitations->last_impression_date);
		ATM_LOG_LOW_REPORT_2("used_impressions=%u max_impressions=%u",
			limitations->used_impressions,limitations->max_impressions);
		ATM_LOG_LOW_REPORT_2("used_daily_impressions=%u max_impressions_in_time_period=%u",
			limitations->used_daily_impressions, limitations->max_impressions_in_time_period);

		CheckLimitations(limitations,
						limitations->used_impressions, 
						limitations->used_daily_impressions,
						time_delta,
						limitation_check);
	}
	ATM_LOG_LOW_REPORT_1("limitation_check=%d",*limitation_check);

	ATM_EXIT_POINT
	return(status);
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] list
    @param[in] campaign_id
    @param[out] index
    @return true if Campaign found
    @return 
*/
static bool FindCampaign(const DPG_CONTEXT_CAMP_LIST	*list,
						 uint32_t				campaign_id,
						 uint8_t				*camp_index)
/*---------------------------------------------------------------------------*/
{
	bool	if_found = false;
	uint8_t	i = 0U;

	*camp_index = 0U;
	while ( (i<list->num_campaigns) && (if_found == false) )
	{
		if (list->pCamp_array[i].campaign_id == campaign_id)
		{
			*camp_index = i;
			if_found = true;
		}
		i++;
	}

	return(if_found);	
}

/*---------------------------------------------------------------------------*/
/** @brief 
    @param[in] limitations
    @param[in] used_impressions
    @param[in] used_daily_impressions
    @param[in] time_delta
    @param[out] limitation_check
    @return void
    @return 
*/
static void CheckLimitations(const CAMPMAN_CAMPAIGN_LIMITATIONS	 *limitations,
						 uint32_t				used_impressions,
						 uint32_t				used_daily_impressions,
						 uint32_t				time_delta,
						 DPG_CONTEXT_CAMPAIGN_LIMITATION_CHECK			*limitation_check)
/*---------------------------------------------------------------------------*/
{
	if ((limitations->max_impressions!=UNLIMITED_MAX_IMPRESSIONS) && (used_impressions >= limitations->max_impressions))
	{
		*limitation_check = DPG_CAMPAIGN_LIMITATION_MAX_HOUSEHOLD_IMPRESSIONS;
	}
	else if ((limitations->max_impressions_in_time_period!=UNLIMITED_DAILY_IMPRESSIONS) && (used_daily_impressions >= limitations->max_impressions_in_time_period))
	{
		*limitation_check = DPG_CAMPAIGN_LIMITATION_MAX_DAILY_IMPRESSIONS;
	}
	else if ((limitations->min_spacing!=UNLIMITED_MIN_SPACING) && ((time_delta/SECONDS_IN_MINUTE) < limitations->min_spacing))
	{
		*limitation_check = DPG_CAMPAIGN_LIMITATION_SPACING;
	}
	else
	{
		*limitation_check = DPG_CAMPAIGN_LIMITATION_NONE;    
	}
}


/*EOF*/

