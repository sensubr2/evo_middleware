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
#include <stdbool.h>

#include "rnc_mt.h"
#include "rnc_cfg.h"
#include "adptr_mngr.h"
#include "rnc_cfg_common.h"
#include "xcl.h"
#include "asn1_plugin.h"

#define BG_TRACE false
#include "rnc_err.h"
#include "rnc_utils.h"

#include "forwarder_adptr.h"

typedef struct FORWARDER_CONTEXT_tag
{
    MSGSRC_CONTEXT*     context;

    RNC_FORWARDER_CB    cb;
    char*                pBroadcaster;
}FORWARDER_CONTEXT;

static FORWARDER_CONTEXT     THIS = { NULL, NULL, NULL };
static FORWARDER_CONTEXT*    this = NULL;
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static void forwarder_Term(MSGSRC_CONTEXT *context);
static void forwarder_Update(void *data, size_t len);
/*===========================================================================*/
RNC_MSG_STAT RNC_FORWARDER_ADPTR_Init(MSGSRC_CONTEXT *context)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_FORWARDER_ADPTR_Init");

    memset( &THIS, 0, sizeof(FORWARDER_CONTEXT) );
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    E_AB_SET(NULL!=context,status,RNC_MSG_STATUS_FAILURE);
    E_AB_SET(NULL==context->this[E_ADPTR_TYPE_FORWARDER],status,RNC_MSG_STATUS_FAILURE);
    E_AB_SET(NULL==this,status,RNC_MSG_STATUS_FAILURE);

    this = &THIS;
    context->this[E_ADPTR_TYPE_FORWARDER] = (void*)this;

    E_AB_SET(NULL==context->pluginUpdateCb[E_ADPTR_TYPE_FORWARDER],status,RNC_MSG_STATUS_FAILURE);
    context->pluginUpdateCb[E_ADPTR_TYPE_FORWARDER] = forwarder_Update;

    this->context = context;

E_AB_EXIT_LABEL /* special macro for "no warn" */
    if( !IS_OK(status) )
    {
        if( NULL != context )
        {
            context->this[E_ADPTR_TYPE_FORWARDER] = NULL;
            context->pluginUpdateCb[E_ADPTR_TYPE_FORWARDER] = NULL;
        }
        this = NULL;
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Forwarder OFF"));
    }
    LOG_F_ENDED(status);
    return status;
}

/*===========================================================================*/
static void forwarder_Update(void *data, size_t len)
{
    RNC_ADPTR_NFY               *nfy = ((RNC_ADPTR_NFY*)data);
    RNC_MSG_TO_FORWARDER_DATA    *msg2forwarder = NULL;
    RNC_CFG_XMPP_CONFIGURATION  *pXmppConfiguration = NULL;
    char                        *msg = NULL;
    uint8_t                        *buf = NULL;
    int                            reslen;
    DIAG_DECLARE_FUNCTION("forwarder_Update");

    E_CND(NULL!=this);
    E_CND(NULL!=this->context);
    E_CND(NULL!=nfy);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. nfy.type:%d, nfy.val:%d[0x%08X]", nfy->type, nfy->val, nfy->val));
    E_AB_CND(sizeof(RNC_ADPTR_NFY)==len);
    if( NULL != this )
    {
        switch( nfy->type )
        {
        case E_RNC_ADPTR_NFY_TYPE_TERMINATE:
            /* without break */
        case E_RNC_ADPTR_NFY_TYPE_TERMINATE_2:
            forwarder_Term( (MSGSRC_CONTEXT*)nfy->val );
            break;
        case E_RNC_ADPTR_NFY_TYPE_MSG_TO_FORWARDER:
            msg2forwarder = (RNC_MSG_TO_FORWARDER_DATA*)nfy->val;
            if( NULL != this->context->forwarderCB )
            {
                reslen = msg2forwarder->msg_size + 1;
                buf = RNC_UTILS_Alloc( reslen );
                E_CND(NULL!=buf);
                buf[ 0 ] = ASN1_PROTOCOL;
                memcpy( &buf[ 1 ], msg2forwarder->msg, msg2forwarder->msg_size );
                reslen = RNC_UTILS_MakeTmsEncapsulatedMsg( msg2forwarder->ID, this->pBroadcaster, reslen, buf, &msg );
                RNC_UTILS_CheckFreeSetNull( (void**)&buf );
                E_CND(0!=reslen);
#if PRINT_FORWARD_MSGS
                RNC_UTILS_DumpBuffer( "before forward XML message", (uint8_t*)msg, (uint32_t)reslen );
#endif
                this->context->forwarderCB( msg );
                RNC_UTILS_CheckFreeSetNull( (void**)&msg );
            }
            else
            {
                DIAG_LOG_WARN(g_rnc_diag_handle, ("No registered CB forwarder. Message is ignored..."));
            }
            break;
        case E_RNC_ADPTR_NFY_TYPE_XMPP_CONFIGURATION:
            pXmppConfiguration = (RNC_CFG_XMPP_CONFIGURATION*)nfy->val;
            E_AB_CND(NULL!=pXmppConfiguration);
            /* Set the broadcaster name ONLY! The rest of configuration ignored... */
            reslen = strlen( pXmppConfiguration->broadcaster ) + 1;
            E_CND(1<reslen);
            DIAG_LOG_INFO( g_rnc_diag_handle, ("Broadcaster: %s",pXmppConfiguration->broadcaster) );
            this->pBroadcaster = RNC_UTILS_ReAlloc( (void*)this->pBroadcaster, reslen );
            E_AB_CND(NULL!=this->pBroadcaster);
            memcpy( this->pBroadcaster, pXmppConfiguration->broadcaster, reslen );
            break;
        default:
            break;
        }
    }

E_EXIT:
    RNC_UTILS_CheckFreeSetNull( (void**)&msg );
    RNC_UTILS_CheckFreeSetNull( (void**)&buf );
    return;
}
/*===========================================================================*/
static void forwarder_Term(MSGSRC_CONTEXT *context)
{
    DIAG_DECLARE_FUNCTION("forwarder_Term");

    E_AB_CND(NULL!=context);
    E_AB_CND(NULL!=this);
    E_AB_CND(this==context->this[E_ADPTR_TYPE_FORWARDER]);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    context->this[E_ADPTR_TYPE_FORWARDER] = NULL;
    context->pluginUpdateCb[E_ADPTR_TYPE_FORWARDER] = NULL;
    this->cb = NULL;
    RNC_UTILS_CheckFreeSetNull( (void**)&this->pBroadcaster );
    this = NULL;

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

/*===========================================================================*/
