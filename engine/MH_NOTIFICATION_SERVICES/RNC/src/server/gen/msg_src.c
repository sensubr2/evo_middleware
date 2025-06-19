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

#include <stdio.h>
#include <ctype.h>

#include "msg_src.h"
#include "TmsMessage.h"
#include "rnc_mt.h"
#include "msg_box_db.h"
#include "adptr_mngr.h"
#include "profile_based_filter.h"

#include "rnc_cfg_common.h"
#include "rnc_network_mngr.h"
#define BG_TRACE false /* true */
#define DUMP_BEFORE_AFTER_VGC_APSEC_VALIDATE_MESSAGE false /* true */
#include "rnc_err.h"
#include "asn1_plugin.h"

#ifndef RNC_DISABLE_SIGNED_MESSAGES
#include "vgc_apsec.h"
#endif

#include "rnc_utils.h"
#include "systemtime.h"

#define RNC_MSGSRC_MAGIC_NUMBER (0x600DFACE)

#define SECURITY_DESC_SIZE (16u)

/*We keep the STB id even before RNC was initialized*/
static uint32_t g_stb_id = 0u;
/* ID used for unique filtering, could be stb_id/Scms_id/viewing card id */
static uint32_t g_unique_id = 0u;

/*reference to MSGSRC_CONTEXT class (=singleton) will be allocated during the initialization*/
static MSGSRC_CONTEXT *context = NULL;

typedef struct IP_CLIENT_4_FORWARDER_tag
{   
    /* For fixing Warning Type -[-Wint-to-pointer-cast] */
    #ifdef  ENABLE_LP64_SUPPORT
      uintptr_t              CPEID;
    #else
    uint32_t                CPEID;
    #endif /* ENABLE_LP64_SUPPORT */
    bool                    add;
    SYSTEMTIME_TIMEDATE     expiration;
}IP_CLIENT_4_FORWARDER;

static IP_CLIENT_4_FORWARDER frwrdr_buff[ MAX_IP_CLIENTS ];
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static void RNC_SRC_MessageReceiveCb(uint8_t *msg,uint32_t msg_size, uint32_t prv_data, uint32_t f_id); /*!< @brief implementation of RNC_MSG_SRC_RECIEVER_CB*/
#ifndef RNC_DISABLE_SIGNED_MESSAGES
static void RNC_SRC_ReceiveSignedASN1(const uint8_t *msg,uint32_t msg_size, uint32_t asn1_input_type, uint32_t delivered_via, uint32_t f_id);
#endif
static void RNC_SRC_ReceiveClearASN1(const uint8_t *msg,uint32_t msg_size, uint32_t asn1_input_type, uint32_t delivered_via, uint32_t f_id);
static void RNC_SRC_UpdateCb(void *data, size_t len);
static void RNC_SYSTEMTIME_TIME_LISTENER(SYSTEMTIME_TIMEDATE systemtime, uint32_t user_tag);
static void timeAvailable(void *data, size_t dataLen);
static SYSTEM_STATUS RNC_SRC_SetIPclientForForwardingCb(void *data);
static RNC_MSG_STAT RMC_MSG_SRC_ToForwardBuff(IP_CLIENT_4_FORWARDER *ipc4f);
/*===========================================================================*/
/*                                                  Implementation                                                                        */
/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_Init(void)
{
    RNC_MSG_STAT            status = RNC_MSG_STATUS_OK;
    static MSGSRC_CONTEXT    rnc_msgsrc;
    SYSTEMTIME_TIMEDATE     systemtime;
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_Init");

    memset( &frwrdr_buff[ 0 ], 0, sizeof(frwrdr_buff) );
    /*TODO: consider dynamic allocation*/
    memset( &rnc_msgsrc, 0, sizeof(MSGSRC_CONTEXT) );
    context = &rnc_msgsrc;

    context->deliverMsgCb = RNC_SRC_MessageReceiveCb;

    /*Initialize the adapters*/
    status = RNC_ADPTR_MNGR_Init( context ); E_AB(status);

    /*Initialize the VGV*/
#ifndef RNC_DISABLE_SIGNED_MESSAGES
    (void)VGC_APSEC_Init();
#endif /* RNC_DISABLE_SIGNED_MESSAGES */

    if( IS_OK(SYSTEMTIME_GetTime( &systemtime ) ) )
    {
        RNC_SYSTEMTIME_TIME_LISTENER( systemtime, 0U );
    }
    else
    {
        status = SYSTEMTIME_RegisterTimeListener( RNC_SYSTEMTIME_TIME_LISTENER, 0U ); E_AB(status);
        context->is_systemtime_listener_reg = true;
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(status);
    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_Term(void)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_Term");

    if( true == context->is_systemtime_listener_reg )
    {
        (void)SYSTEMTIME_UnregisterTimeListener( RNC_SYSTEMTIME_TIME_LISTENER );
        context->is_systemtime_listener_reg = false;
        context->is_time_available = false;
    }

    if ( NULL != context->xmpp_configuration )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&context->xmpp_configuration->broadcaster );
        RNC_UTILS_CheckFreeSetNull( (void**)&context->xmpp_configuration->connectionManagerAddress );
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
        RNC_UTILS_CheckFreeSetNull( (void**)&context->xmpp_configuration->pubsubNodes);
#endif

    }
    RNC_UTILS_CheckFreeSetNull( (void**)&context->xmpp_configuration );

    RNC_UTILS_CheckFreeSetNull( (void**)&context->url_buf );
    RNC_UTILS_CheckFreeSetNull( (void**)&context->stb_id_str_buf );

    status = RNC_ADPTR_MNGR_Term( context );

#ifndef RNC_DISABLE_SIGNED_MESSAGES
    /*Terminate the VGV*/
    (void)VGC_APSEC_Term();
#endif
    context = NULL;
    LOG_F_ENDED(status);
    return status;
}

bool RNC_MSGSRC_IsTimeAvaileble(void)
{
    return ( NULL != context ) ? context->is_time_available : false;
}

static void RNC_SYSTEMTIME_TIME_LISTENER(SYSTEMTIME_TIMEDATE systemtime, uint32_t user_tag)
{
    DIAG_DECLARE_FUNCTION("RNC_SYSTEMTIME_TIME_LISTENER");
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));

    if( ( NULL != context ) && ( false == context->is_time_available ) )
    {
        (void)RNC_MT_CallByRef(timeAvailable, NULL);
    }
}

static void timeAvailable(void *data, size_t dataLen)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    RNC_ADPTR_NFY       nfy;
	/* For fixing Warning Type -[-Wint-to-pointer-cast] */
    #ifdef  ENABLE_LP64_SUPPORT
	uintptr_t            CPEID_list[ MAX_IP_CLIENTS ];
	#else
    uint32_t            CPEID_list[ MAX_IP_CLIENTS ];
	#endif /* ENABLE_LP64_SUPPORT */
    uint8_t                numCPEIDs;
    uint8_t                i;
    DIAG_DECLARE_FUNCTION("timeAvailable");

    context->is_time_available = true;
    nfy.type = E_RNC_ADPTR_NFY_TYPE_TIME_AVAILABLE;
    nfy.val = (RNC_ADPTR_NFY_VAL)0;
    RNC_ADPTR_MNGR_Notify( context, nfy );
    RNC_MSGBOX_DB_GetImp()->timeAvailable();

    if( RNC_UTILS_GetForwarderEnable() )
    {
        /* Hmm buffering ... */
        for( i = 0u; i < MAX_IP_CLIENTS; i++ )
        {
            if( frwrdr_buff[ i ].CPEID != 0u )
            {
                /* add buffered to DB */
                (void)RNC_MSGSRC_SetIPclientForForwarding( frwrdr_buff[ i ].add, frwrdr_buff[ i ].CPEID );
                frwrdr_buff[ i ].CPEID = 0u;
               }
        }
        /* setup forwarding */
        numCPEIDs = MAX_IP_CLIENTS;
        status = RNC_MSGBOX_DB_GetImp()->getAllIPclient4Forwarding( CPEID_list, &numCPEIDs ); E(status);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("setup forwarding, numCPEIDs:%u", numCPEIDs));
        for( i = 0u; i < numCPEIDs; i++ )
        {
            nfy.type = E_RNC_ADPTR_NFY_TYPE_ADD_IP_CLIENT_FOR_FORWARD;
            nfy.val = (RNC_ADPTR_NFY_VAL)CPEID_list[ i ];
            RNC_ADPTR_MNGR_Notify( context, nfy );
        }
    }

