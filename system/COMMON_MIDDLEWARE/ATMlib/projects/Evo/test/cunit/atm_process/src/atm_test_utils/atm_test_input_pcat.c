/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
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
#include <stdio.h>
#include <string.h>

/* project include files */
#include "atm_test_debug.h"
#include "atm_test_input_pcat.h"
#include "atm_test_common.h"
#include "pcat_view.h"
#include "pcat_cat_ext.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/


/*****************************************************************************\
  \Constants
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define PCAT_CLIENT_NAME	"atm_pcat_test"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static PCAT_VIEW_CLIENT_ID ClientIDTest 	  = PCAT_VIEW_CLIENT_ID_UNDEF;

static PCAT_VIEW_HANDLE    PcatViewHandleTest = PCAT_VIEW_ILLEGAL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static void SetPropsInBooking(PCAT_VIEW_VALUE_LIST booking_vl, PCAT_ENTRY * pcat_entry, PCAT_VIEW_OBJECT_ID	av_content_id);
static void SetPropsInBookingJob(PCAT_VIEW_VALUE_LIST booking_job_vl, PCAT_ENTRY * pcat_entry);
static void SetPropsInBDLItem(PCAT_VIEW_VALUE_LIST bdl_item_vl, PCAT_ENTRY *pcat_entry);
static void SetPropsInAVContent(PCAT_VIEW_VALUE_LIST av_vl, PCAT_ENTRY *pcat_entry);

static void CreateCridLocator(uint32_t instance_id, SYSTEMLOCATOR_Handle *crid_locator);/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		Public functions 	   ***********************/
/*****************************************************************************/
void ATM_TEST_INPUT_PCAT_Init(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_PCAT_Init)
		
	SYSTEM_STATUS status;

	if (ClientIDTest == PCAT_VIEW_CLIENT_ID_UNDEF)
	{
		status = PCAT_VIEW_RegisterClient(PCAT_CLIENT_NAME, &ClientIDTest);
		CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	}	
	else
	{
		ATM_TEST_LOG_WARNING_0("ClientIDTest already initialized. Check if ATM_TEST_INPUT_PCAT_Term was called where it should be called.");
	}
}
  
/*---------------------------------------------------------------------------*/	
void ATM_TEST_INPUT_PCAT_Term(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_PCAT_Term)
		
	SYSTEM_STATUS status;
	
	if (ClientIDTest != PCAT_VIEW_CLIENT_ID_UNDEF)
	{
		status = PCAT_VIEW_UnRegisterClient(ClientIDTest);
		CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
		ClientIDTest = PCAT_VIEW_CLIENT_ID_UNDEF;
	}   
	else
	{
		ATM_TEST_LOG_WARNING_0("ClientIDTest is not initialized. Check if ATM_TEST_INPUT_PCAT_Init was called where it should be called.  ");
	}	
}
/*---------------------------------------------------------------------------*/   
void ATM_TEST_INPUT_PCAT_InsertEntryIfNotInPCAT(PCAT_ENTRY *pcat_entry)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_PCAT_InsertEntryIfNotInPCAT)
		
	SYSTEM_STATUS status;
	PCAT_VIEW_SPEC_HANDLE view_spec = PCAT_VIEW_SPEC_ILLEGAL;
    PCAT_VIEW_HANDLE        InstancePcatViewHandle = PCAT_VIEW_ILLEGAL;    
	PCAT_VIEW_FILTERSPEC_HANDLE filter_spec_handle = PCAT_VIEW_FILTERSPEC_HANDLE_ILLEGAL;
	SYSTEMLOCATOR_Handle crid_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	PCAT_VIEW_VALUE_LIST value_list = PCAT_VIEW_VALUE_LIST_ILLEGAL;
	uint32_t num_items_get = 1U;
	uint32_t actual_num_items = 0U;
	bool is_end_of_view = false;
   
   PCAT_VIEW_PROP prop_list[] = {PCAT_CAT_PROP_PUSH_LOCATOR,};
    
    ATM_TEST_LOG_REPORT_1("Insert instance_id:%u",pcat_entry->ad_instance_id);

    /* First check whether the entry is present in PCAT  */
    /* View on DYNAMIC ADS */
	status = PCAT_VIEW_VIEWSPEC_CreateEmpty(&view_spec);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	status = PCAT_VIEW_VIEWSPEC_SetFilterType(view_spec, PCAT_CAT_FILTER_TYPE_ALL_KEEP_DYNAMIC_ADS);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	status = PCAT_VIEW_VIEWSPEC_SetSortType(view_spec, PCAT_CAT_SORT_TYPE_NONE);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	status = PCAT_VIEW_VIEWSPEC_SetPropertyList(view_spec, prop_list, sizeof(prop_list)/sizeof(PCAT_VIEW_PROP));
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	status = PCAT_VIEW_New(ClientIDTest, "pcat_instance_view_test", view_spec, &InstancePcatViewHandle);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

    /* Filter */
	status = PCAT_VIEW_FILTERSPEC_New(&filter_spec_handle);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
    CreateCridLocator(pcat_entry->ad_instance_id, &crid_locator);
	
	status = PCAT_VIEW_FILTERSPEC_SetFilterParameterTypeSystemLocator(filter_spec_handle,
																	  PCAT_CAT_FILTER_PARAM_TYPE_SYSTEMLOCATOR,
																	  crid_locator);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	status = PCAT_VIEW_SetFilterSpecification(InstancePcatViewHandle, filter_spec_handle);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	status = PCAT_VIEW_MoveByIndex (InstancePcatViewHandle, PCAT_VIEW_START);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = PCAT_VIEW_Select(InstancePcatViewHandle, num_items_get ,&actual_num_items, &is_end_of_view, &value_list);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	if (actual_num_items > 0U)
	{        
        ATM_TEST_LOG_REPORT_1("Instance_id:%u, already in PCAT",pcat_entry->ad_instance_id);
	}
    else
    {
        ATM_TEST_LOG_REPORT_1("Instance_id:%u, not in PCAT, let's insert it",pcat_entry->ad_instance_id);
        ATM_TEST_INPUT_PCAT_InsertEntry(pcat_entry);
    }
    status = PCAT_VIEW_VIEWSPEC_Free(view_spec);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

    status = PCAT_VIEW_FILTERSPEC_Free(filter_spec_handle);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

    status = PCAT_VIEW_VLIST_Free(value_list);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

    status = SYSTEMLOCATOR_Delete(crid_locator);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);

    status = PCAT_VIEW_Free(InstancePcatViewHandle);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
    InstancePcatViewHandle = PCAT_VIEW_ILLEGAL;
    
			
}

