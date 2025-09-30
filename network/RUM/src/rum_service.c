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
*  Project Name             : Evolution
*  Task/Module Name         : Remote Ui Manager
*  File Name                : rum_service.c
*  Author                       : Sujit P
*  Originated               : 16/09/2011
*
*  Description              : Calls related to service start / stop and service actions
*
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e553 */

#include <stdio.h>
#include <string.h>
#include "systemutil_common.h"
#include "rum_service.h"
#include "rum_service_helper.h"
#include "rum_config.h"
#include "rum_ssm.h"
#include "rum_ip.h"
#include "rum_task.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */


#define NSURI_UPNP_CompatibleUI (const DOMString)("urn:schemas-upnp-org:remoteui:uilist-1-0")
#define NSURI_UPNP_CompatibleUIResp (const DOMString)("urn:schemas-upnp-org:service:RemoteUI:1")
#define NSURI_UPNP_deviceprofile (const DOMString)("urn:schemas-upnp-org:remoteui:devprofile-1-0")

static const char RUM_SERVICE_DESC_FILE[] = "remote_ui_service.xml";

/* CQ 1257882 : Service name should be according to UPNP */
static const char* RUM_SERVICE_NAME = "RemoteUIServer";
static const char* RUM_GET_COMPATIBLE_UIS_ACTION = "GetCompatibleUIs";
static const char* RUM_GET_COMPATIBLE_UIS_ACTION_RESPONSE = "u:GetCompatibleUIsResponse";

static const uint8_t RUM_DEVICE_VERSION = (uint8_t) 1U;


RUM_DATA  g_remote_ui_data;
static RUM_STATUS RUM_GetUriAddress(RUM_URIList *rum_URIList,uint8_t *numURI);



/*--------------------------------------------
             RUM_HandleCreateService
--------------------------------------------*/
/*!
    \brief
         Call to create the remote ui service.
        Creates the Device
        Creates the service
        Registers callback for GetCompaitbleUis action
        Registers listener for upnp status change
        Enables the device

    \param[in] void
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/

RUM_STATUS RUM_HandleCreateService(void)
{
    RUM_STATUS               status  = RUM_SERVICE_STATUS_NOT_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_HandleStartService"));

    if(SSM_STATUS_OK != SSM_UPNP_Device_CreateEx(SSM_UPNP_DeviceType_RemoteUIServer, &g_remote_ui_data.server_device_handle))
    {
        RUM_DIAG_LOG_ERROR(("Failed to create media device server"));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_CreateService(g_remote_ui_data.server_device_handle,
                                                           RUM_SERVICE_DESC_FILE,
                                                           RUM_SERVICE_NAME,
                                                           RUM_DEVICE_VERSION,
                                                           &g_remote_ui_data.server_service_handle))
    {
        RUM_DIAG_LOG_ERROR(("Failed to create remote UI service."));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceAction_AddAsyncCallback(g_remote_ui_data.server_service_handle,
                                                                             RUM_GET_COMPATIBLE_UIS_ACTION,
                                                                             RUM_SSM_Action_Listener))
    {
        RUM_DIAG_LOG_ERROR(("Failed to register listener for remote UI actions."));
    }/* CQ 1264231 : Removing start service on Init */
    else if(SSM_STATUS_OK != SSM_UPNP_RegisterUPnPListener( &g_remote_ui_data.upnp_listener_handle, RUM_SSM_UPNP_StartStopCallback ))
    {
        RUM_DIAG_LOG_ERROR(("Failed to register to the UPNP listener"));
    }
    else
    {
        RUM_DIAG_LOG_INFO(("UPnP remote UI service configured"));
        status = RUM_SERVICE_STATUS_OK;
    }

    RUM_DIAG_LOG_FN_EXIT((status));
    return status;
}


