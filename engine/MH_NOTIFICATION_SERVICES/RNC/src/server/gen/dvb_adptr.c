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

/*System include files*/
#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <string.h>
#include <ctype.h>

/*Local include files*/
#include "msg_src.h"
#include "dvb_adptr.h"
#include "rnc_mt.h"
#include "rnc_err.h"
#include "rnc_utils.h"
#include "rnc2caGetID.h"
#include "profile_based_filter.h"

#ifdef FEATURE_LINEAR_DAI
#include "atm_api.h"
#endif

typedef enum RNC_DVB_FILTERING_TYPE_TAG
{
    E_RNC_DVB_FILTERING_TYPE_UNIQUE,
    E_RNC_DVB_FILTERING_TYPE_GLOBAL,
    E_RNC_DVB_FILTERING_TYPE_PROFILE,
    E_RNC_DVB_FILTERING_TYPE_LAST
}RNC_DVB_FILTERING_TYPE;

typedef enum RNC_DVB_UNIQUE_ADDRESS_TYPE_TAG
{
    E_RNC_DVB_UNIQUE_ADDRESS_TYPE_STB_ID,
    E_RNC_DVB_UNIQUE_ADDRESS_TYPE_CARD_ID,
    E_RNC_DVB_UNIQUE_ADDRESS_TYPE_SCMS_ID,
    E_RNC_DVB_UNIQUE_ADDRESS_TYPE_SUBSCRIBER_ID,
    E_RNC_DVB_UNIQUE_ADDRESS_TYPE_LAST
}RNC_DVB_UNIQUE_ADDRESS_TYPE;

typedef struct RNC_DVB_ADPT_FORWARDING_TAG
{
    uint32_t                    ID;
    uint32_t                    tms_request_handle;
    bool                        is_filtering;
} RNC_DVB_ADPT_FORWARDING;
/** @brief TMC source adapter main struct. */
typedef struct RNC_DVB_ADPT_TAG
{
    MSGSRC_CONTEXT                  *context;
    uint32_t                        user_data;
    uint32_t                        ID;

    uint32_t                        tms_request_handle[E_RNC_DVB_FILTERING_TYPE_LAST];
    bool                            is_filtering[E_RNC_DVB_FILTERING_TYPE_LAST];
    int                             unique_addressing_type;
#ifdef FEATURE_LINEAR_DAI
    ATM_PROFILE_UPDATE_HANDLE       handle;
#else
    uint32_t                        handle;
#endif
    RNC_DVB_ADPT_FORWARDING         frwrd[MAX_IP_CLIENTS];
}RNC_DVB_ADPT;

static RNC_DVB_ADPT *this = NULL;

typedef struct RNC_DVB_ADPT_LISTENER_DATA_TAG
{
    uint32_t    message_length;
    uint8_t        *message_data;
    uint32_t    id;
}RNC_DVB_ADPT_LISTENER_DATA;
/*===========================================================================*/
/*                       Private functions                                   */
/*===========================================================================*/
static void dvb_plugin_Term(MSGSRC_CONTEXT *context);
static void dvb_plugin_Update(void *data, size_t len);
static void rnc_dvb_adpt_TMS_listenerCb(void *data, size_t len);
static void rnc_dvb_adpt_OpenUniqueFiltering(void);
static void rnc_dvb_adpt_CloseUniqueFiltering(void);
static void rnc_dvb_adpt_OpenForwarderFiltering(uint32_t ID);
static void rnc_dvb_adpt_CloseForwarderFiltering(uint32_t ID);
static void rnc_dvb_adpt_CloseAllForwarderFilterings(void);
static void rnc_dvb_adpt_OpenGlobalFiltering(void);
static void rnc_dvb_adpt_CloseGlobalFiltering(void);
static void rnc_dvb_adpt_TMS_listener(LDAI_TMS_REQUEST_HANDLE    request_handle,
                                        uint32_t               message_length,
                                        uint8_t                *message_data,
                                        uint32_t                user_tag,
                                        SYSTEM_STATUS            status);
static void rnc_dvb_adapt_ATM_ProfileUpdateListener(uint16_t    profile_id,
                                                    bool        expression_value,
                                                    uint8_t     bit_offset_value,
                                                    bool        last_update_mark,
                                                    void        *pCookie);
