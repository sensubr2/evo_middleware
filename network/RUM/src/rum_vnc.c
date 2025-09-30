/*****************************************************************************
*  Copyright (c) 2011       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        		: Evolution
*  Task/Module Name    	: Remote Ui Manager
*  File Name           		: rum_vnc.c
*  Author              			: Sujit P
*  Originated          		: 16/09/2011
*
*  Description         		: Calls to support calls to underlying VNC. 
*
*
******************************************************************************/

#include "rum_vnc.h"
#include "rum_protocol.h"
#include "rum_config.h"
#include "rum.h"

static RUM_VNCClientSession rumVNCClientSessions = {0};
static void RUM_VNCKeyEventCallback(VNC_IF_SessionID *session_id, VNC_IF_KeyEvents *vnc_keyevents);
static void RUM_VNCClientSessionStartCallback(VNC_IF_SessionID *session_id);
static void RUM_VNCClientSessionStopCallback(VNC_IF_SessionID *session_id);
static void RUM_VNCFrameBufferUpdateRequestCallback(uint32_t request_id, VNC_IF_ScreenInfo *vnc_fb);


/******************************************************************************
 *  Function Name : RUM_VNCKeyEventCallback
 *****************************************************************************/
 /*!
 *  \brief        : callback for processing key events. Will self post to process in RUM context.
 *  \param[in]    : void
 *
 *  \return       : 
 *
 *****************************************************************************/
static void RUM_VNCKeyEventCallback(VNC_IF_SessionID * session_id, VNC_IF_KeyEvents *vnc_keyevents)
{
	RUM_KeyEvents rumkeyEvent;

	RUM_DIAG_LOG_FN_ENTRY(("RUM_VNCKeyEventCallback"));	

	session_id = session_id; /*PC lint*/
	rumkeyEvent.isKeydown = vnc_keyevents->key_status;
	rumkeyEvent.key_value = vnc_keyevents->key_value;
	rumkeyEvent.key_type = RUM_KEY_TYPE_CDI_COOKED;
	
	if (RUM_TASK_STATUS_OK != RUM_API_PostEventToRUM((uint32_t)RUM_EV_HANDLE_KEY_EVENT,&rumkeyEvent,sizeof(rumkeyEvent)))
	{
		RUM_DIAG_LOG_ERROR(("Unable to post KeyEvent to RUM task\n"));
	}

	RUM_DIAG_LOG_FN_EXIT((0));
	return;
}
/******************************************************************************
 *  Function Name : RUM_ClientSessionStartCallback
 *****************************************************************************/
 /*!
 *  \brief        : callback for informing that client session started. (NOT USED NOW).
 *  \param[in]    : void
 *
 *  \return       : 
 *
 *****************************************************************************/

static void RUM_VNCClientSessionStartCallback(VNC_IF_SessionID * vsession_id)
{
	RUM_DIAG_LOG_FN_ENTRY("RUM_ClientSessionStartCallback");
	vsession_id = vsession_id; /*For PCLint*/
	RUM_DIAG_LOG_INFO(("Client %d session id started",vsession_id->session_id));
	RUM_DIAG_LOG_FN_EXIT(0);
}

/******************************************************************************
 *  Function Name : RUM_ClientSessionStopCallback
 *****************************************************************************/
 /*!
 *  \brief        : callback for informing that client session stopped. (NOT USED NOW).
 *  \param[in]    : void
 *
 *  \return       : 
 *
 *****************************************************************************/

static void RUM_VNCClientSessionStopCallback(VNC_IF_SessionID * vsession_id)
{
	RUM_DIAG_LOG_FN_ENTRY(("RUM_ClientSessionStopCallback"));
	vsession_id = vsession_id; /*For PC lint*/
	RUM_DIAG_LOG_INFO(("Client %d session id stopped",vsession_id->session_id));
	RUM_DIAG_LOG_FN_EXIT((0));
}

/******************************************************************************
 *  Function Name : RUM_VNCFrameBufferUpdateRequestCallback
 *****************************************************************************/
 /*!
 *  \brief        : callback for informing that client session stopped. (NOT USED NOW).
 *  \param[in]    : void
 *
 *  \return       : 
 *
 *****************************************************************************/