/*--------------------------------------------
             RUM_HandleDestroyService
--------------------------------------------*/
/*!
    \brief
         Call to Destroy the remote ui service.
        Disable the Device
        Destroy the service
        UnRegisters callback for GetCompaitbleUis action
        UnRegisters listener for upnp status change

    \param[in] void
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/

RUM_STATUS RUM_HandleDestroyService(void)
{
    RUM_STATUS               status  = RUM_SERVICE_STATUS_NOT_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_HandleStopService"));

    if(SSM_STATUS_OK != SSM_UPNP_UnRegisterUPnPListener(g_remote_ui_data.upnp_listener_handle))
    {
        RUM_DIAG_LOG_ERROR(("Failed to unregister to the UPNP listener"));
    }    /* CQ 1264231 : Removing stop service on destroy as start is not done on Init */
    else if(SSM_STATUS_OK != SSM_UPNP_Device_DestroyService(g_remote_ui_data.server_service_handle))
    {
        RUM_DIAG_LOG_ERROR(("Failed to destroy the service"));
    }
    else if(SSM_STATUS_OK != SSM_UPNP_Device_Destroy(g_remote_ui_data.server_device_handle))
    {
        RUM_DIAG_LOG_ERROR(("Failed to destroy remote ui device server"));
    }
    else
    {
        RUM_DIAG_LOG_INFO(("Stop service succeeded"));
        status = RUM_SERVICE_STATUS_OK;
    }


    RUM_DIAG_LOG_FN_EXIT((status));
    return status;
}


/*--------------------------------------------
             RUM_GetUriAddress
--------------------------------------------*/
/*!
    \brief
         Get URI to put into XML

    \param[in] length of buffer
    \param[out] buffer which will have URI
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/

static RUM_STATUS RUM_GetUriAddress(RUM_URIList *rum_URIList,uint8_t *numURI)
{
    RUM_STATUS                   l_status = RUM_SERVICE_STATUS_NOT_OK;

    RUM_IPList pIpList[RUM_MAX_IP_PER_INTERFACE];
    uint32_t *portNum = 0;
    char * ui_app_id = 0;
    RUM_Protocol *ui_proto = 0;
    char * ui_protoName = 0;
    uint8_t numIPReturned = RUM_MAX_IP_PER_INTERFACE;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_GetUriAddress"));

    memset(pIpList, 0 , sizeof(pIpList));
    if ((rum_URIList == NULL) || (numURI == NULL))
    {
        RUM_DIAG_LOG_ERROR(("Invalid Parameter"));
    }
    else
    {
        if (RUM_IP_STATUS_OK != RUM_IPGetDefaultInterfaceIPAddress(pIpList,&numIPReturned))
        {
            RUM_DIAG_LOG_ERROR(("Failed to get  network main connection conf"));
            l_status = RUM_SERVICE_STATUS_NOT_OK;
        }
        else
        {
            l_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_PORT,(void **)&portNum);
            if (l_status == RUM_CONFIG_STATUS_OK)
            {
                l_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_UI_APP_ID,(void **)&ui_app_id);
            }
            if (l_status == RUM_CONFIG_STATUS_OK)
            {
                l_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_UIPROTO,(void **)&ui_proto);
            }
            if (l_status == RUM_CONFIG_STATUS_OK)
            {
                l_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_UIPROTO_NAME,(void **)&ui_protoName);
            }

            if (l_status != RUM_CONFIG_STATUS_OK)
            {
                RUM_DIAG_LOG_ERROR(("Failure getting config values"));
                l_status = RUM_SERVICE_STATUS_NOT_OK;
            }
            else
            {
                int i = 0;
                *numURI = numIPReturned;
                RUM_DIAG_LOG_INFO(("numURI : %d",*numURI));

                for (i = 0;i<numIPReturned;i++)
                {
                    if (pIpList[i].ipType == RUM_IP_TYPE_V4)
                    {
                        /* CQ 1274944 */
                        snprintf(rum_URIList[i].uriValue, MAX_LABEL_URI_FIELD_LEN, (const char*) "%s://%s:%u/%s", ui_protoName,(char *)(pIpList[i].ipAddress), *portNum, (const char*) ui_app_id);
                        RUM_DIAG_LOG_INFO(("URI : %s",rum_URIList[i].uriValue));

                    }
                    else if (pIpList[i].ipType == RUM_IP_TYPE_V6)
                    {
                        snprintf(rum_URIList[i].uriValue, MAX_LABEL_URI_FIELD_LEN,
                                (const char*) "%s://%s:%u/%s",ui_protoName,
                                (char *)(pIpList[i].ipAddress),
                                 *portNum, (const char*) ui_app_id);
                        RUM_DIAG_LOG_INFO(("URI : %s",rum_URIList[i].uriValue));
                    }
                    else
                    {
                        RUM_DIAG_LOG_ERROR(("Invalid IP type"));

                    }
                }
                l_status = RUM_SERVICE_STATUS_OK;
            }
        }
    }

    RUM_DIAG_LOG_FN_EXIT((l_status));
    return l_status;
}