static void rnc_dvb_adpt_UpdateProfileFiltering(void);
static void rnc_dvb_adpt_CloseProfileFiltering(void);
static void rnc_dvb_adpt_ProfileLastUpdateCb(void *data, size_t len);
static void rnc_dvb_adpt_DumpMessage(const char* name, uint8_t *buf, uint32_t bufLen);
/*===========================================================================*/
/*                       Implementation                                      */
/*===========================================================================*/
RNC_MSG_STAT RNC_DVB_ADPTR_Init(MSGSRC_CONTEXT *context, uint32_t prv_data)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_DVB_ADPTR_Init");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_SET(NULL!=context,status,RNC_MSG_STATUS_FAILURE);
    E_AB_SET(NULL==context->this[E_ADPTR_TYPE_DVB],status,RNC_MSG_STATUS_FAILURE);

    this = NULL;
    this = (RNC_DVB_ADPT*)RNC_UTILS_Alloc( sizeof(RNC_DVB_ADPT) );
    E_AB_SET(NULL!=this,status,RNC_MSG_STATUS_FAILURE);
    context->this[E_ADPTR_TYPE_DVB] = (void*)this;
    memset( this, 0, sizeof(RNC_DVB_ADPT) );
    this->user_data = prv_data;

    this->context = context;

    E_AB_SET(NULL==context->pluginUpdateCb[E_ADPTR_TYPE_DVB],status,RNC_MSG_STATUS_FAILURE);
    context->pluginUpdateCb[E_ADPTR_TYPE_DVB] = dvb_plugin_Update;
    switch( RNC_UTILS_GetUniqueAddressingType() )
    {
    case E_RNC_DVB_UNIQUE_ADDRESS_TYPE_STB_ID:
    case E_RNC_DVB_UNIQUE_ADDRESS_TYPE_CARD_ID:
    case E_RNC_DVB_UNIQUE_ADDRESS_TYPE_SCMS_ID:
    case E_RNC_DVB_UNIQUE_ADDRESS_TYPE_SUBSCRIBER_ID:
        this->unique_addressing_type = LDAI_TMS_ADDRESSING_TYPE_UNIQUE_ID;
        break;
    default:
        E_AB_SET(0,status,RNC_MSG_STATUS_FAILURE);
        break;
    }

    status = LDAI_TMS_Init(); E_AB(status);

    if( true == RNC_UTILS_GetGlobalFilteringEnable)
    {
        rnc_dvb_adpt_OpenGlobalFiltering();
    }

    if( true == RNC_UTILS_GetProfileBasedFilteringEnable() )
    {
        status = RNC_PBF_Init(); E_AB(status);
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    if( !IS_OK(status) )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&this );
        context->this[E_ADPTR_TYPE_DVB] = NULL;
    }
    LOG_F_ENDED(status);
    DIAG_LOG_MIL(g_rnc_diag_handle, ("DVB adapter started(0x%08X)", status));
    return status;
}

/*===========================================================================*/
static void dvb_plugin_Term(MSGSRC_CONTEXT *context)
{
    DIAG_DECLARE_FUNCTION("dvb_plugin_Term");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_CND(NULL!=context);
    E_AB_CND(this==context->this[E_ADPTR_TYPE_DVB]);

    if( true == RNC_UTILS_GetProfileBasedFilteringEnable() )
    {
        rnc_dvb_adpt_CloseProfileFiltering();
        /* Don't call ATM_API_UnregisterProfileUpdateCallback and ATM_API_Term !!! */
        this->handle = 0u;
        (void)RNC_PBF_Term();
    }

    rnc_dvb_adpt_CloseUniqueFiltering();
    rnc_dvb_adpt_CloseAllForwarderFilterings();
    if( true == RNC_UTILS_GetGlobalFilteringEnable)
    {
        rnc_dvb_adpt_CloseGlobalFiltering();
    }
    (void)LDAI_TMS_Term();

    RNC_UTILS_CheckFreeSetNull( &context->this[E_ADPTR_TYPE_DVB] );
    context->this[E_ADPTR_TYPE_DVB] = NULL;
    context->pluginUpdateCb[E_ADPTR_TYPE_DVB] = NULL;

E_AB_EXIT_LABEL /* special macro for "no warn" */
    this = NULL;
    DIAG_LOG_MIL(g_rnc_diag_handle, ("DVB adapter terminated"));
}

