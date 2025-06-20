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

#include "ip_http_get_adpt.h"
#include <stddef.h>
#include <string.h>
#include <unistd.h>
#include "systemstring.h"
#include "systemlang.h"
#include "rnc_mt.h"
#include "msg_src.h"
#include "rnc_err.h"
#include "rnc_cfg_common.h"
#include "rnc_utils.h"
/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"

#ifdef FEATURE_REF_API_SUPPORT
#include "locator.h"
#include "vwss_api_types.h"
#include "vwss_util.h"
#endif
#include "ip_xmpp_adpt.h"

#define RNC_HTTPGET_ADPT_ILLEGAL_RETRY_DURATION (0xffffffff)
#define RNC_HTTPGET_ADPT_RANDOM_RANGE_FOR_FIRST_CALL_SEC (30u)
#define RNC_HTTPGET_ADPT_MAX_XML_SIZE (90u*1024u)
#define DEVICE_ID_MAX_DATA_LENGTH (128)
#define RNC_HTTPGET_ADPT_FIXED_RETRY_DURATION (180u)

typedef struct RNC_HTTPGET_ADPT_HTTP_RETURN_TAG
{
    HTTP_API_ASYNC_Event_t event;
    SYSTEM_STATUS status;
    RNC_HTTPGET_ADPT *this;
}RNC_HTTPGET_ADPT_HTTP_RETURN;

/* The last unique token recieved from the ondemand server */
static char* getUniqueToken(const RNC_HTTPGET_ADPT * this);
static bool isUniqueToken(const RNC_HTTPGET_ADPT * this);
static void setUniqueToken(RNC_HTTPGET_ADPT * this, const char* uniqueToken);

static char* myStrDup(const char* str);
/* Send a new HTTP request */
static RNC_MSG_STAT RNC_HTTPGET_ADPT_SendHTTPRequest(RNC_HTTPGET_ADPT *this);
static void RNC_HTTPGET_ADPT_Call4Messages(RNC_HTTPGET_ADPT *this);
/* parse the xml stored in the buffer */
static void parseXML(RNC_HTTPGET_ADPT * this);
/* decode base64 ascii message recieved */

/* callbacks */
/* Callback function where HTTP components reports new data that arrived over HTTP */
static size_t bodyCB(char *buffer, size_t size, size_t nitems, void *outstream);
static size_t HEADERS_CB(void *ptr, size_t size, size_t nmemb, void *prv_data);
static void TIMER_CB(void* userData, size_t dataLen);
static void TIMER_RandomStartCB(void* userData, size_t dataLen);
/* Callback function for status updates on HTTP request */
static void HTTP_CB (HTTP_API_Handle_t *session_handle, HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData);
/* Callback for main thread to switch back to the main TMC thread */
static void MT_CB(void* userData, size_t dataLen);
/* set unique or global url */
static void RNC_HTTPGET_ADPT_CreateURI(RNC_HTTPGET_ADPT *this);
/* Expat callback functions for new XML tokens */
static void xml_start(void *userData, const char *name, const char **atts);
static void xml_end(void *userData, const char *name);
static void xml_dataHandler(void *userData, const XML_Char *s, int len);

static RNC_MSG_STAT RNC_HTTPGET_ADPT_CreateSession(RNC_HTTPGET_ADPT *this);
static void RNC_HTTPGET_ADPT_DestroySession(RNC_HTTPGET_ADPT *this);
/* For fixing Warning Type  */
#ifdef  ENABLE_LP64_SUPPORT
static void RNC_HTTPGET_ADPT_StbIdUpdate(RNC_HTTPGET_ADPT *this,uintptr_t stb_id);
#else
static void RNC_HTTPGET_ADPT_StbIdUpdate(RNC_HTTPGET_ADPT *this,uint32_t stb_id);
#endif /* ENABLE_LP64_SUPPORT */

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
static void RNC_HTTPGET_ADPT_GetDevNo(RNC_HTTPGET_ADPT *this);
#endif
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
RNC_MSG_STAT RNC_HTTPGET_ADPT_Init(RNC_HTTPGET_ADPT *this, RNC_MSG_SRC_RECIEVER_CB cb, uint32_t prv_data)
{
    RNC_MSG_STAT stat = RNC_MSG_STATUS_OK;
	DIAG_DECLARE_FUNCTION("RNC_HTTPGET_ADPT_Init");

	this->cb = cb;
	this->user_data = prv_data;
	this->msgsWaiting = false;
	this->stb_id_str = NULL;
	this->network_status = false;
    this->check_network_status = RNC_UTILS_GetCheckNetworkStatus();
    this->timer_handle = RNC_MT_DELAYED_CALL_NULL;
    this->retry_after = RNC_HTTPGET_ADPT_ILLEGAL_RETRY_DURATION;
	this->http_status_code = 200u;
    this->is_first_starting = true;
    this->is_bootstrap = true;

	this->session_handle = NULL;

	this->sem.pSem = NULL;
	this->is_need_cancel = false;

	this->is_use_global_messages = (bool)RNC_UTILS_GetUseGlobalMessages();
	this->globalToken = NULL;
    this->uniqueToken = NULL;
    this->is_registration = false;

    this->communication_timeout = 0u;

    /* true if old protocol ... */
    this->time_available = ( RNC_TMS_IP_PROTOCOL_VERSION_1_0 == RNC_UTILS_GetIpProtocolVersion( RNC_TMS_IP_PROTOCOL_VERSION_1_0 ) ) ||
                            RNC_MSGSRC_IsTimeAvaileble();

	this->URI[0] = '\0';
    this->urnPath = RNC_UTILS_GetOnDemandServerPath();
	this->url = NULL;
	this->params = RNC_UTILS_Alloc( 2 );
	this->params[ 0 ] = '\0';

	stat = SYSTEMSTRING_Init(); E_AB(stat);
	stat = HTTP_API_Init(); E_AB(stat);
	stat = HTTP_API_ASYNC_Init(); E_AB(stat);
	this->queue_handle = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT, NULL);

    this->is_module_up = true;
    this->http_security_mode = (HTTP_API_SECURITY_MODE_t)RNC_UTILS_GetHttpSecurityMode();
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    this->gw_device_number = NULL;
#endif

