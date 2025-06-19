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

#include "ip_http_ack_adpt.h"
#include <stddef.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include <unistd.h>
#include "systemstring.h"
#include "systemlang.h"
#include "rnc_err.h"
#include "rnc_cfg_common.h"
#include "rnc_utils.h"

#define CLK_ID  CLOCK_MONOTONIC /*CLOCK_REALTIME*/
#define ONE_HOUR_S (60u*60u)

#define RNC_HTTPACK_ADPT_XML_HEADER "<?xml version=\"1.0\"?>"

#define RNC_HTTPACK_ADPT_XML_START_ELEMET_ACKNWLDGMNTS "<acknowledgements>"
#define RNC_HTTPACK_ADPT_XML_END_ELEMET_ACKNWLDGMNTS "</acknowledgements>"
#define RNC_HTTPACK_ADPT_XML_START_ELEMET_TOKEN "<token>"
#define RNC_HTTPACK_ADPT_XML_END_ELEMET_TOKEN "</token>"

#define RNC_HTTPACK_ADPT_XML_START_ELEMET_ERRORS "<errors>"
#define RNC_HTTPACK_ADPT_XML_END_ELEMET_ERRORS "</errors>"
#define RNC_HTTPACK_ADPT_XML_START_ELEMET_ERROR "<error>"
#define RNC_HTTPACK_ADPT_XML_END_ELEMET_ERROR "</error>"
#define RNC_HTTPACK_ADPT_XML_START_ELEMET_ERROR_CODE "<errorCode>"
#define RNC_HTTPACK_ADPT_XML_END_ELEMET_ERROR_CODE "</errorCode>"
#define RNC_HTTPACK_ADPT_XML_START_ELEMET_ERR_DSCRPTN "<description>"
#define RNC_HTTPACK_ADPT_XML_END_ELEMET_ERR_DSCRPTN "</description>"

#define RNC_HTTPACK_ADPT_ILLEGAL_RETRY_DURATION (0xffffffff)
#define RNC_HTTPACK_ADPT_RETRY_DURATION_HTTP_CALL (3u*60u*MSEC)

typedef enum RNC_HTTPACK_ADPT_EVENT_TAG
{
    E_RNC_HTTPACK_ADPT_EVENT_UNDEF = 0,
    E_RNC_HTTPACK_ADPT_EVENT_ADDRESS_UPDATE,
    E_RNC_HTTPACK_ADPT_EVENT_NEW_TOKEN_ARRIVED,
    E_RNC_HTTPACK_ADPT_EVENT_NETWORK_ON,
    E_RNC_HTTPACK_ADPT_EVENT_NETWORK_OFF,
    E_RNC_HTTPACK_ADPT_EVENT_ACK_COMPLETED,
    E_RNC_HTTPACK_ADPT_EVENT_ACK_FAILED,
    E_RNC_HTTPACK_ADPT_EVENT_TIMER_AWAKE,
    E_RNC_HTTPACK_ADPT_EVENT_NEW_ERROR_ARRIVED,
    E_RNC_HTTPACK_ADPT_EVENT_LAST
}RNC_HTTPACK_ADPT_EVENT;

typedef enum FSM_QUALIFICATION_TAG
{
    FSM_Q_F0,
    FSM_Q_F1,
    FSM_Q_F2,
    FSM_Q_F3,
    FSM_Q_F4,
    FSM_Q_F5,
    FSM_Q_F6,
    FSM_Q_F7,
    FSM_Q_F8,
    FSM_Q_F9,

    FSM_Q_NOTHING,    /* Nothing to do here */
    FSM_Q_UNEXPECTED,
    FSM_Q_UNDEFINED
} FSM_QUALIFICATION;

typedef struct RNC_ACK_ADPT_HTTP_RETURN_TAG
{
    HTTP_API_ASYNC_Event_t event;
    SYSTEM_STATUS status;
    RNC_HTTPACK_ADPT *this;
}RNC_ACK_ADPT_HTTP_RETURN;

/* callbacks */
/* Callback function for status updates on HTTP request */
static void HTTP_CB (HTTP_API_Handle_t *session_handle, HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData);
/* Callback for main thread to switch back to the main TMC thread */
static void MT_CB(void* userData, size_t dataLen);
static void TIMER_CB(void* userData, size_t dataLen);
static size_t HEADERS_CB(void *ptr, size_t size, size_t nmemb, void *prv_data);

static RNC_MSG_STAT RNC_HTTPACK_ADPT_SendHTTPRequest(RNC_HTTPACK_ADPT *this);
static void RNC_HTTPACK_ADPT_SetTimer(RNC_HTTPACK_ADPT *this,uint32_t time_milli);
static RNC_MSG_STAT RNC_HTTPACK_ADPT_PerformPost(RNC_HTTPACK_ADPT *this);
static void RNC_HTTPACK_ADPT_CreateAckXML(RNC_HTTPACK_ADPT *this);
static void RNC_HTTPACK_ADPT_CreateErrorXML(RNC_HTTPACK_ADPT *this);
static void RNC_HTTPACK_ADPT_DestroyPostXML(RNC_HTTPACK_ADPT *this);

static void RNC_HTTPACK_ADPT_TokenListRemoveUntilItem(RNC_HTTPACK_ADPT *this);
static void RNC_HTTPACK_ADPT_ErrorListRemoveUntilItem(RNC_HTTPACK_ADPT *this);
static void RNC_HTTPACK_ADPT_TokenListFreeItem(RNC_ACK_ADPT_TOKEN_ITEM* item);
static void RNC_HTTPACK_ADPT_ErrorListFreeItem(RNC_ACK_ADPT_ERROR_ITEM* item);
static void RNC_HTTPACK_ADPT_TokenListFreeAll(RNC_HTTPACK_ADPT *this);
static void RNC_HTTPACK_ADPT_ErrorListFreeAll(RNC_HTTPACK_ADPT *this);
static void RNC_HTTPACK_ADPT_TokenListAdd(RNC_HTTPACK_ADPT *this, RNC_ACK_ADPT_TOKEN_ITEM* new_item);
static void RNC_HTTPACK_ADPT_ErrorListAdd(RNC_HTTPACK_ADPT *this, RNC_ACK_ADPT_ERROR_ITEM* new_item);
static char* RNC_HTTPACK_ADPT_Error2String(RNC_SRC_NFY_ERROR error);
/* static uint32_t RNC_HTTPACK_ADPT_RemovePosted(RNC_HTTPACK_ADPT *this); */
static void RNC_HTTPACK_ADPT_AddNewToken(RNC_HTTPACK_ADPT *this,const RNC_ACK_ADPT_TOKEN_OCTET_STRING* token);
static void RNC_HTTPACK_ADPT_AddNewError(RNC_HTTPACK_ADPT *this, RNC_ACK_ADPT_ERROR_ITEM *item);
static void RNC_HTTPACK_ADPT_CreateURI(RNC_HTTPACK_ADPT *this);
static void RNC_HTTPACK_ADPT_StbIdUpdate(RNC_HTTPACK_ADPT *this,uint32_t stb_id);
static void RNC_HTTPACK_ADPT_NetworkUpdate(RNC_HTTPACK_ADPT *this,bool network_status);
static void RNC_HTTPACK_ADPT_Fsm(RNC_HTTPACK_ADPT *this,RNC_HTTPACK_ADPT_EVENT event);
static FSM_QUALIFICATION    RNC_HTTPACK_ADPT_GetQualification(RNC_HTTPACK_ADPT_STATE state, RNC_HTTPACK_ADPT_EVENT event);

#if ( ( IS_DIAG_OUTPUT ) && ( !defined(DIAG_RELEASE_DBG)  || defined(_CDBG_SUPPORT_)) )
static char* RNC_HTTPACK_ADPT_Token2String(RNC_ACK_ADPT_TOKEN_OCTET_STRING* token);
static char* RNC_HTTPACK_ADPT_GetStateStr(RNC_HTTPACK_ADPT_STATE state);
static char* RNC_HTTPACK_ADPT_GetEventStr(RNC_HTTPACK_ADPT_EVENT event);
static char* RNC_HTTPACK_ADPT_GetQualificationWarnStr(FSM_QUALIFICATION q);
static char* RNC_HTTPACK_ADPT_GetPostTypeStr(uint32_t pt);
#endif

static uint32_t RNC_HTTPACK_ADPT_IsNotPostedItemsExist(const RNC_HTTPACK_ADPT *this);

static void RNC_HTTPACK_ADPT_Dump(const RNC_HTTPACK_ADPT *this);

static RNC_MSG_STAT RNC_HTTPACK_ADPT_CreateSession(RNC_HTTPACK_ADPT *this);
static void RNC_HTTPACK_ADPT_DestroySession(RNC_HTTPACK_ADPT *this);
static void RNC_HTTPACK_ADPT_DestroySessionAndQueue(RNC_HTTPACK_ADPT *this);
static bool RNC_HTTPACK_ADPT_Is_Allow_Send(RNC_HTTPACK_ADPT *this);