/*===========================================================================*/
static void dvb_plugin_Update(void *data, size_t len)
{
    RNC_MSG_STAT    status = RNC_MSG_STATUS_OK;
    RNC_ADPTR_NFY    nfy = *((RNC_ADPTR_NFY*)data);
    int             addrType = RNC_UTILS_GetUniqueAddressingType();
    RNC_CFG_SIGNAL  signal;
    DIAG_DECLARE_FUNCTION("dvb_plugin_Update");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_CND(sizeof(RNC_ADPTR_NFY)==len);
    if( NULL != this )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("nfy.type:%d",nfy.type));
        switch( nfy.type )
        {
        case E_RNC_ADPTR_NFY_TYPE_SIGNAL:
            signal = (RNC_CFG_SIGNAL)nfy.val;
            switch( signal )
            {
            case RNC_CFG_SIGNAL_ATM_SERVICES_UP:
#ifdef FEATURE_LINEAR_DAI
                /* Don't call ATM_API_Init !!! */
                if( true == RNC_UTILS_GetProfileBasedFilteringEnable() )
                {
                    E_AB_CND(0u==this->handle);
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_CFG_SIGNAL_ATM_SERVICES_UP"));
                    status = ATM_API_RegisterProfileUpdateCallback( ATM_PROFILE_EXPRESSION_UPDATE_MODE_TRUE,
                                                                    false,
                                                                    rnc_dvb_adapt_ATM_ProfileUpdateListener,
                                                                    &this->handle,
                                                                    (void*)this ); E_AB(status);
                }
#endif
                break;
            case RNC_CFG_SIGNAL_ATM_SERVICES_DOWN:
                /* Signal RNC_CFG_SIGNAL_ATM_SERVICES_DOWN for information only, no action. */
                if( true == RNC_UTILS_GetProfileBasedFilteringEnable() )
                {
                    this->handle = 0u;
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_CFG_SIGNAL_ATM_SERVICES_DOWN"));
                }
                break;
            default:
                DIAG_LOG_WARN(g_rnc_diag_handle, ("Undefined signal:%d", signal));
                break;
            }
            break;
        case E_RNC_ADPTR_NFY_TYPE_CARD_ID_CLOSE_FILTERING:
            if( E_RNC_DVB_UNIQUE_ADDRESS_TYPE_CARD_ID == addrType )
            {
                if( this->ID != (uint32_t)nfy.val )
                {
                    this->ID = (uint32_t)nfy.val;
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("CloseFiltering"));
                    rnc_dvb_adpt_CloseUniqueFiltering();
                }
            }
            break;
        case E_RNC_ADPTR_NFY_TYPE_CARD_ID_OPEN_FILTERING:
            if( E_RNC_DVB_UNIQUE_ADDRESS_TYPE_CARD_ID == addrType )
            {
                if( this->ID != (uint32_t)nfy.val )
                {
                    this->ID = (uint32_t)nfy.val;
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("OpenFiltering. Card ID:%u[0x%08X]", this->ID, this->ID));
                    rnc_dvb_adpt_OpenUniqueFiltering();
                }
            }
            break;
        case E_RNC_ADPTR_NFY_TYPE_SCMS_ID_CLOSE_FILTERING:
            if( E_RNC_DVB_UNIQUE_ADDRESS_TYPE_SCMS_ID == addrType )
            {
                if( this->ID != (uint32_t)nfy.val )
                {
                    this->ID = (uint32_t)nfy.val;
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("CloseFiltering"));
                    rnc_dvb_adpt_CloseUniqueFiltering();
                }
            }
            break;
        case E_RNC_ADPTR_NFY_TYPE_SCMS_ID_OPEN_FILTERING:
            if( E_RNC_DVB_UNIQUE_ADDRESS_TYPE_SCMS_ID == addrType )
            {
                if( this->ID != (uint32_t)nfy.val )
                {
                    this->ID = (uint32_t)nfy.val;
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("OpenFiltering. SCMS_ID:%u[0x%08X]", this->ID, this->ID));
                    rnc_dvb_adpt_OpenUniqueFiltering();
                }
            }
            break;
        case E_RNC_ADPTR_NFY_TYPE_STBID:
            if( E_RNC_DVB_UNIQUE_ADDRESS_TYPE_STB_ID == addrType )
            {
                if( this->ID != (uint32_t)nfy.val )
                {
                    this->ID = (uint32_t)nfy.val;
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("OpenFiltering. ID:%u[0x%08X]", this->ID, this->ID));
                    rnc_dvb_adpt_OpenUniqueFiltering();
                }
            }
            break;
        case E_RNC_ADPTR_NFY_TYPE_ADD_IP_CLIENT_FOR_FORWARD:
            rnc_dvb_adpt_OpenForwarderFiltering( (uint32_t)nfy.val );
            break;
        case E_RNC_ADPTR_NFY_TYPE_REMOVE_IP_CLIENT_FROM_FORWARD:
            rnc_dvb_adpt_CloseForwarderFiltering( (uint32_t)nfy.val );
            break;
        case E_RNC_ADPTR_NFY_TYPE_TERMINATE:
            dvb_plugin_Term( (MSGSRC_CONTEXT*)nfy.val );
            break;
        case E_RNC_ADPTR_NFY_TYPE_SUBSCRIBER_ID_CLOSE_FILTERING:
            if( E_RNC_DVB_UNIQUE_ADDRESS_TYPE_SUBSCRIBER_ID == addrType )
            {
                if( this->ID != (uint32_t)nfy.val )
                {
                    this->ID = (uint32_t)nfy.val;
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("CloseFiltering"));
                    rnc_dvb_adpt_CloseUniqueFiltering();
                }
            }
            break;
        case E_RNC_ADPTR_NFY_TYPE_SUBSCRIBER_ID_OPEN_FILTERING:
            if( E_RNC_DVB_UNIQUE_ADDRESS_TYPE_SUBSCRIBER_ID == addrType )
            {
                if( this->ID != (uint32_t)nfy.val )
                {
                    this->ID = (uint32_t)nfy.val;
                    DIAG_LOG_INFO(g_rnc_diag_handle, ("OpenFiltering. SUBSCRIBER_ID:%u[0x%08X]", this->ID, this->ID));
                    rnc_dvb_adpt_OpenUniqueFiltering();
                }
            }
            break;
        default:
            break;
        }
    }
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

