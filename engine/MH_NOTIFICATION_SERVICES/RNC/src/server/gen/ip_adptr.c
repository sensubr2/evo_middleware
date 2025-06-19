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

#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include <poll.h>

#include "expat.h"
#include "http_api_async.h"
#include "http_api.h"
#include "rnc_mt.h"
#include "rnc_cfg.h"
#include "adptr_mngr.h"
#include "rnc_cfg_common.h"
#include "rnc_network_mngr.h"
/* #include "xml1_tms_msg.h" */
#include "ip_http_get_adpt.h"
#include "ip_http_ack_adpt.h"
#include "ip_udp_adpt.h"
#include "ip_xmpp_adpt.h"

#define BG_TRACE false
#include "rnc_err.h"
#include "rnc_utils.h"

#include "ip_adptr.h"

typedef struct IP_ADPTR_CONTEXT_tag
{
    MSGSRC_CONTEXT                    *context;
    uint32_t                         prv_data;

    RNC_HTTPACK_ADPT                httpAckAdpt;
    RNC_HTTPGET_ADPT                httpGetAdpt;

    uint32_t                        protocol_ver;
    RNC_UDPLSTNR_ADPT               udpAdpt;
    RNC_XMPP_ADPT                   xmppAdpt;
}IP_ADPTR_CONTEXT;

static IP_ADPTR_CONTEXT     THIS;
static IP_ADPTR_CONTEXT*    this = &THIS;
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static SYSTEM_STATUS ip_plugin_HTTP_TermCB(void *data);
static void ip_plugin_Term(MSGSRC_CONTEXT *context, bool synchronous_term_needs);
static void ip_plugin_Update(void *data, size_t len);
static void ip_plugin_NetworkUpdateCb(void *data, size_t len);
/*===========================================================================*/
RNC_MSG_STAT RNC_IP_ADPTR_Init(MSGSRC_CONTEXT *context, uint32_t prv_data)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    uint16_t            iport = 0u;
    DIAG_DECLARE_FUNCTION("RNC_IP_ADPTR_Init");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_SET(NULL!=context,status,RNC_MSG_STATUS_FAILURE);
    E_AB_SET(NULL==context->this[E_ADPTR_TYPE_IP],status,RNC_MSG_STATUS_FAILURE);

    context->this[E_ADPTR_TYPE_IP] = (void*)this;
    memset( this, 0, sizeof(IP_ADPTR_CONTEXT) );
    this->protocol_ver = RNC_UTILS_GetIpProtocolVersion( RNC_TMS_IP_PROTOCOL_VERSION_1_0 );
    DIAG_LOG_INFO(g_rnc_diag_handle, ("protocol %d", this->protocol_ver));

    E_AB_SET(NULL==context->pluginUpdateCb[E_ADPTR_TYPE_IP],status,RNC_MSG_STATUS_FAILURE);
    context->pluginUpdateCb[E_ADPTR_TYPE_IP] = ip_plugin_Update;
    this->prv_data = prv_data;

    this->context = context;

    memset( &(this->httpGetAdpt), 0, sizeof(RNC_HTTPGET_ADPT) );
    memset( &(this->httpAckAdpt), 0, sizeof(RNC_HTTPACK_ADPT) );
    status = RNC_CFG_Init(); E_AB(status);// changes done by Evolution
    status = RNC_HTTPGET_ADPT_Init( &(this->httpGetAdpt), context->deliverMsgCb, prv_data ); E_AB(status);
    status = RNC_HTTPACK_ADPT_Init( &(this->httpAckAdpt), context->deliverMsgCb, prv_data ); E_AB(status);

    switch( this->protocol_ver )
    {
    case RNC_TMS_IP_PROTOCOL_VERSION_1_0:
        memset( &(this->udpAdpt), 0, sizeof(RNC_UDPLSTNR_ADPT) );
        status = RNC_UDPLSTNR_ADPT_Init( &(this->udpAdpt), context->deliverMsgCb, prv_data ); E_AB(status);
        iport = this->udpAdpt.internal_port;
        DIAG_LOG_MIL(g_rnc_diag_handle, ("Protocol 1.0"));
        break;
    case RNC_TMS_IP_PROTOCOL_VERSION_1_1:
        memset( &(this->xmppAdpt), 0, sizeof(RNC_XMPP_ADPT) );
        status = RNC_XMPP_ADPT_Init( &(this->xmppAdpt), context->deliverMsgCb, prv_data ); E_AB(status);
        iport = 0u;
        DIAG_LOG_MIL(g_rnc_diag_handle, ("Protocol 1.1"));
        break;
    default:
        break;
    }

    /* Reading static project config file and setting xmpp configuraion is made as optional,
     * bcz of xmpp configuraion can be get dymanically by another ways like as part of
     * provisioning information from HE servers(UPM).
     */
    RNC_CFG_GetAndSetXMPPConfiguration(); /* changes done by Evolution */
    status = RNC_NETWORK_MNGR_Init( ip_plugin_NetworkUpdateCb, iport ); E_AB(status);
    /*
    bla, bla, bla...
    registration
    udp 3 min.
    */

