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

/* ms_fusion_network.cpp
 * Author: Dafna Kidron
 * Date :  17-February-2013
 *
 * This source file implements a wrapper for the methods outlined in msm_network.h:
 * If MS_STREAM_EXPORT_FUSION is defined - it calls MS_EXPORT to handle.
 * Otherwise - it calls MS_FUSION to handle.
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include <cstdlib>

#include "item.hpp"
#include "ms_fusion.hpp"

#define MAX_NETWORK_CLIENTS	10

using namespace MSCPP;

extern "C" {
#include "msm_network.h" /* Note: ms_export_imp implements the API defined in msm_network.h */
#include "ms_xdebug.h"
#include "ms_export_internal.h"




/*****************************************************************************\
  \Variables
\*****************************************************************************/
static MSM_NETWORK_NEW_CLIENT_LISTENER g_msm_network_listener = 
    (MSM_NETWORK_NEW_CLIENT_LISTENER)XNULL;

static MSM_NETWORK_NEW_CLIENT_LISTENER g_msm_sideloading_listener = 
    (MSM_NETWORK_NEW_CLIENT_LISTENER)XNULL;

typedef struct _NEWTORK_CLIENT_PARAMS
{
	MS_HTTP_REQUEST_TYPE		request_type;
	HTTPSERVER_API_Connection_t conn;
	void*						cookie;
}NEWTORK_CLIENT_PARAMS;


static NEWTORK_CLIENT_PARAMS network_clients[MAX_NETWORK_CLIENTS];
static void store_network_client_params(HTTPSERVER_API_Connection_t conn, void * cookie, MS_HTTP_REQUEST_TYPE request_type);
static NEWTORK_CLIENT_PARAMS* get_network_client_by_params(HTTPSERVER_API_Connection_t conn, void * cookie);


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* XDEBUG file id - for filtering of debug output for this source file */
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_MS_FUSION_NETWORK_API_FILE_ID, "MS_FUSION_NETWORK_API");

/*****************************************************************************\
  \Static Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
SYSTEM_STATUS MSM_NETWORK_Init(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_NETWORK_Init");
    SYSTEM_STATUS status = MSM_NETWORK_STATUS_ERROR;
    int i=0;

    memset(network_clients, 0, sizeof(network_clients));
    for(i=0; i<MAX_NETWORK_CLIENTS; i++)
    {
        network_clients[i].request_type = E_MS_REQUEST_TYPE_INVALID;
    }
    /* avoid compilation warning on no use for xdebug_exit_point label */
    XERR_GO(MSM_NETWORK_STATUS_ERROR == status); 

#ifdef MS_STREAM_EXPORT_FUSION
    status = MS_EXPORT_MsmNetworkInit();
    XERR_GO(SYSTEM_STATUS_IS_OK(status));
#endif
    
#ifdef ENABLE_STREAM_TO_NETWORK
    status = MS_FUSION::MsmNetworkInit();
    XERR_GO(SYSTEM_STATUS_IS_OK(status));
#endif
    
XDEBUG_EXIT_POINT:
    return status;
}

SYSTEM_STATUS MSM_NETWORK_Term(void)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_NETWORK_Term");
    SYSTEM_STATUS status = MSM_NETWORK_STATUS_ERROR;

    /* avoid compilation warning on no use for xdebug_exit_point label */
    XERR_GO(MSM_NETWORK_STATUS_ERROR == status); 
    
#ifdef MS_STREAM_EXPORT_FUSION
    status = MS_EXPORT_MsmNetworkTerm();
    XERR_GO(SYSTEM_STATUS_IS_OK(status));
#endif
    
#ifdef ENABLE_STREAM_TO_NETWORK
    status = MS_FUSION::MsmNetworkTerm();
    XERR_GO(SYSTEM_STATUS_IS_OK(status));
#endif
    
XDEBUG_EXIT_POINT:
    return status;
}

SYSTEM_STATUS MSM_NETWORK_RegisterNewClientListener(
	MSM_NETWORK_NEW_CLIENT_LISTENER listener)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_NETWORK_RegisterNewClientListener");
    SYSTEM_STATUS status = MSM_NETWORK_STATUS_ERROR;
    /* if there already is a listener then return an error without registering the new listener */
    XERR_GO(g_msm_network_listener == (MSM_NETWORK_NEW_CLIENT_LISTENER)XNULL);

    g_msm_network_listener = listener;
    status = MSM_NETWORK_STATUS_OK;
    XDEBUG_EXIT_POINT:
    return status;
}

SYSTEM_STATUS MSM_NETWORK_UnRegisterNewClientListener(void)
{
	g_msm_network_listener = (MSM_NETWORK_NEW_CLIENT_LISTENER)XNULL;
    return MSM_NETWORK_STATUS_OK;
}

SYSTEM_STATUS MSM_NETWORK_RegisterNewTransferListener(
	MSM_NETWORK_NEW_CLIENT_LISTENER listener)
{
    XDEBUG_DEFINE_FUNC_INFO("MSM_NETWORK_RegisterNewTransferListener");

#ifdef ENABLE_SIDELOADING
    SYSTEM_STATUS status = MSM_NETWORK_STATUS_ERROR;

    /* if there already is a listener then return an error without registering the new listener */
    XERR_GO(g_msm_sideloading_listener == (MSM_NETWORK_NEW_CLIENT_LISTENER)XNULL);

    g_msm_sideloading_listener = listener;
    status = MSM_NETWORK_STATUS_OK;
XDEBUG_EXIT_POINT:
    return status;
#else
    return MSM_NETWORK_STATUS_NOT_SUPPORTED;
#endif
}

