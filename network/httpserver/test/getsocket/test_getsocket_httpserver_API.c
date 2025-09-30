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
#include <test_getsocket_httpserver_API.h>
#include <systemutil_ctx.h>
#include <semaphore.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/socket.h>

#define URI              "/NDS/files/discovery-1.jpg"
#define IP_ADDRESS       "127.0.0.1"
#define PORT_STR         "8080"
#define DL_TIMEOUT       60U
#define PORT             8080U
#define GETSOCK_BUFFER_SIZE  1024U

/*-----------------------------static vars-----------------------------*/
static SYSTEMUTIL_CTX_Context gHttpserver_test_Ctx;
static sem_t f_API_client_thread_sem;
static sem_t f_Remote_client_sem;
static HTTPSERVER_API_Connection_t f_conn = 0U;
static HTTPSERVER_API_CB_STATUS_t f_cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;
static int f_socket = -1;
static char errorBuffer[1000];
static size_t f_size_dl = 0U;
static char * f_filename = "/NDS/files/discovery-1.jpg";
/*----------------------------------------------------------------------------*/
/*-----------------------------static functions-----------------------------*/
static void *TestHttpserver_remote_client_Thread_GET_Sync(void *args);

static void *TestHttpserver_remote_client_Thread_GET_Sync_ConnectionClose(void *args);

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

void HTTPSERVER_API_Test_GetSocket_GET(void)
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
    char header_buf[GETSOCK_BUFFER_SIZE] = "";
    size_t header_len = 0U;
    int flags = 0;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_GetSocket_GET"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_GetSocket_GET\n"));
    my_printf(("##################################################\n"));
    my_printf(("\n"));

    f_socket = -1;
    f_conn = 0U;
    f_cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;
    f_size_dl = 0U;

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
                                TestHttpserver_remote_client_Thread_GET_Sync,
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
    /* Wait for API client thread sem to be called by the API client CB in httpserver thread*/
    (void)sem_wait(&f_API_client_thread_sem);

    CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED,f_cb_status);


    /*########## STEP 3 : Send a response to the remote client ###############*/
    /*  Open a file and read it to a buffer the send it without calling httpserver api (get socket mode)*/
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

    /* Send data here */
    (void)memset(header_buf,0,GETSOCK_BUFFER_SIZE);
    (void)snprintf(header_buf,
                   GETSOCK_BUFFER_SIZE,
                   "HTTP/1.1 200 OK\r\n"
                   "Server: GetSocketServer\r\n"
                   "Content-Length: %u\r\n"
                   "\r\n",
                   bodylen);

    header_len = strlen(header_buf);

    if(0 >= send(f_socket, (const void *)header_buf, header_len, 0))
    {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("header sent : %s",header_buf));

    if(0 >= send(f_socket, (const void *)body, (size_t)bodylen, 0))
    {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("body sent : %s",body));

    /*########## STEP 4 : Wait from a new request from the remote client ###############*/
    /* post remote client sem */
    (void)sem_post(&f_Remote_client_sem);

    (void)sleep(1U);

    /*########## STEP 5 : Send the reponse to the remote client ###############*/
    /* Second request wont be parsed here as it is the same as the first one : send response */
    if(0 >= send(f_socket, (const void *)header_buf, header_len, 0))
    {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("header sent : %s",header_buf));

    if(0 >= send(f_socket, (const void *)body, (size_t)bodylen, 0))
    {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("body sent : %s",body));


    /* Wait for API client sem to be called by the remote client thread */
    (void)sem_wait(&f_API_client_thread_sem);


    /* Change the flag of the socket fd, to ensure that if an API client do this,
     * httpserver wont block on the final read.
     */
    flags = fcntl(f_socket, F_GETFL, 0);
    (void)fcntl(f_socket, F_SETFL, (int)((uint32_t)flags & (uint32_t)(~O_NONBLOCK)));


    /* Call close socket api */
    l_status = HTTPSERVER_API_Close_Socket(f_conn);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Close_Socket failed  (status : %#x)",l_status));
        CU_ASSERT_EQUAL(true,false);
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Free the allocated buffer */
    l_status = HTTPSERVER_TEST_UTIL_free(body);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_TEST_UTIL_free failed  (status : %#x)",l_status));
    }
    test = SYSTEM_STATUS_IS_OK(l_status);
    CU_ASSERT_EQUAL(true,test);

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

void HTTPSERVER_API_Test_GetSocket_GET_ConnectionClose(void)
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
    char header_buf[GETSOCK_BUFFER_SIZE] = "";
    size_t header_len = 0U;
    int flags = 0;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_GetSocket_GET_ConnectionClose"));
    my_printf(("##################################################\n"));
    my_printf(("HTTPSERVER_API_Test_GetSocket_GET_ConnectionClose\n"));
    my_printf(("##################################################\n"));
    my_printf(("\n"));

    f_socket = -1;
    f_conn = 0U;
    f_cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;
    f_size_dl = 0U;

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
                                TestHttpserver_remote_client_Thread_GET_Sync_ConnectionClose,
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
    /* Wait for API client thread sem to be called by the API client CB in httpserver thread*/
    (void)sem_wait(&f_API_client_thread_sem);

    CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED,f_cb_status);


    /*########## STEP 3 : Send a response to the remote client ###############*/
    /*  Open a file and read it to a buffer the send it without calling httpserver api (get socket mode)*/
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

    /* Send data here */
    (void)memset(header_buf,0,GETSOCK_BUFFER_SIZE);
    (void)snprintf(header_buf,
                   GETSOCK_BUFFER_SIZE,
                   "HTTP/1.1 200 OK\r\n"
                   "Server: GetSocketServer\r\n"
                   "Content-Length: %u\r\n"
                   "\r\n",
                   bodylen);

    header_len = strlen(header_buf);

    if(0 >= send(f_socket, (const void *)header_buf, header_len, 0))
    {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("header sent : %s",header_buf));

    if(0 >= send(f_socket, (const void *)body, (size_t)bodylen, 0))
    {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("body sent : %s",body));

    /* Wait for API client sem to be called by the remote client thread */
    (void)sem_wait(&f_API_client_thread_sem);

    /* Change the flag of the socket fd, to ensure that if an API client do this,
     * httpserver wont block on the final read.
     */
    flags = fcntl(f_socket, F_GETFL, 0);
    (void)fcntl(f_socket, F_SETFL, (int)((uint32_t)flags & (uint32_t)(~O_NONBLOCK)));

    /* Call close socket api */
    l_status = HTTPSERVER_API_Close_Socket(f_conn);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Close_Socket failed  (status : %#x)",l_status));
        CU_ASSERT_EQUAL(true,false);
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Free the allocated buffer */
    l_status = HTTPSERVER_TEST_UTIL_free(body);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_TEST_UTIL_free failed  (status : %#x)",l_status));
    }
    test = SYSTEM_STATUS_IS_OK(l_status);
    CU_ASSERT_EQUAL(true,test);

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
    size_t filelen = 0U;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_GET_Sync"));
    my_printf(("TestHttpserver_remote_client_Thread_GET_Sync\n"));
    my_printf(("============================================\n"));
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
    result = stat(f_filename,&buf_stat);
    if(0 != result)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot stat test file  (errno : %d)",errno));
    }
    CU_ASSERT_EQUAL(0,result);

    filelen = (size_t)(buf_stat.st_size);
    CU_ASSERT_EQUAL(filelen,f_size_dl);

    f_size_dl = 0U;

    /* Wait for API client to be ready for SECOND request*/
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
    result = stat(f_filename,&buf_stat);
    if(0 != result)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot stat test file  (errno : %d)",errno));
    }
    CU_ASSERT_EQUAL(0,result);

    filelen = (size_t)(buf_stat.st_size);
    CU_ASSERT_EQUAL(filelen,f_size_dl);

    /* Post API client cb sem */
    (void)sem_post(&f_API_client_thread_sem);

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

