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

#include "recipient_adptr.h"
#include "expat.h"
#include "rnc_mt.h"
#include "rnc_cfg.h"
#include "adptr_mngr.h"
#include "rnc_cfg_common.h"

#define BG_TRACE false
#include "rnc_err.h"
#include "rnc_utils.h"

#include "ip_adptr.h"

typedef struct RECIPIENT_ADPTR_CONTEXT_tag
{
    MSGSRC_CONTEXT              *context;

    uint32_t                    user_data;
    RNC_MSG_SRC_RECIEVER_CB     cb;

    char                        *pBroadcaster;
    char                        *pStbID;
    char                        *pFrom;
    char                        *pTo;
    bool                        legalFrom;
    bool                        legalTo;
    bool                        msgDelivered;

    bool                        in_message_body_parsing;
    char                        *message_body_parsing_buffer;
    size_t                      message_body_parsing_buffer_len;
}RECIPIENT_ADPTR_CONTEXT;

static RECIPIENT_ADPTR_CONTEXT     THIS;
static RECIPIENT_ADPTR_CONTEXT*    this = &THIS;
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static void recipient_plugin_Term(MSGSRC_CONTEXT *context, bool synchronous_term_needs);
static void recipient_plugin_Update(void *data, size_t len);
static void parseXML(void *data, size_t len);
static void xml_start(void *userData, const char *name, const char **atts);
static void xml_end(void *userData, const char *name);
static void xml_dataHandler(void *userData, const XML_Char *s, int len);
/*===========================================================================*/
RNC_MSG_STAT RNC_RECIPIENT_ADPTR_Init(MSGSRC_CONTEXT *context, uint32_t prv_data)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_RECIPIENT_ADPTR_Init");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_SET(NULL!=context,status,RNC_MSG_STATUS_FAILURE);
    E_AB_SET(NULL==context->this[E_ADPTR_TYPE_RECIPIENT],status,RNC_MSG_STATUS_FAILURE);

    E_AB_SET(NULL==context->pluginUpdateCb[E_ADPTR_TYPE_RECIPIENT],status,RNC_MSG_STATUS_FAILURE);
    context->pluginUpdateCb[E_ADPTR_TYPE_RECIPIENT] = recipient_plugin_Update;

    memset( this, 0, sizeof(RECIPIENT_ADPTR_CONTEXT) );
    this->user_data = prv_data;
    this->context = context;
    this->cb = context->deliverMsgCb;
    context->this[E_ADPTR_TYPE_RECIPIENT] = (void*)this;

E_AB_EXIT_LABEL /* special macro for "no warn" */
    if( !IS_OK(status) )
    {
        context->this[E_ADPTR_TYPE_RECIPIENT] = NULL;
        context->pluginUpdateCb[E_ADPTR_TYPE_RECIPIENT] = NULL;
    }
    LOG_F_ENDED(status);
    DIAG_LOG_MIL(g_rnc_diag_handle, ("RECIPIENT adapter started(0x%08X)", status));

    return status;
}