/*--------------------------------------------
             RUM_GetCompatibleUIs
--------------------------------------------*/
/*!
    \brief
         generate response and send for GetCompatibleUIs ation

    \param[in] action_request received over UPnP
    \param[out] action_result XML to be sent over UPnP
    \param[in] cookie   - sent by UPnP. Just send it back
    \param[in] action name
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/
RUM_STATUS RUM_GetCompatibleUIs(SYSTEMUTIL_XML_Node_t action_request,SYSTEMUTIL_XML_Node_t action_result, void* cookie, char *action_name)
{

	int32_t                     l_action_status     = RUM_ERROR_ACTION_FAILED;
	char                        *l_action_name      = (char *)RUM_GET_COMPATIBLE_UIS_ACTION_RESPONSE;
	char                        *l_uilist_element_name = "uilist";
	SYSTEMUTIL_XML_Element_t    l_response_element  = NULL;
	SYSTEMUTIL_XML_Element_t    l_uilist_element  = NULL;
	RUM_STATUS               l_status = RUM_SERVICE_STATUS_NOT_OK;
	SYSTEM_STATUS               l_xml_status = SYSTEMUTIL_STATUS_OK;;
	SYSTEMUTIL_XML_Element_t    l_ui_element  = NULL;
	char  *  l_error_string = NULL;

	RUM_DIAG_LOG_FN_ENTRY(("RUM_RUM_GetCompatibleUIs"));
	if ( (action_request == NULL) ||  (action_result == NULL) ||
	          (cookie == NULL) || (action_name ==NULL))
	{
	        l_status = RUM_SERVICE_STATUS_NOT_OK;
	}
	else
	{
		if (!SYSTEM_STATUS_IS_OK(RUM_Requests_XML_AppendNewChildElementNS(action_result,
		     (const DOMString)l_action_name,

		     (const DOMString)"xmlns:u",
		     NSURI_UPNP_CompatibleUIResp,
		     &l_response_element)))
		{
			RUM_DIAG_LOG_ERROR(("Failed in call to RUM_Requests_XML_AppendNewChildElementNS"));
		}
		/*Parse for InputDeviceProfile protocol info and nothing else. We will support only this as standard says this gets preference over UIFilter*/
		else if (RUM_Requests_XML_CheckAttributesForSupportedProtocol((SYSTEMUTIL_XML_Document_t)action_request->ownerDocument,(const DOMString)NSURI_UPNP_deviceprofile,(const DOMString)"protocol"))
		{
			/*set up XML document for response */
			SYSTEMUTIL_XML_Document_t resp_doc = SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE;
			if (SYSTEMUTIL_STATUS_OK != (l_xml_status = SYSTEMUTIL_XML_Document_createDocument(&resp_doc,(SYSTEMUTIL_CTX_Context)RUM_GetRUMSystemUtilCtx())))
			{
				RUM_DIAG_LOG_ERROR(("ERROR CREATIN DOC\n"));
				if (l_xml_status == SYSTEMUTIL_STATUS_NO_MEMORY)
					l_action_status = RUM_ERROR_NO_MEM;
			}
			else if (!SYSTEM_STATUS_IS_OK(RUM_Requests_XML_AppendNewChildElementNS((SYSTEMUTIL_XML_Node_t)resp_doc,
			                                        (const DOMString)l_uilist_element_name,
			                                        (const DOMString)"xmlns",
			                                        NSURI_UPNP_CompatibleUI,
			                                        &l_uilist_element)))
			{
				RUM_DIAG_LOG_ERROR(("Failed in call to RUM_Requests_XML_AppendNewChildElementNS"));
			}
			else if(!SYSTEM_STATUS_IS_OK(RUM_Requests_XML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t)l_uilist_element,
			                                          (const DOMString)"ui",
			                                          &l_ui_element)))
			{
				RUM_DIAG_LOG_ERROR(("Failed to append child ui node to parent."));
			}
			else
			{
				l_status	 = RUM_AppendElementsToUIListing((SYSTEMUTIL_XML_Node_t)l_uilist_element);
			}

			if (l_status == RUM_SERVICE_STATUS_OK)
			{
				DOMString resultXML = NULL;
				resultXML = SYSTEMUTIL_XML_DocumenttoString(resp_doc,(SYSTEMUTIL_CTX_Context)RUM_GetRUMSystemUtilCtx());
				if (resultXML != NULL)
				{
					if(!SYSTEM_STATUS_IS_OK(RUM_Requests_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_response_element,
													(const DOMString)"UIListing",
													(const DOMString) resultXML)))
					{
						RUM_DIAG_LOG_ERROR(("Failed to append child ui node to parent."));
						l_status = RUM_SERVICE_STATUS_NOT_OK;
					}
					else
					{
						l_action_status = RUM_NO_ERROR;
					}
					/*Free up the resultXML as it is now copied into XMl*/
					SYSTEMUTIL_XML_FreeDOMString(resultXML,(SYSTEMUTIL_CTX_Context)RUM_GetRUMSystemUtilCtx());
				}
				else
				{
					RUM_DIAG_LOG_ERROR(("Failed to convert document to string."));
				}
			}
			else
			{
				RUM_DIAG_LOG_ERROR(("Error in creating XML. Free up document"));
			}
			if (resp_doc != SYSTEMUTIL_XML_DOC_ILLEGAL_VALUE)
			{
				SYSTEMUTIL_XML_Document_free(resp_doc);
			}
		}
		else
		{
			RUM_DIAG_LOG_INFO(("Unsupported protocol .Not an error. Just send blank response back. (Empty string response)"));
			l_status = RUM_SERVICE_STATUS_OK;
			l_action_status = RUM_NO_ERROR;
		}

	}

	/*Notify SSM of action results */
	l_error_string = RUM_GetErrorStringFromErrorCode(l_action_status);
	if(SSM_STATUS_OK != SSM_UPNP_Device_ServiceActionResults( g_remote_ui_data.server_service_handle,
	                  (const char*)action_name,
	                  action_request,
	                  action_result,
	                  &l_action_status,
	                  &l_error_string,
	                  cookie ))
	{
		RUM_DIAG_LOG_ERROR(("Failed notify SSM of action error!"));
		l_status = RUM_SERVICE_STATUS_NOT_OK;
	}

    RUM_DIAG_LOG_FN_EXIT((l_status));
    return l_status;
}


