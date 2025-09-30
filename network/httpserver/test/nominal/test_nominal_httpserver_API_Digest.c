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
#include <HTTPSERVER_MACRO_TEST.h>
#include <test_init_httpserver.h>
#include <systemutil_ctx.h>
#include <semaphore.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <errno.h>
#include "http_api.h"

#define UNDEFINED_STATUS 0x0fffffff

#define HTTPSERVER_BODY  "MyBody"
#define REQUEST_BUFFER   "GET /test_uri HTTP/1.1\r\n\r\n"
#define TEST_POLL_TIMEOUT   60000U
/*-----------------------------static vars-----------------------------*/
static SYSTEMUTIL_CTX_Context gHttpserver_test_Ctx;

/*----------------------------------------------------------------------------*/
/*-----------------------------static functions-----------------------------*/
static void panorama_cbk(HTTPSERVER_API_Connection_t conn,
                         HTTPSERVER_API_CB_STATUS_t cb_status,
                         HTTPSERVER_API_UserData_t user_data);
void* acs_thread1(void* arg);
static void *TestHttpserver_remote_client_Thread(void *args);


static int progressionCB (void *clientp, double dltotal, double dlnow, double ultotal, double ulnow);
static size_t bodyCB(char *buffer, size_t size, size_t nitems, void *outstream);
static size_t headerCB (void *ptr, size_t size, size_t nmemb, void *stream);
static size_t debugCB (HTTP_API_Handle_t *handle, HTTP_API_DebugInfoType_t infoType, char *info, size_t size, void *userData);
/*----------------------------------------------------------------------------*/


/**********************************************************************************/
/************ DIGEST TESTS*****************
 *
 *********************************************************************************/

static SYSTEM_STATUS syncSAC_NominalOptions(HTTP_API_Handle_t *handle);

typedef void *(*acs_routine) (void *arg);
typedef struct s_myBag
{
        int                     reg_mask; /*1 pour panorama, 2 pour acs, 3 pour les deux*/
        HTTPSERVER_API_PBag_t   pBag;
        SYSTEMUTIL_THR_Thread_t acs_thread;
        HTTPSERVER_API_Uri_CB_t cbk;
        acs_routine             acs_func;
        char*                   acs_url;
        char*                   user;
        char*                   passwd; /*un passwd sans login n'est pas setté dans l'acs*/
        char*                   uri;
        char*                   ipaddr;
        uint16_t                port;
        char*                   realm; /*un realm sans login n'est pas testé */
        bool                    isSSL;
        char                    header[256];
        char*                   body;
        int                     response;
        HTTP_API_Option_t       method;
        sem_t                   panorama_sem;

}myBag_t;

myBag_t myBags[8]={
      {2, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_3","nds",NULL
                   , "/path_digest_3", "127.0.0.1", 8080, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 400, HTTP_API_OPT_HTTPGET /*NULL*/ },
      {3, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_3","",NULL
                         , "/path_digest_3", "127.0.0.1", 8080, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 200, HTTP_API_OPT_HTTPGET /*NULL*/ },
      {3, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_3",NULL,""
                               , "/path_digest_3", "127.0.0.1", 8080, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 200, HTTP_API_OPT_HTTPGET /*NULL*/ },
      {3, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_3","",""
                                 , "/path_digest_3", "127.0.0.1", 8080, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 200, HTTP_API_OPT_HTTPGET /*NULL*/ },
      {3, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_3","nds","password"
                                      , "/path_digest_3", "127.0.0.1", 8080, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 200, HTTP_API_OPT_POST /*NULL*/ },

      {1, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_4","hello","secret"
                                              , "/path_digest_4", "127.0.0.1", 8080, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 200, HTTP_API_OPT_HTTPGET /*NULL*/ },
      {2, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_4","nds","password"
                                                     , "/path_digest_4", "127.0.0.1", 8080, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 401, HTTP_API_OPT_HTTPGET /*NULL*/ },
      {2, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_4",NULL,NULL
              , "/path_digest_4", "127.0.0.1", 8080, "stb@host_id.com", 0,"","HELLO WORLD 1000!!", 401, HTTP_API_OPT_HTTPGET, /*NULL*/ },

};

