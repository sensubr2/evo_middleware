/*
  Copyright (c) NDS Limited 2005

  P R O P R I E T A R Y  & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <string.h> /* memset, memcpy, strlen */
#include <stdlib.h>       /* for atoi */
#include "item.hpp"
#ifdef MS_ENABLE_DRM_WITH_GPDMA
#include "drm_gpdma_client.hpp"
#endif /* MS_ENABLE_DRM_WITH_GPDMA */
#if defined(MS_ENABLE_DRM) || defined(DRM_MS_PLAYREADY)
#include "cmd_manager.hpp"
#endif
#include "event_mgr.hpp"
#include "item_mgr.hpp"
#include "ms_common.hpp"
#include "ms_fusion.hpp"
#include "session_mgr.hpp" 
#include "session.hpp" 

#include "net_layer.hpp" /*for network headers*/
#include <stdlib.h>
#include "http_net_layer.hpp" /*for sending immediate http error response */
#include "net_requests_mgr.hpp" /* for caching horizontal http requests before a media-connection is created for them */
#include "systemconfig.h"   /* Fusion system config file. */
#include "msm_network.h" /* Note: ms_export_imp implements the API defined in msm_network.h when MS_STREAM_EXPORT_FUSION is defined. 
			    Otherwise - ms_fusion implements this API for the sake of horizontal clients (transcoding / pure-DLNA / etc.) */
#include "ms_fusion_live_to_net.hpp"

extern "C"
{
#include "xi64_conversion.h"
#include "ms_deviceman.h"
#include "ms_sp.h"
#include "ms_types.h"
#include "ms_system_defs.h"
#include "ms_export_internal.h"

#include "ms_error.h"
#include "ms_xdebug.h"
#include "config_mgr.h"
#include "watchdog.hpp"
#include "frontend_server.h"
#include "device_resolver.h"
#include "systemobject.h"
#include "system_exception.h"  /* playback/record exceptions  */
#include "systemobject_mssi.h" /* object for raising exception */
#include "systemobject_spi.h" /* speed position information object */
#include "systemobject_eoci.h" /* end of content information */
#include "systemobject_nsi.h" /* network status information */
#include "systemobject_esi.h" /* elementary stream information */
#include "systemobject_scsi.h"  
#include "systemobject_msci.h"  
#include "systemobject_drmsi.h"  
#include "systemobject_dti.h"
#include "systemlocator.h"
#include "systemstring.h"
#include "systemlang.h"
#include "fusion_connection_parameters.h"
#include "mcm_common.h"
#include "system_stream_types.h"
#include "systemobject_msti.h"
#include "systemobject_pcmi.h"

}

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
using namespace MSCPP;

/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FUSION_LIVE_TO_HTTP_API_FILE_ID, "MS_FUSION_LIVE_TO_HTTP_API");


/***************************************************************************** \
  \Functions bodies
\*****************************************************************************/

/*##############################################################################

                                    PUBLIC

  ##############################################################################*/

