/* TBD
   - Worker thread parameters: priority, stack-size, detach state
   - DEBUG only through printf
   - curl_global_init is called - will cause a problem if another comp uses curl directly
   - using local copy of curl header files
   - curl mem using malloc
*/

#include <stdlib.h>
#include <stdarg.h>
#include <stdio.h>
#include <sys/time.h>

#include "http_api.h"
#include "http_api_async.h"

#include "systemutil_thread.h"
#include "systemitc_api.h"

#include "curl/curl.h"
#include "curl/easy.h"
#include "diag_log.h"

#define HTTP2CURL_ITC_REQ 1U
#define HTTP2CURL_ITC_TERM 2U
#define HTTP2CURL_ITC_DESTROY_SESSION 3U

#define HTTP2CURL_MK_MAP(httpPfix, curlPfix, v) { httpPfix##_##v, curlPfix##_##v }
#define HTTP2CURL_MK_MAP_INFO(v) HTTP2CURL_MK_MAP(HTTP_API_INFO, CURLINFO, v)
#define HTTP2CURL_MK_MAP_OPT(o)  HTTP2CURL_MK_MAP(HTTP_API_OPT, CURLOPT, o)
#define HTTP2CURL_MK_MAP_CODE(o) HTTP2CURL_MK_MAP(HTTP_API_E, CURLE, o)
#define HTTP2CURL_MK_MAP_AUTH(a) HTTP2CURL_MK_MAP(HTTP_API_AUTH, CURLAUTH, a)

typedef struct http2curl_opt_map{
    HTTP_API_Option_t httpOpt;
    CURLoption curlOpt;
}http2curl_opt_map_t;

typedef struct http2curl_code_map{
    SYSTEM_STATUS httpCode;
    CURLcode curlCode;
}http2curl_code_map_t;

typedef struct http2curl_request{
    HTTP_API_Handle_t *sessionHandle;
    void *userData;
    HTTP_API_ASYNC_NotificationCB_t httpAsyncCB;
} http2curl_request_t;

static struct http2curl_thread_t{
    int initCounter;
    int thrCreated;
    SYSTEMITC_API_QUEUE itcQ;
    SYSTEMUTIL_THR_Thread_t threadObj;
    SYSTEMUTIL_CTX_Context ctx;
} http2curl_thread = { 0 };

static DIAG_LOG_uiSegmentId_t diag_segment_handle;
static int cwmp_session_curl_debug_callback (CURL *easyH, curl_infotype infoType, char *msg, size_t msgL, void *userdata);

static CURLoption http2curl_opt(HTTP_API_Option_t o)
{
    CURLoption rv = 0;
    int i;
    http2curl_opt_map_t optMap[] = {
	HTTP2CURL_MK_MAP_OPT(DEBUGFUNCTION),
	HTTP2CURL_MK_MAP_OPT(WRITEFUNCTION),
	HTTP2CURL_MK_MAP_OPT(HEADERFUNCTION),
	HTTP2CURL_MK_MAP_OPT(WRITEDATA),
	HTTP2CURL_MK_MAP_OPT(WRITEHEADER),
	HTTP2CURL_MK_MAP_OPT(COOKIEFILE),
	HTTP2CURL_MK_MAP_OPT(SSL_VERIFYHOST),
	HTTP2CURL_MK_MAP_OPT(SSL_CIPHER_LIST),
	HTTP2CURL_MK_MAP_OPT(SSL_VERIFYPEER),
	HTTP2CURL_MK_MAP_OPT(FOLLOWLOCATION),
	HTTP2CURL_MK_MAP_OPT(MAXREDIRS),
	HTTP2CURL_MK_MAP_OPT(HTTPAUTH),
	HTTP2CURL_MK_MAP_OPT(TIMEOUT),
	HTTP2CURL_MK_MAP_OPT(CONNECTTIMEOUT),
	HTTP2CURL_MK_MAP_OPT(PRIVATE),
	HTTP2CURL_MK_MAP_OPT(CAINFO),
	HTTP2CURL_MK_MAP_OPT(URL),
	HTTP2CURL_MK_MAP_OPT(HTTPHEADER),
	HTTP2CURL_MK_MAP_OPT(POSTFIELDS),
	HTTP2CURL_MK_MAP_OPT(POSTFIELDSIZE),
	HTTP2CURL_MK_MAP_OPT(USERPWD),
	HTTP2CURL_MK_MAP_OPT(FAILONERROR),
	HTTP2CURL_MK_MAP_OPT(MAXFILESIZE)
    };
    for(i = 0 ; i < sizeof(optMap)/sizeof(optMap[0]) ; ++i)
    {
	if(optMap[i].httpOpt == o){
	    rv = optMap[i].curlOpt;
	    break;
	}
    }
    return rv;
}

