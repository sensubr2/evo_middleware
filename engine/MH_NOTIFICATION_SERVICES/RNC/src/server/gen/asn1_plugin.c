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

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif
#include "asn1_plugin.h"
#define BG_TRACE false
#include "rnc_err.h"
#include "msg_src.h"

#define USE_CLEAR_TmsMessage 1

#ifdef ENABLE_LP64_SUPPORT
#define MJD2UNIXTIME(P)     ((uintptr_t)(((uint32_t)(P)->date)-40587u)*(24*60*60)+(P)->hours*60*60+(P)->minutes*60+(P)->seconds)
#else
#define MJD2UNIXTIME(P)     ((((uint32_t)(P)->date)-40587u)*(24*60*60)+(P)->hours*60*60+(P)->minutes*60+(P)->seconds)
#endif

static int RNC_ASN1_PLUGIN_EncodeBufferCB(const void *buffer, size_t size, void *key);

/*===========================================================================*/
/*                          Implementation                                   */
/*===========================================================================*/

RNC_MSG_STAT RNC_ASN1_PLUGIN_Construct(RNC_ASN1_PLUGIN *this, RNC_ASN1_OBJ_TYPE type, const uint8_t *msg, uint32_t msg_size)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    asn_dec_rval_t    rval; /* Decoder return value */

    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_Construct");

    E_AB_SET((E_RNC_ASN1_OBJ_TYPE_UNDEF<type)&&(E_RNC_ASN1_OBJ_TYPE_LAST>type),status,RNC_MSG_STATUS_FAILURE);
    
    LOG_BG(("New ASN1 %s 0x%08X, size:%d",(E_RNC_ASN1_OBJ_TYPE_TmsMessage_t==type)?"TmsMessage":"Message",msg,msg_size));
    if( E_RNC_ASN1_OBJ_TYPE_TmsMessage_t == type )
    {
        this->type = type;
        this->choice.tms_message = NULL;
        /*Deserialize the message header - unsigned PER*/ 
        rval = uper_decode( 0, &asn_DEF_TmsMessage, (void**)&this->choice.tms_message, msg, msg_size, 0, 0 );
        E_SET(rval.code == RC_OK, status, RNC_MSG_STATUS_FAILURE);
    }
    else /* ( E_RNC_ASN1_OBJ_TYPE_Message_t == type ) */
    {
        this->type = type;
        this->choice.message = NULL;
        /*Deserialize the message header - unsigned PER*/ 
        rval = uper_decode( 0, &asn_DEF_Message, (void**)&this->choice.message, msg, msg_size, 0, 0 );
        LOG_BG(("rval.code:%d", rval.code));
        E_SET(rval.code == RC_OK, status, RNC_MSG_STATUS_FAILURE);
    }

