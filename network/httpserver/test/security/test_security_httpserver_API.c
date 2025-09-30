/*
Copyright (c) NDS Limited 2011

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */

#include <httpserver_api.h>
#include <http_api.h>
#include <test_httpserver.h>
#include <test_security_httpserver_API.h>
#include <systemutil_ctx.h>
#include <semaphore.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>

#define URI                  "/NDS/files/discovery-1.jpg"
#define IP_ADDRESS           "127.0.0.1"
#define PORT                 8080U
#define TEST_BUFFER_SIZE     1024U
#define TEST_BUFFER_SIZE_MAX 2048U
#define TEST_POLL_TIMEOUT    60000
#define SLOW_POST_SLEEP        10U
#define POST_PAYLOAD_STEP     128U
#define TEST_METHOD_LEN        16U
#define TEST_METHOD_NB_INIT     7U
#define TEST_METHOD_NB_TERM    23U
/*
 * For post,
 * lighttpd saves the payload to a buffer if the paload is less than 64 * 1024 Bytes.
 * If the payload size is between 64 * 1024 Bytes and 1 * 1024 * 1024 Bytes excluded, the payload will be saved in a temp file.
 * Size of payload superior or equal to 1 * 1024 * 1024 Bytes are not supported.
 */
#define TEST_POSTFIELDSIZE   65536U  /* (64 * 1024 Bytes) for instance */
#define TEST_POSTFIELDSIZE_SMALL  1024U

#define BIG_PATTERN \
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
#define TEST_BIG_URI  \
        "/NDS/test/1/23/a/b/vvv/dddddddddddddddddddddd/fffffffffffffffffffffffff/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"  \
        ""BIG_PATTERN"/"

#define TEST_TRICKY_URI  \
        "/?securityxx=XXX_SCHEME/path?name1=value1&uri=127.0.0.1:8080?name2=value2/path2?name3=value3#youpi"

#define TEST_VERY_BIG_HDR \
        "Content-XXXaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa" \
        "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa:" \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""  \
        ""BIG_PATTERN""

#define TEST_ACCEPT_HDR  \
        "Accept: text/plain"

#define TEST_ACCEPT_CHARSET_HDR  \
        "Accept-Charset: utf-8"

#define TEST_ACCEPT_ENCODING_HDR  \
        "Accept-Encoding: identity"

#define TEST_ACCEPT_LANGUAGE_HDR  \
        "Accept-Language: en-US"

#define TEST_AUTHORIZATION_HDR  \
        "Authorization: Basic QWxhZGRpbjpvcGVuIHNlc2FtZQ=="

#define TEST_CACHE_CONTROL_HDR  \
        "Cache-Control: no-cache"

#define TEST_CONNECTION_HDR  \
        "Connection: close"

#define TEST_COOKIE_HDR  \
        "Cookie: $Version=1; Skin=new;"

#define TEST_CONTENT_LENGTH_HDR  \
        "Content-Length: 0"

#define TEST_CONTENT_MD5_HDR  \
        "Content-MD5: Q2hlY2sgSW50ZWdyaXR5IQ=="

#define TEST_CONTENT_TYPE_HDR  \
        "Content-Type: application/x-www-form-urlencoded"

#define TEST_DATE_HDR  \
        "Date: Thu, 18 Aug 2011 14:12:31 GMT"

#define TEST_EXPECT_HDR  \
        "Expect: 100-continue"

#define TEST_FROM_HDR  \
        "From: user@example.com"

#define TEST_HOST_HDR  \
        "Host: xx.xxx.xxx"

#define TEST_IF_MATCH_HDR  \
        "If-Match: \"737060cd8c284d8af7ad3082f209582d\""

#define TEST_IF_MODIFIED_SINCE_HDR  \
        "If-Modified-Since: Thu, 18 Aug 2011 8:43:31 GMT"

#define TEST_IF_NONE_MATCH_HDR  \
        "If-None-Match: \"737060cd8c284d8af7ad3082f209582d\""

#define TEST_IF_RANGE_HDR  \
        "If-Range: \"737060cd8c284d8af7ad3082f209582d\""

#define TEST_IF_UNMODIFIED_SINCE_HDR  \
        "If-Unmodified-Since: Thu, 18 Aug 2011 9:43:31 GMT"

#define TEST_MAX_FORWARD_HDR  \
        "Max-Forwards: 10"

#define TEST_PRAGMA_HDR  \
        "Pragma: no-cache"

#define TEST_PROXY_AUTHORIZATION_HDR  \
        "Proxy-Authorization: Basic QWxhZGRpbjpvcGVuIHNlc2FtZQ=="

#define TEST_RANGE_HDR  \
        "Range: bytes=500-999"

#define TEST_REFERER_HDR  \
        "Referer: http://xx.xxx.xx/wiki/Main_Page"

#define TEST_TE_HDR  \
        "TE: trailers, deflate"

#define TEST_UPGRADE_HDR  \
        "Upgrade: HTTP/2.0, SHTTP/1.3, IRC/6.9, RTA/x11"