MS_STATUS MS_FUSION_LIVE_TO_NET::Open(MCM_MEDIACONN_HANDLE            h_media_connection,
				      MCM_MEDIACONN_HANDLE            h_replace_mc,
				      MCM_MEDIACONN_TYPE              mc_type,
				      SYSTEMLOCATOR_Handle            source_locator,
				      SYSTEMLOCATOR_Handle            destination_locator,
				      MSM_PARAMS_BAG_CONN_PARAMS_BAG *p_ms_media_connection_pbag,
				      ITEM_PARAMS	             *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::Open");

    MS_STATUS      ms_status = MS_STATUS_ERROR;

    XDEBUG_TRACE1_0("In");

    /* TODO: Decide how we pass packet size in recording in Fusion */
    p_params->packet_size = 188;
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_PACKET_SIZE;
    
    p_params->params_bit_mask |= (uint32_t)E_ITEM_PARAM_TYPE_NET_DESCRIPTORS;
    
    /* parse CM id and cb identifier */
    ms_status = MS_FUSION::ParseCMidAndCBIdentifierFromNetworkLocator(destination_locator,
								      &p_params->net_descriptors.cm_connection,
								      &p_params->net_descriptors.http_callback_identifier);
    XERR_GO(ms_status == MS_STATUS_OK);
    ms_status = MS_FUSION::ParseDestUDNFromNetworkLocator(destination_locator,
							  p_params->net_descriptors.dest_id_info_data.dest_UDN);
    XERR_GO(ms_status == MS_STATUS_OK);
    
    XDEBUG_TRACE1_4("xcon %d, got cmid = %d, identifier = %d, dest_UDN=%s", 
		    h_media_connection,
		    p_params->net_descriptors.cm_connection,
		    p_params->net_descriptors.http_callback_identifier,
		    p_params->net_descriptors.dest_id_info_data.dest_UDN);
	    
    
    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_HTTP_CALLBACK_IDENTIFIER;
    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_CM_CONNECTION;
    p_params->net_descriptors.network_layer_type = E_NETWORK_LAYER_TYPE_HTTP;
    p_params->net_descriptors.net_params_bit_mask |= (uint32_t)E_ITEM_NET_PARAM_TYPE_NETWORK_LAYER_TYPE;

    GetSharingCriteria(mc_type, 
		       h_media_connection, 
		       p_params); 

    ms_status = MS_STATUS_OK;

XDEBUG_EXIT_POINT:

    return ms_status; 
}

MS_STATUS MS_FUSION_LIVE_TO_NET::HandleOpen(MCM_MEDIACONN_HANDLE                    h_media_connection,
					    MCM_MEDIACONN_HANDLE                    h_replace_mcon,
					    MS_XCON_TYPE                            xcon_type,
					    MS_CONNECTION_ENCRYPTION_TYPE           encryption_type,
					    NET_REQUESTS_MGR::CLIENT_REQUEST_ENTRY *p_associated_client_request,
					    ITEM_PARAMS                            *p_params,
					    MSM_PARAMS_BAG_CONN_PARAMS_BAG         *p_ms_media_connection_pbag)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::HandleOpen");

    SESSION           *p_session = NULL;
    SESSION_PROPERTY   session_property;
    MS_STATUS          ms_status = MS_STATUS_ERROR; 
    
    /*look for the session of the given remux [which is found in the source param]  */
    session_property.type = E_SESSION_PROPERTY_TYPE_INPUT_DEVICE_NAME;
    session_property.u.input_device_name = p_params->source.file_source.p_file_name;

    p_session = SESSION_MGR::GetSessionByProperty(&session_property);
    /* the pointer we got is null than we need to create a new session*/
    if(p_session == NULL)
    {
	XDEBUG_TRACE1_1("a session with input_device name = %s was not found - creating new session with this input_device name",session_property.u.input_device_name);
	SESSION_MGR::NewSession(session_property.u.input_device_name, session_property.type, &p_session);	    
    }
    else
    {
	XDEBUG_TRACE1_1("a session with input_device name = %s was found ",session_property.u.input_device_name);
    }
    XERR_GO(p_session != NULL); 
    p_session->CreateItem(h_media_connection,
			  xcon_type,
			  encryption_type,
			  p_params,
			  MS_FUSION_LIVE_TO_NET::ItemEventCallback);    

    ms_status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return ms_status ; 
}