E_EXIT:
    LOG_F_ENDED(status);

    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_Destruct(RNC_ASN1_PLUGIN *this)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_Destruct");

    DIAG_LOG_INFO(g_rnc_diag_handle,("Start"));

    E_AB_SET((E_RNC_ASN1_OBJ_TYPE_UNDEF<this->type)&&(E_RNC_ASN1_OBJ_TYPE_LAST>this->type),status,RNC_MSG_STATUS_FAILURE);
    if( E_RNC_ASN1_OBJ_TYPE_TmsMessage_t == this->type )
    {
        E_AB_SET(NULL!=this->choice.tms_message,status,RNC_MSG_STATUS_FAILURE);
        ASN_STRUCT_FREE(asn_DEF_TmsMessage, this->choice.tms_message);
        this->choice.tms_message = NULL;
    }
    else /* ( E_RNC_ASN1_OBJ_TYPE_Message_t == type ) */
    {
        E_AB_SET(NULL!=this->choice.message,status,RNC_MSG_STATUS_FAILURE);
        ASN_STRUCT_FREE(asn_DEF_Message, this->choice.message);
        this->choice.message = NULL;
    }
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_GetMessageType(const RNC_ASN1_PLUGIN *this, RNC_ASN1_PLUGIN_MSG_TYPE *type)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_GetMessageType");

    E_AB_SET((E_RNC_ASN1_OBJ_TYPE_UNDEF<this->type)&&(E_RNC_ASN1_OBJ_TYPE_LAST>this->type),status,RNC_MSG_STATUS_FAILURE);
    if( E_RNC_ASN1_OBJ_TYPE_TmsMessage_t == this->type )
    {
        switch( this->choice.tms_message->present )
        {
        case TmsMessage_PR_clearMessage:
            *type = E_RNC_ASN1_PLUGIN_MSG_TYPE_CLEAR;
            LOG_BG(("Clear TmsMessage!"));
            break;
        case TmsMessage_PR_signedMessage:
            *type = E_RNC_ASN1_PLUGIN_MSG_TYPE_SIGNED;
            LOG_BG(("Signed TmsMessage!"));
            break;
        default:
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("No components present. TmsMessage_PR_NOTHING"));
            status = RNC_MSG_STATUS_FAILURE;
            break;
        }
    }
    else /* ( E_RNC_ASN1_OBJ_TYPE_Message_t == type ) */
    {
        *type = E_RNC_ASN1_PLUGIN_MSG_TYPE_CLEAR;
        LOG_BG(("Clear Message!"));
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(status);
    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetMessageId(const RNC_ASN1_PLUGIN *this,uint32_t *message_id)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    Message_t        *m = NULL;

    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_ClrMsgGetMessageId");

#ifndef USE_CLEAR_TmsMessage
    E_AB_SET(E_RNC_ASN1_OBJ_TYPE_TmsMessage_t!=this->type, status, RNC_MSG_STATUS_FAILURE);
#endif
    switch( this->type )
    {
#ifdef USE_CLEAR_TmsMessage
    case E_RNC_ASN1_OBJ_TYPE_TmsMessage_t:
        E_AB_SET(this->choice.tms_message->present == TmsMessage_PR_clearMessage,status,RNC_MSG_STATUS_FAILURE);
        m = &this->choice.tms_message->choice.clearMessage;
        break;
#endif
    case E_RNC_ASN1_OBJ_TYPE_Message_t:
        m = (this->choice.message);
        break;
    default:
        /* no warn... */
        break;
    }

    if( ( NULL != m ) && ( m->messageId != NULL ) )
    {
        *message_id = *(m->messageId);
        if( ILLEGAL_MESSAGE_ID == *message_id )
        {
            DIAG_LOG_WARN(g_rnc_diag_handle, ("message_id:0x%08X", ILLEGAL_MESSAGE_ID));
            /* may be change the ILLEGAL_MESSAGE_ID to 0xDeadBeef ? */
        }
    }
    else
    {
        *message_id = ILLEGAL_MESSAGE_ID;
    }
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetMessageBody(const RNC_ASN1_PLUGIN *this, uint8_t **body, int *body_size)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    Message_t        *m = NULL;

    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_ClrMsgGetMessageBody");
    
#ifndef USE_CLEAR_TmsMessage
    E_AB_SET(E_RNC_ASN1_OBJ_TYPE_TmsMessage_t!=this->type, status, RNC_MSG_STATUS_FAILURE);
#endif

    switch( this->type )
    {
#ifdef USE_CLEAR_TmsMessage
    case E_RNC_ASN1_OBJ_TYPE_TmsMessage_t:
        E_SET(this->choice.tms_message->present == TmsMessage_PR_clearMessage,status,RNC_MSG_STATUS_FAILURE);
        m = &(this->choice.tms_message->choice.clearMessage);
        break;
#endif
    case E_RNC_ASN1_OBJ_TYPE_Message_t:
        m = (this->choice.message);
        break;
    default:
        /* no warn... */
        break;
    }

    E_SET(NULL != m,status,RNC_MSG_STATUS_FAILURE);
    *body_size = m->payload.size;
    *body = m->payload.buf;

E_EXIT:
    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetFunctionId(const RNC_ASN1_PLUGIN *this, uint32_t *function_id)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    Message_t        *m = NULL;
    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_ClrMsgGetFunctionId");
    
#ifndef USE_CLEAR_TmsMessage
    E_AB_SET(E_RNC_ASN1_OBJ_TYPE_TmsMessage_t!=this->type, status, RNC_MSG_STATUS_FAILURE);
#endif

    switch( this->type )
    {
#ifdef USE_CLEAR_TmsMessage
    case E_RNC_ASN1_OBJ_TYPE_TmsMessage_t:
        E_SET(this->choice.tms_message->present == TmsMessage_PR_clearMessage,status,RNC_MSG_STATUS_FAILURE);
        m = &(this->choice.tms_message->choice.clearMessage);
        break;
#endif
    case E_RNC_ASN1_OBJ_TYPE_Message_t:
        m = (this->choice.message);
        break;
    default:
        /* no warn... */
        break;
    }

    E_SET(NULL != m,status,RNC_MSG_STATUS_FAILURE);
    *function_id = (uint32_t)m->serviceId;
    
E_EXIT:
    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetSTBId(const RNC_ASN1_PLUGIN *this,uint32_t *device_id)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_FAILURE;
    Message_t        *m = NULL;
    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_ClrMsgGetSTBId");

#ifndef USE_CLEAR_TmsMessage
    E_AB_SET(E_RNC_ASN1_OBJ_TYPE_TmsMessage_t!=this->type, status, RNC_MSG_STATUS_FAILURE);
#endif
    switch( this->type )
    {
#ifdef USE_CLEAR_TmsMessage
    case E_RNC_ASN1_OBJ_TYPE_TmsMessage_t:
        E_CND(this->choice.tms_message->present == TmsMessage_PR_clearMessage);
        m = &(this->choice.tms_message->choice.clearMessage);
        break;
#endif
    case E_RNC_ASN1_OBJ_TYPE_Message_t:
        m = (this->choice.message);
        break;
    default:
        /* no warn... */
        break;
    }

    E_CND(NULL != m);
    if( NULL != m->addressing )
    {
        switch( m->addressing->present )
        {
        case Addressing_PR_deviceId:
            *device_id = (uint32_t)(m->addressing->choice.deviceId);
            status = RNC_MSG_STATUS_OK;
            break;
        case Addressing_PR_profileId:
            /* silence */
            break;
        default:
            /*
            case Addressing_PR_NOTHING:
            case Addressing_PR_smallDeviceBitmap:
            case Addressing_PR_largeDeviceBitmap:
            case Addressing_PR_profileExpression:
            default:
            */
            DIAG_LOG_WARN(g_rnc_diag_handle, ("Unsupported/undefined addressing type:%d!", m->addressing->present));
            break;
        }
    }

E_EXIT:
    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetProfileId(const RNC_ASN1_PLUGIN *this,uint16_t *profile_id)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_FAILURE;
    Message_t       *m = NULL;
    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_ClrMsgGetProfileId");

    #ifndef USE_CLEAR_TmsMessage
    E_AB_SET(E_RNC_ASN1_OBJ_TYPE_TmsMessage_t!=this->type, status, RNC_MSG_STATUS_FAILURE);
    #endif
    switch( this->type )
    {
#ifdef USE_CLEAR_TmsMessage
    case E_RNC_ASN1_OBJ_TYPE_TmsMessage_t:
        E_CND(this->choice.tms_message->present == TmsMessage_PR_clearMessage);
        m = &(this->choice.tms_message->choice.clearMessage);
        break;
#endif
    case E_RNC_ASN1_OBJ_TYPE_Message_t:
        m = (this->choice.message);
        break;
    default:
        /* no warn... */
        break;
    }

    E_CND(NULL != m);
    if( NULL != m->addressing )
    {
        switch( m->addressing->present )
        {
        case Addressing_PR_profileId:
            *profile_id = (uint32_t)(m->addressing->choice.profileId);
            status = RNC_MSG_STATUS_OK;
            break;
        case Addressing_PR_deviceId:
            /* silence */
            break;
        default:
            /*
            case Addressing_PR_NOTHING:
            case Addressing_PR_smallDeviceBitmap:
            case Addressing_PR_largeDeviceBitmap:
            case Addressing_PR_profileExpression:
            default:
            */
            DIAG_LOG_WARN(g_rnc_diag_handle, ("Unsupported/undefined addressing type:%d!", m->addressing->present));
            break;
        }
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("undefined addressing"));
    }