E_AB_EXIT_LABEL /* special macro for "no warn" */
    LOG_F_ENDED(stat);
	stat = RNC_UTILS_SetExtRncStat( stat );
	return stat;
}

static void RNC_HTTPGET_ADPT_SetTimer(RNC_HTTPGET_ADPT *this,uint32_t time_milli)
{
    SYSTEM_STATUS status = RNC_MSG_STATUS_OK;
    DIAG_DECLARE_FUNCTION("RNC_HTTPGET_ADPT_SetTimer");

    /*First cancel the previous timer if exist*/
    RNC_MT_DelayedCallCancel( &this->timer_handle, false );

    status = RNC_MT_DelayedCallByRef(TIMER_CB, (void*)this, time_milli, &this->timer_handle);
    RNC_DIAG_ASSERT_STAT_IS_OK(status);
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
RNC_MSG_STAT RNC_HTTPGET_ADPT_Term(RNC_HTTPGET_ADPT *this)
{
	DIAG_DECLARE_FUNCTION("RNC_HTTPGET_ADPT_Term");

    this->is_module_up = false;

    /*Free the timer if exist*/
	RNC_MT_DelayedCallCancel( &this->timer_handle, true );

	RNC_HTTPGET_ADPT_DestroySession( this );
	(void)HTTP_API_ASYNC_DestroyQueue( this->queue_handle );
	this->queue_handle = NULL;

	RNC_UTILS_CheckFreeSetNull( (void**)&this->globalToken );
	RNC_UTILS_CheckFreeSetNull( (void**)&this->uniqueToken );
	RNC_UTILS_CheckFreeSetNull( (void**)&this->url );
	RNC_UTILS_CheckFreeSetNull( (void**)&this->params );
	RNC_UTILS_CheckFreeSetNull( (void**)&this->stb_id_str );
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    RNC_UTILS_CheckFreeSetNull( (void**)&this->gw_device_number );
#endif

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
void RNC_HTTPGET_ADPT_StatusUpdate(RNC_HTTPGET_ADPT *this, RNC_ADPTR_NFY_TYPE type, RNC_ADPTR_NFY_VAL val)
{
    SYSTEM_STATUS			status = RNC_MSG_STATUS_OK;
    uint32_t				random_time = 1u;
    bool					network_status_old;
	bool					is_stat_update = false;
    uint32_t                byteLength = 0;
    char                    *str = NULL;
	uint32_t				randomRange4FirstCall;
	DIAG_DECLARE_FUNCTION("RNC_HTTPGET_ADPT_StatusUpdate");

	E_AB_CND(NULL!=this);
    DIAG_LOG_INFO(g_rnc_diag_handle,("Update! type:%d, val:0x%08X",type,val));
    switch( type )
    {
	case E_RNC_ADPTR_NFY_TYPE_NETWORK:
	    if( this->check_network_status )
	    {
            network_status_old = this->network_status;
            this->network_status = (val) ? true : false;
            is_stat_update = (network_status_old == false) && (this->network_status == true);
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
        is_stat_update = true;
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
        is_stat_update = true;
        break;
    case E_RNC_ADPTR_NFY_TYPE_STBID:
        if( 0 == RNC_UTILS_GetUniqueAddressingType() )
        {
            is_stat_update = true;
        /* For fixing Warning Type - [-Wpointer-to-int-cast] */
         #ifdef  ENABLE_LP64_SUPPORT
          RNC_HTTPGET_ADPT_StbIdUpdate( this, (uintptr_t)val );
        #else
            RNC_HTTPGET_ADPT_StbIdUpdate( this, (uint32_t)val );
         #endif /* ENABLE_LP64_SUPPORT */
            DIAG_LOG_INFO(g_rnc_diag_handle,("stb_id %s", this->stb_id_str));
        }
        break;
    case E_RNC_ADPTR_NFY_TYPE_CARD_ID_CLOSE_FILTERING:
    case E_RNC_ADPTR_NFY_TYPE_CARD_ID_OPEN_FILTERING:
        if( 1 == RNC_UTILS_GetUniqueAddressingType() )
        {
            is_stat_update = true;
          /* For fixing Warning Type - [-Wpointer-to-int-cast] */
         #ifdef  ENABLE_LP64_SUPPORT
           RNC_HTTPGET_ADPT_StbIdUpdate( this, (uintptr_t)val );
         #else
           RNC_HTTPGET_ADPT_StbIdUpdate( this, (uint32_t)val );
         #endif /* ENABLE_LP64_SUPPORT */
            DIAG_LOG_INFO(g_rnc_diag_handle,("caed_id %s", this->stb_id_str));
        }
        break;
    case E_RNC_ADPTR_NFY_TYPE_SCMS_ID_CLOSE_FILTERING:
    case E_RNC_ADPTR_NFY_TYPE_SCMS_ID_OPEN_FILTERING:
        if( 2 == RNC_UTILS_GetUniqueAddressingType() )
        {
            is_stat_update = true;
            #ifdef  ENABLE_LP64_SUPPORT
           RNC_HTTPGET_ADPT_StbIdUpdate( this, (uintptr_t)val );
         #else
           RNC_HTTPGET_ADPT_StbIdUpdate( this, (uint32_t)val );
         #endif /* ENABLE_LP64_SUPPORT */
            DIAG_LOG_INFO(g_rnc_diag_handle,("scms_id %s", this->stb_id_str));
        }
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
        is_stat_update = ( strlen( this->url ) > 0 );
        RNC_UTILS_ParseParams( &(this->url), byteLength + 1, &(this->params) );
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        if(NULL == this->gw_device_number)
        {
            DIAG_LOG_INFO(g_rnc_diag_handle,("GW device Number is not present, Call the API to get it!"));
            RNC_HTTPGET_ADPT_GetDevNo(this);
        }
#endif
        break;
    case E_RNC_ADPTR_NFY_TYPE_RE_REGISTRATION:
        this->is_registration = true;
        is_stat_update = true;
        break;
    case E_RNC_ADPTR_NFY_TYPE_PLS_GET_MSGS:
        is_stat_update = true;
        break;
    case E_RNC_ADPTR_NFY_TYPE_TIME_AVAILABLE:
        if( false == this->time_available )
        {
            this->time_available = true;
            is_stat_update = true;
        }
        break;
    default:
        break;
    }

    if( ( NULL != this->session_handle ) &&
        ( ( false == this->network_status ) && ( true == this->check_network_status ) ) )
    {
        RNC_HTTPGET_ADPT_DestroySession( this );
    }

    if( ( NULL == this->session_handle ) &&
        ( true == is_stat_update ) &&
        ( ( true == this->network_status ) || ( false == this->check_network_status ) )&&
        ( NULL != this->stb_id_str ) &&
        ( NULL != this->url )
        && ( 0u != this->communication_timeout )
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        && ( NULL != this->gw_device_number )
#endif
#ifndef ENABLE_RNC_CLIENT_LOGIN_WITHOUT_TIME
        && ( true == this->time_available )
#endif
        )
    {
        if( this->is_first_starting == true )
        {
            this->is_first_starting = false;
            /*The random range will be between 1 to RNC_HTTPGET_ADPT_RANDOM_RANGE_FOR_FIRST_CALL_SEC*/
            randomRange4FirstCall = RNC_UTILS_GetRandomRange4FirstCall( RNC_HTTPGET_ADPT_RANDOM_RANGE_FOR_FIRST_CALL_SEC ) * MSEC;
            random_time = RNC_UTILS_GetRandom( 1u, randomRange4FirstCall );
            DIAG_LOG_INFO(g_rnc_diag_handle,("First start! Random time:%d mSec, range:%d mSec", random_time, randomRange4FirstCall));
            status = RNC_MT_DelayedCallByRef(TIMER_RandomStartCB, (void*)this, random_time, &this->timer_handle);
            RNC_DIAG_ASSERT_STAT_IS_OK(status);
        }
        else
        {
            /* Don't call the retry in case of XMPP is already in connected state */
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
            if(RNC_XMPP_ADPT_GetState() != RNC_XMPP_STATE_Connected)
#endif
            {
                RNC_HTTPGET_ADPT_SetTimer(this, RNC_UTILS_GetXmppRetryTimeVal(RNC_HTTPGET_ADPT_FIXED_RETRY_DURATION) * MSEC );
            }
        }
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle,("Not perform call to TMS!"));
        DIAG_LOG_INFO(g_rnc_diag_handle,("session_handle:0x%08X is_stat_update:%s", this->session_handle, is_stat_update?"true":"false"));
        DIAG_LOG_INFO(g_rnc_diag_handle,("integral network status:%s", (( true == this->network_status ) || ( false == this->check_network_status ))?"true":"false"));
        DIAG_LOG_INFO(g_rnc_diag_handle,("stb_id_str:%s url:%s", this->stb_id_str, this->url));
        DIAG_LOG_INFO(g_rnc_diag_handle,("communication_timeout:%u time_available:%s", this->communication_timeout, this->time_available?"true":"false"));
    }

E_EXIT:

    return;
}

static void RNC_HTTPGET_ADPT_Call4Messages(RNC_HTTPGET_ADPT *this)
{
    DIAG_DECLARE_FUNCTION("RNC_HTTPGET_ADPT_Call4Messages");

    DIAG_LOG_INFO(g_rnc_diag_handle,("RNC_HTTPGET_ADPT_SendHTTPRequest..."));
    RNC_HTTPGET_ADPT_CreateURI(this);
    (void)RNC_HTTPGET_ADPT_SendHTTPRequest(this);
}

static RNC_MSG_STAT RNC_HTTPGET_ADPT_SendHTTPRequest(RNC_HTTPGET_ADPT *this)
{
	SYSTEM_STATUS status = HTTP_API_E_OK;
	DIAG_DECLARE_FUNCTION("RNC_HTTPGET_ADPT_SendHTTPRequest");

	this->buffer = NULL;
	this->buffer_len = 0;

	status |= RNC_HTTPGET_ADPT_CreateSession( this );E(status);
	DIAG_LOG_INFO(g_rnc_diag_handle, ("URI %s", this->URI));

	status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_URL, this->URI);
	status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_WRITEDATA, this);
	status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_WRITEFUNCTION, bodyCB);
	status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_TIMEOUT, this->communication_timeout ); /* 60 */
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_CONNECTTIMEOUT, RNC_UTILS_GetConnectionTimeOut( 20 ) );
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_WRITEHEADER, this);
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_HEADERFUNCTION,HEADERS_CB);
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_USERAGENT,RNC_HTTP_USER_AGENT_NAME);
    status |= HTTP_API_Setopt(this->session_handle, HTTP_API_OPT_SECURITY_MODE,this->http_security_mode);
	status |= HTTP_API_ASYNC_Perform(this->queue_handle, this->session_handle, HTTP_CB, this);
	if( IS_OK(status) )
	{
		this->is_need_cancel = true;
	}
	else
	{
		DIAG_LOG_ERROR(g_rnc_diag_handle,("HTTP_API_... failed with status=0x%08X", status));
        RNC_HTTPGET_ADPT_DestroySession( this );
	}