E_EXIT:
    return;
}

/*===========================================================================*/
static void RNC_SRC_MessageReceiveCb(uint8_t *msg, uint32_t msg_size, uint32_t prv_data, uint32_t f_id)
{
    uint8_t                        protocol;
    uint8_t*                    buf = msg;
    ASN1_INPUT_TYPE                asn1_input_type;
    DIAG_DECLARE_FUNCTION("RNC_SRC_MessageReceiveCb");

    /* TODO. According to DSN-003: "If the message is being delivered via a non-MPEG mechanism,
                                    the payload will consist of one byte indicating the protocol
                                    version, followed by the PER-encoded TmsMessage object."

    thus  here you should check mechanism of delivering...  Use prv_data? */

    /* this message delivered via a non-MPEG mechanism -- UDP, HTTP etc. */

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. msg 0x%08X, prv_data 0x%08X", buf, prv_data));

    RNC_UTILS_DumpBuffer("received message", msg, msg_size);

    protocol = msg[ 0 ];
    msg_size--;
    buf = &( msg[ 1 ] );
    switch( prv_data )
    {
    case RNC_MSG_DELIVERED_VIA_NON_MPEG_MECHANISM:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Msg delivered via non mpeg mechanism"));
        switch( protocol )
        {
        case ASN1_PROTOCOL:
            asn1_input_type = ( 0u == ( buf[ 0 ] & 0x80u ) ) ? E_ASN1_INPUT_TYPE_SIGNED : E_ASN1_INPUT_TYPE_CLEAR;
            switch( asn1_input_type )
            {
#ifndef RNC_DISABLE_SIGNED_MESSAGES
            case E_ASN1_INPUT_TYPE_SIGNED:
                RNC_SRC_ReceiveSignedASN1( buf, msg_size, asn1_input_type, prv_data, f_id );
                break;
#endif
            case E_ASN1_INPUT_TYPE_CLEAR:
                if( RNC_UTILS_AllowUnsignedMsgViaIP() )
                {
                    RNC_SRC_ReceiveClearASN1( buf, msg_size, asn1_input_type, prv_data, f_id );
                }
                else
                {
                    DIAG_LOG_WARN(g_rnc_diag_handle, ("Clear messages disallowed..."));
                }
                break;
            default:
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("unsupported asn1 input type [%d]...", asn1_input_type));
            }
            break;
/*
        case XML1_PROTOCOL:
            XML1_Dump( (const XML1_OBJ_H)msg );
            break;
*/
        default:
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("unsupported protocol [%d]...", protocol));
            break;
        }
        break;
    case RNC_MSG_DELIVERED_VIA_MPEG_MECHANISM:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Msg delivered via DVB"));
        switch( protocol )
        {
        case ASN1_PROTOCOL:
            asn1_input_type = ( 0u == ( buf[ 0 ] & 0x80u ) ) ? E_ASN1_INPUT_TYPE_SIGNED : E_ASN1_INPUT_TYPE_CLEAR;
            switch( asn1_input_type )
            {
#ifndef RNC_DISABLE_SIGNED_MESSAGES
            case E_ASN1_INPUT_TYPE_SIGNED:
                RNC_SRC_ReceiveSignedASN1( buf, msg_size, asn1_input_type, prv_data, f_id );
                break;
#endif
            case E_ASN1_INPUT_TYPE_CLEAR:
                RNC_SRC_ReceiveClearASN1( buf, msg_size, asn1_input_type, prv_data, f_id );
                break;
            default:
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("unsupported asn1 input type [%d]...", asn1_input_type));
                break;
            }
            break;
        default:
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("unsupported protocol [%d]...", protocol));
            break;
        }
        break;
    case RNC_MSG_DELIVERED_VIA_FORWARDER:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Msg delivered via FORWARDER"));
        switch( protocol )
        {
        case ASN1_PROTOCOL:
            asn1_input_type = ( 0u == ( buf[ 0 ] & 0x80u ) ) ? E_ASN1_INPUT_TYPE_SIGNED : E_ASN1_INPUT_TYPE_CLEAR;
            switch( asn1_input_type )
            {
            case E_ASN1_INPUT_TYPE_CLEAR:
                RNC_SRC_ReceiveClearASN1( buf, msg_size, asn1_input_type, prv_data, f_id );
                break;
            default:
                DIAG_LOG_ERROR(g_rnc_diag_handle, ("unsupported asn1 input type [%d]...", asn1_input_type));
                break;
            }
            break;
        default:
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("unsupported protocol [%d]...", protocol));
            break;
        }
        break;
    default:
        DIAG_LOG_FATAL(g_rnc_diag_handle, ("ONLY RNC_MSG_DELIVERED_VIA_NON_MPEG_MECHANISM implemented"));
        break;
    }
    return;
}