/*---------------------------------------------------------------------------*/   
void ATM_TEST_INPUT_PCAT_InsertEntry(PCAT_ENTRY *pcat_entry)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_PCAT_InsertEntry)
		
	SYSTEM_STATUS status;
	
	PCAT_VIEW_OBJECT_ID	booking_job_id;//, booking_id, event_id;
	PCAT_VIEW_OBJECT_ID	av_content_id;
	
	/*PCAT_CAT_OBJECT_TYPE_BOOKING*/
	PCAT_VIEW_PROP prop_list_booking[] = {PCAT_CAT_PROP_BOOKING_TYPE, 			/*mandatory*/
										  PCAT_CAT_PROP_ITEM_OBJECT_ID, 		/*mandatory*/
										  PCAT_CAT_PROP_BASE_TYPE,				/*mandatory*/
										  PCAT_CAT_PROP_CONTENT_STATUS, 	
										  PCAT_CAT_PROP_KEEP_STATUS,
										  PCAT_CAT_PROP_AVCONTENT_OBJECT_ID};
	/*PCAT_CAT_OBJECT_TYPE_BOOKING_JOB*/
	PCAT_VIEW_PROP prop_list_booking_job[] = {PCAT_CAT_PROP_BOOKING_OBJECT_ID,	/*mandatory*/
											  PCAT_CAT_PROP_RECORD_STATUS,
											  PCAT_CAT_PROP_BOOKING_SOURCE};
	/*PCAT_CAT_OBJECT_TYPE_BDL_ITEM*/
	PCAT_VIEW_PROP prop_list_bdl_item[] = {PCAT_CAT_PROP_EVENT_LOCATOR,			 /*mandatory*/
										   PCAT_CAT_PROP_START_TIME, 			 /*mandatory*/					     
									       PCAT_CAT_PROP_IN_PTS,
									       PCAT_CAT_PROP_OUT_PTS,
										   PCAT_CAT_PROP_PUSH_LOCATOR};	

	/*PCAT_CAT_OBJECT_TYPE_BDL_ITEM*/
	PCAT_VIEW_PROP prop_list_av_content[] = {PCAT_CAT_PROP_VFILE_LOCATOR,	/*mandatory*/
											 PCAT_CAT_PROP_ACTUAL_DURATION};	
										   
	PCAT_VIEW_VALUE_LIST booking_vl;
	PCAT_VIEW_VALUE_LIST booking_job_vl;
	PCAT_VIEW_VALUE_LIST bdl_item_vl;
	PCAT_VIEW_VALUE_LIST av_vl;
	
	if (ClientIDTest == PCAT_VIEW_CLIENT_ID_UNDEF)
	{
		CU_ASSERT_FATAL(ClientIDTest != PCAT_VIEW_CLIENT_ID_UNDEF);
		ATM_TEST_LOG_ERROR_0("ATM_TEST_INPUT_PCAT_Init must be called before using ATM_TEST_INPUT_PCAT_InsertEntry");
		return;
	}
	
	status = PCAT_VIEW_VLIST_New(PCAT_CAT_OBJECT_TYPE_BOOKING,1U,
								 prop_list_booking,sizeof(prop_list_booking)/sizeof(PCAT_VIEW_PROP),
								 &booking_vl);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = PCAT_VIEW_VLIST_New(PCAT_CAT_OBJECT_TYPE_BOOKING_JOB,1U,
								 prop_list_booking_job,sizeof(prop_list_booking_job)/sizeof(PCAT_VIEW_PROP),
								 &booking_job_vl);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = PCAT_VIEW_VLIST_New(PCAT_CAT_OBJECT_TYPE_BDL_ITEM,1U,
								 prop_list_bdl_item,sizeof(prop_list_bdl_item)/sizeof(PCAT_VIEW_PROP),
								 &bdl_item_vl);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = PCAT_VIEW_VLIST_New(PCAT_CAT_OBJECT_TYPE_AV_CONTENT,1U,
								 prop_list_av_content,sizeof(prop_list_av_content)/sizeof(PCAT_VIEW_PROP),
								 &av_vl);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	SetPropsInAVContent(av_vl, pcat_entry);
	
	status  = PCAT_VIEW_Insert (ClientIDTest ,
                                PCAT_CAT_OBJECT_TYPE_AV_CONTENT ,
                                av_vl );
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	status = PCAT_VIEW_VLIST_GetID(av_vl, 1U, &av_content_id);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	SetPropsInBooking(booking_vl, pcat_entry, av_content_id);
	
	SetPropsInBookingJob(booking_job_vl, pcat_entry);
	
	SetPropsInBDLItem(bdl_item_vl, pcat_entry);
	
	status  = PCAT_VIEW_InsertBookingJob(ClientIDTest, bdl_item_vl, booking_vl, booking_job_vl);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	status = PCAT_VIEW_VLIST_GetID(booking_job_vl, 1U, &booking_job_id);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	status = PCAT_VIEW_CommitJob(ClientIDTest, booking_job_id);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = PCAT_VIEW_VLIST_Free(av_vl);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = PCAT_VIEW_VLIST_Free(booking_vl);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = PCAT_VIEW_VLIST_Free(booking_job_vl);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = PCAT_VIEW_VLIST_Free(bdl_item_vl);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
			
}

