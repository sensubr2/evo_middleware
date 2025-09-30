/*
 * Copyright (c) NDS Limited 2009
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
/*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
 *********************************************************************
 */

/*
 ** Component	   : HTTP
 ** Interface	   : http_api.c
 ** Creation		   : 11 Jan 2007
 ** Author  		   : Jerome DUBOST
 ** Description  : Sysinit management
 */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/select.h>
#include <unistd.h>
#include <stdarg.h>
#include <memman.h>
#include <memman_api.h>
#include <http_cmn_su.h>

#include <http_api_int.h>

#include <http_common.h>
#include <http_api.h>
#include <http_int.h>
#include <http_dbg.h>
#include <http_mem.h>
#include <xstd.h>

#include <http_libcurl.h>

#ifdef USE_HTTP_SAC
#include <http_sac.h>
#endif

#ifdef _USE_DIAG
#include <diag_log.h>
#include <diag_config.h>
#endif

#ifdef HTTP_CURL_URL_SPACE_HANDLING
#define HTTP_MAX_URL_SIZE 4096
#endif

#define HTTP_DFLT_POOL_NAME   "HTTP pool"
#define HTTP_DFLT_POOL_SIZE   (100000)
#define HTTP_DFLT_POOL_FLAGS  (0)

#define LIBCURL_COMPONENT_NAME "LIBCURL"
#define SCHEDULER_COMPONENT_NAME "HTTP_SCHEDULER"

#define SYSTEMUTIL_THR_DestroyMemoryPool( __handle__ ) \
                                MEMMAN_API_MemoryPoolDestroyP( __handle__ )

/* Project Configurable define if not defined, update to default memory pool
   size of 232K in sync with CMCF default pool size config */
#ifndef HTTP_CURL_MEM_USAGE
#define HTTP_CURL_MEM_USAGE    (232)
#endif

#define SYSTEMUTIL_THR_CreateMemoryPool( a, b, c, d ) \
                                MEMMAN_API_MemoryPoolCreateFixedSizeP(a, c, NULL, HTTP_CURL_MEM_USAGE*1024)

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
uint32_t memSize;
#ifdef CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH
uint32_t memSizeRp;
#endif /* CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH */
#endif /* HTTP_UNIT_TESTS_CHECK_MEMORY */

#if (defined _USE_DIAG) && (!defined RELEASE)
DIAG_LOG_uiSegmentId_t httpDiagHandlerId;
DIAG_LOG_uiSegmentId_t libcurlDiagHandlerId;
DIAG_LOG_uiSegmentId_t schedulerDiagHandlerId;
DIAG_CMN_tRPCTable_t *HTTP_ptRPCTable = NULL;
#endif

/* Mutex and global variable to initialize and terminate the library */
static SYSTEMUTIL_THR_Mutex_t gHttpInitMutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
static int32_t gHttpIsInitialized = 0;

size_t curl_max_write_size;

/* Global array containing the default headers once they have been read from the config file */
char **gHTTP_defaultHeaders;
/* Number of default headers */
uint32_t gHTTP_defaultHeadersNumber;
/* Maximum length of default headers */
uint32_t gHTTP_defaultHeadersMaxLen;
/* TTL in seconds of the DNS cache entries. */
int32_t gHTTP_DNSCacheTTL;
/* Security mode */
int32_t gHTTP_SecurityMode;
/* Security tokens */
char gHTTP_AuthSrvUriToken[HTTP_SHORT_STRING_SIZE];
char gHTTP_SecurityToken[HTTP_SHORT_STRING_SIZE];
char gHTTP_SecurityTokenValue1[HTTP_SHORT_STRING_SIZE];
char gHTTP_SecurityTokenValue2[HTTP_SHORT_STRING_SIZE];
char gHTTP_SecurityTokenValue3[HTTP_SHORT_STRING_SIZE];
char gHTTP_SecurityTokenValue4[HTTP_SHORT_STRING_SIZE];

/* HTTP ASYNC Config */
/* The max number of threads in the pool */
int gHTTP_ASYNC_MAX_THR_NBR = -1;
/* The max API clients number per thread */
int gHTTP_ASYNC_MAX_CLIENTS_PER_THR = -1;

/* For store the user-agent from http config(DefaultHeader_UserAgent) file */
char gHttp_DefaultUserAgent[HTTP_DEFAULT_USERAGENT_MAX_LEN];

/* Full tokens */
char gHTTP_SecurityToken1[HTTP_FULL_TOKEN_STRING_SIZE];
char gHTTP_SecurityToken2[HTTP_FULL_TOKEN_STRING_SIZE];
char gHTTP_SecurityToken3[HTTP_FULL_TOKEN_STRING_SIZE];
char gHTTP_SecurityToken4[HTTP_FULL_TOKEN_STRING_SIZE];

/* HTTP ASYNC Config */
/* The inactivity timeout after which session is reset (TCP connection closed) */
int gHTTP_InactivityTimeout = -1;

/* HTTP ASYNC Config */
/* The heart beat timeout after which CURL multi perform interface is invoked */
int gHTTP_HeartbeatTimeout = -1;

/* External function - from upset */
#if 0  /* if 7.15.2 for fupd and 7.21.3 for fupv */
#if defined (HTTP_ENABLE_LIBCURL_LOGS) && !defined (CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH) && !defined(HTTP_CURL_SGW)
extern char *NDS_HTTP_strdup_DEBUG( const char *str, const char *file, int32_t line);
#else
extern char *NDS_HTTP_strdup(const char *str);
#endif
#else  /* if 7.21.3 for fupd and fupv */
#if defined (HTTP_ENABLE_LIBCURL_LOGS)
extern char *NDS_HTTP_strdup_DEBUG( const char *str, const char *file, int32_t line);
#else
extern char *NDS_HTTP_strdup(const char *str);
#endif
#endif

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
#define MEMMAN_API_GetMemorySizeP MEMMAN_GetMemorySizeP
#endif
#ifdef HTTP_ENABLE_LIBCURL_LOGS
static size_t debugFunction(HTTP_API_Handle_t *handle, HTTP_API_DebugInfoType_t infoType, char *info, size_t size, void *userData)
{
    char *type = NULL, *msg;

    CURL_DBG_DECLARE(("debugFunction"));

    /* MISRA */
    handle   = handle;
    info     = info;
    userData = userData;
    type     = type;

    switch (infoType)
    {
        case HTTP_API_DEBUG_INFO_TEXT:
            type = "INFO";
            break;

        case HTTP_API_DEBUG_INFO_HEADER_IN:
            type = "HEADER IN";
            break;

        case HTTP_API_DEBUG_INFO_HEADER_OUT:
            type = "HEADER OUT";
            break;

        case HTTP_API_DEBUG_INFO_DATA_IN:
            type = "DATA IN";
            break;

        case HTTP_API_DEBUG_INFO_DATA_OUT:
            type = "DATA OUT";
            break;

        default:
            type = "UNKNOWN";
            break;
    }

    if (infoType == HTTP_API_DEBUG_INFO_DATA_IN)
    {
        CURL_DBG_PRINT_I(("HTTP %#x %s : %u bytes\n", userData, type, size));
    }
    else
    {
        msg = malloc(size + 2U);
        if (NULL == msg)
        {
            CURL_DBG_PRINT_I(("HTTP %#x alloc error\n", userData));
            return 0U;
        }
        else
        {
            memcpy(msg, info, size);
            if (msg[size - 1U] != '\n')
            {
                msg[size] = '\n';
                msg[size + 1U] = '\0';
            }
            else
            {
                msg[size] = '\0';
            }
            CURL_DBG_PRINT_I(("HTTP %#x %s: %s", userData, type, msg));
            free(msg);
        }
    }

    return size;
}
#endif /* HTTP_ENABLE_LIBCURL_LOGS */


/* Declare, initiate and implement the stuff for the shared DNS and COOKIE cache. */
SYSTEMUTIL_THR_Mutex_t gHttp_shared_dns_n_cookie_cache_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
CURLSH* gHttp_shared_dns_n_cookie_cache_handle = NULL;

void HTTP_SharedDNSCookieCache_Lock(CURL *handle, curl_lock_data data, curl_lock_access access, void *userptr);
void HTTP_SharedDNSCookieCache_Unlock(CURL *handle, curl_lock_data data, void *userptr);

void HTTP_SharedDNSCookieCache_Lock(CURL *handle, curl_lock_data data, curl_lock_access lock_access, void *userptr)
{
    (void)handle;
    (void)userptr;
	(void)SYSTEMUTIL_THR_MutexLock(&gHttp_shared_dns_n_cookie_cache_mutex);
}

void HTTP_SharedDNSCookieCache_Unlock(CURL *handle, curl_lock_data data, void *userptr)
{
    (void)handle;
    (void)userptr;
	(void)SYSTEMUTIL_THR_MutexUnlock(&gHttp_shared_dns_n_cookie_cache_mutex);
}

int HTTP_IsInitialized()
{
   int is_initialized = 1;

   (void)SYSTEMUTIL_THR_MutexLock(&gHttpInitMutex);
   /* Already done ? */
   is_initialized = (gHttpIsInitialized > 0);
   (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);

   return is_initialized;
}