void* acs_thread1(void* arg)
{
    SYSTEM_STATUS status, status2;
    myBag_t* myBag =(myBag_t*) (arg);
    char url[256]="";
    char lp[256]="";
    int response = -1;
    HTTP_API_Handle_t *handle = HTTP_API_SessionCreate();

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("acs_thread1"));
    HTTPSERVER_TEST_DIAG_LOG_PARAMS(("arg : %p",arg));

    (void)sleep(rand()%20);

    (void)syncSAC_NominalOptions(handle);

    if((myBag->acs_url == NULL) || (strlen(myBag->acs_url)==0))
    {
        sprintf(url,"http://%s:%d%s",myBag->ipaddr,myBag->port,myBag->uri);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("url : %s",strlen(url)>0?url:myBag->acs_url));
    (void)HTTP_API_Setopt(handle, HTTP_API_OPT_URL, strlen(url)>0?url:myBag->acs_url);


    if(myBag->user && (strlen(myBag->user) > 0))
    {
        if(myBag->passwd && (strlen(myBag->passwd) > 0))
        {
            sprintf(lp,"%s:%s",myBag->user,myBag->passwd);
        }
        else
        {
            sprintf(lp,"%s",myBag->user);
        }
        (void)HTTP_API_Setopt(handle, HTTP_API_OPT_HTTPAUTH, HTTP_API_AUTH_DIGEST);
        (void)HTTP_API_Setopt(handle, HTTP_API_OPT_USERPWD, lp);
    }

    (void)HTTP_API_Setopt(handle, myBag->method, 1);

    /* Perform download on handle 1 */
    status = HTTP_API_Perform( handle);
	 status2 = HTTP_API_GetInfo(handle, HTTP_API_INFO_RESPONSE_CODE, &response);
	 HTTPSERVER_TEST_DIAG_LOG_ERROR(("Perform fail for url %s, login %s, passwd %s, response %d, code http fusions 1 %x, 2 %x", myBag->acs_url, myBag->user, myBag->passwd, response, status, status2));

    if (SYSTEM_STATUS_IS_OK(status))
    {
       CU_ASSERT_EQUAL(HTTP_API_E_OK, status);
       CU_ASSERT_EQUAL(response, myBag->response);
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("Getinfo response %d", response));
       if(response != myBag->response){
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("YUUUUUU Response mismatch for url %s, login %s, passwd %s, respone %d", myBag->acs_url, myBag->user, myBag->passwd, myBag->response));
       }
    }
    else
    {
       CU_ASSERT_EQUAL(response, myBag->response);
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("Perform fail for url %s, login %s, passwd %s, response %d, code http fusions 1 %x, 2 %x", myBag->acs_url, myBag->user, myBag->passwd, response, status, status2));
       CU_ASSERT_EQUAL(HTTP_API_E_LOGIN_DENIED, status);
       if(response != myBag->response){
          HTTPSERVER_TEST_DIAG_LOG_ERROR(("Response mismatch for url %s, login %s, passwd %s, respone %d", myBag->acs_url, myBag->user, myBag->passwd, myBag->response));
       }
    }

#if 0
  /*  if(myBag->response == 200)
    {
        (void)sem_wait(&myBag->panorama_sem);
    }
*/
#endif
    HTTP_API_SessionDestroy(handle);

    return NULL;
}

static void panorama_cbk(HTTPSERVER_API_Connection_t conn,
                         HTTPSERVER_API_CB_STATUS_t cb_status,
                         HTTPSERVER_API_UserData_t user_data)
{
    SYSTEM_STATUS l_status;
    myBag_t* myBag =(myBag_t*) (user_data);

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("panorama_cbk"));
    HTTPSERVER_TEST_DIAG_LOG_PARAMS(("conn : %p, cb_status : %d, user_data : %p",conn,cb_status,user_data));

    HTTPSERVER_TEST_DIAG_LOG_INFO(("header of pbag %p port %d",myBag->pBag,myBag->port));
    sprintf(myBag->header,"h_pbag_%p_port_%d",myBag->pBag,myBag->port);
    l_status = HTTPSERVER_API_Add_Custom_Header(conn, "CustomHeader", myBag->header);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_SendBody(conn,
                                       (uint8_t *)myBag->body,
                                       strlen(myBag->body),
                                       200U);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /*(void)sem_post(&myBag->panorama_sem);*/


}