E_EXIT:
    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetToken(const RNC_ASN1_PLUGIN *this, uint8_t **token, int *token_size)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_FAILURE;
    Message_t        *m = NULL;
    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_ClrMsgGetMessageId");

#ifndef USE_CLEAR_TmsMessage
    E_AB_SET(E_RNC_ASN1_OBJ_TYPE_TmsMessage_t!=this->type, status, RNC_MSG_STATUS_FAILURE);
#endif
    switch( this->type )
    {
#ifdef USE_CLEAR_TmsMessage
    case E_RNC_ASN1_OBJ_TYPE_TmsMessage_t:
        E_CND(this->choice.tms_message->present == TmsMessage_PR_clearMessage);
        m = &(this->choice.tms_message->choice.clearMessage);
        break;
#endif
    case E_RNC_ASN1_OBJ_TYPE_Message_t:
        m = (this->choice.message);
        break;
    default:
        /* no warn... */
        break;
    }

    E_CND(NULL != m);

    if( NULL != m->acknowledgementToken )
    {
        *token_size = (m->acknowledgementToken)->size;
        *token = (m->acknowledgementToken)->buf;
        status = RNC_MSG_STATUS_OK;
    }

E_EXIT:
    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_SgnMsgGetMessageBody(const RNC_ASN1_PLUGIN *this, int *body_size, uint8_t **body)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_SgnMsgGetMessageBody");
    
    if( E_RNC_ASN1_OBJ_TYPE_TmsMessage_t == this->type )
    {
        E_SET(this->choice.tms_message->present == TmsMessage_PR_signedMessage,status,RNC_MSG_STATUS_FAILURE);
        *body_size = this->choice.tms_message->choice.signedMessage.message.size;
        *body = this->choice.tms_message->choice.signedMessage.message.buf;
    }
    else
    {
        status = RNC_MSG_STATUS_FAILURE;
    }