/*===========================================================================*/
#ifndef RNC_DISABLE_SIGNED_MESSAGES
static void RNC_SRC_ReceiveSignedASN1(const uint8_t *msg, uint32_t msg_size, uint32_t asn1_input_type, uint32_t delivered_via, uint32_t f_id)
{
    RNC_MSG_STAT                status = RNC_MSG_STATUS_OK;
    uint32_t                    body_size = 0;
    uint8_t                     *body = NULL;
    SchemaId_t                  schema = 0;
    uint8_t                     msg_type;
    long                        padding_length = 0;
    uint8_t                     security_desc[ SECURITY_DESC_SIZE ];
    uint8_t                        *security_desc_p = NULL;
    uint32_t                    security_desc_size = 0u;
    uint32_t                    len;
    uint32_t                    i = 0, n;
    uint8_t                     balance;
    DIAG_DECLARE_FUNCTION("RNC_SRC_ReceiveSignedASN1");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_CND(NULL!=msg);
    E_CND(3<msg_size);
    msg_type = msg[ i ] & 0x80u;

    switch( msg_type )
    {
    case 0: /* signed msg */
        schema = (SchemaId_t)( ( msg[ i ] & 0x78u ) >> 3u );
        padding_length = (long)( ( msg[ i ] & 0x07u ) << 5u );
        i++;
        padding_length = padding_length | (long)( ( msg[ i ] & 0xF8u ) >> 3u );

        /* security_desc for Decrypt the message */
        security_desc_p = (uint8_t *)&security_desc[ 0 ];
        /* The first tag */
        *security_desc_p = VGC_APSEC_SECURITY_SCHEME_DESC_TAG;
        security_desc_p = security_desc_p + 1;
        security_desc_size += 1u;
        /*The length*/
        *security_desc_p = 4u;
        security_desc_p = security_desc_p + 1;
        security_desc_size += 1u;
        /*The data*/
        len = (uint32_t)RNC_UTILS_LongTo4bytes((unsigned long)schema,security_desc_p);
        security_desc_p += len;
        security_desc_size += len;

        /* The second tag */
        *security_desc_p = VGC_APSEC_PADDING_SCHEME_DESC_TAG;
        security_desc_p = security_desc_p + 1;
        security_desc_size += 1u;
        /*The length*/
        *security_desc_p = 4u;
        security_desc_p = security_desc_p + 1;
        security_desc_size += 1u;
        /*The data*/
        len = (uint32_t)RNC_UTILS_LongTo4bytes((unsigned long)padding_length,security_desc_p);
        security_desc_p += len;
        security_desc_size += len;

        E_AB_CND( SECURITY_DESC_SIZE >= security_desc_size );

        body_size = (uint32_t) ( ( msg[ i ] & 0x07u ) << 5 );
        i++;
        body_size = body_size | (uint32_t)( ( msg[ i ] & 0xF8u ) >> 3 );
        if( body_size & 0x80u ) /* next byte ... */
        {
            E_CND(0==(body_size & 0x40u)); /* body_size -- max 2 byte */
            body_size = body_size & 0x3Fu;
            body_size = body_size << 8;
            body_size = body_size | (uint32_t)( ( msg[ i ] & 0x07u ) << 5 );
            i++;
            body_size = body_size | (uint32_t)( ( msg[ i ] & 0xF8u ) >> 3 );
        }
        balance = ( msg[ i ] & 0x07u ) << 5;
        i++;
        E_CND((msg_size-i)==body_size);

        body = (uint8_t*)RNC_UTILS_Alloc( body_size );
        E_AB_CND(NULL!=body);
        for( n = 0; n < body_size; n++, i++)
        {
            body[ n ] = balance | ( ( msg[ i ] & 0xF8u ) >> 3 );
            balance = ( msg[ i ] & 0x07u ) << 5;
        }

#if (true == DUMP_BEFORE_AFTER_VGC_APSEC_VALIDATE_MESSAGE)
        RNC_UTILS_DumpBuffer( "TMP: security_desc before call VGC_APSEC_ValidateMessage", security_desc, security_desc_size );
        RNC_UTILS_DumpBuffer( "TMP: Body before call VGC_APSEC_ValidateMessage", body, body_size );
#endif
        CALL_EXT_API("VGC_APSEC","VGC_APSEC_ValidateMessage");
        status = VGC_APSEC_ValidateMessage( security_desc,
                                            security_desc_size,
                                            body,
                                            &body_size );
        EXT_API_RET("VGC_APSEC","VGC_APSEC_ValidateMessage",status);
        E(status);

#if (true == DUMP_BEFORE_AFTER_VGC_APSEC_VALIDATE_MESSAGE)
        RNC_UTILS_DumpBuffer( "TMP: Body after call VGC_APSEC_ValidateMessage", body, body_size );
#endif
        RNC_SRC_ReceiveClearASN1( body, body_size, asn1_input_type, delivered_via, f_id );
        break;
    default: /* clear msg */
        DIAG_LOG_WARN(g_rnc_diag_handle, ("Clear message will be droped!"));
        break;
    }

E_EXIT:
    RNC_UTILS_CheckFreeSetNull( (void**)&body );
    return;
}
#endif