void HTTPSERVER_API_Test_Digest_SetAll(myBag_t *myBag)
{
    SYSTEM_STATUS l_status;
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Digest_SetAll"));

    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(myBag->pBag,
                                                  (HTTPSERVER_API_Uri_CB_t) myBag->cbk);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(myBag->pBag,  (HTTPSERVER_API_UserData_t) myBag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb_Data failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    l_status = HTTPSERVER_API_PBAG_SetParam_Uri(myBag->pBag, myBag->uri);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(myBag->pBag, myBag->ipaddr);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Port(myBag->pBag, myBag->port);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(myBag->pBag,myBag->isSSL);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    if(myBag->user && myBag->realm)
    {
        l_status = HTTPSERVER_API_PBAG_SetParam_Realm(myBag->pBag,myBag->realm);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm failed  (status : %#x)",l_status));
        }
        CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
    }

    if(myBag->user)
    {
        l_status = HTTPSERVER_API_PBAG_SetParam_User(myBag->pBag, myBag->user);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User failed  (status : %#x)",l_status));
        }
        CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
    }

    if(myBag->passwd)
    {
        l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(myBag->pBag,myBag->passwd);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd failed  (status : %#x)",l_status));
        }
        CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
    }
    HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPSERVER_API_PBAG_SetALL OK  (pBag : %p)",myBag->pBag));

}

void HTTPSERVER_API_Test_Nominal_Digest_Scenario(void)
{
    SYSTEM_STATUS l_status;
    int handle = 0;
    int i=0;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Nominal_Digest_Scenario"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPSERVER_API_Test_Nominal_Digest_Scenario"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    (void)SYSTEMUTIL_THR_Init();
    (void)SYSTEMUTIL_THR_SetProcessName("SCD_Process",strlen("SCD_Process"));
    (void)HTTP_API_Init();
    l_status = HTTPSERVER_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    /* Create pbag */
    for(i=0; i<(sizeof(myBags)/sizeof(myBags[0])); i++)
    {
        (void)sem_init(&myBags[i].panorama_sem,  0,  0U);

        if(myBags[i].reg_mask & 1U)
        {
            l_status = HTTPSERVER_API_PBAG_Create(&myBags[i].pBag);
            (void)HTTPSERVER_API_Test_Digest_SetAll(&myBags[i]);
            l_status = HTTPSERVER_API_Register_Uri_CB(myBags[i].pBag);
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
                HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
                HTTPSERVER_TEST_DIAG_LOG_ERROR(("[%d]Response mismatch for url %s, login %s, passwd %s, response %d", i, myBags[i].acs_url, myBags[i].user, myBags[i].passwd, myBags[i].response));
            }
            CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
        }
    }


    (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                       HTTPSERVER_TEST_UTIL_malloc,
                                       HTTPSERVER_TEST_UTIL_free,
                                       HTTPSERVER_TEST_UTIL_PrintMsg,
                                       HTTPSERVER_TEST_UTIL_PrintErrFunc);


    for(i=0; i<(sizeof(myBags)/sizeof(myBags[0])); i++)
    {
        if(myBags[i].reg_mask & 2U)
        {
            (void)SYSTEMUTIL_THR_SetDetachState(&myBags[i].acs_thread, SYSTEMUTIL_THR_STATE_JOINABLE);
            (void)SYSTEMUTIL_THR_Create(&myBags[i].acs_thread,
                                        "ACS_THREAD",
                                        myBags[i].acs_func,
                                        &myBags[i],
                                        gHttpserver_test_Ctx);
        }
    }

    /* les ACS lancés, chaque ACS thread qui devrait recevoir un 200 OK, va attendre sur sem_panorama[i] pdt un timeout*/

    for(i=0; i<(sizeof(myBags)/sizeof(myBags[0])); i++)
    {
        if(myBags[i].reg_mask & 2U)
        {
            (void)SYSTEMUTIL_THR_Join(&myBags[i].acs_thread, (void **)&handle);
        }
        (void)sem_destroy(&myBags[i].panorama_sem);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################ACS terminated###################"));
    for(i=0; i<(sizeof(myBags)/sizeof(myBags[0])); i++)
    {
        if(myBags[i].reg_mask & 1U)
        {
            l_status = HTTPSERVER_API_Unregister_Uri_CB(myBags[i].pBag);
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
                HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
            }
            CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
            l_status = HTTPSERVER_API_PBAG_Destroy(myBags[i].pBag);
            if(!SYSTEM_STATUS_IS_OK(l_status))
            {
                HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
            }
            CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
        }
    }

    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
    HTTP_API_Term();
    SYSTEMUTIL_THR_Term();

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

static int progressionCB (void *clientp, double dltotal, double dlnow, double ultotal, double ulnow)
{
    bool stopDL = false;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("progressionCB"));

    HTTPSERVER_TEST_DIAG_LOG_INFO(("Progress CB. %f bytes received. Total bytes to download = %f", dlnow, dltotal));

    if (NULL != clientp)
    {
        stopDL = *((bool *)clientp);
    }

    if (stopDL == true)
    {
        return -1;
    }

    return 0;
}