E_EXIT:
    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_ASN1_PLUGIN_SgnMsgGetSigningInfo(const RNC_ASN1_PLUGIN *this, SchemaId_t *schema, long *padding_length)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_SgnMsgGetSigningInfo");
    
    if( E_RNC_ASN1_OBJ_TYPE_TmsMessage_t == this->type )
    {
        E_SET(this->choice.tms_message->present == TmsMessage_PR_signedMessage,status,RNC_MSG_STATUS_FAILURE);

        *schema = this->choice.tms_message->choice.signedMessage.signingInfo.schema;
        *padding_length = this->choice.tms_message->choice.signedMessage.signingInfo.paddingLength;
    }
    else
    {
        status = RNC_MSG_STATUS_FAILURE;
    }
    
E_EXIT:
    return status;
}

RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetInitiationTime(const RNC_ASN1_PLUGIN *this, SYSTEMTIME_TIMEDATE *timedate, uint16_t *millisecond)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    Message_t       *m = NULL;
    unsigned long   unix_time;
    int             i = 0;
    long            temp;  
    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_ClrMsgGetInitiationTime");

#ifndef USE_CLEAR_TmsMessage
    E_AB_SET(E_RNC_ASN1_OBJ_TYPE_TmsMessage_t!=this->type, status, RNC_MSG_STATUS_FAILURE);
#endif
    switch( this->type )
    {
#ifdef USE_CLEAR_TmsMessage
    case E_RNC_ASN1_OBJ_TYPE_TmsMessage_t:
        E_CND(this->choice.tms_message->present == TmsMessage_PR_clearMessage);
        m = &(this->choice.tms_message->choice.clearMessage);
        break;
#endif
    case E_RNC_ASN1_OBJ_TYPE_Message_t:
        m = (this->choice.message);
        break;
    default:
        /* no warn... */
        break;
    }

    E_CND(NULL != m);
    if( NULL != m->initiation )
    {
        unix_time = MJD2UNIXTIME(m->initiation);
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("undefined Initiation Time"));
        unix_time = 0;
    }
    *millisecond = 0; 
    if ( NULL != m->attributes )
    {
        for( i=0; i < m->attributes->list.count; i++ )
        {
            if ( NULL != m->attributes->list.array[i] &&
                 0 == asn_INTEGER2long( &m->attributes->list.array[i]->tag, &temp ) )
            {
                if ( temp == 0x0001 )
                {
                    if ( m->attributes->list.array[i]->value.size >= 2 )
                    {
                        *millisecond = ( (uint16_t)m->attributes->list.array[i]->value.buf[0] << 8 ) |
                                         m->attributes->list.array[i]->value.buf[1];
                        DIAG_LOG_INFO(g_rnc_diag_handle, ("Initiation time milli seconds: %04X", *millisecond));
                    }
                    else 
                    {
                        DIAG_LOG_INFO(g_rnc_diag_handle, ("Incorrect intitiation time millisecond buffer size"));
                    }
                    break;
                }
            }
        }
    }

    *timedate = RNC_UTILS_UnixTime2SystemTime(unix_time);