/*===========================================================================*/
static void RNC_SRC_ReceiveClearASN1(const uint8_t *msg, uint32_t msg_size, uint32_t asn1_input_type, uint32_t delivered_via, uint32_t f_id)
{
    RNC_MSG_STAT                        status = RNC_MSG_STATUS_OK;
    RNC_ASN1_PLUGIN_MSG_TYPE            message_type = E_RNC_ASN1_PLUGIN_MSG_TYPE_UNDEF;
    uint32_t                            message_id = ILLEGAL_MESSAGE_ID; /*TODO: set to the default value?*/
    uint32_t                            function_id;
    uint32_t                            device_id;
    uint16_t                            profile_id;
    SYSTEMTIME_TIMEDATE                 initiation;
    uint16_t                            initiation_millisecond;
    SYSTEMTIME_TIMEDATE                 expiration;
    uint32_t                            body_size;
    int                                    token_size;
    uint8_t                                *body;
    uint8_t                                *token;
    RNC_MSGBOX_MSG                        *msg_p = NULL; /*refernce to the message structure*/
    RNC_ASN1_PLUGIN                        asn1_obj = { .type = E_RNC_ASN1_OBJ_TYPE_UNDEF };
    bool                                is_message_should_be_free = false;
    bool                                is_need_check_stb_id = false;
    bool                                is_need_check_profile = false;

    bool                                global_msg = false;
    bool                                good_profile = false;
    bool                                good_stb_id = false;
    bool                                good_stb_id_for_forwarding_only = false;
    RNC_ACK_ADPT_ERROR_ITEM                *err_item = NULL;
    RNC_ACK_ADPT_TOKEN_OCTET_STRING        *ack_token = NULL;
    RNC_ASN1_OBJ_TYPE                     type;
    RNC_ADPTR_NFY                       nfy;
    RNC_MSG_TO_FORWARDER_DATA            msg2forwarder;
    uint8_t                                i;
    uint32_t                            CPEID_list[ MAX_IP_CLIENTS ];
    uint8_t                                numCPEIDs;
    DIAG_DECLARE_FUNCTION("RNC_SRC_ReceiveClearASN1");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. msg:0x%08X, msg_size:%d, asn1_input_type:%d", msg, msg_size, asn1_input_type));
    switch( asn1_input_type )
    {
    case E_ASN1_INPUT_TYPE_SIGNED:
        type = E_RNC_ASN1_OBJ_TYPE_Message_t;
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Message_t"));
        break;
    case E_ASN1_INPUT_TYPE_CLEAR:
        type = E_RNC_ASN1_OBJ_TYPE_TmsMessage_t;
        DIAG_LOG_INFO(g_rnc_diag_handle, ("TmsMessage_t"));
        break;
    default:
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("unsupported asn1 input type [%d]...", asn1_input_type));
        E_GO;
        break;
    }

    status = RNC_ASN1_PLUGIN_Construct( &asn1_obj, type, msg, msg_size );
    E(status);

    RNC_ASN1_PLUGIN_Dump(&asn1_obj);

    status = RNC_ASN1_PLUGIN_GetMessageType( &asn1_obj, &message_type );
    E_CND( IS_OK(status) &&
        (E_RNC_ASN1_PLUGIN_MSG_TYPE_UNDEF < message_type ) &&
        (message_type < E_RNC_ASN1_PLUGIN_MSG_TYPE_LAST) );

    /*Filter the message*/
    switch( message_type )
    {
    case E_RNC_ASN1_PLUGIN_MSG_TYPE_CLEAR:
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Clear message. f_id:0x%08X g_stb_id:0x%08X",f_id,g_stb_id));
        device_id = 0;
        /* Message validation */
        if( RNC_UTILS_GetForwardRecipientEnable() )
        {
            /* forward recipient */
            E_CND(UNKNOWN_F_ID == f_id);
            is_need_check_stb_id = true;
            good_stb_id = true;
        }
        else
        {
            /* regular STB */
            /* profile message */
            status = RNC_ASN1_PLUGIN_ClrMsgGetProfileId( &asn1_obj, &profile_id );
            is_need_check_profile = ( RNC_MSG_STATUS_OK == status );
            if( is_need_check_profile )
            {
#ifdef USE_DVB_ADAPTOR
                good_profile = RNC_PBF_CheckProfile( profile_id );
                if( !good_profile )
                {
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("SW filtering. Ignore the message profile_id:%u", profile_id));
                }
#else
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Impossible to filter. Ignore the message profile_id:%u", profile_id));
                good_profile = false;
#endif
            }

            /* unique message */
            if( UNKNOWN_F_ID == f_id )
            {
                /* from IP adapter */
                status = RNC_ASN1_PLUGIN_ClrMsgGetSTBId( &asn1_obj, &device_id );
                is_need_check_stb_id =  ( RNC_MSG_STATUS_OK == status ) &&
                                        ( 0u == RNC_UTILS_GetCpeId4Override() ) &&
                                        ( 0 == RNC_UTILS_GetUniqueAddressingType() /* STB_ID */ );
                if( is_need_check_stb_id )
                {
                    good_stb_id = ( ( device_id == g_stb_id ) && ( device_id != 0u ) ) || ( g_stb_id == 0u );
                }
            }
            else if( TO_ALL_STBs == f_id )
            {
                /* global or profile from DVB. check below */
                is_need_check_stb_id = false;
            }
            else
            {
                is_need_check_stb_id = true;
                /* unique msg from DVB */
                DIAG_LOG_INFO(g_rnc_diag_handle, ("g_uinque_id = 0x%x, stb_id = 0x%x, f_id = 0x%x", g_unique_id, g_stb_id, f_id));
                if(g_stb_id != 0)
                {
                                    if(g_stb_id == f_id)
                    {
                        good_stb_id = true;
                    }
                    else
                    {
                        /* unique for forwarding */
                        good_stb_id_for_forwarding_only = true;
                    }
                }
                else
                {
                    if((g_unique_id != 0) && (g_unique_id == f_id))
                    {
                        good_stb_id = true;
                    }
                    else
                    {
                        good_stb_id_for_forwarding_only = true;
                    }
                }
                DIAG_LOG_INFO(g_rnc_diag_handle, ("good_stb_id = %d, good_stb_id_for_forwarding_only = %d", good_stb_id, good_stb_id_for_forwarding_only));
            }

            global_msg = ( !is_need_check_stb_id && !is_need_check_profile );
        }

        /* Only forward messgaes recevied from DVB */
        if ( ( RNC_MSG_DELIVERED_VIA_MPEG_MECHANISM == delivered_via ) &&
             ( true == RNC_UTILS_GetForwarderEnable() ) )
        {
            /* FORWARDING */
            numCPEIDs = MAX_IP_CLIENTS;
            if( global_msg || good_profile ) /* global OR profile after SW filter */
            {
                status = RNC_MSGBOX_DB_GetImp()->getAllIPclient4Forwarding( CPEID_list, &numCPEIDs );
                if( IS_OK(status) )
                {
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("global OR profile forwarding, numCPEIDs:%u", numCPEIDs));
                    nfy.type = E_RNC_ADPTR_NFY_TYPE_MSG_TO_FORWARDER;
                    msg2forwarder.msg = msg;
                    msg2forwarder.msg_size = msg_size;
                    nfy.val = (RNC_ADPTR_NFY_VAL)&msg2forwarder;
                    for( i = 0u; i < numCPEIDs; i++ )
                    {
                        msg2forwarder.ID = CPEID_list[ i ];
                        RNC_ADPTR_MNGR_Notify( context, nfy );
                    }
                }
            }
            else if( good_stb_id_for_forwarding_only ) /* unique AND not for GW */
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("unique forwarding to ID:0x%08X", f_id));
                nfy.type = E_RNC_ADPTR_NFY_TYPE_MSG_TO_FORWARDER;
                msg2forwarder.msg = msg;
                msg2forwarder.msg_size = msg_size;
                msg2forwarder.ID = f_id;
                nfy.val = (RNC_ADPTR_NFY_VAL)&msg2forwarder;
                RNC_ADPTR_MNGR_Notify( context, nfy );
            }
        }

        if( good_stb_id || good_profile || global_msg )   /* all good for this stb messages */
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("message processing"));
            status = RNC_ASN1_PLUGIN_ClrMsgGetMessageId( &asn1_obj, &message_id );
            E(status);

            status = RNC_ASN1_PLUGIN_ClrMsgGetFunctionId( &asn1_obj, &function_id );
            E(status);

            status = RNC_ASN1_PLUGIN_ClrMsgGetMessageBody( &asn1_obj, &body, (int*)&body_size );
            E(status);

            if( RNC_MSG_DELIVERED_VIA_NON_MPEG_MECHANISM == delivered_via )
            {
                status = RNC_ASN1_PLUGIN_ClrMsgGetToken( &asn1_obj, &token, &token_size );
                if( IS_OK(status) )
                {
                    if( (bool)RNC_UTILS_GetIpAdapterEnable() )
                    {
                        DIAG_LOG_INFO(g_rnc_diag_handle, ("Acknowledgment requested!"));
                        if( token_size > 0 )
                        {
                            ack_token = RNC_UTILS_Alloc( sizeof(RNC_ACK_ADPT_TOKEN_OCTET_STRING) );
                            E_AB_CND(NULL != ack_token);
                            ack_token->buf = NULL;
                            ack_token->buf = RNC_UTILS_Alloc( (uint32_t)token_size );
                            E_AB_CND(NULL != ack_token->buf);
                            memcpy( ack_token->buf, token, (size_t)token_size );
                            ack_token->size = token_size;
                            nfy.type = E_RNC_ADPTR_NFY_TYPE_TOKEN;
                            nfy.val = (RNC_ADPTR_NFY_VAL)ack_token;
                            RNC_ADPTR_MNGR_Notify( context, nfy );
                        }
                        else
                        {
                            DIAG_LOG_WARN(g_rnc_diag_handle, ("Ack request without token!!!! token_size:%d", token_size));
                        }
                    }
                    else
                    {
                        DIAG_LOG_WARN(g_rnc_diag_handle, ("Can not send acknowledgment!"));
                    }
                }
            }

            if( ( 0u == body_size ) || ( NULL == body ) )
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("No body! size = %d, pBuf = 0x%08X",
                                                    body_size, body));
                body_size = 0u;
                body = NULL;
            }

            status = RNC_ASN1_PLUGIN_ClrMsgGetInitiationTime( &asn1_obj, &initiation, &initiation_millisecond );
            E(status);

            status = RNC_ASN1_PLUGIN_ClrMsgGetExpirationTime( &asn1_obj, &expiration );
            E(status);

            /*Allocate the message*/
            msg_p = (RNC_MSGBOX_MSG*)(RNC_UTILS_Alloc(sizeof(RNC_MSGBOX_MSG)));
            E_CND(NULL != msg_p);
            msg_p->function_id = function_id;
            msg_p->message_id =(uint32_t) message_id;
            msg_p->initiation = initiation;
            msg_p->initiation_millisecond = initiation_millisecond;
            msg_p->expiration = expiration;

            if( ( 0u != body_size ) && ( NULL != body ) )
            {
                /*If not empty allocate the message body*/
                msg_p->msg_body_p = (uint8_t*)( RNC_UTILS_Alloc((uint32_t)body_size) );
                E_AB_SET(NULL != msg_p->msg_body_p,is_message_should_be_free,true);
                memcpy((void*)msg_p->msg_body_p,(const void*)body,(size_t)body_size);
                msg_p->body_size = (uint32_t)body_size;
            }
            else
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("No body! size = %d, pBuf = 0x%08X",
                                                    body_size, body));
                msg_p->body_size = 0u;
                msg_p->msg_body_p = NULL;
            }
            /*Send the refernce to RNC_MSGBOX*/
            DIAG_LOG_INFO(g_rnc_diag_handle,("Add MessageID:0x%08X[%u], functionID:0x%04X[%u], size %u to MSG_BOX",
                                            msg_p->message_id, msg_p->message_id, msg_p->function_id, msg_p->function_id, msg_p->body_size));
            status = RNC_MSGBOX_DB_GetImp()->addMessage(msg_p);
            E_SET(IS_OK(status),is_message_should_be_free,true);
        }
        else
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Message ignored..."));
        }

        if( is_need_check_stb_id && !good_stb_id && !good_stb_id_for_forwarding_only )
        {
            DIAG_LOG_WARN(g_rnc_diag_handle, ("Message not addressed to this STB! current STB id:0x%08X, message STB id:0x%08X",g_stb_id,device_id));
            if( RNC_MSG_DELIVERED_VIA_NON_MPEG_MECHANISM == delivered_via )
            {
                if( (bool)RNC_UTILS_GetIpAdapterEnable() )
                {
                    err_item = (RNC_ACK_ADPT_ERROR_ITEM *)(RNC_UTILS_Alloc(sizeof(RNC_ACK_ADPT_ERROR_ITEM)));
                    E_CND(NULL != err_item);
                    memset(err_item, 0, sizeof(RNC_ACK_ADPT_ERROR_ITEM));
                    err_item->error = RNC_SRC_NFY_ERR001;
                    snprintf(err_item->description, RNC_ACK_ADPT_ERROR_DESC_STRLEN, "Wrong CPE ID destination (%u)", device_id);

                    nfy.type = E_RNC_ADPTR_NFY_TYPE_ERROR;
                    nfy.val = (RNC_ADPTR_NFY_VAL)err_item;
                    RNC_ADPTR_MNGR_Notify( context, nfy );
                }
                else
                {
                    DIAG_LOG_WARN(g_rnc_diag_handle, ("Unable to send an error report!"));
                }
            }
            else
            {
                DIAG_LOG_WARN(g_rnc_diag_handle, ("Error reporting for MPEG MECHANISM not supported!"));
            }
        }
        break;
    default:
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Unsupported message type 0x%08X(%d)",message_type,message_type));
        break;
    }

