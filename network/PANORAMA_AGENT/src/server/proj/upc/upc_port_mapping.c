/*
  Copyright (c) NDS Limited 2009

  P R O P R I E T A R Y & C O N F I D E N T I A L

  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
*/

#include <string.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include "ncm.h"
#include "ncm_session.h"
#include "ncm_portmapping.h"
#include "mt_req_server.h"
#include "pan_common.h"
#include "pan_mt.h"
#include "upc_port_mapping.h"
#include "mt_cwmp.h"
#include "mt_cwmp_params_management_server.h"

/* *********************************************************** */
/* Definitions */

static const char* upc_port_mapping_handler_getUrl(void);
static void upc_port_mapping_handler_httpServerOpened(int port);
static void upc_port_mapping_handler_httpServerClosed(void);
static void pan_ncm_session_listener(
	NCM_SESSION_Handle_t		  sHandle,
	NCM_SESSION_Event_t		 * sEvents,
	void						* sUserContext);
static void pm_added(void *data);

static mt_req_server_port_mapping_handler_t upc_port_mapping_handler = {
	upc_port_mapping_handler_getUrl,
	upc_port_mapping_handler_httpServerOpened,
	upc_port_mapping_handler_httpServerClosed
};

static char currentUrl[100] = "";
static NCM_SESSION_Handle_t ncmSession = NCM_SESSION_ILLEGAL_HANDLE;
static NCM_PortMapping_Handle_t ncmPMHandle = NCM_PORTMAPPING_INVALID_HANDLE;

/* *********************************************************** */
/* Private */

static const char* upc_port_mapping_handler_getUrl(void){
    PANOS_DECLARE_FUNCTION("upc_port_mapping_handler_getUrl");
    PANOS_LOG_INFO("ret=%s", currentUrl);
	return PANOS_StrDup(currentUrl);
}

static void upc_port_mapping_handler_httpServerOpened(int port){
	SYSTEM_STATUS st = PAN_STATUS_OK;
    NCM_PortMapping_t pm;
    struct sockaddr_storage addrany;

    PANOS_DECLARE_FUNCTION("upc_port_mapping_handler_httpServerOpened");
    
    if(NCM_PORTMAPPING_INVALID_HANDLE != ncmPMHandle)
    {
        PANOS_LOG_INFO("port mapping already configured ncmPMHandle=0x%x", ncmPMHandle);
    }
    else
    {

        /* using IPv4 INADDR_ANY arbitrarily */
        addrany.ss_family = AF_INET;
        ((struct sockaddr_in*)&addrany)->sin_addr.s_addr = INADDR_ANY;

        memset(&pm, 0, sizeof(pm));
        pm.externalAddress = addrany;
        pm.remoteHost = addrany;
        pm.internalClient = addrany;
        pm.leaseDuration = NCM_PORTMAPPING_LEASE_DURATION_INFINITE;
        pm.protocol = NCM_PROTOCOL_TCP;
        /* Current requirements do not include STB-ID in the description */
        snprintf((void*)pm.description, NCM_PORTMAPPING_DESCR_SIZE, "%s","0::Panorama:1");
        pm.internalPort = (NCM_Port_t)port;

        PANOS_LOG_INFO("calling NCM_PORTMAPPING_AddEntry");
        st = NCM_PORTMAPPING_AddEntry(ncmSession, &pm, &ncmPMHandle); E(st);
        PANOS_LOG_INFO("port mapping configured internalPort=%d ncmPMHandle=0x%x", port, ncmPMHandle);
	}

E_EXIT:
	return;
}

static void upc_port_mapping_handler_httpServerClosed(void){
    PANOS_DECLARE_FUNCTION("upc_port_mapping_handler_httpServerClosed");
    if(NCM_PORTMAPPING_INVALID_HANDLE != ncmPMHandle){
        PANOS_LOG_INFO("calling NCM_PORTMAPPING_DeleteEntryByHandle ncmPMHandle=0x%x", ncmPMHandle);
        (void)NCM_PORTMAPPING_DeleteEntryByHandle(ncmSession, ncmPMHandle);
        ncmPMHandle = NCM_PORTMAPPING_INVALID_HANDLE;
    }
}