E_EXIT:
    return status;
}

RNC_MSG_STAT RNC_ASN1_PLUGIN_ClrMsgGetExpirationTime(const RNC_ASN1_PLUGIN *this, SYSTEMTIME_TIMEDATE *timedate)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    Message_t       *m = NULL;
    time_t          unix_time;
    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_ClrMsgGetExpirationTime");

#ifndef USE_CLEAR_TmsMessage
    E_AB_SET(E_RNC_ASN1_OBJ_TYPE_TmsMessage_t!=this->type, status, RNC_MSG_STATUS_FAILURE);
#endif
    switch( this->type )
    {
#ifdef USE_CLEAR_TmsMessage
    case E_RNC_ASN1_OBJ_TYPE_TmsMessage_t:
        E_CND(this->choice.tms_message->present == TmsMessage_PR_clearMessage);
        m = &(this->choice.tms_message->choice.clearMessage);
        break;
#endif
    case E_RNC_ASN1_OBJ_TYPE_Message_t:
        m = (this->choice.message);
        break;
    default:
        /* no warn... */
        break;
    }

    E_CND(NULL != m);
    if( NULL != m->expiration )
    {
        unix_time = MJD2UNIXTIME(m->expiration);
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("undefined Expiration Time"));
        unix_time = 0;
    }
    *timedate = RNC_UTILS_UnixTime2SystemTime(unix_time);
E_EXIT:
    return status;
}

/*lint -save -e818*/
void RNC_ASN1_PLUGIN_Dump(RNC_ASN1_PLUGIN *this)
{
    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_Dump");
#if IS_DIAG_OUTPUT
#if 0
    switch( this->type )
    {
    case E_RNC_ASN1_OBJ_TYPE_TmsMessage_t:
        switch( this->choice.tms_message->present )
        {
        case TmsMessage_PR_clearMessage:
            DIAG_LOG_INFO(g_rnc_diag_handle,("Clear TmsMessage!"));
            this->choice.tms_message->choice.clearMessage.serviceId
            this->choice.tms_message->choice.clearMessage.
            this->choice.tms_message->choice.clearMessage.
            this->choice.tms_message->choice.clearMessage.
            this->choice.tms_message->choice.clearMessage.
            this->choice.tms_message->choice.clearMessage.
            this->choice.tms_message->choice.clearMessage.
            /* .............. */
            break;
        case TmsMessage_PR_signedMessage:
            DIAG_LOG_INFO(g_rnc_diag_handle,("Signed TmsMessage!"));
            /* .............. */
            break;
        default:
            DIAG_LOG_INFO(g_rnc_diag_handle, ("No components present. TmsMessage_PR_NOTHING"));
            break;
        }
        break;
    case E_RNC_ASN1_OBJ_TYPE_Message_t:
        DIAG_LOG_INFO(g_rnc_diag_handle,("Clear Message!"));
        /* .............. */
        break;
    default:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("No components present. UNDEF"));
        break;
    }
#endif
#endif
}
/*lint -save +e818*/

/*====================================================================================================*/
static void asn_free(asn_TYPE_descriptor_t *d,void* p)
{
    if( NULL != p ) ASN_STRUCT_FREE((*d),p);
}

typedef struct PER_USER_DATA_tag
{
    uint8_t    *asn1buf;
    int        reslen;
} PER_USER_DATA;

static int per2buffer(const void *buffer, size_t size, void* userdata)
{
    PER_USER_DATA *p = (PER_USER_DATA*)userdata;
    DIAG_DECLARE_FUNCTION("per2buffer");

    E_CND(0u<size);
    E_CND(NULL!=p);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Add %u byte[s] to 0x%08X[%u]", (p->reslen>0u)?size:(size+1), p->asn1buf, p->reslen));

    if( 0u < p->reslen )
    {
        E_CND(0u<p->reslen);
        p->asn1buf = (uint8_t*)RNC_UTILS_ReAlloc( p->asn1buf, p->reslen + size );
        E_CND(NULL!=p->asn1buf);
    }
    else
    {
        E_CND(0u==p->reslen);
        p->asn1buf = (uint8_t*)RNC_UTILS_Alloc( size + 1 );
        E_CND(NULL!=p->asn1buf);
        p->asn1buf[ 0 ] = ASN1_PROTOCOL; /* add protocol */
        p->reslen = 1;
    }

    memcpy( &(p->asn1buf[ p->reslen ]), buffer, size );
    p->reslen += size;

E_EXIT:
    return 0;
}