E_EXIT:
    if( ( true == is_message_should_be_free ) && ( NULL != msg_p ) )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&msg_p->msg_body_p );
        RNC_UTILS_CheckFreeSetNull( (void**)&msg_p );
    }
    /*Destruct the asn1 object - don't care if create succeed or not as object "know" if free is needed*/
    (void)RNC_ASN1_PLUGIN_Destruct(&asn1_obj);

    return;
}

RNC_MSG_STAT RNC_MSGSRC_NotifyAll(RNC_ADPTR_NFY nfy)
{
    SYSTEM_STATUS   status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_NotifyAll");

    DIAG_LOG_INFO(g_rnc_diag_handle,("Start"));
    status = RNC_MT_CallByVal( RNC_SRC_UpdateCb, (void*)&nfy, sizeof(RNC_ADPTR_NFY) ); E_AB(status);

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return status;
}
/*===========================================================================*/
static void RNC_SRC_UpdateCb(void *data, size_t len)
{
    RNC_ADPTR_NFY        nfy = *((RNC_ADPTR_NFY*)data);
    SYSTEM_STATUS        status = RNC_MSG_STATUS_OK;
    SYSTEMSTRING_Handle hUrl;
    uint32_t            byteLength;
    uint32_t            actualLength = 0;
    char                *str = NULL;
    DIAG_DECLARE_FUNCTION("RNC_SRC_UpdateCb");

    DIAG_LOG_INFO(g_rnc_diag_handle,("Start nfy.type:%d, nfy.val:%d", nfy.type, nfy.val));
    switch( nfy.type )
    {
    case E_RNC_ADPTR_NFY_TYPE_SIGNAL:
        DIAG_LOG_INFO(g_rnc_diag_handle,("signal:%d", (int)nfy.val ));
        break;
    case E_RNC_ADPTR_NFY_TYPE_NETWORK:
        DIAG_LOG_INFO(g_rnc_diag_handle,("network_status %sCONNECTED", ((nfy.val==RNC_NETWORK_NOT_CONNECTED)?"NOT ":"")));
        break;
    case E_RNC_ADPTR_NFY_COMMUNICATION_TIMEOUT:
        /* For fixing Warning Type - [-Wpointer-to-int-cast] */
        #ifdef  ENABLE_LP64_SUPPORT
        context->communication_timeout_buf = (uintptr_t)nfy.val;
        #else
        context->communication_timeout_buf = (uint32_t)nfy.val;
        #endif /* ENABLE_LP64_SUPPORT */
        break;
    case E_RNC_ADPTR_NFY_TYPE_STBID:
        if( 0 == RNC_UTILS_GetUniqueAddressingType() )
        {
            /*lint -save -e923*/
         /* For fixing Warning Type - [-Wpointer-to-int-cast] */
        #ifdef  ENABLE_LP64_SUPPORT
        context->stb_id_buf = (uintptr_t)nfy.val;
        #else
        context->stb_id_buf = (uint32_t)nfy.val;
        #endif /* ENABLE_LP64_SUPPORT */
            /*lint -save +e923*/
        }
        break;
    case E_RNC_ADPTR_NFY_TYPE_STB_ID_STR:
        str = (char*)nfy.val;
        byteLength = strlen( str );
        E_CND(0 < byteLength);
        RNC_UTILS_CheckFreeSetNull( (void**)&context->stb_id_str_buf );
        context->stb_id_str_buf = RNC_UTILS_Alloc( byteLength + 1 );
        E_AB_CND(NULL != context->stb_id_str_buf);
        strncpy( context->stb_id_str_buf, str, byteLength );
        context->stb_id_str_buf[ byteLength ] = '\0';
        break;
    case E_RNC_ADPTR_NFY_TYPE_ON_DEMAND_URL:
        hUrl = (SYSTEMSTRING_Handle)nfy.val;
        status = SYSTEMSTRING_GetByteLength( hUrl,
                                            SYSTEMSTRING_ENCODING_UTF8, /* SYSTEMSTRING_ENCODING_ASCII, */
                                            &byteLength ); E_AB(status);
        E_CND(0 < byteLength);
        RNC_UTILS_CheckFreeSetNull( (void**)&context->url_buf );
        context->url_buf = RNC_UTILS_Alloc( byteLength + 1 );
        E_AB_CND(NULL != context->url_buf);
        status = SYSTEMSTRING_GetBytes( hUrl,
                                        SYSTEMSTRING_ENCODING_UTF8, /* SYSTEMSTRING_ENCODING_ASCII, */
                                        byteLength,
                                        &actualLength,
                                        (uint8_t*)context->url_buf ); E_AB(status);
        E_CND(actualLength <= byteLength);
        context->url_buf[ actualLength ] = '\0';
        nfy.val = (void*)context->url_buf;
        status = SYSTEMSTRING_Destroy( hUrl ); E_AB(status);
        break;
    default:
        break;
    }

    RNC_ADPTR_MNGR_Notify( context, nfy );

    switch( nfy.type )
    {
    case E_RNC_ADPTR_NFY_TYPE_DELIVERY_CHANNELS:
        /* After each call RNC_CFG_SetDeliveryChannel need to pass parameters to all active adapters
         * Parameters include (if the values are legal at the time):
         * 0. communication_timeout
         * 1. STB_ID
         * 2. OnDemandServerURL
         * 3. XMPP parametrs
         */
        if( 0u != context->communication_timeout_buf )
        {
            nfy.type = E_RNC_ADPTR_NFY_COMMUNICATION_TIMEOUT;
            nfy.val = (void*)context->communication_timeout_buf;
            RNC_ADPTR_MNGR_Notify( context, nfy );
        }
        if( 0u != context->stb_id_buf )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle,("set STBID"));
            nfy.type = E_RNC_ADPTR_NFY_TYPE_STBID;
            nfy.val = (void*)context->stb_id_buf;
            RNC_ADPTR_MNGR_Notify( context, nfy );
        }
        if( NULL != context->stb_id_str_buf )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle,("set STB_ID_STR"));
            nfy.type = E_RNC_ADPTR_NFY_TYPE_STB_ID_STR;
            nfy.val = (void*)context->stb_id_str_buf;
            RNC_ADPTR_MNGR_Notify( context, nfy );
        }

        if( NULL != context->url_buf )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle,("set ON_DEMAND_URL"));
            nfy.type = E_RNC_ADPTR_NFY_TYPE_ON_DEMAND_URL;
            nfy.val = (void*)context->url_buf;
            RNC_ADPTR_MNGR_Notify( context, nfy );
        }
        if ( NULL != context->xmpp_configuration )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle,("set XMPP_CONFIGURATION"));
            nfy.type = (E_RNC_ADPTR_NFY_TYPE_XMPP_CONFIGURATION);
            nfy.val = (RNC_ADPTR_NFY_VAL)context->xmpp_configuration;
            RNC_ADPTR_MNGR_Notify( context, nfy );
        }
        break;
    case E_RNC_ADPTR_NFY_TYPE_STB_ID_STR:
        RNC_UTILS_CheckFreeSetNull( (void**)&nfy.val );
        break;
    default:
        break;
    }

