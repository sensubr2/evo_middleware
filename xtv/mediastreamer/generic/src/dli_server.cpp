/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ============================================================================
  \Implementation details: A thread that accesses the DLI component

  ============================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/

/* system include files */
#if !defined(EXCLUDE_WELL_KNOWN_LINT)
#include <stdio.h>          /* for 'sprintf' function use */
#endif
#include <string.h>	  	/*!< @brief for memset */

#ifdef __cplusplus
extern "C"
{
#endif
/* project include files */
#include "ms_xdebug.h"         /* for debug messages */
#include "msm_dli.h"
#ifdef __cplusplus
}
#endif

#include "event_mgr.hpp"      /* calls the notify function from its context */
#include "dli_server.hpp"
#include "watchdog.hpp"       /* for watchdog */
#include "initerm.hpp"
#include "memory_mgr.hpp"

using namespace MSCPP;

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_DLI_SERVER_FILE_ID, "DLI_SERVER");

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/***************************************************
  Public Functions 
 ***************************************************/

MS_STATUS DLI_SERVER::Init()
{
    /*
      declare memory for urls, for the request to store fragment
     */
    return MSCPP::MEMORY_MGR::DeclareNeededMemory(MS_MAX_HTTP_URL_LEN, 10);     
}

void DLI_SERVER::SetFileSize(XCONNECTION xcon, XI64 file_size_on_disk, SET_DLI_FILE_SIZE_CALLBACK set_dli_file_size_callback, void* user_data)
{
    DLI_REQUEST  req; 
    
    req.type                   = DLI_REQUEST_TYPE_SET_SIZE; 
    req.is_notification_needed = XTRUE ; 

    req.xcon                         = xcon ; 
    req.u.set_size_request.cb        = set_dli_file_size_callback ;
    req.u.set_size_request.user_data = user_data ; 
    XI64Set(&req.u.set_size_request.file_size_on_disk,&file_size_on_disk); 
    
    SendCommandToDliThread(&req); 
}

void DLI_SERVER::StoreFragmentPart(XCONNECTION xcon, const char* url, XI64 offset, uint32_t length, XBOOL last_fragment)
{
    DLI_REQUEST  req; 

    req.type                   = DLI_REQUEST_TYPE_STORE_FRAGMENT_PART; 
    req.is_notification_needed = XTRUE ; 

    req.xcon                                    = xcon ; 
    req.u.store_fragment_request.url = (char*) MSCPP::MEMORY_MGR::malloc(MS_MAX_HTTP_URL_LEN); 
    strcpy(req.u.store_fragment_request.url,url); 
    req.u.store_fragment_request.length         = length ; 
    req.u.store_fragment_request.last_fragment  = last_fragment ; 
    XI64Set(&req.u.store_fragment_request.offset,&offset); 

    SendCommandToDliThread(&req); 
}

void DLI_SERVER::DownloadDone(XCONNECTION xcon, DOWNLOAD_DONE_CALLBACK download_done_callback, void* user_data)
{
    DLI_REQUEST  req; 
    
    req.type                   = DLI_REQUEST_TYPE_DOWNLOAD_DONE; 
    req.is_notification_needed = XTRUE ; 

    req.xcon                              = xcon ; 
    req.u.download_done_request.cb        = download_done_callback ;
    req.u.download_done_request.user_data = user_data ; 
    
    SendCommandToDliThread(&req); 
}

void DLI_SERVER::UpdateDurationAndSelectedBitrate(XCONNECTION xcon, uint32_t bitrate, XLONG asset_duration)
{
    DLI_REQUEST  req; 
    
    req.type                   = DLI_REQUEST_TYPE_UPDATE_DURATION_AND_SELECTED_BITRATE; 
    req.is_notification_needed = XFALSE ; 

    req.xcon                                                  = xcon ; 
    req.u.update_duration_and_selected_bitrate.bitrate        = bitrate ;
    req.u.update_duration_and_selected_bitrate.asset_duration = asset_duration ; 
    
    SendCommandToDliThread(&req); 
}