#define TEST_USER_AGENT_HDR  \
        "User-Agent: XXX"

#define TEST_VIA_HDR  \
        "Via: 1.0 tom, 1.1 nowhere.com (Apache/1.1)"

#define TEST_WARNING_HDR  \
        "Warning: 199 Miscellaneous warning"

#define TEST_PUT_FIELD \
        "My PUT Field"

/*-----------------------------stuctures -----------------------------*/

struct test_binding_http_methods
{
    uint32_t             method_number;
    char               * method_string;
};

const struct test_binding_http_methods g_test_httpserver_binding_http_methods_tab[] =
{
      { 0U             ,  "UNSET"            },
      { 1U             ,  "GET"              },
      { 2U             ,  "POST"             },
      { 3U             ,  "HEAD"             },
      { 4U             ,  "OPTIONS"          },
      { 5U             ,  "PUT"              },
      { 6U             ,  "DELETE"           },
      { 7U             ,  "PROPFIND"         },
      { 8U             ,  "MKCOL"            },
      { 9U             ,  "COPY"             },
      { 10U            ,  "MOVE"             },
      { 11U            ,  "PROPPATCH"        },
      { 12U            ,  "REPORT"           },
      { 13U            ,  "CHECKOUT"         },
      { 14U            ,  "CHECKIN"          },
      { 15U            ,  "VERSION_CONTROL"  },
      { 16U            ,  "UNCHECKOUT"       },
      { 17U            ,  "MKACTIVITY"       },
      { 18U            ,  "MERGE"            },
      { 19U            ,  "LOCK"             },
      { 20U            ,  "UNLOCK"           },
      { 21U            ,  "LABEL"            },
      { 22U            ,  "CONNECT"          },
      { 23U            ,  NULL               }

};

/*-----------------------------static vars-----------------------------*/
static SYSTEMUTIL_CTX_Context gHttpserver_test_Ctx;
static sem_t f_API_client_thread_sem;
static sem_t f_Remote_client_sem;
static HTTPSERVER_API_Connection_t f_conn = 0U;
static HTTPSERVER_API_CB_STATUS_t f_cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;
static char postFieldBuff[TEST_POSTFIELDSIZE];
static char postFieldBuff2[TEST_POSTFIELDSIZE_SMALL];
/*----------------------------------------------------------------------------*/
/*-----------------------------static functions-----------------------------*/
static void *TestHttpserver_remote_client_Thread_Big_Url(void *args);

static void *TestHttpserver_remote_client_Thread_Tricky_Url(void *args);

static void *TestHttpserver_remote_client_Thread_Very_Long_Header(void *args);

static void *TestHttpserver_remote_client_Thread_All_Official_Headers(void *args);

static void *TestHttpserver_remote_client_Thread_Very_Large_Post_Payload(void *args);

static void *TestHttpserver_remote_client_Thread_Slow_Post_Payload(void *args);

static void *TestHttpserver_remote_client_Thread_Other_Method_Request(void *args);

static void HTTPSERVER_Test_Uri_CB(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data);

static int TestHttpserver_getMatchingHttpMethod(int method_number,
                                                char * method_string,
                                                size_t method_string_len);

/*----------------------------------------------------------------------------*/

/*----------------------HTTPSERVER_API_tests----------------------------------*/