SYSTEM_STATUS HTTP_API_Init(void)
{
    CURLcode ret_curl;
    SYSTEM_STATUS status, retStatus;
#ifndef _MEMMAN_DFLT_POOL
    SYSTEM_STATUS temp_status;
#endif /* _MEMMAN_DFLT_POOL */
    uint32_t curlBufferSize;
    uint32_t token_len = HTTP_SHORT_STRING_SIZE;

    DIAG_DECLARE_FUNCTION("HTTP_API_Init");

#ifdef HTTP_MODE_DEBUG
    printf("=> HTTP_API_Init\n");
#endif /* HTTP_MODE_DEBUG */

    (void)SYSTEMUTIL_THR_MutexLock(&gHttpInitMutex);

    /* Already done ? */
    if (gHttpIsInitialized > 0)
    {
#ifdef HTTP_MODE_DEBUG
        printf("<= HTTP_API_Init\n");
#endif /* HTTP_MODE_DEBUG */
        gHttpIsInitialized++;
        (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
        return (HTTP_API_E_OK);
    }

    /* Initialize the adaptation layer at the top on the libcurl */
    InitConversionArrays();

    /*********************************/
    /* DIAG Component Initialization */
    /*********************************/
#if defined(DEBUG) || defined(RELEASE_DBG)
#ifdef _USE_DIAG
    {
        SYSTEM_STATUS ret;
        uint32_t traceLevel = 0U;
        char HTTP_Version[COMPONENT_MAX_VERSION_STRING_LENGTH];

        /* Initialize the DIAG component */
        if (DIAG_LOG_Init() != DIAG_LOG_STATUS_SUCCESS)
        {
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            return (HTTP_API_E_FAILED_INIT);
        }

        /* Register the HTTP component to the DIAG component */
        ret = DIAG_LOG_RegisterTraceSegment(HTTP_COMPONENT_NAME, (uint32_t)strlen(HTTP_COMPONENT_NAME), HTTP_ptRPCTable, (DIAG_LOG_uiSegmentId_t *) & httpDiagHandlerId);
        if (ret != DIAG_LOG_STATUS_SUCCESS)
        {
#ifdef HTTP_MODE_DEBUG
            fprintf(stderr, "Error ! DIAG_LOG_RegisterTraceSegment() failed !\n");
            printf("<= HTTP_API_Init\n");
#endif /* HTTP_MODE_DEBUG */
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            return (HTTP_API_E_FAILED_INIT);
        }

        /* Register the LIBCURL part to the DIAG component */
        ret = DIAG_LOG_RegisterTraceSegment(LIBCURL_COMPONENT_NAME, (uint32_t)strlen(LIBCURL_COMPONENT_NAME), NULL, (DIAG_LOG_uiSegmentId_t *) & libcurlDiagHandlerId);
        if (ret != DIAG_LOG_STATUS_SUCCESS)
        {
#ifdef HTTP_MODE_DEBUG
            fprintf(stderr, "Error ! DIAG_LOG_RegisterTraceSegment() failed !\n");
            printf("<= HTTP_API_Init\n");
#endif /* HTTP_MODE_DEBUG */
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            return (HTTP_API_E_FAILED_INIT);
        }

        /* Register the Scheduler part to the DIAG component */
        ret = DIAG_LOG_RegisterTraceSegment(SCHEDULER_COMPONENT_NAME, (uint32_t)strlen(SCHEDULER_COMPONENT_NAME), NULL, (DIAG_LOG_uiSegmentId_t *) & schedulerDiagHandlerId);
        if (ret != DIAG_LOG_STATUS_SUCCESS)
        {
#ifdef HTTP_MODE_DEBUG
            fprintf(stderr, "Error ! DIAG_LOG_RegisterTraceSegment() failed !\n");
            printf("<= HTTP_API_Init\n");
#endif /* HTTP_MODE_DEBUG */
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            return (HTTP_API_E_FAILED_INIT);
        }

        /* Set the trace format */
        /*        DIAG_LOG_FormatTraceSegment(httpDiagHandlerId, "SCD", "API", "%a %m %p %t %f@%l");*/
        (void)DIAG_LOG_FormatTraceSegment(httpDiagHandlerId, "SCD", "API", " %p %t %T %f@%m %l");
        (void)DIAG_LOG_FormatTraceSegment(libcurlDiagHandlerId, "SCD", "API", " %p %t %T %f@%m %l");
        (void)DIAG_LOG_FormatTraceSegment(schedulerDiagHandlerId, "SCD", "API", " %p %t %T %f@%m %l");

        traceLevel =
#ifdef _DEBUG_LOG_FCT
                (uint32_t)DIAG_CMN_TRACE_FN_ENTRY | (uint32_t)DIAG_CMN_TRACE_FN_EXIT |
#endif                          /* _DEBUG_LOG_FCT */
#ifdef _DEBUG_LOG_PARAMS
                (uint32_t)DIAG_CMN_TRACE_PARAMS |
#endif                          /* _DEBUG_LOG_PARAMS */
                (uint32_t)DIAG_CMN_TRACE_INFO | (uint32_t)DIAG_CMN_TRACE_WARN | (uint32_t)DIAG_CMN_TRACE_ERROR | (uint32_t)DIAG_CMN_TRACE_FATAL;

        /* Set traces settings */
        ret = DIAG_LOG_SetTraceSettings(httpDiagHandlerId, traceLevel);

        if (ret != DIAG_LOG_STATUS_SUCCESS)
        {
#ifdef HTTP_MODE_DEBUG
            fprintf(stderr, "Error ! DIAG_LOG_RegisterTraceSegment() failed !\n");
            printf("<= HTTP_API_Init\n");
#endif /* HTTP_MODE_DEBUG */
            (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            return (HTTP_API_E_FAILED_INIT);
        }

        ret = DIAG_LOG_SetTraceSettings(libcurlDiagHandlerId, traceLevel);

        if (ret != DIAG_LOG_STATUS_SUCCESS)
        {
#ifdef HTTP_MODE_DEBUG
            fprintf(stderr, "Error ! DIAG_LOG_RegisterTraceSegment() failed !\n");
            printf("<= HTTP_API_Init\n");
#endif /* HTTP_MODE_DEBUG */
            (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            return (HTTP_API_E_FAILED_INIT);
        }

        ret = DIAG_LOG_SetTraceSettings(schedulerDiagHandlerId, traceLevel);

        if (ret != DIAG_LOG_STATUS_SUCCESS)
        {
#ifdef HTTP_MODE_DEBUG
            fprintf(stderr, "Error ! DIAG_LOG_RegisterTraceSegment() failed !\n");
            printf("<= HTTP_API_Init\n");
#endif /* HTTP_MODE_DEBUG */
            (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            return (HTTP_API_E_FAILED_INIT);
        }

        DIAG_LOG_FN_ENTRY(httpDiagHandlerId);

        memset(HTTP_Version, 0, (size_t)COMPONENT_MAX_VERSION_STRING_LENGTH);
        //(void)HTTP_GetVersionString(HTTP_Version);
        DBG_PRINT_I(("HTTP Version: %s.", HTTP_Version));
    }
#endif                          /* _USE_DIAG */
#endif  /*defined(DEBUG) || defined(RELEASE_DBG) */


    DBG_PRINT_I(("To activate libcurl traces : please use the diag segment TRACE_LEVEL_LIBCURL = \"FEWI!APR<>\" in the file diag.cfg"));

    /************************/
    /* System configuration */
    /************************/

    /* In order to use SYSTEMUTIL_THR_CreateMemoryPool() (which allows pools per process),
       we need to call SYSTEMUTIL_THR_Init(), MEMMAN_API_Init() and SYSTEMCONFIG_Init() before */

    /* Initialize SYSTEMUTIL_THR library */
    status = SYSTEMUTIL_THR_Init();
    if (status != SYSTEMUTIL_STATUS_OK)
    {
        DBG_PRINT_F(("SYSTEMUTIL_THR library cannot be initialized, status = %#x\n", status));
        (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
        (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
        (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
        httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
        libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
        schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
        (void)DIAG_LOG_Term();
        (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
        DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_FAILED_INIT);
    }

#ifdef _USE_SYSCONF
    {
        SYSTEMCONFIG_HANDLE sysConfHdl = SYSTEMCONFIG_HANDLE_INVALID;

        if (SYSTEMCONFIG_Init() != SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_E(("Cannot initialize SYSTEMCONFIG\n"));
            (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_FAILED_INIT);
        }

        /* TO DO : set default values if the file is not found */

        /* Open the configuration file for the HTTP component */
        if (SYSTEMCONFIG_OpenFile(SYSCONFIG_HTTP_FILENAME, &sysConfHdl) != SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_E(("Can not open the configuration file  named \"%s\" !\n",
                    SYSCONFIG_HTTP_FILENAME));
            (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_FAILED_INIT);
        }

        /* Get and set the size of libcurl internal buffers */
        if (SYSTEMCONFIG_GetIntegerValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_MEMORY_STR, SYSCONFIG_HTTP_BUFFER_SIZE_STR, &curlBufferSize) !=
                SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_BUFFER_SIZE_STR " property in the configuration file, use default value %d\n", HTTP_API_MAX_WRITE_SIZE));
            /* Accessing a variable directly avoids confusion with the API call HTTP_API_Setopt(hdl, HTTP_API_OPT_BUFFERSIZE, xxx) */
            curl_max_write_size = (size_t) HTTP_API_MAX_WRITE_SIZE;
        }
        else
        {
            DBG_PRINT_I(("Size of libcurl internal buffers : %d\n", curlBufferSize));
            curl_max_write_size = (size_t) curlBufferSize;
        }

        /* Get and set the TTL value of the DNS cache */
        if (SYSTEMCONFIG_GetIntegerValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_DNS_CACHING_STR, SYSCONFIG_HTTP_DNS_CACHING_TTL_INT, (uint32_t *)&gHTTP_DNSCacheTTL) !=
                SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_DNS_CACHING_TTL_INT " property in the configuration file, HTTP will use the default value %d\n",HTTP_API_DNS_CACHE_TTL));
            gHTTP_DNSCacheTTL = HTTP_API_DNS_CACHE_TTL;
        }
        else
        {
            DBG_PRINT_I(("TTL of DNS cache: %d\n", gHTTP_DNSCacheTTL));
        }

        /* Get Security mode */
        if (SYSTEMCONFIG_GetIntegerValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_SECURITY_OPTIONS_STR, SYSCONFIG_HTTP_SECURITY_MODE_INT, (uint32_t *)&gHTTP_SecurityMode) !=
                SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_SECURITY_MODE_INT " property in the configuration file, HTTP will use the default value %d\n",HTTP_API_SECURITY_MODE));
            gHTTP_SecurityMode = (int32_t)HTTP_API_SECURITY_MODE;
        }
        else
        {
            DBG_PRINT_I(("Security Mode: %d\n", gHTTP_SecurityMode));
        }

        /* Get Security Tokens */
        token_len = HTTP_SHORT_STRING_SIZE;
        (void)memset(gHTTP_SecurityToken,0,(size_t)token_len);
        if (SYSTEMCONFIG_GetStringValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_SECURITY_OPTIONS_STR, SYSCONFIG_HTTP_SECURITY_TOKEN_STR, &token_len, gHTTP_SecurityToken) !=
                SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_SECURITY_TOKEN_STR " property in the configuration file"));
        }
        else
        {
            DBG_PRINT_I(("Security Token: %s\n", gHTTP_SecurityToken));
        }

        token_len = HTTP_SHORT_STRING_SIZE;
        (void)memset(gHTTP_SecurityTokenValue1,0,(size_t)token_len);
        if (SYSTEMCONFIG_GetStringValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_SECURITY_OPTIONS_STR, SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE1_STR, &token_len, gHTTP_SecurityTokenValue1) !=
                SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE1_STR " property in the configuration file"));
        }
        else
        {
            DBG_PRINT_I(("Security Token Value1: %s\n", gHTTP_SecurityTokenValue1));
        }

        token_len = HTTP_SHORT_STRING_SIZE;
        (void)memset(gHTTP_SecurityTokenValue2,0,(size_t)token_len);
        if (SYSTEMCONFIG_GetStringValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_SECURITY_OPTIONS_STR, SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE2_STR, &token_len, gHTTP_SecurityTokenValue2) !=
                SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE2_STR " property in the configuration file"));
        }
        else
        {
            DBG_PRINT_I(("Security Token Value2: %s\n", gHTTP_SecurityTokenValue2));
        }

        token_len = HTTP_SHORT_STRING_SIZE;
        (void)memset(gHTTP_SecurityTokenValue3,0,(size_t)token_len);
        if (SYSTEMCONFIG_GetStringValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_SECURITY_OPTIONS_STR, SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE3_STR, &token_len, gHTTP_SecurityTokenValue3) !=
                SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE3_STR " property in the configuration file"));
        }
        else
        {
            DBG_PRINT_I(("Security Token Value3: %s\n", gHTTP_SecurityTokenValue3));
        }

        token_len = HTTP_SHORT_STRING_SIZE;
        (void)memset(gHTTP_SecurityTokenValue4,0,(size_t)token_len);
        if (SYSTEMCONFIG_GetStringValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_SECURITY_OPTIONS_STR, SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE4_STR, &token_len, gHTTP_SecurityTokenValue4) !=
                SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_SECURITY_TOKEN_VALUE4_STR " property in the configuration file"));
        }
        else
        {
            DBG_PRINT_I(("Security Token Value4: %s\n", gHTTP_SecurityTokenValue4));
        }

        token_len = HTTP_SHORT_STRING_SIZE;
        (void)memset(gHTTP_AuthSrvUriToken,0,(size_t)token_len);
        if (SYSTEMCONFIG_GetStringValue(sysConfHdl, SYSCONFIG_HTTP_SECTION_SECURITY_OPTIONS_STR, SYSCONFIG_HTTP_AUTH_URI_TOKEN_STR, &token_len, gHTTP_AuthSrvUriToken) !=
                SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_W(("Unable to find " SYSCONFIG_HTTP_AUTH_URI_TOKEN_STR " property in the configuration file"));
        }
        else
        {
            DBG_PRINT_I(("Auth Uri Token: %s\n", gHTTP_AuthSrvUriToken));
        }

        /* Close the configuration file */
        if (SYSTEMCONFIG_CloseFile(sysConfHdl) != SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_E(("Can not close the configuration file named \"%s\" !\n",
                    SYSCONFIG_HTTP_FILENAME));
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_FAILED_INIT);
        }