/*===========================================================================*/
static void rnc_dvb_adpt_OpenUniqueFiltering(void)
{
    SYSTEM_STATUS        stat;
    LDAI_TMS_ADDRESSING  addressing;
    uint32_t            ID_4_override = RNC_UTILS_GetCpeId4Override();
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_OpenUniqueFiltering");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_CND( false == this->is_filtering[E_RNC_DVB_FILTERING_TYPE_UNIQUE] );

    addressing.type = this->unique_addressing_type;
    switch( addressing.type )
    {
    case LDAI_TMS_ADDRESSING_TYPE_UNIQUE_ID:
        addressing.type = LDAI_TMS_ADDRESSING_TYPE_UNIQUE_ID;
        if( 0u != ID_4_override )
        {
            /* override for DMS tests. ULive01567310 */
            addressing.addressing.uniqueId.unique_id = ID_4_override;
        }
        else
        {
            addressing.addressing.uniqueId.unique_id = this->ID;
        }
        break;
    default:
        E_AB_CND(0);
        break;
    }
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Open. ID:0x%08X",addressing.addressing.uniqueId.unique_id));
    CALL_EXT_API("RNC_TMS","LDAI_TMS_RequestMessage");
    stat = LDAI_TMS_RequestMessage( (const LDAI_TMS_ADDRESSING*)&addressing,
                                    (LDAI_TMS_DATA_LISTENER)rnc_dvb_adpt_TMS_listener,
                                    addressing.addressing.uniqueId.unique_id,
                                    &this->tms_request_handle[E_RNC_DVB_FILTERING_TYPE_UNIQUE] );
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Setting the unique id to 0x%x", this->ID));
    /* Pass the id to message processing module so that it is stored and used to differentiate the unique messages when processing the recieved message. */
    RNC_MSGSRC_SetUniqueMessageId(this->ID);
    EXT_API_RET("RNC_TMS","LDAI_TMS_RequestMessage",stat);
    E(stat);
    this->is_filtering[E_RNC_DVB_FILTERING_TYPE_UNIQUE] = true;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("OK"));
E_EXIT:
    return;
}