/***************************************************
  Private Functions 
 ***************************************************/

void DLI_SERVER::SendCommandToDliThread(DLI_REQUEST *p_dli_command)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("SendCommandToDliThread");    

    XDEBUG_TRACE1_1("-DLI_API- sending %s request to DLI", DliRequestToString(p_dli_command->type));    
    
    THREAD_POOL_SwitchToThread(DLIHandler,
			       E_THREAD_POOL_TYPE_DLI_WT,
			       NULL, 
			       p_dli_command,
			       sizeof(DLI_REQUEST),
			       DliRequestToString(p_dli_command->type));    

}

void DLI_SERVER::EventManagerCallbackDispatcher(EVENTMGR_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("EventManagerCallbackDispatcher");
    DLI_RESPONSE  	*p_response 	= NULL;


    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_EVENTMGR_NFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.data.nfy_requested_data.arg_size == sizeof(DLI_RESPONSE));
    
    p_response = (DLI_RESPONSE*)nfy_data.data.nfy_requested_data.p_arg;

    XDEBUG_TRACE1_1("-DLI_API- processing %s response from DLI", DliResponseToString(p_response->type));    
    
    switch (p_response->type)
    {
	case DLI_RESPONSE_TYPE_SET_SIZE:
	    p_response->u.set_size_respone.cb(p_response->u.set_size_respone.size_from_dli,
					      p_response->ms_status,
					      p_response->user_data); 
	    break ; 
	case DLI_RESPONSE_TYPE_STORE_FRAGMENT_DONE:
	    MSCPP::MEMORY_MGR::free(p_response->u.store_fragment_response.p_url); 
	    break;  
	case DLI_RESPONSE_TYPE_DOWNLOAD_DONE:
	    p_response->u.download_done_response.cb(p_response->ms_status,
						    p_response->user_data); 
	    break ; 
	case DLI_RESPONSE_TYPE_INVALID:
	case DLI_RESPONSE_TYPE_LAST:
	    MS_ASSERT_ZERO("illegal response type"); 
	    break ; 
    }
}
/**
   @brief this function is called in the context of the DLI Server, makes actual calls to DLI and 
   returns response the event manager thread

   @param[in] nfy_data the information of the request 
 */

void DLI_SERVER::DLIHandler(THREAD_POOL_NFY_DATA nfy_data)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("DLIHandler");

    DLI_REQUEST 	*p_req;    
    DLI_RESPONSE         switch_to_event_mgr_response;    

    p_req    = (DLI_REQUEST*)nfy_data.nfy_requested_data.p_arg;
	
    /* sanity checks */
    MS_ASSERT(nfy_data.type == E_THREAD_POOL_NOTIFY_TYPE_NFY_REQUESTED);
    MS_ASSERT(nfy_data.nfy_requested_data.arg_size ==
	      sizeof(DLI_REQUEST));

    MS_ASSERT((p_req->type >= DLI_REQUEST_TYPE_INVALID) &&
	      (p_req->type <= DLI_REQUEST_TYPE_LAST));      

    switch(p_req->type)
    {
	case DLI_REQUEST_TYPE_SET_SIZE:
	    HandleSetSizeRequest(p_req, &switch_to_event_mgr_response); 
	    break ; 
	case DLI_REQUEST_TYPE_STORE_FRAGMENT_PART:
	    HandleStoreFragmentPartRequest(p_req, &switch_to_event_mgr_response); 
	    break; 
	case DLI_REQUEST_TYPE_DOWNLOAD_DONE:
	    HandleDownloadDoneRequest(p_req, &switch_to_event_mgr_response); 
	    break ; 
	case DLI_REQUEST_TYPE_UPDATE_DURATION_AND_SELECTED_BITRATE:
	    HandleUpdateDurationAndSelectedBitrate(p_req, &switch_to_event_mgr_response); 
	    break ; 
	case DLI_REQUEST_TYPE_INVALID:
	case DLI_REQUEST_TYPE_LAST:
	    XDEBUG_ASSERT_ZERO("unknown request"); 
	    break ; 

    }   
    
    if(p_req->is_notification_needed == XTRUE)
    {	
	EVENTMGR::CallNfyFunc(EventManagerCallbackDispatcher,
			      NULL,
			      &switch_to_event_mgr_response,
			      sizeof(DLI_RESPONSE));    
    }
}