static void RUM_VNCFrameBufferUpdateRequestCallback(uint32_t request_id, VNC_IF_ScreenInfo *vnc_fb)
{
	request_id= request_id;/*For PC lint*/
	vnc_fb = vnc_fb;/*For PC lint*/
	RUM_DIAG_LOG_FN_ENTRY(("RUM_VNCFrameBufferUpdateRequestCallback"));
#ifdef RUM_ENABLE_FRAME_BUFFER_SUPPORT_FOR_VNC	
	/*TO DO :: FUTURE :: MAP DATA TO WHAT ALL GRAPHICS NEEDS IF REQUIRED and PASS to RUM_FrameBufferUpdateRequest*/
	/* Currently as a place holder passing vnc_fb */
	RUM_FrameBufferUpdateRequest(request_id, vnc_fb);
#endif
	RUM_DIAG_LOG_FN_EXIT((0));
}

/******************************************************************************
 *  Function Name : RUM_SetProtocolFunctions
 *****************************************************************************/
 /*!
 *  \brief        : This function has to be implemented by the file pertaining to the
 *			 protocol being used. For ex: the callbacks to be registered
 *			for VNC may differ from XRT. So rum_vnc will have implementation of function to register necessary 
 *			callbacks and will have the callback implementation as well. Rum_protocol only knows that for each protocol 
 *			we need to call an init/ register callbacks/ start/ stop an does not bother about actual underlying protocol.
 *			So in this way, in case we change from VNC to say XRT we only need to change from rum_vnc to rum_xrt
 *			and have an implementation of this function in rum_xrt
 *
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_API_STATUS_OK/ RUM_API_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_SetProtocolFunctions(RUM_Protocol_functions *pFunc)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_SetProtocolFunctions"));
	pFunc->initProtocolFn = RUM_VNCInitProtocolParameters;
	pFunc->regProtocolCallback = RUM_VNCRegisterProtocolCallbacks;
	pFunc->startProtocol = RUM_VNCHandleStart;
	pFunc->stopProtocol = RUM_VNCHandleStop;
	pFunc->sendFBUpdate = RUM_VNCSendFrameBufferUpdate;
	pFunc->updateFBParam = RUM_VNCUpdateFrameBufferParam;
	pFunc->updateDirtyRect = RUM_VNCUpdateDirtyRect;
	pFunc->termProtocol = RUM_VNCTermProtocol;
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}


/******************************************************************************
 *  Function Name : RUM_VNCRegisterProtocolCallbacks
 *****************************************************************************/
 /*!
 *  \brief        : register callbacks for key action/ frame buff etc
 *
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_VNCRegisterProtocolCallbacks(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	VNC_IF_Callback rum_vnc_callbacks = {0};
	uint32_t	valid_callback_flags = 0;
	bool 		*key_input_support = NULL;
	bool 		*fb_support = NULL;	
	
	RUM_DIAG_LOG_FN_ENTRY(("RUM_VNCRegisterProtocolCallbacks"));
	valid_callback_flags |= VNC_IF_CALLBACK_SESSION_START;
	valid_callback_flags |= VNC_IF_CALLBACK_SESSION_STOP;
	rum_vnc_callbacks.session_start_fn = RUM_VNCClientSessionStartCallback;
	rum_vnc_callbacks.session_stop_fn = RUM_VNCClientSessionStopCallback;
	ret_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_KEY_SUPPORT,(void **) &key_input_support);
	if (ret_status == RUM_CONFIG_STATUS_OK)
	{
		ret_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_FRAME_BUFFER_SUPPORT,(void **) &fb_support);
	}
	if (ret_status == RUM_CONFIG_STATUS_OK)
	{
		if (key_input_support != NULL)
		{
			if (*key_input_support)
			{
				RUM_DIAG_LOG_INFO(("RUM key_input_support exists. So set key callback"));
				valid_callback_flags |= VNC_IF_CALLBACK_KEY_EVENTS;
				rum_vnc_callbacks.key_notify_fn = RUM_VNCKeyEventCallback;
			}
			else
			{
				RUM_DIAG_LOG_INFO(("RUM key_input_support NOT required"));
			}
		}

		if (fb_support != NULL)
		{
			if (*fb_support)
			{
				RUM_DIAG_LOG_INFO(("RUM Frame buffer_support exists. So set frame buffer callback"));
				valid_callback_flags |= VNC_IF_CALLBACK_REQUEST_FB_UPDATE;
				rum_vnc_callbacks.fb_update_fn = RUM_VNCFrameBufferUpdateRequestCallback;
			}
			else
			{
				RUM_DIAG_LOG_INFO(("RUM Frame buffer_support NOT required"));
			}
		}
		
		ret_status = VNC_IF_RegisterCallback((uint32_t)valid_callback_flags,&rum_vnc_callbacks);
		if (ret_status != VNC_IF_STATUS_OK)
		{
				RUM_DIAG_LOG_ERROR(("RUM VNC_RegisterCallback failed return status 0x%X ",ret_status));
				ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
		}
		else
		{
				/*If we come here, then everything above was fine. So set success reason to be returned*/
				RUM_DIAG_LOG_INFO(("RUM Registered callbacks with VNC successfully"));
				ret_status = RUM_PROTOCOL_STATUS_OK;
		}
	}
	else
	{
		RUM_DIAG_LOG_ERROR(("RUM Unable to get config parameters "));
		ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	}
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_VNCInitProtocolParameters
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCInitProtocolParameters read from cfg file and init port number , frame buf size
 *			  pixel format, authentication (currently all FB parameters are 0 since we dont expose FB)
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCInitProtocolParameters(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	uint16_t	*max_connections = NULL;
    uint32_t    *connection_timeout = NULL;
	uint16_t	*port_nb = NULL;
	bool *protocol_auth = NULL;
	VNC_IF_InitParams init_params = {{0}};

	RUM_DIAG_LOG_FN_ENTRY(("RUM_VNCInitProtocolParameters"));

	ret_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_AUTH,(void **) &protocol_auth);
	if (ret_status == RUM_CONFIG_STATUS_OK)
	{
		ret_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_MAX_CONN,(void **) &max_connections);
	}
	if ((ret_status == RUM_CONFIG_STATUS_OK))
	{
		ret_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_PORT,(void **) &port_nb);
	}
	if ((ret_status == RUM_CONFIG_STATUS_OK) )
	{
		ret_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_TIMEOUT,(void **) &connection_timeout);
	}

	if ((ret_status != RUM_CONFIG_STATUS_OK))
	{
		RUM_DIAG_LOG_ERROR(("RUM Unable to get prameters to init VNC"));
		ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	}
	else
	{
	    RUM_DIAG_LOG_INFO(("RUM init VNC params "));
		if (protocol_auth != NULL)
		{
		    RUM_DIAG_LOG_INFO(("Init VNC protocol_auth reqd  %s",((*protocol_auth == true) ? "yes":"no")));
			if (*protocol_auth == false)
			{
				init_params.auth = VNC_IF_AUTHENTICATION_NONE;
			}
			else
			{
				init_params.auth = VNC_IF_AUTHENTICATION_ENABLED;
			}
		}
		if (max_connections != NULL)
		{
			init_params.max_session = *max_connections; 
			RUM_DIAG_LOG_INFO(("Init VNC protocol max con  %d",*max_connections));
		}
		if (connection_timeout != NULL)
		{
			init_params.connection_timeout = *connection_timeout;
			RUM_DIAG_LOG_INFO(("Init VNC protocol timeout  %d",*connection_timeout));
		}
		if (port_nb != NULL)
		{
			init_params.port_nb = *port_nb;
			RUM_DIAG_LOG_INFO(("Init VNC protocol port	%d",*port_nb));
		}
		ret_status = RUM_VNCGetScreenInfo(&(init_params.screen));
		if ((ret_status == RUM_PROTOCOL_STATUS_OK)
			|| (ret_status == RUM_PROTOCOL_STATUS_NOT_IMPLEMENTED))
		{
			RUM_DIAG_LOG_INFO(("RUM_VNCGetScreenInfo returns 0x%X !!",ret_status));
			ret_status =VNC_IF_ServerInit(&init_params);
			if (ret_status != VNC_IF_STATUS_OK)
			{
				RUM_DIAG_LOG_ERROR(("RUM VNC_ServerInit return status 0x%X",ret_status));
				ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
			}
			else
			{
				RUM_DIAG_LOG_INFO(("RUM VNC_ServerInit SUCCESS!!"));
				ret_status = RUM_PROTOCOL_STATUS_OK;
			}
		}
		else
		{
			RUM_DIAG_LOG_INFO(("RUM Getting screen info from  graphics failed"));
			ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
		}
	}
	return ret_status;
}