/*===========================================================================*/
/**  @brief Initialize the RNC_SRC module.
  *@note need to be called withing the TMC context.
  *
  *  @param[in] this - The adapter context.
  *  @param[in] cb - callback function for receiving an TMC message.
  *  @param[in] prv_data - caller client private data to be sent back via the callback function.
  *
  *  @retval    #RNC_STATUS_OK If successful 
  *  @retval    #RNC_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_HTTPACK_ADPT_Init(RNC_HTTPACK_ADPT *this, RNC_MSG_SRC_RECIEVER_CB cb, uint32_t prv_data)
{
    RNC_MSG_STAT stat = RNC_MSG_STATUS_OK;
    struct timespec curr_time;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_Init");

    this->cb = cb;
    this->user_data = prv_data;
    this->slist_http_headers = (HTTP_API_Slist_t*)NULL;/*the header list*/
    this->stb_id_str = NULL;
    this->network_status = false;
    this->check_network_status = RNC_UTILS_GetCheckNetworkStatus();
    this->state = E_RNC_HTTPACK_ADPT_STATE_IDLE;
    
    this->token_root_list = NULL; 
    this->last_ack_item = NULL;
    this->token_list_count = 0;

    this->error_root_list = NULL;
    this->last_err_item = NULL;
    this->error_list_count = 0;
    this->post_buffer_err_list_count = 0;
    RNC_OS_GetMonotonic(&curr_time );
    this->last_error_time_stamp = curr_time.tv_sec - RNC_UTILS_GetOneHourDuration( ONE_HOUR_S );
    
    this->post_buffer = NULL;
    this->post_type = NO_POST;
    this->post_type_all = NO_POST;
    this->timer_handle = RNC_MT_DELAYED_CALL_NULL;
    this->retry_after = RNC_HTTPACK_ADPT_ILLEGAL_RETRY_DURATION;
    this->http_status_code = 0u;

    this->communication_timeout = 0u;

    this->session_handle = NULL;
    this->queue_handle = NULL;
    this->sem.pSem = NULL;
    this->is_need_cancel = false;

    this->timer_handle = RNC_MT_DELAYED_CALL_NULL;

    this->URI[0] = '\0';
    this->urnPath = RNC_UTILS_GetOnDemandServerPath();
    this->url = NULL;
    this->params = RNC_UTILS_Alloc( 2 );
    this->params[ 0 ] = '\0';

    stat = SYSTEMSTRING_Init(); E_AB(stat);
    stat = HTTP_API_Init(); E_AB(stat);
    stat = HTTP_API_ASYNC_Init(); E_AB(stat);

    
    this->slist_http_headers = HTTP_API_SlistAppend(this->slist_http_headers,"Content-Type: text/xml");
    E_CND(this->slist_http_headers != (HTTP_API_Slist_t*)NULL);

    this->is_module_up = true;
    this->http_security_mode = (HTTP_API_SECURITY_MODE_t)RNC_UTILS_GetHttpSecurityMode();

E_EXIT:
    LOG_F_ENDED(stat);
    stat = RNC_UTILS_SetExtRncStat( stat );
    return stat;
}

/*===========================================================================*/
/**  @brief Terminate the RNC_SRC module.
  *@note need to be called withing the TMC context.
  *
  *  @param[in] this - The adapter context.
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
RNC_MSG_STAT RNC_HTTPACK_ADPT_Term(RNC_HTTPACK_ADPT *this)
{
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_Term");

    this->is_module_up = false;

    /*Free the timer if exist*/
    RNC_MT_DelayedCallCancel( &this->timer_handle, true );
    
    RNC_HTTPACK_ADPT_DestroySession( this );

    if( this->slist_http_headers != (HTTP_API_Slist_t*)NULL )
    {
        HTTP_API_SlistFreeAll(this->slist_http_headers);
        this->slist_http_headers = (HTTP_API_Slist_t*)NULL;
    }
    RNC_HTTPACK_ADPT_TokenListFreeAll( this );
    RNC_HTTPACK_ADPT_ErrorListFreeAll( this );
    RNC_HTTPACK_ADPT_DestroyPostXML( this );

    RNC_UTILS_CheckFreeSetNull( (void**)&this->url );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->params );
    RNC_UTILS_CheckFreeSetNull( (void**)&this->stb_id_str );
    
    (void)SYSTEMSTRING_Term();

    (void)HTTP_API_ASYNC_Term();
    (void)HTTP_API_Term();
    
    return RNC_MSG_STATUS_OK;
}

/*===========================================================================*/
/**  @brief Terminate the RNC_SRC module.
  *@note need to be called withing the TMC context.
  *
  *  @param[in] this - The adapter context.
  *  @param[in] type - The type of update.
  *  @param[in] val - The value according to the type .
  *
  *  @retval    #RNC_MSG_STATUS_OK If successful 
  *  @retval    #RNC_MSG_STATUS_FAILURE in case of error.
  */
/*===========================================================================*/
void RNC_HTTPACK_ADPT_StatusUpdate(RNC_HTTPACK_ADPT *this, RNC_ADPTR_NFY_TYPE type, RNC_ADPTR_NFY_VAL val)
{
    struct timespec curr_time;
    uint32_t        byteLength = 0;
    char            *str = NULL;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_StatusUpdate");
    
    E_AB_CND(NULL!=this);

    DIAG_LOG_INFO(g_rnc_diag_handle,("Update! type:%d, val:0x%08X",type,val));
    switch( type )
    {
    case E_RNC_ADPTR_NFY_TYPE_NETWORK:
        if( this->check_network_status )
        {
            RNC_HTTPACK_ADPT_NetworkUpdate( this, (bool)((val) ? true : false) );
        }
        break;
    case E_RNC_ADPTR_NFY_COMMUNICATION_TIMEOUT:       
      /* For fixing Warning Type - [-Wpointer-to-int-cast] */
      #ifdef  ENABLE_LP64_SUPPORT
       this->communication_timeout = (uintptr_t)val;
      #else
      this->communication_timeout = (uint32_t)val;
      #endif /* ENABLE_LP64_SUPPORT */
        DIAG_LOG_INFO(g_rnc_diag_handle,("communication_timeout:%d", this->communication_timeout));
        break;
    case E_RNC_ADPTR_NFY_TYPE_STB_ID_STR:
        str = (char*)val;
        byteLength = strlen( str );
        E_CND(0 < byteLength);
        RNC_UTILS_CheckFreeSetNull( (void**)&this->stb_id_str );
        this->stb_id_str = RNC_UTILS_Alloc( byteLength + 1 );
        E_AB_CND(NULL != this->stb_id_str);
        strncpy( this->stb_id_str, str, byteLength );
        this->stb_id_str[ byteLength ] = '\0';
        DIAG_LOG_INFO(g_rnc_diag_handle,("stb_id_str %s", this->stb_id_str));
        break;
    case E_RNC_ADPTR_NFY_TYPE_STBID:
        if( 0 == RNC_UTILS_GetUniqueAddressingType() )
        {
            /*lint -save -e923*/
         /* For fixing Warning Type - [-Wpointer-to-int-cast] */
         #ifdef  ENABLE_LP64_SUPPORT
           RNC_HTTPACK_ADPT_StbIdUpdate(this, (uintptr_t)val);
          #else
           RNC_HTTPACK_ADPT_StbIdUpdate(this, (uint32_t)val);
         #endif /* ENABLE_LP64_SUPPORT */        
            /*lint -save +e923*/
            DIAG_LOG_INFO(g_rnc_diag_handle,("stb_id %s", this->stb_id_str));
        }
        break;
    case E_RNC_ADPTR_NFY_TYPE_CARD_ID_CLOSE_FILTERING:
    case E_RNC_ADPTR_NFY_TYPE_CARD_ID_OPEN_FILTERING:
        if( 1 == RNC_UTILS_GetUniqueAddressingType() )
        {
            /*lint -save -e923*/        
        /* For fixing Warning Type - [-Wpointer-to-int-cast] */
        #ifdef  ENABLE_LP64_SUPPORT
           RNC_HTTPACK_ADPT_StbIdUpdate(this, (uintptr_t)val);
        #else
           RNC_HTTPACK_ADPT_StbIdUpdate(this, (uint32_t)val);
        #endif /* ENABLE_LP64_SUPPORT */         
            /*lint -save +e923*/
            DIAG_LOG_INFO(g_rnc_diag_handle,("card_id %s", this->stb_id_str));
        }
        break;
    case E_RNC_ADPTR_NFY_TYPE_SCMS_ID_CLOSE_FILTERING:
    case E_RNC_ADPTR_NFY_TYPE_SCMS_ID_OPEN_FILTERING:
        if( 2 == RNC_UTILS_GetUniqueAddressingType() )
        {
            /*lint -save -e923*/
          /* For fixing Warning Type - [-Wpointer-to-int-cast] */
          #ifdef  ENABLE_LP64_SUPPORT
            RNC_HTTPACK_ADPT_StbIdUpdate(this, (uintptr_t)val);
          #else
            RNC_HTTPACK_ADPT_StbIdUpdate(this, (uint32_t)val);
            #endif /* ENABLE_LP64_SUPPORT */
            /*lint -save +e923*/
            DIAG_LOG_INFO(g_rnc_diag_handle,("scms_id %s", this->stb_id_str));
        }
        break;
    case E_RNC_ADPTR_NFY_TYPE_TOKEN:
        RNC_HTTPACK_ADPT_AddNewToken(this,(RNC_ACK_ADPT_TOKEN_OCTET_STRING*)val);
        break;
    case E_RNC_ADPTR_NFY_TYPE_ON_DEMAND_URL:
        str = (char*)val;
        byteLength = strlen( str );
        E_CND(0 < byteLength);
        RNC_UTILS_CheckFreeSetNull( (void**)&this->url );
        this->url = RNC_UTILS_Alloc( byteLength + 1 );
        E_AB_CND(NULL != this->url);
        strncpy( this->url, str, byteLength );
        this->url[ byteLength ] = '\0';
        RNC_UTILS_ParseParams( &(this->url), byteLength + 1, &(this->params) );
        break;
    case E_RNC_ADPTR_NFY_TYPE_ERROR:
        RNC_OS_GetMonotonic(&curr_time );
        if( ( this->last_error_time_stamp + RNC_UTILS_GetOneHourDuration( ONE_HOUR_S ) ) <= curr_time.tv_sec )
        {
            this->last_error_time_stamp = curr_time.tv_sec;
            RNC_HTTPACK_ADPT_AddNewError( this, (RNC_ACK_ADPT_ERROR_ITEM*)val );
        }
        break;
    default:
        break;
    }

E_EXIT:
    return;
}