E_EXIT:
    return;
}

/*===========================================================================*/
/* For fixing Warning Type -[-Wint-to-pointer-cast] */
#ifdef  ENABLE_LP64_SUPPORT
RNC_MSG_STAT RNC_MSGSRC_SetCpeId(uintptr_t cpe_id)
#else
RNC_MSG_STAT RNC_MSGSRC_SetCpeId(uint32_t cpe_id)
#endif /* ENABLE_LP64_SUPPORT */
{
    SYSTEM_STATUS     status = RNC_MSG_STATUS_FAILURE;
    RNC_ADPTR_NFY    nfy;
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_SetCpeId");
    E_SET((context != NULL), status, RNC_MSG_STATUS_FAILURE);

    if( 0 != RNC_UTILS_GetUniqueAddressingType() )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle,("Ignore..."));
        return RNC_MSG_STATUS_OK;
    }

    if( RNC_UTILS_GetCpeId4Override() != 0u )
    {
        cpe_id = RNC_UTILS_GetCpeId4Override();
        DIAG_LOG_INFO(g_rnc_diag_handle,("overwrited for DMS. cpe_id:0x%08X[%u]",cpe_id,cpe_id));
    }
    
#ifdef UPDATE_PANORAMA_SERVERS_PORT 

/* Setting the cpe ID  is a trigger for starting the registration Timer
   when there is no change in the card id , notifcation  actually doesnt 
   make any sense and also cacels the registration tiemr and restarts it */
   
    if(g_stb_id != cpe_id)
    {
#else
g_stb_id = cpe_id;
#endif
        nfy.type = (E_RNC_ADPTR_NFY_TYPE_STBID);
    /*lint -save -e923*/
        nfy.val = (void*)(cpe_id);
    /*lint -save +e923*/
        /*Change to RNC context*/
        status = RNC_MSGSRC_NotifyAll( nfy ); E_AB(status);
#ifdef UPDATE_PANORAMA_SERVERS_PORT
    }
    else
    {
        status = RNC_MSG_STATUS_OK;
    }
    g_stb_id = cpe_id;
#endif
    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    return status;
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_SetCpeIdStr(char* cpe_id_str)
{
    SYSTEM_STATUS   status = RNC_MSG_STATUS_FAILURE;
    RNC_ADPTR_NFY   nfy;
    size_t          len;
    char*           p = NULL;
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_SetCpeIdStr");
    E_SET((context != NULL), status, RNC_MSG_STATUS_FAILURE);
    E_SET((cpe_id_str != NULL), status, RNC_MSG_STATUS_FAILURE);

    if( 0 != RNC_UTILS_GetUniqueAddressingType() )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle,("Ignore..."));
        return RNC_MSG_STATUS_OK;
    }

    if( RNC_UTILS_GetCpeId4Override() != 0u )
    {
        g_stb_id = RNC_UTILS_GetCpeId4Override();
        DIAG_LOG_INFO(g_rnc_diag_handle,("overwrited for DMS. g_stb_id:0x%08X[%u]",g_stb_id,g_stb_id));
    }

    len = strlen( cpe_id_str );
    E_SET((0!=len), status, RNC_MSG_STATUS_FAILURE);
    p = (char*)RNC_UTILS_Alloc( len + 1 );
    E_SET((NULL!=p), status, RNC_MSG_STATUS_FAILURE);
    memcpy( p, cpe_id_str, len + 1 );

    nfy.type = (E_RNC_ADPTR_NFY_TYPE_STB_ID_STR);
/*lint -save -e923*/
    nfy.val = (void*)(p);
/*lint -save +e923*/
    /*Change to RNC context*/
    status = RNC_MSGSRC_NotifyAll( nfy ); E_AB(status);
    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    return status;
}

/*===========================================================================*/
void RNC_MSGSRC_SetUniqueMessageId(uint32_t id)
{
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_SetUniqueMessageId");
    if((id != 0u) && (RNC_UTILS_GetCpeId4Override() != 0u))
    {
         g_unique_id = RNC_UTILS_GetCpeId4Override();
    }
    else
    {
         g_unique_id = id;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("g_unique_id = 0x%x", g_unique_id));
}

/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_SetOnDemandServerURL(SYSTEMSTRING_Handle url)
{
    SYSTEM_STATUS        status = RNC_MSG_STATUS_OK;
    RNC_ADPTR_NFY        nfy;
    SYSTEMSTRING_Handle    hURL = SYSTEMSTRING_NULL_HANDLE;
    bool                clonable = false;
    uint32_t            byteLength = 0u;
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_SetOnDemandServerURL");

    E_SET((context != NULL), status, RNC_MSG_STATUS_FAILURE);

    status = SYSTEMSTRING_IsClonable( url, &clonable ); E_AB(status);
    E_AB_SET(clonable, status, RNC_MSG_STATUS_FAILURE);

    status = SYSTEMSTRING_GetByteLength( url,
                                        SYSTEMSTRING_ENCODING_UTF8,
                                        &byteLength ); E_AB(status);
    E_SET(( 0 < byteLength ), status, RNC_MSG_STATUS_FAILURE);

    status = SYSTEMSTRING_Clone( url, &hURL ); E_AB(status);

    nfy.type = (E_RNC_ADPTR_NFY_TYPE_ON_DEMAND_URL);
/*lint -save -e923*/
    nfy.val = (void*)(hURL);
/*lint -save +e923*/
    /*Change to RNC context*/
    status = RNC_MSGSRC_NotifyAll( nfy ); E_AB(status);
    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    return status;
}

