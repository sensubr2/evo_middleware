/*****************************************************************************
*  Copyright (c) 1997-99  : NDS - News Digital Systems
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name     : CORE
*  Task/Module Name : CAL
*  File Name        :
*  Author           : Deepika Kini
*  Originated       : 12/10/2012
*
*  Description      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.26  $$Author:     $$Date:     $
*
******************************************************************************/

#include <stdio.h>
#include <string.h>
#include <stdint.h>
/* General includes */
#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"

/*API Includes*/
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"

/*Intermodule Includes*/
#include "coredbg.h"
#include "database.h"
#include "cmdc_api.h"
#include "cmdc_api_pb.h"
#include "rtc.h"
#include "sienq.h"
#include "si_nq.h"
#include "oob.h"
#include "cal_sienq.h"
#include "dp_common.h"

/*Intramodule Includes*/
#include "cal_cmdc_common_pb.h"
#include "cal.h"

/* ULive01475365:[Astro 5C]Series Link and PVOD support for SI from CMDC */
static STATUS CRID_INFO_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS CRID_INFO_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS CRID_INFO_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS CRID_INFO_REQUEST_SetPropertyParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS CRID_INFO_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS CRID_INFO_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS *this_request);

static STATUS Crid_Info_Filter_RegionId(CAL_CMDC_REQUEST_CLASS *this_request);
static STATUS Crid_Info_Filter_DVBUrl(CAL_CMDC_REQUEST_CLASS *this_request);	

typedef STATUS (*CRID_INFO_ReqestorChain)(CAL_CMDC_REQUEST_CLASS *this_request);

static CRID_INFO_ReqestorChain f_cmdc_crid_filter[] =    {Crid_Info_Filter_DVBUrl,
										           Crid_Info_Filter_RegionId,
									                  NULL};	

static CRID_INFO_ReqestorChain f_cmdc_crid_request[]= {CRID_INFO_REQUEST_Constructor,
										           CRID_INFO_REQUEST_Requestor,
										           CRID_INFO_REQUEST_SetFilterParams,
										           CRID_INFO_REQUEST_SetPropertyParams,
										           CRID_INFO_REQUEST_SetConfigParams,
										           CRID_INFO_REQUEST_PerformRequest,
										           NULL};
	
#define CMDC_API_PROPERTY_COLLECTION {CMDC_API_PROPERTY_CONTENT_OBJECT,\
										 CMDC_API_PROPERTY_CONTENT_I_SERIES_ID,\
										 CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME,\
										 CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL,\
										 CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME};


/****************************************************************************
*
*  Function Name    :   CRID_INFO_REQUEST_Constructor   
*  Description      :   Initialse handles
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CRID_INFO_REQUEST_Constructor(CAL_CMDC_REQUEST_CLASS *this_request)
{
	STATUS ret_status = OK;
	
	this_request->prop_coll_req_handle = 0;
	this_request->request_handle = CMDC_API_INVALID_HANDLE;

	return ret_status;
}

/****************************************************************************
*
*  Function Name    :   CRID_INFO_REQUEST_Requestor   
*  Description      :   Get CMDC request handle
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CRID_INFO_REQUEST_Requestor(CAL_CMDC_REQUEST_CLASS * this_request)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
	STATUS ret_status = NOT_OK;
	
	cmdc_api_status = CMDC_API_Create_RequestHandle(this_request->client_handle, 
									&this_request->request_handle);

	GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

	return ret_status;
}

/****************************************************************************
*
*  Function Name    :   CRID_INFO_REQUEST_SetFilterParams   
*  Description      :   Call visitor chain for setting filter params for crid request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CRID_INFO_REQUEST_SetFilterParams(CAL_CMDC_REQUEST_CLASS * this_request)
{
	CRID_INFO_ReqestorChain *crid_filter_chain = f_cmdc_crid_filter;
	STATUS status = NOT_OK;
	
	while (NULL != *crid_filter_chain)
	{
		status = (*crid_filter_chain++)(this_request);
	}	
	return status;
}

/****************************************************************************
*
*  Function Name    :   Crid_Info_Filter_RegionId   
*  Description      :   Set REgion ID
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Crid_Info_Filter_RegionId(CAL_CMDC_REQUEST_CLASS *this_request)
{
	uint32_t num_filters = 1;
    CMDC_API_Filter_Info_t filter_info = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
	STATUS status = NOT_OK;
    SYSTEMSTRING_Handle sys_string_handle = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Sort_Value_t filter_sort_value = {0};
	
	filter_info.filter_param_id = CMDC_API_FILTER_S_REGION_ID;
	filter_info.num_of_values = 1;

	CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Crid_Info_Filter_RegionId", "Setting the region id"));
	
	GetBouquetIDAsSystemStringHandle(&sys_string_handle);	

	filter_sort_value = (CMDC_API_Filter_Sort_Value_t)&sys_string_handle;
	filter_info.value = filter_sort_value;
	
	cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 
									num_filters, 
									&filter_info);
	
	Cal_SystemStringDestroy(sys_string_handle);
	/*ULive01505070*/

	GetStatusFromCMDCStatus(cmdc_api_status, &status, INS_FILE_LINE);

	return status;	
}