static void rnc_dvb_adpt_CloseUniqueFiltering(void)
{
    SYSTEM_STATUS    stat;
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_CloseUniqueFiltering");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    if( true == this->is_filtering[E_RNC_DVB_FILTERING_TYPE_UNIQUE] )
    {
        CALL_EXT_API("RNC_TMS","LDAI_TMS_Cancel");
        stat = LDAI_TMS_Cancel( this->tms_request_handle[E_RNC_DVB_FILTERING_TYPE_UNIQUE] );
        EXT_API_RET("RNC_TMS","LDAI_TMS_Cancel",stat);
        E_AB(stat);
        this->is_filtering[E_RNC_DVB_FILTERING_TYPE_UNIQUE] = false;
        /* Setting the unique_id to 0 */
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Setting the unique id to 0"));
        RNC_MSGSRC_SetUniqueMessageId(0u);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Closed"));
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void rnc_dvb_adpt_OpenForwarderFiltering(uint32_t ID)
{
    SYSTEM_STATUS        stat;
    LDAI_TMS_ADDRESSING  addressing;
    int                 i;
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_OpenForwarderFiltering");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start:0x%08X", ID));

    /* add (if not found) and open filtering */
    for( i = 0; i < MAX_IP_CLIENTS; i++ )
    {
        if( ( true == this->frwrd[ i ].is_filtering ) && ( ID == this->frwrd[ i ].ID ) )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Duplicate::0x%08X", ID));
            E_GO;
        }
    }

    for( i = 0; i < MAX_IP_CLIENTS; i++ )
    {
        if( false == this->frwrd[ i ].is_filtering )
        {
            break;
        }
    }

    E_CND(MAX_IP_CLIENTS > i);

    this->frwrd[ i ].ID = ID;
    addressing.type = this->unique_addressing_type;
    addressing.addressing.uniqueId.unique_id = this->frwrd[ i ].ID;

    CALL_EXT_API("RNC_TMS","LDAI_TMS_RequestMessage");
    stat = LDAI_TMS_RequestMessage( (const LDAI_TMS_ADDRESSING*)&addressing,
                                    (LDAI_TMS_DATA_LISTENER)rnc_dvb_adpt_TMS_listener,
                                    this->frwrd[ i ].ID,
                                    &this->frwrd[ i ].tms_request_handle );
    EXT_API_RET("RNC_TMS","LDAI_TMS_RequestMessage",stat);
    E(stat);
    this->frwrd[ i ].is_filtering = true;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Open:0x%08X", ID));

E_EXIT:
    return;
}