MS_STATUS MS_FUSION_LIVE_TO_NET::HandlePrepare(MCM_MEDIACONN_HANDLE     xcon,
					       MSM_DEVICEMAN_Activity  	activity)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::HandlePrepare");

    ITEM_ACTION_LIST 	 action_list;
    ITEM_VARIABLE        item_var ;
    ITEM 		*p_prepared_item = NULL; 
    MS_STATUS 		 ms_status 	 = MS_STATUS_ERROR;
    SESSION 		*p_session 	 = NULL ;
    ITEM                *p_item    	 = ITEM_MGR::GetItemByXcon(xcon);
    MS_DEVICE_TYPE       demux_output_to_resolve[] = { E_MS_DEV_TYPE_DEMUX_OUTPUT };

    memset(&action_list,0,sizeof(action_list));
    action_list.xcon_type = MS_XCON_TYPE_LIVE_TO_NET;

    p_session = SESSION_MGR::GetSessionByXcon(xcon);
    if(p_session == NULL)
    {
	MS_ASSERT_ZERO("a session for this xcon was not found");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:	   
	    p_item->GetVariable(E_ITEM_VAR_TYPE_DEST_ID_INFO, &item_var);
	    if(item_var.u.dest_id_info_data.dest_UDN == NULL || 
	       item_var.u.dest_id_info_data.dest_display_target == 0)
	    {
		MS_ASSERT_ZERO("The dest UDN is not set (part of network locator) "
			       "OR the dest display target is not set (part of DTI object)");
		XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    }
            /*we need to check if there is prepared item with the same dest_id_info(UDN,display_target) if so to return device in use */
	    p_prepared_item = ITEM_MGR::GetPreparedItemByDestIdInfo(item_var.u.dest_id_info_data);	    

	    if(p_prepared_item != XNULL) 
	    {
		MS_ASSERT(p_prepared_item->GetXconnection() != xcon);
		XDEBUG_TRACE1_1("found another item [xcon = %d] with the same dest_id_info(UDN,display_target) which is in prepared state, returning DEVICE_IN_USE",p_prepared_item->GetXconnection());
		MS_FUSION::SendActivityResponseNfy(
		    (MCM_MEDIACONN_HANDLE)xcon,
		    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
		    MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT,
		    MS_FUSION::Convert2MSMDevicemanStatus(MS_STATUS_DEVICE_IN_USE));
	    }
            else    
            {
                /* first need to resolve the demux output device name for this connection */
	        DEVRESOLVER_ResolveDevice(
		    xcon,
		    demux_output_to_resolve,
		    1,
		    p_item,
		    HandlePrepareDemuxOutputResolvedDevice_LiveToNet);
            }
	    break;
	    
	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#ifndef MS_ENABLE_DRM 
	    MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
#endif
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_DRM;
	    p_session->DoActionList(xcon,
				    &action_list,
				    NULL,
				    MS_FUSION::ConnectionPreparedOpenedDRMDevices);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_BUFFER_STREAM:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in live to net");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
	    
	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    /* MSM is calling MS with this activity, 
	       but in live to net, MS should do nothing with it,
	       so calling item with an empty action-list */
	    action_list.actions_bit_map = 0;
	    p_session->DoActionList(xcon,
				    &action_list,
				    NULL,
				    MS_FUSION::ConnectionPreparedOpenMDI);
	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
	    
	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }
	
    ms_status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return ms_status;
}