static RNC_MSG_STAT RNC_HTTPACK_ADPT_PerformPost(RNC_HTTPACK_ADPT *this)
{
    RNC_MSG_STAT status = RNC_MSG_STATUS_FAILURE;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_PerformPost");

    if( RNC_HTTPACK_ADPT_Is_Allow_Send( this ) )
    {
        if( ( NULL != this->token_root_list ) || ( NULL != this->error_root_list ) )
        {
            DIAG_LOG_INFO(g_rnc_diag_handle,("Start"));
            /*If the posted buffer exist (= http post not succeed)and there is no new tokens => do not create the post buffer again*/
            switch( RNC_HTTPACK_ADPT_IsNotPostedItemsExist(this) )
            {
            case F_POST_ACK:
                RNC_HTTPACK_ADPT_CreateAckXML( this );
                break;
            case F_POST_ERROR:
                RNC_HTTPACK_ADPT_CreateErrorXML( this );
                break;
            default:
                break;
            }

            status = RNC_HTTPACK_ADPT_SendHTTPRequest(this);
        }
        else
        {
            DIAG_LOG_INFO(g_rnc_diag_handle,("No need perform post... >> token_root_list:0x%p, error_root_list:0x%p",
                                            this->token_root_list,
                                            this->error_root_list));
            status = RNC_MSG_STATUS_NO_NEED_ACTION;
        }
    }
    else
    {
        DIAG_LOG_WARN(g_rnc_diag_handle,("Canceled >> network status:%s, STBID:%s",
                                    ( this->network_status || (!this->check_network_status) ) ? "On" : "Off",
                                    this->stb_id_str));
        DIAG_LOG_WARN(g_rnc_diag_handle,("         >> urnPath:0x%p, url:0x%p, params:0x%p, communication timeout:%u",
                                    this->urnPath,
                                    this->url,
                                    this->params,
                                    this->communication_timeout));
    }

/*E_EXIT:*/
    LOG_F_ENDED_IW(status);
    return status;
}

static uint32_t RNC_HTTPACK_ADPT_IsNotPostedItemsExist(const RNC_HTTPACK_ADPT *this) 
{
    uint32_t ret = NO_POST;
    const uint32_t r1[] = {NO_POST,NO_POST,NO_POST,NO_POST,
                        F_POST_ERROR,F_POST_ERROR,F_POST_ERROR,NO_POST};
    const uint32_t r2[] = {NO_POST,NO_POST,NO_POST,NO_POST,
                        F_POST_ACK,F_POST_ACK,F_POST_ACK,NO_POST};
    const uint32_t r3[] = {NO_POST,F_POST_ACK,F_POST_ERROR,F_POST_ERROR};
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_IsNotPostedItemsExist");

    if( this->post_buffer != NULL )/*posted buffer exist*/
    {
        switch( this->post_type )
        {
        case F_POST_ERROR:
            ret = r1[RNC_UTILS_B2U(this->error_root_list!=NULL,4)+
                    RNC_UTILS_B2U(this->last_err_item!=NULL,2)+
                    ((this->last_err_item!=NULL)?RNC_UTILS_B2U(this->last_err_item->next_item==NULL,1):0)];
            break;
        case F_POST_ACK:
            ret = r2[RNC_UTILS_B2U(this->token_root_list!=NULL,4)+
                    RNC_UTILS_B2U(this->last_ack_item!=NULL,2)+
                    ((this->last_ack_item!=NULL)?RNC_UTILS_B2U(this->last_ack_item->next_item==NULL,1):0)];

            break;
        default:
            break;
        }
    }
    else
    {
        ret = r3[RNC_UTILS_B2U(this->error_root_list!=NULL,2)+
                RNC_UTILS_B2U(this->token_root_list!=NULL,1)];
    }
/*
E_EXIT:
*/
    return ret;
}

static void RNC_HTTPACK_ADPT_CreateAckXML(RNC_HTTPACK_ADPT *this)
{
    RNC_ACK_ADPT_TOKEN_ITEM *item = NULL;
    size_t                    xml_size = 0;
    char                    *xml = NULL;
    char                    *next_string;
    size_t                    start_ack_element_size;
    size_t                  end_ack_element_size;
    size_t                    start_token_element_size;
    size_t                    end_token_element_size;
    size_t                    xml_header_size;
    size_t                    token_size = 0;
    size_t                    real_token_list_count = 0;
    char                    *token_p = NULL;
    size_t                  alloc_size;
    bool                    untimely_free = false;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_CreateAckXML");

    E_AB_CND(IN_RNC_MAIN_THREAD);
    E_CND(this->token_root_list != NULL);

    xml_header_size = strlen(RNC_HTTPACK_ADPT_XML_HEADER);
    start_ack_element_size = strlen(RNC_HTTPACK_ADPT_XML_START_ELEMET_ACKNWLDGMNTS);
    end_ack_element_size = strlen(RNC_HTTPACK_ADPT_XML_END_ELEMET_ACKNWLDGMNTS);
    start_token_element_size = strlen(RNC_HTTPACK_ADPT_XML_START_ELEMET_TOKEN);
    end_token_element_size = strlen(RNC_HTTPACK_ADPT_XML_END_ELEMET_TOKEN);

    xml_size = xml_header_size +
                        start_ack_element_size + 
                        ( this->token_list_count * ( start_token_element_size + end_token_element_size ) ) +
                        end_ack_element_size;
    /* looping on the list until the end and calculate base64 buffers length */
    item = this->token_root_list;
    while( item != NULL )
    {
        /* calculate base64 buffers length for this token */
        if( ( item->token->size % 3 ) != 0 )
        {
            token_size = ( ( item->token->size / 3 ) + 1 ) * 4;
        }
        else
        {
            token_size = ( item->token->size / 3 ) * 4;
        }
        /* Add to xml size */
        xml_size += token_size;

        /* Continue to the next item */
        item = item->next_item;
    }

    alloc_size = xml_size + 1;
    xml = (char*)RNC_UTILS_Alloc( alloc_size );/*allocate the xml buffer with the NULL character*/
    E_CND(NULL!=xml);
    next_string = xml;

    /*Add the header*/
    strncpy( next_string, RNC_HTTPACK_ADPT_XML_HEADER, alloc_size - 1 );
    alloc_size -= xml_header_size;
    next_string += xml_header_size;
    E_SET(alloc_size>0,untimely_free,true);

    /*Open the root element*/
    strncpy( next_string, RNC_HTTPACK_ADPT_XML_START_ELEMET_ACKNWLDGMNTS, alloc_size - 1 );
    alloc_size -= start_ack_element_size;
    next_string += start_ack_element_size;
    E_SET(alloc_size>0,untimely_free,true);

    /*looping on the list until the end*/
    item = this->token_root_list;
    while( item != NULL )
    {
        /*Open the token element*/
        strncpy( next_string, RNC_HTTPACK_ADPT_XML_START_ELEMET_TOKEN, alloc_size - 1 );
        alloc_size -= start_token_element_size;
        next_string += start_token_element_size;
        E_SET(alloc_size>0,untimely_free,true);

        /*Add the token*/
        /* int RNC_UTILS_Base64_Encode(const char *src, uint32_t len, char **res); */
        token_size = RNC_UTILS_Base64_Encode( (const char*)item->token->buf, (uint32_t)item->token->size, &token_p );
        memcpy(next_string,token_p,(size_t)token_size);
        RNC_UTILS_CheckFreeSetNull( (void**)&token_p );
        alloc_size -= token_size;
        next_string += token_size;
        E_SET(alloc_size>0,untimely_free,true);

        /*Close the token element*/
        strncpy( next_string, RNC_HTTPACK_ADPT_XML_END_ELEMET_TOKEN, alloc_size - 1 );
        alloc_size -= end_token_element_size;
        next_string += end_token_element_size;
        E_SET(alloc_size>0,untimely_free,true);

        /*Update the last posted token*/
        this->last_ack_item = item;

        /*Continue to the next item*/
        item = item->next_item;

        real_token_list_count++;
    }

    /*Close the root element*/
    strncpy( next_string, RNC_HTTPACK_ADPT_XML_END_ELEMET_ACKNWLDGMNTS, alloc_size - 1 );
    alloc_size -= end_ack_element_size;
    next_string += end_ack_element_size;
    E_SET(alloc_size>0,untimely_free,true);

    E_SET(((int)strlen(xml)) <= xml_size,untimely_free,true);
    E_SET(real_token_list_count == this->token_list_count,untimely_free,true);
    E_SET(NULL == this->post_buffer,untimely_free,true);

    DIAG_LOG_INFO(g_rnc_diag_handle,("The XML to post: %s", xml));
    this->post_buffer = xml;
    this->post_buffer_len = (int)strlen(xml);
    this->post_type = F_POST_ACK;
E_EXIT:
    if( untimely_free )
    {
        DIAG_LOG_WARN(g_rnc_diag_handle,("untimely xml free"));
        RNC_UTILS_CheckFreeSetNull( (void**)&xml );
    }
    DIAG_LOG_INFO(g_rnc_diag_handle,("List count:%d:", this->token_list_count));
    RNC_HTTPACK_ADPT_TokenListRemoveUntilItem( this );
    return;
}