/****************************************************************************
*
*  Function Name    :   Crid_Info_Filter_DVBUrl   
*  Description      :   Set DVB URL filter param
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS Crid_Info_Filter_DVBUrl(CAL_CMDC_REQUEST_CLASS *this_request)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
	STATUS ret_status = NOT_OK; 
	uint32_t num_filters = 1;
    CMDC_API_Filter_Info_t filter_info = {CMDC_API_FILTER_LAST, 0, {0}};
    SYSTEMSTRING_Handle sys_handle = SYSTEMSTRING_NULL_HANDLE;
  	UBYTE event_url[DVB_URL_MAX] ;
	ISO639 pref_lang;      
	DVB_EVENT_REF eventref = {0};
	CAL_SESSION *cal_session = NULL;
	
    memset(&pref_lang,0,sizeof(ISO639));
	 (void *)memset(event_url, 0,DVB_URL_MAX);
	 
	GetCalSessionObjByReqId(this_request->user_tag, &cal_session);
	
	eventref = cal_session->cal_info_request.info_req.cmdc_req.get_crid_info_req.event_ref; 
	
	sprintf((char *)event_url,"dvb~dvb://%04X.%04X.%04X.%04X",eventref.original_network_id, eventref.transport_stream_id, eventref.service_id,eventref.event_id);

	CAL_MSG_L2((CORE_SEVERITY_NONE, INS_FILE_LINE, "Crid_Info_Filter_DVBUrl", "Event url is %s ", event_url));
	
	GetPreferredLanguage(&pref_lang);
	
	Cal_CreateSystemString(event_url, DVB_URL_MAX, &pref_lang, &sys_handle);
	 	
       filter_info.filter_param_id = CMDC_API_FILTER_S_OTHER_IDENTIFIER;
	filter_info.num_of_values = 1;
	filter_info.value.str_handle =  &sys_handle;
	
	cmdc_api_status = CMDC_API_Set_FilterParams(this_request->request_handle, 
								num_filters, 
								&filter_info);
	
	Cal_SystemStringDestroy(sys_handle);
	/*ULive01505070*/	

	GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

	return ret_status;
}

/****************************************************************************
*
*  Function Name    :   CRID_INFO_REQUEST_SetPropertyParams   
*  Description      :   Set property collection handle for crid request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CRID_INFO_REQUEST_SetPropertyParams(CAL_CMDC_REQUEST_CLASS * this_request)
{
	uint32_t property_collection[] = CMDC_API_PROPERTY_COLLECTION;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
	STATUS ret_status = NOT_OK;

	cmdc_api_status = CMDC_API_Create_PropertyCollection(this_request->client_handle, 
					  					sizeof(property_collection)/sizeof(uint32_t), 
										property_collection, 
										&this_request->prop_coll_req_handle);
	
	GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

	return ret_status;
}


/****************************************************************************
*
*  Function Name    :   CAL_Inband_REQUEST_SetConfigParams   
*  Description      :   Configure CMDC reuest for crid Request
*  Parameters       :
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CRID_INFO_REQUEST_SetConfigParams(CAL_CMDC_REQUEST_CLASS * this_request)
{
	CMDC_API_Request_Config_Params_t config_values;
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
    STATUS ret_status = NOT_OK;
    uint8_t pset_group[] = CAL_PSET_GROUP_4;
    /*Ulive1745121*/

	config_values.callback = this_request->callback;
	config_values.prop_collection_handle = this_request->prop_coll_req_handle;
	config_values.reqId = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
    config_values.prop_set_id = pset_group;
	config_values.user_tag = this_request->user_tag;
	
	cmdc_api_status = CMDC_API_Configure_Request(this_request->request_handle, 
								  CMDC_API_REQUEST_CONFIG_PARAMS, 
								  (void *)&config_values);

	GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

	return ret_status;
}

/****************************************************************************
*
*  Function Name    :   CRID_INFO_REQUEST_PerformRequest   
*  Description      :   Perform cridschedule request
*  Parameters       :   
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
static STATUS CRID_INFO_REQUEST_PerformRequest(CAL_CMDC_REQUEST_CLASS * this_request)
{
    SYSTEM_STATUS cmdc_api_status = CMDC_API_STATUS_FAILED;
	STATUS ret_status = NOT_OK;

	cmdc_api_status = CMDC_API_Perform_Request(this_request->request_handle);

	GetStatusFromCMDCStatus(cmdc_api_status, &ret_status, INS_FILE_LINE);

	return ret_status;
}

/****************************************************************************
*
*  Function Name    :   PerformCridInfoRequest
*  Description      :  Initiates Crid Info request
*  Parameters       :   
*  Returns          :   OK/NOT_OK
*    
*****************************************************************************/
STATUS PerformCridInfoRequest(CAL_CMDC_REQUEST_CLASS* this_request)
{
	CRID_INFO_ReqestorChain *crid_request_chain = f_cmdc_crid_request;
       STATUS status = OK;
	BYTE indx = -1;
	
	while((NULL != *crid_request_chain) && (OK == status))
	{
		status = (*crid_request_chain++)(this_request);
		indx++;
	}

	if (NOT_OK == status)
	{
		CAL_Release_Individual_Handles(this_request, indx);
	}

	return status;
}