void DLI_SERVER::HandleUpdateDurationAndSelectedBitrate(DLI_REQUEST  *p_req, 
							DLI_RESPONSE *p_switch_to_event_mgr_response)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleUpdateDurationAndSelectedBitrate");

    MS_STATUS            ms_status ; 
    SYSTEM_STATUS        msm_status ;
    XI64                 expected_duration; 

    XI64SetLong(&expected_duration, 0, p_req->u.update_duration_and_selected_bitrate.asset_duration) ;

    msm_status = MSM_DLI_SetExpectedDurationAndBitrate(p_req->xcon,
						       expected_duration,
						       p_req->u.update_duration_and_selected_bitrate.bitrate);  

    ms_status = ConvertMSMDliStatusToMSStatus(msm_status); 
    XDEBUG_ASSERT( MS_STATUS_OK == ms_status ); 
}


void DLI_SERVER::HandleDownloadDoneRequest(DLI_REQUEST  *p_req, 
					   DLI_RESPONSE *p_switch_to_event_mgr_response)
{
    SYSTEM_STATUS        msm_status ;

    msm_status = MSM_DLI_DownloadDone(p_req->xcon); 

    p_switch_to_event_mgr_response->type = DLI_RESPONSE_TYPE_DOWNLOAD_DONE ; 
    
    p_switch_to_event_mgr_response->user_data                         = p_req->u.download_done_request.user_data; 
    p_switch_to_event_mgr_response->u.download_done_response.cb       = p_req->u.download_done_request.cb ; 
    p_switch_to_event_mgr_response->ms_status                         = ConvertMSMDliStatusToMSStatus(msm_status); 
}

void DLI_SERVER::HandleStoreFragmentPartRequest(DLI_REQUEST  *p_req,
						DLI_RESPONSE *p_switch_to_event_mgr_response)
{
    SYSTEM_STATUS        msm_status ;

    msm_status = MSM_DLI_StoreFragmentPart(p_req->xcon,
					   p_req->u.store_fragment_request.url,
					   p_req->u.store_fragment_request.offset,
					   p_req->u.store_fragment_request.length,
					   p_req->u.store_fragment_request.last_fragment); 

    
    p_switch_to_event_mgr_response->u.store_fragment_response.p_url = p_req->u.store_fragment_request.url; 
    p_switch_to_event_mgr_response->type = DLI_RESPONSE_TYPE_STORE_FRAGMENT_DONE ; 
}

void DLI_SERVER::HandleSetSizeRequest(DLI_REQUEST  *p_req, 
				      DLI_RESPONSE *p_switch_to_event_mgr_response)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandleSetSizeRequest");
    
    XI64                 size_from_dli;
    SYSTEM_STATUS        msm_status ;

    msm_status = MSM_DLI_SetFileSize(p_req->xcon, 
				     p_req->u.set_size_request.file_size_on_disk,
				     &size_from_dli);

    XDEBUG_WARN1_5("size from disk =(%ld,%lu), size from dli is=(%ld,%lu) status is 0x%x",
		   MSUTILS::XI64Hi(&p_req->u.set_size_request.file_size_on_disk),
		   MSUTILS::XI64Low(&p_req->u.set_size_request.file_size_on_disk),
		   MSUTILS::XI64Hi(&size_from_dli),
		   MSUTILS::XI64Low(&size_from_dli),
		   msm_status); 
    
    p_switch_to_event_mgr_response->type                   = DLI_RESPONSE_TYPE_SET_SIZE ; 
    p_switch_to_event_mgr_response->user_data              = p_req->u.set_size_request.user_data; 
    p_switch_to_event_mgr_response->u.set_size_respone.cb  = p_req->u.set_size_request.cb ; 
    p_switch_to_event_mgr_response->ms_status              = ConvertMSMDliStatusToMSStatus(msm_status); 
    
    XI64Set(&p_switch_to_event_mgr_response->u.set_size_respone.size_from_dli, &size_from_dli); 
}