static uint32_t s_total_dl_bytes = 0U;
static size_t bodyCB(char *buffer, size_t size, size_t nitems, void *outstream)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("bodyCB"));

    size = size * nitems;

#if defined (DEBUG) || defined (RELEASE_DBG)
    HTTPSERVER_TEST_DIAG_LOG_INFO(("BodyCB: %u Bytes (%#x)", size, outstream));
#else
    (void)outstream; /* MISRA */
#endif
    (void)buffer; /* MISRA */

    s_total_dl_bytes += size;
    return size;
}

static size_t headerCB (void *ptr, size_t size, size_t nmemb, void *stream)
{
    char *head = NULL;
    bool test = false;
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("headerCB"));


    size = size * nmemb;

    head = malloc(size + 1U);
    if (NULL == head)
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("Alloc error"));
        return 0U;
    }

    (void)snprintf(head,size ,(char *)ptr);
    head[size] = '\0';

    test = (0 == strncmp(head, "HTTP", 4U));
    if (test == true)
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("Header received for Session Handle %#x with %u bytes", stream, size));
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("\t%s", head));

    free(head);

    (void)ptr;    /* MISRA */
    (void)stream; /* MISRA */
    return size;
}

static size_t debugCB (HTTP_API_Handle_t *handle, HTTP_API_DebugInfoType_t infoType, char *info, size_t size, void *userData)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("debugCB"));

    if (infoType == HTTP_API_DEBUG_INFO_TEXT)
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("[cURL> %s", info));
    }
    (void)handle;   /* MISRA */
    (void)userData; /* MISRA */

    return size;
}

static char errorBuffer[1000];
static SYSTEM_STATUS syncSAC_NominalOptions(HTTP_API_Handle_t *handle)
{
    SYSTEM_STATUS status = HTTP_API_E_OK;

    /* Callback functions */
    status  = HTTP_API_Setopt(handle, HTTP_API_OPT_WRITEDATA, handle);
    status |= HTTP_API_Setopt(handle, HTTP_API_OPT_WRITEFUNCTION, bodyCB);
    status |= HTTP_API_Setopt(handle, HTTP_API_OPT_WRITEHEADER, handle);
    status |= HTTP_API_Setopt(handle, HTTP_API_OPT_HEADERFUNCTION, headerCB);

    /* Timeout in seconds for transfer completion */
    status |= HTTP_API_Setopt(handle, HTTP_API_OPT_TIMEOUT, 60);

    status |= HTTP_API_Setopt(handle, HTTP_API_OPT_VERBOSE, 1);
    status |= HTTP_API_Setopt(handle, HTTP_API_OPT_DEBUGFUNCTION, debugCB);
    status |= HTTP_API_Setopt(handle, HTTP_API_OPT_ERRORBUFFER, errorBuffer);

    /* Set progression CB */
    /*  status |= HTTP_API_Setopt(handle, HTTP_API_OPT_NOPROGRESS, 0);
    status |= HTTP_API_Setopt(handle, HTTP_API_OPT_PROGRESSFUNCTION, progressionCB);
    status |= HTTP_API_Setopt(handle, HTTP_API_OPT_PROGRESSDATA, NULL);
     */
    return status;
}