SYSTEM_STATUS MSM_NETWORK_UnRegisterNewTransferListener(void)
{
    g_msm_sideloading_listener = (MSM_NETWORK_NEW_CLIENT_LISTENER)XNULL;
    return MSM_NETWORK_STATUS_OK;
}

SYSTEM_STATUS MSM_NETWORK_NotifiyStatus(
	HTTPSERVER_API_Connection_t conn,
	void * cookie,
	SYSTEM_STATUS status)
{
	XDEBUG_DEFINE_FUNC_INFO("MSM_NETWORK_NotifiyStatus");
    NEWTORK_CLIENT_PARAMS *p_client_params=NULL;	
	SYSTEM_STATUS return_status = MSM_NETWORK_STATUS_ERROR; 

	p_client_params = get_network_client_by_params(conn, cookie);
	
	if(p_client_params)
	{ /* i.e. == E_MS_REQUEST_TYPE_non_DLNA*/
		XDEBUG_ASSERT(p_client_params->request_type == E_MS_REQUEST_TYPE_NON_DLNA);

		/* reset client params, as it's not going to be used anymore */
		p_client_params->request_type = E_MS_REQUEST_TYPE_INVALID;
#ifdef MS_STREAM_EXPORT_FUSION
	    return_status = MS_EXPORT_NotifyStatus(conn, cookie, status);
#endif
	}
	else
 	{ /* i.e. == E_MS_REQUEST_TYPE_DLNA*/
#ifdef ENABLE_STREAM_TO_NETWORK
		return_status = MS_FUSION::NotifyStatus(conn, cookie, status);
#endif
	}

    return return_status;
}

void MSM_NETWORK_NotifyNewConnection(HTTPSERVER_API_Connection_t conn, void * cookie, MS_HTTP_REQUEST_TYPE request_type)
{
	XDEBUG_DEFINE_FUNC_INFO("MSM_NETWORK_NotifyNewConnection");
    MSM_NETWORK_NEW_CLIENT_LISTENER listener = NULL;
	XBOOL store_client_params = XFALSE;

	XDEBUG_TRACE1_1("notify client for request_type=%d", request_type);
    switch (request_type)
    {
        case E_MS_REQUEST_TYPE_DLNA:
            listener = g_msm_network_listener;
            break;    
        case E_MS_REQUEST_TYPE_NON_DLNA:
            store_client_params = XTRUE;
            listener = g_msm_network_listener;
            break;    
        case E_MS_REQUEST_TYPE_SIDELOADING:
            /* For sideloading we shouldn't receive a status notification, */
            /* so don't need to store client params */
            listener = g_msm_sideloading_listener;
            break;    
        default:
    		XDEBUG_ERR1_1("unhandled request_type=%d", request_type);
            break;
    }    
    if (listener)
    {
    	if(store_client_params)
    	{
    	    store_network_client_params(conn, cookie, request_type);
    	}
    	listener(conn, cookie);
    }
	else
	{
		XDEBUG_TRACE1_0("-MS_API- client isn't registered for "
		                "new client notification");	
	}
}

static void store_network_client_params(HTTPSERVER_API_Connection_t conn, void * cookie, MS_HTTP_REQUEST_TYPE request_type)
{
	XDEBUG_DEFINE_FUNC_INFO("store_network_client_params");

	int i=0;
	XBOOL params_saved = XFALSE;

	for(i=0; i<MAX_NETWORK_CLIENTS; i++)
	{
		if(network_clients[i].request_type == E_MS_REQUEST_TYPE_INVALID)
		{
			/* empty slot, save params */
			network_clients[i].conn = conn;
			network_clients[i].cookie = cookie;
			network_clients[i].request_type = request_type;

			params_saved = XTRUE;
			break;
		}
	}

	if(params_saved == XFALSE)
	{
		XDEBUG_ERR1_3("network client params conn=%#x, cookie=%#x, request_type=%d will not be saved, NO EMPTY ENTRY", conn, cookie, request_type);
	}
}

static NEWTORK_CLIENT_PARAMS* get_network_client_by_params(HTTPSERVER_API_Connection_t conn, void * cookie)
{
	XDEBUG_DEFINE_FUNC_INFO("get_network_client_by_params");
	NEWTORK_CLIENT_PARAMS *p_client_params=NULL;
	int i=0;
	
	for(i=0; i<MAX_NETWORK_CLIENTS; i++)
	{
		if(		(network_clients[i].request_type != E_MS_REQUEST_TYPE_INVALID)
			&&	(network_clients[i].conn == conn)
			&&	(network_clients[i].cookie == cookie))
		{
			p_client_params = &(network_clients[i]);
			break;
		}
	}

	if(p_client_params == NULL)
	{
		XDEBUG_TRACE1_2("network client has not been found for the following params: conn=%#x, cookie=%#x", conn, cookie);
	}

	return p_client_params;
}

} // extern "C"