E_EXIT:
	LOG_F_ENDED(status);
    return status;
}

/*lint -save -e818*/
static size_t bodyCB(char *buffer, size_t size, size_t nmemb, void *userdata)
{
	RNC_HTTPGET_ADPT	*this = (RNC_HTTPGET_ADPT*)userdata;
	uint32_t			len = size * nmemb;
	uint32_t			realloc_size;
	DIAG_DECLARE_FUNCTION("bodyCB");

	realloc_size = len + ((uint32_t)this->buffer_len) + 1u;
	if( realloc_size <= RNC_HTTPGET_ADPT_MAX_XML_SIZE )
	{
		this->buffer = (char*)RNC_UTILS_ReAlloc( (void*)this->buffer, (uint32_t)realloc_size );
		if( this->buffer )
		{
			memcpy( &(this->buffer[this->buffer_len]), buffer, len );
			this->buffer_len += ((int)len);
			this->buffer[ this->buffer_len ] = 0;
			DIAG_LOG_INFO(g_rnc_diag_handle,("Recieved http chunk, size:%d, total size:%d", len, this->buffer_len));
		}
		else
		{
			DIAG_LOG_ERROR(g_rnc_diag_handle,("RNC_UTILS_ReAlloc return NULL !!!"));
			this->buffer_len = 0;
			len = 0u;
		}
	}
	else
	{
		DIAG_LOG_ERROR(g_rnc_diag_handle,("XML_size:%u > max_XML_size:%u", realloc_size, RNC_HTTPGET_ADPT_MAX_XML_SIZE));
		this->buffer_len = 0;
		len = 0u;
	}
	return (size_t)len;
}
/*lint -save +e818*/

