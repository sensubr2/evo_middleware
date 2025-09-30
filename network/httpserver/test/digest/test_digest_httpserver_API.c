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
#include <http_api_async.h>
#include <test_httpserver.h>
#include <test_digest_httpserver_API.h>
#include <systemutil_ctx.h>
#include <semaphore.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#define HTTPSERVER_BODY  "MyBody"
#define USERNAME         "GpjATNWdUyGlk/y2lT0jZLP+yWM="
#define PASSWD           "GffTg04H94Ynk4rI6JfGNMgRA0U="
#define REALM            "panorama"
#define URI              "/test_uri"
#define IP_ADDRESS       "127.0.0.1"
#define PORT_STR         "8080"
#define DL_TIMEOUT       60U
#define PORT             8080U
#define URI_WITH_ALIAS   "/NDS/alias/discovery-1.jpg"
#define ALIAS            "/alias"
#define PATH_TO_ALIAS    "/files/subfolder"

typedef struct httpserverTestAsyncData
{
        HTTP_API_ASYNC_Event_t event;
        SYSTEM_STATUS status;
}httpserverTestAsyncData_t;

/*-----------------------------static vars-----------------------------*/
static SYSTEMUTIL_CTX_Context gHttpserver_test_Ctx;
static sem_t f_API_client_thread_sem;
static sem_t f_Remote_client_sem;
static sem_t f_HTTP_Async_cb_sem;
static HTTPSERVER_API_Connection_t f_conn;
static HTTPSERVER_API_CB_STATUS_t f_cb_status;
static char errorBuffer[1000];
static size_t f_size_dl = 0U;
static char * f_filename_alias = "/NDS/files/subfolder/discovery-1.jpg";
/*----------------------------------------------------------------------------*/
/*-----------------------------static functions-----------------------------*/
static void *TestHttpserver_remote_client_Thread_Sync(void *args);

static void *TestHttpserver_remote_client_Thread_Async(void *args);

static void *TestHttpserver_remote_client_Thread_Sync_Connection_Close(void *args);

static void *TestHttpserver_remote_client_Thread_Sync_Resquest_With_Authorization_Header(void *args);

static void *TestHttpserver_remote_client_Thread_Authentication_And_Alias(void *args);

static void HTTPSERVER_Test_Uri_CB(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data);

static size_t HTTPSERVER_Test_http_header_cb(char *buffer,
                                             size_t size,
                                             size_t nitems,
                                             void *outstream);

static size_t HTTPSERVER_Test_http_write_cb(char *buffer,
                                            size_t size,
                                            size_t nitems,
                                            void *outstream);

static size_t HTTPSERVER_Test_http_write_cb2(char *buffer,
                                             size_t size,
                                             size_t nitems,
                                             void *outstream);

static int HTTPSERVER_Test_http_progress_cb(void *clientp,
                                            double dltotal,
                                            double dlnow,
                                            double ultotal,
                                            double ulnow);

static size_t HTTPSERVER_Test_http_debug_cb(HTTP_API_Handle_t *handle,
                                            HTTP_API_DebugInfoType_t infoType,
                                            char *info,
                                            size_t size,
                                            void *userData);

static void HTTPSERVER_Test_httpAsyncCb(HTTP_API_Handle_t *sessionHandle,
                                        HTTP_API_ASYNC_Event_t event,
                                        SYSTEM_STATUS status,
                                        void *userData);
/*----------------------------------------------------------------------------*/

/*----------------------HTTPSERVER_API_tests----------------------------------*/
/*
 * Test one remote client that perform a request and the server is expecting an authentication.
 * Two requests are performed by the remote client.
 * The authentication is here expected to fail at the second time the request is sent.
 */