#ifdef HTTP_CURL_SGW
        if((int32_t)HTTP_API_SECURITY_MODE_CLEAR_SCHEME != gHTTP_SecurityMode)
        {
            DBG_PRINT_F(("Both PDL authentication and Secure Authentication Channel (SAC) are activated!"));
            DBG_PRINT_F(("These two modes are not compatible. Please check your profile and the HTTP config file: SRP_SAC must not be present in the http.cfg if HTTP_CURL_SGW is activated in the profile."));
        }
#endif
    }
#else /* _USE_SYSCONF */

#ifdef CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH
#error "Configuration file must be used, there is no default value for HTTP RP pool"
#endif /* CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH */
    strcpy(httpPoolName, HTTP_DFLT_POOL_NAME);
    httpPoolSize = HTTP_DFLT_POOL_SIZE;
    httpPoolFlags = HTTP_DFLT_POOL_FLAGS;

#endif /* _USE_SYSCONF */


    /*********************************/
    /* Build security Tokens        */
    /*********************************/
    (void)snprintf(gHTTP_SecurityToken1,HTTP_FULL_TOKEN_STRING_SIZE,"%s=%s",gHTTP_SecurityToken,gHTTP_SecurityTokenValue1);
    (void)snprintf(gHTTP_SecurityToken2,HTTP_FULL_TOKEN_STRING_SIZE,"%s=%s",gHTTP_SecurityToken,gHTTP_SecurityTokenValue2);
    (void)snprintf(gHTTP_SecurityToken3,HTTP_FULL_TOKEN_STRING_SIZE,"%s=%s",gHTTP_SecurityToken,gHTTP_SecurityTokenValue3);
    (void)snprintf(gHTTP_SecurityToken4,HTTP_FULL_TOKEN_STRING_SIZE,"%s=%s",gHTTP_SecurityToken,gHTTP_SecurityTokenValue4);

    /*********************************/
    /* Memory Manager Initialization */
    /*********************************/
#ifdef _USE_LIBC_ALLOC
    if ((ret_curl = curl_global_init(CURL_GLOBAL_ALL)) != CURLE_OK)
    {
        DBG_PRINT_E(("Can not initialize the lib !\n"));
        SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
        retStatus = ConvErrorCodeLib2HTTP(ret_curl);
        DBG_RETURN(("HTTP_API_Init"), retStatus);
    }
#else
    {
        /* Use MEMMAN component */
        if (MEMMAN_API_Init() != MEMMAN_API_STATUS_OK)
        {
            DBG_PRINT_E(("Memory manager initialization failed !\n"));
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_FAILED_INIT);
        }

#ifndef _MEMMAN_DFLT_POOL
        /* We use the HTTP private memory pool */

        /* Initialize main pool */
        if ((temp_status = SYSTEMUTIL_THR_CreateMemoryPool(&httpMemmanHandle,
                                            SYSCONFIG_HTTP_FILENAME,
                                            SYSCONFIG_HTTP_POOL_PREFIX,
                                            true))
                                            != MEMMAN_API_STATUS_OK)
        {
            DBG_PRINT_E(("Cannot create memory pool %s status: %d !\n", SYSCONFIG_HTTP_POOL_PREFIX, temp_status));
            (void)MEMMAN_API_Term();
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);

            DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_FAILED_INIT);
        }

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
        memSize = MEMMAN_API_GetMemorySizeP(httpMemmanHandle, MEMMAN_API_MemInfoPoolFreeSize);
#endif /* HTTP_UNIT_TESTS_CHECK_MEMORY */

#ifdef CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH
        /* Initialize special HTTP memory pool for RP */
        if (SYSTEMUTIL_THR_CreateMemoryPool(&httpRpMemmanHandle,
                                            SYSCONFIG_HTTP_FILENAME,
                                            SYSCONFIG_HTTP_RP_POOL_PREFIX,
                                            true)
                                            != MEMMAN_API_STATUS_OK)
        {
            DBG_PRINT_E(("Cannot create memory pool %s ! Check configuration file %s\n", SYSCONFIG_HTTP_RP_POOL_PREFIX, SYSCONFIG_HTTP_FILENAME));
            (void)SYSTEMUTIL_THR_DestroyMemoryPool(httpMemmanHandle);
            httpMemmanHandle = NULL;
            (void)MEMMAN_API_Term();
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_FAILED_INIT);
        }

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
        memSizeRp = MEMMAN_API_GetMemorySizeP(httpRpMemmanHandle, MEMMAN_API_MemInfoPoolFreeSize);
#endif /* HTTP_UNIT_TESTS_CHECK_MEMORY */

#endif /* CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH */

        /* Initialize the libcurl */

        if ((ret_curl = curl_global_init_mem(
 /* Exclude CURL_GLOBAL_ALL (comes from curl.h, open source) from lint checking */
CURL_GLOBAL_ALL,
#ifdef HTTP_MEMMAN_USE_MACRO
HTTP_MEMMAN_Malloc,
HTTP_MEMMAN_Free,
HTTP_MEMMAN_Realloc,
#else /* HTTP_MEMMAN_USE_MACRO */
prvHTTP_MEMMAN_Malloc,
prvHTTP_MEMMAN_Free,
prvHTTP_MEMMAN_Realloc,
#endif /* HTTP_MEMMAN_USE_MACRO */
NDS_HTTP_strdup,
prvHTTP_MEMMAN_Calloc)) != CURLE_OK)
        {
            DBG_PRINT_E(("Can not initialize the lib !\n"));
            (void)SYSTEMUTIL_THR_DestroyMemoryPool(httpMemmanHandle);
            httpMemmanHandle = NULL;
            (void)MEMMAN_API_Term();
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            retStatus = ConvErrorCodeLib2HTTP((uint8_t)ret_curl);
            DBG_RETURN(("HTTP_API_Init"), retStatus);
        }