static SYSTEM_STATUS http2curl_code(CURLcode c)
{
    SYSTEM_STATUS rv = HTTP_API_E_INTERNAL_ERROR;
    int i;
    http2curl_code_map_t codeMap[] = {
	HTTP2CURL_MK_MAP_CODE(OK),
	HTTP2CURL_MK_MAP_CODE(OPERATION_TIMEOUTED),
	HTTP2CURL_MK_MAP_CODE(COULDNT_RESOLVE_HOST),
	HTTP2CURL_MK_MAP_CODE(COULDNT_CONNECT),
	HTTP2CURL_MK_MAP_CODE(HTTP_POST_ERROR),
	HTTP2CURL_MK_MAP_CODE(COULDNT_RESOLVE_PROXY),
	HTTP2CURL_MK_MAP_CODE(FILESIZE_EXCEEDED)
    };
    for(i = 0 ; i < sizeof(codeMap)/sizeof(codeMap[0]) ; ++i)
    {
	if(codeMap[i].curlCode == c){
	    rv = codeMap[i].httpCode;
	    break;
	}
    }
    return rv;
}

static int32_t http2curl_auth(uint32_t httpAuth)
{
    int32_t rv = CURLAUTH_NONE;
    int i;

    struct http2curl_auth_map{
	int32_t http;
	int32_t curl;
    } authMap[] = {
	HTTP2CURL_MK_MAP_AUTH(BASIC),
	HTTP2CURL_MK_MAP_AUTH(DIGEST),
    };
    for(i = 0 ; i < sizeof(authMap)/sizeof(authMap[0]) ; ++i)
    {
	if(authMap[i].http & httpAuth){
	    rv |= authMap[i].curl;
	}
    }
    return rv;
}

static CURLINFO http2curl_info(HTTP_API_Info_t httpInfo)
{
    CURLINFO rv = CURLINFO_NONE;
    int i;
    struct http2curl_info_map{
	HTTP_API_Info_t http;
	CURLINFO curl;
    } infoMap[] = {
	HTTP2CURL_MK_MAP_INFO(NONE),
	HTTP2CURL_MK_MAP_INFO(EFFECTIVE_URL),
	HTTP2CURL_MK_MAP_INFO(HEADER_SIZE),
	HTTP2CURL_MK_MAP_INFO(FILETIME),
	HTTP2CURL_MK_MAP_INFO(CONTENT_LENGTH_DOWNLOAD),
	HTTP2CURL_MK_MAP_INFO(CONTENT_LENGTH_UPLOAD),
	HTTP2CURL_MK_MAP_INFO(CONTENT_TYPE),
	HTTP2CURL_MK_MAP_INFO(REDIRECT_COUNT),
	HTTP2CURL_MK_MAP_INFO(PRIVATE),
	HTTP2CURL_MK_MAP_INFO(HTTPAUTH_AVAIL),
	HTTP2CURL_MK_MAP_INFO(PROXYAUTH_AVAIL),
	HTTP2CURL_MK_MAP_INFO(OS_ERRNO),
	HTTP2CURL_MK_MAP_INFO(COOKIELIST),
	HTTP2CURL_MK_MAP_INFO(RESPONSE_CODE)
    };
    for(i = 0 ; i < sizeof(infoMap)/sizeof(infoMap[0]) ; ++i)
    {
	if(infoMap[i].http == httpInfo){
	    rv = infoMap[i].curl;
	    break;
	}
    }
    return rv;
}