static void rnc_dvb_adpt_CloseForwarderFiltering(uint32_t ID)
{
    SYSTEM_STATUS    stat;
    int             i;
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_CloseForwarderFiltering");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start:0x%08X", ID));
    /* remove (if found) and close filtering */
    for( i = 0; i < MAX_IP_CLIENTS; i++ )
    {
        if( ( true == this->frwrd[ i ].is_filtering ) && ( ID == this->frwrd[ i ].ID ) )
        {
            CALL_EXT_API("RNC_TMS","LDAI_TMS_Cancel");
            stat = LDAI_TMS_Cancel( this->frwrd[ i ].tms_request_handle );
            EXT_API_RET("RNC_TMS","LDAI_TMS_Cancel",stat);
            E_AB(stat);
            this->frwrd[ i ].is_filtering = false;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Closed:0x%08X",ID));
        }
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void rnc_dvb_adpt_CloseAllForwarderFilterings(void)
{
    SYSTEM_STATUS    stat;
    int             i;
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_CloseAllForwarderFilterings");

    for( i = 0; i < MAX_IP_CLIENTS; i++ )
    {
        if( true == this->frwrd[ i ].is_filtering )
        {
            CALL_EXT_API("RNC_TMS","LDAI_TMS_Cancel");
            stat = LDAI_TMS_Cancel( this->frwrd[ i ].tms_request_handle );
            EXT_API_RET("RNC_TMS","LDAI_TMS_Cancel",stat);
            E_AB(stat);
            this->frwrd[ i ].is_filtering = false;
            DIAG_LOG_INFO(g_rnc_diag_handle, ("Closed:0x%08X",this->frwrd[ i ].ID));
        }
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void rnc_dvb_adpt_OpenGlobalFiltering(void)
{
    SYSTEM_STATUS       stat;
    LDAI_TMS_ADDRESSING  addressing;
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_OpenGlobalFiltering");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    E_AB_CND(false==this->is_filtering[E_RNC_DVB_FILTERING_TYPE_GLOBAL]);
    addressing.type = LDAI_TMS_ADDRESSING_TYPE_GLOBAL;
    addressing.addressing.uniqueId.unique_id = this->ID;
    CALL_EXT_API("RNC_TMS","LDAI_TMS_RequestMessage");
    stat = LDAI_TMS_RequestMessage( (const LDAI_TMS_ADDRESSING*)&addressing,
                                    (LDAI_TMS_DATA_LISTENER)rnc_dvb_adpt_TMS_listener,
                                    TO_ALL_STBs,
                                    &this->tms_request_handle[E_RNC_DVB_FILTERING_TYPE_GLOBAL] );
    EXT_API_RET("RNC_TMS","LDAI_TMS_RequestMessage",stat);
    if( IS_OK(stat) )
    {
        this->is_filtering[E_RNC_DVB_FILTERING_TYPE_GLOBAL] = true;
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Open"));
    }
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void rnc_dvb_adpt_CloseGlobalFiltering(void)
{
    SYSTEM_STATUS   stat;
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_CloseGlobalFiltering");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    if( true == this->is_filtering[E_RNC_DVB_FILTERING_TYPE_GLOBAL] )
    {
        CALL_EXT_API("RNC_TMS","LDAI_TMS_Cancel");
        stat = LDAI_TMS_Cancel( this->tms_request_handle[E_RNC_DVB_FILTERING_TYPE_GLOBAL] );
        EXT_API_RET("RNC_TMS","LDAI_TMS_Cancel",stat);
        E_AB(stat);
        this->is_filtering[E_RNC_DVB_FILTERING_TYPE_GLOBAL] = false;
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Closed"));
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void rnc_dvb_adpt_DumpMessage(const char* name, uint8_t *buf, uint32_t bufLen)
{
    uint32_t i = 0;
    uint32_t n = 0;
    static char line[64];
    static char printable[64];
    char byte[4];
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_DumpMessage");
    memset(line, 0, sizeof(line));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("%s:%u bytes", name, bufLen));
    for (i = 0U; i < bufLen; i++)
    {
        snprintf(byte, sizeof(byte), "%02X ", buf[i]);
        strcat(line, byte);
        snprintf(byte, sizeof(byte), "%c", isprint(buf[i]) ? buf[i] : '.' );
        strcat(printable, byte);
        n = i % 10;
        if( ( n == 9 ) || ( i == bufLen-1 ) )
        {
            if( n < 9 )
            {
                for( ; n < 9; n++ )
                {
                    strcat(line, "   ");
                }
            }
            DIAG_LOG_INFO(g_rnc_diag_handle, ("%s  %s", line, printable));
            memset(line, 0, sizeof(line));
            memset(printable, 0, sizeof(printable));
        }
    }
}

static void rnc_dvb_adpt_TMS_listenerCb(void *data, size_t length)
{
    RNC_DVB_ADPT_LISTENER_DATA    *listener_data = ((RNC_DVB_ADPT_LISTENER_DATA*)data);
    uint8_t                        *pData = NULL;
    uint16_t                    msg_len = 0u;
    uint32_t                    data_len = 0u;
    uint8_t                        hardwareAddressingMode;
    uint32_t                    CRC32;
    uint32_t                    *p = NULL;

    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_TMS_listenerCb");

    E_AB_CND(sizeof(RNC_DVB_ADPT_LISTENER_DATA)==length);
    E_AB_CND(NULL!=listener_data);
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. 0x%08X[%u] ID:0x%08X", listener_data->message_data, listener_data->message_length, listener_data->id));

    E_AB_CND(0u<listener_data->message_length);
    E_AB_CND(NULL!=listener_data->message_data);

    pData = listener_data->message_data;
    data_len = listener_data->message_length;
    /* check CRC_32 */
    CRC32 =  RNC_UTILS_CRC32( (char*)pData, (size_t)( data_len - 4 ) );
    p = (uint32_t*)(&pData[ data_len - 4 ]);
    if( CRC32 == ntohl( *p ) )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("pData (len:%u) CRC32. 0x%08X -> ntohl(0x%08X)",
                                           data_len - 4, *p, ntohl( *p ) ));
        rnc_dvb_adpt_DumpMessage( "in buff", pData, data_len );
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Buffer (len:%u) corrupted. RNC CRC32 0x%08X, EMMD CRC 0x%08X",
                                            data_len,
                                            CRC32,
                                            ntohl( *p )
                       ));
        rnc_dvb_adpt_DumpMessage( "CRC32 error", pData, data_len );
        E_GO_ERR;
    }

    /* ================ parse buffer =================== */
    /* Private Section
    tableId                      8 bit
    section_syntax_indicator  1 bit
    private_indicator          1 bit
    reserved                  2 bit
    private_section_length   12 bit
    -----------------------------------------
                             24 bit = 3 bytes */

    pData++;             /* ignore tableId */
    data_len  -= 1;
    memcpy(&msg_len, pData, sizeof(uint16_t));
    msg_len = ntohs(msg_len);
    msg_len &= 0x0fffu;      /* only private_section_length */
    pData++;     pData++;
    data_len -= 1; data_len -= 1;
    /* hardwareAddressingMode    2 bit MBS */
    hardwareAddressingMode = *pData;
    hardwareAddressingMode &= 0xC0u;
    hardwareAddressingMode = hardwareAddressingMode >> 6;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("hardwareAddressingMode:%u[%s]", hardwareAddressingMode,
            (hardwareAddressingMode==0)?"global":(hardwareAddressingMode==1)?"profileBitMap":(hardwareAddressingMode==2)?"group":"unique"));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("msg_len:%u(0x%04X) == data_len:%u(0x%04X)", msg_len, msg_len, data_len, data_len));
    E_AB_CND(data_len==msg_len);
    switch( hardwareAddressingMode )
    {
    case 0: /* 00 bunary */
        /* global addressing
            hardwareAddressingMode  2 bit
            reserved                6 bit
            ----------------------------------------
                                    8 bit = 1 byte */
        pData   += 1;
        msg_len -= 1;
        break;
    case 1: /* 01 binary */
    /* addressing by profile bitmap
        hardwareAddressingMode  2 bit
        profileBitMap          54 bit
        reserved                2 bit
        reserved                6 bit
        ---------------------------------------
                               64 bit = 8 bytes */
        pData   += 8;
        msg_len -= 8;
        break;
    case 2: /* 10 binary */
    /* addressing by group of devices
        hardwareAddressingMode  2 bit
        reserved                6 bit
        deviceIdGroup          23 bit
        largeGroupIndicator     1 bit
        ----------------------------------------
                               32 bit = 4 bytes */
        pData   += 4;
        msg_len -= 4;
        break;
    case 3: /* 11 binary */
    /* addressing by unique device
        hardwareAddressingMode  2 bit
        reserved                6 bit
        deviceId               32 bit
        ----------------------------------------
                               40 bit = 5 bytes */
        pData   += 5;
        msg_len -= 5;
        break;
    default:
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("illegal hardwareAddressingMode:0x%08X", hardwareAddressingMode));
        break;
    }
    msg_len  -= 4; /* CRC_32 */

    this->context->deliverMsgCb( pData, msg_len, this->user_data, listener_data->id );