/******************************************************************************
 *  Function Name : RUM_VNCHandleStart
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCHandleStart - starts the underlying protocol (VNC for now)
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_VNCHandleStart(void)
{
    RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
    VNC_IF_SERVER_STATUS vnc_server_status = VNC_IF_SERVER_TERMINATED;
    SYSTEM_STATUS vnc_ret_status = VNC_IF_STATUS_NOT_OK;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
    RUM_STATUS status = OK;
    char ipAddress_V4[MAX_IPV6_ADDRESS_STRING_LENGTH]={'\0'};
    uint16_t installation_mode = INVALID_MODE;
#endif
	RUM_DIAG_LOG_FN_ENTRY(("RUM_VNCHandleStart"));

		if (VNC_IF_STATUS_OK != (vnc_ret_status = VNC_IF_GetServerStatus(&vnc_server_status)))
		{
			RUM_DIAG_LOG_ERROR(("RUM VNC_GetServerStats return status 0x%X",vnc_ret_status));
			ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
		}
		else
        {
            if ((vnc_server_status == VNC_IF_SERVER_STOPPED) || (vnc_server_status == VNC_IF_SERVER_INITIALIZED)) 
            {
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
                status = APIGetInstallationMode(&installation_mode);
                if( (OK == status) && (IPMC_OTT_MODE == installation_mode) )
                {
                    /* Call to UPNP_Mgr is made to get the IP of an Interface
                       Function call to fill the structure with the IP address acquired for socket binding */
                    status = UPNP_MGR_GetIPv4AddressAsString(ipAddress_V4);
                    if (status == OK)
                    {
                        status = vnc_set_active_interface_ip(ipAddress_V4, PREFERRED_INTERFACE_NAME);
                        if (status == OK)
                        {
                            status = vnc_set_operating_mode(PREFERRED);
                        }

                        if (status != OK)
                        {
                            RUM_DIAG_LOG_ERROR(("RUM Error setting IP address to glabal structure status %d",status));
                            ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
                        }
                    }
                    else
                    {
                        RUM_DIAG_LOG_ERROR(("RUM Error in getting IP address status %d",status));
                        ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
                    }
                }
                if (status != OK)
                {
                    RUM_DIAG_LOG_ERROR(("RUM Error setting IP address to glabal structure status %d",status));
                    ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
                }