/*---------------------------------------------------------------------------*/	
void ATM_TEST_INPUT_PCAT_DeleteAllEntries(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(ATM_TEST_INPUT_PCAT_DeleteAllEntries)
	SYSTEM_STATUS status;
	PCAT_VIEW_SPEC_HANDLE view_spec = PCAT_VIEW_SPEC_ILLEGAL;

	/*create once only*/
	if (ClientIDTest == PCAT_VIEW_CLIENT_ID_UNDEF)
	{
		CU_ASSERT_FATAL(ClientIDTest != PCAT_VIEW_CLIENT_ID_UNDEF);
		ATM_TEST_LOG_ERROR_0("ATM_TEST_INPUT_PCAT_Init must be called before using ATM_TEST_INPUT_PCAT_DeleteAllEntries");
		return;
	}

	
	if (PcatViewHandleTest == PCAT_VIEW_ILLEGAL)
	{
		status = PCAT_VIEW_VIEWSPEC_CreateEmpty(&view_spec);
		CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

		status = PCAT_VIEW_VIEWSPEC_SetFilterType(view_spec, PCAT_CAT_FILTER_TYPE_ALL_BOOKING_JOBS);
		CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

		status = PCAT_VIEW_New(ClientIDTest, "pcat_view_test", view_spec, &PcatViewHandleTest);
		CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
		
		if (view_spec != PCAT_VIEW_SPEC_ILLEGAL)
		{
			status = PCAT_VIEW_VIEWSPEC_Free(view_spec);
			CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
		}		
	}
	
	if (PcatViewHandleTest != PCAT_VIEW_ILLEGAL)
	{
		status = PCAT_VIEW_RemoveAll (PcatViewHandleTest);
		CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
		
		ATM_TEST_LOG_REPORT_0("All entries removed from PCAT");
		
		/*remove view, will be created next time we call this function*/
		
		status = PCAT_VIEW_Free(PcatViewHandleTest);
		CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
		PcatViewHandleTest = PCAT_VIEW_ILLEGAL;
	}
}
/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
static void SetPropsInBooking(PCAT_VIEW_VALUE_LIST booking_vl, PCAT_ENTRY * pcat_entry, PCAT_VIEW_OBJECT_ID	av_content_id)
{
	SYSTEM_STATUS status;
	static uint32_t object_id = 1U;

	/*Set props in PCAT_CAT_OBJECT_TYPE_BOOKING*/
	status = PCAT_VIEW_VLIST_SetInt(booking_vl,1U,PCAT_CAT_PROP_BOOKING_TYPE,(uint32_t)PCAT_CAT_BOOKING_TYPE_BDL);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = PCAT_VIEW_VLIST_SetPropID(booking_vl,1U,PCAT_CAT_PROP_ITEM_OBJECT_ID, object_id);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = PCAT_VIEW_VLIST_SetInt(booking_vl,1U,PCAT_CAT_PROP_BASE_TYPE,(uint32_t)PCAT_CAT_BASE_TYPE_DOWNLOAD_ITEM);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);	
	
	status = PCAT_VIEW_VLIST_SetInt(booking_vl,1U,PCAT_CAT_PROP_CONTENT_STATUS,pcat_entry->content_status);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	status = PCAT_VIEW_VLIST_SetBoolean(booking_vl, 1U, PCAT_CAT_PROP_KEEP_STATUS, pcat_entry->keep_status);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
    status = PCAT_VIEW_VLIST_SetPropID(booking_vl, 1U, PCAT_CAT_PROP_AVCONTENT_OBJECT_ID, av_content_id);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	object_id++;
}