static void RNC_HTTPACK_ADPT_CreateErrorXML(RNC_HTTPACK_ADPT *this)
{

    RNC_ACK_ADPT_ERROR_ITEM    *item = NULL;
    size_t                    xml_size = 0;
    char                    *xml = NULL;
    char                    *next_string;
    size_t                    start_errors_element_size;
    size_t                    end_errors_element_size;
    size_t                    start_err_element_size;
    size_t                    end_err_element_size;
    size_t                    start_err_code_element_size;
    size_t                    end_err_code_element_size;
    size_t                    start_dscrpt_element_size;
    size_t                    end_dscrpt_element_size;
    size_t                    xml_header_size;
    size_t                    err_size = 0;
    size_t                    real_error_list_count = 0;
    char                    *err_str = NULL;
    size_t                  alloc_size;
    bool                    untimely_free = false;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_CreateErrorXML");

    E_AB_CND(IN_RNC_MAIN_THREAD);
    E_CND(this->error_root_list != NULL);

    xml_header_size = strlen(RNC_HTTPACK_ADPT_XML_HEADER);

    start_errors_element_size = strlen(RNC_HTTPACK_ADPT_XML_START_ELEMET_ERRORS);
    end_errors_element_size = strlen(RNC_HTTPACK_ADPT_XML_END_ELEMET_ERRORS);
    start_err_element_size = strlen(RNC_HTTPACK_ADPT_XML_START_ELEMET_ERROR);
    end_err_element_size = strlen(RNC_HTTPACK_ADPT_XML_END_ELEMET_ERROR);
    start_err_code_element_size = strlen(RNC_HTTPACK_ADPT_XML_START_ELEMET_ERROR_CODE);
    end_err_code_element_size = strlen(RNC_HTTPACK_ADPT_XML_END_ELEMET_ERROR_CODE);
    start_dscrpt_element_size = strlen(RNC_HTTPACK_ADPT_XML_START_ELEMET_ERR_DSCRPTN);
    end_dscrpt_element_size = strlen(RNC_HTTPACK_ADPT_XML_END_ELEMET_ERR_DSCRPTN);

    xml_size = xml_header_size +
                        start_errors_element_size + 
                        ( this->error_list_count * ( start_err_element_size + end_err_element_size +
                                                     start_err_code_element_size + end_err_code_element_size +
                                                     start_dscrpt_element_size + end_dscrpt_element_size ) ) +
                        end_errors_element_size;
    /* looping on the list until the end and calculate buffers length */
    item = this->error_root_list;
    while( item != NULL )
    {
        /* Add to xml size */
        xml_size += strlen( RNC_HTTPACK_ADPT_Error2String( item->error ) );
        xml_size += strlen( item->description );

        /* Continue to the next item */
        item = item->next_item;
    }

    alloc_size = (uint32_t)xml_size + 1u;
    xml = (char*)RNC_UTILS_Alloc( alloc_size );/*allocate the xml buffer with the NULL character*/
    E_CND(NULL != xml);
    next_string = xml;

    /*Add the header*/
    strncpy( next_string, RNC_HTTPACK_ADPT_XML_HEADER, alloc_size - 1 );
    alloc_size -= xml_header_size;
    next_string += xml_header_size;
    E_SET(alloc_size>0,untimely_free,true);

    /*Open the root element*/
    strncpy( next_string, RNC_HTTPACK_ADPT_XML_START_ELEMET_ERRORS, alloc_size - 1 );
    alloc_size -= start_errors_element_size;
    next_string += start_errors_element_size;
    E_SET(alloc_size>0,untimely_free,true);

    /*looping on the list until the end*/
    item = this->error_root_list;
    while( item != NULL )
    {
        /*Open the error element*/
        strncpy( next_string, RNC_HTTPACK_ADPT_XML_START_ELEMET_ERROR, alloc_size - 1 );
        alloc_size -= start_err_element_size;
        next_string += start_err_element_size;
        E_SET(alloc_size>0,untimely_free,true);

        /*Open the errorCode element*/
        strncpy( next_string, RNC_HTTPACK_ADPT_XML_START_ELEMET_ERROR_CODE, alloc_size - 1 );
        alloc_size -= start_err_code_element_size;
        next_string += start_err_code_element_size;
        E_SET(alloc_size>0,untimely_free,true);

        /*Add the errorCode*/
        err_str = RNC_HTTPACK_ADPT_Error2String( item->error );
        err_size = strlen( err_str );
        memcpy(next_string,err_str,err_size);
        alloc_size -= err_size;
        next_string += err_size;
        E_SET(alloc_size>0,untimely_free,true);

        /*Close the errorCode element*/
        strncpy( next_string, RNC_HTTPACK_ADPT_XML_END_ELEMET_ERROR_CODE, alloc_size - 1 );
        alloc_size -= end_err_code_element_size;
        next_string += end_err_code_element_size;
        E_SET(alloc_size>0,untimely_free,true);

        /*Open the description element*/
        strncpy( next_string, RNC_HTTPACK_ADPT_XML_START_ELEMET_ERR_DSCRPTN, alloc_size - 1 );
        alloc_size -= start_dscrpt_element_size;
        next_string += start_dscrpt_element_size;
        E_SET(alloc_size>0,untimely_free,true);

        /*Add the description*/
        err_size = strlen( item->description );
        memcpy(next_string,item->description,err_size);
        alloc_size -= err_size;
        next_string += err_size;
        E_SET(alloc_size>0,untimely_free,true);

        /*Close the description element*/
        strncpy( next_string, RNC_HTTPACK_ADPT_XML_END_ELEMET_ERR_DSCRPTN, alloc_size - 1 );
        alloc_size -= end_dscrpt_element_size;
        next_string += end_dscrpt_element_size;
        E_SET(alloc_size>0,untimely_free,true);

        /*Close the error element*/
        strncpy( next_string, RNC_HTTPACK_ADPT_XML_END_ELEMET_ERROR, alloc_size - 1 );
        alloc_size -= end_err_element_size;
        next_string += end_err_element_size;
        E_SET(alloc_size>0,untimely_free,true);

        /*Update the last posted err*/
        this->last_err_item = item;

        /*Continue to the next item*/
        item = item->next_item;

        real_error_list_count++;
    }

    /*Close the root element*/
    strncpy( next_string, RNC_HTTPACK_ADPT_XML_END_ELEMET_ERRORS, alloc_size - 1 );
    alloc_size -= end_errors_element_size;
    next_string += end_errors_element_size;
    E_SET(alloc_size>0,untimely_free,true);

    E_SET(((int)strlen(xml)) <= xml_size,untimely_free,true);
    E_SET(real_error_list_count == this->error_list_count,untimely_free,true);
    E_SET(NULL == this->post_buffer,untimely_free,true);

    DIAG_LOG_INFO(g_rnc_diag_handle,("The XML to post: %s", xml));
    this->post_buffer = xml;
    this->post_buffer_len = (int)strlen(xml);
    this->post_type = F_POST_ERROR;
E_EXIT:
    if( untimely_free )
    {
        DIAG_LOG_WARN(g_rnc_diag_handle,("untimely xml free"));
        RNC_UTILS_CheckFreeSetNull( (void**)&xml );
    }
    DIAG_LOG_INFO(g_rnc_diag_handle,("List count:%d:", this->error_list_count));
    RNC_HTTPACK_ADPT_ErrorListRemoveUntilItem( this );
    return;
}

static void RNC_HTTPACK_ADPT_DestroyPostXML(RNC_HTTPACK_ADPT *this)
{
    RNC_UTILS_CheckFreeSetNull( (void**)&this->post_buffer );
    this->post_buffer_len = 0;
}

static void RNC_HTTPACK_ADPT_TokenListFreeAll(RNC_HTTPACK_ADPT *this)
{
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_TokenListFreeAll");

    if( 0 != this->token_list_count )
    {
        DIAG_LOG_WARN(g_rnc_diag_handle,("token_list_count:%u", this->token_list_count));
    }
    this->last_ack_item = NULL;

    RNC_HTTPACK_ADPT_TokenListRemoveUntilItem( this );
    return;
}

static void RNC_HTTPACK_ADPT_ErrorListFreeAll(RNC_HTTPACK_ADPT *this)
{
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_ErrorListFreeAll");

    if( 0 < this->error_list_count )
    {
        DIAG_LOG_WARN(g_rnc_diag_handle,("error_list_count:%u", this->error_list_count));
    }
    this->last_err_item = NULL;
    RNC_HTTPACK_ADPT_ErrorListRemoveUntilItem( this );
    return;
}

/*Add a new item to the end of the list*/
static void RNC_HTTPACK_ADPT_TokenListAdd(RNC_HTTPACK_ADPT *this, RNC_ACK_ADPT_TOKEN_ITEM* new_item)
{
    RNC_ACK_ADPT_TOKEN_ITEM *item;

    /*Going to the end of the list and add the item*/
    if( this->token_root_list != NULL )
    {
        item = this->token_root_list;
        while( NULL != item->next_item )
        {
            item = item->next_item;
        }
        item->next_item = new_item;
    }
    else
    {
        this->token_root_list = new_item;
    }

    new_item->next_item = NULL; /*verify that we are pointing to NULL*/
}