#else /* #ifndef _MEMMAN_DFLT_POOL */
        /* Initialize the libcurl */
        if ((ret_curl = curl_global_init_mem(CURL_GLOBAL_ALL,
                                             MEMMAN_API_AllocStatic,
                                             MEMMAN_API_FreeStatic,
                                             MEMMAN_API_ReallocStatic,
                                             NDS_HTTP_strdup,
                                             MEMMAN_API_CallocStatic)) != CURLE_OK)
        {
            DBG_PRINT_E(("Can not initialize the lib !\n"));
            (void)SYSTEMUTIL_THR_DestroyMemoryPool(httpMemmanHandle);
            httpMemmanHandle = NULL;
            (void)MEMMAN_API_Term();
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
            retStatus = ConvErrorCodeLib2HTTP(ret_curl);
            DBG_RETURN(("HTTP_API_Init"), retStatus);
        }
#endif /* #ifndef _MEMMAN_DFLT_POOL */
    }
#endif /* #ifdef _USE_LIBC_ALLOC */

    /*****************************/
    /* SYSTEMUTIL Initialization */
    /*****************************/
    /* Create SYSTEMUTIL context for HTTP */
    HTTP_CMN_CreateSUContext();

    /* Initialize SYSTEMUTIL_DLIST library */
    status = SYSTEMUTIL_DLIST_Init();
    if (status != SYSTEMUTIL_STATUS_OK)
    {
        DBG_PRINT_F(("SYSTEMUTIL_DLIST library cannot be initialized, status = %#x\n", status));
#ifndef _MEMMAN_DFLT_POOL
        (void)SYSTEMUTIL_THR_DestroyMemoryPool(httpMemmanHandle);
        httpMemmanHandle = NULL;
#endif
        (void)MEMMAN_API_Term();
        (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
        (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
        (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
        schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
        libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
        httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
        (void)DIAG_LOG_Term();
        (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
        DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_FAILED_INIT);
    }

#ifdef USE_HTTP_SAC
    /* Init SAC */
    status = HTTP_SAC_Init();
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        DBG_PRINT_F(("HTTP_SAC_Init failed: status = %#x\n",status));
        (void)SYSTEMUTIL_DLIST_Term();
#ifndef _MEMMAN_DFLT_POOL
        (void)SYSTEMUTIL_THR_DestroyMemoryPool(httpMemmanHandle);
        httpMemmanHandle = NULL;
#endif
        (void)MEMMAN_API_Term();
        (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
        (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
        (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
        schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
        libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
        httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
        (void)DIAG_LOG_Term();
        (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
        DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_FAILED_INIT);
    }
#endif

    /*  atexit();  TO DO */

    /* Init curl shared data */
    if(gHttp_shared_dns_n_cookie_cache_handle == NULL)
    {
    	gHttp_shared_dns_n_cookie_cache_handle = curl_share_init();

    	if(gHttp_shared_dns_n_cookie_cache_handle != NULL)
        {
            int curl_ret = 0;
    		curl_ret = (int)curl_share_setopt(gHttp_shared_dns_n_cookie_cache_handle, CURLSHOPT_LOCKFUNC, HTTP_SharedDNSCookieCache_Lock);
            if(curl_ret)
            {
                DBG_PRINT_E(("curl_share_setopt (CURLSHOPT_LOCKFUNC) failed, curl_ret = %i", curl_ret));
            }
    		curl_ret = (int)curl_share_setopt(gHttp_shared_dns_n_cookie_cache_handle, CURLSHOPT_UNLOCKFUNC, HTTP_SharedDNSCookieCache_Unlock);
            if(curl_ret)
            {
                DBG_PRINT_E(("curl_share_setopt (CURLSHOPT_UNLOCKFUNC) failed, curl_ret = %i", curl_ret));
            }
    		curl_ret = (int)curl_share_setopt(gHttp_shared_dns_n_cookie_cache_handle, CURLSHOPT_SHARE, CURL_LOCK_DATA_DNS);
            if(curl_ret)
            {
                DBG_PRINT_E(("curl_share_setopt (CURLSHOPT_SHARE) failed, curl_ret = %i", curl_ret));
            }
    		curl_ret = (int)curl_share_setopt(gHttp_shared_dns_n_cookie_cache_handle, CURLSHOPT_SHARE, CURL_LOCK_DATA_COOKIE);
            if(curl_ret)
            {
    			DBG_PRINT_E(("curl_share_setopt (CURLSHOPT_SHARE) failed, curl_ret = %i", curl_ret));
    		}
    		if(curl_ret)
    		{
                (void)curl_share_setopt(gHttp_shared_dns_n_cookie_cache_handle, CURLSHOPT_UNSHARE, CURL_LOCK_DATA_DNS);
                (void)curl_share_cleanup(gHttp_shared_dns_n_cookie_cache_handle);
                gHttp_shared_dns_n_cookie_cache_handle = NULL;
#ifdef USE_HTTP_SAC
                (void)HTTP_SAC_Term();
#endif
                (void)SYSTEMUTIL_DLIST_Term();
#ifndef _MEMMAN_DFLT_POOL
                (void)SYSTEMUTIL_THR_DestroyMemoryPool(httpMemmanHandle);
                httpMemmanHandle = NULL;
#endif
                (void)MEMMAN_API_Term();
                (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
                (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
                (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
                schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
                libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
                httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
                (void)DIAG_LOG_Term();
                (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
                DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_INTERNAL_ERROR);
            }
        }
        else
        {
            DBG_PRINT_F(("DNS Cache shared data cannot be initialized"));
            (void)curl_share_setopt(gHttp_shared_dns_n_cookie_cache_handle, CURLSHOPT_UNSHARE, CURL_LOCK_DATA_DNS);
            (void)curl_share_cleanup(gHttp_shared_dns_n_cookie_cache_handle);
            gHttp_shared_dns_n_cookie_cache_handle = NULL;
#ifdef USE_HTTP_SAC
            (void)HTTP_SAC_Term();
#endif
            (void)SYSTEMUTIL_DLIST_Term();
#ifndef _MEMMAN_DFLT_POOL
            (void)SYSTEMUTIL_THR_DestroyMemoryPool(httpMemmanHandle);
            httpMemmanHandle = NULL;
#endif
            (void)MEMMAN_API_Term();
            (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
            (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
#if (defined _USE_DIAG) && (!defined RELEASE)
            schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
            httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
#endif /* _USE_DIAG && !RELEASE */
            (void)DIAG_LOG_Term();
            (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);
    		DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_FAILED_INIT);
    	}
    }

    /* Library is initialized */
    gHttpIsInitialized++;
    (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);

    DBG_RETURN(("HTTP_API_Init"), HTTP_API_E_OK);
}


SYSTEM_STATUS HTTP_API_Term(void)
{
    SYSTEM_STATUS status = HTTP_API_E_OK;
    SYSTEM_STATUS ret = HTTP_API_E_OK;
    int curl_ret = 0;
    DBG_ENTER(("HTTP_API_Term"));

    (void)SYSTEMUTIL_THR_MutexLock(&gHttpInitMutex);

    if (gHttpIsInitialized <= 0)
    {
        DBG_PRINT_E(("Too many calls to HTTP_API_Term"));
    }
    else if (gHttpIsInitialized == 1)
    {
        /* Free default headers */
        if (gHTTP_defaultHeaders != NULL)
        {
            uint32_t loopCount = 0U;
            while ( (gHTTP_defaultHeaders[loopCount] != NULL) && (loopCount < gHTTP_defaultHeadersNumber) )
            {
                prvHTTP_MEMMAN_Free(gHTTP_defaultHeaders[loopCount]);
                loopCount++;
            }
            prvHTTP_MEMMAN_Free(gHTTP_defaultHeaders);
            gHTTP_defaultHeaders = NULL;
            gHTTP_defaultHeadersNumber = 0U;
        }

#ifdef USE_HTTP_SAC
        /* Term SAC */
        status = HTTP_SAC_Term();
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DBG_PRINT_E(("HTTP_SAC_Term failed, status = %#x\n", status));
            ret = HTTP_API_E_INTERNAL_ERROR;
        }
#endif

#ifdef CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH
        /* Destroy thread for Return Path asynchronous requests */
        status = HTTP_RP_PerformThreadDestroy();
        if (status != HTTP_API_E_OK)
        {
            DBG_PRINT_E(("Perform thread cannot be destroyed, status = %#x\n", status));
            ret = HTTP_API_E_INTERNAL_ERROR;
        }

#endif /* CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH */

        /* Destroy SU client handle and context */
        HTTP_CMN_DestroySUContext();

        /* Terminate SYSTEMUTIL_DLIST interface */
        status = SYSTEMUTIL_DLIST_Term();
        if (status != SYSTEMUTIL_STATUS_OK)
        {
            DBG_PRINT_F(("SYSTEMUTIL_DLIST library cannot be terminated, status = %#x\n", status));
            ret = HTTP_API_E_INTERNAL_ERROR;
        }

        /* Unshare DNS data */
        curl_ret = (int)curl_share_setopt(gHttp_shared_dns_n_cookie_cache_handle, CURLSHOPT_UNSHARE, CURL_LOCK_DATA_DNS);
        if(curl_ret)
        {
        	DBG_PRINT_W(("curl_share_setopt (CURLSHOPT_UNSHARE, CURL_LOCK_DATA_DNS) failed, curl_ret = %i", curl_ret));
        }

        /* cleanup shared DNS data */
        curl_ret = (int)curl_share_cleanup(gHttp_shared_dns_n_cookie_cache_handle);
        if(curl_ret != 0)
        {
        	DBG_PRINT_W(("curl_share_cleanup failed. gHttp_shared_dns_n_cookie_cache_handle = %p, curl_ret = %i", gHttp_shared_dns_n_cookie_cache_handle, curl_ret));
        	/* It is not critical, it should be warning*/
        	/*ret = HTTP_API_E_INTERNAL_ERROR;*/
        }
        gHttp_shared_dns_n_cookie_cache_handle = NULL;

        /* Global cleanup of the libcurl */
        curl_global_cleanup();

#ifndef _USE_LIBC_ALLOC
#ifndef _MEMMAN_DFLT_POOL

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
        /* Check there is no memory leak */
        if (memSize != MEMMAN_API_GetMemorySizeP(httpMemmanHandle, MEMMAN_API_MemInfoPoolFreeSize))
        {
            DBG_PRINT_E(("Memory leaks in pool %s !", SYSCONFIG_HTTP_POOL_PREFIX));
            status = MEMMAN_API_CheckMemoryP(httpMemmanHandle, (int32_t)(MEMMAN_API_MEMSTATUS_USED));
            if (SYSTEM_STATUS_IS_OK(status))
            {
                DBG_PRINT_E(("MEMMAN_API_CheckMemoryP ERROR %#x", status));
            }
            ret = HTTP_API_E_INTERNAL_ERROR;
        }
#endif /* HTTP_UNIT_TESTS_CHECK_MEMORY */

        if (SYSTEMUTIL_THR_DestroyMemoryPool(httpMemmanHandle) != MEMMAN_API_STATUS_OK)
        {
            DBG_PRINT_E(("Cannot destroy pool %s\n", SYSCONFIG_HTTP_POOL_PREFIX));
            ret = HTTP_API_E_INTERNAL_ERROR;
        }
        httpMemmanHandle = NULL;

#ifdef CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH

#ifdef HTTP_UNIT_TESTS_CHECK_MEMORY
        /* Check there is no memory leak */
        if (memSizeRp != MEMMAN_API_GetMemorySizeP(httpRpMemmanHandle, MEMMAN_API_MemInfoPoolFreeSize))
        {
            DBG_PRINT_E(("Memory leaks in pool %s !", SYSCONFIG_HTTP_RP_POOL_PREFIX));
            status = MEMMAN_API_CheckMemoryP(httpRpMemmanHandle, (int32_t)(MEMMAN_API_MEMSTATUS_USED));
            if (SYSTEM_STATUS_IS_OK(status))
            {
                DBG_PRINT_E(("MEMMAN_API_CheckMemoryP ERROR %#x", status));
            }
            ret = HTTP_API_E_INTERNAL_ERROR;
        }
        httpRpMemmanHandle = NULL;
#endif /* HTTP_UNIT_TESTS_CHECK_MEMORY */


        if (SYSTEMUTIL_THR_DestroyMemoryPool(httpRpMemmanHandle) != SYSTEMUTIL_STATUS_OK)
        {
            DBG_PRINT_E(("Cannot destroy pool %s\n", SYSCONFIG_HTTP_RP_POOL_PREFIX));
            ret = HTTP_API_E_INTERNAL_ERROR;
        }
        httpRpMemmanHandle = NULL;
#endif /* CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH */

        /* Terminate SYSTEMUTIL_THR, MEMMAN_API and SYSTEMCONFIG interfaces - this must be done after
           SYSTEMUTIL_THR_DestroyMemoryPool() */

        status = SYSTEMUTIL_THR_Term();
        if (status != SYSTEMUTIL_STATUS_OK)
        {
            DBG_PRINT_F(("SYSTEMUTIL_THR library cannot be terminated, status = %#x\n", status));
            ret = HTTP_API_E_INTERNAL_ERROR;
        }

#ifdef _USE_SYSCONF
        if (SYSTEMCONFIG_Term() != SYSTEMCONFIG_STATUS_OK)
        {
            DBG_PRINT_E(("Cannot terminate SYSTEMCONFIG\n"));
            ret = HTTP_API_E_INTERNAL_ERROR;
        }
#endif /* _USE_SYSCONF */

        if (MEMMAN_API_Term() != MEMMAN_API_STATUS_OK)
        {
            DBG_PRINT_E(("Memory manager cannot be terminated\n"));
            ret = HTTP_API_E_INTERNAL_ERROR;
        }

#endif /* #ifndef _USE_LIBC_ALLOC */
#endif /* #ifndef _MEMMAN_DFLT_POOL */

#if (defined _USE_DIAG) && (!defined RELEASE)
        /* Unregister the from DIAG component */
        (void)DIAG_LOG_UnregisterTraceSegment(schedulerDiagHandlerId);
        (void)DIAG_LOG_UnregisterTraceSegment(libcurlDiagHandlerId);
        (void)DIAG_LOG_UnregisterTraceSegment(httpDiagHandlerId);
        schedulerDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
        libcurlDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
        httpDiagHandlerId = DIAG_LOG_INVALID_SEGMENTID;
        /* DIAG_Terminate(); */
        (void)DIAG_LOG_Term();
#endif /* _USE_DIAG && !RELEASE */
        gHttpIsInitialized--;
    }
    else
    {
        /* gHttpIsInitialized > 1 so decrease the counter */
        gHttpIsInitialized--;
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);

    DBG_RETURN(("HTTP_API_Term"), ret);
}



HTTP_API_Handle_t *HTTP_API_SessionCreate(void)
{
    HTTP_API_Handle_t *handle;

    DBG_ENTER(("HTTP_API_SessionCreate"));

    handle = (HTTP_API_Handle_t *) curl_easy_init();

    HTTP_MutexCreate(handle);

    /* Session should use shared DNS cache */
    /* This option should be set to NULL in HTTP_API_SessionDestroy and when Download is finished/canceled/interrupted/failed */
    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_SHARE, gHttp_shared_dns_n_cookie_cache_handle )) != HTTP_API_E_OK)
    {
    	DBG_PRINT_W(("Cannot set Shared DNS cache.\n"));
    }

    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_DNS_CACHE_TIMEOUT, gHTTP_DNSCacheTTL )) != HTTP_API_E_OK)
    {
        DBG_PRINT_W(("Cannot set the TTL of the DNS cache. Default value in libcurl is 60s.\n"));
    }

    /* Init the var security_mode in curl_http_session_ext struct in curl */
    if (!SYSTEM_STATUS_IS_OK(HTTP_SetSecurityMode(handle,
                                                  (uint32_t)gHTTP_SecurityMode)))
    {
       DBG_PRINT_W(("Cannot set the Security mode.\n"));
    }
    else if (!SYSTEM_STATUS_IS_OK(HTTP_SetFlag_IsSacSessionValid(handle,
                                                                 false)))
    {
       DBG_PRINT_W(("Cannot set the Security mode.\n"));
    }
    else
    {
       /* misra */
    }

#ifdef HTTP_CURL_SGW
    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_COOKIEFILE, "" )) != HTTP_API_E_OK)
    {
        DBG_PRINT_W(("Cannot set the the cookie file option.\n"));
    }

    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_COOKIEJAR, "/temp/http_cookies.txt" )) != HTTP_API_E_OK)
    {
        DBG_PRINT_W(("Cannot set the the cookie jar option.\n"));
    }
    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_COOKIEFILE, "/temp/http_cookies.txt" )) != HTTP_API_E_OK)
    {
        DBG_PRINT_W(("Cannot set the the cookie file option.\n"));
    }

    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_HTTPAUTH, CURLAUTH_ANY )) != HTTP_API_E_OK)
    {
        DBG_PRINT_W(("Cannot set the AUTHENTICATION option.\n"));
    }
