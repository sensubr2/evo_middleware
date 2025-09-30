/*
 * Copyright (c) NDS Limited 2005-2009
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

#ifndef _HTTP_API_INT_H
#define _HTTP_API_INT_H


#undef WIN32
#undef _WIN32
#undef __WIN32__
#undef __MINGW32__

#include <stdarg.h>
#include <sys/select.h>

#include <system_common.h>

#include <curl/curl.h>

#if defined(DEBUG) || defined(RELEASE_DBG)
#include <errno.h>
#endif /* defined(DEBUG) || defined(RELEASE_DBG) */

/* Calls in lib cUrl */
struct SessionHandle;

extern CURLcode Curl_setopt(CURL *data, CURLoption option, va_list param);
extern CURLcode Curl_getinfo(CURL *data, CURLINFO info, ...);
extern CURLcode curl_http_set_maxfilesize_clientvalue(CURL * handle, curl_off_t maxfilesize_clientvalue);


void InitConversionArrays(void);

SYSTEM_STATUS ConvErrorCodeLib2HTTP(uint8_t curlcode);

uint8_t ConvErrorCodeHTTP2Lib(uint32_t httpcode);

/* Translate the HTTP component option id to cUrl option id */
uint16_t ConvOptionId(uint8_t http_option_id);

/* Translate the HTTP component info id to cUrl info id */
uint32_t ConvInfoId(uint8_t http_info_id);

extern int HTTP_IsInitialized(void);

/* Buffer for traces obtained with strerror_r */
#if defined(DEBUG) || defined(RELEASE_DBG)
#define HTTP_TRACES_BUFFER_LENGTH 128
#endif /* defined(DEBUG) || defined(RELEASE_DBG) */

/* Remove MISRA warnings */
#define NOT_MODIFIED(var) (void) var


/* Memory configuration */
#ifdef _USE_SYSCONF
#include <systemconfig.h>

#define SYSCONFIG_HTTP_FILENAME            "http.cfg"
#define SYSCONFIG_HTTP_POOL_PREFIX         "HTTP_POOL"
#define SYSCONFIG_HTTP_SECTION_MEMORY_STR  "Memory_Config"
#define SYSCONFIG_HTTP_BUFFER_SIZE_STR     "BufferSize"
#define SYSCONFIG_HTTP_SECTION_DEFAULT_HEADERS_STR  "DEFAULT_HEADERS"
#define SYSCONFIG_HTTP_DEFAULT_HEADERS_NUMBER_STR   "DefaultHeadersNumber"
#define SYSCONFIG_HTTP_DEFAULT_HEADERS_MAXLEN_STR   "DefaultHeadersMaxLen"
#define SYSCONFIG_HTTP_DEFAULT_HEADERS_PREFIX_STR   "DefaultHeader_"
#define SYSCONFIG_HTTP_SECTION_DNS_CACHING_STR      "DNS_CACHING"
#define SYSCONFIG_HTTP_DNS_CACHING_TTL_INT          "dns_caching_default_ttl_in_seconds"
#define SYSCONFIG_HTTP_SECTION_SECURITY_OPTIONS_STR "SECURITY_OPTIONS"
#define SYSCONFIG_HTTP_SECURITY_MODE_INT            "SecurityMode"
#define SYSCONFIG_HTTP_AUTH_URI_TOKEN_STR           "AuthUriToken"
#define SYSCONFIG_HTTP_SECURITY_TOKEN_STR           "SecurityToken"
#define SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE1_STR    "SecurityTokenValue1"
#define SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE2_STR    "SecurityTokenValue2"
#define SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE3_STR    "SecurityTokenValue3"
#define SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE4_STR    "SecurityTokenValue4"
#define SYSCONFIG_RTSP_SECTION_TIMEOUT_STR    		"RTSP_TIMEOUT_VALUES"
#define SYSCONFIG_RTSP_MSEC_CONNECT_TIMEOUT_STR    	"MsecConnectTimeout"
#define SYSCONFIG_RTSP_REPLY_TIMEOUT_STR    		"ReplyTimeout"
#define SYSCONFIG_RTSP_SECTION_AUTH_STR         "RTSP_AUTHENTICATION"
#define SYSCONFIG_RTSP_AUTH_SEPARATOR_STR         "AuthorizationSeparator"
#define SYSCONFIG_HTTP_DEFAULT_USERAGENT         "DefaultHeader_UserAgent"

