/*
Copyright (c) NDS Limited 2006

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
#include "rnc_mt.h"
#include "rnc_cfg_common.h"
#include "rnc_cfg.h"
#include "rnc_network_mngr.h"
#define BG_TRACE false
#include "rnc_err.h"
#include "ncm.h"
#include "ncm_session.h"
#include "ncm_interface.h"
#include "ncm_portmapping.h"
#include "rnc_utils.h"

#define RNC_MSGSRC_NCM_MAX_INTERFACES (10u)
#define RNC_MSGSRC_NCM_MAX_ADDRESSES (10u)

static NCM_SESSION_Handle_t                sessionHandle;
static NCM_PortMapping_Handle_t            pm_handle;
static RNC_NETWORK_MNGR_LISTENER_CB        adapters_mngr_cb;
static uint16_t                            udp_internal_port;
/*We keep the STB id even before RNC was initialized*/
static uint32_t                            stb_id;
static bool                                is_port_mapping;

/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static void network_mngr_Listener(NCM_SESSION_Handle_t sHandle, NCM_SESSION_Event_t *sEvents, void *sUserContext);

static void network_mngr_MappingAddedCb(void *data, size_t len);

/*===========================================================================*/
RNC_MSG_STAT RNC_NETWORK_MNGR_Init(RNC_NETWORK_MNGR_LISTENER_CB cb, uint16_t udpInternalPort)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    NCM_SESSION_Event_t ncm_events[6];
    uint32_t            num_of_events = 0u;
    NCM_PortMapping_t    port_mapping;
    struct sockaddr_storage addrany;
    DIAG_DECLARE_FUNCTION("RNC_NETWORK_MNGR_Init");

    E_AB_CND(NULL!=cb);
    adapters_mngr_cb = cb;
    udp_internal_port = udpInternalPort;
    pm_handle = 0xffffffffu;
    stb_id = 0u;
    is_port_mapping = ((bool)RNC_UTILS_GetPortMappingEnable()) &&
                       ( RNC_TMS_IP_PROTOCOL_VERSION_1_0 == RNC_UTILS_GetIpProtocolVersion( RNC_TMS_IP_PROTOCOL_VERSION_1_0 ) );
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Port mapping %sabled!!!", ( is_port_mapping ) ? "en" : "dis"));

    status = RNC_CFG_Init(); E_AB(status);

    CALL_EXT_API("NCM","NCM_Init");
    status = NCM_Init();
    EXT_API_RET("NCM","NCM_Init",status);
    E_AB(status);

    CALL_EXT_API("NCM","NCM_SESSION_CreateSession");
    status = NCM_SESSION_CreateSession( &sessionHandle, network_mngr_Listener, NULL );
    EXT_API_RET("NCM","NCM_SESSION_CreateSession",status);
    E_AB(status);

    memset(&ncm_events[0], 0, sizeof(ncm_events));
    num_of_events = 0u;
    ncm_events[ num_of_events ].events = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET;
    num_of_events++;
    ncm_events[ num_of_events ].events = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET;
    num_of_events++;

    CALL_EXT_API("NCM","NCM_SESSION_MonitorEvents");
    status = NCM_SESSION_MonitorEvents( sessionHandle, ncm_events, num_of_events );
    EXT_API_RET("NCM","NCM_SESSION_MonitorEvents",status);
    E_AB(status);

    if( is_port_mapping )
    {
        /*===========================================================================*/
        memset( &port_mapping, 0, sizeof(NCM_PortMapping_t) );
        /* using IPv4 INADDR_ANY arbitrarily */
        addrany.ss_family = AF_INET;
        ((struct sockaddr_in*)&addrany)->sin_addr.s_addr = INADDR_ANY;

        port_mapping.externalAddress = addrany;
        port_mapping.remoteHost = addrany;
        port_mapping.internalClient = addrany;

        port_mapping.protocol = NCM_PROTOCOL_UDP;
        port_mapping.leaseDuration = NCM_PORTMAPPING_LEASE_DURATION_INFINITE;
        port_mapping.ifName[0] = '\0';

        snprintf( (void*)port_mapping.description, NCM_PORTMAPPING_DESCR_SIZE, "%u::%s::%u", stb_id, RNC_COMPONENT_NAME, 1U );
        RNC_UTILS_GetExtIntPorts( &port_mapping.externalPort, &port_mapping.internalPort );
        port_mapping.internalPort = udp_internal_port;

        CALL_EXT_API("NCM","NCM_PORTMAPPING_AddEntry");
        status = NCM_PORTMAPPING_AddEntry( sessionHandle, &port_mapping, &pm_handle );
        EXT_API_RET("NCM","NCM_PORTMAPPING_AddEntry",status);
        E_AB(status);
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_NETWORK_MNGR_Term(void)
{
    if( is_port_mapping )
    {
        (void)NCM_PORTMAPPING_DeleteEntryByHandle( sessionHandle, pm_handle );
    }
    (void)NCM_SESSION_DestroySession( sessionHandle );
    (void)NCM_Term();
    (void)RNC_CFG_Term();

    adapters_mngr_cb = RNC_NETWORK_MNGR_LISTENER_CB_NULL;

    return RNC_MSG_STATUS_OK;
}

RNC_MSG_STAT RNC_NETWORK_MNGR_SetCpeId(uint32_t cpe_id)
{
    stb_id = cpe_id;

    return RNC_MSG_STATUS_OK;
}
/*===========================================================================*/
/*lint -save -e818*/
static void network_mngr_Listener(NCM_SESSION_Handle_t sHandle, NCM_SESSION_Event_t *sEvents, void *sUserContext)
{
    SYSTEM_STATUS         status = RNC_MSG_STATUS_OK;
    NCM_SESSION_Event_t    *l_p_events = sEvents;
    RNC_ADPTR_NFY       nfy;
    void                *dummy = NULL;

    DIAG_DECLARE_FUNCTION("network_mngr_Listener");
    CALLBACK_FROM("NCM");

    switch(l_p_events->events)
    {
    case NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET"));
        nfy.type = (E_RNC_ADPTR_NFY_TYPE_NETWORK);
        nfy.val = (RNC_ADPTR_NFY_VAL)(RNC_NETWORK_NOT_CONNECTED);
        /*Change to RNC context*/
        status = RNC_MT_CallByVal( adapters_mngr_cb, (void*)&nfy, sizeof(RNC_ADPTR_NFY) ); E_AB(status);
        break;
    case NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET"));
        nfy.type = (E_RNC_ADPTR_NFY_TYPE_NETWORK);
        /*lint -save -e923*/
        nfy.val = (RNC_ADPTR_NFY_VAL)(RNC_NETWORK_CONNECTED);
        /*lint -save +e923*/
        /*Change to RNC context*/
        status = RNC_MT_CallByVal( adapters_mngr_cb, (void*)&nfy, sizeof(RNC_ADPTR_NFY) ); E_AB(status);
        break;
    /****************************************/
    case NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("NCM_SESSION_EVENT_TYPE_PORT_MAPPING_ADDED"));
        status = RNC_MT_CallByVal( network_mngr_MappingAddedCb, dummy, 0u ); E_AB(status);
        break;
    default:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("unsupported event %d", l_p_events->events));
        break;
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}
/*lint -save +e818*/

