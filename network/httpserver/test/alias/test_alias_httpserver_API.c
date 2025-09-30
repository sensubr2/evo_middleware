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
#include <test_alias_httpserver_API.h>
#include <systemutil_ctx.h>
#include <semaphore.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <systemtime.h>

#define URI_WITH_ALIAS_BASE             "/NDS/alias/"
#define URI_WITH_ALIAS             "/NDS/alias/discovery-1.jpg"
#define IP_ADDRESS                 "127.0.0.1"
#define PORT_STR                   "8080"
#define DL_TIMEOUT                 60U
#define PORT                       8080U
#define ALIAS                      "/alias"
#define PATH_TO_ALIAS              "/files/subfolder"
#define URI_ALIAS                  "/NDS/files/subfolder/discovery-1.jpg"
#define URI_ALIAS_PATTERN_1        "/NDS/files/*"

/* Lighttpd does not support the header Expect: 100-continue
 * Libcurl necessarly send a header Expect: 100-continue
 * So, post requests with postfields larger than 1024U will fail between HTTP and HTTPSERVER*/
#define POSTFIELDSIZE    500U

/*-----------------------------static vars-----------------------------*/
static char postFieldBuff[POSTFIELDSIZE];
static SYSTEMUTIL_CTX_Context gHttpserver_test_Ctx;
static sem_t f_Remote_client_sem;
static sem_t f_API_client_thread_sem;
static HTTPSERVER_API_Connection_t f_conn = 0U;
static HTTPSERVER_API_CB_STATUS_t f_cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;
static char errorBuffer[1000];
static size_t f_size_dl = 0U;
static const char * f_filename_alias = "/NDS/files/subfolder/discovery-1.jpg";
/*----------------------------------------------------------------------------*/
/*-----------------------------static functions-----------------------------*/
static void HTTPSERVER_API_Test_Alias_General(char * alias,
                                              char * path_to_alias,
                                              HTTPSERVER_API_Uri_CB_t httpserver_uri_cb,
                                              char * uri,
                                              char * ipaddr,
                                              uint16_t port,
                                              void *(*http_client_routine) (void *arg));

static void *TestHttpserver_remote_client_Thread_GET_Sync(void *args);

static void *TestHttpserver_remote_client_Thread_POST_Sync(void *args);

static void *TestHttpserver_remote_client_Thread_HEAD_Sync(void *args);

static SYSTEM_STATUS TestHttpserver_Set_HTTP_Opt(HTTP_API_Handle_t * handle,
                                                 char * uri,
                                                 uint16_t port,
                                                 long nobody,
                                                 HTTP_API_WriteCallback_t writecb,
                                                 void * writecb_data,
                                                 HTTP_API_WriteCallback_t headercb,
                                                 void * headercb_data,
                                                 uint32_t timeout,
                                                 HTTP_API_ProgressCallback_t progresscb,
                                                 void * progresscb_data,
                                                 long noprogress,
                                                 long verbose,
                                                 HTTP_API_DebugCallback_t debugcb,
                                                 char * errbuffer);

static size_t HTTPSERVER_Test_http_header_cb(char *buffer,
                                             size_t size,
                                             size_t nitems,
                                             void *outstream);

static size_t HTTPSERVER_Test_http_header_cb_head(char *buffer,
                                                  size_t size,
                                                  size_t nitems,
                                                  void *outstream);

static size_t HTTPSERVER_Test_http_write_cb(char *buffer,
                                            size_t size,
                                            size_t nitems,
                                            void *outstream);

static int HTTPSERVER_Test_http_progress_cb(void *clientp,
                                            double dltotal,
                                            double dlnow,
                                            double ultotal,
                                            double ulnow);

static int HTTPSERVER_Test_http_debug_cb(HTTP_API_Handle_t *handle,
                                         HTTP_API_DebugInfoType_t infoType,
                                         char *info,
                                         size_t size,
                                         void *userData);

static void HTTPSERVER_Test_Uri_CB(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data);

/*----------------------------------------------------------------------------*/

/*----------------------HTTPSERVER_API_tests----------------------------------*/