/*lint -save -e818*/
static size_t HEADERS_CB(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
	const	char*		RetryAfterStr = "Retry-After:";
	RNC_HTTPGET_ADPT	*this = (RNC_HTTPGET_ADPT*)prv_data;
	uint32_t			len = size * nmemb;
    char				*header = NULL;
	char				*p;
	uint32_t			alloc_len = len + 1u; /*=NULL terminated*/
	uint32_t			retry_after;
	DIAG_DECLARE_FUNCTION("HEADERS_CB");

    (void)HTTP_API_GetInfo( this->session_handle, HTTP_API_INFO_RESPONSE_CODE, &this->http_status_code );

	if( this->http_status_code == (503) )
    {
        header = (char*)RNC_UTILS_Alloc( (uint32_t)alloc_len );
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
				this->retry_after = retry_after * MSEC;
				DIAG_LOG_INFO(g_rnc_diag_handle, ("Retry after %u mSec",this->retry_after));
			}
		}
        RNC_UTILS_CheckFreeSetNull( (void**)&header );
    }
    else if( this->http_status_code >= (300) )
    {
        this->retry_after = RNC_HTTPGET_ADPT_ILLEGAL_RETRY_DURATION;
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

static void TIMER_CB(void* userData, size_t dataLen)
{
    RNC_HTTPGET_ADPT	*this = (RNC_HTTPGET_ADPT*)userData;
	DIAG_DECLARE_FUNCTION("TIMER_CB");

	DIAG_LOG_INFO(g_rnc_diag_handle, ("after timeout..."));
	RNC_HTTPGET_ADPT_CreateURI(this);
    (void)RNC_HTTPGET_ADPT_SendHTTPRequest(this);
}

static void TIMER_RandomStartCB(void* userData, size_t dataLen)
{
    RNC_HTTPGET_ADPT * this = (RNC_HTTPGET_ADPT*)userData;
    DIAG_DECLARE_FUNCTION("TIMER_RandomStartCB");

    E_CND(NULL!=this);
    /*Cancel the previous timer if exist*/
    /* RNC_DIAG_ASSERT(this->timer_handle != RNC_MT_DELAYED_CALL_NULL); */
	DIAG_LOG_MIL(g_rnc_diag_handle, ("First http request. STB ID %s", this->stb_id_str));
    RNC_MT_DelayedCallCancel( &this->timer_handle, false );
    this->timer_handle = RNC_MT_DELAYED_CALL_NULL;
    RNC_HTTPGET_ADPT_Call4Messages(this);
 E_EXIT:
 	 return;
}


#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
static void RNC_HTTPGET_ADPT_GetDevNo(RNC_HTTPGET_ADPT *this)
{
    DIAG_DECLARE_FUNCTION("RNC_HTTPGET_ADPT_GetDevNo");

    snprintf( this->URI, URI_MAX_LEN, "%s/%s/", this->url, "devices" );
    DIAG_LOG_INFO(g_rnc_diag_handle,("RNC_HTTPGET_ADPT_GetDevNo [%s]",this->URI));
    (void)RNC_HTTPGET_ADPT_SendHTTPRequest(this);
}
#endif

#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
static int RNC_extract_json_string(const char *buffer, const char *token, int token_len, int *start_point)
{

    int  str_length = 0;
    char *str_parse = NULL, *str_token_parse = NULL;

    DIAG_DECLARE_FUNCTION("RNC_extract_json_string");

    str_parse = strstr(buffer, token);

    if(str_parse != NULL)
    {
        str_token_parse = strstr((str_parse + token_len), RNC_STR_DELIM);
        if(str_token_parse != NULL)
        {
            str_length = strlen(str_parse) - token_len - strlen(str_token_parse);
            *start_point = strlen(buffer) - strlen(str_parse) + token_len;
        }
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("parseJSON str_parse NULL"));
    }
    return str_length;
}