static void* http2curl_main(void* arg)
{
    SYSTEM_STATUS stat;
    http2curl_request_t req;
    uint32_t len;
    uint32_t event;
    CURLcode rv;
    HTTP_API_ASYNC_Event_t httpEvent;
	DIAG_DECLARE_FUNCTION("http2curl_main");
	DIAG_LOG_INFO(diag_segment_handle, ("worker thread started"));
    while(1)
    {
	stat = SYSTEMITC_API_PendEvent(&http2curl_thread.itcQ, SYSTEMITC_API_PEND_FOREVER);
	if(SYSTEM_STATUS_IS_OK(stat)){
	    len = sizeof(req);
	    stat = SYSTEMITC_API_ReadEvent(&http2curl_thread.itcQ, &event, &req, &len);
	}

	if(SYSTEM_STATUS_IS_OK(stat))
	{
		if ( HTTP2CURL_ITC_DESTROY_SESSION == event )
		{
	    	DIAG_LOG_INFO( diag_segment_handle, ("processing easy=0x%x", req.sessionHandle) );
			curl_easy_cleanup( (CURL*)req.sessionHandle );
			continue;
		}

	    if(HTTP2CURL_ITC_TERM == event){
		break;
	    }
	    DIAG_LOG_INFO(diag_segment_handle, ("processing easy=0x%x", req.sessionHandle));
		curl_easy_setopt((CURL*)req.sessionHandle, CURLOPT_VERBOSE, 1l);
		curl_easy_setopt((CURL*)req.sessionHandle, CURLOPT_DEBUGFUNCTION, cwmp_session_curl_debug_callback);
	    rv = curl_easy_perform((CURL*)req.sessionHandle);
	    httpEvent = (CURLE_OK == rv) ? HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED : HTTP_API_ASYNC_EVENT_ERROR;
	    stat = http2curl_code(rv);
	    DIAG_LOG_INFO(diag_segment_handle, ("done. easy=0x%x stat=%s. calling CB", req.sessionHandle, HTTP_API_Strerror(stat)));
	    req.httpAsyncCB(req.sessionHandle, httpEvent, stat, req.userData);
	    DIAG_LOG_INFO(diag_segment_handle, ("cb done"));
	}
    }
	DIAG_LOG_INFO(diag_segment_handle, ("worker thread exit"));
    return NULL;
}

HTTP_API_Handle_t *HTTP_API_SessionCreate(void){
    return (HTTP_API_Handle_t *)curl_easy_init();
}

void HTTP_API_SessionDestroy(HTTP_API_Handle_t * handle){

    http2curl_request_t req = { .sessionHandle = handle,
								.httpAsyncCB   = NULL,
								.userData      = NULL };
    SYSTEM_STATUS stat = SYSTEMITC_API_PostEvent(&http2curl_thread.itcQ, HTTP2CURL_ITC_DESTROY_SESSION, &req, sizeof(req));

}

SYSTEM_STATUS HTTP_API_Setopt(HTTP_API_Handle_t * handle, HTTP_API_Option_t option, ...)
{
    va_list vl;
    int32_t iProp;
    void* pProp;
    CURLoption cOpt = http2curl_opt(option);
    CURLcode cCode = CURLE_OK;
    
    va_start(vl, option);
    if(cOpt < CURLOPTTYPE_OBJECTPOINT || cOpt >= CURLOPTTYPE_OFF_T)
    {
	iProp = va_arg(vl, int32_t);
	if(CURLOPT_HTTPAUTH == cOpt){
	    iProp = http2curl_auth(iProp);
	}
	cCode = curl_easy_setopt((CURL*)handle, cOpt, iProp);
    }
    else
    {
	pProp = va_arg(vl, void*);
	cCode = curl_easy_setopt((CURL*)handle, cOpt, pProp);
    }
    va_end(vl);
    return http2curl_code(cCode);
}

void HTTP_API_SlistFreeAll(struct HTTP_API_Slist *list)
{
    curl_slist_free_all((struct curl_slist *)list);
}

HTTP_API_Slist_t *HTTP_API_SlistAppend(struct HTTP_API_Slist *list, const char *string)
{
    return (HTTP_API_Slist_t *)curl_slist_append((struct curl_slist *)list, string);
}

HTTP_API_ASYNC_Handle_t *HTTP_API_ASYNC_CreateQueue(uint32_t priority, uint32_t *maxDlNb)
{
    SYSTEM_STATUS stat = HTTP_API_E_OK;
    HTTP_API_ASYNC_Handle_t *rv = NULL;
    if(0 == http2curl_thread.thrCreated)
    {
	if(SYSTEM_STATUS_IS_OK(stat)){
	    stat =  SYSTEMUTIL_THR_InitThreadParam (&http2curl_thread.threadObj);
	}
	
	if(SYSTEM_STATUS_IS_OK(stat)){
	    stat =  SYSTEMUTIL_THR_SetDetachState (&http2curl_thread.threadObj,SYSTEMUTIL_THR_STATE_JOINABLE);
	}
    
	if(SYSTEM_STATUS_IS_OK(stat)){
	    stat =  SYSTEMUTIL_THR_SetPriority (&http2curl_thread.threadObj, priority);
	}
	
	if(SYSTEM_STATUS_IS_OK(stat)){
	    stat =  SYSTEMUTIL_THR_SetStackSize (&http2curl_thread.threadObj, 0x10000U);
	}
	
	if(SYSTEM_STATUS_IS_OK(stat)){
	    stat = SYSTEMUTIL_THR_Create (&http2curl_thread.threadObj, "http2curl", http2curl_main, NULL, http2curl_thread.ctx);
	}

	if(SYSTEM_STATUS_IS_OK(stat)){
	    http2curl_thread.thrCreated = 1;
	}
    }

    /* NOT ELSE, this needs to be taken after previous block */
    if(http2curl_thread.thrCreated)
    {
	rv = (HTTP_API_ASYNC_Handle_t *)&http2curl_thread;
    }
    return rv;
}