MS_STATUS MS_FUSION_LIVE_TO_NET::HandleRun(MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::HandleRun");
    
    ITEM_ACTION_LIST 	 action_list;
    MS_STATUS 		 ms_status = MS_STATUS_ERROR;
    SESSION             *p_session = NULL ; 
    action_list.xcon_type = MS_XCON_TYPE_LIVE_TO_NET;
    action_list.actions_bit_map =
	(uint32_t)E_ITEM_LIVE_TO_NET_ACT_START_PLAY |
	(uint32_t)E_ITEM_LIVE_TO_NET_ACT_CLEAN_DEMUX_OUTPUT_BUFFER;

    p_session = SESSION_MGR::GetSessionByXcon(h_media_connection);
    if(p_session == NULL)
    {
	MS_ASSERT_ZERO("a session for this xcon was not found");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    p_session->DoActionList(h_media_connection, &action_list, NULL, MS_FUSION_LIVE_TO_NET::RunStreamToNetCallback);
    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return ms_status; 
}

MS_STATUS MS_FUSION_LIVE_TO_NET::HandleStop(MCM_MEDIACONN_HANDLE h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::HandleStop");

    ITEM_ACTION_LIST 	 action_list;
    MS_STATUS 		 ms_status = MS_STATUS_ERROR;
    SESSION             *p_session = NULL ; 

    action_list.xcon_type = MS_XCON_TYPE_LIVE_TO_NET;
    action_list.actions_bit_map =
	(uint32_t)E_ITEM_LIVE_TO_NET_ACT_START_PLAY | 
	(uint32_t)E_ITEM_LIVE_TO_NET_ACT_CLEAN_DEMUX_OUTPUT_BUFFER;

    p_session = SESSION_MGR::GetSessionByXcon(h_media_connection);
    if(p_session == NULL)
    {
	MS_ASSERT_ZERO("a session for this xcon was not found");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    p_session->UndoActionList(h_media_connection, &action_list, MS_FUSION::ConnectionStopped);
    
    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return ms_status; 

}


MS_STATUS MS_FUSION_LIVE_TO_NET::HandleFree(MCM_MEDIACONN_HANDLE        xcon,
					    MSM_DEVICEMAN_Activity  	activity)

{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::HandleFree");

    ITEM_ACTION_LIST 	 action_list;
    MS_STATUS 		 ms_status = MS_STATUS_ERROR;
    SESSION 		*p_session = NULL;
    ITEM_PARAMS          params;

    p_session = SESSION_MGR::GetSessionByXcon(xcon);

    if(p_session == NULL)
    {
	MS_ASSERT_ZERO("a session for this xcon was not found");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    action_list.xcon_type = MS_XCON_TYPE_LIVE_TO_NET;

    switch (activity)
    {
	case MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT:

	    /* in order to avoid race condition, where http request from
	       the client arrives just before Close API, we'll reject client requests after Free */
	    memset(&params, 0, sizeof(params));
	    MS_FUSION::SetItemParamShouldRejectClientRequest(&params, true);
	    p_session->UpdateParams(xcon, &params);

	    action_list.actions_bit_map = (uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_TO_PLAY;
	    p_session->UndoActionList(xcon, &action_list, MS_FUSION::ConnectionFreedClosedDemuxOutput);
	    break;

	case MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES:
#ifndef MS_ENABLE_DRM 
		MS_ASSERT_ZERO("MSM_MC_ACT_OPEN_CONFIGURE_DRM_DEVICES is not expected");
#endif
	    action_list.actions_bit_map = (uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_DRM;
	    p_session->UndoActionList(xcon,
				      &action_list,
				      MS_FUSION::ConnectionFreedClosedDRMDevices);

	    break;
	case MSM_MC_ACT_OPEN_CONFIGURE_CHUNK_INPUT:
	case MSM_MC_ACT_BUFFER_STREAM:
	case MSM_MC_ACT_PLAY_STREAM:
	case MSM_MC_ACT_OPEN_CONTENT_FILE:
	case MSM_MC_ACT_OPEN_CONFIGURE_TRANSCODE_OUTPUTS:
	    MS_ASSERT_ZERO("This activity cannot be used in live to net");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_OPEN_INDEX_FILES:
	    /* MSM will call MS with this activity, in live to net we should do nothing, just returning an 'OK'callback */	    
	    action_list.actions_bit_map = 0;
	    p_session->UndoActionList(xcon, &action_list,MS_FUSION::ConnectionFreedOpenMDI);
	    break;
	    
	case MSM_MC_ACT_OPEN_CONFIGURE_RASP:
	    MS_ASSERT_ZERO("This activity is not a media streamer activity "
			   "check MSM dispatcher");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;

	case MSM_MC_ACT_LastValue:
	case MSM_MC_ACT_UNDEF:
	    MS_ASSERT_ZERO("Invalid activity");
	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
	    break;
    }

    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:
    return ms_status; 

}

void MS_FUSION_LIVE_TO_NET::HandleClose(MCM_MEDIACONN_HANDLE        h_media_connection)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::HandleClose");

    SESSION *p_session = NULL ;
    
    XDEBUG_TRACE1_0("closing item through session");
    p_session = SESSION_MGR::GetSessionByXcon(h_media_connection);
    MS_ASSERT(p_session != NULL);
    p_session->DestroyItem(h_media_connection);
    /*check if session is empty and destroy it*/
    if(p_session->IsEmpty())
    {
	XDEBUG_TRACE1_0("session is empty after destroying item - destroying session");
	SESSION_MGR::DeleteSession(p_session);
    }
}

MS_STATUS MS_FUSION_LIVE_TO_NET::HandleDTIUpdateRequest(MCM_MEDIACONN_HANDLE h_media_connection,
							SYSTEMOBJECT_HANDLE  mso_handle,
							ITEM_PARAMS         *p_item_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::HandleDTIUpdateRequest");
    ITEM_ACTION_LIST    	 action_list;
    ITEM                 	*p_item 	= ITEM_MGR::GetItemByXcon(h_media_connection);
    SESSION 			*p_session      = NULL;
    MS_STATUS                    ms_status      = MS_STATUS_ERROR;
	
    action_list.xcon_type 	= MS_XCON_TYPE_LIVE_TO_NET ; 
    action_list.actions_bit_map = (uint32_t)E_ITEM_LIVE_TO_NET_ACT_SET_SOCKET_PRIORITY;

    ms_status = MS_FUSION::ParseDtiObject(mso_handle,  			       
					  p_item,
					  p_item_params);
    XERR_GO(MS_STATUS_OK == ms_status);
    
    p_item->UpdateParams(p_item_params);

    p_session = SESSION_MGR::GetSessionByXcon(p_item->GetXconnection());
    MS_ASSERT(p_session != NULL);
    p_session->DoActionList(p_item->GetXconnection(), 
			    &action_list, 
			    p_item_params, 
			    MS_FUSION::ObjectHanldeDone); 

    ms_status = MS_STATUS_OK ; 
XDEBUG_EXIT_POINT:
    return ms_status ; 
}

void MS_FUSION_LIVE_TO_NET::HandleCASIUpdateRequest(MCM_MEDIACONN_HANDLE h_media_connection,
						    SYSTEMOBJECT_HANDLE  casi_handle,
						    ITEM_PARAMS         *p_item_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::HandleCASIUpdateRequest");

    ITEM_ACTION_LIST             action_list ;
    SESSION 			*p_session 	    = NULL ;
    ITEM                        *p_item             = NULL ; 
    bool 			 should_not_encrypt = false; /* by defualt, should encrypt */
    bool                         drm_error          = false;

    action_list.xcon_type = MS_XCON_TYPE_LIVE_TO_NET ;
    MS_FUSION::ParseCASIObject(casi_handle, &should_not_encrypt, &drm_error, p_item_params);

    if (should_not_encrypt)
    {
	action_list.actions_bit_map = E_ITEM_LIVE_TO_NET_ACT_SET_NO_ENCRYPTION ; 
	p_session = SESSION_MGR::GetSessionByXcon(h_media_connection);
	MS_ASSERT(p_session != NULL);
	p_session->DoActionList(h_media_connection, 
				&action_list, 
				p_item_params, 
				MS_FUSION::ObjectHanldeDone); 
    }
    else
    {
	if (p_item_params->params_bit_mask != 0)
	{
	    p_item = ITEM_MGR::GetItemByXcon(h_media_connection);
	    p_item->UpdateParams(p_item_params);
	}
    }
    
}

void MS_FUSION_LIVE_TO_NET::HandleVerticalHttpRequest(MCM_MEDIACONN_HANDLE h_media_connection,
						      ITEM_PARAMS         *p_item_params)
{
    XDEBUG_DEFINE_FUNC_INFO("MS_FUSION_LIVE_TO_NET::HandleVerticalHttpRequest"); 
    ITEM_ACTION_LIST 	 action_list;
    MS_STATUS 		 ms_status = MS_STATUS_OK;
    SESSION             *p_session = NULL; 

    action_list.xcon_type = MS_XCON_TYPE_LIVE_TO_NET ;     
    action_list.actions_bit_map =
	(uint32_t)E_ITEM_LIVE_TO_NET_ACT_HTTP_REQ_RECEIVED;
    p_session = SESSION_MGR::GetSessionByXcon(h_media_connection);
    if(p_session == NULL)
    {
	MS_ASSERT_ZERO("a session for this xcon was not found");
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }
    p_session->DoActionList(h_media_connection, &action_list, p_item_params, MS_FUSION_LIVE_TO_NET::RunStreamToNetCallback);
    
    ms_status = MS_STATUS_OK ;
XDEBUG_EXIT_POINT:
    return ; 
}


/*##############################################################################

                                    PRIVATE

  ##############################################################################*/


MS_STATUS MS_FUSION_LIVE_TO_NET::GetSharingCriteria(MCM_MEDIACONN_TYPE mc_type,
						    MCM_MEDIACONN_HANDLE h_media_connection,
						    ITEM_PARAMS *p_params)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION::GetSharingCriteria");

    MS_STATUS ms_status = MS_STATUS_ERROR;

    XDEBUG_TRACE1_0("This a live to net xcon - calling Dev resolver to resolve remux for sharing");
    ms_status =  DEVRESOLVER_ResolveDeviceImmediate(h_media_connection,
						    E_MS_DEV_TYPE_REMUX,
						    p_params->source.file_source.p_file_name);
    XERR_GO(ms_status == MS_STATUS_OK);
    XDEBUG_TRACE1_1("MDM returned remux name = %s",p_params->source.file_source.p_file_name);

    ms_status = MS_STATUS_OK;
XDEBUG_EXIT_POINT:    
    return ms_status;
}

/*
 * @brief Recieves the device param, and prepare the demux out accordingly if needed
 * (i.e. reply device in use, or call ITEM_DoActionList).
 *
 * @param[in] *p_user_data 
 * @param[in] xconn
 * @param[in] *p_results
 * @param[in] num_results

 * @return none
 */
void MS_FUSION_LIVE_TO_NET::HandlePrepareDemuxOutputResolvedDevice_LiveToNet(
    _in_ void                  *p_user_data,
    _in_ XCONNECTION            xconn,
    _in_ RESOLVE_DEVICE_RESULT *p_results,
    _in_ int                    num_results)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("HandlePrepareDemuxOutputResolvedDevice_LiveToNet");
    ITEM     *p_item = (ITEM*)p_user_data;
    ITEM *p_other_item;
    ITEM_ACTION_LIST   action_list;
    ITEM_PARAMS          params;
    SESSION 		*p_session 	 = NULL ;
    MS_STATUS  ms_status = MS_STATUS_OK;
    
    memset(&action_list, 0, sizeof(action_list));

    MS_ASSERT(
	(num_results == 1) && (p_results[0].dev_type == E_MS_DEV_TYPE_DEMUX_OUTPUT));

    if ((num_results != 1) || (p_results[0].dev_type != E_MS_DEV_TYPE_DEMUX_OUTPUT))
    {
	XERR_RAISE(ms_status, MS_STATUS_ERROR);
    }

    if (p_results[0].resolve_status != MS_STATUS_OK)
    {
	XERR_RAISE(ms_status, p_results[0].resolve_status);
    }

    XDEBUG_TRACE1_1("Resolved demux output is %s",
		    p_results[0].dev_path);

    p_other_item = ITEM_MGR::GetItemByDemuxOutputName(p_results[0].dev_path);

    /* 
     * Should only be given the same demux_output if sharing with existing 
     * record\live_to_http connections, or replacing a PLAYBACK_CA_TO_NETWORK.
     * If replacing send a DEVICE_IN_USE.
     */
    if ((p_other_item == NULL) || 
        (p_other_item->GetXconType() != MS_XCON_TYPE_PLAYBACK_CA_TO_NETWORK))
    {
        p_session = SESSION_MGR::GetSessionByXcon(xconn);
        if(p_session == NULL)
        {
            MS_ASSERT_ZERO("a session for this xcon was not found");
    	    XERR_RAISE(ms_status, MS_STATUS_ERROR);
        }

	action_list.xcon_type = MS_XCON_TYPE_LIVE_TO_NET;
	action_list.actions_bit_map = (uint32_t)E_ITEM_LIVE_TO_NET_ACT_PREPARE_TO_PLAY;

	/* on HandleFree, we set SHOULD_REJECT_CLIENT_REQUEST to true.
	   In case Prepare follows Free (and not Close), the flag should be reset. */            
	memset(&params, 0, sizeof(params));
	MS_FUSION::SetItemParamShouldRejectClientRequest(&params, false);

	p_session->DoActionList(xconn,
				&action_list,
				&params,
				MS_FUSION::ConnectionPreparedOpenedDemuxOutput);
    }
    else
    {
	XDEBUG_TRACE1_1("There is another connection (%d) using this demux output, reply device in use", p_other_item->GetXconnection());
	MS_FUSION::SendActivityResponseNfy(
	     p_item->GetXconnection(),
             MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	     MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT,
	     MS_FUSION::Convert2MSMDevicemanStatus(MS_STATUS_DEVICE_IN_USE));
    }

XDEBUG_EXIT_POINT:
    if (ms_status != MS_STATUS_OK)
    {
	/* error during prepare. Here, is typically the general error:
	   SYSTEM_EXCEPTION_TYPE_UNKNOWN_ERROR */
	MS_FUSION::SendActivityResponseNfy(
	    p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_PREPARE,
	    MSM_MC_ACT_OPEN_CONFIGURE_DEMUX_OUTPUT,
	    MS_FUSION::Convert2MSMDevicemanStatus(ms_status));
    }

}


void MS_FUSION_LIVE_TO_NET::RunStreamToNetCallback(_in_ ITEM             *p_item,
						   _in_ ITEM_ACTION_LIST *p_action_list,
						   _in_ ITEM_PARAMS      *p_out_params,
						   _in_ MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("RunStreamToNetCallback");

    XBOOL should_notify = XTRUE;
    ITEM_VARIABLE    item_var;

    if(result != MS_STATUS_OK) 
    {
	/* if the run action was already partially done - we should clean up internally.
	   Hence, calling undo of the run action, without informing the upper level */
	p_item->GetVariable(E_ITEM_VAR_TYPE_SHOULD_UNDO_STREAM_TO_NET,
			    &item_var);
	if (item_var.u.should_undo_stream_to_net.value)
	{
	    UndoStreamToNet(p_item);
	}

	/* anyway, notify error on run activity */
	should_notify = XTRUE;
    }
    /*action list finished with ok status - need to check if we are running  */
    else if ((p_out_params->net_descriptors.net_params_bit_mask & E_ITEM_NET_PARAM_TYPE_ACTION_DETAILED_RESULT) == 0x0)
    {
	XDEBUG_WARN1_0("no detailed result");
        should_notify = XFALSE;
    }
    else if (p_out_params->net_descriptors.action_detailed_result == MS_STATUS_NOT_RUNNING)
    {
        XDEBUG_TRACE1_0("Action list done, but still not running - waiting to run/http callbacks. "
			"ms_fusion shall not notify the upper layer yet.");
        should_notify = XFALSE;
    }
    else
    {
	/* do nothing */
    }
    if(should_notify == XTRUE)
    {   

	XDEBUG_TRACE1_0("notifying the upper level run graph result");
	MS_FUSION::SendActivityResponseNfy(
	    (MCM_MEDIACONN_HANDLE)p_item->GetXconnection(),
	    MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
	    MSM_MC_ACT_UNDEF,
	    MS_FUSION::Convert2MSMDevicemanStatus(result));
    }
}


void MS_FUSION_LIVE_TO_NET::UndoStreamToNet(ITEM *p_item)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::UndoStreamToNet");

    ITEM_ACTION_LIST action_list;
    
    XDEBUG_TRACE1_0("Stopping live-to-net internally");
    
    action_list.xcon_type = MS_XCON_TYPE_LIVE_TO_NET;
    action_list.actions_bit_map =
	(uint32_t)E_ITEM_LIVE_TO_NET_ACT_START_PLAY;
    p_item->UndoActionList(&action_list, MS_FUSION_LIVE_TO_NET::ConnectionStoppedInternally);

}

void MS_FUSION_LIVE_TO_NET::ConnectionStoppedInternally(ITEM             *p_item,
							ITEM_ACTION_LIST *p_action_list,
							MS_STATUS         result)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::ConnectionStoppedInternally");
/* this was an internal stop-activity which should not be reported */
    XDEBUG_TRACE1_1("Connection was internally stopped. result = %s", MS_COMMON::StatusToString(result));
}