static void RNC_HTTPACK_ADPT_ErrorListAdd(RNC_HTTPACK_ADPT *this, RNC_ACK_ADPT_ERROR_ITEM* new_item) /* gcov 43% */
{
    RNC_ACK_ADPT_ERROR_ITEM *item;

    /*Going to the end of the list and add the item*/
    if( this->error_root_list != NULL )
    {
        item = this->error_root_list;
        while( NULL != item->next_item )
        {
            item = item->next_item;
        }
        item->next_item = new_item;
    }
    else
    {
        this->error_root_list = new_item;
    }

    new_item->next_item = NULL; /*verify that we are pointing to NULL*/
}

#define MAX_TOKEN_STR_SIZE        128
#define MAX_PRINTED_TOKEN_SIZE    20
/*lint -save -e818*/
#if ( ( IS_DIAG_OUTPUT ) && ( !defined(DIAG_RELEASE_DBG)  || defined(_CDBG_SUPPORT_)) )
static char* RNC_HTTPACK_ADPT_Token2String(RNC_ACK_ADPT_TOKEN_OCTET_STRING* token)
{
    static char buf[MAX_TOKEN_STR_SIZE];
    int            i, l, len;

    len = ( token->size < MAX_PRINTED_TOKEN_SIZE ) ? token->size : MAX_PRINTED_TOKEN_SIZE;
    buf[ 0 ] = 0;
    l = 0;

    l += snprintf( &(buf[ l ]), MAX_TOKEN_STR_SIZE - l, "\"" );
    for( i = 0; i < len; i++ )
    {
        if( isprint( (int)token->buf[ i ] ) )
        {
            l += snprintf( &(buf[ l ]), MAX_TOKEN_STR_SIZE - l, "%c", token->buf[ i ] );
        }
        else
        {
            l += snprintf( &(buf[ l ]), MAX_TOKEN_STR_SIZE - l, "." );
        }
    }
    if( len < token->size )
    {
        l += snprintf( &(buf[ l ]), MAX_TOKEN_STR_SIZE - l, "..." );
    }
    l += snprintf( &(buf[ l ]), MAX_TOKEN_STR_SIZE - l, "\"[" );
    for( i = 0; i < len; i++ )
    {
        l += snprintf( &(buf[ l ]), MAX_TOKEN_STR_SIZE - l, "%02X", token->buf[ i ] );
    }
    if( len < token->size )
    {
        l += snprintf( &(buf[ l ]), MAX_TOKEN_STR_SIZE - l, "..." );
    }
    l += snprintf( &(buf[ l ]), MAX_TOKEN_STR_SIZE - l, "]" );

    return &buf[ 0 ];
}
#endif
/*lint -save +e818*/

#define MAX_ERROR_STR_SIZE    16
static char* RNC_HTTPACK_ADPT_Error2String(RNC_SRC_NFY_ERROR error)
{
    static char buf[MAX_ERROR_STR_SIZE];

    snprintf( buf, MAX_ERROR_STR_SIZE, "ERR%03d", error );

    return &buf[ 0 ];
}

/*Brief: remove all items and free all the related data from the start of the list until the given item including the item*/
static void RNC_HTTPACK_ADPT_TokenListRemoveUntilItem(RNC_HTTPACK_ADPT *this)
{
    RNC_ACK_ADPT_TOKEN_ITEM        *item = NULL;
    RNC_ACK_ADPT_TOKEN_ITEM        *last_item = NULL;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_TokenListRemoveUntilItem");

    /*Going to the end of the list and add the item*/
    item = this->token_root_list;
    while( item != NULL ) /*loop until the end of the list if last_item is the last one*/
    {
        item = item->next_item; /*keep the next item*/
        last_item = this->token_root_list;
        RNC_HTTPACK_ADPT_TokenListFreeItem( this->token_root_list );/*free current item as it is not NULL*/
        this->token_list_count--;
        this->token_root_list = (RNC_ACK_ADPT_TOKEN_ITEM*)item;/*move the root ahead*/
        if( last_item == this->last_ack_item )
        {
            break; /*stop if last freed item was last_item*/
        }    
    }
    if( NULL == this->token_root_list )
    {
        this->last_ack_item = NULL;
        E_AB_CND( 0 == this->token_list_count );
    }
E_AB_EXIT_LABEL
    return;
}

static void RNC_HTTPACK_ADPT_ErrorListRemoveUntilItem(RNC_HTTPACK_ADPT *this)
{
    RNC_ACK_ADPT_ERROR_ITEM        *item = NULL;
    RNC_ACK_ADPT_ERROR_ITEM        *last_item = NULL;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_ErrorListRemoveUntilItem");

    /*Going to the end of the list and add the item*/
    item = this->error_root_list;
    while( item != NULL ) /*loop until the end of the list if last_item is the last one*/
    {
        item = item->next_item; /*keep the next item*/
        last_item = this->error_root_list;
        RNC_HTTPACK_ADPT_ErrorListFreeItem( this->error_root_list );/*free current item as it is not NULL*/
        this->error_list_count--;
        this->error_root_list = (RNC_ACK_ADPT_ERROR_ITEM*)item;/*move the root ahead*/
        if( last_item == this->last_err_item )
        {
            break; /*stop if last freed item was last_item*/
        }    
    }        
    if( NULL == this->error_root_list )
    {
        this->last_err_item = NULL;
        E_AB_CND( 0 == this->error_list_count );
    }
E_AB_EXIT_LABEL
    return;
}

static void RNC_HTTPACK_ADPT_TokenListFreeItem(RNC_ACK_ADPT_TOKEN_ITEM* item)
{
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_TokenListFreeItem");

    E_AB_CND( NULL != item );
    /*Free the token buffer*/
    RNC_UTILS_CheckFreeSetNull( (void**)&(item->token->buf) );

    /*Free the token*/
    RNC_UTILS_CheckFreeSetNull( (void**)&(item->token) );

    /*Free the item*/
    RNC_UTILS_CheckFreeSetNull( (void**)&(item) );

E_AB_EXIT_LABEL
    return;
}

static void RNC_HTTPACK_ADPT_ErrorListFreeItem(RNC_ACK_ADPT_ERROR_ITEM* item)
{
    /*Free the item*/
    RNC_UTILS_CheckFreeSetNull( (void**)&(item) );
}

/*
static uint32_t RNC_HTTPACK_ADPT_RemovePosted(RNC_HTTPACK_ADPT *this)
{
    if( F_POST_ACK == this->post_type )
    {
        RNC_HTTPACK_ADPT_TokenListRemoveUntilItem( this );
        this->last_ack_item = NULL;
    }
    else if( F_POST_ERROR == this->post_type )
    {
        RNC_HTTPACK_ADPT_ErrorListRemoveUntilItem( this );
        this->last_err_item = NULL;
    }
    this->post_type = NO_POST;
    RNC_HTTPACK_ADPT_Dump( this );
    return RNC_HTTPACK_ADPT_IsNotPostedItemsExist(this);
}
*/