RNC_MSG_STAT RNC_MSGSRC_UpdateDeliveryChannels(void)
{
    SYSTEM_STATUS   status = RNC_MSG_STATUS_FAILURE;
    RNC_ADPTR_NFY   nfy;
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_UpdateDeliveryChannels");
    E_SET((context != NULL), status, RNC_MSG_STATUS_FAILURE);

    nfy.type = (E_RNC_ADPTR_NFY_TYPE_DELIVERY_CHANNELS);
/*lint -save -e923*/
    nfy.val = NULL;
/*lint -save +e923*/
    /*Change to RNC context*/
    status = RNC_MSGSRC_NotifyAll( nfy ); E_AB(status);
    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    return status;
}
/* For fixing Warning Type -[-Wint-to-pointer-cast] */
#ifdef  ENABLE_LP64_SUPPORT
RNC_MSG_STAT RNC_MSGSRC_SetCommunicationTimeOut(uintptr_t to)
#else
RNC_MSG_STAT RNC_MSGSRC_SetCommunicationTimeOut(uint32_t to)
#endif /* ENABLE_LP64_SUPPORT */
{
    SYSTEM_STATUS   status = RNC_MSG_STATUS_FAILURE;
    RNC_ADPTR_NFY   nfy;
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_SetCommunicationTimeOut");
    E_SET((context != NULL), status, RNC_MSG_STATUS_FAILURE);

    nfy.type = (E_RNC_ADPTR_NFY_COMMUNICATION_TIMEOUT);
/*lint -save -e923*/
    nfy.val = (void*)(to);
/*lint -save +e923*/
    status = RNC_MSGSRC_NotifyAll( nfy ); E_AB(status);
    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    return status;
}


/*===========================================================================*/
RNC_MSG_STAT RNC_MSGSRC_SetXMPPConfiguration( RNC_CFG_XMPP_CONFIGURATION *xmpp_configuration )
{

    SYSTEM_STATUS               status = RNC_MSG_STATUS_OK;
    RNC_ADPTR_NFY               nfy;
    uint32_t                    byteLength = 0u;

    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_SetXMPPConfiguration");

    DIAG_LOG_INFO(g_rnc_diag_handle,("Start"));
    E_SET((context != NULL), status, RNC_MSG_STATUS_FAILURE);

    if ( NULL != context->xmpp_configuration )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&context->xmpp_configuration->broadcaster );
        RNC_UTILS_CheckFreeSetNull( (void**)&context->xmpp_configuration->connectionManagerAddress );
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
        RNC_UTILS_CheckFreeSetNull( (void**)&context->xmpp_configuration->pubsubNodes);
#endif
    }
    RNC_UTILS_CheckFreeSetNull( (void**)&context->xmpp_configuration );

    context->xmpp_configuration = ( RNC_CFG_XMPP_CONFIGURATION* ) RNC_UTILS_Alloc( sizeof( RNC_CFG_XMPP_CONFIGURATION ) );
    E_SET(( NULL != context->xmpp_configuration ), status, RNC_MSG_STATUS_FAILURE);

    context->xmpp_configuration->connectionManagerRetries = xmpp_configuration->connectionManagerRetries;
    context->xmpp_configuration->connectionManagerTimeout = xmpp_configuration->connectionManagerTimeout;

    context->xmpp_configuration->connectionManagerAddress  = NULL;
    context->xmpp_configuration->broadcaster                = NULL;

    byteLength = strlen( xmpp_configuration->connectionManagerAddress );
    context->xmpp_configuration->connectionManagerAddress = RNC_UTILS_Alloc( byteLength + 1 );
    E_SET(( NULL != context->xmpp_configuration->connectionManagerAddress ), status, RNC_MSG_STATUS_FAILURE);
    strncpy( context->xmpp_configuration->connectionManagerAddress, xmpp_configuration->connectionManagerAddress, byteLength + 1 );

    byteLength = strlen( xmpp_configuration->broadcaster );
    context->xmpp_configuration->broadcaster = RNC_UTILS_Alloc( byteLength + 1 );
    E_SET(( NULL != context->xmpp_configuration->broadcaster ), status, RNC_MSG_STATUS_FAILURE);
    strncpy( context->xmpp_configuration->broadcaster, xmpp_configuration->broadcaster, byteLength + 1 );

#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
    /* Pubsub nodes are stored in a string array in the config file, copy and pass for parsing */
    context->xmpp_configuration->pubsubNodes = NULL;
    byteLength = strlen( xmpp_configuration->pubsubNodes );
    context->xmpp_configuration->pubsubNodes = RNC_UTILS_Alloc( byteLength + 1 );
    E_SET(( NULL != context->xmpp_configuration->pubsubNodes ), status, RNC_MSG_STATUS_FAILURE);
    strncpy( context->xmpp_configuration->pubsubNodes, xmpp_configuration->pubsubNodes, byteLength + 1 );
    context->xmpp_configuration->maxNoOfNodesSupported = xmpp_configuration->maxNoOfNodesSupported;
    DIAG_LOG_INFO(g_rnc_diag_handle,("Pubsub %s, Max Nodes %d",context->xmpp_configuration->pubsubNodes,context->xmpp_configuration->maxNoOfNodesSupported));
#endif

    nfy.type = (E_RNC_ADPTR_NFY_TYPE_XMPP_CONFIGURATION);
    nfy.val = (RNC_ADPTR_NFY_VAL)context->xmpp_configuration;

    /*Change to RNC context*/
    status = RNC_MSGSRC_NotifyAll( nfy ); E_AB(status);
    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    if ( !IS_OK( status ) )
    {
        if( NULL != context->xmpp_configuration )
        {
            RNC_UTILS_CheckFreeSetNull(  (void**)&context->xmpp_configuration->connectionManagerAddress );
            RNC_UTILS_CheckFreeSetNull(  (void**)&context->xmpp_configuration->broadcaster );
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
            RNC_UTILS_CheckFreeSetNull( (void**)&context->xmpp_configuration->pubsubNodes);
#endif
        }
        RNC_UTILS_CheckFreeSetNull( (void**)&context->xmpp_configuration );
    }
    LOG_F_ENDED( status );
    return status;

}

RNC_MSG_STAT RNC_MSGSRC_Signal(RNC_CFG_SIGNAL cfgSignal)
{
    SYSTEM_STATUS   status = RNC_MSG_STATUS_FAILURE;
    RNC_ADPTR_NFY   nfy;
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_Signal");
    E_SET((context != NULL), status, RNC_MSG_STATUS_FAILURE);

    nfy.type = (E_RNC_ADPTR_NFY_TYPE_SIGNAL);
/*lint -save -e923*/
    nfy.val = (void*)cfgSignal;
/*lint -save +e923*/
    /*Change to RNC context*/
    status = RNC_MT_CallByVal( RNC_SRC_UpdateCb, (void*)&nfy, sizeof(RNC_ADPTR_NFY) ); E_AB(status);
    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    return status;
}

RNC_MSG_STAT RNC_MSGSRC_AddForwardedMsg(char* msg)
{
    SYSTEM_STATUS     status = RNC_MSG_STATUS_FAILURE;
    RNC_ADPTR_NFY    nfy;
    uint16_t        len = 0u;
    char            *buffer = NULL;
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_AddForwardedMsg");
    E_SET((context != NULL), status, RNC_MSG_STATUS_FAILURE);

    len = strlen( msg ) + 1u;
    buffer = RNC_UTILS_Alloc( len );
    E_CND(NULL!=buffer);
    memcpy( buffer, msg, len );
    nfy.type = (E_RNC_ADPTR_NFY_TYPE_ADD_FORWARDED_MSG);
/*lint -save -e923*/
    nfy.val = (void*)(buffer);
/*lint -save +e923*/
    /*Change to RNC context*/
    status = RNC_MSGSRC_NotifyAll( nfy ); E_AB(status);
    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    return status;
}