#endif


#ifdef HTTP_ENABLE_LIBCURL_LOGS
    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_VERBOSE, 1 )) != HTTP_API_E_OK)
    {
        DBG_PRINT_W(("Cannot set the verbose option.\n"));
    }

    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_DEBUGFUNCTION, debugFunction )) != HTTP_API_E_OK)
    {
        DBG_PRINT_W(("Cannot set the debug function.\n"));
    }
#endif /* HTTP_ENABLE_LIBCURL_LOGS */

    /* Set user-agent from http config file */
    if(*gHttp_DefaultUserAgent != '\0')
    {
        if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_USERAGENT, gHttp_DefaultUserAgent )) != HTTP_API_E_OK)
        {
            DBG_PRINT_W(("Cannot set the default useragent.\n"));
        }
    }

    DBG_RETURN(("HTTP_API_SessionCreate"), handle);
}


void HTTP_API_SessionDestroy(HTTP_API_Handle_t * handle)
{
    SYSTEM_STATUS status;
    HTTP_Default_Headers_Info_t *defaultHeadersInfo;

    DBG_ENTER(("HTTP_API_SessionDestroy"));
    DBG_PRINT_PARAMS((" - handle = 0x%x", handle));

    if (!handle)
    {
        DBG_VOID_RETURN(("HTTP_API_SessionDestroy"));
    }

    HTTP_MutexTrylock(handle, status);
    HTTP_ReturnVoidIfLocked("HTTP_API_SessionDestroy", status);

    /* Clean structure related to default headers */
    defaultHeadersInfo = HTTP_DefaultHeadersInfoGet(handle);
    if (NULL != defaultHeadersInfo)
    {
        if (NULL != defaultHeadersInfo->hdrArray)
        {
            prvHTTP_MEMMAN_Free(defaultHeadersInfo->hdrArray);
        }
        prvHTTP_MEMMAN_Free(defaultHeadersInfo);
    }
    HTTP_MutexUnlock(handle);

    HTTP_MutexDestroy(handle);

    /* Session should use shared DNS cache */
    /* This option should be set to NULL in HTTP_API_SessionDestroy */
    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_SHARE, NULL)) != HTTP_API_E_OK)
    {
    	DBG_PRINT_W(("Cannot unset Shared DNS and cookie cache.\n"));
    }

    curl_easy_cleanup((CURL *) handle);

    DBG_VOID_RETURN(("HTTP_API_SessionDestroy"));
}