void HTTPSERVER_API_Test_Security_Big_Url(void)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Security_Big_Url"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Security_Big_Url\n"));
    my_printf(("##################################################\n"));
    my_printf(("\n"));

    /*########## Init part ###############*/

    /* Init all the semaphores */
    (void)sem_init(&f_Remote_client_sem,
                   0,
                   0U);
    (void)sem_init(&f_API_client_thread_sem,
                   0,
                   0U);

    /* Init */
    l_status = HTTPSERVER_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Create pbag */
    l_status = HTTPSERVER_API_PBAG_Create(&pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Pbag is NULL and should not "));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Misra */
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Set pbag params */
    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                                  (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                                URI);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                   IP_ADDRESS);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                                 PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Launch the remote client thread */
    (void)SYSTEMUTIL_THR_Init();
    (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                       HTTPSERVER_TEST_UTIL_malloc,
                                       HTTPSERVER_TEST_UTIL_free,
                                       HTTPSERVER_TEST_UTIL_PrintMsg,
                                       HTTPSERVER_TEST_UTIL_PrintErrFunc);

    (void)SYSTEMUTIL_THR_SetDetachState(&httpserver_remote_client_thread,
                                        SYSTEMUTIL_THR_STATE_JOINABLE);

    (void)SYSTEMUTIL_THR_Create(&httpserver_remote_client_thread,
                                "REMOTE_CLIENT_THREAD",
                                TestHttpserver_remote_client_Thread_Big_Url,
                                NULL,
                                gHttpserver_test_Ctx);

    /* Register pbag */
    l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    (void)sem_post(&f_Remote_client_sem);

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

    /* Unregister pbag */
    l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Destroy pbag */
    l_status = HTTPSERVER_API_PBAG_Destroy(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Term */
    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Destroy all the semaphores */
    (void)sem_destroy(&f_Remote_client_sem);
    (void)sem_destroy(&f_API_client_thread_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Test_Security_Tricky_Url(void)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Security_Tricky_Url"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Security_Tricky_Url\n"));
    my_printf(("##################################################\n"));
    my_printf(("\n"));

    /*########## Init part ###############*/

    /* Init all the semaphores */
    (void)sem_init(&f_Remote_client_sem,
                   0,
                   0U);
    (void)sem_init(&f_API_client_thread_sem,
                   0,
                   0U);

    /* Init */
    l_status = HTTPSERVER_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Create pbag */
    l_status = HTTPSERVER_API_PBAG_Create(&pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Pbag is NULL and should not "));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Misra */
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Set pbag params */
    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                                  (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                                URI);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                   IP_ADDRESS);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                                 PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Launch the remote client thread */
    (void)SYSTEMUTIL_THR_Init();
    (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                       HTTPSERVER_TEST_UTIL_malloc,
                                       HTTPSERVER_TEST_UTIL_free,
                                       HTTPSERVER_TEST_UTIL_PrintMsg,
                                       HTTPSERVER_TEST_UTIL_PrintErrFunc);

    (void)SYSTEMUTIL_THR_SetDetachState(&httpserver_remote_client_thread,
                                        SYSTEMUTIL_THR_STATE_JOINABLE);

    (void)SYSTEMUTIL_THR_Create(&httpserver_remote_client_thread,
                                "REMOTE_CLIENT_THREAD",
                                TestHttpserver_remote_client_Thread_Tricky_Url,
                                NULL,
                                gHttpserver_test_Ctx);

    /* Register pbag */
    l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    (void)sem_post(&f_Remote_client_sem);

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

    /* Unregister pbag */
    l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Destroy pbag */
    l_status = HTTPSERVER_API_PBAG_Destroy(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Term */
    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Destroy all the semaphores */
    (void)sem_destroy(&f_Remote_client_sem);
    (void)sem_destroy(&f_API_client_thread_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Test_Security_Very_Long_Header(void)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Security_Very_Long_Header"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Security_Very_Long_Header\n"));
    my_printf(("##################################################\n"));
    my_printf(("\n"));

    /*########## Init part ###############*/

    /* Init all the semaphores */
    (void)sem_init(&f_Remote_client_sem,
                   0,
                   0U);
    (void)sem_init(&f_API_client_thread_sem,
                   0,
                   0U);

    /* Init */
    l_status = HTTPSERVER_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Create pbag */
    l_status = HTTPSERVER_API_PBAG_Create(&pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Pbag is NULL and should not "));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Misra */
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Set pbag params */
    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                                  (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                                URI);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                   IP_ADDRESS);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                                 PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Launch the remote client thread */
    (void)SYSTEMUTIL_THR_Init();
    (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                       HTTPSERVER_TEST_UTIL_malloc,
                                       HTTPSERVER_TEST_UTIL_free,
                                       HTTPSERVER_TEST_UTIL_PrintMsg,
                                       HTTPSERVER_TEST_UTIL_PrintErrFunc);

    (void)SYSTEMUTIL_THR_SetDetachState(&httpserver_remote_client_thread,
                                        SYSTEMUTIL_THR_STATE_JOINABLE);

    (void)SYSTEMUTIL_THR_Create(&httpserver_remote_client_thread,
                                "REMOTE_CLIENT_THREAD",
                                TestHttpserver_remote_client_Thread_Very_Long_Header,
                                NULL,
                                gHttpserver_test_Ctx);

    /* Register pbag */
    l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    (void)sem_post(&f_Remote_client_sem);

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

    /* Unregister pbag */
    l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Destroy pbag */
    l_status = HTTPSERVER_API_PBAG_Destroy(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Term */
    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Destroy all the semaphores */
    (void)sem_destroy(&f_Remote_client_sem);
    (void)sem_destroy(&f_API_client_thread_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Test_Security_All_Official_Headers(void)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;
    uint32_t nloop = 0U;
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Security_All_Official_Headers"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Security_All_Official_Headers\n"));
    my_printf(("##################################################\n"));
    my_printf(("\n"));

    /*########## Init part ###############*/

    /* Init all the semaphores */
    (void)sem_init(&f_Remote_client_sem,
                   0,
                   0U);
    (void)sem_init(&f_API_client_thread_sem,
                   0,
                   0U);

    /* Init */
    l_status = HTTPSERVER_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Create pbag */
    l_status = HTTPSERVER_API_PBAG_Create(&pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Pbag is NULL and should not "));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Misra */
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Set pbag params */
    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                                  (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                                URI);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                   IP_ADDRESS);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                                 PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Launch the remote client thread */
    (void)SYSTEMUTIL_THR_Init();
    (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                       HTTPSERVER_TEST_UTIL_malloc,
                                       HTTPSERVER_TEST_UTIL_free,
                                       HTTPSERVER_TEST_UTIL_PrintMsg,
                                       HTTPSERVER_TEST_UTIL_PrintErrFunc);

    (void)SYSTEMUTIL_THR_SetDetachState(&httpserver_remote_client_thread,
                                        SYSTEMUTIL_THR_STATE_JOINABLE);

    (void)SYSTEMUTIL_THR_Create(&httpserver_remote_client_thread,
                                "REMOTE_CLIENT_THREAD",
                                TestHttpserver_remote_client_Thread_All_Official_Headers,
                                NULL,
                                gHttpserver_test_Ctx);

    /* Register pbag */
    l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    nloop = 18U;  /* nb request made in the remote thread client */
    while(0U != nloop)
    {
        (void)sem_post(&f_Remote_client_sem);
        (void)sem_wait(&f_API_client_thread_sem);

        nloop--;
    }

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

    /* Unregister pbag */
    l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Destroy pbag */
    l_status = HTTPSERVER_API_PBAG_Destroy(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Term */
    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Destroy all the semaphores */
    (void)sem_destroy(&f_Remote_client_sem);
    (void)sem_destroy(&f_API_client_thread_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Test_Security_Very_Large_Post_Payload(void)
{
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Security_Very_Large_Post_Payload"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Security_Very_Large_Post_Payload\n"));
    my_printf(("##################################################\n"));
    my_printf(("\n"));


    /*########## Init part ###############*/

    /* Init all the semaphores */
    (void)sem_init(&f_Remote_client_sem,
                   0,
                   0U);
    (void)sem_init(&f_API_client_thread_sem,
                   0,
                   0U);

    /* Init */
    l_status = HTTPSERVER_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Create pbag */
    l_status = HTTPSERVER_API_PBAG_Create(&pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Pbag is NULL and should not "));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Misra */
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Set pbag params */
    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                                  (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                                URI);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                   IP_ADDRESS);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                                 PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Launch the remote client thread */
    (void)SYSTEMUTIL_THR_Init();
    (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                       HTTPSERVER_TEST_UTIL_malloc,
                                       HTTPSERVER_TEST_UTIL_free,
                                       HTTPSERVER_TEST_UTIL_PrintMsg,
                                       HTTPSERVER_TEST_UTIL_PrintErrFunc);

    (void)SYSTEMUTIL_THR_SetDetachState(&httpserver_remote_client_thread,
                                        SYSTEMUTIL_THR_STATE_JOINABLE);

    (void)SYSTEMUTIL_THR_Create(&httpserver_remote_client_thread,
                                "REMOTE_CLIENT_THREAD",
                                TestHttpserver_remote_client_Thread_Very_Large_Post_Payload,
                                NULL,
                                gHttpserver_test_Ctx);

    /* Register pbag */
    l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /*########## STEP 1 : Let the remote client send a request ###############*/
    /* Post remote client sem */
    (void)sem_post(&f_Remote_client_sem);

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

    /* Unregister pbag */
    l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Destroy pbag */
    l_status = HTTPSERVER_API_PBAG_Destroy(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Term */
    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Destroy all the semaphores */
    (void)sem_destroy(&f_Remote_client_sem);
    (void)sem_destroy(&f_API_client_thread_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/* This test can be long (i.e. at least ((1024 / POST_PAYLOAD_STEP) * SLOW_POST_SLEEP).
 * This test is based on a read idle time equal to 5 secs.
 * The aim is to trigger a read timeout and see that the server is holding on
 */
void HTTPSERVER_API_Test_Security_Slow_Post_Payload(void)
{
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Security_Slow_Post_Payload"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Security_Slow_Post_Payload\n"));
    my_printf(("##################################################\n"));
    my_printf(("\n"));


    /*########## Init part ###############*/

    /* Init all the semaphores */
    (void)sem_init(&f_Remote_client_sem,
                   0,
                   0U);
    (void)sem_init(&f_API_client_thread_sem,
                   0,
                   0U);

    /* Init */
    l_status = HTTPSERVER_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Create pbag */
    l_status = HTTPSERVER_API_PBAG_Create(&pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Pbag is NULL and should not "));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Misra */
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Set pbag params */
    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                                  (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                                URI);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                   IP_ADDRESS);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                                 PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Launch the remote client thread */
    (void)SYSTEMUTIL_THR_Init();
    (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                       HTTPSERVER_TEST_UTIL_malloc,
                                       HTTPSERVER_TEST_UTIL_free,
                                       HTTPSERVER_TEST_UTIL_PrintMsg,
                                       HTTPSERVER_TEST_UTIL_PrintErrFunc);

    (void)SYSTEMUTIL_THR_SetDetachState(&httpserver_remote_client_thread,
                                        SYSTEMUTIL_THR_STATE_JOINABLE);

    (void)SYSTEMUTIL_THR_Create(&httpserver_remote_client_thread,
                                "REMOTE_CLIENT_THREAD",
                                TestHttpserver_remote_client_Thread_Slow_Post_Payload,
                                NULL,
                                gHttpserver_test_Ctx);

    /* Register pbag */
    l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /*########## STEP 1 : Let the remote client send a request ###############*/
    /* Post remote client sem */
    (void)sem_post(&f_Remote_client_sem);

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

    /* Unregister pbag */
    l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Destroy pbag */
    l_status = HTTPSERVER_API_PBAG_Destroy(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Term */
    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Destroy all the semaphores */
    (void)sem_destroy(&f_Remote_client_sem);
    (void)sem_destroy(&f_API_client_thread_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Test_Security_Other_Method_Request(void)
{
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Security_Other_Method_Request"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Security_Other_Method_Request\n"));
    my_printf(("##################################################\n"));
    my_printf(("\n"));


    /*########## Init part ###############*/

    /* Init all the semaphores */
    (void)sem_init(&f_Remote_client_sem,
                   0,
                   0U);
    (void)sem_init(&f_API_client_thread_sem,
                   0,
                   0U);

    /* Init */
    l_status = HTTPSERVER_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Create pbag */
    l_status = HTTPSERVER_API_PBAG_Create(&pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
    }
    else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Pbag is NULL and should not "));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Misra */
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Set pbag params */
    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                                  (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                                URI);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                   IP_ADDRESS);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                                 PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Launch the remote client thread */
    (void)SYSTEMUTIL_THR_Init();
    (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                       HTTPSERVER_TEST_UTIL_malloc,
                                       HTTPSERVER_TEST_UTIL_free,
                                       HTTPSERVER_TEST_UTIL_PrintMsg,
                                       HTTPSERVER_TEST_UTIL_PrintErrFunc);

    (void)SYSTEMUTIL_THR_SetDetachState(&httpserver_remote_client_thread,
                                        SYSTEMUTIL_THR_STATE_JOINABLE);

    (void)SYSTEMUTIL_THR_Create(&httpserver_remote_client_thread,
                                "REMOTE_CLIENT_THREAD",
                                TestHttpserver_remote_client_Thread_Other_Method_Request,
                                NULL,
                                gHttpserver_test_Ctx);

    /* Register pbag */
    l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /*########## STEP 1 : Let the remote client send a request ###############*/
    /* Post remote client sem */
    (void)sem_post(&f_Remote_client_sem);

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

    /* Unregister pbag */
    l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Destroy pbag */
    l_status = HTTPSERVER_API_PBAG_Destroy(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Term */
    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Destroy all the semaphores */
    (void)sem_destroy(&f_Remote_client_sem);
    (void)sem_destroy(&f_API_client_thread_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/

static void *TestHttpserver_remote_client_Thread_Big_Url(void *args)
{
    char buffer[TEST_BUFFER_SIZE];
    char request_buf[TEST_BUFFER_SIZE_MAX];
    int sock;
    struct sockaddr_in sa;
    uint16_t port = 8080U;
    int nread = 0;
    struct pollfd pollfd_sock;
    size_t request_buf_len = 0U;
    bool test = false;
    char * ptr = NULL;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_Big_Url"));
    my_printf(("TestHttpserver_remote_client_Thread_Big_Url\n"));
    my_printf(("===========================================\n"));
    my_printf(("\n"));

    (void)args;

    /*########## Init part ###############*/

    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /* Open a socket */
    (void)memset(&sa,0,sizeof(struct sockaddr_in));

    sa.sin_family = (sa_family_t)AF_INET;
    sa.sin_addr.s_addr = inet_addr("127.0.0.1");
    sa.sin_port = htons((uint16_t) port);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET %s HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_BIG_URI,
                   TEST_HOST_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 404 Not Found");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 404 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);

    my_printf(("Leaving TestHttpserver_remote_client_Thread_Big_Url\n"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

static void *TestHttpserver_remote_client_Thread_Tricky_Url(void *args)
{
    char buffer[TEST_BUFFER_SIZE];
    char request_buf[TEST_BUFFER_SIZE];
    int sock;
    struct sockaddr_in sa;
    uint16_t port = 8080U;
    int nread = 0;
    struct pollfd pollfd_sock;
    size_t request_buf_len = 0U;
    bool test = false;
    char * ptr = NULL;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_Tricky_Url"));
    my_printf(("TestHttpserver_remote_client_Thread_Tricky_Url\n"));
    my_printf(("==============================================\n"));
    my_printf(("\n"));

    (void)args;

    /*########## Init part ###############*/

    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE);

    /* Open a socket */
    (void)memset(&sa,0,sizeof(struct sockaddr_in));

    sa.sin_family = (sa_family_t)AF_INET;
    sa.sin_addr.s_addr = inet_addr("127.0.0.1");
    sa.sin_port = htons((uint16_t) port);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE,
                   "GET %s HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_TRICKY_URI,
                   TEST_HOST_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 404 Not Found");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 404 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);

    my_printf(("Leaving TestHttpserver_remote_client_Thread_Tricky_Url\n"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

static void *TestHttpserver_remote_client_Thread_Very_Long_Header(void *args)
{
    char buffer[TEST_BUFFER_SIZE];
    char request_buf[TEST_BUFFER_SIZE_MAX];
    int sock;
    struct sockaddr_in sa;
    uint16_t port = 8080U;
    int nread = 0;
    struct pollfd pollfd_sock;
    size_t request_buf_len = 0U;
    bool test = false;
    char * ptr = NULL;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_Very_Long_Header"));
    my_printf(("TestHttpserver_remote_client_Thread_Very_Long_Header\n"));
    my_printf(("====================================================\n"));
    my_printf(("\n"));

    (void)args;

    /*########## Init part ###############*/

    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /* Open a socket */
    (void)memset(&sa,0,sizeof(struct sockaddr_in));

    sa.sin_family = (sa_family_t)AF_INET;
    sa.sin_addr.s_addr = inet_addr("127.0.0.1");
    sa.sin_port = htons((uint16_t) port);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_HOST_HDR,
                   TEST_VERY_BIG_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 404 Not Found");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 404 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);

    my_printf(("Leaving TestHttpserver_remote_client_Thread_Very_Long_Header\n"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

static void *TestHttpserver_remote_client_Thread_All_Official_Headers(void *args)
{
    char buffer[TEST_BUFFER_SIZE];
    char request_buf[TEST_BUFFER_SIZE_MAX];
    int sock;
    struct sockaddr_in sa;
    uint16_t port = 8080U;
    int nread = 0;
    struct pollfd pollfd_sock;
    size_t request_buf_len = 0U;
    bool test = false;
    char * ptr = NULL;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_All_Official_Headers"));
    my_printf(("TestHttpserver_remote_client_Thread_All_Official_Headers\n"));
    my_printf(("========================================================\n"));
    my_printf(("\n"));

    (void)args;

    /*########## Init part ###############*/
    /* Open a socket */
    (void)memset(&sa,0,sizeof(struct sockaddr_in));

    sa.sin_family = (sa_family_t)AF_INET;
    sa.sin_addr.s_addr = inet_addr("127.0.0.1");
    sa.sin_port = htons((uint16_t) port);

    /*===================request 1======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_ACCEPT_HDR,
                   TEST_ACCEPT_CHARSET_HDR,
                   TEST_ACCEPT_ENCODING_HDR,
                   TEST_ACCEPT_LANGUAGE_HDR,
                   TEST_DATE_HDR,
                   TEST_FROM_HDR,
                   TEST_HOST_HDR,
                   TEST_REFERER_HDR,
                   TEST_USER_AGENT_HDR,
                   TEST_CONNECTION_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 404 Not Found");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 404 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 2======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "POST / HTTP/1.1\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_CONTENT_LENGTH_HDR,
                   TEST_CONTENT_MD5_HDR,
                   TEST_CONTENT_TYPE_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 3======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_CACHE_CONTROL_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 4======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_COOKIE_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 5======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_IF_MODIFIED_SINCE_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 6======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_IF_NONE_MATCH_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 7======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_IF_RANGE_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 8======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_IF_UNMODIFIED_SINCE_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 9======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_MAX_FORWARD_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 10======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_PRAGMA_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 11======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_PROXY_AUTHORIZATION_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 12======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_RANGE_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 13======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_TE_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 14======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_UPGRADE_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 15======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_VIA_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 16======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_WARNING_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 17======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "GET / HTTP/1.1\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_AUTHORIZATION_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 400 Bad Request");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 400 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    /*===================request 18======================*/
    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "POST / HTTP/1.1\r\n"
                   "%s\r\n"
                   "%s\r\n"
                   "\r\n",
                   TEST_CONTENT_LENGTH_HDR,
                   TEST_EXPECT_HDR);

    request_buf_len = strlen(request_buf);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 404###############*/
    ptr = strstr(buffer,"HTTP/1.1 417 Expectation Failed");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 417 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);
    (void)sem_post(&f_API_client_thread_sem);

    my_printf(("Leaving TestHttpserver_remote_client_Thread_All_Official_Headers\n"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

static void *TestHttpserver_remote_client_Thread_Very_Large_Post_Payload(void *args)
{
    char buffer[TEST_BUFFER_SIZE];
    char request_buf[TEST_BUFFER_SIZE_MAX];
    int sock;
    struct sockaddr_in sa;
    uint16_t port = 8080U;
    int nread = 0;
    struct pollfd pollfd_sock;
    size_t request_buf_len = 0U;
    bool test = false;
    char * ptr = NULL;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_Very_Large_Post_Payload"));
    my_printf(("TestHttpserver_remote_client_Thread_Very_Large_Post_Payload\n"));
    my_printf(("===========================================================\n"));
    my_printf(("\n"));

    (void)args;

    f_conn = NULL;
    f_cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;

    /*########## Init part ###############*/

    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /* Open a socket */
    (void)memset(&sa,0,sizeof(struct sockaddr_in));

    sa.sin_family = (sa_family_t)AF_INET;
    sa.sin_addr.s_addr = inet_addr("127.0.0.1");
    sa.sin_port = htons((uint16_t) port);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "POST %s HTTP/1.1\r\n"
                   "Content-Length: %d\r\n"
                   "%s\r\n"
                   "\r\n",
                   URI,
                   TEST_POSTFIELDSIZE,
                   TEST_HOST_HDR);

    request_buf_len = strlen(request_buf);

    /* Prepare body to send */
    (void)memset(postFieldBuff,0xAA,TEST_POSTFIELDSIZE);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /* Send the request */
    if(0 >= send(sock, (const void *)postFieldBuff, TEST_POSTFIELDSIZE, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /*########## STEP 3 : Wait for the httpserver to respond with 404###############*/
    /* Poll on the socket fd */
    pollfd_sock.fd = sock;
    pollfd_sock.events = POLLIN;
    pollfd_sock.revents = 0;
    if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    /* Process received data */
    /* Get the data from the server and compare to the expected answer */
    nread = recv(sock,(void *)buffer,1024U,0);
    buffer[nread] = '\0';
    if(0 >= nread)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

    /*########## STEP 4 : Check for 413###############*/
    ptr = strstr(buffer,"HTTP/1.1 413 Request Entity Too Large");
    if(NULL == ptr)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 413 !!"));
    }
    test = (ptr != NULL);
    CU_ASSERT_EQUAL(true,test);

    (void)close(sock);

    my_printf(("Leaving TestHttpserver_remote_client_Thread_Very_Large_Post_Payload\n"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

static void *TestHttpserver_remote_client_Thread_Slow_Post_Payload(void *args)
{
    char buffer[TEST_BUFFER_SIZE];
    char request_buf[TEST_BUFFER_SIZE_MAX];
    int sock;
    struct sockaddr_in sa;
    uint16_t port = 8080U;
    struct pollfd pollfd_sock;
    size_t request_buf_len = 0U;
    char * ptr = NULL;
    size_t post_payload_size = 0U;
    size_t post_payload_to_sent = 0U;
    ssize_t nbsent = 0;
    size_t post_payload_step = 0U;
    bool result = false;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_Slow_Post_Payload"));
    my_printf(("TestHttpserver_remote_client_Thread_Slow_Post_Payload\n"));
    my_printf(("=====================================================\n"));
    my_printf(("\n"));

    (void)args;

    f_conn = NULL;
    f_cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;

    /*########## Init part ###############*/

    (void)memset(buffer,0,TEST_BUFFER_SIZE);
    (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);

    /* Open a socket */
    (void)memset(&sa,0,sizeof(struct sockaddr_in));

    sa.sin_family = (sa_family_t)AF_INET;
    sa.sin_addr.s_addr = inet_addr("127.0.0.1");
    sa.sin_port = htons((uint16_t) port);

    /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }
    else
    {
        /* Mis ra*/
    }

    post_payload_size = TEST_POSTFIELDSIZE_SMALL;

    /* Build request */
    (void)snprintf(request_buf,
                   TEST_BUFFER_SIZE_MAX,
                   "POST %s HTTP/1.1\r\n"
                   "Content-Length: %d\r\n"
                   "%s\r\n"
                   "\r\n",
                   URI,
                   post_payload_size,
                   TEST_HOST_HDR);

    request_buf_len = strlen(request_buf);

    /* Prepare body to send */
    (void)memset(postFieldBuff2,0xAA,TEST_POSTFIELDSIZE_SMALL);

    /*########## STEP 2 : Send a request to the httpserver###############*/
    /* Send the request */
    if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
        CU_ASSERT_EQUAL(true,false);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    /* Send the post payload very slowly until the failure occurs*/
    ptr = postFieldBuff2;
    post_payload_to_sent = TEST_POSTFIELDSIZE_SMALL;
    do
    {
        if(post_payload_to_sent >= POST_PAYLOAD_STEP)
        {
            post_payload_step = POST_PAYLOAD_STEP;
        }
        else
        {
            post_payload_step = post_payload_to_sent;
        }

        /* Poll on the socket fd */
        pollfd_sock.fd = sock;
        pollfd_sock.events = (short)((unsigned short)POLLERR | (unsigned short)POLLHUP | (unsigned short)POLLNVAL);
        pollfd_sock.revents = 0;
        if(0 < poll(&pollfd_sock,1,0))
        {
            result = true;
            break;
        }

        if(0 >= (nbsent = (ssize_t)send(sock, (const void *)ptr, post_payload_step, 0)))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
            CU_ASSERT_EQUAL(true,false);
            break;
        }

        (void)sleep(SLOW_POST_SLEEP);

        post_payload_to_sent -= (size_t)nbsent;
        ptr += nbsent;

    }while(post_payload_to_sent > 0U);

    CU_ASSERT_EQUAL(true,result);

    (void)close(sock);

    my_printf(("Leaving TestHttpserver_remote_client_Thread_Slow_Post_Payload\n"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

static void *TestHttpserver_remote_client_Thread_Other_Method_Request(void *args)
{
    char buffer[TEST_BUFFER_SIZE];
    char request_buf[TEST_BUFFER_SIZE_MAX];
    int sock;
    struct sockaddr_in sa;
    uint16_t port = 8080U;
    int nread = 0;
    struct pollfd pollfd_sock;
    size_t request_buf_len = 0U;
    bool test = false;
    char * ptr = NULL;
    char method[TEST_METHOD_LEN] = "";
    uint32_t method_nb = 0U;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_Other_Method_Request"));
    my_printf(("TestHttpserver_remote_client_Thread_Other_Method_Request\n"));
    my_printf(("========================================================\n"));
    my_printf(("\n"));

    (void)args;

    f_conn = NULL;
    f_cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;

    /*########## Init part ###############*/

    /* Open a socket */
    (void)memset(&sa,0,sizeof(struct sockaddr_in));

    sa.sin_family = (sa_family_t)AF_INET;
    sa.sin_addr.s_addr = inet_addr("127.0.0.1");
    sa.sin_port = htons((uint16_t) port);

    /* Wait for remote client sem */
    (void)sem_wait(&f_Remote_client_sem);

    /*===================request loop======================*/
    method_nb = TEST_METHOD_NB_INIT;
    do
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("Iteration n° :%d",(method_nb - TEST_METHOD_NB_INIT)));

        nread = 0;
        (void)memset(buffer,0,TEST_BUFFER_SIZE);
        (void)memset(request_buf,0,TEST_BUFFER_SIZE_MAX);
        (void)memset(method,0,TEST_METHOD_LEN);

        /* Get method */
        (void)TestHttpserver_getMatchingHttpMethod((int)method_nb,
                                                   method,
                                                   TEST_METHOD_LEN);

        /*########## STEP 1 : wait for the API client to have configured the httpserver ###############*/
        sock = socket(AF_INET, SOCK_STREAM, 0);
        if(-1 == sock)
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
            CU_ASSERT_EQUAL(true,false);
            break;
        }
        else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
            CU_ASSERT_EQUAL(true,false);
            break;
        }
        else
        {
            /* Mis ra*/
        }

        /* Build request */
        (void)snprintf(request_buf,
                       TEST_BUFFER_SIZE_MAX,
                       "%s %s HTTP/1.1\r\n"
                       "Content-Length: %d\r\n"
                       "%s\r\n"
                       "Connection: close\r\n"
                       "\r\n",
                       method,
                       URI,
                       strlen(TEST_PUT_FIELD),
                       TEST_HOST_HDR);

        request_buf_len = strlen(request_buf);

        /*########## STEP 2 : Send a request to the httpserver###############*/
        /* Send the request */
        if(0 >= send(sock, (const void *)request_buf, request_buf_len, 0))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
            CU_ASSERT_EQUAL(true,false);
            break;
        }

        HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

        /* Send the request */
        if(0 >= send(sock, (const void *)TEST_PUT_FIELD, strlen(TEST_PUT_FIELD), 0))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
            CU_ASSERT_EQUAL(true,false);
            break;
        }

        /*########## STEP 3 : Wait for the httpserver to respond ###############*/
        /* Poll on the socket fd */
        pollfd_sock.fd = sock;
        pollfd_sock.events = POLLIN;
        pollfd_sock.revents = 0;
        if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
            CU_ASSERT_EQUAL(true,false);
            break;
        }

        /* Process received data */
        /* Get the data from the server and compare to the expected answer */
        nread = recv(sock,(void *)buffer,1024U,0);
        buffer[nread] = '\0';
        if(0 >= nread)
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
            CU_ASSERT_EQUAL(true,false);
            break;
        }

        HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

        /*########## STEP 4 : Check for 501###############*/
        ptr = strstr(buffer,"501 Not Implemented");
        if(NULL == ptr)
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client was expecting a 501 !!"));
        }
        test = (ptr != NULL);
        CU_ASSERT_EQUAL(true,test);

        if(0 != close(sock))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("close on socket failed (%d) !!!",errno));
            CU_ASSERT_EQUAL(true,false);
            break;
        }

        method_nb++;
    }while(TEST_METHOD_NB_TERM != method_nb);

    test = ((method_nb - TEST_METHOD_NB_INIT) == (TEST_METHOD_NB_TERM - TEST_METHOD_NB_INIT));
    CU_ASSERT_EQUAL(true,test);

    my_printf(("Leaving TestHttpserver_remote_client_Thread_Other_Method_Request"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

/************Callbacks ***********************************************************/

static void HTTPSERVER_Test_Uri_CB(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Uri_CB"));
    HTTPSERVER_TEST_DIAG_LOG_PARAMS(("conn : %p, cb_status : %d, user_data : %p",conn,cb_status,user_data));

    (void)user_data;
    (void)f_conn;
    (void)f_cb_status;

    f_conn = conn;

    f_cb_status = cb_status;

    /* Post API client cb sem */
    (void)sem_post(&f_API_client_thread_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

static int TestHttpserver_getMatchingHttpMethod(int method_number,
                                                char * method_string,
                                                size_t method_string_len)
{
   int ret = -1;
   const struct test_binding_http_methods * bhm = NULL;

   for (bhm = &g_test_httpserver_binding_http_methods_tab[0]; bhm->method_string ; ++bhm)
   {
      if ((uint32_t)method_number == bhm->method_number)
      {
         (void)snprintf(method_string,method_string_len,"%s",bhm->method_string);
         ret = 0;
         break;
      }
   }
   return ret;
}