/*---------------------------------------------------------------------------*/
static void SetPropsInBookingJob(PCAT_VIEW_VALUE_LIST booking_job_vl, PCAT_ENTRY * pcat_entry)
{
	SYSTEM_STATUS status;
	static uint32_t booking_object_id = 1U;
	
	status = PCAT_VIEW_VLIST_SetPropID(booking_job_vl,1U,PCAT_CAT_PROP_BOOKING_OBJECT_ID,booking_object_id);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = PCAT_VIEW_VLIST_SetInt(booking_job_vl,1U,PCAT_CAT_PROP_RECORD_STATUS,pcat_entry->record_status);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
												  
	status = PCAT_VIEW_VLIST_SetInt(booking_job_vl,1U,PCAT_CAT_PROP_BOOKING_SOURCE, (uint32_t)PCAT_CAT_BOOKING_SOURCE_DYNAMIC);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	booking_object_id++;
}
/*---------------------------------------------------------------------------*/
static void SetPropsInAVContent(PCAT_VIEW_VALUE_LIST av_vl, PCAT_ENTRY *pcat_entry)
{
	SYSTEM_STATUS status;
	static uint32_t locator_key = 1U;
	SYSTEMLOCATOR_Handle sl_hdl = SYSTEMLOCATOR_ILLEGAL_HANDLE;
    
#if defined(METADATA_SI_DVB_MH_UPDATE_CAROUSEL)
    SYSTEMLOCATOR_Protocol protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
#else
    SYSTEMLOCATOR_Protocol protocol = SYSTEMLOCATOR_PROTOCOL_XSI;
#endif	
	
    status = SYSTEMLOCATOR_CreateEmpty(protocol,SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,&sl_hdl);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
#if defined(METADATA_SI_DVB_MH_UPDATE_CAROUSEL)
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_hdl,SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,1U);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);

	status = SYSTEMLOCATOR_SetIntegerProperty(sl_hdl,SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,6U);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_hdl,SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,4U);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);	
	
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_hdl,SYSTEMLOCATOR_PROPID_I_SERVICE_ID,locator_key);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_hdl,SYSTEMLOCATOR_PROPID_I_EVENT_ID,7U);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);

#else
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_hdl,SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,locator_key);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
	//status = SYSTEMLOCATOR_SetIntegerProperty(sl_hdl,SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,6U);
	//CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_hdl,SYSTEMLOCATOR_PROPID_I_EVENT_ID,7U);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
#endif

    /* Set value to mandatory properties */
    status = PCAT_VIEW_VLIST_SetSystemLocator(av_vl, 1U, PCAT_CAT_PROP_VFILE_LOCATOR, sl_hdl);
    CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
    /*status = PCAT_VIEW_VLIST_SetSystemLocator(valueList,1U,PCAT_CAT_PROP_SHREC_LOCATOR,sl_hdl);
         CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);*/
    SYSTEMLOCATOR_Delete(sl_hdl);

	/*duration*/
	status = PCAT_VIEW_VLIST_SetInt(av_vl,1U,PCAT_CAT_PROP_ACTUAL_DURATION,pcat_entry->duration);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	locator_key++;
}