static void *TestHttpserver_remote_client_Thread_GET_Sync_ConnectionClose(void *args)
{
    SYSTEM_STATUS l_status = HTTP_API_E_OK;
    HTTP_API_Handle_t * http_session_hdl = NULL;
    char * my_user_data = NULL;
    int http_code = 0;
    char * uri = "http://"IP_ADDRESS":"PORT_STR""URI"";
    struct stat buf_stat;
    int result = -1;
    size_t filelen = 0U;
    HTTP_API_Slist_t * HeaderSlist = NULL;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread_GET_Sync_ConnectionClose"));
    my_printf(("TestHttpserver_remote_client_Thread_GET_Sync_ConnectionClose\n"));
    my_printf(("============================================================\n"));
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

    /*######### Check the size of received data #############*/
    /* Get the length of data */
    (void)memset(&buf_stat,0,sizeof(struct stat));
    result = stat(f_filename,&buf_stat);
    if(0 != result)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cannot stat test file  (errno : %d)",errno));
    }
    CU_ASSERT_EQUAL(0,result);

    filelen = (size_t)(buf_stat.st_size);
    CU_ASSERT_EQUAL(filelen,f_size_dl);

    /* Post API client cb sem */
    (void)sem_post(&f_API_client_thread_sem);

    /*########## Terminate HTTP client ###############*/
    HTTP_API_SlistFreeAll(HeaderSlist);
    HTTP_API_SessionDestroy(http_session_hdl);
    l_status = HTTP_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTP_API_SessionDestroy failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTP_API_E_OK,l_status);

    my_printf(("Leaving TestHttpserver_remote_client_Thread_GET_Sync_ConnectionClose\n"));
    my_printf(("\n"));

    SYSTEMUTIL_THR_Exit(NULL);

    return NULL;
}

/************Callbacks ***********************************************************/

static void HTTPSERVER_Test_Uri_CB(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data)
{
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Uri_CB"));
    HTTPSERVER_TEST_DIAG_LOG_PARAMS(("conn : %p, cb_status : %d, user_data : %p",conn,cb_status,user_data));

    (void)user_data;

    f_conn = conn;
    f_cb_status = cb_status;

    /* Call get socket */
    l_status = HTTPSERVER_API_Get_Socket(conn,
                                         &f_socket);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Get_Socket failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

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