static void RNC_HTTPACK_ADPT_AddNewToken(RNC_HTTPACK_ADPT *this,const RNC_ACK_ADPT_TOKEN_OCTET_STRING* token)
{
    RNC_ACK_ADPT_TOKEN_ITEM *new_item = NULL;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_AddNewToken");
    
    E_AB_CND(IN_RNC_MAIN_THREAD);

    if( RNC_HTTPACK_ADPT_Is_Allow_Send( this) )
    {
        new_item = (RNC_ACK_ADPT_TOKEN_ITEM*)RNC_UTILS_Alloc( sizeof(RNC_ACK_ADPT_TOKEN_ITEM) );
        E_AB_CND(NULL != new_item);
        new_item->next_item = NULL;
        new_item->token = (RNC_ACK_ADPT_TOKEN_OCTET_STRING*)token;
        this->post_type_all |= F_POST_ACK;
        RNC_HTTPACK_ADPT_TokenListAdd( this, new_item );
        ++(this->token_list_count);
        DIAG_LOG_INFO(g_rnc_diag_handle,("New token:%s was added! len:%d count:%d",
                                        RNC_HTTPACK_ADPT_Token2String( new_item->token ),
                                        new_item->token->size, this->token_list_count));
        RNC_HTTPACK_ADPT_Fsm(this,E_RNC_HTTPACK_ADPT_EVENT_NEW_TOKEN_ARRIVED);
    }
    else
    {
        DIAG_LOG_WARN(g_rnc_diag_handle, ("Adapter disallow. Unable to send Ack!"));
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void RNC_HTTPACK_ADPT_AddNewError(RNC_HTTPACK_ADPT *this, RNC_ACK_ADPT_ERROR_ITEM *item)
{
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_AddNewError");

    E_AB_CND(IN_RNC_MAIN_THREAD);

    if( RNC_HTTPACK_ADPT_Is_Allow_Send( this) )
    {
        this->post_type_all |= F_POST_ERROR;
        RNC_HTTPACK_ADPT_ErrorListAdd( this, item );
        ++(this->error_list_count);
        DIAG_LOG_INFO(g_rnc_diag_handle,("New error was added! %s[%s] count:%d",
                         RNC_HTTPACK_ADPT_Error2String( item->error ), item->description, this->error_list_count));
        RNC_HTTPACK_ADPT_Fsm( this, E_RNC_HTTPACK_ADPT_EVENT_NEW_ERROR_ARRIVED );
    }
    else
    {
        DIAG_LOG_WARN(g_rnc_diag_handle, ("Adapter disallow. Unable to send ERR!"));
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

static void RNC_HTTPACK_ADPT_CreateURI(RNC_HTTPACK_ADPT *this)
{
    this->URI[0] = '\0';
    /* === The structure of the UR ===
        URI = URL + / + URN
        URL = scheme://authority
        URN = path and request...
    ================================== */
    snprintf( this->URI, URI_MAX_LEN,
            "%s/%s/%s?deviceId=%s&%s",
            this->url, this->urnPath,
            ( F_POST_ACK == this->post_type ) ? "acknowledge" : "error",
            this->stb_id_str,
            this->params );
}

static void RNC_HTTPACK_ADPT_StbIdUpdate(RNC_HTTPACK_ADPT *this,uint32_t stb_id)
{
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_StbIdUpdate");

    if( NULL == this->stb_id_str )
        {
        this->stb_id_str = (char*)RNC_UTILS_Alloc( STB_ID_STR_LEN );
        }
    E_CND(NULL!=this->stb_id_str);
    (void)snprintf( this->stb_id_str, STB_ID_STR_LEN - 1,"%u", stb_id );
					
					
E_EXIT:
    return;
}

static void RNC_HTTPACK_ADPT_NetworkUpdate(RNC_HTTPACK_ADPT *this,bool network_status)
{
    if(this->network_status != network_status)
    {
        this->network_status = network_status;
        if( this->network_status == false )
        {
            if( NULL != this->session_handle )
            {
                RNC_HTTPACK_ADPT_DestroySession( this );
            }
            RNC_HTTPACK_ADPT_Fsm(this,E_RNC_HTTPACK_ADPT_EVENT_NETWORK_OFF);
        }
        else
        {
            RNC_HTTPACK_ADPT_Fsm(this,E_RNC_HTTPACK_ADPT_EVENT_NETWORK_ON);
        }
    }
}

static void RNC_HTTPACK_ADPT_Fsm(RNC_HTTPACK_ADPT *this,RNC_HTTPACK_ADPT_EVENT event)
{
    RNC_MSG_STAT        status = RNC_MSG_STATUS_OK;
    uint32_t            retry_after;
    FSM_QUALIFICATION    qualification;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_Fsm");

    E_AB_CND(IN_RNC_MAIN_THREAD);

    qualification = RNC_HTTPACK_ADPT_GetQualification( this->state, event );

    DIAG_LOG_INFO(g_rnc_diag_handle, ("ENTER: state:%s event:%s %s", 
                                    RNC_HTTPACK_ADPT_GetStateStr(this->state),
                                    RNC_HTTPACK_ADPT_GetEventStr(event),
                                    RNC_HTTPACK_ADPT_GetQualificationWarnStr(qualification)));
    E_AB_CND(FSM_Q_UNDEFINED!=qualification);
    E_CND(FSM_Q_UNEXPECTED!=qualification);
    E_CND_SILENTLY(FSM_Q_NOTHING!=qualification);

    switch( qualification )
    {
    case FSM_Q_F0:
        /*    state - E_RNC_HTTPACK_ADPT_STATE_IDLE
            event - E_RNC_HTTPACK_ADPT_EVENT_NEW_ERROR_ARRIVED ||
                    E_RNC_HTTPACK_ADPT_EVENT_ADDRESS_UPDATE ||
                    E_RNC_HTTPACK_ADPT_EVENT_NEW_TOKEN_ARRIVED ||
                    E_RNC_HTTPACK_ADPT_EVENT_NETWORK_ON ||
                    E_RNC_HTTPACK_ADPT_EVENT_TIMER_AWAKE */
        status = RNC_HTTPACK_ADPT_PerformPost(this);
        if(IS_OK(status))
        {
            RNC_HTTPACK_ADPT_SetTimer( this, RNC_HTTPACK_ADPT_RETRY_DURATION_HTTP_CALL );
            this->state = E_RNC_HTTPACK_ADPT_STATE_PENDING_REQUEST;
        }
        break;

    case FSM_Q_F1:
        /*    state - E_RNC_HTTPACK_ADPT_STATE_PENDING_REQUEST
            event - E_RNC_HTTPACK_ADPT_EVENT_NEW_ERROR_ARRIVED ||
                    E_RNC_HTTPACK_ADPT_EVENT_NEW_TOKEN_ARRIVED */
        RNC_HTTPACK_ADPT_Dump(this);
        break;

    case FSM_Q_F2:
        /*    state - E_RNC_HTTPACK_ADPT_STATE_PENDING_REQUEST
            event - E_RNC_HTTPACK_ADPT_EVENT_NETWORK_OFF */
        this->state = E_RNC_HTTPACK_ADPT_STATE_NETWORK_DOWN;
        break;

    case FSM_Q_F3:    
        /*    state - E_RNC_HTTPACK_ADPT_STATE_PENDING_REQUEST
            event - E_RNC_HTTPACK_ADPT_EVENT_ACK_COMPLETED */
        if( ( this->last_ack_item == NULL ) && ( this->token_root_list != NULL ) )
        {
            status = RNC_HTTPACK_ADPT_PerformPost(this);
            if(IS_OK(status))
            {
                RNC_HTTPACK_ADPT_SetTimer( this, RNC_HTTPACK_ADPT_RETRY_DURATION_HTTP_CALL );
            }
            else
            {
                DIAG_LOG_ERROR(g_rnc_diag_handle,("RNC_HTTPACK_ADPT_PerformPost return status:0x%08X",status));
                this->state = E_RNC_HTTPACK_ADPT_STATE_IDLE;/*try to recover in release version*/
            }
        }
        else
        {
            this->state = E_RNC_HTTPACK_ADPT_STATE_IDLE;
        }
        break;

    case FSM_Q_F4:
        /*    state - E_RNC_HTTPACK_ADPT_STATE_PENDING_REQUEST
            event - E_RNC_HTTPACK_ADPT_EVENT_TIMER_AWAKE */
        status = RNC_HTTPACK_ADPT_PerformPost(this);
        if(IS_OK(status))
        {
            RNC_HTTPACK_ADPT_SetTimer( this, RNC_HTTPACK_ADPT_RETRY_DURATION_HTTP_CALL );
        }
        else
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle,("RNC_HTTPACK_ADPT_PerformPost return status:0x%08X",status));
            this->state = E_RNC_HTTPACK_ADPT_STATE_IDLE;/*try to recover in release version*/
        }
        break;

    case FSM_Q_F5:
        /*    state - E_RNC_HTTPACK_ADPT_STATE_PENDING_REQUEST
            event - E_RNC_HTTPACK_ADPT_EVENT_ACK_FAILED */
        retry_after = ( this->retry_after != RNC_HTTPACK_ADPT_ILLEGAL_RETRY_DURATION ) ? this->retry_after : RNC_UTILS_GetRetryDuration5XX() * MSEC;
        DIAG_LOG_WARN(g_rnc_diag_handle, ("E_RNC_HTTPACK_ADPT_EVENT_ACK_FAILED. Set retry after %d mSec", retry_after));
        RNC_HTTPACK_ADPT_SetTimer( this, retry_after );
        this->state = E_RNC_HTTPACK_ADPT_STATE_COOLING_TIME;
        break;

    case FSM_Q_F6:
        /*    state - E_RNC_HTTPACK_ADPT_STATE_COOLING_TIME
            event - E_RNC_HTTPACK_ADPT_EVENT_NETWORK_OFF */
        this->state = E_RNC_HTTPACK_ADPT_STATE_NETWORK_DOWN;
        break;

    case FSM_Q_F7:
        /*    state - E_RNC_HTTPACK_ADPT_STATE_COOLING_TIME
            event - E_RNC_HTTPACK_ADPT_EVENT_TIMER_AWAKE */
        this->state = E_RNC_HTTPACK_ADPT_STATE_PENDING_REQUEST;
        RNC_HTTPACK_ADPT_Fsm(this,E_RNC_HTTPACK_ADPT_EVENT_TIMER_AWAKE);
        break;

    case FSM_Q_F8:
        /*    state - E_RNC_HTTPACK_ADPT_STATE_NETWORK_DOWN
            event - E_RNC_HTTPACK_ADPT_EVENT_NETWORK_ON */
        this->state = E_RNC_HTTPACK_ADPT_STATE_PENDING_REQUEST;
        break;

    case FSM_Q_F9:
        /*    state - E_RNC_HTTPACK_ADPT_STATE_NETWORK_DOWN
            event - E_RNC_HTTPACK_ADPT_EVENT_ACK_COMPLETED ||
                    E_RNC_HTTPACK_ADPT_EVENT_ACK_FAILED ||
                    E_RNC_HTTPACK_ADPT_EVENT_TIMER_AWAKE */
        this->state = E_RNC_HTTPACK_ADPT_STATE_IDLE;
        break;

    default:
        break;
    }

E_EXIT:
    DIAG_LOG_INFO(g_rnc_diag_handle, ("E_EXIT: state:%s ", 
                                    RNC_HTTPACK_ADPT_GetStateStr(this->state)) );
}

static FSM_QUALIFICATION RNC_HTTPACK_ADPT_GetQualification(RNC_HTTPACK_ADPT_STATE state, RNC_HTTPACK_ADPT_EVENT event)
{
    FSM_QUALIFICATION ret;
    const FSM_QUALIFICATION q[E_RNC_HTTPACK_ADPT_EVENT_LAST][E_RNC_HTTPACK_ADPT_STATE_LAST] =
    {
                    /* STATE_UNDEF,        STATE_IDLE,            STATE_PENDING_REQUEST,    STATE_COOLING_TIME, STATE_NETWORK_DOWN */
/*EVENT_UNDEF        */{FSM_Q_UNDEFINED,    FSM_Q_UNDEFINED,    FSM_Q_UNDEFINED,        FSM_Q_UNDEFINED,    FSM_Q_UNDEFINED},
/*ADDRESS_UPDATE    */{FSM_Q_UNDEFINED,    FSM_Q_F0,            FSM_Q_NOTHING,            FSM_Q_NOTHING,        FSM_Q_NOTHING},
/*NEW_TOKEN_ARRIVED    */{FSM_Q_UNDEFINED,    FSM_Q_F0,            FSM_Q_F1,                FSM_Q_NOTHING,        FSM_Q_NOTHING},
/*NETWORK_ON        */{FSM_Q_UNDEFINED,    FSM_Q_F0,            FSM_Q_UNEXPECTED,        FSM_Q_NOTHING,        FSM_Q_F8},
/*NETWORK_OFF        */{FSM_Q_UNDEFINED,    FSM_Q_NOTHING,        FSM_Q_F2,                FSM_Q_F6,            FSM_Q_NOTHING},
/*ACK_COMPLETED        */{FSM_Q_UNDEFINED,    FSM_Q_UNEXPECTED,    FSM_Q_F3,                FSM_Q_UNEXPECTED,    FSM_Q_F9},
/*ACK_FAILED        */{FSM_Q_UNDEFINED,    FSM_Q_UNEXPECTED,    FSM_Q_F5,                FSM_Q_UNEXPECTED,    FSM_Q_F9},
/*TIMER_AWAKE        */{FSM_Q_UNDEFINED,    FSM_Q_F0,            FSM_Q_F4,                FSM_Q_F7,            FSM_Q_F9},
/*NEW_ERROR_ARRIVED    */{FSM_Q_UNDEFINED,    FSM_Q_F0,            FSM_Q_F1,                FSM_Q_NOTHING,        FSM_Q_NOTHING}
    };
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_GetQualification");

    E_AB_SET(event < E_RNC_HTTPACK_ADPT_EVENT_LAST,ret,FSM_Q_UNDEFINED);
    E_AB_SET(state < E_RNC_HTTPACK_ADPT_STATE_LAST,ret,FSM_Q_UNDEFINED);

    ret = q[ event ][ state ];
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return ret;
}


static void RNC_HTTPACK_ADPT_SetTimer(RNC_HTTPACK_ADPT *this,uint32_t time_milli)
{
    SYSTEM_STATUS status = RNC_MSG_STATUS_OK;

    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_SetTimer");

    /*First cancel the previous timer if exist*/
    RNC_MT_DelayedCallCancel( &this->timer_handle, false );

    status = RNC_MT_DelayedCallByRef(TIMER_CB, (void*)this, time_milli, &this->timer_handle);
    RNC_DIAG_ASSERT_STAT_IS_OK(status);
}

static RNC_MSG_STAT RNC_HTTPACK_ADPT_SendHTTPRequest(RNC_HTTPACK_ADPT *this)
{
    SYSTEM_STATUS status = HTTP_API_E_OK;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_SendHTTPRequest");
    
    status |= RNC_HTTPACK_ADPT_CreateSession( this ); E(status);

    RNC_HTTPACK_ADPT_CreateURI(this);
    DIAG_LOG_INFO(g_rnc_diag_handle,("URI: %s", this->URI));
/*lint -save -e960*/
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_URL, this->URI);
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_POSTFIELDS, this->post_buffer);
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_POSTFIELDSIZE,this->post_buffer_len);
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_TIMEOUT, this->communication_timeout ); /* 60 */
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_CONNECTTIMEOUT, RNC_UTILS_GetConnectionTimeOut( 20 ) );
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_HTTPHEADER,this->slist_http_headers);
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_WRITEHEADER, this);
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_HEADERFUNCTION,HEADERS_CB);
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_USERAGENT,RNC_HTTP_USER_AGENT_NAME);
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_SECURITY_MODE,this->http_security_mode);
    status |= HTTP_API_ASYNC_Perform(this->queue_handle, this->session_handle, HTTP_CB, this);