/*---------------------------------------------------------------------------*/	
static void SetPropsInBDLItem(PCAT_VIEW_VALUE_LIST bdl_item_vl, PCAT_ENTRY *pcat_entry)
{
	SYSTEM_STATUS status;
	SYSTEMTIME_TIMEDATE start_time = 0U;
	SYSTEMLOCATOR_Handle sl_handle = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	SYSTEMLOCATOR_Handle crid_locator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	static uint32_t event_id = 1U;
	
#if defined(METADATA_SI_DVB_MH_UPDATE_CAROUSEL)
    SYSTEMLOCATOR_Protocol protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
#else
    SYSTEMLOCATOR_Protocol protocol = SYSTEMLOCATOR_PROTOCOL_XSI;
#endif		


	status = SYSTEMLOCATOR_CreateEmpty(protocol, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE,&sl_handle);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
#if defined(METADATA_SI_DVB_MH_UPDATE_CAROUSEL)
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_handle,SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,1U);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);

	status = SYSTEMLOCATOR_SetIntegerProperty(sl_handle,SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,6U);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_handle,SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,4U);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);	
	
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_handle,SYSTEMLOCATOR_PROPID_I_SERVICE_ID,5U);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_handle,SYSTEMLOCATOR_PROPID_I_EVENT_ID,event_id);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);

#else
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_handle,SYSTEMLOCATOR_PROPID_I_SERVICE_KEY,5U);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
	//status = SYSTEMLOCATOR_SetIntegerProperty(sl_handle,SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID,6U);
	//CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
	status = SYSTEMLOCATOR_SetIntegerProperty(sl_handle,SYSTEMLOCATOR_PROPID_I_EVENT_ID,event_id);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
#endif

	event_id++;

	status = PCAT_VIEW_VLIST_SetSystemLocator(bdl_item_vl,1U,PCAT_CAT_PROP_EVENT_LOCATOR,sl_handle);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	status = SYSTEMLOCATOR_Delete(sl_handle);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
	/*start time*/
	status = SYSTEMTIME_GetTime(&start_time);
	CU_ASSERT_EQUAL(status, SYSTEMTIME_STATUS_OK);

	status = PCAT_VIEW_VLIST_SetSystemTime(bdl_item_vl,1U,PCAT_CAT_PROP_START_TIME,start_time);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	/*crid*/	
	CreateCridLocator(pcat_entry->ad_instance_id, &crid_locator);
		
	status = PCAT_VIEW_VLIST_SetSystemLocator (bdl_item_vl, 1U, PCAT_CAT_PROP_PUSH_LOCATOR, crid_locator);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);

	status = SYSTEMLOCATOR_Delete(crid_locator);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
	
	/*in pts*/
	status = PCAT_VIEW_VLIST_Set64Bit(bdl_item_vl,1U,PCAT_CAT_PROP_IN_PTS,pcat_entry->in_pts);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);
	
	/*out pts*/
	status = PCAT_VIEW_VLIST_Set64Bit(bdl_item_vl,1U,PCAT_CAT_PROP_OUT_PTS,pcat_entry->out_pts);
	CU_ASSERT_EQUAL(status, PCAT_VIEW_STATUS_OK);	
}

/*---------------------------------------------------------------------------*/	
static void CreateCridLocator(uint32_t instance_id, SYSTEMLOCATOR_Handle *crid_locator)
{
	SYSTEM_STATUS status;
	
#if defined(METADATA_SI_DVB_MH_UPDATE_CAROUSEL)
    SYSTEMLOCATOR_Protocol protocol = SYSTEMLOCATOR_PROTOCOL_DVB;
#else
    SYSTEMLOCATOR_Protocol protocol = SYSTEMLOCATOR_PROTOCOL_XSI;
#endif	
	
    status = SYSTEMLOCATOR_CreateEmpty(protocol, SYSTEMLOCATOR_TYPE_PUSH_VOD_ITEM, crid_locator);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);

	status = SYSTEMLOCATOR_SetIntegerProperty(*crid_locator, SYSTEMLOCATOR_PROPID_I_PROGRAMME_ID, instance_id);
	CU_ASSERT_EQUAL(status, SYSTEMLOCATOR_STATUS_OK);
}


/*---------------------------------------------------------------------------*/	