void MS_FUSION_LIVE_TO_NET::ItemEventCallback(ITEM            *p_item,
					      ITEM_EVENT      *p_event)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::ItemEventCallback");
    
    MS_ASSERT((p_event->type > E_ITEM_EVENT_TYPE_INVALID) &&
	      (p_event->type < E_ITEM_EVENT_TYPE_LAST));

    switch (p_event->type)
    {
	case E_ITEM_EVENT_TYPE_ERROR:
	    RaiseItemError(p_item, p_event->u.error.status);
	    break;
	case E_ITEM_EVENT_TYPE_RUN_TIMER_EXPIRED:
	    /* if the run action was already partially done - we should clean up internally.
	       Hence, calling undo of the run action */
	    UndoStreamToNet(p_item);
	    
	    XDEBUG_TRACE1_0("notifying the upper level run graph result");
	    MS_FUSION::SendActivityResponseNfy((MCM_MEDIACONN_HANDLE)p_item->GetXconnection(),
					       MCM_MEDIACONN_ACTIVITY_TYPE_RUN,
					       MSM_MC_ACT_UNDEF,
					       MS_FUSION::Convert2MSMDevicemanStatus(p_event->u.error.status));
	    break;
	default:
	    XDEBUG_ERR1_1("Got item event %d, which is not handled in live to net connection", p_event->type); 
	    MS_ASSERT_ZERO("event is not handled in live to net"); 
	    break;
    }
}

void MS_FUSION_LIVE_TO_NET::RaiseItemError(ITEM            *p_item,
					   MS_STATUS        ms_error_status)
{
    XDEBUG_DEFINE_FUNC_INFO_STATIC("MS_FUSION_LIVE_TO_NET::RaiseItemError");
    SYSTEM_EXCEPTION_Type exception_type;
    uint32_t              streaming_status = SYSTEMOBJECT_MSSI_TYPE_STREAMING_FREEZED;

    XDEBUG_WARN1_2("Error %s Occured in MS on xcon=%lu (live to net). Notify Client.",
		   MS_COMMON::StatusToString(ms_error_status),
		   p_item->GetXconnection());
    
    exception_type = MS_FUSION::Convert2SystemException(ms_error_status);

    if (SYSTEM_EXCEPTION_TYPE_DEMUX_OUTPUT_BUFFER_OVERFLOW == exception_type )
    {
	streaming_status = SYSTEMOBJECT_MSSI_TYPE_STREAMING_STOPPED;		
    }

    MS_FUSION::CreateAndSendMSSIObjectWithGivenParameters(p_item->GetXconnection(),
							  exception_type,
							  streaming_status); 
}