static void parseJSON(RNC_HTTPGET_ADPT * this)
{
    int            str_len = 0, str_start_point = 0;
    RNC_ADPTR_NFY  nfy = { E_RNC_ADPTR_NFY_TYPE_UNDEF, 0 };
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    errno_t        err_status = EINVAL;
    int            safec_ret_status = EOK;
    char           gw_str[RNC_STR_GW_LEN + 1] = {0};
#endif

    DIAG_DECLARE_FUNCTION("parseJSON");

    if( ( 0 >= this->buffer_len ) && ( NULL == this->buffer ) )
    {
       DIAG_LOG_ERROR(g_rnc_diag_handle, ("Invalid Argunment in parseJSON"));
       return;
    }
    str_len = RNC_extract_json_string(this->buffer, RNC_STR_JID, strlen(RNC_STR_JID), &str_start_point);
    if(str_len)
    {
        this->injid = true;
        nfy.type = E_RNC_ADPTR_NFY_TYPE_XMPP_JID;
        nfy.val = RNC_UTILS_Alloc( str_len + 1 );
        E_AB_CND( NULL != nfy.val );
        strncpy(nfy.val, (char *)(this->buffer + str_start_point), str_len);
        ((char*)nfy.val)[ (size_t)str_len ] = '\0';
        DIAG_LOG_INFO(g_rnc_diag_handle, ("parseJSON JID - [%s]",(char*)nfy.val));
        (void)RNC_MSGSRC_NotifyAll( nfy );
    }
    else
    {
       DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_extract_json_string No JID len %d Start Point %d",str_len, str_start_point));
    }
    str_len = RNC_extract_json_string(this->buffer, RNC_STR_PASSWORD, strlen(RNC_STR_PASSWORD), &str_start_point);
    if(str_len)
    {
        this->injid = true;
        nfy.type = E_RNC_ADPTR_NFY_TYPE_XMPP_PASSWORD;
        nfy.val = RNC_UTILS_Alloc( str_len + 1 );
        E_AB_CND( NULL != nfy.val );
        strncpy(nfy.val, (char *)(this->buffer + str_start_point), str_len);
        ((char*)nfy.val)[ (size_t)str_len ] = '\0';
        DIAG_LOG_INFO(g_rnc_diag_handle, ("parseJSON Password - [%s]",(char*)nfy.val));
        (void)RNC_MSGSRC_NotifyAll( nfy );
        this->is_registration = false;
        this->is_bootstrap = false; /* Abhay - Check Me */
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_extract_json_string No Password len %d Start Point %d",str_len, str_start_point));
    }

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
    str_len = RNC_extract_json_string(this->buffer, RNC_STR_TYPE, RNC_STR_TYPE_LEN, &str_start_point);
    if(str_len)
    {
        err_status = strncpy_s(gw_str, RNC_STR_GW_LEN + 1, (char *)(this->buffer + str_start_point), str_len);
        E_AB_CND( EOK == err_status );
        gw_str[RNC_STR_GW_LEN] = '\0';
        if(ERR_IS_OK(strncmp_s((char *)gw_str, RNC_STR_GW_LEN, RNC_STR_GW, RNC_STR_GW_LEN, &safec_ret_status)) && !(safec_ret_status))
        {
            str_len = RNC_extract_json_string(this->buffer, RNC_STR_DEVICE_ID, RNC_STR_DEVICE_ID_LEN, &str_start_point);
            if(str_len)
            {
                this->gw_device_number = RNC_UTILS_Alloc( str_len + 1 );
                E_CND(NULL!=this->gw_device_number);
                err_status = strncpy_s(this->gw_device_number, str_len+1, (char *)(this->buffer + str_start_point), str_len);
                E_AB_CND( EOK == err_status );
                ((char*)this->gw_device_number)[ (size_t)str_len ] = '\0';
                this->is_registration = true; /* Call create URI, as sometimes the Device number is coming with delay */
                DIAG_LOG_INFO(g_rnc_diag_handle, ("parseJSON gw_device_number - [%s]",this->gw_device_number));
            }
            else
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_extract_json_string No GW Device ID len %d Start Point %d",str_len, str_start_point));
            }
        }
    }
    else
    {
        DIAG_LOG_INFO(g_rnc_diag_handle, ("RNC_extract_json_string It's Not GW Type len %d Start Point %d",str_len, str_start_point));
    }
