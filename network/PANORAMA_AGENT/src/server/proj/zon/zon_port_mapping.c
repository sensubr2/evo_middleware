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
#include "wanip.h"
#include "zon_port_mapping.h"
#include "mt_cwmp.h"
#include "mt_cwmp_params_management_server.h"
#include "mt_req_server.h"
#include "pan_common.h"
#include "pan_mt.h"

#define MAX_IP_STR_LEN 60
#define MAX_URL_STR_LEN 100

static char currentUrl[MAX_URL_STR_LEN] = "";

static int pan_wanip_session_listener(WANIP_InboundSession_t *session, void *ctx);
static void pan_update_current_url(void* data);

WANIP_Listener_t wanip_listener = {pan_wanip_session_listener, NULL};

/*initialize the session handler struct with 0 port. Protocol is always TCP*/
static struct wanip_session_handler_tag{
    in_port_t port;
    WANIP_Protocol_t protocol;
} wanip_session_handler = {0, IPPROTO_TCP};

static void zon_port_mapping_handler_httpServerOpened(int port);
static const char* zon_port_mapping_handler_getUrl(void);
static void zon_port_mapping_handler_httpServerClosed(void);

static mt_req_server_port_mapping_handler_t zon_port_mapping_handler = {
	zon_port_mapping_handler_getUrl,
	zon_port_mapping_handler_httpServerOpened,
	zon_port_mapping_handler_httpServerClosed
};


/*************************************************************************************/
/*INIT ZON PORT MAPPING*/
/*************************************************************************************/
void ZON_PORT_MAPPING_Init(void)
{
    int ret = 0;
    PANOS_DECLARE_FUNCTION("ZON_PORT_MAPPING_Init");
    ret = WANIP_Init();
    if (ret < 0)
    {
        PANOS_LOG_ERROR("Error occured during WANIP initialization, ret: %d", ret);
    }
    else
    {
        mt_req_server_register_port_mapping_handler(&zon_port_mapping_handler);
        PANOS_LOG_INFO("WANIP Initialized successfully");
    }
    return;
}


/***********************************************************************************/
/*update the session handler struct with the given internal port and 
call WANIP open session to create a session and be notified of the external port*/
/***********************************************************************************/

static void zon_port_mapping_handler_httpServerOpened(int port)
{
    int ret = 0;
    wanip_session_handler.port = (in_port_t)port;
    WANIP_InboundSessionType_t sessionType = WANIP_INBOUND_SESSION_TYPE_AUTO;
    const char* description = "panorama_agent_pm";

    PANOS_DECLARE_FUNCTION("zon_port_mapping_handler_httpServerOpened");
    PANOS_LOG_INFO("Calling for listener registration with port %d", wanip_session_handler.port);    
    ret = WANIP_OpenInboundSession(wanip_session_handler.port, wanip_session_handler.protocol, sessionType, description, &wanip_listener);
    /*ret different then 0 indicates failure*/
    if (ret != 0)
    {
        PANOS_LOG_WARN("WANIP_OpenSession failed with ret value %d", ret);
    }
    else
    {
        PANOS_LOG_INFO("WANIP open session called with port = %d", wanip_session_handler.port);
    }

    return;
}


/***********************************************************************************/
/*called when WANIP successfully adds session in the gateway*/
/*currently the session pointer is not saved - no use for it later - */
/*WANIP session is identified with port*/
/***********************************************************************************/
static int pan_wanip_session_listener(WANIP_InboundSession_t *session, void *ctx)
{
    const char* retStr;
    char ipStr[MAX_IP_STR_LEN];
    int ret = 0;
    SYSTEM_STATUS stat = PAN_STATUS_OK;
    PANOS_DECLARE_FUNCTION("pan_wanip_session_listener");

    if (session != NULL)
    {
        /*this function implementation checks family*/
        retStr = ipvx_addr_ntoa(&(session->public_addr), ipStr);
        if (!retStr)
        {
            /*conversion of ip failed*/
            PANOS_LOG_INFO("Unknown address family %d", session->public_addr.family);
        }
        else
        {
            snprintf(currentUrl, sizeof(currentUrl), "http://%s:%u/%s", ipStr, session->public_port, mt_random_cgi_path_get());
            PANOS_LOG_INFO("new CNR URL: %s", currentUrl);
            stat = PAN_MT_CallByRef(pan_update_current_url, NULL);
            E(stat);
            ret = 1;
        }
    }
    else
    {
        PANOS_LOG_INFO("Invalid parameter for WANIP session");
    }
E_EXIT:
    return ret;
}

/***********************************************************************************/
/***********************************************************************************/

static void pan_update_current_url(void* data)
{
     mt_cwmp_param_management_server_url_update(currentUrl);
     return;
}

/***********************************************************************************/
/***********************************************************************************/

static const char* zon_port_mapping_handler_getUrl(void)
{
    PANOS_DECLARE_FUNCTION("zon_port_mapping_handler_getUrl");
    PANOS_LOG_INFO("zon_getURL currentURL=%s", currentUrl);
    return PANOS_StrDup(currentUrl);
}

/***********************************************************************************/
/***********************************************************************************/
static void zon_port_mapping_handler_httpServerClosed(void)
{
    int ret = 0;
    PANOS_DECLARE_FUNCTION("zon_port_mapping_handler_httpServerClosed");
    ret = WANIP_CloseInboundSession(wanip_session_handler.port, wanip_session_handler.protocol); 
    if (ret != 0)
    {
        PANOS_LOG_WARN("WANIP_CloseSession failed with ret value %d", ret);
    }
    else
    {
        PANOS_LOG_INFO("Closing port mapping session port: %d", wanip_session_handler.port);
    }
    wanip_session_handler.port = 0;
}

/***********************************************************************************/
/***********************************************************************************/

void ZON_PORT_MAPPING_Term()
{
    PANOS_DECLARE_FUNCTION("ZON_PORT_MAPPING_Term");
    zon_port_mapping_handler_httpServerClosed();
    PANOS_LOG_INFO("Terminating zon port mapping");
    
    zon_port_mapping_handler_httpServerClosed();

    WANIP_Term();

    return;

}

/***********************************************************************************/
/***********************************************************************************/



    
    