const char *HTTP_API_Strerror(SYSTEM_STATUS errorNum){
#define MK_ERR2STR(e) {HTTP_API_E_##e, #e}
    struct http_err2str_t{
	SYSTEM_STATUS err;
	const char* str;
    } http_err2str[] = {
	MK_ERR2STR(OK                     ),
	MK_ERR2STR(INTERNAL_ERROR         ),
	MK_ERR2STR(UNSUPPORTED_PROTOCOL   ),
	MK_ERR2STR(FAILED_INIT            ),
	MK_ERR2STR(URL_MALFORMAT          ),
	MK_ERR2STR(COULDNT_RESOLVE_PROXY  ),
	MK_ERR2STR(COULDNT_RESOLVE_HOST   ),
	MK_ERR2STR(COULDNT_CONNECT        ),
	MK_ERR2STR(PARTIAL_FILE           ),
	MK_ERR2STR(HTTP_RETURNED_ERROR    ),
	MK_ERR2STR(WRITE_ERROR            ),
	MK_ERR2STR(READ_ERROR             ),
	MK_ERR2STR(OUT_OF_MEMORY          ),
	MK_ERR2STR(OPERATION_TIMEOUTED    ),
	MK_ERR2STR(HTTP_RANGE_ERROR       ),
	MK_ERR2STR(HTTP_POST_ERROR        ),
	MK_ERR2STR(BAD_DOWNLOAD_RESUME    ),
	MK_ERR2STR(FILE_COULDNT_READ_FILE ),
	MK_ERR2STR(ABORTED_BY_CALLBACK    ),
	MK_ERR2STR(BAD_FUNCTION_ARGUMENT  ),
	MK_ERR2STR(TOO_MANY_REDIRECTS     ),
	MK_ERR2STR(GOT_NOTHING            ),
	MK_ERR2STR(SEND_ERROR             ),
	MK_ERR2STR(RECV_ERROR             ),
	MK_ERR2STR(BAD_CONTENT_ENCODING   ),
	MK_ERR2STR(FILESIZE_EXCEEDED      ),
	MK_ERR2STR(SEND_FAIL_REWIND       ),
	MK_ERR2STR(LOGIN_DENIED           ),
	MK_ERR2STR(LastValue              )
    };
    int i;
    const char* rv = "UNKNOWN";
    for(i = 0 ; i < sizeof(http_err2str)/sizeof(http_err2str[0]) ; ++i)
    {
	if(http_err2str[i].err == errorNum)
	{
	    rv = http_err2str[i].str;
	    break;
	}
    }
    return rv;
}

char *HTTP_API_Escape(const char *url, int length)
{
    return curl_escape(url, length);
}

SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ...)
{
    va_list vl;
    void *pStorage;
    CURLINFO cInfo = http2curl_info(info);
    CURLcode cCode = CURLE_OK;

    va_start(vl, info);
    pStorage = va_arg(vl,void*);
    cCode = curl_easy_getinfo((CURL*)handle, cInfo, pStorage);
    va_end(vl);
    return http2curl_code(cCode);
}

void HTTP_API_Free(char *ptr)
{
    return curl_free(ptr);
}    

SYSTEM_STATUS HTTP_API_Init(void)
{
    SYSTEM_STATUS stat = HTTP_API_E_OK;
    CURLcode cc = CURLE_OK;
    if(1 == ++http2curl_thread.initCounter)
    {
	stat = DIAG_LOG_Init();
	DIAG_LOG_RegisterTraceSegment("HTTP2CURL", strlen("HTTP2CURL"), NULL, &diag_segment_handle);
	cc = curl_global_init(CURL_GLOBAL_ALL);
	stat = http2curl_code(cc);

	if(SYSTEM_STATUS_IS_OK(stat)){
	    stat = SYSTEMITC_API_Init();
	}

	if(SYSTEM_STATUS_IS_OK(stat)){
	    stat = SYSTEMITC_API_CreateEventQueue(&http2curl_thread.itcQ);
	}

	if(SYSTEM_STATUS_IS_OK(stat)){
	    stat = SYSTEMUTIL_THR_Init();
	}

	if(SYSTEM_STATUS_IS_OK(stat)){
	    stat = SYSTEMUTIL_CTX_ContextCreate(&http2curl_thread.ctx, malloc, free, NULL, NULL);
	}

	http2curl_thread.thrCreated = 0;

	if(SYSTEM_STATUS_IS_OK(stat)){
	    stat = HTTP_API_E_OK;
	}
    }
    return stat;
}