void HTTPSERVER_API_Test_Digest_Authentication_Sync(void)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;
    char * body = ""HTTPSERVER_BODY"";
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Digest_Authentication_Sync"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Digest_Authentication_Sync\n"));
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


    l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag,
                                                false);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag,
                                                 USERNAME);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag,
                                                   PASSWD);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag,
                                                  REALM);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm failed  (status : %#x)",l_status));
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
                                TestHttpserver_remote_client_Thread_Sync,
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

    /*########## STEP 2 : Wait for the httpserver callback call with event request received ###############*/
    /* Wait for API client thread sem */
    (void)sem_wait(&f_API_client_thread_sem);

    CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED,f_cb_status);

    /*########## STEP 3 : Send a response to the remote client ###############*/
    /*  Send here some data */
    l_status = HTTPSERVER_API_SendBody(f_conn,
                                       (uint8_t *)body,
                                       strlen(body),
                                       200U);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed  (status : %#x)",l_status));
        CU_ASSERT_EQUAL(true,false);
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /*########## STEP 4 : Wait for the httpserver callback call with event response sent ###############*/
    /* Wait for API client thread sem */
    (void)sem_wait(&f_API_client_thread_sem);

    CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_RESPONSE_SENT,f_cb_status);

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

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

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

void HTTPSERVER_API_Test_Digest_Authentication_Async(void)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;
    char * body = ""HTTPSERVER_BODY"";
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Digest_Authentication_Async"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Digest_Authentication_Async\n"));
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

    (void)sem_init(&f_HTTP_Async_cb_sem,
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


    l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag,
                                                false);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag,
                                                 USERNAME);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag,
                                                   PASSWD);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag,
                                                  REALM);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm failed  (status : %#x)",l_status));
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
                                TestHttpserver_remote_client_Thread_Async,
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

    /*########## STEP 2 : Wait for the httpserver callback call with event request received ###############*/
    /* Wait for API client thread sem */
    (void)sem_wait(&f_API_client_thread_sem);

    CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED,f_cb_status);

    /*########## STEP 3 : Send a response to the remote client ###############*/
    /*  Send here some data */
    l_status = HTTPSERVER_API_SendBody(f_conn,
                                       (uint8_t *)body,
                                       strlen(body),
                                       200U);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed  (status : %#x)",l_status));
        CU_ASSERT_EQUAL(true,false);
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /*########## STEP 4 : Wait for the httpserver callback call with event response sent ###############*/
    /* Wait for API client thread sem */
    (void)sem_wait(&f_API_client_thread_sem);

    CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_RESPONSE_SENT,f_cb_status);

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

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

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
    (void)sem_destroy(&f_HTTP_Async_cb_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Test_Digest_Authentication_Connection_Close(void)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;
    char * body = ""HTTPSERVER_BODY"";
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Digest_Authentication_Connection_Close"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Digest_Authentication_Connection_Close\n"));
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


    l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag,
                                                false);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag,
                                                 USERNAME);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag,
                                                   PASSWD);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag,
                                                  REALM);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm failed  (status : %#x)",l_status));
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
                                TestHttpserver_remote_client_Thread_Sync_Connection_Close,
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

    /*########## STEP 2 : Wait for the httpserver callback call with event request received ###############*/
    /* Wait for API client thread sem */
    (void)sem_wait(&f_API_client_thread_sem);

    CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED,f_cb_status);

    /*########## STEP 3 : Send a response to the remote client ###############*/
    /*  Send here some data */
    l_status = HTTPSERVER_API_SendBody(f_conn,
                                       (uint8_t *)body,
                                       strlen(body),
                                       200U);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed  (status : %#x)",l_status));
        CU_ASSERT_EQUAL(true,false);
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /*########## STEP 4 : Wait for the httpserver callback call with event response sent ###############*/
    /* Wait for API client thread sem */
    (void)sem_wait(&f_API_client_thread_sem);

    CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_RESPONSE_SENT,f_cb_status);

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

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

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