#endif

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;

}
#endif
static void parseXML(RNC_HTTPGET_ADPT * this)
{
	enum XML_Error				err;
	XML_Memory_Handling_Suite	mhs;
	XML_Parser					parser;
	DIAG_DECLARE_FUNCTION("parseXML");

    mhs.malloc_fcn = __CtxAlloc;
	mhs.realloc_fcn = __CtxReAlloc;
	mhs.free_fcn = __voidCtxFree;
	parser = XML_ParserCreate_MM( NULL, &mhs, NULL );
	E_AB_CND( NULL != parser );
	XML_SetUserData( parser, this );
	XML_SetElementHandler( parser, xml_start, xml_end );
	XML_SetCharacterDataHandler( parser, xml_dataHandler );
	(void)XML_Parse( parser, this->buffer, this->buffer_len, 1 );
	err = (enum XML_Error)XML_GetErrorCode( parser );
	XML_ParserFree( parser );
	if( XML_ERROR_NONE != err )
	{
		DIAG_LOG_ERROR(g_rnc_diag_handle, ("Error parsing xml [%d] \"%s\"", err, XML_ErrorString(err)));
	}
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}
#define MAX_PRINT_MESSAGE_LEN	(128u)
static void MT_CB(void* userData, size_t dataLen)
{
    RNC_HTTPGET_ADPT_HTTP_RETURN	*http_return = (RNC_HTTPGET_ADPT_HTTP_RETURN*)userData;
	RNC_HTTPGET_ADPT				*this = (RNC_HTTPGET_ADPT*)http_return->this;
	uint32_t						retry_after =0;
	bool							is_all_OK , reset_retry_interval = TRUE;
	RNC_ADPTR_NFY                   nfy;
	DIAG_DECLARE_FUNCTION("MT_CB");

	is_all_OK = ( HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == http_return->event ) &&
				IS_OK(http_return->status) &&
				RNC_UTILS_IsHttpStatusCodeOK( this->http_status_code );
	DIAG_LOG_INFO(g_rnc_diag_handle, ("status:0x%08x , event:0x%08x, http status code:%d, is_all_OK:%s",
									http_return->status,
									http_return->event,
									this->http_status_code,
									is_all_OK?"true":"false"));

	RNC_HTTPGET_ADPT_DestroySession( this );

    /*Free the timer*/
	RNC_MT_DelayedCallCancel( &this->timer_handle, false );

	if( true == is_all_OK )
	{
		if( ( 0 < this->buffer_len ) && ( NULL != this->buffer ) )
		{
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
            parseJSON(this);
#else
            parseXML(this);
#endif

            RNC_UTILS_CheckFreeSetNull( (void**)&this->buffer );
            this->buffer_len = 0;
            if( this->msgsWaiting )
            {
                DIAG_LOG_INFO(g_rnc_diag_handle, ("Requesting messages"));
                RNC_HTTPGET_ADPT_CreateURI(this);
                (void)RNC_HTTPGET_ADPT_SendHTTPRequest(this);
            }
        }
        else
        {
            DIAG_LOG_WARN(g_rnc_diag_handle, ("Out of memory?"));
        }
        if( ( NULL == this->session_handle ) &&
                ( ( true == this->is_registration ) || ( true == this->is_bootstrap ) )
           )
        {
            retry_after = RNC_UTILS_GetRegistrationRetryInterval() * MSEC;
            /* don't call the timer if we are in connected state */
#if defined(ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY_CLIENT)
            if(RNC_XMPP_ADPT_GetState() != RNC_XMPP_STATE_Connected)
#endif
            {
                RNC_HTTPGET_ADPT_SetTimer( this, retry_after );
                RNC_UTILS_StepRegistrationRetryInterval();
                reset_retry_interval = FALSE;
            }
        }
        if ( reset_retry_interval == TRUE )
        {
            RNC_UTILS_ResetRegistrationRetryInterval();
        }
    }
    else
    {
        nfy.type = E_RNC_ADPTR_NFY_TYPE_ON_DEMAND_SRV_CONNECTION_FAILED;
        nfy.val = (RNC_ADPTR_NFY_VAL)this->http_status_code;
        RNC_CFG_Notify( nfy );

        if (this->retry_after != RNC_HTTPGET_ADPT_ILLEGAL_RETRY_DURATION)
        {
            retry_after = this->retry_after * MSEC;
            RNC_HTTPGET_ADPT_SetTimer( this, retry_after );
        }
        else
        {
            /* Get the current re-registration interval , Configure the timer and step the interval */
            retry_after = RNC_UTILS_GetRegistrationRetryInterval()* MSEC;
            RNC_HTTPGET_ADPT_SetTimer( this, retry_after );
            RNC_UTILS_StepRegistrationRetryInterval();
        }

        DIAG_LOG_WARN(g_rnc_diag_handle, ("event:%d, http_status:0x%08X, set retry after:%d mSec",
                                            http_return->event, http_return->status, retry_after));
    }

/* E_AB_EXIT_LABEL */
    RNC_UTILS_CheckFreeSetNull( (void**)&this->buffer );
	this->buffer_len = 0;

    return;
}

/*lint -save -e818*/
static void HTTP_CB( HTTP_API_Handle_t *session_handle, HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData )
{
    RNC_HTTPGET_ADPT_HTTP_RETURN	http_return;
	RNC_HTTPGET_ADPT				*this = (RNC_HTTPGET_ADPT*)userData;
	DIAG_DECLARE_FUNCTION("HTTP_CB");

    E_AB_CND((session_handle == ((RNC_HTTPGET_ADPT*)userData)->session_handle));

	this->is_need_cancel = false;
	if( HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED != event )
	{
		http_return.event = event;
		http_return.status = status;
		http_return.this = this;
		status = RNC_MT_CallByVal( MT_CB,
								(void*)&http_return,
								sizeof(RNC_HTTPGET_ADPT_HTTP_RETURN) ); E_AB(status);
	}
	else
	{
	    DIAG_LOG_INFO(g_rnc_diag_handle, ("got HTTP_API_ASYNC_EVENT_DOWNLOAD_CANCELED"));
		E_AB_CND(RNC_UTILS_IsAllocSem(&(this->sem)));
/*		RNC_HTTPGET_ADPT_DestroySessionAndQueue( this );
	    RNC_UTILS_CheckFreeSetNull( (void**)&this->buffer );
		this->buffer_len = 0;
*/		(void)RNC_UTILS_UnlockSem( & (this->sem) );
	}

E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}
/*lint -save +e818*/