void HTTP_API_Reset(HTTP_API_Handle_t * handle)
{
    SYSTEM_STATUS status;
    HTTP_Default_Headers_Info_t *defaultHeadersInfo = NULL;

    DBG_ENTER(("HTTP_API_Reset"));
    DBG_PRINT_PARAMS((" - handle = 0x%x", handle));

    if (!handle)
    {
        DBG_VOID_RETURN(("HTTP_API_Reset"));
    }

    HTTP_MutexTrylock(handle, status);
    HTTP_ReturnVoidIfLocked("HTTP_API_Reset", status);

    /* Clean structure related to default headers */
    defaultHeadersInfo = HTTP_DefaultHeadersInfoGet(handle);
    if (NULL != defaultHeadersInfo)
    {
        if (NULL != defaultHeadersInfo->hdrArray)
        {
            prvHTTP_MEMMAN_Free(defaultHeadersInfo->hdrArray);
        }
        prvHTTP_MEMMAN_Free(defaultHeadersInfo);
    }
    HTTP_MutexUnlock(handle);

    HTTP_MutexDestroy(handle);

    curl_easy_reset((CURL *) handle);

    HTTP_MutexCreate(handle);

    HTTP_MutexTrylock(handle, status);
    HTTP_ReturnVoidIfLocked("HTTP_API_Reset", status);

    /* Session should use shared DNS cache */
    /* This option should be set to NULL in HTTP_API_SessionDestroy */
    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_SHARE, gHttp_shared_dns_n_cookie_cache_handle )) != HTTP_API_E_OK)
    {
    	DBG_PRINT_W(("Cannot set Shared DNS cache.\n"));
    }

    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_DNS_CACHE_TIMEOUT, gHTTP_DNSCacheTTL )) != HTTP_API_E_OK)
    {
        DBG_PRINT_W(("Cannot set the TTL of the DNS cache. Default value in libcurl is 60s.\n"));
    }

    /* Reset the var security_mode in Curl_http_session_ext struct in curl */
    if (!SYSTEM_STATUS_IS_OK(HTTP_SetSecurityMode(handle,
                                                  (uint32_t)gHTTP_SecurityMode)))
    {
       DBG_PRINT_W(("Cannot set the Security mode.\n"));
    }
    else if (!SYSTEM_STATUS_IS_OK(HTTP_SetFlag_IsSacSessionValid(handle,
                                                                 false)))
    {
       DBG_PRINT_W(("Cannot set the Security mode.\n"));
    }
    else
    {
       /* misra */
    }

#ifdef HTTP_CURL_SGW
    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_COOKIEFILE, "" )) != HTTP_API_E_OK)
    {
        DBG_PRINT_W(("Cannot set the the cookie file option.\n"));
    }
#endif

#ifdef HTTP_ENABLE_LIBCURL_LOGS
    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_VERBOSE, 1 )) != HTTP_API_E_OK)
    {
        DBG_PRINT_W(("Cannot set the verbose option.\n"));
    }

    if ( ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)handle, CURLOPT_DEBUGFUNCTION, debugFunction )) != HTTP_API_E_OK)
    {
        DBG_PRINT_W(("Cannot set the debug function.\n"));
    }
#endif /* HTTP_ENABLE_LIBCURL_LOGS */

    HTTP_MutexUnlock(handle);

    DBG_VOID_RETURN(("HTTP_API_Reset"));
}


char *HTTP_API_Escape(const char *url, int length)
{
    char *string;

    DBG_ENTER(("HTTP_API_Escape"));
    DBG_PRINT_PARAMS((" - url    = %s", url));
    DBG_PRINT_PARAMS((" - length = %d", length));

    if (!url)
    {
        DBG_RETURN(("HTTP_API_Escape"), (NULL));
    }

    string = curl_escape(url, length);
    DBG_RETURN(("HTTP_API_Escape"), string);
}


char *HTTP_API_Unescape(const char *url, int length)
{
    char *string;

    DBG_ENTER(("HTTP_API_Unescape"));
    DBG_PRINT_PARAMS((" - url    = %s", url));
    DBG_PRINT_PARAMS((" - length = %d", length));

    if (!url)
    {
        DBG_RETURN(("HTTP_API_Unescape"), (NULL));
    }

    string = curl_unescape(url, length);
    DBG_RETURN(("HTTP_API_Unescape"), string);
}


void HTTP_API_Free(char *ptr)
{
    DBG_ENTER(("HTTP_API_Free"));
    DBG_PRINT_PARAMS((" - ptr = 0x%x", ptr));

    if (!ptr)
    {
        DBG_VOID_RETURN(("HTTP_API_Free"));
    }

    curl_free(ptr);

    DBG_VOID_RETURN(("HTTP_API_Free"));
}


time_t HTTP_API_GetDate(const char *dateString, const time_t * tnow)
{
    time_t retTime;

    DBG_ENTER(("HTTP_API_GetDate"));
    DBG_PRINT_PARAMS((" - dateString = %s", dateString));
    DBG_PRINT_PARAMS((" - tnow       = %d", tnow));

    if (dateString == NULL)
    {
        DBG_RETURN(("HTTP_API_GetDate"), ((time_t) (-1)));
    }

    retTime = curl_getdate(dateString, tnow);
    DBG_RETURN(("HTTP_API_GetDate"), retTime);
}


const char *HTTP_API_Strerror(SYSTEM_STATUS errorNum)
{
    const char *string;

    DBG_ENTER(("HTTP_API_Strerror"));
    DBG_PRINT_PARAMS((" - errorNum = %d", errorNum));

    if ((errorNum >= HTTP_API_E_OK) && (errorNum < HTTP_API_E_LastValue))
    {
        string = (const char *) curl_easy_strerror((CURLcode)ConvErrorCodeHTTP2Lib((uint32_t)errorNum));
        DBG_RETURN(("HTTP_API_Strerror"), string);
    }
    else
    {
        DBG_RETURN(("HTTP_API_Strerror"), ("unknwon error"));
    }
}


HTTP_API_Slist_t *HTTP_API_SlistAppend(struct HTTP_API_Slist *list, const char *string)
{
    struct HTTP_API_Slist *slist;

    DBG_ENTER(("HTTP_API_SlistAppend"));
    DBG_PRINT_PARAMS((" - list   = 0x%x", list));
    DBG_PRINT_PARAMS((" - string = %s", string));

    if (string == NULL)
    {
        DBG_RETURN(("HTTP_API_SlistAppend"), (list));
    }

    /* The additional (void *) casts avoid MISRA warning */
    slist = (struct HTTP_API_Slist *) (void *) curl_slist_append((struct curl_slist *) (void *) list, string);
    DBG_RETURN(("HTTP_API_SlistAppend"), slist);
}


void HTTP_API_SlistFreeAll(struct HTTP_API_Slist *list)
{
    DBG_ENTER(("HTTP_API_SlistFreeAll"));
    DBG_PRINT_PARAMS((" - list   = 0x%x", list));

    if (list)
    {
        /* The additional (void *) casts avoid MISRA warning */
        curl_slist_free_all((struct curl_slist *) (void *) list);
    }

    DBG_VOID_RETURN(("HTTP_API_SlistFreeAll"));
}

SYSTEM_STATUS HTTP_API_Perform(HTTP_API_Handle_t * handle)
{
    SYSTEM_STATUS status;
    SYSTEM_STATUS l_ret;
#ifdef USE_HTTP_SAC
    SYSTEM_STATUS l_int_status;
#endif

    DBG_ENTER(("HTTP_API_Perform"));
    DBG_PRINT_PARAMS((" - handle = 0x%x", handle));

    if (!handle)
    {
        status = ConvErrorCodeLib2HTTP((uint8_t)CURLE_BAD_FUNCTION_ARGUMENT);
        DBG_RETURN(("HTTP_API_Perform"), status);
    }

    if(!HTTP_IsInitialized())
    {
       DBG_PRINT_E(("Perform called while HTTP is not initialized\n"));
       status = HTTP_API_E_FAILED_INIT;
       DBG_RETURN(("HTTP_API_Perform"), status);
    }

    HTTP_MutexTrylock(handle, status);
    HTTP_ReturnIfLocked("HTTP_API_Perform", status);

#ifdef USE_HTTP_SAC
    if(!SYSTEM_STATUS_IS_OK((l_int_status = HTTP_SAC_SYNC_TransferPreProcessing(handle))))
    {
        DBG_PRINT_E(("SAC Session is no more valid, dont start this download"));
        status = l_int_status;
    }
    else
    {
#endif
        /* Add default headers to the custom header list */
        HTTP_DefaultHeadersAppend(handle);

        status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_perform((CURL *) handle) );

        /* Remove default headers from the custom header list, otherwise there will be a problem when
       the client calls HTTP_API_SlistFreeAll on the custom header list */
        l_ret = HTTP_DefaultHeadersRemove(handle);

#ifdef USE_HTTP_SAC
        if(!SYSTEM_STATUS_IS_OK((l_int_status = HTTP_SAC_SYNC_TransferPostProcessing(handle))))
        {
            DBG_PRINT_E(("HTTP_SAC_SYNC_TransferPostProcessing failed, status : %#x", l_int_status));
            status = l_int_status;
        }
#endif
        if(!SYSTEM_STATUS_IS_OK(l_ret))
        {
            status = l_ret;
        }
#ifdef USE_HTTP_SAC
    }
#endif

    HTTP_MutexUnlock(handle);

    DBG_RETURN(("HTTP_API_Perform"), status);
}