void HTTPSERVER_API_Test_Alias_GET(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Alias_GET"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPSERVER_API_Test_Alias_GET"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    HTTPSERVER_API_Test_Alias_General(ALIAS,
                                      PATH_TO_ALIAS,
                                      NULL,
                                      NULL,
                                      IP_ADDRESS,
                                      PORT,
                                      TestHttpserver_remote_client_Thread_GET_Sync);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Test_Alias_POST(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Alias_POST"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPSERVER_API_Test_Alias_POST"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    HTTPSERVER_API_Test_Alias_General(ALIAS,
                                      PATH_TO_ALIAS,
                                      NULL,
                                      NULL,
                                      IP_ADDRESS,
                                      PORT,
                                      TestHttpserver_remote_client_Thread_POST_Sync);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Test_Alias_HEAD(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Alias_HEAD"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPSERVER_API_Test_Alias_HEAD"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    HTTPSERVER_API_Test_Alias_General(ALIAS,
                                      PATH_TO_ALIAS,
                                      NULL,
                                      NULL,
                                      IP_ADDRESS,
                                      PORT,
                                      TestHttpserver_remote_client_Thread_HEAD_Sync);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);

}

void HTTPSERVER_API_Test_Alias_And_Callback(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Alias_And_Callback"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPSERVER_API_Test_Alias_And_Callback"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    HTTPSERVER_API_Test_Alias_General(ALIAS,
                                      PATH_TO_ALIAS,
                                      HTTPSERVER_Test_Uri_CB,
                                      URI_ALIAS,
                                      IP_ADDRESS,
                                      PORT,
                                      TestHttpserver_remote_client_Thread_GET_Sync);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Test_Alias_And_Callback_With_Pattern(void)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Alias_And_Callback_With_Pattern"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPSERVER_API_Test_Alias_And_Callback_With_Pattern"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    HTTPSERVER_API_Test_Alias_General(ALIAS,
                                      PATH_TO_ALIAS,
                                      HTTPSERVER_Test_Uri_CB,
                                      URI_ALIAS_PATTERN_1,
                                      IP_ADDRESS,
                                      PORT,
                                      TestHttpserver_remote_client_Thread_GET_Sync);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/

static void HTTPSERVER_API_Test_Alias_General(char * alias,
                                              char * path_to_alias,
                                              HTTPSERVER_API_Uri_CB_t httpserver_uri_cb,
                                              char * uri,
                                              char * ipaddr,
                                              uint16_t port,
                                              void *(*http_client_routine) (void *arg))
{

    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    int handle = 0;
    char * body = NULL;
    uint32_t bodylen = 0U;
    int fd = -1;
    struct stat buf_stat;
    int result = -1;
    int read_count = -1;
    bool test = false;
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Alias_General"));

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
    l_status = HTTPSERVER_API_PBAG_SetParam_Alias(pbag,
                                                  alias);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Alias failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(pbag,
                                                          path_to_alias);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Path_to_Alias failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    if(NULL != httpserver_uri_cb)
    {
        l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                                      (HTTPSERVER_API_Uri_CB_t) httpserver_uri_cb);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
        }
        CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
    }


    if(NULL != uri)
    {
        l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                                    uri);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
        }
        CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
    }


    l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                   ipaddr);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                                 port);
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
                                http_client_routine,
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

    if(NULL == httpserver_uri_cb)
    {
        goto end;
    }

    /*########## STEP 2 : Wait for the httpserver callback call with event request received ###############*/
    /* Wait for API client thread sem */
    (void)sem_wait(&f_API_client_thread_sem);

    CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED,f_cb_status);

    /*########## STEP 3 : Send a response to the remote client ###############*/
    /*  Open a file and read it to a buffer, then pass it to the API */
    fd = open(f_filename_alias,
              O_RDONLY);
    if(-1 == fd)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot open test file  (errno : %d)",errno));
    }

    /* Get the length of data */
    (void)memset(&buf_stat,0,sizeof(struct stat));
    result = stat(f_filename_alias,&buf_stat);
    if(0 != result)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot stat test file  (errno : %d)",errno));
    }
    CU_ASSERT_EQUAL(0,result);

    /* Alloc a buffer from the size of the file */
    bodylen = (uint32_t)(buf_stat.st_size);
    body = HTTPSERVER_TEST_UTIL_malloc(bodylen);
    if(NULL == body)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot allocate memory !!!"));
    }
    CU_ASSERT_NOT_EQUAL(NULL,body);

    /* Read the file in the buffer */
    read_count = read(fd,
                      body,
                      (size_t)bodylen);
    if(read_count != (int)bodylen)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("read_count : %d different from bodylen : %d",read_count,bodylen));
    }
    CU_ASSERT_EQUAL(read_count,(int)bodylen);

    /* Close the file */
    result = close(fd);
    if(-1 == result)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot close test file  (errno : %d)",errno));
    }
    CU_ASSERT_NOT_EQUAL(-1,result);

    /* Send the buffer */
    l_status = HTTPSERVER_API_SendBody(f_conn,
                                       (uint8_t *)body,
                                       (size_t)bodylen,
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

    /* Free the allocated buffer */
    l_status = HTTPSERVER_TEST_UTIL_free(body);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_TEST_UTIL_free failed  (status : %#x)",l_status));
    }
    test = SYSTEM_STATUS_IS_OK(l_status);
    CU_ASSERT_EQUAL(true,test);

    end:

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

static void *TestHttpserver_remote_client_Thread_GET_Sync(void *args)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_Handle_t * http_session_hdl = NULL;
    char * my_user_data = NULL;
    int http_code = 0;
    char * uri = "http://"IP_ADDRESS":"PORT_STR""URI_WITH_ALIAS"";
    struct stat buf_stat;
    int result = -1;
    size_t filelen = 0U;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_GET_Sync"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("TestHttpserver_remote_client_Thread_GET_Sync"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    (void)args;
    f_size_dl = 0U;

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
    if(filelen != f_size_dl)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("filelen : %u is different from f_size_dl : %u",filelen,f_size_dl));
    }
    CU_ASSERT_EQUAL(filelen,f_size_dl);

    /*########## Terminate HTTP client ###############*/
    HTTP_API_SessionDestroy(http_session_hdl);
    l_status = HTTP_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionDestroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    HTTPSERVER_TEST_DIAG_LOG_INFO(("Leaving TestHttpserver_remote_client_Thread_GET_Sync"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

static void *TestHttpserver_remote_client_Thread_POST_Sync(void *args)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_Handle_t * http_session_hdl = NULL;
    char * my_user_data = NULL;
    int http_code = 0;
    char * uri = "http://"IP_ADDRESS":"PORT_STR""URI_WITH_ALIAS"";
    struct stat buf_stat;
    int result = -1;
    size_t filelen = 0U;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_POST_Sync"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("TestHttpserver_remote_client_Thread_POST_Sync"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    (void)args;
    f_size_dl = 0U;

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

    memset(postFieldBuff, 0x55, (size_t)POSTFIELDSIZE);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_POST, 1);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_POSTFIELDS, postFieldBuff);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* If POSTFIELDSIZE >= 1024, a Expect: 100-continue header will be issued by the libcurl.
     * Currently, lighttpd does not correctly manage this use case : Postfield data are not retrieved in this case.
     * */
    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_POSTFIELDSIZE, POSTFIELDSIZE);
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

    HTTPSERVER_TEST_DIAG_LOG_INFO(("Leaving TestHttpserver_remote_client_Thread_POST_Sync"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

#define HTTPSERVER_TEST_EXPOSED_EXT_NBR 3
#define HTTPSERVER_TEST_DENIED_EXT_NBR 1
static void *TestHttpserver_remote_client_Thread_HEAD_Sync(void *args)
{

    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_Handle_t * http_session_hdl = NULL;
    char * my_user_data = NULL;
    int http_code = 0;
    char uri[128] = {0};
    int ext = 0;
    char* exposed_files[HTTPSERVER_TEST_EXPOSED_EXT_NBR]={"document.doc", "discovery-1.jpg", "text.txt"};
    char filename[128] = {0};
    struct stat buf_stat;
    int result = -1;
    int fd = -1;
    size_t filelen = 0U;
    SYSTEMTIME_TIMEDATE timedate = SYSTEMTIME_TIMEDATE_INVALID;
    char c = '\0';
    int l_errno = -1;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_HEAD_Sync"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("TestHttpserver_remote_client_Thread_HEAD_Sync"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    (void)args;
    f_size_dl = 0U;

    /*########## PREPARE THE TEST FILE  ###############*/
    for (ext = 0; ext < HTTPSERVER_TEST_EXPOSED_EXT_NBR; ext++)
    {
       (void)snprintf(filename, sizeof(filename), "/NDS/files/subfolder/%s", exposed_files[ext]);
       /* Modify the last modify time of the file to get the time reference of the box */
       fd = open(filename,
                 O_RDWR);
       if(-1 == fd)
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot modify last modify time for test file (errno : %d)",errno));
          goto end;
       }

       if(-1 == read(fd,&c,1U))
       {
          l_errno = errno;
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot modify last modify time for test file (errno : %d)",l_errno));
          (void)close(fd);
          CU_ASSERT_EQUAL(true,false);
          goto end;
       }

       HTTPSERVER_TEST_DIAG_LOG_INFO(("Got character: %c",c));

       if(-1 == write(fd,&c,1U))
       {
          l_errno = errno;
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot modify last modify time for test file (errno : %d)",l_errno));
          (void)close(fd);
          CU_ASSERT_EQUAL(true,false);
          goto end;
       }

       if(0 != close(fd))
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot close test file (errno : %d)",errno));
          CU_ASSERT_EQUAL(true,false);
          goto end;
       }
    }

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

    l_status = TestHttpserver_Set_HTTP_Opt(http_session_hdl,
                                           "http://www.google.com",
                                           PORT,
                                           1,
                                           HTTPSERVER_Test_http_write_cb,
                                           my_user_data,
                                           HTTPSERVER_Test_http_header_cb_head,
                                           my_user_data,
                                           DL_TIMEOUT,
                                           HTTPSERVER_Test_http_progress_cb,
                                           my_user_data,
                                           0,
                                           1,
                                           HTTPSERVER_Test_http_debug_cb,
                                           errorBuffer);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("TestHttpserver_Set_HTTP_Opt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_TIMECONDITION, HTTP_API_TIMECOND_IFMODSINCE);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status = SYSTEMTIME_GetTime(&timedate);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(SYSTEMTIME_STATUS_OK,l_status);

    /* The time in seconds since 1 Jan 1970 */
    HTTPSERVER_TEST_DIAG_LOG_INFO(("Current time is : %u",timedate));

    l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_TIMEVALUE, timedate);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    /* Wait for API client to be ready */
    (void)sem_wait(&f_Remote_client_sem);

    /*########## 1 Perform request ###############*/
    for(ext = 0; ext<HTTPSERVER_TEST_EXPOSED_EXT_NBR; ext++)
    {
       (void)snprintf(filename, sizeof(filename), "/NDS/files/subfolder/%s", exposed_files[ext]);

       (void)snprintf(uri, sizeof(uri), "http://"IP_ADDRESS":"PORT_STR""URI_WITH_ALIAS_BASE"%s", exposed_files[ext]);
       l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_URL, uri);
       if(!SYSTEM_STATUS_IS_OK(l_status))
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt(URL) failed  (status : %#x)",l_status));
       }
       CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

       l_status = HTTP_API_Perform(http_session_hdl);
       if(!SYSTEM_STATUS_IS_OK(l_status))
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Perform failed  (status : %#x)",l_status));
       }
       CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

       /*########## 1 Check http return code ###############*/
       l_status = HTTP_API_GetInfo(http_session_hdl,HTTP_API_INFO_RESPONSE_CODE, &http_code);
       if(!SYSTEM_STATUS_IS_OK(l_status))
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_GetInfo failed  (status : %#x)",l_status));
       }
       CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);
       CU_ASSERT_EQUAL(304,http_code);

       /*######### 1 Check the size of received data #############*/
       /* Get the length of data */
       (void)memset(&buf_stat,0,sizeof(struct stat));
       result = stat(filename,&buf_stat);
       if(0 != result)
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot stat test file  (errno : %d)",errno));
       }
       CU_ASSERT_EQUAL(0,result);

       filelen = (size_t)(buf_stat.st_size);
       if(filelen == f_size_dl)
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("filelen and f_size_dl are equal and should not: %u",f_size_dl));
       }
       CU_ASSERT_NOT_EQUAL(filelen,f_size_dl);

       f_size_dl = 0U;
    }

    /*########## 2 Perform request ###############*/

    /* Move current time to T+1 secs */
    (void)sleep(1U);

    for (ext = 0; ext < HTTPSERVER_TEST_EXPOSED_EXT_NBR; ext++)
    {
       (void)snprintf(filename, sizeof(filename), "/NDS/files/subfolder/%s", exposed_files[ext]);
       /* Modify the last modify time of the file */
       fd = open(filename,
                 O_RDWR);
       if(-1 == fd)
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot modify last modify time for test file (errno : %d)",errno));
          goto end;
       }

       if(-1 == read(fd,&c,1U))
       {
          l_errno = errno;
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot modify last modify time for test file (errno : %d)",l_errno));
          (void)close(fd);
          CU_ASSERT_EQUAL(true,false);
          goto end;
       }

       HTTPSERVER_TEST_DIAG_LOG_INFO(("Got character: %c",c));

       if(-1 == write(fd,&c,1U))
       {
          l_errno = errno;
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot modify last modify time for test file (errno : %d)",l_errno));
          (void)close(fd);
          CU_ASSERT_EQUAL(true,false);
          goto end;
       }

       if(0 != close(fd))
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot close test file (errno : %d)",errno));
          CU_ASSERT_EQUAL(true,false);
          goto end;
       }

       /* Reset the counter */
       f_size_dl = 0U;

       (void)snprintf(uri, sizeof(uri), "http://"IP_ADDRESS":"PORT_STR""URI_WITH_ALIAS_BASE"%s", exposed_files[ext]);
       l_status = HTTP_API_Setopt(http_session_hdl, HTTP_API_OPT_URL, uri);
       if(!SYSTEM_STATUS_IS_OK(l_status))
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt(URL) failed  (status : %#x)",l_status));
       }
       CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

       l_status = HTTP_API_Perform(http_session_hdl);
       if(!SYSTEM_STATUS_IS_OK(l_status))
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Perform failed  (status : %#x)",l_status));
       }
       CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

       /*########## 2 Check http return code ###############*/
       l_status = HTTP_API_GetInfo(http_session_hdl,HTTP_API_INFO_RESPONSE_CODE, &http_code);
       if(!SYSTEM_STATUS_IS_OK(l_status))
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_GetInfo failed  (status : %#x)",l_status));
       }
       CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);
       CU_ASSERT_EQUAL(200,http_code);

       /*######### 2 Check the size of received data #############*/
       /* Get the length of data */
       (void)memset(&buf_stat,0,sizeof(struct stat));
       result = stat(filename,&buf_stat);
       if(0 != result)
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot stat test file  (errno : %d)",errno));
       }
       CU_ASSERT_EQUAL(0,result);

       filelen = (size_t)(buf_stat.st_size);
       if(filelen != f_size_dl)
       {
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("filelen : %u is different from f_size_dl : %u",filelen,f_size_dl));
       }
       CU_ASSERT_EQUAL(filelen,f_size_dl);
    }

    /*########## Terminate HTTP client ###############*/
    end:

    HTTP_API_SessionDestroy(http_session_hdl);
    l_status = HTTP_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionDestroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    (void)l_errno;

    HTTPSERVER_TEST_DIAG_LOG_INFO(("Leaving TestHttpserver_remote_client_Thread_HEAD_Sync"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;

}

/************Callbacks ***********************************************************/
static SYSTEM_STATUS TestHttpserver_Set_HTTP_Opt(HTTP_API_Handle_t * handle,
                                                 char * uri,
                                                 uint16_t port,
                                                 long nobody,
                                                 HTTP_API_WriteCallback_t writecb,
                                                 void * writecb_data,
                                                 HTTP_API_WriteCallback_t headercb,
                                                 void * headercb_data,
                                                 uint32_t timeout,
                                                 HTTP_API_ProgressCallback_t progresscb,
                                                 void * progresscb_data,
                                                 long noprogress,
                                                 long verbose,
                                                 HTTP_API_DebugCallback_t debugcb,
                                                 char * errbuffer)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_Set_HTTP_Opt"));

    l_status = HTTP_API_Setopt(handle, HTTP_API_OPT_URL, uri);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_PORT, port);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_NOBODY, nobody);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_WRITEFUNCTION, writecb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_WRITEDATA, writecb_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_HEADERFUNCTION, headercb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_WRITEHEADER, headercb_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_TIMEOUT, timeout);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_PROGRESSFUNCTION, progresscb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_PROGRESSDATA, progresscb_data);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_NOPROGRESS, noprogress);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_VERBOSE, 1);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_DEBUGFUNCTION, debugcb);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    l_status |= HTTP_API_Setopt(handle, HTTP_API_OPT_ERRORBUFFER, errbuffer);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_Setopt failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    return l_status;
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

static size_t HTTPSERVER_Test_http_header_cb_head(char *buffer,
                                                  size_t size,
                                                  size_t nitems,
                                                  void *outstream)
{
    size_t len = 0U;
    char * ptr = NULL;
    int ret = -1;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_http_header_cb_head"));

    (void)buffer;
    (void)outstream;

    /*HTTPSERVER_TEST_DIAG_LOG_PARAMS(("header : \n%s",buffer));*/

    if(NULL != (ptr = strstr(buffer,"Content-Length: ")))
    {
        ptr += strlen("Content-Length: ");

        ret = sscanf(ptr,"%u",&f_size_dl);
        if(1 != ret)
        {
            HTTPSERVER_TEST_DIAG_LOG_INFO(("Cannot retrieve Content-Length header value"));
        }
    }

    len = size * nitems;

    return len;
}

static size_t HTTPSERVER_Test_http_write_cb(char *buffer,
                                            size_t size,
                                            size_t nitems,
                                            void *outstream)
{
    size_t len = 0U;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_http_write_cb"));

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

static int HTTPSERVER_Test_http_debug_cb(HTTP_API_Handle_t *handle,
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

    return (int)size;
}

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