#ifdef UPDATE_PANORAMA_SERVERS_PORT
/***********************************************************************************
* Description : This is API which increments the port number from the input URL by 2
*               And store in the input string itself
*               Input pointer size should be greater than its string len atleast by 1
*
* Param [in]  : tmpString - URL String
*
*
*
* return      : None
***********************************************************************************/
static int replaceWithNewPort(char *tmpString)
{
    int   newport;
    char* port_ptr_start = NULL;
    char* port_ptr_end = NULL , *tmp = NULL;
    char  port[MAX_PORT_LENGTH];
    char  str_aftr_port[MAX_PORT_LENGTH] = {0};
    int err = -1;

	DIAG_DECLARE_FUNCTION("replaceWithNewPort");

    tmp = strstr(tmpString,"//");
    if(tmp == NULL)
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle,("Protocol not found in the URL"));
        tmp = tmpString;
    }
    tmp = strchr(tmp,':');
    if(tmp != NULL)
    {
        port_ptr_start = tmp + 1;
        port_ptr_end = strchr(tmp,'/');
        if(port_ptr_end != NULL)
        {
            strcpy(str_aftr_port,port_ptr_end);
            strncpy(port,port_ptr_start,port_ptr_end-port_ptr_start);
        }
        else
        {
            strncpy(port,port_ptr_start,strlen(port_ptr_start));
        }
        sscanf(port,"%d",&newport);
        newport+=2;
        sprintf(port_ptr_start,"%d",newport);
        strcat(tmpString,str_aftr_port);
        err = 0;
    }
    else
    {
        DIAG_LOG_ERROR(g_rnc_diag_handle, ("Port not found in the URL"));
    }

    return err;
}
#endif
static void RNC_HTTPGET_ADPT_CreateURI(RNC_HTTPGET_ADPT *this)
{
    int l;
#ifdef UPDATE_PANORAMA_SERVERS_PORT
    char *tmpString = NULL;
#endif

#ifdef FEATURE_REF_API_SUPPORT
    errno_t err_status = EINVAL;
    UBYTE   device_id[DEVICE_ID_MAX_DATA_LENGTH] = {0};
#endif
    DIAG_DECLARE_FUNCTION("RNC_HTTPGET_ADPT_CreateURI");

    this->URI[0] = '\0';
    /* === The structure of the UR ===
        URI = URL + / + URN
        URL = scheme://authority
        URN = path and request...
    ================================== */
#ifdef UPDATE_PANORAMA_SERVERS_PORT
    if(EVO_PAN_IsReportingDisabled() == TRUE)
    {
        tmpString = (char*)malloc(strlen(this->url)+2);
        strcpy(tmpString,this->url);
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Actual TMS URL \t%s\n",tmpString));
        if(replaceWithNewPort(tmpString)!= 0)
        {
            DIAG_LOG_ERROR(g_rnc_diag_handle, ("Not able to modify the port num in URL"));
        }
        DIAG_LOG_INFO(g_rnc_diag_handle, ("Modified TMS URL \t%s\n",tmpString));
        l = snprintf( this->URI, URI_MAX_LEN, "%s/%s/", tmpString , this->urnPath );
        free(tmpString);
    }
    else
    {
        l = snprintf( this->URI, URI_MAX_LEN, "%s/%s/", this->url, this->urnPath );
    }
#else
    l = snprintf( this->URI, URI_MAX_LEN, "%s/%s/", this->url, this->urnPath );
#endif
    /* global messages not supported in this version... */
    E_AB_CND(!this->is_use_global_messages);

	if( this->is_registration )
    {
#ifdef FEATURE_REF_API_SUPPORT
#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
        err_status = strncpy_s(device_id, DEVICE_ID_MAX_DATA_LENGTH, this->gw_device_number, strlen(this->gw_device_number));
        E_AB_CND( EOK == err_status );
#else
        if(VWSS_API_STATUS_OK == VWSS_UTIL_GetDeviceId(device_id))
#endif
        {
            l += snprintf( &(this->URI[l]), URI_MAX_LEN - l, "%s/%s?deviceId=%s", device_id, "notifications/credentials", this->stb_id_str );
        }
#else
        l += snprintf( &(this->URI[l]), URI_MAX_LEN - l, "registration?deviceId=%s", this->stb_id_str );
#endif
        l += snprintf( &(this->URI[l]), URI_MAX_LEN - l, "&%s", this->params );
    }
	else if( ( !this->is_use_global_messages ) || ( this->msgsWaiting ) )
	{
		this->msgsWaiting = 0;
		l += snprintf( &(this->URI[l]), URI_MAX_LEN - l, "uniqueMsgRequest?deviceId=%s", this->stb_id_str );

        l += snprintf( &(this->URI[l]), URI_MAX_LEN - l, "&bootstrap=%s", ( true == this->is_bootstrap ) ? "true" : "false" );

        if( isUniqueToken( this ) )
		{
			l += snprintf( &(this->URI[l]), URI_MAX_LEN - l, "&uniqueToken=%s", getUniqueToken(this) );
		}

		l += snprintf( &(this->URI[l]), URI_MAX_LEN - l, "&%s", this->params );
	}
	else
	{
		/* MISRA *Note 960: Violates MISRA 2004 Required Rule 14.10,
		no 'else' at end of 'if ... else if' */
		l += snprintf( &(this->URI[l]), URI_MAX_LEN - l, "?%s", this->params );
	}
E_AB_EXIT_LABEL /* special macro for "no warn" */
    return;
}

/*lint -save -e818*/
static void xml_start(void *userData, const char *name, const char **atts)
{
	RNC_HTTPGET_ADPT	*this = (RNC_HTTPGET_ADPT*)userData;
	int					i;
	DIAG_DECLARE_FUNCTION("xml_start");

	for( i = 0; atts[i] != 0; i += 2 )
	{
		if( !strcmp(atts[i], "messagesAreWaiting") )
		{
			this->msgsWaiting = !strcmp(atts[i+1], "true");
		}
		else if( !strcmp(atts[i],"uniqueToken") )
		{
			DIAG_LOG_INFO(g_rnc_diag_handle, ("Recieved new unique token %s", atts[i+1]));
			setUniqueToken(this, atts[i+1]);
		}
		else
		{
			/* MISRA *Note 960: Violates MISRA 2004 Required Rule 14.10,
			no 'else' at end of 'if ... else if' */
		}
	}
	this->inmessage  = !strcmp(name,"message");
	this->inpassword = !strcmp(name,"password");
	this->injid 	 = !strcmp(name,"jid");
	/*
	 * names "jid" and "XmppRegistrationResponse" -- ignored!
	 */
}
/*lint -save +e818*/

static void xml_end(void *userData, const char *name)
{
	RNC_HTTPGET_ADPT * this = (RNC_HTTPGET_ADPT*)userData;
	DIAG_DECLARE_FUNCTION("xml_end");

	if( this->inpassword )
    {
        this->inpassword = 0;
        this->is_registration = false;
    }
	else if( this->inmessage )
	{
		this->inmessage = 0;
	}
	else if( this->injid )
	{
		this->injid = 0;
	}
	else if( !strcmp(name,"uniqueMsgResponse") )
    {
	    if( this->is_bootstrap )
	    {
			if( !this->msgsWaiting )
			{
				this->is_bootstrap = false;
			}
	    }
    }
}