#endif
                if(ret_status == RUM_PROTOCOL_STATUS_OK)
                {
                    vnc_ret_status = VNC_IF_ServerStart();
                }
                if (vnc_ret_status != VNC_IF_STATUS_OK)
				{
					RUM_DIAG_LOG_ERROR(("VNC_IF_ServerStart return status 0x%X",vnc_ret_status));
					ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
				}
				else
				{
					RUM_DIAG_LOG_INFO(("VNC_IF_ServerStart return success"));
					ret_status = RUM_PROTOCOL_STATUS_OK;
				}
			}
			else if ((vnc_server_status == VNC_IF_SERVER_RUNNING) || (vnc_server_status == VNC_IF_SERVER_CONNECTED))
			{
				RUM_DIAG_LOG_INFO(("RUM Not starting VNC since VNC status = 0x%x",vnc_server_status));
				/*Not really an error. We can return back success*/
				ret_status = RUM_PROTOCOL_STATUS_OK;
			}
			else
			{
				RUM_DIAG_LOG_ERROR(("Invalid state to start"));
				ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
			
			}
		}
	
	RUM_DIAG_LOG_FN_EXIT(ret_status);
	return ret_status;

}

/******************************************************************************
 *  Function Name : RUM_HandleVNCStop
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCHandleStop - stops the underlying protocol (VNC for now)
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCHandleStop(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_OK;
	VNC_IF_SERVER_STATUS vnc_server_status = VNC_IF_SERVER_TERMINATED;
	SYSTEM_STATUS vnc_ret_status = VNC_IF_STATUS_NOT_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_VNCHandleStop"));

	if (VNC_IF_STATUS_OK != (vnc_ret_status = VNC_IF_GetServerStatus(&vnc_server_status)))
	{
		RUM_DIAG_LOG_ERROR(("RUM VNC_GetServerStatus return status 0x%X",vnc_server_status));
		ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	}
	else
	{
		if ((vnc_server_status == VNC_IF_SERVER_RUNNING) ||
		    (vnc_server_status == VNC_IF_SERVER_CONNECTED)) 
		{
			vnc_ret_status = VNC_IF_ServerStop();
			if (vnc_ret_status != VNC_IF_STATUS_OK)
			{
				RUM_DIAG_LOG_ERROR(("VNC_IF_ServerStop return status 0x%X",ret_status));
				ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
			}
			else
			{
				RUM_DIAG_LOG_INFO(("VNC_IF_ServerStop return success"));
				ret_status = RUM_PROTOCOL_STATUS_OK;
			}			
		}
		else if ((vnc_server_status == VNC_IF_SERVER_STOPPED) || (vnc_server_status == VNC_IF_SERVER_INITIALIZED))
		{
			RUM_DIAG_LOG_INFO(("RUM Not stopping VNC since VNC status = 0x%X",vnc_server_status));
			/*Not really an error. We can return back success*/
			ret_status = RUM_PROTOCOL_STATUS_OK;	
		}
		else
		{
			RUM_DIAG_LOG_ERROR(("Invalid state to stop"));
			ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
		}

	}
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;


}