static void recipient_plugin_Update(void *data, size_t len)
{
    RNC_ADPTR_NFY   *nfy = ((RNC_ADPTR_NFY*)data);
    uint32_t        byteLength = 0;
    char            *str = NULL;
    bool            update = false;
    size_t            actualLength;
    DIAG_DECLARE_FUNCTION("recipient_plugin_Update");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. nfy->type:%d, nfy->val:%d[0x%08X]", nfy->type, nfy->val, nfy->val));

    E_AB_CND(sizeof(RNC_ADPTR_NFY)==len);
    if( NULL != this )
    {
        switch( nfy->type )
        {
        case E_RNC_ADPTR_NFY_TYPE_TERMINATE:
            recipient_plugin_Term( (MSGSRC_CONTEXT*)nfy->val, true );
            break;
        case E_RNC_ADPTR_NFY_TYPE_TERMINATE_2:
            recipient_plugin_Term( (MSGSRC_CONTEXT*)nfy->val, false );
            break;
        case E_RNC_ADPTR_NFY_TYPE_STB_ID_STR:
            str = (char*)nfy->val;
            byteLength = strlen( str );
            E_CND(0<byteLength);
            this->pStbID = RNC_UTILS_ReAlloc( (void*)this->pStbID, byteLength + 1 );
            E_AB_CND(NULL != this->pStbID);
            strncpy( this->pStbID, str, byteLength );
            this->pStbID[ byteLength ] = '\0';
            DIAG_LOG_INFO(g_rnc_diag_handle,("stbID:\"%s\"", this->pStbID));
            /* Indicate status changed */
            update = true;
            break;
        case E_RNC_ADPTR_NFY_TYPE_STBID:
            if( 0 == RNC_UTILS_GetUniqueAddressingType() )
            {
                if( NULL == this->pStbID )
                {
                    this->pStbID = (char*)RNC_UTILS_Alloc( STB_ID_STR_LEN );
                }
                E_CND(NULL!=this->pStbID);
               /* For fixing Warning Type - [-Wpointer-to-int-cast] */
               #ifdef  ENABLE_LP64_SUPPORT
                 (void)snprintf( this->pStbID, STB_ID_STR_LEN - 1,
                                ( 0 == RNC_UTILS_GetUseCpeIdFixedFormat10Digits() ) ? "%u" : "%010u", (uintptr_t)nfy->val );
               #else
                (void)snprintf( this->pStbID, STB_ID_STR_LEN - 1,
                                ( 0 == RNC_UTILS_GetUseCpeIdFixedFormat10Digits() ) ? "%u" : "%010u", (uint32_t)nfy->val );
               #endif /* ENABLE_LP64_SUPPORT */
                DIAG_LOG_INFO(g_rnc_diag_handle,("stbID:\"%s\"", this->pStbID));
            }
            /* Indicate status changed */
            update = true;
            break;
        case E_RNC_ADPTR_NFY_TYPE_XMPP_CONFIGURATION:
            E_AB_CND(NULL!=((RNC_CFG_XMPP_CONFIGURATION*)nfy->val));
            /* Set the broadcaster name */
            actualLength = strlen( ((RNC_CFG_XMPP_CONFIGURATION*)nfy->val)->broadcaster );
            E_CND(0<actualLength);
            DIAG_LOG_INFO( g_rnc_diag_handle, ("Broadcaster: %s",((RNC_CFG_XMPP_CONFIGURATION*)nfy->val)->broadcaster) );
            this->pBroadcaster = RNC_UTILS_ReAlloc( (void*)this->pBroadcaster, actualLength + 1 );
            E_CND(NULL != this->pBroadcaster);
            memcpy( this->pBroadcaster, ((RNC_CFG_XMPP_CONFIGURATION*)nfy->val)->broadcaster, actualLength + 1 );
            /* Indicate status changed */
            update = true;
            break;
        case E_RNC_ADPTR_NFY_TYPE_ADD_FORWARDED_MSG:
            /* check params */
            if( ( NULL == this->pFrom ) || ( NULL == this->pTo ) )
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle,("StbID or/and Broadcaster not specified. Message ignored..."));
                break;
            }
            (void)RNC_MT_CallByRef( parseXML, (const void*)nfy->val );
            break;
        default:
            break;
        }

        if( update && ( NULL != this->pBroadcaster ) && ( NULL != this->pStbID ) )
        {
            /* from="tms.pubsub.broadcaster33.com" */
            if( NULL == this->pFrom )
            {
                this->pFrom = (char*)RNC_UTILS_Alloc( FROM_STR_LEN );
            }
            E_CND(NULL!=this->pFrom);
            (void)snprintf( this->pFrom, FROM_STR_LEN - 1, "tms.pubsub.%s", this->pBroadcaster );
            DIAG_LOG_INFO(g_rnc_diag_handle,("from:\"%s\"", this->pFrom));
            /* to="12345678@stbs.broadcaster33.com/12345678" */
            if( NULL == this->pTo )
            {
                this->pTo = (char*)RNC_UTILS_Alloc( TO_STR_LEN );
            }
            E_CND(NULL!=this->pTo);
            (void)snprintf( this->pTo, TO_STR_LEN - 1,
                            "%s@stbs.%s/%s", this->pStbID, this->pBroadcaster, this->pStbID );
            DIAG_LOG_INFO(g_rnc_diag_handle,("to:\"%s\"", this->pTo));
        }
    }

E_EXIT:
    return;
}

/*===========================================================================*/
static void recipient_plugin_Term(MSGSRC_CONTEXT *context, bool synchronous_term_needs)
{
    DIAG_DECLARE_FUNCTION("recipient_plugin_Term");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_CND(NULL!=context);
    E_AB_CND(this==context->this[E_ADPTR_TYPE_RECIPIENT]);

    RNC_UTILS_CheckFreeSetNull( (void**)&this->pBroadcaster );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->pStbID );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->pFrom );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->pTo );

    context->this[E_ADPTR_TYPE_RECIPIENT] = NULL;
    context->pluginUpdateCb[E_ADPTR_TYPE_RECIPIENT] = NULL;

E_AB_EXIT_LABEL /* special macro for "no warn" */
    DIAG_LOG_MIL(g_rnc_diag_handle, ("RECIPIENT adapter terminated"));
    return;
}