/*--------------------------------------------
             RUM_AppendElementsToUIListing
--------------------------------------------*/
/*!
    \brief
         generate response and send for GetCompatibleUIs ation

    \param[in] pointer to node for ui listing under hich xml tags are added
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/

RUM_STATUS RUM_AppendElementsToUIListing(SYSTEMUTIL_XML_Node_t l_ui_element)
{
	char *uiID = 0;
	char *uiName = 0;
	char *uiDesc = 0;
	char *uiProtoName = 0;
	uint8_t numURI = 0;
	SYSTEMUTIL_XML_Element_t    l_protocol_element  = NULL;
	RUM_STATUS l_status = RUM_SERVICE_STATUS_NOT_OK;
	RUM_STATUS l_config_status = RUM_SERVICE_STATUS_NOT_OK;
	RUM_URIList                 rum_URIList[RUM_MAX_IP_PER_INTERFACE] = {{0}};

	RUM_DIAG_LOG_FN_ENTRY(("RUM_AppendElementsToUIListing"));
	l_config_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_UIID,(void **) &uiID);
	if (l_config_status != RUM_CONFIG_STATUS_OK)
	{
		RUM_DIAG_LOG_ERROR(("Unable to get config value UIID"));
	}
	l_config_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_UINAME,(void **) &uiName);
	if (l_config_status != RUM_CONFIG_STATUS_OK)
	{
		RUM_DIAG_LOG_ERROR(("Unable to get config value UIName"));
	}
	l_config_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_UIDESC,(void **) &uiDesc);
	if (l_config_status != RUM_CONFIG_STATUS_OK)
	{
		RUM_DIAG_LOG_ERROR(("Unable to get config value UIDesc"));
	}
	l_config_status = RUM_ConfigGetValue(RUM_CONFIG_TYPE_UIPROTO_NAME,(void **) &uiProtoName);
	if (l_config_status != RUM_CONFIG_STATUS_OK)
	{
		RUM_DIAG_LOG_ERROR(("Unable to get config value UIProto"));
	}

	if (l_config_status == RUM_CONFIG_STATUS_OK)
	{
		if(!SYSTEM_STATUS_IS_OK(RUM_Requests_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_ui_element,
																	 (const DOMString)"uiID",
																	 (const DOMString)uiID )))
		{
			RUM_DIAG_LOG_ERROR(("Failed in call to RUM_Requests_XML_AppendChildElementAndTextNode"));
		}
		else if(!SYSTEM_STATUS_IS_OK(RUM_Requests_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_ui_element,
										  (const DOMString)"name",
										  (const DOMString)uiName)))
		{
			RUM_DIAG_LOG_ERROR(("Failed in call to RUM_Requests_XML_AppendChildElementAndTextNode"));
		}
		else if(!SYSTEM_STATUS_IS_OK(RUM_Requests_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_ui_element,
										  (const DOMString)"description",
										  (const DOMString)uiDesc)))
		{
			RUM_DIAG_LOG_ERROR(("Failed in call to RUM_Requests_XML_AppendChildElementAndTextNode"));
		}
		else if(!SYSTEM_STATUS_IS_OK(RUM_Requests_XML_AppendNewChildElement((SYSTEMUTIL_XML_Node_t)l_ui_element,
																  (const DOMString)"protocol",
																  &l_protocol_element)))
		{
			RUM_DIAG_LOG_ERROR(("Failed to append child ui node to parent."));
		}
		else if(!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_XML_Element_setAttributeNS(l_protocol_element,
				   (const DOMString)("http://www.w3.org/2000/xmlns/"),
				   (const DOMString)"shortName",
				   (const DOMString)uiProtoName)))
		{
			RUM_DIAG_LOG_ERROR(("Failed to append setAttributeNS to protocol element"));
		}
		else
		{
			int uriCount = 0;
			if(!SYSTEM_STATUS_IS_OK(RUM_GetUriAddress(rum_URIList, &numURI)))
			{
				RUM_DIAG_LOG_ERROR(("Failed get the URI address"));
			}
			for (uriCount = 0; uriCount < numURI; uriCount++)
			{
				if(!SYSTEM_STATUS_IS_OK(RUM_Requests_XML_AppendChildElementAndTextNode((SYSTEMUTIL_XML_Node_t)l_protocol_element,
														  (const DOMString)"uri",
														  (const DOMString)rum_URIList[uriCount].uriValue)))
				{
					RUM_DIAG_LOG_ERROR(("Failed in call to RUM_Requests_XML_AppendChildElementAndTextNode"));
					break;
				}
				else
				{
					l_status = RUM_SERVICE_STATUS_OK;
				}
			}
		}
	}
	else
	{
		l_status = RUM_SERVICE_STATUS_NOT_OK;
	}
	RUM_DIAG_LOG_FN_EXIT((l_status));

	return l_status;
}



/*--------------------------------------------
			 RUM_GetErrorStringFromErrorCode
--------------------------------------------*/
/*!
	\brief
		 Get error string from error code
	\param[in] 	error_code
	\return 		char *   error string returned
*/
char* RUM_GetErrorStringFromErrorCode(const int32_t error_code)
{
	char *rval = "UNKNOWN";

	RUM_DIAG_LOG_FN_ENTRY(("RUM_GetErrorStringFromErrorCode"));
	switch(error_code)
	{
		case RUM_NO_ERROR:
			rval = "SUCCESS";
			break;
		case RUM_ERROR_ACTION_FAILED:
			rval = "Action Failed";
			break;
		case RUM_ERROR_NO_MEM:
			rval = "Out Of Memory";
			break;
		default:
			break;
	}
	RUM_DIAG_LOG_FN_EXIT((0));
	return rval;
}
/*--------------------------------------------
             RUM_UPNP_UpdateStatus
--------------------------------------------*/
/*!
    \brief
         perform action based on upnp status

    \param[in] upnp_flag set/not set
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/
RUM_STATUS RUM_UPNP_UpdateStatus(bool upnp_flag)
{
    RUM_STATUS ret_status = RUM_SERVICE_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_SSM_UPNP_UpdateStatus"));

    /* CQ 1296894 : Store the UPNP state in cache */
    g_remote_ui_data.upnp_ready = upnp_flag;

    if (upnp_flag)
    {
        /* The protocl shall be started only if the RUI device is enabled */
        if (g_remote_ui_data.device_enabled == true)
        {
            ret_status = RUM_HandleStartProtocol();
        }
    }
    else
    {
        ret_status = RUM_HandleStopProtocol();
    }

    if (ret_status != RUM_PROTOCOL_STATUS_OK)
    {
        ret_status = RUM_SERVICE_STATUS_NOT_OK;
        RUM_DIAG_LOG_ERROR(("Handling start/stop protocol fails for upnp_flag %d",(uint32_t)upnp_flag));
    }
    else
    {
        ret_status = RUM_SERVICE_STATUS_OK;
    }

    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}