/******************************************************************************
 *  Function Name : RUM_VNCSendFrameBufferUpdate
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCSendFrameBufferUpdate - informs that FB update can be sent out on network
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_VNCSendFrameBufferUpdate(void * event_payload, uint32_t payload_size)
{
	event_payload = event_payload; /*To keep pclint happy*/
	payload_size = payload_size; /*To keep pclint happy*/
#ifdef RUM_ENABLE_FRAME_BUFFER_SUPPORT_FOR_VNC

	RUM_FBUpdate_Resp * fbresp = (RUM_FBUpdate_Resp *)event_payload;

	/*Curently we dont know what all data graphics can give
	  SO when that is clear, we need to do mapping of that to what VNC expects
	  THIS IS FOR FUTURE USE*/
	RUM_DIAG_LOG_FN_ENTRY(("RUM_VNCSendFrameBufferUpdate"));

	ret_status = VNC_IF_NotifyFBUpdateComplete(fbresp->fb_update_request_id,fbresp->fb_update_status);
	if (ret_status != RUM_PROTOCOL_STATUS_OK)
	{
		RUM_DIAG_LOG_ERROR(("RUM RUM_VNCSendFrameBufferUpdate return status 0x%X",ret_status));
		ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	}
			
	RUM_DIAG_LOG_FN_EXIT((ret_status));
#endif

	return RUM_PROTOCOL_STATUS_NOT_IMPLEMENTED;
}


/******************************************************************************
 *  Function Name : RUM_VNCUpdateFrameBufferParam
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCUpdateFrameBufferParam - informs that FB param has changed Qeury and send to VNC
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_VNCUpdateFrameBufferParam(void)
{
#ifdef RUM_ENABLE_FRAME_BUFFER_SUPPORT_FOR_VNC  
	/*Sample implementation provided*/
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	VNC_IF_ScreenInfo scr_info;
	ret_status = RUM_VNCGetScreenInfo(&scr_info);
	VNC_IF_UpdateScreenInfo(&scr_info);
#endif	
	return RUM_PROTOCOL_STATUS_NOT_IMPLEMENTED;
}

/******************************************************************************
 *  Function Name : RUM_VNCUpdateDirtyRect
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCUpdateDirtyRect - updates dirty rectangles
 *			 Map whatever structure is given by graphics to whatever is expected by VNC and then send. 		
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/

RUM_STATUS RUM_VNCUpdateDirtyRect(void * event_payload, uint32_t payload_size)
{
		event_payload = event_payload; /*To keep pclint happy*/
		payload_size = payload_size; /*To keep pclint happy*/
#ifdef RUM_ENABLE_FRAME_BUFFER_SUPPORT_FOR_VNC
	
		RUM_GFX_FB_DirtyRect * rect = (RUM_GFX_FB_DirtyRect *)event_payload;
	
		/*Curently we dont know what all data graphics can give
		  SO when that is clear, we need to do mapping of that to what VNC expects
		  THIS IS FOR FUTURE USE*/
		RUM_DIAG_LOG_FN_ENTRY(("RUM_VNCUpdateDirtyRect"));
	
		ret_status = VNC_IF_UpdateDirtyRectangles(rect->numDirty. rect->dirtyRect);
		if (ret_status != RUM_PROTOCOL_STATUS_OK)
		{
			RUM_DIAG_LOG_ERROR(("RUM VNC_UpdateDirtyRectangles return status 0x%X",ret_status));
			ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
		}
				
		RUM_DIAG_LOG_FN_EXIT((ret_status));
#endif
	
		return RUM_PROTOCOL_STATUS_NOT_IMPLEMENTED;

}

/******************************************************************************
 *  Function Name : RUM_VNCGetScreenInfo
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCGetScreenInfo - gets graphics screen details from graphics layer.
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCGetScreenInfo(VNC_IF_ScreenInfo *scr_info)
{
	/*FUTURE :: CALL GRAPHICS API TO GET SCREEN INFO DETAILS LIKE PIXEL TYPE/ FORMAT ETC.
	THESE NEED TO BE MAPPED TO VNC STRUCTURE.  */
	scr_info = scr_info; /*To keep pclint happy*/
	
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_NOT_IMPLEMENTED;
#ifdef RUM_ENABLE_FRAME_BUFFER_SUPPORT_FOR_VNC
	ret_status = RUM_GetScreenInfo(scr_info);  /*Just a place holder. We need to pass pointer to graphics structre type*/