int RNC_ASN1_CreateASN1(uint32_t destinationID, TMS_MSG_TARGET_ID function_id, int payload_size, uint8_t *payload, uint8_t **asn1payload)
{
    RNC_MSG_STAT            status = RNC_MSG_STATUS_OK;
    int                        maxlen = 0;
    int                        reslen = 0;
    char                    strDestinationID[ STB_ID_STR_LEN ];
    char                    *xer = NULL;
    char                    *xerFormatI = "<TmsMessage><clearMessage><serviceId>%d</serviceId><addressing><deviceId>%s</deviceId></addressing><payload>";
    char                    *xerFormatII = "</payload></clearMessage></TmsMessage>";
    int                        i;
    asn_TYPE_descriptor_t    *dsc = &asn_DEF_TmsMessage;
    asn_dec_rval_t            dec_rv;
    asn_enc_rval_t            enc_rv;
    void                    *pMsg = NULL;
    PER_USER_DATA            userdata = { NULL, 0 };
    DIAG_DECLARE_FUNCTION("RNC_ASN1_CreateASN1");

    (void)snprintf( strDestinationID, STB_ID_STR_LEN - 1,
                    ( 0 == RNC_UTILS_GetUseCpeIdFixedFormat10Digits() ) ? "%u" : "%010u", (uint32_t)destinationID );
    /* create XER */
    maxlen = strlen(xerFormatI) - 2 * strlen("%A") + 5 /* funcID */ + strlen( strDestinationID ) + 2 * payload_size /* octect string */ + strlen( xerFormatII ) + 1;

    xer = RNC_UTILS_Alloc( maxlen );
    E_SET(NULL!=xer,status,RNC_MSG_STATUS_FAILURE);

    reslen = 0;
    reslen += snprintf( xer, maxlen, xerFormatI,
                        function_id,
                        strDestinationID );
    E_SET(reslen<maxlen,status,RNC_MSG_STATUS_FAILURE);

    for( i = 0; i < payload_size; i++ )
    {
        reslen += snprintf( &(xer[ reslen ]), maxlen, "%02x", payload[ i ] );
        E_SET(reslen<maxlen,status,RNC_MSG_STATUS_FAILURE);
    }
    E_SET((reslen+strlen(xerFormatII))<maxlen,status,RNC_MSG_STATUS_FAILURE);
    reslen += snprintf( &(xer[ reslen ]), maxlen, xerFormatII );

    /* XER to asn1 */
    dec_rv = xer_decode( NULL, dsc, (void**)&pMsg, xer, reslen );
    E_SET(RC_OK==dec_rv.code,status,RNC_MSG_STATUS_FAILURE);
    E_SET(NULL!=pMsg,status,RNC_MSG_STATUS_FAILURE);

    enc_rv = uper_encode( dsc, pMsg, per2buffer, &userdata );
    E_SET(-1!=enc_rv.encoded,status,RNC_MSG_STATUS_FAILURE);

E_EXIT:
    if( pMsg )
    {
        asn_free( dsc, pMsg );
    }
    RNC_UTILS_CheckFreeSetNull( (void**)&xer );
    if( !IS_OK(status) )
    {
        userdata.reslen = 0;
        RNC_UTILS_CheckFreeSetNull( (void**)&userdata.asn1buf );
    }
    (*asn1payload) = userdata.asn1buf;
    return userdata.reslen;
}

RNC_MSG_STAT RNC_ASN1_PLUGIN_Encode( RNC_ASN1_ENC_PLUGIN *this,
        uint16_t functionID, unsigned long messageID, uint8_t *msg, uint32_t msg_size )
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    asn_enc_rval_t      rval; /* Decoder return value */
    TmsMessage_t        tms_message;
    UInt32_t            ExpectedEncodeBufferSize = 0;
    uint8_t  *temp_msg     = NULL;
    uint32_t temp_msg_size = 0;

    DIAG_DECLARE_FUNCTION("RNC_ASN1_PLUGIN_Encode");