SYSTEM_STATUS HTTP_API_Term(void)
{
    SYSTEM_STATUS stat = HTTP_API_E_OK; 
    void* thr_return;

    if(http2curl_thread.initCounter > 0 && --(http2curl_thread.initCounter) == 0)
    {
	if(http2curl_thread.thrCreated)
	{
	    stat = SYSTEMITC_API_PostEvent(&http2curl_thread.itcQ, HTTP2CURL_ITC_TERM, NULL, 0U);
	    stat = SYSTEMUTIL_THR_Join(&http2curl_thread.threadObj, &thr_return);
	    http2curl_thread.thrCreated = 0;
	}
	stat = SYSTEMUTIL_THR_Term();
	stat = SYSTEMITC_API_DeleteEventQueue(&http2curl_thread.itcQ);
	stat = SYSTEMITC_API_Term();
	stat = DIAG_LOG_UnregisterTraceSegment(diag_segment_handle);
	stat = DIAG_LOG_Term();
	curl_global_cleanup();
	if(SYSTEM_STATUS_IS_OK(stat)){
	    stat =  HTTP_API_E_OK;
	}
    }
    return stat;
}

SYSTEM_STATUS 
HTTP_API_ASYNC_Perform( HTTP_API_ASYNC_Handle_t *queueHandle,
                        HTTP_API_Handle_t *sessionHandle,
                        HTTP_API_ASYNC_NotificationCB_t httpAsyncCB,
                        void *userData)
{
	DIAG_DECLARE_FUNCTION("HTTP_API_ASYNC_Perform");
	DIAG_LOG_FN_ENTRY(diag_segment_handle);
    http2curl_request_t req = { .sessionHandle = sessionHandle, 
				.httpAsyncCB = httpAsyncCB,
				.userData = userData };
    SYSTEM_STATUS stat = SYSTEMITC_API_PostEvent(&http2curl_thread.itcQ, HTTP2CURL_ITC_REQ, &req, sizeof(req));
    if(SYSTEM_STATUS_IS_OK(stat)){
	stat =  HTTP_API_E_OK;
    }
    return stat;
}

SYSTEM_STATUS 
    HTTP_API_ASYNC_DestroyQueue( HTTP_API_ASYNC_Handle_t *queueHandle)
{
    return HTTP_API_E_OK;
}

SYSTEM_STATUS
HTTP_API_ASYNC_CancelDownload( HTTP_API_ASYNC_Handle_t *queueHandle, 
							   HTTP_API_Handle_t *sessionHandle)
{
    return HTTP_API_E_OK;
}

SYSTEM_STATUS
HTTP_API_ASYNC_ResetQueue( HTTP_API_ASYNC_Handle_t *queueHandle)
{
    return HTTP_API_E_OK;
}

SYSTEM_STATUS HTTP_API_ASYNC_Init(void)
{
    return HTTP_API_E_OK;
}

SYSTEM_STATUS
HTTP_API_ASYNC_Term(void)
{
return HTTP_API_E_OK;
}

static int cwmp_session_curl_debug_callback (CURL *easyH, curl_infotype infoType, char *msg, size_t msgL, void *userdata)
{
	char *infoTypeS;
	DIAG_DECLARE_FUNCTION("cwmp_session_curl_debug_callback");
	switch(infoType)
	{
	case CURLINFO_TEXT:
		infoTypeS="CURLINFO_TEXT";
		break;
	case CURLINFO_HEADER_IN:
		infoTypeS="CURLINFO_HEADER_IN";
		break;
	case CURLINFO_HEADER_OUT:
		infoTypeS="CURLINFO_HEADER_OUT";
		break;
	case CURLINFO_DATA_IN:
		infoTypeS="CURLINFO_DATA_IN";
		break;
	case CURLINFO_DATA_OUT:
		infoTypeS="CURLINFO_DATA_OUT";
		break;
	default:
		infoTypeS="UNKNOWN";
	}
	/* Do not print anything since it only inflates the log - consider dumping
	this data into files */
	DIAG_LOG_INFO(diag_segment_handle, ("easyH=%p infoT=%s :%.*s", easyH, infoTypeS, msgL, msg));
	return 0;
}