static void pan_ncm_session_listener(
	NCM_SESSION_Handle_t		  sHandle,
	NCM_SESSION_Event_t	 * sEvents,
	void						  * sUserContext)
{
	SYSTEM_STATUS st = PAN_STATUS_OK;
    static struct ncm_session_handler_tag{
        NCM_SESSION_EventType_t ev;
        const char* str;
        PAN_MT_CB cb;
    } ncm_session_handler[] = {
        {NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED, "pm_added", pm_added}
    };
    uint32_t idx;

    PANOS_DECLARE_FUNCTION("pan_ncm_session_listener");

    for(idx = 0U ; idx < ARRAY_SIZE(ncm_session_handler) ; ++idx){
        if(sEvents->events == ncm_session_handler[idx].ev){
            PANOS_LOG_INFO("event: %s", ncm_session_handler[idx].str);
            st = PAN_MT_CallByRef(ncm_session_handler[idx].cb, NULL); E(st);
            break;
        }
    }

    if(idx >= ARRAY_SIZE(ncm_session_handler)){
        PANOS_LOG_INFO("unhandled event: %u", sEvents->events);
    }

E_EXIT:
	return;
}

static void pm_added(void *data)
{
	SYSTEM_STATUS st = PAN_STATUS_OK;
	NCM_PortMapping_t	  portMapping;
    char ipStr[60];
		
    PANOS_DECLARE_FUNCTION("pm_added");

    if(NCM_PORTMAPPING_INVALID_HANDLE != ncmPMHandle)
    {
		PANOS_LOG_INFO("NCM_PortMapping_GetEntryByHandle");
        st = NCM_PORTMAPPING_GetEntryByHandle(ncmSession, ncmPMHandle, &portMapping); E(st);

		switch(portMapping.externalAddress.ss_family)
		{
            case AF_INET:
                    inet_ntop(AF_INET, &(((struct sockaddr_in *)&portMapping.externalAddress)->sin_addr),
                              ipStr, sizeof(ipStr));
                break;                
            case AF_INET6:
                    inet_ntop(AF_INET6, &(((struct sockaddr_in6 *)&portMapping.externalAddress)->sin6_addr),
                              ipStr, sizeof(ipStr));
                break;                
            default:
                    PANOS_LOG_ERROR("unknown ss_family=%d", portMapping.externalAddress.ss_family);
                E_GO;
                break;
		}
		snprintf(currentUrl, sizeof(currentUrl), "http://%s:%u/%s", ipStr, portMapping.externalPort, mt_random_cgi_path_get());
		PANOS_LOG_INFO("new CNR URL: %s", currentUrl);
		mt_cwmp_param_management_server_url_update(currentUrl);
	}

E_EXIT:
    return;
}

/* *********************************************************** */
/* Public */

void UPC_PORT_MAPPING_Init(void)
{
	SYSTEM_STATUS st = PAN_STATUS_OK;
    PANOS_DECLARE_FUNCTION("UPC_PORT_MAPPING_Init");
	currentUrl[0] = '\0';
    ncmSession = NCM_SESSION_ILLEGAL_HANDLE;
    ncmPMHandle = NCM_PORTMAPPING_INVALID_HANDLE;
    PANOS_LOG_INFO("NCM_Init");
	st = NCM_Init(); E(st);
    PANOS_LOG_INFO("NCM_SESSION_CreateSession");
	st = NCM_SESSION_CreateSession(&ncmSession, pan_ncm_session_listener, NULL); E(st);
	mt_req_server_register_port_mapping_handler(&upc_port_mapping_handler);
E_EXIT:
	return;
}

void UPC_PORT_MAPPING_Term(void){
    PANOS_DECLARE_FUNCTION("UPC_PORT_MAPPING_Term");
	if(NCM_SESSION_ILLEGAL_HANDLE != ncmSession){
        /* just in case */
        upc_port_mapping_handler_httpServerClosed();

        PANOS_LOG_INFO("NCM_SESSION_DestroySession(sess=%u)", ncmSession);
		(void)NCM_SESSION_DestroySession( ncmSession );
		ncmSession = NCM_SESSION_ILLEGAL_HANDLE;
        PANOS_LOG_INFO("NCM_Term");
		(void)NCM_Term();
	}
}