#define SYSCONFIG_HTTP_ASYNC_SECTION_CONFIG_STR         "HTTP_ASYNC_CONFIG"
#define SYSCONFIG_HTTP_ASYNC_INACTIVITY_TIMEOUT_INT     "InactivityTimeout"
#define SYSCONFIG_HTTP_ASYNC_HEARTBEAT_TIMEOUT_INT     "HeartbeatTimeout"
#define SYSCONFIG_HTTP_ASYNC_MAX_THR_NBR_INT            "HTTP_ASYNC_MAX_THR_NBR"
#define SYSCONFIG_HTTP_ASYNC_MAX_CLIENTS_PER_THR_INT    "HTTP_ASYNC_MAX_CLIENTS_PER_THR"

#if defined(HTTP_CURL_SGW)
#define SYSCONFIG_HTTP_PDL_CONFIG_STR  "PDL_CONFIG"
#define SYSCONFIG_HTTP_PDL_TYPE_STR    "PDL_TYPE"
#endif

#define HTTP_API_DNS_CACHE_TTL              25
#define HTTP_API_SECURITY_MODE              HTTP_API_SECURITY_MODE_CLEAR_SCHEME
#ifndef HTTP_SHORT_STRING_SIZE
#define HTTP_SHORT_STRING_SIZE              64U
#endif

#ifndef HTTP_FULL_TOKEN_STRING_SIZE
#define HTTP_FULL_TOKEN_STRING_SIZE         129U /*(2 * HTTP_SHORT_STRING_SIZE + 1U)*/
#endif

#define HTTP_DEFAULT_USERAGENT_MAX_LEN  128

/* Memory */
#define SYSCONFIG_HTTP_SOAP_POOL_PREFIX         "HTTP_SOAP_POOL"

#define SYSCONFIG_RTSP_POOL_PREFIX        		"RTSP_POOL"

#ifdef CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH
/* Memory */
#define SYSCONFIG_HTTP_RP_POOL_PREFIX    "HTTP_RP_POOL"
/* Thread (prefix to find in config file for name, priority, stack size) */
#define HTTP_RP_THREAD                   "HTTP_RP_THREAD"
#endif /* CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH */

#define RTSP_WORKER_THREAD               "RTSP_THREAD"

#endif /* _USE_SYSCONF */

#if defined(HTTP_CURL_SGW)
#include <curl_http/curl_http.h>
#endif


/* Global variables for default arrays */

/* Global array containing the default headers once they have been read from the config file */
extern char **gHTTP_defaultHeaders;
/* Number of default headers */
extern uint32_t gHTTP_defaultHeadersNumber;
/* Maximum length of default headers */
extern uint32_t gHTTP_defaultHeadersMaxLen;
/* TTL in seconds of the DNS cache entries. */
extern int32_t gHTTP_DNSCacheTTL;
/* Security mode */
extern int32_t gHTTP_SecurityMode;

/* HTTP ASYNC Config */
/* The inactivity timeout after which session is reset (TCP connection closed) */
extern int gHTTP_InactivityTimeout;
/* HTTP ASYNC Config */
/* The heart beat timeout after which CURL multi perform interface is invoked */
extern int gHTTP_HeartbeatTimeout;
/* The max number of threads in the pool */
extern int gHTTP_ASYNC_MAX_THR_NBR;
/* The max API clients number per thread */
extern int gHTTP_ASYNC_MAX_CLIENTS_PER_THR;

/* RTSP Timeouts config */

#if 0
/* Timeout in seconds */
#define RTSP_API_REPLY_TIMEOUT     (300)
#define MSEC_RTSP_API_CONNECT_TIMEOUT     (10000)

extern uint32_t gRtspReplyTimeout;
extern uint32_t gMsecRtspConnectTimeout;
extern char gRtspAuthorizationSeparator[4];
#endif

/* Security token */
#ifndef HTTP_SHORT_STRING_SIZE
#define HTTP_SHORT_STRING_SIZE              64U
#endif

#ifndef HTTP_FULL_TOKEN_STRING_SIZE
#define HTTP_FULL_TOKEN_STRING_SIZE         (2 * HTTP_SHORT_STRING_SIZE + 1U)
#endif