#endif
	return ret_status;
}

/******************************************************************************
 *  Function Name : RUM_VNCTermProtocol
 *****************************************************************************/
 /*!
 *  \brief        : RUM_VNCTermProtocol - terminates VNC.
 *  \param[in]    : void
 *
 *  \return       : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCTermProtocol(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_VNCTermProtocol"));
	if (VNC_IF_STATUS_OK == VNC_IF_ServerTerm())
	{
		ret_status = RUM_PROTOCOL_STATUS_OK;
	}
	else
	{
		ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
		RUM_DIAG_LOG_ERROR(("VNC_IF_ServerTerm fails"));
	}
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}
/*******************************************************************
********************************************************************
THE BELOW FUNCTIONS HAVE NO USECASE DEFINED FOR THEM AS PER REQUIREMENTS.
AND SO ARE NOT CALLED FROM ANYWHERE EITHER.
THEY ARE PROVIDED JUST BECAUSE VNC IS EXPOSING AN INTERFACE FOR THEM
********************************************************************
********************************************************************/

/******************************************************************************
 *	Function Name : RUM_VNCGetSessionInfo
 *****************************************************************************/
 /*!
 *	\brief		  : RUM_VNCGetSessionInfo , gets session info of clients. No usecase for this yet,
 *				   
 *	\param[in]	  : void
 *
 *	\return 	  : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCGetSessionInfo(void)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_VNCGetSessionStatus"));
	if (VNC_IF_STATUS_OK != VNC_IF_GetSessionInfo(&rumVNCClientSessions.nb_session,rumVNCClientSessions.vncSession))
	{
		
		RUM_DIAG_LOG_ERROR(("VNC_IF_GetSessionInfo fails"));
		ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	}
	else
	{
		ret_status = RUM_PROTOCOL_STATUS_OK;
	}
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}

/******************************************************************************
 *	Function Name : RUM_VNCSendBellMessage
 *****************************************************************************/
 /*!
 *	\brief		  : RUM_VNCSendBellMessage ,
 *				   
 *	\param[in]	  : void
 *
 *	\return 	  : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNCSendBellMessage(VNC_IF_SessionID *rumVNCClientSessionID)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_VNCSendBellMessage"));
	if (VNC_IF_STATUS_OK != VNC_IF_SendBellMsg(rumVNCClientSessionID))
	{
		RUM_DIAG_LOG_ERROR(("RUM_VNCSendBellMessage fails"));
		ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	}
	else
	{
		ret_status = RUM_PROTOCOL_STATUS_OK;
	}
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}

/******************************************************************************
 *	Function Name : RUM_VNC_SendServerCutMsg
 *****************************************************************************/
 /*!
 *	\brief		  : RUM_VNC_SendServerCutMsg 
 *				   
 *	\param[in]	  : void
 *
 *	\return 	  : RUM_PROTOCOL_STATUS_OK/ RUM_PROTOCOL_STATUS_NOT_OK.
 *
 *****************************************************************************/
RUM_STATUS RUM_VNC_SendServerCutMsg(char * rumVNCServerCutMsg)
{
	RUM_STATUS ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	RUM_DIAG_LOG_FN_ENTRY(("RUM_VNC_SendServerCutMsg"));
	if (VNC_IF_STATUS_OK != VNC_IF_SendServerCutMsg(rumVNCServerCutMsg))
	{
		RUM_DIAG_LOG_ERROR(("RUM_VNC_SendServerCutMsg fails"));
		ret_status = RUM_PROTOCOL_STATUS_NOT_OK;
	}
	else
	{
		ret_status = RUM_PROTOCOL_STATUS_OK;
	}
	RUM_DIAG_LOG_FN_EXIT((ret_status));
	return ret_status;
}

/*Below code is for test purpose only. This will be enabled when we build code from pccompile for unit test*/
#ifdef TEST_RUM_SERVICE
void TEST_RUM_VNCKeyEventCallback(VNC_IF_SessionID * session_id, VNC_IF_KeyEvents *vnc_keyevents)
{
	RUM_VNCKeyEventCallback(session_id,vnc_keyevents);
}
#endif