MS_STATUS DLI_SERVER::ConvertMSMDliStatusToMSStatus(SYSTEM_STATUS dli_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("ConvertMSMDliStatusToMSStatus");

    MS_STATUS ms_status = MS_STATUS_ERROR; 
    if (MSM_DLI_STATUS_OK == dli_status)
    {
	ms_status = MS_STATUS_OK ; 
    }
    else if (MSM_DLI_STATUS_ERROR == dli_status)
    {
	ms_status = MS_STATUS_ERROR ; 
    }
    else
    {
	/* comment to suppress MISRA.IF.NO_ELSE */
	MS_ASSERT_ZERO("unknown dli error status"); 
    }
    return ms_status ; 
}

/*---------------------------------------------------------------------------*/
const char *DLI_SERVER::DliRequestToString(_in_ DLI_REQUEST_TYPE  dli_requset_type)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("DliRequestToString");
    
    switch (dli_requset_type)
    {
	case DLI_REQUEST_TYPE_INVALID:
	    return "DLI_REQUEST_TYPE_INVALID";
	case DLI_REQUEST_TYPE_SET_SIZE:
	    return "DLI_REQUEST_TYPE_SET_SIZE"; 
	case DLI_REQUEST_TYPE_STORE_FRAGMENT_PART:
	    return "DLI_REQUEST_TYPE_STORE_FRAGMENT_PART"; 
	case DLI_REQUEST_TYPE_DOWNLOAD_DONE:
	    return "DLI_REQUEST_TYPE_DOWNLOAD_DONE" ; 
	case DLI_REQUEST_TYPE_UPDATE_DURATION_AND_SELECTED_BITRATE:
	    return "DLI_REQUEST_TYPE_UPDATE_DURATION_AND_SELECTED_BITRATE" ; 
	case DLI_REQUEST_TYPE_LAST:
	    return "DLI_REQUEST_TYPE_LAST";	       
    }	
    MS_ASSERT_ZERO("Invalid dli request ");
    return "Illegal DLI request!!";
}

/*---------------------------------------------------------------------------*/
const char *DLI_SERVER::DliResponseToString(_in_ DLI_RESPONSE_TYPE  dli_response_type)
{

    XDEBUG_DEFINE_FUNC_INFO_STATIC("DliResponseToString");
    
    switch (dli_response_type)
    {
	case DLI_RESPONSE_TYPE_INVALID:
	    return "DLI_RESPONSE_TYPE_INVALID";
	case DLI_RESPONSE_TYPE_SET_SIZE:
	    return "DLI_RESPONSE_TYPE_SET_SIZE"; 
	case DLI_RESPONSE_TYPE_STORE_FRAGMENT_DONE:
	    return "DLI_RESPONSE_TYPE_STORE_FRAGMENT_DONE"; 
	case DLI_RESPONSE_TYPE_DOWNLOAD_DONE:
	    return "DLI_RESPONSE_TYPE_DOWNLOAD_DONE"; 
	case DLI_RESPONSE_TYPE_LAST:
	    return "DLI_RESPONSE_TYPE_LAST";	       
    }	
    MS_ASSERT_ZERO("Invalid dli response");
    return "Illegal DLI response!!";
}