/*===========================================================================*/
static void parseXML(void *data, size_t len)
{
    char                        *xml_string = (char*)data;
    enum XML_Error                err;
    XML_Memory_Handling_Suite    mhs;
    XML_Parser                    parser;
    DIAG_DECLARE_FUNCTION("parseXML");

    E_AB_CND(len==sizeof(char*));
    mhs.malloc_fcn = __CtxAlloc;
    mhs.realloc_fcn = __CtxReAlloc;
    mhs.free_fcn = __voidCtxFree;
    parser = XML_ParserCreate_MM( NULL, &mhs, ":" );
    E_AB_CND( NULL != parser );
    XML_SetUserData( parser, this );
    XML_SetElementHandler( parser, xml_start, xml_end );
    XML_SetCharacterDataHandler( parser, xml_dataHandler );
    (void)XML_Parse( parser, xml_string, strlen(xml_string), 1 );
    err = (enum XML_Error)XML_GetErrorCode( parser );
    XML_ParserFree( parser );
    if( XML_ERROR_NONE != err )
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error parsing xml [%d] \"%s\"", err, XML_ErrorString(err)));
        RNC_UTILS_DumpBuffer( "forwarded xml message - PARSING ERROR", (uint8_t*)xml_string, (uint32_t)strlen(xml_string) );
    }
#if PRINT_FORWARD_MSGS
    else
    {
        RNC_UTILS_DumpBuffer( "forwarded xml message", (uint8_t*)xml_string, (uint32_t)strlen(xml_string) );
    }
#endif
E_AB_EXIT_LABEL /* special macro for "no warn" */
    RNC_UTILS_CheckFreeSetNull( (void**)&xml_string );
    return;
}

/*lint -save -e818*/
static void xml_start(void *userData, const char *name, const char **atts)
{
    int i = 0;
    DIAG_DECLARE_FUNCTION("xml_start");

    E_CND((RECIPIENT_ADPTR_CONTEXT*)userData==this);
    if( !strcasecmp( name, "message" ) )
    {
        for( i = 0; atts[ i ] != '\0'; i++ )
        {
            if( !strcasecmp( atts[ i ], "from" ) )
            {
                this->legalFrom = !strcasecmp( atts[ i + 1 ], this->pFrom );
            }
            else if( !strcasecmp( atts[ i ], "to" ) )
            {
                this->legalTo = !strcasecmp( atts[ i + 1 ], this->pTo );
            }
        }
    }
    else
    {
        /* Currently we support only tms messages - namespace validation was done while register the handler - so assume validate message */
        this->in_message_body_parsing = this->legalFrom && this->legalTo && !strcasecmp(name,IP_XMPP_TMS_NS":tms");
        if ( this->in_message_body_parsing )
        {
            /* Ensure start from NULL pointer */
            this->message_body_parsing_buffer = NULL;
            this->message_body_parsing_buffer_len = 0;
        }
    }
E_EXIT:
    return;
}
/*lint -save +e818*/

static void xml_end(void *userData, const char *name)
{
    char                *res = NULL;
    int                 reslen;
    DIAG_DECLARE_FUNCTION("xml_end");

    E_CND((RECIPIENT_ADPTR_CONTEXT*)userData==this);
    if ( this->in_message_body_parsing )
    {
        reslen = RNC_UTILS_Base64_Decode( (const char*)this->message_body_parsing_buffer, this->message_body_parsing_buffer_len, &res );
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Decoded new message, len:%d", reslen));
        E_CND(0<reslen);
        E_AB_CND(NULL!=this->cb);
        (void)this->cb( (uint8_t*)res, (uint32_t)reslen, this->user_data, 0xffffffff );
        this->msgDelivered = true;
    }

    if( !strcasecmp( name, "message" ) )
    {
        if( !this->msgDelivered )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("message ignore. legalFrom:%s legalTo:%s", this->legalFrom?"True":"False", this->legalTo?"True":"False"));
        }

        this->msgDelivered = false;
        this->legalFrom = false;
        this->legalTo = false;
    }

E_EXIT:
    this->in_message_body_parsing = false;
    RNC_UTILS_CheckFreeSetNull( (void**)&res );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->message_body_parsing_buffer );
    return;
}

static void xml_dataHandler(void *userData, const XML_Char *s, int len)
{
    DIAG_DECLARE_FUNCTION("xml_dataHandler");

    E_CND((RECIPIENT_ADPTR_CONTEXT*)userData==this);
    if ( this->in_message_body_parsing && ( *s != '\n' ) && ( *s != '\r' ) )
    {
        this->message_body_parsing_buffer = RNC_UTILS_ReAlloc( this->message_body_parsing_buffer, this->message_body_parsing_buffer_len + len );
        E_AB_CND(NULL != this->message_body_parsing_buffer);
        memcpy( this->message_body_parsing_buffer + this->message_body_parsing_buffer_len, s, len );
        this->message_body_parsing_buffer_len += len;
    }

E_EXIT:
    /* In case of error - ignore current message */
    if ( NULL == this->message_body_parsing_buffer )
    {
         this->in_message_body_parsing = false;
    }
    return;
}