static void xml_dataHandler(void *userData, const XML_Char *s, int len)
{
	RNC_HTTPGET_ADPT	*this = (RNC_HTTPGET_ADPT*)userData;
	static uint8_t		xml_buf[RNC_DEF_MAX_UDP_MESSAGE_SIZE+1];
	char				*res = NULL;
	int					reslen;
	RNC_ADPTR_NFY       nfy = { E_RNC_ADPTR_NFY_TYPE_UNDEF, 0 };
	DIAG_DECLARE_FUNCTION("xml_dataHandler");

	len = (int)(((unsigned int)len) & 0x0000ffffu);
	if( this->inmessage )
	{
		memcpy( xml_buf, s, (size_t)len + 1u );
        xml_buf[ (size_t)len ] = 0u;
		reslen = RNC_UTILS_Base64_Decode( (const char *)xml_buf, (uint32_t)len, &res );
		DIAG_LOG_INFO(g_rnc_diag_handle, ("Decoded new message, len:%d", reslen));
		E_CND(NULL!=res);
		(void)this->cb( (uint8_t*)res, (uint32_t)reslen, this->user_data , UNKNOWN_F_ID );
		RNC_UTILS_CheckFreeSetNull( (void**)&res );
	}
	else if( this->inpassword || this->injid )
    {
        nfy.val = RNC_UTILS_Alloc( len + 1 );
        E_AB_CND( NULL != nfy.val );
        memcpy( (char*)nfy.val, s, (size_t)len );
        ((char*)nfy.val)[ (size_t)len ] = '\0';
		if ( this->inpassword )
		{
	        nfy.type = E_RNC_ADPTR_NFY_TYPE_XMPP_PASSWORD;
		}
		else if ( this->injid )
		{
        	nfy.type = E_RNC_ADPTR_NFY_TYPE_XMPP_JID;
		}
        (void)RNC_MSGSRC_NotifyAll( nfy );
    }

E_EXIT:
    return;
}

static char* myStrDup(const char* str)
{
	uint32_t len;
	char* res;

	len = (uint32_t)strlen(str); len++; /* MISRA... */
	res = (char*)RNC_UTILS_Alloc( len );
	if( NULL != res )
	{
		strncpy( res, str, len - 1 );
		res[ len - 1 ] = '\0';
	}
	return res;
}

/*Must call this function within the RNC context*/
static char* getUniqueToken(const RNC_HTTPGET_ADPT *this)
{
	return isUniqueToken( this ) ? this->uniqueToken : "";
}

static bool isUniqueToken(const RNC_HTTPGET_ADPT * this)
{
	bool result = ( NULL != this->uniqueToken );
	return result;
}

/*Must call this function within the RNC context*/
static void setUniqueToken(RNC_HTTPGET_ADPT * this, const char* newUniqueToken)
{
	if( NULL != this->uniqueToken )
	{
		RNC_UTILS_CheckFreeSetNull( (void**)&this->uniqueToken );
	}
	this->uniqueToken = myStrDup( newUniqueToken );
}

static RNC_MSG_STAT RNC_HTTPGET_ADPT_CreateSession(RNC_HTTPGET_ADPT *this)
{
	SYSTEM_STATUS status = RNC_MSG_STATUS_OK;
	DIAG_DECLARE_FUNCTION("RNC_HTTPGET_ADPT_CreateSession");

	E_SET((NULL==this->session_handle)||(NULL==this->queue_handle), status, RNC_MSG_STATUS_FAILURE);

	this->session_handle = HTTP_API_SessionCreate();
	E_SET(NULL!=this->session_handle, status, RNC_MSG_STATUS_FAILURE);

E_EXIT:
	return status;
}

static void RNC_HTTPGET_ADPT_DestroySession(RNC_HTTPGET_ADPT *this)
{
	SYSTEM_STATUS	stat = RNC_MSG_STATUS_OK;
   	DIAG_DECLARE_FUNCTION("RNC_HTTPGET_ADPT_DestroySession");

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
				(void)RNC_UTILS_LockSem( &(this->sem) );
				RNC_UTILS_CheckFreeSetNull( (void**)&this->buffer );
				this->buffer_len = 0;
			}
			E_AB_CND( NULL != this->session_handle );
			HTTP_API_SessionDestroy( this->session_handle );
			this->session_handle = NULL;
			this->is_need_cancel = false;

			(void)RNC_UTILS_DestroySem( &this->sem );
			this->sem.pSem = NULL;
		}
		else
		{
			E_AB_CND( NULL != this->session_handle );
			HTTP_API_SessionDestroy( this->session_handle );
			this->session_handle = NULL;
		}
	}
E_EXIT:
	return;
}

/* For fixing Warning Type  */
#ifdef  ENABLE_LP64_SUPPORT
static void RNC_HTTPGET_ADPT_StbIdUpdate(RNC_HTTPGET_ADPT *this,uintptr_t stb_id)
#else
static void RNC_HTTPGET_ADPT_StbIdUpdate(RNC_HTTPGET_ADPT *this,uint32_t stb_id)
#endif /* ENABLE_LP64_SUPPORT */
{
    DIAG_DECLARE_FUNCTION("RNC_HTTPGET_ADPT_StbIdUpdate");

    if( NULL == this->stb_id_str )
    {
        this->stb_id_str = (char*)RNC_UTILS_Alloc( STB_ID_STR_LEN );
    }
    E_CND(NULL!=this->stb_id_str);
    (void)snprintf( this->stb_id_str, STB_ID_STR_LEN - 1,"%u", stb_id );


E_EXIT:
    return;
}