/*--------------------------------------------
             RUM_ServiceSetWriteFD
--------------------------------------------*/
/*!
    \brief
         used to set fd for fifo writes at init time. Later get will be called to retrieve this fifo name

    \param[in] wr_fd  fifo fd
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/
RUM_STATUS RUM_ServiceSetWriteFD(int32_t wr_fd)
{
    RUM_STATUS ret_status = RUM_SERVICE_STATUS_OK;
    g_remote_ui_data.write_fd = wr_fd;
    return ret_status;
}

/*--------------------------------------------
             RUM_ServiceGetWriteFD
--------------------------------------------*/
/*!
    \brief
         RUM_ServiceGetWriteFD will be called to retrieve this fifo name

    \param[in/out] wr_fd  fifo fd
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/
RUM_STATUS RUM_ServiceGetWriteFD(int32_t *wr_fd)
{
    RUM_STATUS ret_status = RUM_SERVICE_STATUS_NOT_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_ServiceGetWriteFD"));
    if (wr_fd != NULL)
    {
        *wr_fd = g_remote_ui_data.write_fd ;
        if (*wr_fd != 0)
        {
            ret_status = RUM_SERVICE_STATUS_OK;
        }
        else
        {
            ret_status = RUM_SERVICE_STATUS_NOT_OK;
        }
    }
    else
    {
        ret_status = RUM_SERVICE_STATUS_NOT_OK;
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));
    return ret_status;
}

RUM_STATUS RUM_GetServiceHandle(SSM_UPNP_ServiceHdl *servHandle)
{
    RUM_STATUS ret_status = RUM_SERVICE_STATUS_NOT_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_GetServiceHandle"));

    if (servHandle != NULL)
    {
        *servHandle = g_remote_ui_data.server_service_handle;
        if (*servHandle != SSM_UPNP_SERVICE_HDL_INVALID)
        {
            ret_status = RUM_SERVICE_STATUS_OK;
            RUM_DIAG_LOG_INFO(("RUM_GetServiceHandle  *servHandle %d",(SSM_UPNP_ServiceHdl)g_remote_ui_data.server_service_handle));
        }
        else
        {
            ret_status = RUM_SERVICE_STATUS_NOT_OK;
        }
    }
    else
    {
        ret_status = RUM_SERVICE_STATUS_NOT_OK;
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));

    return ret_status;
}

RUM_STATUS RUM_GetListenerHandle(SSM_UPNP_ListenerHdl *listHandle)
{
    RUM_STATUS ret_status = RUM_SERVICE_STATUS_OK;
    RUM_DIAG_LOG_FN_ENTRY(("RUM_GetListenerHandle"));

    if (listHandle != NULL)
    {
        *listHandle = g_remote_ui_data.upnp_listener_handle;
        if (*listHandle != SSM_UPNP_LISTENER_HDL_INVALID)
        {
            ret_status = RUM_SERVICE_STATUS_OK;
            RUM_DIAG_LOG_INFO(("RUM_GetListenerHandle  *listHandle %d",(SSM_UPNP_ListenerHdl)g_remote_ui_data.upnp_listener_handle));
        }
        else
        {
            ret_status = RUM_SERVICE_STATUS_NOT_OK;
        }
    }
    else
    {
        ret_status = RUM_SERVICE_STATUS_NOT_OK;
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));

    return ret_status;
}

/*--------------------------------------------
             RUM_StartService
--------------------------------------------*/
/*! CQ 1257882
    \brief
         RUM_StartService starts the RUI service by enabling the device

    \param None
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/
RUM_STATUS RUM_StartService(void)
{
    RUM_STATUS ret_status = RUM_SERVICE_STATUS_OK;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_StartService"));

    if (g_remote_ui_data.device_enabled == false)
    {
        if (SSM_STATUS_OK != SSM_UPNP_Device_Enable(
                             g_remote_ui_data.server_device_handle,
                             SSM_UPNP_DEFAULT_EXPIRY_TIME ))
        {
            RUM_DIAG_LOG_ERROR(("SSM_UPNP_Device_Enable failed !!!"));

            ret_status = RUM_SERVICE_STATUS_NOT_OK;
        }
        else
        {
            g_remote_ui_data.device_enabled = true;
        }
    }
    RUM_DIAG_LOG_FN_EXIT((ret_status));

    return ret_status;
}

/*--------------------------------------------
             RUM_SopService
--------------------------------------------*/
/*! CQ 1257882
    \brief
         RUM_StartService stops the RUI service by disabling the device

    \param None
    \return RUM_SERVICE_STATUS_OK / RUM_SERVICE_STATUS_NOT_OK
*/