E_EXIT:
    if( NULL != listener_data )
    {
        RNC_UTILS_CheckFreeSetNull( (void**)&listener_data->message_data );
    }
    return;
}

static void rnc_dvb_adpt_TMS_listener(LDAI_TMS_REQUEST_HANDLE    request_handle,
                                        uint32_t                message_length,
                                        uint8_t                    *message_data,
                                        uint32_t                user_tag,
                                        SYSTEM_STATUS            status)
{
    RNC_DVB_ADPT_LISTENER_DATA    listener_data = { 0u, NULL, 0u };
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_TMS_listener");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start. 0x%08X[%u], ID:0x%08X", message_data, message_length, user_tag));
    if( IS_OK(status) )
    {
        E_CND(NULL!=this->context->deliverMsgCb);
        E_CND(NULL!=message_data);
        E_CND(0u!=message_length);
        listener_data.message_data = (uint8_t*)RNC_UTILS_Alloc( message_length );
        E_CND(NULL!=listener_data.message_data);
        listener_data.message_length = message_length;
        memcpy( listener_data.message_data, message_data, listener_data.message_length );
        listener_data.id = user_tag;
        RNC_MT_CallByVal( rnc_dvb_adpt_TMS_listenerCb, (const void*)&listener_data, sizeof(RNC_DVB_ADPT_LISTENER_DATA) );
    }
E_EXIT:
    return;
}