E_AB_EXIT_LABEL /* special macro for "no warn" */
    if( !IS_OK(status) )
    {
        context->this[E_ADPTR_TYPE_IP] = NULL;
        context->pluginUpdateCb[E_ADPTR_TYPE_IP] = NULL;
    }
    LOG_F_ENDED(status);
    DIAG_LOG_MIL(g_rnc_diag_handle, ("IP adapter started(0x%08X)", status));
    return status;
}
#ifdef UPDATE_PANORAMA_SERVERS_PORT
/******************************************************************************************
* Description : This API does actions required upon the port change request for XMPP server
* 
*
* PARAM[in] None
*
* return None
*****************************************************************************************/
void RNC_HandleXmppPortChange()
{
    SYSTEM_STATUS   status ;
    DIAG_DECLARE_FUNCTION("RNC_HandleXmppPortChange");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_HandleXmppPortChange Entry"));


    status = RNC_MT_CallByVal( xmpp_adptr_logout, NULL,0);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_HandleXmppPortChange : RNC_MT_CallByVal - xmpp_adptr_logout status %x",status));


    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_HandleXmppPortChange Exit !!"));
}
#endif
static void ip_plugin_Update(void *data, size_t len)
{
    RNC_ADPTR_NFY   *nfy = ((RNC_ADPTR_NFY*)data);
    DIAG_DECLARE_FUNCTION("ip_plugin_Update");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. nfy.type:%d, nfy.val:%d[0x%08X]", nfy->type, nfy->val, nfy->val));

    E_AB_CND(sizeof(RNC_ADPTR_NFY)==len);
    if( NULL != this )
    {
        switch( nfy->type )
        {
        case E_RNC_ADPTR_NFY_TYPE_TERMINATE:
            ip_plugin_Term( (MSGSRC_CONTEXT*)nfy->val, true );
            break;
        case E_RNC_ADPTR_NFY_TYPE_TERMINATE_2:
            ip_plugin_Term( (MSGSRC_CONTEXT*)nfy->val, false );
            break;
        default:
            RNC_HTTPGET_ADPT_StatusUpdate( &(this->httpGetAdpt), nfy->type, nfy->val );
            RNC_HTTPACK_ADPT_StatusUpdate( &(this->httpAckAdpt), nfy->type, nfy->val );
            switch( this->protocol_ver )
            {
            case RNC_TMS_IP_PROTOCOL_VERSION_1_0:
                RNC_UDPLSTNR_ADPT_StatusUpdate( &(this->udpAdpt), nfy->type, nfy->val );
                break;
            case RNC_TMS_IP_PROTOCOL_VERSION_1_1:
                RNC_XMPP_ADPT_StatusUpdate( &(this->xmppAdpt), nfy->type, nfy->val );
                break;
            default:
                break;
            }
            /* for E_RNC_ADPTR_NFY_TYPE_EXTERNAL_PORT */
            RNC_CFG_Notify( *nfy );
            break;
        }
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}
/*===========================================================================*/
static SYSTEM_STATUS ip_plugin_HTTP_TermCB( void *data )
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ip_plugin_HTTP_TermCB");

    E_SET((void*)this==data, status, RNC_MSG_STATUS_FAILURE);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    (void)RNC_HTTPGET_ADPT_Term( &(this->httpGetAdpt) );
    (void)RNC_HTTPACK_ADPT_Term( &(this->httpAckAdpt) );

E_EXIT:
    LOG_F_ENDED(status);
    return status;
}
/*===========================================================================*/
static void ip_plugin_Term(MSGSRC_CONTEXT *context, bool synchronous_term_needs)
{
    DIAG_DECLARE_FUNCTION("ip_plugin_Term");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_CND(NULL!=context);
    E_AB_CND(this==context->this[E_ADPTR_TYPE_IP]);

    (void)RNC_MT_Deasnychronize( ip_plugin_HTTP_TermCB, this );

    switch( this->protocol_ver )
    {
    case RNC_TMS_IP_PROTOCOL_VERSION_1_0:
        (void)RNC_UDPLSTNR_ADPT_Term( &(this->udpAdpt) );
        break;
    case RNC_TMS_IP_PROTOCOL_VERSION_1_1:
        RNC_XMPP_ADPT_Term( &(this->xmppAdpt), synchronous_term_needs );
        break;
    default:
        break;
    }

    (void)RNC_NETWORK_MNGR_Term();
/*
bla, bla, bla...
*/
    context->this[E_ADPTR_TYPE_IP] = NULL;
    context->pluginUpdateCb[E_ADPTR_TYPE_IP] = NULL;

E_AB_EXIT_LABEL /* special macro for "no warn" */
    DIAG_LOG_MIL(g_rnc_diag_handle, ("IP adapter terminated"));
    return;
}

static void ip_plugin_NetworkUpdateCb(void *data, size_t len)
{
    SYSTEM_STATUS    status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("ip_plugin_NetworkUpdateCb");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_CND(sizeof(RNC_ADPTR_NFY)==len);
    /*Change to RNC context*/
    status = RNC_MT_CallByVal( ip_plugin_Update, data, sizeof(RNC_ADPTR_NFY) ); E_AB(status);

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}