/* ASN1 encoding is failing for the payload size from 127 to 255 bytes, temporarily added padding for these range */
    if ((127 < msg_size) && (256 > msg_size))
    {
        temp_msg_size = msg_size + (256 - msg_size);
        temp_msg      = (uint8_t *)malloc(temp_msg_size);

        if (NULL != temp_msg)
        {
            memset(temp_msg, 0, temp_msg_size);
            memcpy(temp_msg, msg, msg_size);

            msg      = temp_msg;
            msg_size = temp_msg_size;
        }
        else
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("malloc() failed, size[%d]\n", temp_msg_size));
        }
    }

    memset(&tms_message, 0x00, sizeof(tms_message));

    /* Its calculating approximate buffer size, not actual encoded size */
    /* Member present flag */
    ExpectedEncodeBufferSize += 1;

    tms_message.present = TmsMessage_PR_clearMessage;
    tms_message.choice.clearMessage.serviceId = functionID;

    ExpectedEncodeBufferSize += sizeof(functionID);

    tms_message.choice.clearMessage.messageId = &messageID;
    ExpectedEncodeBufferSize += sizeof(messageID);

    /* NEED TO CHECK */
    /* Addressing, Acknowledgemenmt, Attributes values */

    /* Payload */
    tms_message.choice.clearMessage.payload.buf  = msg;
    tms_message.choice.clearMessage.payload.size = msg_size;
    if(msg_size <= 0xFF )
    {
        ExpectedEncodeBufferSize += 1;
    }
    else if(msg_size <= 0xFFFF )
    {
        ExpectedEncodeBufferSize += 2;
    }
    else if(msg_size <= 0xFFFFFF )
    {
        ExpectedEncodeBufferSize += 3;
    }
    else if(msg_size <= 0xFFFFFFFF )
    {
        ExpectedEncodeBufferSize += 4;
    }

    ExpectedEncodeBufferSize += msg_size;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Buffer to allocate for encoding : %d", ExpectedEncodeBufferSize));

    this->buffer = RNC_UTILS_Alloc((ExpectedEncodeBufferSize+1));

    if( this->buffer != NULL )
    {
        /* fill the protocol type */
        this->buffer[0]   = ASN1_PROTOCOL;
        this->encodedSize = 1;
        this->size        = ExpectedEncodeBufferSize + 1;

        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_ASN1_PLUGIN_Encode UPER Encode Start"));

        /* Deserialize the message header - unsigned PER */
        /* Its a blocking call, at end the buffer have encoded data if it succeeds */
        rval = uper_encode(&asn_DEF_TmsMessage, &tms_message, RNC_ASN1_PLUGIN_EncodeBufferCB, this);

        if(rval.encoded <= 0 )
        {
            RNC_ASN1_PLUGIN_Encode_Free(this);
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("ASN1 Encode Failed....element %s", rval.failed_type->name ));
            status = RNC_MSG_STATUS_FAILURE;
        }
        else
        {
            DIAG_LOG_INFO(g_rnc_diag_handle,("ASN1 Encode SUCCESS...No of bytes encoded %d", this->size ));
        }
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Encode Buffer allocation failed\n"));
        status = RNC_MSG_STATUS_FAILURE;
    }

E_EXIT:
    if (NULL != temp_msg)
    {
        free(temp_msg);
        temp_msg = NULL;
    }

    LOG_F_ENDED(status);

    return status;
}

void RNC_ASN1_PLUGIN_Encode_Free(RNC_ASN1_ENC_PLUGIN *this)
{
    do{
        if(NULL!=this->buffer)
        {
            RNC_UTILS_CheckFreeSetNull((void**)(&this->buffer));
        }
        else
        {
            PRINT_NULL_POINTER_ERROR;
        }
    }while(0);
}

static int RNC_ASN1_PLUGIN_EncodeBufferCB(const void *buffer, size_t size, void *key)
{
    RNC_ASN1_ENC_PLUGIN *this = (RNC_ASN1_ENC_PLUGIN *)key;

    if(this->size < (this->encodedSize + size))
        return -1;  /* Data exceeds the available buffer size */

    memcpy((this->buffer+this->encodedSize), buffer, size);

    this->encodedSize += size;

    return 0;
}