/* Exclude function with variable number of arguments (due to open source) from lint checking */
SYSTEM_STATUS HTTP_API_Setopt(HTTP_API_Handle_t * handle, HTTP_API_Option_t option, ...)
{
    va_list arg;
    struct SessionHandle *data = handle;
    SYSTEM_STATUS status = HTTP_API_E_OK;
    int delete_arg = 0;

    DBG_ENTER(("HTTP_API_Setopt"));
    DBG_PRINT_PARAMS((" - handle = 0x%x", handle));
    DBG_PRINT_PARAMS((" - option = %d", option));

    if (!handle)
    {
        status = ConvErrorCodeLib2HTTP((uint8_t)CURLE_BAD_FUNCTION_ARGUMENT);
        DBG_RETURN(("HTTP_API_Setopt"), status);
    }

    if((option != HTTP_API_OPT_DOWNLOAD_BUFFER)
            || (option == HTTP_API_OPT_DOWNLOAD_BUFFERSIZE))
    {
        HTTP_MutexTrylock(handle, status);
        HTTP_ReturnIfLocked("HTTP_API_Setopt", status);
    }

    va_start(arg, option);

    switch(option)
    {
       case HTTP_API_OPT_TCP_KEEPALIVE:
       {
          bool tcpkeepalive = false;
          tcpkeepalive = (bool)(((int)va_arg(arg, int))?true:false);

          DBG_PRINT_I(("Set tcpkeepalive = %d", tcpkeepalive));
          if(!SYSTEM_STATUS_IS_OK(status = HTTP_Set_Tcpkeepalive(data,
                                                                 tcpkeepalive)))
          {
             DBG_PRINT_W(("Cannot set tcpkeepalive.\n"));
          }

          break;
       }
       case HTTP_API_OPT_DOWNLOAD_BUFFER:
       {
          char * dl_buffer = NULL;
          dl_buffer = va_arg(arg, char *);

          DBG_PRINT_I(("Set dl buffer pointer = %p", dl_buffer));

          if(!SYSTEM_STATUS_IS_OK(status = HTTP_Set_Dl_Buffer(data,
                                                              dl_buffer)))
          {
             DBG_PRINT_W(("Cannot set the dl buffer pointer.\n"));
          }

          /* Reset the trigger write cb now flag : This functionality can be used only with download buffer option */
          if(!SYSTEM_STATUS_IS_OK(status = HTTP_Set_Is_WriteCb_Triggered_Flag(data,
                                                                              0)))
          {
             DBG_PRINT_W(("Cannot reset the trigger write cb now flag.\n"));
          }

          break;
       }
       case HTTP_API_OPT_DOWNLOAD_BUFFERSIZE:
       {
          long dl_buffersize = 0;
          dl_buffersize = va_arg(arg, long);

          DBG_PRINT_I(("Set dl buffersize = %d", dl_buffersize));

          if(!SYSTEM_STATUS_IS_OK(status = HTTP_Set_Dl_BufferSize(data,
                                                                  dl_buffersize)))
          {
             DBG_PRINT_W(("Cannot set the dl buffer size.\n"));
          }

          break;
       }
       case HTTP_API_OPT_BODY_BUFFER:
       {
          char * body_buffer = NULL;
          body_buffer = va_arg(arg, char *);

          DBG_PRINT_I(("Set body buffer pointer = %p", body_buffer));

          (void)HTTP_Set_Body_Buffer(data, body_buffer);
          status = HTTP_API_E_OK;

          break;
       }
       case HTTP_API_OPT_BODY_BUFFER_SIZE:
       {
          size_t body_buffer_size = 0U;
          body_buffer_size = va_arg(arg, size_t);

          DBG_PRINT_I(("Set body buffer_size = %u", body_buffer_size));

          (void)HTTP_Set_Body_Buffer_Size(data, body_buffer_size);
          status = HTTP_API_E_OK;

          break;
       }
       case HTTP_API_OPT_RANGE:
       {
          char * range = NULL;
          range = va_arg(arg, char *);

          DBG_PRINT_I(("Set range = %s", range));

#ifndef HTTP_CURL_SGW
          status = HTTP_Process_Range_Option(handle,range);
          if(HTTP_API_E_OK != status)
          {
             DBG_PRINT_I(("status = %#x", status));
             goto end;
          }
#endif

          status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data, CURLOPT_RANGE, range ) );

          break;
       }
       case HTTP_API_OPT_HTTPHEADER:
       {
          status = ConvErrorCodeLib2HTTP( (uint8_t)Curl_setopt((CURL *)data, (CURLoption)ConvOptionId((uint8_t)option), arg) );

          /* Remove possible duplicate headers in default headers list */
          if(HTTP_API_E_OK == status)
          {
             HTTP_DefaultHeadersListMake(handle);
          }
          break;
       }
       case HTTP_API_OPT_DELETE:
       {
          delete_arg = va_arg(arg, int);

          (void)ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data, CURLOPT_HTTPGET, 1) ); /* Enable GET first in order to update necessary fields in libcurl. */

          if(delete_arg == 0)
          {
             status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data, CURLOPT_CUSTOMREQUEST, NULL ) );
          }
          else
          {
             status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data, CURLOPT_CUSTOMREQUEST, "DELETE" ) );
          }
          break;
       }
       case HTTP_API_OPT_MAXFILESIZE:
       {
          long maxfilesize = 0;
          maxfilesize = (long)va_arg(arg, long);

          DBG_PRINT_I(("Set maxfilesize = %ld", maxfilesize));

          if(!SYSTEM_STATUS_IS_OK(status = HTTP_Set_Maxfilesize_ClientValue(data,
                                                                            (curl_off_t)maxfilesize)))
          {
             DBG_PRINT_W(("Cannot set the maxfilesize value.\n"));
             goto end;
          }

          status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data, CURLOPT_MAXFILESIZE, maxfilesize ) );

          break;
       }
       case HTTP_API_OPT_MAXFILESIZE_LARGE:
       {
          curl_off_t maxfilesizelarge = 0;
          maxfilesizelarge = va_arg(arg, curl_off_t);

          DBG_PRINT_I(("Set maxfilesizelarge = %ld", maxfilesizelarge));

          if(!SYSTEM_STATUS_IS_OK(status = HTTP_Set_Maxfilesize_ClientValue(data,
                                                                            maxfilesizelarge)))
          {
             DBG_PRINT_W(("Cannot set the maxfilesize value.\n"));
             goto end;
          }

          status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data, CURLOPT_MAXFILESIZE_LARGE, maxfilesizelarge ) );

          break;
       }
       case HTTP_API_OPT_SECURITY_MODE:
       {
          HTTP_API_SECURITY_MODE_t l_securityMode = HTTP_API_SECURITY_MODE_NONE;
          l_securityMode = (HTTP_API_SECURITY_MODE_t)(va_arg(arg, uint32_t));

          DBG_PRINT_I(("Set security_mode = %u", l_securityMode));

          if (!SYSTEM_STATUS_IS_OK(status = HTTP_SetSecurityMode(handle,
                                                                 (uint32_t)l_securityMode)))
          {
             DBG_PRINT_W(("Cannot set the Security mode.\n"));
          }
          else if (!SYSTEM_STATUS_IS_OK(status = HTTP_SetFlag_IsSacSessionValid(handle,
                                                                                false)))
          {
             DBG_PRINT_W(("Cannot set the session flag value.\n"));
          }
          else
          {
             /* For SRP SCHEME, there are other options to set */
             if(l_securityMode == HTTP_API_SECURITY_MODE_DIGEST_SRP_SCHEME)
             {
                if (HTTP_API_E_OK != (status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data, (CURLoption)ConvOptionId((uint8_t)HTTP_API_OPT_HTTPAUTH), HTTP_API_AUTH_NDS_DIGEST) )))
                {
                   DBG_PRINT_I(("Failure when setting option HTTP_API_OPT_HTTPAUTH, status = %#x", status));
                }
                else if (HTTP_API_E_OK != (status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data, (CURLoption)ConvOptionId((uint8_t)HTTP_API_OPT_COOKIEFILE), "") )))
                {
                   DBG_PRINT_I(("Failure when setting option HTTP_API_OPT_COOKIEFILE, status = %#x", status));
                }
                else if (HTTP_API_E_OK != (status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data, (CURLoption)ConvOptionId((uint8_t)HTTP_API_OPT_FOLLOWLOCATION), 1) )))
                {
                   DBG_PRINT_I(("Failure when setting option HTTP_API_OPT_FOLLOWLOCATION, status = %#x", status));
                }
                else
                {
                   DBG_PRINT_I(("HTTP_API_OPT_SECURITY_MODE option set to HTTP_API_SECURITY_MODE_DIGEST_SRP_SCHEME"));
                }
             }
          }
          break;
       }
       case HTTP_API_OPT_MAX_RECV_SPEED_LARGE:
       {
          curl_off_t maxrecvspeedlarge = 0;
          maxrecvspeedlarge = va_arg(arg, curl_off_t);

          DBG_PRINT_I(("Set Maximum Receive Speed = %ld", maxrecvspeedlarge));

          status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data,  CURLOPT_MAX_RECV_SPEED_LARGE, maxrecvspeedlarge ) );

          break;
       }
#ifdef HTTP_CURL_URL_SPACE_HANDLING
       case HTTP_API_OPT_URL:
       {
           char * dest_url = '\0';
           char * url = va_arg(arg, char *);
           DBG_PRINT_I(("Set url pointer = %s", url));
           if(url){
               dest_url =  (char *)prvHTTP_MEMMAN_Malloc(HTTP_MAX_URL_SIZE);
               char *buf = dest_url;
               if(dest_url){
                    while('\0' != *url){
                        /*Replace the space with "%20"*/
                        if (' ' == *url){
                           strncpy((char *)buf, "%20", 3);
                           buf += 3;
                        }
                        else {
                           *buf++ = *url;
                        }
                        url++;
                    }
                    *buf = '\0';
                    DBG_PRINT_I(("Set dest_url = %s", dest_url));
               }
           }
           status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data, CURLOPT_URL, dest_url) );
           if(dest_url){
              prvHTTP_MEMMAN_Free(dest_url);
           }
           break;
       }
#endif
       default:
          status = ConvErrorCodeLib2HTTP( (uint8_t)Curl_setopt((CURL *)data, (CURLoption)ConvOptionId((uint8_t)option), arg) );
          break;
    }