extern char gHTTP_AuthSrvUriToken[HTTP_SHORT_STRING_SIZE];
extern char gHTTP_SecurityToken[HTTP_SHORT_STRING_SIZE];
extern char gHTTP_SecurityTokenValue1[HTTP_SHORT_STRING_SIZE];
extern char gHTTP_SecurityTokenValue2[HTTP_SHORT_STRING_SIZE];
extern char gHTTP_SecurityTokenValue3[HTTP_SHORT_STRING_SIZE];
extern char gHTTP_SecurityTokenValue4[HTTP_SHORT_STRING_SIZE];

/* Full tokens */
extern char gHTTP_SecurityToken1[HTTP_FULL_TOKEN_STRING_SIZE];
extern char gHTTP_SecurityToken2[HTTP_FULL_TOKEN_STRING_SIZE];
extern char gHTTP_SecurityToken3[HTTP_FULL_TOKEN_STRING_SIZE];
extern char gHTTP_SecurityToken4[HTTP_FULL_TOKEN_STRING_SIZE];

#define HTTP_MutexTrylock(HANDLE, RET) do { \
    SYSTEMUTIL_THR_Mutex_t *mutex = HTTP_MutexGet(HANDLE); \
    if (mutex != NULL) \
    { \
        RET = SYSTEMUTIL_THR_MutexTrylock(mutex); \
    } \
    else \
    { \
        DBG_PRINT_E(("Mutex is NULL.")); \
        RET = HTTP_API_E_INTERNAL_ERROR; \
    } \
    if (!SYSTEM_STATUS_IS_OK(RET)) \
    { \
        DBG_PRINT_E(("HTTP failed locking the mutex on handle 0x%x: status = %#x",HANDLE,RET)); \
    } \
} while (0)

#define HTTP_ReturnIfLocked(FUNCTION_NAME, RET) do { \
    if (!SYSTEM_STATUS_IS_OK(RET)) \
    { \
        HTTP_ASSERT(0); \
        DBG_RETURN((FUNCTION_NAME), HTTP_API_E_BAD_FUNCTION_ARGUMENT); \
    } \
}while (0)

#define HTTP_ReturnVoidIfLocked(FUNCTION_NAME, RET) do { \
    if (!SYSTEM_STATUS_IS_OK(RET)) \
    { \
        HTTP_ASSERT(0); \
        DBG_VOID_RETURN((FUNCTION_NAME)); \
    } \
}while (0)

#define HTTP_MutexUnlock(HANDLE)  do { \
    SYSTEMUTIL_THR_Mutex_t *mutex = HTTP_MutexGet(HANDLE); \
    SYSTEM_STATUS ret; \
    if(mutex != NULL) \
    { \
        ret = SYSTEMUTIL_THR_MutexUnlock(mutex); \
    } \
    else \
    { \
        DBG_PRINT_E(("Mutex is NULL.")); \
        ret = HTTP_API_E_INTERNAL_ERROR; \
    } \
    if (!SYSTEM_STATUS_IS_OK(ret)) \
    { \
        DBG_PRINT_E(("HTTP failed unlocking the mutex on handle 0x%x: status = %#x",HANDLE,ret)); \
    } \
} while (0)

#define HTTP_MutexCreate(HANDLE) do { \
    SYSTEM_STATUS ret; \
    SYSTEMUTIL_THR_Mutex_t *mutex = (SYSTEMUTIL_THR_Mutex_t *) prvHTTP_MEMMAN_Malloc(sizeof (SYSTEMUTIL_THR_Mutex_t)); \
    \
    if (mutex == NULL) \
    { \
        DBG_PRINT_E(("Not enough memory to allocate a mutex")); \
    } \
    else \
    { \
        ret = SYSTEMUTIL_THR_MutexInit(mutex, NULL, gHTTP_SUCtx); \
        if (!SYSTEM_STATUS_IS_OK(ret)) \
        { \
            mutex = NULL; \
            DBG_PRINT_E(("Mutex Init failed: status = %#x",ret)); \
        } \
    } \
    (void)HTTP_MutexSet(HANDLE, mutex); \
} while (0)

#define HTTP_MutexDestroy(HANDLE)  do { \
    SYSTEMUTIL_THR_Mutex_t *mutex = HTTP_MutexGet(HANDLE); \
    \
    if (mutex != NULL) \
    { \
        (void)SYSTEMUTIL_THR_MutexDestroy(mutex); \
        prvHTTP_MEMMAN_Free(mutex); \
    } \
} while (0)

#endif                          /* _HTTP_API_INT_H */
