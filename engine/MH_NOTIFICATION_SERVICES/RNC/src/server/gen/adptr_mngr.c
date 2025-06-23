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

#include "rnc_msg.h"
#include "expat.h"
#include "http_api_async.h"
#include "rnc_mt.h"
#include "rnc_main.h"
#include "adptr_mngr.h"
#include "rnc_cfg_common.h"

#define BG_TRACE false
#include "rnc_err.h"
#include "rnc_utils.h"

#include "ip_adptr.h"
#include "dvb_adptr.h"
#include "recipient_adptr.h"
#include "rnc2caGetID.h"
#include "forwarder_adptr.h"
#ifdef USE_EVO_MW_ADAPTOR
#include "mw_adpt.h"
#endif /* USE_EVO_MW_ADAPTOR */

#ifdef IP_SECURE_SOCKETS
#include <ssl_api.h>
#endif

RNC_MSG_STAT RNC_ADPTR_MNGR_Init(MSGSRC_CONTEXT *context)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_ADPTR_MNGR_Init");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start, context:%d", context));
    E_AB_CND(NULL!=context);
    E_AB_CND(NULL!=context->deliverMsgCb);

    context->is_IP_adaptor_enabled = (bool)RNC_UTILS_GetIpAdapterEnable();
    context->is_DVB_adaptor_enabled = (bool)RNC_UTILS_GetDvbAdapterEnable();
    context->is_FORWARDER_adaptor_enabled = RNC_UTILS_GetForwarderEnable();
    context->is_RECIPIENT_adaptor_enabled = RNC_UTILS_GetForwardRecipientEnable();
    context->is_MW_adaptor_enabled = RNC_UTILS_GetMWAdapterEnable();

    E_AB_CND(!(context->is_DVB_adaptor_enabled&&context->is_RECIPIENT_adaptor_enabled));

#ifdef IP_SECURE_SOCKETS
    SSL_API_Init(); E_AB(status);
#endif

    E_AB_CND(context->is_DVB_adaptor_enabled || context->is_IP_adaptor_enabled
             || context->is_RECIPIENT_adaptor_enabled ||context->is_MW_adaptor_enabled);

#ifdef USE_IP_ADAPTOR
    if( true == context->is_IP_adaptor_enabled )
    {
        status = RNC_IP_ADPTR_Init( context, RNC_MSG_DELIVERED_VIA_NON_MPEG_MECHANISM );  E_AB(status);
    }
#endif
#ifdef USE_DVB_ADAPTOR
    if( true == context->is_DVB_adaptor_enabled )
    {
        status = RNC_DVB_ADPTR_Init( context, RNC_MSG_DELIVERED_VIA_MPEG_MECHANISM );  E_AB(status);
    }
#endif
#if !defined (RNC_DISABLE_SIGNED_MESSAGES) || defined (RNC_WITH_CLEAR_PAM_MESSAGE_ONLY)
    status = RNC_2_CA_GET_ID_Init( context ); E_AB(status);
#endif

    if( true == context->is_FORWARDER_adaptor_enabled )
    {
        status = RNC_FORWARDER_ADPTR_Init( context );  E_AB(status);
    }

    if( true == context->is_RECIPIENT_adaptor_enabled )
    {
        status = RNC_RECIPIENT_ADPTR_Init( context, RNC_MSG_DELIVERED_VIA_FORWARDER );  E_AB(status);
    }
#ifdef USE_EVO_MW_ADAPTOR
    if( true == context->is_MW_adaptor_enabled )
    {
        status = RNC_MW_ADPTR_Init( context, RNC_MSG_DELIVERED_VIA_MPEG_MECHANISM );  E_AB(status);
    }
#endif  /* USE_EVO_MW_ADAPTOR */

E_AB_EXIT_LABEL /* special macro for "no warn" */
      LOG_F_ENDED(status);
    return status;
}

