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
#include <test_parallel_download_httpserver_API.h>
#include <systemutil_ctx.h>
#include <semaphore.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#define URI              "/NDS/files/discovery-1.jpg"
#define IP_ADDRESS       "127.0.0.1"
#define PORT_STR         "8080"
#define DL_TIMEOUT       10U
#define PORT             8080U
#define HTTPSERVER_TESTS_NB_ITERATIONS    2000
#define NB_REQ 10U
/* Lighttpd does not support the header Expect: 100-continue
 * Libcurl necessarly send a header Expect: 100-continue
 * So, post requests with postfields larger than 1024U will fail between HTTP and HTTPSERVER*/
#define POSTFIELDSIZE    500U

#define USERNAME         "GpjATNWdUyGlk/y2lT0jZLP+yWM="
#define PASSWD           "GffTg04H94Ynk4rI6JfGNMgRA0U="
#define REALM            "panorama"

/*-----------------------------static vars-----------------------------*/
static SYSTEMUTIL_CTX_Context gHttpserver_test_Ctx;
static sem_t f_Req_rcv_sem;
static sem_t f_Conn_read_sem;
static sem_t f_Remote_client_sem;
static HTTPSERVER_API_Connection_t f_conn = 0U;
static HTTPSERVER_API_CB_STATUS_t f_cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;
static char errorBuffer[1000];
static size_t f_size_dl = 0U;
static char * f_filename = "/NDS/files/discovery-1.jpg";
/*----------------------------------------------------------------------------*/
/*-----------------------------static functions-----------------------------*/
static void *TestHttpserver_remote_client_Thread_GET_Sync(void *args);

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

/*----------------------------------------------------------------------------*/

/*----------------------HTTPSERVER_API_tests----------------------------------*/

void HTTPSERVER_API_Test_Parallel_Download_GET(void)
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
    SYSTEMUTIL_THR_Thread_t httpserver_remote_client_threads[NB_REQ];
    int j = 0;
    unsigned int i = 0U;
    char realm[] = REALM;
    char user[] = USERNAME;
    char pass[] = PASSWD;
    HTTPSERVER_API_Connection_t l_conn = 0U;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Parallel_Download_GET"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_Parallel_Download_GET\n"));
    my_printf(("##################################################\n"));
    my_printf(("\n"));

    (void)f_size_dl;

    /* Init vars */
    l_status = HTTPSERVER_API_STATUS_OK;
    pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
    handle = 0;
    body = NULL;
    bodylen = 0U;
    fd = -1;
    result = -1;
    read_count = -1;
    test = false;
    f_size_dl = 0U;

    /*########## Init part ###############*/

    /* Init all the semaphores */
    (void)sem_init(&f_Remote_client_sem,
                   0,
                   0U);
    (void)sem_init(&f_Req_rcv_sem,
                   0,
                   0U);
    (void)sem_init(&f_Conn_read_sem,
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

    l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag, false);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag, realm);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag, user);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag, pass);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    (void)SYSTEMUTIL_THR_Init();

    (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                       HTTPSERVER_TEST_UTIL_malloc,
                                       HTTPSERVER_TEST_UTIL_free,
                                       HTTPSERVER_TEST_UTIL_PrintMsg,
                                       HTTPSERVER_TEST_UTIL_PrintErrFunc);

    for (i = 0U ; i < NB_REQ; i++)
    {
        /* Launch the remote client thread */


        (void)SYSTEMUTIL_THR_InitThreadParam(&httpserver_remote_client_threads[i]);


        (void)SYSTEMUTIL_THR_SetDetachState(&httpserver_remote_client_threads[i],
                                            SYSTEMUTIL_THR_STATE_JOINABLE);

        (void)SYSTEMUTIL_THR_Create(&httpserver_remote_client_threads[i],
                                    "REMOTE_CLIENT_THREAD",
                                    TestHttpserver_remote_client_Thread_GET_Sync,
                                    NULL,
                                    gHttpserver_test_Ctx);

    }

    /* Register pbag */
    l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /*########## STEP 1 : Let the remote client send a request ###############*/
    /* Post remote client sem */
    for (i = 0U ; i < NB_REQ; i++)
    {
        (void)sem_post(&f_Remote_client_sem);
    }

    for(j = 0; j < HTTPSERVER_TESTS_NB_ITERATIONS ; j++)
    {
        f_size_dl = 0U;

        /*########## STEP 2 : Wait for the httpserver callback call with event request received ###############*/
        /* Wait for API client thread sem */
        (void)sem_wait(&f_Req_rcv_sem);
        l_conn = f_conn;
        CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED,f_cb_status);
        (void)sem_post(&f_Conn_read_sem);

        (void)usleep(10000U);

        /*########## STEP 3 : Send a response to the remote client ###############*/
        /*  Open a file and read it to a buffer, then pass it to the API */
        fd = open(f_filename,
                  O_RDONLY);
        if(-1 == fd)
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot open test file  (errno : %d)",errno));
        }

        /* Get the length of data */
        (void)memset(&buf_stat,0,sizeof(struct stat));
        result = stat(f_filename,&buf_stat);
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
        l_status = HTTPSERVER_API_SendBody(l_conn,
                                           (uint8_t *)"",
                                           (size_t)0U,
                                           200U);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed  (status : %#x)",l_status));
            CU_ASSERT_EQUAL(true,false);
        }
        CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