void HTTPSERVER_API_Test_Digest_Authentication_Request_With_Authorization_Header(void)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Digest_Authentication_Request_With_Authorization_Header"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Digest_Authentication_Request_With_Authorization_Header\n"));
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


    l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag,
                                                false);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag,
                                                 USERNAME);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag,
                                                   PASSWD);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag,
                                                  REALM);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm failed  (status : %#x)",l_status));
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
                                TestHttpserver_remote_client_Thread_Sync_Resquest_With_Authorization_Header,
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

    /*########## STEP 2 : Wait for the remote client to terminate ###############*/
    /* Wait for API client thread sem */
    (void)sem_wait(&f_API_client_thread_sem);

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

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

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

void HTTPSERVER_API_Test_Digest_Authentication_And_Alias(void)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Digest_Authentication_And_Alias"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Digest_Authentication_And_Alias\n"));
    my_printf(("##################################################\n"));
    my_printf(("\n"));


    /*########## Init part ###############*/

    /* Init all the semaphores */
    (void)sem_init(&f_Remote_client_sem,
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
    l_status = HTTPSERVER_API_PBAG_SetParam_Alias(pbag,
                                                  ALIAS);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Alias failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(pbag,
                                                          PATH_TO_ALIAS);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Path_to_Alias failed  (status : %#x)",l_status));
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


    l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag,
                                                 USERNAME);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag,
                                                   PASSWD);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag,
                                                  "stb@host.com");
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm failed  (status : %#x)",l_status));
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
                                TestHttpserver_remote_client_Thread_Authentication_And_Alias,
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

    /*########## STEP 2 : Wait for the http client to have finished its work ###############*/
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

    /* Wait here for the remote client */
    (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread,
                              (void *)&handle);

    /* Term */
    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Destroy all the semaphores */
    (void)sem_destroy(&f_Remote_client_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/

static void *TestHttpserver_remote_client_Thread_Sync(void *args)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_Handle_t * http_session_hdl = NULL;
    char * my_user_data = HTTPSERVER_BODY;
    int http_code = 0;
    char * uri = "http://"IP_ADDRESS":"PORT_STR""URI"";

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_Sync"));
    my_printf(("TestHttpserver_remote_client_Thread_Sync\n"));
    my_printf(("==========================================\n"));
    my_printf(("\n"));

    (void)args;

    /*########## Prepare HTTP client ###############*/
    l_status = HTTP_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    http_session_hdl = HTTP_API_SessionCreate();
    if(NULL == http_session_hdl)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionCreate failed  (status : %#x)",l_status));
    }
    CU_ASSERT_NOT_EQUAL(NULL,http_session_hdl);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_URL, uri);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PORT, PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEFUNCTION, HTTPSERVER_Test_http_write_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEDATA, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HEADERFUNCTION, HTTPSERVER_Test_http_header_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEHEADER, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_TIMEOUT, DL_TIMEOUT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PROGRESSFUNCTION, HTTPSERVER_Test_http_progress_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PROGRESSDATA, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_NOPROGRESS, 0);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_VERBOSE, 1);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_DEBUGFUNCTION, HTTPSERVER_Test_http_debug_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_ERRORBUFFER, errorBuffer);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTPAUTH, HTTP_API_AUTH_DIGEST);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_USERPWD, ""USERNAME":"PASSWD"");
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* Wait for API client to be ready */
    (void)sem_wait(&f_Remote_client_sem);

    /*########## Perform request ###############*/
    l_status = HTTP_API_Perform(http_session_hdl);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Perform failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /*########## Check http return code ###############*/
    l_status = HTTP_API_GetInfo(http_session_hdl,HTTP_API_INFO_RESPONSE_CODE, &http_code);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_GetInfo failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);
    CU_ASSERT_EQUAL(200,http_code);

    /*########## Terminate HTTP client ###############*/
    HTTP_API_SessionDestroy(http_session_hdl);
    l_status = HTTP_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionDestroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    my_printf(("Leaving TestHttpserver_remote_client_Thread\n"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

static void *TestHttpserver_remote_client_Thread_Async(void *args)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_Handle_t * http_session_hdl = NULL;
    char * my_user_data = HTTPSERVER_BODY;
    int http_code = 0;
    char * uri = "http://"IP_ADDRESS":"PORT_STR""URI"";
    HTTP_API_ASYNC_Handle_t *queueHandle = NULL;
    uint32_t maxDlNb = 0U;
    httpserverTestAsyncData_t userData = {HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED, HTTP_API_E_OK};

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_Async"));
    my_printf(("TestHttpserver_remote_client_Thread_Async\n"));
    my_printf(("==========================================\n"));
    my_printf(("\n"));

    (void)args;

    /*########## Prepare HTTP client ###############*/
    l_status = HTTP_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* Initializes the asynchronous interface */
    l_status = HTTP_API_ASYNC_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_ASYNC_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* Create queue handle*/
    queueHandle = HTTP_API_ASYNC_CreateQueue(HTTP_API_ASYNC_THR_PRIORITY_DEFAULT,
                                             &maxDlNb);
    if(NULL == queueHandle)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_ASYNC_CreateQueue failed  (status : %#x)",l_status));
    }
    CU_ASSERT_NOT_EQUAL(NULL,queueHandle);
    CU_ASSERT_NOT_EQUAL(0U,maxDlNb);

    http_session_hdl = HTTP_API_SessionCreate();
    if(NULL == http_session_hdl)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionCreate failed  (status : %#x)",l_status));
    }
    CU_ASSERT_NOT_EQUAL(NULL,http_session_hdl);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_URL, uri);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PORT, PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEFUNCTION, HTTPSERVER_Test_http_write_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEDATA, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HEADERFUNCTION, HTTPSERVER_Test_http_header_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEHEADER, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_TIMEOUT, DL_TIMEOUT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PROGRESSFUNCTION, HTTPSERVER_Test_http_progress_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PROGRESSDATA, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_NOPROGRESS, 0);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_VERBOSE, 1);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_DEBUGFUNCTION, HTTPSERVER_Test_http_debug_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_ERRORBUFFER, errorBuffer);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTPAUTH, HTTP_API_AUTH_DIGEST);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_USERPWD, ""USERNAME":"PASSWD"");
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* Wait for API client to be ready */
    (void)sem_wait(&f_Remote_client_sem);

    /*########## Perform request ###############*/
    /* Add handles to the queue */
    l_status = HTTP_API_ASYNC_Perform(queueHandle,
                                      http_session_hdl,
                                      HTTPSERVER_Test_httpAsyncCb,
                                      (void *)&userData);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_ASYNC_Perform failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* Wait for async callback to be called : meaning end of the download.*/
    (void)sem_wait(&f_HTTP_Async_cb_sem);

    /*########## Check http return code ###############*/
    l_status = HTTP_API_GetInfo(http_session_hdl,HTTP_API_INFO_RESPONSE_CODE, &http_code);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_GetInfo failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);
    CU_ASSERT_EQUAL(200,http_code);

    /*########## Terminate HTTP client ###############*/
    HTTP_API_SessionDestroy(http_session_hdl);

    l_status = HTTP_API_ASYNC_DestroyQueue(queueHandle);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_ASYNC_DestroyQueue failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* Terminate the asynchronous interface */
    l_status = HTTP_API_ASYNC_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_ASYNC_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionDestroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    my_printf(("Leaving TestHttpserver_remote_client_Thread\n"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

static void *TestHttpserver_remote_client_Thread_Sync_Connection_Close(void *args)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_Handle_t * http_session_hdl = NULL;
    char * my_user_data = HTTPSERVER_BODY;
    int http_code = 0;
    char * uri = "http://"IP_ADDRESS":"PORT_STR""URI"";
    HTTP_API_Slist_t * HeaderSlist = NULL;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_Sync_Connection_Close"));
    my_printf(("TestHttpserver_remote_client_Thread_Sync_Connection_Close\n"));
    my_printf(("=========================================================\n"));
    my_printf(("\n"));

    (void)args;

    /*########## Prepare HTTP client ###############*/
    l_status = HTTP_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    http_session_hdl = HTTP_API_SessionCreate();
    if(NULL == http_session_hdl)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionCreate failed  (status : %#x)",l_status));
    }
    CU_ASSERT_NOT_EQUAL(NULL,http_session_hdl);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_URL, uri);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PORT, PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEFUNCTION, HTTPSERVER_Test_http_write_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEDATA, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HEADERFUNCTION, HTTPSERVER_Test_http_header_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEHEADER, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_TIMEOUT, DL_TIMEOUT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PROGRESSFUNCTION, HTTPSERVER_Test_http_progress_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PROGRESSDATA, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_NOPROGRESS, 0);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_VERBOSE, 1);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_DEBUGFUNCTION, HTTPSERVER_Test_http_debug_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_ERRORBUFFER, errorBuffer);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTPAUTH, HTTP_API_AUTH_DIGEST);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_USERPWD, ""USERNAME":"PASSWD"");
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    HeaderSlist = HTTP_API_SlistAppend(HeaderSlist,
                                       "Connection: close");
    if(NULL == HeaderSlist)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SlistAppend failed"));
    }
    CU_ASSERT_NOT_EQUAL(NULL,HeaderSlist);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTPHEADER, HeaderSlist);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* Wait for API client to be ready */
    (void)sem_wait(&f_Remote_client_sem);

    /*########## Perform request ###############*/
    l_status = HTTP_API_Perform(http_session_hdl);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Perform failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /*########## Check http return code ###############*/
    l_status = HTTP_API_GetInfo(http_session_hdl,HTTP_API_INFO_RESPONSE_CODE, &http_code);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_GetInfo failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);
    CU_ASSERT_EQUAL(200,http_code);

    /*########## Terminate HTTP client ###############*/
    HTTP_API_SlistFreeAll(HeaderSlist);
    HTTP_API_SessionDestroy(http_session_hdl);
    l_status = HTTP_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionDestroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    my_printf(("Leaving TestHttpserver_remote_client_Thread\n"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

static void *TestHttpserver_remote_client_Thread_Sync_Resquest_With_Authorization_Header(void *args)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_Handle_t * http_session_hdl = NULL;
    char * my_user_data = HTTPSERVER_BODY;
    int http_code = 0;
    char * uri = "http://"IP_ADDRESS":"PORT_STR""URI"";
    HTTP_API_Slist_t * HeaderSlist = NULL;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_Sync_Resquest_With_Authorization_Header"));
    my_printf(("TestHttpserver_remote_client_Thread_Sync_Resquest_With_Authorization_Header\n"));
    my_printf(("===========================================================================\n"));
    my_printf(("\n"));

    (void)args;

    /*########## Prepare HTTP client ###############*/
    l_status = HTTP_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    http_session_hdl = HTTP_API_SessionCreate();
    if(NULL == http_session_hdl)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionCreate failed  (status : %#x)",l_status));
    }
    CU_ASSERT_NOT_EQUAL(NULL,http_session_hdl);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_URL, uri);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PORT, PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEFUNCTION, HTTPSERVER_Test_http_write_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEDATA, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HEADERFUNCTION, HTTPSERVER_Test_http_header_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEHEADER, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_TIMEOUT, DL_TIMEOUT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PROGRESSFUNCTION, HTTPSERVER_Test_http_progress_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PROGRESSDATA, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_NOPROGRESS, 0);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_VERBOSE, 1);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_DEBUGFUNCTION, HTTPSERVER_Test_http_debug_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_ERRORBUFFER, errorBuffer);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTPAUTH, HTTP_API_AUTH_DIGEST);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_USERPWD, ""USERNAME":"PASSWD"");
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    HeaderSlist = HTTP_API_SlistAppend(HeaderSlist,
                                       "Authorization: Digest username=\""USERNAME"\", realm=\""REALM"\", nonce=\"a271a57db6d657add53a16be212e0a14\", uri=\"/test_uri\", algorithm=MD5, qop=auth, nc=00000001, cnonce=\"1571c529029c02f5\", response=\"59a8df18f95f5c55fdc1289a39fab40c\"\r\n");
    if(NULL == HeaderSlist)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SlistAppend failed"));
    }
    CU_ASSERT_NOT_EQUAL(NULL,HeaderSlist);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTPHEADER, HeaderSlist);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* Wait for API client to be ready */
    (void)sem_wait(&f_Remote_client_sem);

    /*########## Perform request ###############*/
    l_status = HTTP_API_Perform(http_session_hdl);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Perform failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /*########## Check http return code : authentication should fail in this test ###############*/
    l_status = HTTP_API_GetInfo(http_session_hdl,HTTP_API_INFO_RESPONSE_CODE, &http_code);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_GetInfo failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);
    CU_ASSERT_EQUAL(400,http_code);

    /*########## Terminate HTTP client ###############*/
    HTTP_API_SlistFreeAll(HeaderSlist);
    HTTP_API_SessionDestroy(http_session_hdl);
    l_status = HTTP_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionDestroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* Post remote client sem */
    (void)sem_post(&f_API_client_thread_sem);

    my_printf(("Leaving TestHttpserver_remote_client_Thread\n"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

static void *TestHttpserver_remote_client_Thread_Authentication_And_Alias(void *args)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_Handle_t * http_session_hdl = NULL;
    char * my_user_data = NULL;
    int http_code = 0;
    char * uri = "http://"IP_ADDRESS":"PORT_STR""URI_WITH_ALIAS"";
    struct stat buf_stat;
    int result = -1;
    size_t filelen = 0U;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_Authentication_And_Alias"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("TestHttpserver_remote_client_Thread_Authentication_And_Alias"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    (void)args;

    /*########## Prepare HTTP client ###############*/
    l_status = HTTP_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    http_session_hdl = HTTP_API_SessionCreate();
    if(NULL == http_session_hdl)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionCreate failed  (status : %#x)",l_status));
    }
    CU_ASSERT_NOT_EQUAL(NULL,http_session_hdl);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_URL, uri);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PORT, PORT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEFUNCTION, HTTPSERVER_Test_http_write_cb2);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEDATA, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HEADERFUNCTION, HTTPSERVER_Test_http_header_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_WRITEHEADER, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_TIMEOUT, DL_TIMEOUT);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PROGRESSFUNCTION, HTTPSERVER_Test_http_progress_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_PROGRESSDATA, my_user_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_NOPROGRESS, 0);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_VERBOSE, 1);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_DEBUGFUNCTION, HTTPSERVER_Test_http_debug_cb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_ERRORBUFFER, errorBuffer);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_HTTPAUTH, HTTP_API_AUTH_DIGEST);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_USERPWD, ""USERNAME":"PASSWD"");
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* Wait for API client to be ready */
    (void)sem_wait(&f_Remote_client_sem);

    /*########## Perform request ###############*/
    l_status = HTTP_API_Perform(http_session_hdl);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Perform failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /*########## Check http return code ###############*/
    l_status = HTTP_API_GetInfo(http_session_hdl,HTTP_API_INFO_RESPONSE_CODE, &http_code);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_GetInfo failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);
    CU_ASSERT_EQUAL(200,http_code);

    /*######### Check the size of received data #############*/
    /* Get the length of data */
    (void)memset(&buf_stat,0,sizeof(struct stat));
    result = stat(f_filename_alias,&buf_stat);
    if(0 != result)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot stat test file  (errno : %d)",errno));
    }
    CU_ASSERT_EQUAL(0,result);

    filelen = (size_t)(buf_stat.st_size);
    CU_ASSERT_EQUAL(filelen,f_size_dl);

    /*########## Terminate HTTP client ###############*/
    HTTP_API_SessionDestroy(http_session_hdl);
    l_status = HTTP_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionDestroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    my_printf(("Leaving TestHttpserver_remote_client_Thread_Authentication_And_Alias\n"));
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

    f_conn = conn;

    f_cb_status = cb_status;

    /* Post API client cb sem */
    (void)sem_post(&f_API_client_thread_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

static size_t HTTPSERVER_Test_http_header_cb(char *buffer,
                                             size_t size,
                                             size_t nitems,
                                             void *outstream)
{
    size_t len = 0U;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_http_header_cb"));

    (void)buffer;
    (void)outstream;

    /*HTTPSERVER_TEST_DIAG_LOG_PARAMS(("header : \n%s",buffer));*/

    len = size * nitems;

    return len;
}

static size_t HTTPSERVER_Test_http_write_cb(char *buffer,
                                            size_t size,
                                            size_t nitems,
                                            void *outstream)
{
    size_t len = 0U;
    int comp = -1;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_http_write_cb"));

    HTTPSERVER_TEST_DIAG_LOG_PARAMS(("buffer : \n%s",buffer));

    (void)buffer;
    (void)outstream;

    comp = strcmp(HTTPSERVER_BODY,buffer);
    CU_ASSERT_EQUAL(0,comp);

    len = size * nitems;

    return len;
}

static size_t HTTPSERVER_Test_http_write_cb2(char *buffer,
                                             size_t size,
                                             size_t nitems,
                                             void *outstream)
{
    size_t len = 0U;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_http_write_cb2"));

    (void)buffer;
    (void)outstream;

    len = size * nitems;

    f_size_dl += len;

    return len;
}

static int HTTPSERVER_Test_http_progress_cb(void *clientp,
                                            double dltotal,
                                            double dlnow,
                                            double ultotal,
                                            double ulnow)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_http_progress_cb"));

    (void)clientp;
    (void)dltotal;
    (void)dlnow;
    (void)ultotal;
    (void)ulnow;

    HTTPSERVER_TEST_DIAG_LOG_INFO(("Progress CB. %f bytes received. Total bytes to download = %f", dlnow, dltotal));

    return 0;
}