/*===========================================================================*/
static void network_mngr_MappingAddedCb(void *data, size_t len)
{
    SYSTEM_STATUS        status = RNC_MSG_STATUS_OK;
    NCM_PortMapping_t    pm;
    RNC_ADPTR_NFY            nfy;
#if 0
    NCM_SESSION_Event_t        ncm_events[3];
#endif
    DIAG_DECLARE_FUNCTION("network_mngr_MappingAddedCb");

    E_CND(true==is_port_mapping);
    CALL_EXT_API("NCM","NCM_PORTMAPPING_GetEntryByHandle");
    status = NCM_PORTMAPPING_GetEntryByHandle( sessionHandle, pm_handle, &pm );
    EXT_API_RET("NCM","NCM_PORTMAPPING_GetEntryByHandle",status);
    E_AB(status);

    /*Dispatch the current external port*/
    nfy.type = (E_RNC_ADPTR_NFY_TYPE_EXTERNAL_PORT);
    /*lint -save -e923*/
    nfy.val = (RNC_ADPTR_NFY_VAL)((uint32_t)pm.externalPort);
    /*lint -save +e923*/
    adapters_mngr_cb( (void*)&nfy, sizeof(RNC_ADPTR_NFY) );

    /* after port mapping !!! */
    /* Unsubscribe all events and add to monitoring ONLY set/unset network */
#if 0
    memset(&ncm_events[0], 0, sizeof(ncm_events));
    ncm_events[ 0 ].events = NCM_SESSION_EVENT_TYPE_NONE;
    ncm_events[ 1 ].events = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_SET;
    ncm_events[ 2 ].events = NCM_SESSION_EVENT_TYPE_GLOBAL_NET_UNSET;
    CALL_EXT_API("NCM","NCM_SESSION_MonitorEvents");
    status = NCM_SESSION_MonitorEvents( sessionHandle, ncm_events, 3u );
    EXT_API_RET("NCM","NCM_SESSION_MonitorEvents",status);
    E_AB(status);
#endif

E_EXIT:
    return ;
}

/*===========================================================================*/