static void rnc_dvb_adapt_ATM_ProfileUpdateListener(uint16_t    profile_id,
                                                    bool        expression_value,
                                                    uint8_t     bit_offset_value,
                                                    bool        last_update_mark,
                                                    void        *pCookie)
{
    SYSTEM_STATUS   stat;
    DIAG_DECLARE_FUNCTION("rnc_dvb_adapt_ATM_ProfileUpdateListener");

    E_AB_CND((void*)this==pCookie);

    DIAG_LOG_INFO(g_rnc_diag_handle, ("profile_id:%u, expression_value:%u, bit_offset_value:%u, last_update_mark:%u, pCookie:0x%08X", profile_id,expression_value, bit_offset_value, last_update_mark, pCookie));

    if( last_update_mark || expression_value ) /* ATM_PROFILE_EXPRESSION_UPDATE_MODE_TRUE */
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("call RNC_PBF_ProfilesUpdate"));
        stat = RNC_PBF_ProfilesUpdate( profile_id, bit_offset_value, last_update_mark ); E_AB(stat);
    }

    if( last_update_mark )
    {
        RNC_MT_CallByVal(rnc_dvb_adpt_ProfileLastUpdateCb, (const void*)&this, sizeof(RNC_DVB_ADPT*));
        DIAG_LOG_INFO(g_rnc_diag_handle, ("call rnc_dvb_adpt_ProfileLastUpdateCb"));
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    DIAG_LOG_INFO(g_rnc_diag_handle, ("end..."));
    return;
}

static void rnc_dvb_adpt_UpdateProfileFiltering(void)
{
    uint8_t             *p = NULL;
    SYSTEM_STATUS       stat;
    LDAI_TMS_ADDRESSING  addressing;
    bool                if_need_open = false;
    int                 i;
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_UpdateProfileFiltering");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start."));
    rnc_dvb_adpt_CloseProfileFiltering();

    p = RNC_PBF_GetCurrentProfileFlags();
    E_CND(p!=NULL);
    for( i = 0; i < LDAI_TMS_PROFILE_FLAG_ARRAY_SIZE; i++ )
    {
        if_need_open = if_need_open || ( 0u != p[ i ] );
    }

    if( if_need_open )
    {
        addressing.type = LDAI_TMS_ADDRESSING_TYPE_PROFILE;
        memcpy( addressing.addressing.profile.profile_flags, p, LDAI_TMS_PROFILE_FLAG_ARRAY_SIZE );

        CALL_EXT_API("RNC_TMS","LDAI_TMS_RequestMessage");
        stat = LDAI_TMS_RequestMessage( (const LDAI_TMS_ADDRESSING*)&addressing,
                                        (LDAI_TMS_DATA_LISTENER)rnc_dvb_adpt_TMS_listener,
                                        TO_ALL_STBs,
                                        &this->tms_request_handle[E_RNC_DVB_FILTERING_TYPE_PROFILE] );
        EXT_API_RET("RNC_TMS","LDAI_TMS_RequestMessage",stat);
        E_AB(stat);
        this->is_filtering[E_RNC_DVB_FILTERING_TYPE_PROFILE] = true;
        RNC_PBF_EnableFilter();
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Open"));
    }

E_EXIT:
    return;
}

static void rnc_dvb_adpt_CloseProfileFiltering(void)
{
    SYSTEM_STATUS   stat;
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_CloseProfileFiltering");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    if( true == this->is_filtering[E_RNC_DVB_FILTERING_TYPE_PROFILE] )
    {
        CALL_EXT_API("RNC_TMS","LDAI_TMS_Cancel");
        stat = LDAI_TMS_Cancel( this->tms_request_handle[E_RNC_DVB_FILTERING_TYPE_PROFILE] );
        EXT_API_RET("RNC_TMS","LDAI_TMS_Cancel",stat);
        E_AB(stat);
        this->is_filtering[E_RNC_DVB_FILTERING_TYPE_PROFILE] = false;
        RNC_PBF_DisableFilter();
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Closed"));
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void rnc_dvb_adpt_ProfileLastUpdateCb(void *data, size_t len)
{
    DIAG_DECLARE_FUNCTION("rnc_dvb_adpt_ProfileLastUpdateCb");

    DIAG_LOG_INFO(g_rnc_diag_handle, ("Start"));
    rnc_dvb_adpt_UpdateProfileFiltering();
}