RNC_MSG_STAT RNC_ADPTR_MNGR_Term(MSGSRC_CONTEXT *context)
{
    RNC_ADPTR_NFY    nfy;
    int                i;
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_ADPTR_MNGR_Term");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

#if !defined (RNC_DISABLE_SIGNED_MESSAGES) || defined (RNC_WITH_CLEAR_PAM_MESSAGE_ONLY)
    (void)RNC_2_CA_GET_ID_Term();
#endif
    E_AB_CND(NULL!=context);

    nfy.type = E_RNC_ADPTR_NFY_TYPE_TERMINATE;
    nfy.val = (void*)context;

    for( i = 0; i < E_ADPTR_TYPE_MAX; i++ )
    {
        if( NULL != context->pluginUpdateCb[ i ] )
        {
            context->pluginUpdateCb[ i ]( (void*)&nfy, sizeof(RNC_ADPTR_NFY) );
        }
    }
#ifdef IP_SECURE_SOCKETS
    SSL_API_Term();
#endif
/*
    TBD?
    cleaning context (context)
*/
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return status;
}

void RNC_ADPTR_MNGR_Notify(MSGSRC_CONTEXT *context, RNC_ADPTR_NFY nfy)
{
    int                i;
    bool            enable;
    RNC_ADPTR_NFY   nfy_term;
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_ADPTR_MNGR_Notify");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    /* without task switch!!! */
    E_AB_CND(IN_RNC_MAIN_THREAD);
    E_AB_CND(NULL!=context);
    nfy_term.type = E_RNC_ADPTR_NFY_TYPE_TERMINATE;
    nfy_term.val = (void*)context;

    if( E_RNC_ADPTR_NFY_TYPE_DELIVERY_CHANNELS == nfy.type )
    {
#ifdef USE_IP_ADAPTOR
        /* IP adaptor */
        enable = (bool)RNC_UTILS_GetIpAdapterEnable();
        if( true == context->is_IP_adaptor_enabled )
        {
            /* Terminate */
            if( false == enable )
            {
                nfy_term.type = E_RNC_ADPTR_NFY_TYPE_TERMINATE_2;
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Terminate IP Adapter"));
                E_AB_CND(NULL!=context->pluginUpdateCb[E_ADPTR_TYPE_IP]);
                context->pluginUpdateCb[E_ADPTR_TYPE_IP]( (void*)&nfy_term, sizeof(RNC_ADPTR_NFY) );
            }
        }
        else
        {
            /* Init */
            if( true == enable )
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Init IP Adapter"));
                status = RNC_IP_ADPTR_Init( context, RNC_MSG_DELIVERED_VIA_NON_MPEG_MECHANISM );  E_AB(status);
            }
        }
        context->is_IP_adaptor_enabled = enable;
#endif
        /* DVB adaptor */
#ifdef USE_DVB_ADAPTOR
        enable = (bool)RNC_UTILS_GetDvbAdapterEnable();
        if( true == context->is_DVB_adaptor_enabled )
        {
            /* Terminate */
            if( false == enable )
            {
                nfy_term.type = E_RNC_ADPTR_NFY_TYPE_TERMINATE;
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Terminate DVB Adapter"));
                E_AB_CND(NULL!=context->pluginUpdateCb[E_ADPTR_TYPE_DVB]);
                context->pluginUpdateCb[E_ADPTR_TYPE_DVB]( (void*)&nfy_term, sizeof(RNC_ADPTR_NFY) );
            }
        }
        else
        {
            /* Init */
            if( true == enable )
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Init DVB Adapter"));
                status = RNC_DVB_ADPTR_Init( context, RNC_MSG_DELIVERED_VIA_MPEG_MECHANISM );  E_AB(status);
            }
        }
        context->is_DVB_adaptor_enabled = enable;
#endif
    }
    else
    {
        for( i = 0; i < E_ADPTR_TYPE_MAX; i++ )
        {
            if( NULL != context->pluginUpdateCb[ i ] )
            {
                context->pluginUpdateCb[ i ]( (void*)&nfy, sizeof(RNC_ADPTR_NFY) );
            }
        }
        /* RNC_CFG interface (not adaptor!) */
        RNC_CFG_Notify( nfy );
    }


    switch( nfy.type )
    {
        case E_RNC_ADPTR_NFY_TYPE_XMPP_JID:
        case E_RNC_ADPTR_NFY_TYPE_XMPP_PASSWORD:
            RNC_UTILS_CheckFreeSetNull( (void**)&nfy.val );
            break;
        default:
            break;
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