/*lint -save +e960*/
    if( IS_OK(status) )
    {
        this->is_need_cancel = true;
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,("HTTP_API_... failed with status=0x%08X", status));
        RNC_HTTPACK_ADPT_DestroySession( this );
    }

E_EXIT:
    LOG_F_ENDED(status);
    return (RNC_MSG_STAT)status;
}

static void MT_CB(void* userData, size_t dataLen)
{
    RNC_ACK_ADPT_HTTP_RETURN    *http_return = (RNC_ACK_ADPT_HTTP_RETURN*)userData;
    RNC_HTTPACK_ADPT            *this = (RNC_HTTPACK_ADPT*)http_return->this;
    bool                        is_all_OK;
    DIAG_DECLARE_FUNCTION("MT_CB");

    is_all_OK = ( HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == http_return->event ) &&
                IS_OK(http_return->status) &&
                RNC_UTILS_IsHttpStatusCodeOK( this->http_status_code );
    DIAG_LOG_INFO(g_rnc_diag_handle, ("status:0x%08x , event:0x%08x, http status code:%d, is_all_OK:%s",
                                    http_return->status,
                                    http_return->event,
                                    this->http_status_code,
                                    is_all_OK?"true":"false"));

    RNC_HTTPACK_ADPT_DestroySession( this );

    /*Free the timer*/
    RNC_MT_DelayedCallCancel( &this->timer_handle, false );

    RNC_HTTPACK_ADPT_DestroyPostXML(this);
    if( true == is_all_OK )
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("end of %s", RNC_HTTPACK_ADPT_GetPostTypeStr(this->post_type)));
        RNC_HTTPACK_ADPT_Fsm(this,E_RNC_HTTPACK_ADPT_EVENT_ACK_COMPLETED);

        this->post_type = NO_POST;
        RNC_HTTPACK_ADPT_Dump( this );
        switch( RNC_HTTPACK_ADPT_IsNotPostedItemsExist(this) )
        {
        case F_POST_ERROR:
            DIAG_LOG_INFO(g_rnc_diag_handle, ("post errors!"));
            RNC_HTTPACK_ADPT_Fsm(this,E_RNC_HTTPACK_ADPT_EVENT_NEW_ERROR_ARRIVED);
            break;
        case F_POST_ACK:
            DIAG_LOG_INFO(g_rnc_diag_handle, ("post acks!"));
            RNC_HTTPACK_ADPT_Fsm(this,E_RNC_HTTPACK_ADPT_EVENT_NEW_TOKEN_ARRIVED);
            break;
        default:
            break;
        }
    }
    else
    {
        RNC_HTTPACK_ADPT_Fsm(this,E_RNC_HTTPACK_ADPT_EVENT_ACK_FAILED);
        /*timer start*/
    }

/* E_AB_EXIT_LABEL */
    return;
}

static void TIMER_CB(void* userData, size_t dataLen)
{
    RNC_HTTPACK_ADPT *this = (RNC_HTTPACK_ADPT*)userData;
    DIAG_DECLARE_FUNCTION("TIMER_CB");

    RNC_HTTPACK_ADPT_Fsm(this,E_RNC_HTTPACK_ADPT_EVENT_TIMER_AWAKE);
}

/*lint -save -e818*/
static size_t HEADERS_CB(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    const    char*        RetryAfterStr = "Retry-After:";
    RNC_HTTPACK_ADPT    *this = (RNC_HTTPACK_ADPT*)prv_data;
    size_t                len = size * nmemb;
    char                *header = NULL;
    char                *p;
    uint32_t            alloc_size;
    uint32_t            retry_after;
    DIAG_DECLARE_FUNCTION("HEADERS_CB");
    
    (void)HTTP_API_GetInfo( this->session_handle, HTTP_API_INFO_RESPONSE_CODE, &this->http_status_code );

    if( this->http_status_code == (503) )
    {
        alloc_size = len + 1u;
        header = (char*)RNC_UTILS_Alloc( (uint32_t)alloc_size );
        E_AB_CND(header != NULL);
        memcpy( header, ptr, len );
        header[ len ] = 0;
        p = strstr( header, RetryAfterStr );
        if( NULL != p )
        {
            p += strlen( RetryAfterStr );
            retry_after = atoi( p );
            if( 0 != retry_after )
            {
                this->retry_after = retry_after * 1000;
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Retry after %u mSec",this->retry_after));
            }
        }

        RNC_UTILS_CheckFreeSetNull( (void**)&header );
    }
    else if( this->http_status_code >= (300) )
    {
        this->retry_after = RNC_HTTPACK_ADPT_ILLEGAL_RETRY_DURATION;
    }
    else
    {
        /* MISRA *Note 960: Violates MISRA 2004 Required Rule 14.10, 
        no 'else' at end of 'if ... else if' */
    }
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return (size_t)len;
}
/*lint -save +e818*/