end:
    va_end(arg);

    /* Due to the setting Custom request which override all other method that could be set*/
    /*
     * GET, POST, HEAD, PUT.
     */
    if((HTTP_API_OPT_HTTPGET == option)
            || (HTTP_API_OPT_POST == option)
            || (HTTP_API_OPT_NOBODY == option)
            || (HTTP_API_OPT_UPLOAD == option))
    {
        /* reset custom request to NULL */
        status = ConvErrorCodeLib2HTTP( (uint8_t)curl_easy_setopt((CURL *)data, CURLOPT_CUSTOMREQUEST, NULL ) );
    }

    if((option != HTTP_API_OPT_DOWNLOAD_BUFFER)
            || (option == HTTP_API_OPT_DOWNLOAD_BUFFERSIZE))
    {
        HTTP_MutexUnlock(handle);
    }
    DBG_RETURN(("HTTP_API_Setopt"), status);
}

/* Exclude function with variable number of arguments (due to open source) from lint checking */
SYSTEM_STATUS HTTP_API_GetInfo(HTTP_API_Handle_t * handle, HTTP_API_Info_t info, ...)
{
    va_list arg;
    void *paramp;
    struct SessionHandle *data = (struct SessionHandle *)handle;
    SYSTEM_STATUS status;

    DBG_ENTER(("HTTP_API_GetInfo"));
    DBG_PRINT_PARAMS((" - handle = 0x%x", handle));
    DBG_PRINT_PARAMS((" - info   = %d", info));

    if (!handle)
    {
        status = ConvErrorCodeLib2HTTP((uint8_t)CURLE_BAD_FUNCTION_ARGUMENT);
        DBG_RETURN(("HTTP_API_GetInfo"), status);
    }

    /* HTTP_MutexTrylock(handle, status); */ /* Since WP1714 it is allowed to call HTTP_API_GetInfo from the CB functions */
    /* HTTP_ReturnIfLocked("HTTP_API_GetInfo", status); */

    va_start(arg, info);

    paramp = va_arg(arg, void *);

    va_end(arg);

    status = ConvErrorCodeLib2HTTP( (uint8_t)Curl_getinfo(data, (CURLINFO)ConvInfoId((uint8_t)info), paramp) );

    /* HTTP_MutexUnlock(handle); */ /* Since WP1714 it is allowed to call HTTP_API_GetInfo from the CB functions */

    DBG_RETURN(("HTTP_API_GetInfo"), status);
}


SYSTEM_STATUS HTTP_API_DefaultHeadersSet(HTTP_API_Handle_t * handle)
{
    uint32_t loopCount;
    HTTP_Default_Headers_Info_t *defaultHeadersInfo = NULL;
    SYSTEM_STATUS status = HTTP_API_E_OK;
    SYSTEM_STATUS l_ret;

    DBG_ENTER(("HTTP_API_DefaultHeadersSet"));


    /* Check the handle before starting the process */
    if (NULL == handle)
    {
        DBG_PRINT_E(("Invalid handle"));
        DBG_RETURN(("HTTP_API_DefaultHeadersSet"), HTTP_API_E_INTERNAL_ERROR);
    }

    HTTP_MutexTrylock(handle, l_ret);
    HTTP_ReturnIfLocked("HTTP_API_DefaultHeadersSet", l_ret);

    /* Read default headers from configuration file, if necessary */
    /* Protect the global variables for headers with mutex. Re-use initialization mutex */
    (void)SYSTEMUTIL_THR_MutexLock(&gHttpInitMutex);
    if (NULL == gHTTP_defaultHeaders)
    {
        status = HTTP_DefaultHeadersReadFromConfigFile();
        if (!SYSTEM_STATUS_IS_OK(status))
        {
            DBG_PRINT_E(("Cannot read default headers from config file"));
        }
    }
    (void)SYSTEMUTIL_THR_MutexUnlock(&gHttpInitMutex);

    /* Allocate structure for default headers info, if not already done */
    if (SYSTEM_STATUS_IS_OK(status))
    {
        defaultHeadersInfo = HTTP_DefaultHeadersInfoGet(handle);
        if (NULL == defaultHeadersInfo)
        {
            defaultHeadersInfo = (HTTP_Default_Headers_Info_t *) prvHTTP_MEMMAN_Malloc(sizeof (*defaultHeadersInfo));
            if (NULL == defaultHeadersInfo)
            {
                DBG_PRINT_E(("Not enough memory to allocate default headers info"));
                status = HTTP_API_E_OUT_OF_MEMORY;
            }
            else
            {
                /*  Allocate default headers list, in array for memory efficiency */
                defaultHeadersInfo->hdrArray =
                        (HTTP_API_Slist_t *) prvHTTP_MEMMAN_Malloc( (size_t) (gHTTP_defaultHeadersNumber * sizeof (HTTP_API_Slist_t)) );
                if (NULL == defaultHeadersInfo->hdrArray)
                {
                    DBG_PRINT_E(("Not enough memory to allocate header list"));
                    status = HTTP_API_E_OUT_OF_MEMORY;
                }
                else
                {
                    memset(defaultHeadersInfo->hdrArray, 0,
                           (size_t) (gHTTP_defaultHeadersNumber * sizeof (HTTP_API_Slist_t)));

                    /* "Fill" the list with addresses of the default headers */
                    for (loopCount = 0U ; loopCount < gHTTP_defaultHeadersNumber ; loopCount++)
                    {
                        (defaultHeadersInfo->hdrArray[loopCount]).data = gHTTP_defaultHeaders[loopCount];
                    }

                    /* Set the default headers info in session handle */
                    status = HTTP_DefaultHeadersInfoSet(handle, defaultHeadersInfo);
                    if (!SYSTEM_STATUS_IS_OK(status))
                    {
                        DBG_PRINT_E(("Cannot set default headers info"));
                    }
                }
            }
        }
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /* Default headers are now set ; list of headers is determined in HTTP_DefaultHeadersListMake() below */
        if(NULL != defaultHeadersInfo)
        {
            defaultHeadersInfo->hdrSet = true;
        }

        /* Make default headers list, remove possible duplicate headers (between custom and default headers) */
        HTTP_DefaultHeadersListMake(handle);
    }
    else
        /* Clean up if error */
    {
        if (defaultHeadersInfo != NULL)
        {
            if (defaultHeadersInfo->hdrArray != NULL)
            {
                prvHTTP_MEMMAN_Free(defaultHeadersInfo->hdrArray);
            }
            prvHTTP_MEMMAN_Free(defaultHeadersInfo);
        }
    }

    HTTP_MutexUnlock(handle);

    DBG_RETURN(("HTTP_API_DefaultHeadersSet"), status);
}


SYSTEM_STATUS HTTP_API_DefaultHeadersUnset(HTTP_API_Handle_t * handle)
{
    HTTP_Default_Headers_Info_t *defaultHeadersInfo;
    SYSTEM_STATUS status = HTTP_API_E_OK;

    DBG_ENTER(("HTTP_API_DefaultHeadersUnset"));

    /* Check the handle before starting the process */
    if (NULL == handle)
    {
        DBG_PRINT_E(("Invalid handle"));
        DBG_RETURN(("HTTP_API_DefaultHeadersUnset"), HTTP_API_E_INTERNAL_ERROR);
    }

    HTTP_MutexTrylock(handle, status);
    HTTP_ReturnIfLocked("HTTP_API_DefaultHeadersUnset", status);

    defaultHeadersInfo = HTTP_DefaultHeadersInfoGet(handle);
    if (NULL == defaultHeadersInfo)
    {
        DBG_PRINT_W(("Incorrect API usage : unsetting default headers while they have not been set. No consequence though."));
    }
    else
    {
        defaultHeadersInfo->hdrSet = false;
    }

    HTTP_MutexUnlock(handle);

    DBG_RETURN(("HTTP_API_DefaultHeadersUnset"), HTTP_API_E_OK);
}

/*
 * The concerned value is mutex protected.
 */
SYSTEM_STATUS HTTP_API_TriggerWriteCallback(HTTP_API_Handle_t * handle,
                                            int                 trigger_value)
{
   SYSTEM_STATUS status = HTTP_API_E_OK;

   DBG_ENTER(("HTTP_API_TriggerWriteCallback"));
   DBG_PRINT_PARAMS((" - handle = 0x%x", handle));

   if((NULL == handle)
         || ((HTTP_API_ACTIVATE_TRIGGER != trigger_value)
               && (HTTP_API_DEACTIVATE_TRIGGER != trigger_value)))
   {
      status = ConvErrorCodeLib2HTTP((uint8_t)CURLE_BAD_FUNCTION_ARGUMENT);
      DBG_RETURN(("HTTP_API_TriggerWriteCallback"), status);
   }

   HTTP_MutexTrylock(handle, status);
   HTTP_ReturnIfLocked("HTTP_API_TriggerWriteCallback", status);

   status = HTTP_Set_Is_WriteCb_Triggered_Flag(handle,
                                               trigger_value);

   HTTP_MutexUnlock(handle);

   DBG_RETURN(("HTTP_API_TriggerWriteCallback"), status);
}

void HTTP_API_FormFree(struct HTTP_API_Httppost *http_post)
{
    DBG_ENTER(("HTTP_API_FormFree"));
    DBG_PRINT_PARAMS((" - http_post   = 0x%x", http_post));

    if (http_post)
    {
        /* The additional (void *) casts avoid MISRA warning */
        curl_formfree((struct curl_httppost *) (void *) http_post);
    }

    DBG_VOID_RETURN(("HTTP_API_FormFree"));
}

SYSTEM_STATUS HTTP_API_SessionResume(HTTP_API_Handle_t *handle)
{
    SYSTEM_STATUS status;

    DBG_ENTER(("HTTP_API_SessionResume"));
    DBG_PRINT_PARAMS((" - handle   = 0x%x", handle));

    status = ConvErrorCodeLib2HTTP(curl_easy_pause((CURL *)handle,0));

    DBG_RETURN(("HTTP_API_SessionResume"), status);
}