RUM_STATUS RUM_StopService(void)
{
    RUM_STATUS ret_status = RUM_SERVICE_STATUS_OK;

    RUM_DIAG_LOG_FN_ENTRY(("RUM_StopService"));

    if (g_remote_ui_data.device_enabled == true)
    {
        if (SSM_STATUS_OK != SSM_UPNP_Device_Disable(
                             g_remote_ui_data.server_device_handle))
        {
            RUM_DIAG_LOG_ERROR(("SSM_UPNP_Device_Disable failed !!!"));

            ret_status = RUM_SERVICE_STATUS_NOT_OK;
        }
        else
        {
            g_remote_ui_data.device_enabled = false;
        }
    }

    RUM_DIAG_LOG_FN_EXIT((ret_status));

    return ret_status;
}

/*Below code is for test purpose only. This will be enabled when we build code from pccompile for unit test*/
#ifdef TEST_RUM_SERVICE
void TEST_RUM_ServiceHandle(SSM_UPNP_ServiceHdl sHndl)
{
    g_remote_ui_data.server_service_handle = sHndl;
}


void TEST_RUM_ListenerHandle(SSM_UPNP_DeviceHdl sHndl)
{
    g_remote_ui_data.upnp_listener_handle = sHndl;
}

RUM_STATUS TEST_RUM_GetURI(RUM_URIList *rumURIList, uint8_t *numURI)
{
    return RUM_GetUriAddress(rumURIList,numURI);
}
#endif