static size_t HTTPSERVER_Test_http_debug_cb(HTTP_API_Handle_t *handle,
                                            HTTP_API_DebugInfoType_t infoType,
                                            char *info,
                                            size_t size,
                                            void *userData)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_http_debug_cb"));

    (void)handle;   /* MISRA */
    (void)userData; /* MISRA */
    (void)info;

    HTTPSERVER_TEST_DIAG_LOG_PARAMS(("[cURL> %s", info));

    return size;
}

static void HTTPSERVER_Test_httpAsyncCb(HTTP_API_Handle_t *sessionHandle,
                                        HTTP_API_ASYNC_Event_t event,
                                        SYSTEM_STATUS status,
                                        void *userData)
{
    bool test = false;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_httpAsyncCb"));
    HTTPSERVER_TEST_DIAG_LOG_PARAMS(("session Handle %p, event : %u, status : %#x, userData : %p",sessionHandle,event,status,userData));

    (void)userData;
    (void)sessionHandle;

    HTTPSERVER_TEST_DIAG_LOG_INFO(("Event %u, \t Expected event %u", (uint32_t)event, (uint32_t)((httpserverTestAsyncData_t *)userData)->event));
    test = (event == ((httpserverTestAsyncData_t *)userData)->event);
    CU_ASSERT_EQUAL(true,test);

    HTTPSERVER_TEST_DIAG_LOG_INFO(("System Status %#x, \t Expected System Status %#x", status, ((httpserverTestAsyncData_t *)userData)->status));
    test = (status == ((httpserverTestAsyncData_t *)userData)->status);
    CU_ASSERT_EQUAL(true,test);

    (void)sem_post(&f_HTTP_Async_cb_sem);
}