#if 0
        /*########## STEP 4 : Wait for the httpserver callback call with event response sent ###############*/
        /* Wait for API client thread sem */
        (void)sem_wait(&f_API_client_thread_sem);

        CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_RESPONSE_SENT,f_cb_status);
#endif
        /* Free the allocated buffer */
        l_status = HTTPSERVER_TEST_UTIL_free(body);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_TEST_UTIL_free failed  (status : %#x)",l_status));
        }
        test = SYSTEM_STATUS_IS_OK(l_status);
        CU_ASSERT_EQUAL(true,test);

    }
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

    for (i = 0U ; i < NB_REQ; i++)
    {
        /* Wait here for the remote client */
        (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_threads[i],
                                  (void *)&handle);
    }

    /* Term */
    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /* Destroy all the semaphores */
    (void)sem_destroy(&f_Remote_client_sem);
    (void)sem_destroy(&f_Req_rcv_sem);
    (void)sem_destroy(&f_Conn_read_sem);

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/

static void *TestHttpserver_remote_client_Thread_GET_Sync(void *args)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_Handle_t * http_session_hdl = NULL;
    char * my_user_data = NULL;
    int http_code = 0;
    char * uri = "http://"IP_ADDRESS":"PORT_STR""URI"";
    struct stat buf_stat;
    int result = -1;
    int j = 0;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_GET_Sync"));
    my_printf(("TestHttpserver_remote_client_Thread_GET_Sync\n"));
    my_printf(("==================================================\n"));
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

    for(j = 0; j < (int)(((uint32_t)HTTPSERVER_TESTS_NB_ITERATIONS/(uint32_t)NB_REQ)) ; j++)
    {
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
        result = stat(f_filename,&buf_stat);
        if(0 != result)
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot stat test file  (errno : %d)",errno));
        }
        CU_ASSERT_EQUAL(0,result);

    }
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

/************Callbacks ***********************************************************/

static void HTTPSERVER_Test_Uri_CB(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Uri_CB"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("conn : %p, cb_status : %d, user_data : %p\n",conn,cb_status,user_data));

    (void)user_data;



    f_cb_status = cb_status;
    if (cb_status == HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED)
    {
        f_conn = conn;
        /* Post API client cb sem */
        (void)sem_post(&f_Req_rcv_sem);

        (void)sem_wait(&f_Conn_read_sem);
    }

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

    HTTPSERVER_TEST_DIAG_LOG_INFO(("Progress CB. %f bytes received. Total bytes to download = %f\n", dlnow, dltotal));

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
    if (infoType == HTTP_API_DEBUG_INFO_TEXT)
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("[cURL> %s\n", info));
    }

    return size;
}