/*lint -save -e818*/
static void HTTP_CB (HTTP_API_Handle_t *session_handle, HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData)
{
    RNC_ACK_ADPT_HTTP_RETURN    http_return;
    RNC_HTTPACK_ADPT            *this = (RNC_HTTPACK_ADPT*)userData;
    DIAG_DECLARE_FUNCTION("HTTP_CB");

    E_AB_CND(session_handle == ((RNC_HTTPACK_ADPT*)userData)->session_handle);

    this->is_need_cancel = false;
    if( HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED != event )
    {
        http_return.event = event;
        http_return.status = status;
        http_return.this = this;
        status = RNC_MT_CallByVal(MT_CB, (void*)&http_return, sizeof(RNC_ACK_ADPT_HTTP_RETURN)); E_AB(status);
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("got HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED"));
        E_AB_CND(RNC_UTILS_IsAllocSem(&(this->sem)));
        (void)RNC_UTILS_UnlockSem( &(this->sem) );
    }

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}
/*lint -save +e818*/

static void RNC_HTTPACK_ADPT_Dump(const RNC_HTTPACK_ADPT *this)
{
#if IS_DIAG_OUTPUT
    RNC_ACK_ADPT_TOKEN_ITEM *item;
    RNC_ACK_ADPT_ERROR_ITEM *err;
    int count = 0;
    int data_size = 0;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_Dump");

    /*looping till the end*/
    item = this->token_root_list;
    DIAG_LOG_INFO(g_rnc_diag_handle, ("===================== Token lists ====================="));
    while( item != NULL )
    {
        count++;
        data_size += item->token->size;
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Token:%s, size:%d%s",
                                        RNC_HTTPACK_ADPT_Token2String( item->token ),
                                        item->token->size,
                                        ( this->last_ack_item == item )?" ,LAST POSTED!":""));
        item = item->next_item;
    }
    
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Number of tokens:%d, size:%d",count,data_size));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("===================== Error lists ====================="));
    count = 0;
    err = this->error_root_list;
    while( err != NULL )
    {
        count++;
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Err:%d %s[%s]%s",
                          err->error,
                          RNC_HTTPACK_ADPT_Error2String( err->error ),
                          err->description,
                          ( this->last_err_item == err )?" ,LAST POSTED!":""));
        err = err->next_item;
    }
    
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Number of errors:%d",count));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("======================================================="));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("Adapter state %s", RNC_HTTPACK_ADPT_GetStateStr(this->state)));
    DIAG_LOG_INFO(g_rnc_diag_handle, ("======================================================="));
#endif
}

#if ( ( IS_DIAG_OUTPUT ) && ( !defined(DIAG_RELEASE_DBG)  || defined(_CDBG_SUPPORT_)) )
static char* RNC_HTTPACK_ADPT_GetStateStr(RNC_HTTPACK_ADPT_STATE state)
{
    switch(state)
    {
    case E_RNC_HTTPACK_ADPT_STATE_IDLE:
        return "E_RNC_HTTPACK_ADPT_STATE_IDLE";
    case E_RNC_HTTPACK_ADPT_STATE_PENDING_REQUEST:
        return "E_RNC_HTTPACK_ADPT_STATE_PENDING_REQUEST";
    case E_RNC_HTTPACK_ADPT_STATE_COOLING_TIME:
        return "E_RNC_HTTPACK_ADPT_STATE_COOLING_TIME";
    case E_RNC_HTTPACK_ADPT_STATE_NETWORK_DOWN:
        return "E_RNC_HTTPACK_ADPT_STATE_NETWORK_DOWN";
    default:
        break;
    }
    return "UNSUPPORTED STATE!!!";
}
#endif

#if ( ( IS_DIAG_OUTPUT ) && ( !defined(DIAG_RELEASE_DBG)  || defined(_CDBG_SUPPORT_)) )
static char* RNC_HTTPACK_ADPT_GetEventStr(RNC_HTTPACK_ADPT_EVENT event)
{
    switch(event)
    {
    case E_RNC_HTTPACK_ADPT_EVENT_ADDRESS_UPDATE:
        return "E_RNC_HTTPACK_ADPT_EVENT_ADDRESS_UPDATE";
    case E_RNC_HTTPACK_ADPT_EVENT_NEW_TOKEN_ARRIVED:
        return "E_RNC_HTTPACK_ADPT_EVENT_NEW_TOKEN_ARRIVED";
    case E_RNC_HTTPACK_ADPT_EVENT_NETWORK_ON:
        return "E_RNC_HTTPACK_ADPT_EVENT_NETWORK_ON";
    case E_RNC_HTTPACK_ADPT_EVENT_NETWORK_OFF:
        return "E_RNC_HTTPACK_ADPT_EVENT_NETWORK_OFF";
    case E_RNC_HTTPACK_ADPT_EVENT_ACK_COMPLETED:
        return "E_RNC_HTTPACK_ADPT_EVENT_ACK_COMPLETED";
    case E_RNC_HTTPACK_ADPT_EVENT_ACK_FAILED:
        return "E_RNC_HTTPACK_ADPT_EVENT_ACK_FAILED";
    case E_RNC_HTTPACK_ADPT_EVENT_TIMER_AWAKE:
        return "E_RNC_HTTPACK_ADPT_EVENT_TIMER_AWAKE";
    case E_RNC_HTTPACK_ADPT_EVENT_NEW_ERROR_ARRIVED:
        return "E_RNC_HTTPACK_ADPT_EVENT_NEW_ERROR_ARRIVED";
    default:
        ;
    }
    return "UNSUPPORTED EVENT!!!";
}
#endif

#if ( ( IS_DIAG_OUTPUT ) && ( !defined(DIAG_RELEASE_DBG)  || defined(_CDBG_SUPPORT_)) )
static char* RNC_HTTPACK_ADPT_GetQualificationWarnStr(FSM_QUALIFICATION q)
{
    switch( q )
    {
    case FSM_Q_UNEXPECTED:
        return "UNEXPECTED!";
    case FSM_Q_NOTHING:
        return "Nothing to do here...";
    case FSM_Q_UNDEFINED:
        return "UNDEFINED!!!";
    default:
        /*    FSM_Q_F0 FSM_Q_F1 FSM_Q_F2
            FSM_Q_F3 FSM_Q_F4 FSM_Q_F5
            FSM_Q_F6 FSM_Q_F7
            FSM_Q_F8 FSM_Q_F9 */
        ;
    }
    return "";
}
#endif

#if ( ( IS_DIAG_OUTPUT ) && ( !defined(DIAG_RELEASE_DBG)  || defined(_CDBG_SUPPORT_)) )
static char* RNC_HTTPACK_ADPT_GetPostTypeStr(uint32_t pt)
{
    switch( pt )
    {
    case F_POST_ACK:
        return "POST_ACK";
    case F_POST_ERROR:
        return "POST_ERROR";
    case NO_POST:
        return "NO_POST";
    default:
        ;
    }
    return "ILLEGAL_VALUE";
}
#endif

static RNC_MSG_STAT RNC_HTTPACK_ADPT_CreateSession(RNC_HTTPACK_ADPT *this)
{
    SYSTEM_STATUS status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_CreateSession");

    E_SET((NULL==this->session_handle)||(NULL==this->queue_handle), status, RNC_MSG_STATUS_FAILURE);

    this->queue_handle = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT, NULL);
    E_SET(NULL!=this->queue_handle, status, RNC_MSG_STATUS_FAILURE);

    this->session_handle = HTTP_API_SessionCreate();
    E_SET(NULL!=this->session_handle, status, RNC_MSG_STATUS_FAILURE);

E_EXIT:
    return status;
}

static void RNC_HTTPACK_ADPT_DestroySession(RNC_HTTPACK_ADPT *this)
{
    SYSTEM_STATUS    stat = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_DestroySession");

    if( NULL != this->session_handle )
    {
        if( true == this->is_need_cancel )
        {
            E_AB_CND(!RNC_UTILS_IsAllocSem(&(this->sem)));
            stat = RNC_UTILS_CreateSem( &this->sem ); E(stat);

            CALL_EXT_API("HTTP_API_ASYNC","HTTP_API_ASYNC_CancelDownload");
            stat = HTTP_API_ASYNC_CancelDownload( this->queue_handle, this->session_handle );
            EXT_API_RET("HTTP_API_ASYNC","HTTP_API_ASYNC_CancelDownload",stat);
            if( IS_OK(stat) )
            {
                (void)RNC_UTILS_LockSem( & (this->sem) );
            }
            RNC_HTTPACK_ADPT_DestroySessionAndQueue( this );
            this->is_need_cancel = false;
            (void)RNC_UTILS_DestroySem( &this->sem );
        }
        else
        {
            RNC_HTTPACK_ADPT_DestroySessionAndQueue( this );
        }
    }
E_EXIT:
    return;
}

static void RNC_HTTPACK_ADPT_DestroySessionAndQueue(RNC_HTTPACK_ADPT *this)
{
       DIAG_DECLARE_FUNCTION("RNC_HTTPACK_ADPT_DestroySessionAndQueue");

    E_AB_CND( NULL != this->session_handle );
    HTTP_API_SessionDestroy( this->session_handle );
    this->session_handle = NULL;

    E_AB_CND( NULL != this->queue_handle );
    (void)HTTP_API_ASYNC_DestroyQueue( this->queue_handle );
    this->queue_handle = NULL;

E_AB_EXIT_LABEL
    return;
}

static bool RNC_HTTPACK_ADPT_Is_Allow_Send(RNC_HTTPACK_ADPT *this)
{
    return ( ( ( true == this->network_status ) || ( false == this->check_network_status ) ) &&
             ( NULL != this->stb_id_str ) &&
             ( NULL != this->urnPath ) &&
             ( NULL != this->url ) &&
             ( NULL != this->params ) &&
             ( 0u != this->communication_timeout ) );
}