RNC_MSG_STAT RNC_MSGSRC_SetIPclientForForwarding(bool add, uint32_t CPEID)
{
    SYSTEM_STATUS             status = RNC_MSG_STATUS_FAILURE;
    IP_CLIENT_4_FORWARDER    ipc4f;
    SYSTEMTIME_TIMEDATE     systemtime = 0U;
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_SetIPclientForForwarding");

    E_SET((context != NULL), status, RNC_MSG_STATUS_FAILURE);

    ipc4f.CPEID = CPEID;
    ipc4f.add = add;
    status = SYSTEMTIME_GetTime( &systemtime );
    ipc4f.expiration = IS_OK(status) ? ( systemtime + RNC_UTILS_GetIPclientExpiration() ) : SYSTEMTIME_TIMEDATE_INVALID;
    status = RNC_MSG_STATUS_OK;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("systemtime:%d msg_expiration:%d", systemtime, ipc4f.expiration));

    /*Change to RNC context*/
    status = RNC_MT_Deasnychronize( RNC_SRC_SetIPclientForForwardingCb, &ipc4f ); E(status);
    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    return status;
}

static SYSTEM_STATUS RNC_SRC_SetIPclientForForwardingCb(void *data)
{
    SYSTEM_STATUS           stat = RNC_MSG_STATUS_OK;
    IP_CLIENT_4_FORWARDER    *ipc4f = (IP_CLIENT_4_FORWARDER*)data;
    RNC_ADPTR_NFY            nfy;
    DIAG_DECLARE_FUNCTION("RNC_SRC_SetIPclientForForwardingCb");

    E_CND(NULL!=ipc4f);
    nfy.val = (RNC_ADPTR_NFY_VAL)ipc4f->CPEID;
    if( SYSTEMTIME_TIMEDATE_INVALID != ipc4f->expiration )
    {
        if( ipc4f->add )
        {
            stat = RNC_MSGBOX_DB_GetImp()->addIPclient4Forwarding( ipc4f->CPEID, ipc4f->expiration ); E(stat);
            nfy.type = E_RNC_ADPTR_NFY_TYPE_ADD_IP_CLIENT_FOR_FORWARD;
        }
        else
        {
            stat = RNC_MSGBOX_DB_GetImp()->removeIPclientFromForwarding( ipc4f->CPEID ); E(stat);
            nfy.type = E_RNC_ADPTR_NFY_TYPE_REMOVE_IP_CLIENT_FROM_FORWARD;
        }
#ifdef ENABLE_LP64_SUPPORT
        RNC_SRC_UpdateCb( (void*)&nfy, sizeof(RNC_ADPTR_NFY) );
#else
		RNC_SRC_UpdateCb( (void*)&nfy, sizeof(RNC_ADPTR_NFY*) );
#endif /*ENABLE_LP64_SUPPORT*/
    }
    else
    {
        /* buffering ... */
        stat = RMC_MSG_SRC_ToForwardBuff( ipc4f );
    }

E_EXIT:
    return stat;
}

static RNC_MSG_STAT RMC_MSG_SRC_ToForwardBuff(IP_CLIENT_4_FORWARDER *ipc4f)
{
    SYSTEM_STATUS         status = RNC_MSG_STATUS_OK;
    uint8_t                i;
    DIAG_DECLARE_FUNCTION("RMC_MSG_SRC_ToForwardBuff");

    E_SET(ipc4f != NULL, status, RNC_MSG_STATUS_FAILURE);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Time not available. \"%s CPEID:0x%08X[%u]\" buffered.", ipc4f->add?"ADD":"REMOVE",ipc4f->CPEID,ipc4f->CPEID));
    for( i = 0; i < MAX_IP_CLIENTS; i++ )
    {
        if( frwrdr_buff[ i ].CPEID == ipc4f->CPEID )
        {
            /* update */
            frwrdr_buff[ i ].add = ipc4f->add;
            E_GO;
        }
    }

    /* add new */
    for( i = 0; i < MAX_IP_CLIENTS; i++ )
    {
        if( frwrdr_buff[ i ].CPEID == 0u )
        {
            frwrdr_buff[ i ].CPEID = ipc4f->CPEID;
            frwrdr_buff[ i ].add = ipc4f->add;
            E_GO;
        }
    }
    DIAG_LOG_ERROR(g_rnc_diag_handle, ("Buffer is FULL!"));
    status = RNC_MSG_STATUS_FAILURE;

E_EXIT:
    return status;
}

RNC_MSG_STAT RNC_MSGBOX_RegisterForwarder(RNC_FORWARDER_CB cb, RNC_MSG_FORWARDER_H *p_listener_h)
{
    SYSTEM_STATUS     status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_RegisterForwarder");

    E_SET(context != NULL, status, RNC_MSG_STATUS_FAILURE);
    E_SET(NULL != p_listener_h, status, RNC_MSG_STATUS_FAILURE);
    E_SET(NULL != cb, status, RNC_MSG_STATUS_FAILURE);
    E_SET(NULL == context->forwarderCB, status, RNC_MSG_STATUS_FAILURE);

    context->forwarderCB = cb;
    (*p_listener_h) = 571; /* There is only one handle. So any non-zero value will be legally ... */

    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    return status;
}

RNC_MSG_STAT RNC_MSGBOX_UnregisterForwarder(RNC_MSG_FORWARDER_H listener_h)
{
    SYSTEM_STATUS     status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_MSGBOX_UnregisterForwarder");

    E_SET((NULL != context), status, RNC_MSG_STATUS_FAILURE);
    E_SET((0u != listener_h), status, RNC_MSG_STATUS_FAILURE);
    E_SET(NULL != context->forwarderCB, status, RNC_MSG_STATUS_FAILURE);

    context->forwarderCB = NULL;

    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    return status;
}

RNC_MSG_STAT RNC_MSGSRC_CreateTMSMessage(uint32_t destinationDeviceId,
                                        TMS_MSG_TARGET_ID function_id,
                                        int size,
                                        uint8_t *payload,
                                        char **message)
{
    SYSTEM_STATUS     status = RNC_MSG_STATUS_OK;
    int                reslen;
    uint8_t            *asn1payload = NULL;
    DIAG_DECLARE_FUNCTION("RNC_MSGSRC_CreateTMSMessage");

    E_SET((context != NULL), status, RNC_MSG_STATUS_FAILURE);
    E_SET(NULL!=context->xmpp_configuration, status, RNC_MSG_STATUS_FAILURE);
    E_SET(NULL!=context->xmpp_configuration->broadcaster, status, RNC_MSG_STATUS_FAILURE);

    reslen = RNC_ASN1_CreateASN1( destinationDeviceId, function_id, size, payload, &asn1payload );
    E_SET((reslen > 0), status, RNC_MSG_STATUS_FAILURE);

    reslen = RNC_UTILS_MakeTmsEncapsulatedMsg( destinationDeviceId, context->xmpp_configuration->broadcaster, reslen, asn1payload, message );
    E_SET((reslen > 0), status, RNC_MSG_STATUS_FAILURE);
    DIAG_LOG_INFO(g_rnc_diag_handle,("OK"));

E_EXIT:
    RNC_UTILS_CheckFreeSetNull( (void**)&asn1payload );
    return status;
}
