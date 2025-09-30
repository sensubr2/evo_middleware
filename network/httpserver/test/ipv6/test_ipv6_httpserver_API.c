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
#include <test_ipv6_httpserver_API.h>
#include <systemutil_ctx.h>
#include <semaphore.h>
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#define URI              "/NDS/files/discovery-1.jpg"
#define IP_ADDRESS       "127.0.0.1"
#define PORT_STR         "8080"
#define DL_TIMEOUT       60U
#define PORT             8080U
#define HTTPSERVER_TESTS_NB_ITERATIONS    2

/*-----------------------------static vars-----------------------------*/
typedef struct httpserver_test_v4v6
{
      int handle;
      SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread;
      size_t size_dl;
      sem_t API_client_thread_sem;
      sem_t Remote_client_sem;
      HTTPSERVER_API_CB_STATUS_t cb_status;
      HTTPSERVER_API_Connection_t conn;
      char * uri;

}httpserver_test_v4v6_t;

static SYSTEMUTIL_CTX_Context gHttpserver_test_Ctx;
static char errorBuffer[1000];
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

void HTTPSERVER_API_Test_IPV6_GET(void)
{
   httpserver_test_v4v6_t v4v6_set[2];
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
   HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   char * body = NULL;
   uint32_t bodylen = 0U;
   int fd = -1;
   struct stat buf_stat;
   int result = -1;
   int read_count = -1;
   bool test = false;
   int j = 0;
   int k = 0;
   char * uri4 = "http://127.0.0.1:"PORT_STR""URI"";
   char * uri6 = "http://[::1]:"PORT_STR""URI"";
   char * ipaddr6 = "::";

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Download_GET"));
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Test_Download_GET\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));

   /*########## Init part ###############*/

   /* Init all the semaphores */
   for(k = 0; k < 2; k++)
   {
      (void)sem_init(&(v4v6_set[k].Remote_client_sem),
                     0,
                     0U);
      (void)sem_init(&(v4v6_set[k].API_client_thread_sem),
                     0,
                     0U);
   }

   /* Init */
   l_status = HTTPSERVER_API_Init();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   for(j = 0; j < 1 ; j++)
   {
      fd = -1;
      result = -1;
      read_count = -1;
      test = false;
      body = NULL;
      bodylen = 0U;
      v4v6_set[0].uri = uri4;
      v4v6_set[1].uri = uri6;

      (void)SYSTEMUTIL_THR_Init();
      (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                         HTTPSERVER_TEST_UTIL_malloc,
                                         HTTPSERVER_TEST_UTIL_free,
                                         HTTPSERVER_TEST_UTIL_PrintMsg,
                                         HTTPSERVER_TEST_UTIL_PrintErrFunc);

      for(k = 0; k < 2; k++)
      {
         /* Init vars */
         l_status = HTTPSERVER_API_STATUS_OK;
         pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
         v4v6_set[k].handle = 0;
         (void)SYSTEMUTIL_THR_InitThreadParam(&(v4v6_set[k].httpserver_remote_client_thread));
         v4v6_set[k].size_dl = 0U;
         v4v6_set[k].cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;
         v4v6_set[k].conn = 0U;
      }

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

      l_status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag,
                                                         v4v6_set);
      if(!SYSTEM_STATUS_IS_OK(l_status))
      {
         HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb_Data failed  (status : %#x)",l_status));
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
                                                     ipaddr6);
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


      for(k = 0; k < 2; k++)
      {
         /* Launch the remote client thread */
         (void)SYSTEMUTIL_THR_SetDetachState(&(v4v6_set[k].httpserver_remote_client_thread),
                                             SYSTEMUTIL_THR_STATE_JOINABLE);

         (void)SYSTEMUTIL_THR_Create(&(v4v6_set[k].httpserver_remote_client_thread),
                                     "REMOTE_CLIENT_THREAD",
                                     TestHttpserver_remote_client_Thread_GET_Sync,
                                     &(v4v6_set[k]),
                                     gHttpserver_test_Ctx);
      }

      /* Register pbag */
      l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
      if(!SYSTEM_STATUS_IS_OK(l_status))
      {
         HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
      }
      CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

      for(k = 0 ; k < 2 ;k++)
      {
         /*########## STEP 1 : Let the remote client send a request ###############*/
         /* Post remote client sem */
         (void)sem_post(&(v4v6_set[k].Remote_client_sem));

         /*########## STEP 2 : Wait for the httpserver callback call with event request received ###############*/
         /* Wait for API client thread sem */
         (void)sem_wait(&(v4v6_set[k].API_client_thread_sem));

         CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED,v4v6_set[k].cb_status);
      }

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

      for(k = 0; k < 2; k++)
      {
         /* Send the buffer */
         l_status = HTTPSERVER_API_SendBody(v4v6_set[k].conn,
                                            (uint8_t *)body,
                                            (size_t)bodylen,
                                            200U);
         if(!SYSTEM_STATUS_IS_OK(l_status))
         {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed  (status : %#x)",l_status));
            CU_ASSERT_EQUAL(true,false);
         }
         CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
      }

      /*########## STEP 4 : Wait for the httpserver callback call with event response sent ###############*/
      for(k = 0; k < 2; k++)
      {
         /* Wait for API client thread sem */
         (void)sem_wait(&(v4v6_set[k].API_client_thread_sem));

         CU_ASSERT_EQUAL(HTTPSERVER_API_CB_STATUS_RESPONSE_SENT,v4v6_set[k].cb_status);
      }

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

      for(k = 0; k < 2; k++)
      {
         /* Wait here for the remote client */
         (void)SYSTEMUTIL_THR_Join(&(v4v6_set[k].httpserver_remote_client_thread),
                                   (void *)&(v4v6_set[k].handle));
      }
   }

   /* Term */
   l_status = HTTPSERVER_API_Term();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   /* Destroy all the semaphores */
   for(k = 0; k < 2; k++)
   {
      (void)sem_destroy(&(v4v6_set[k].Remote_client_sem));
      (void)sem_destroy(&(v4v6_set[k].API_client_thread_sem));
   }

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/

static void *TestHttpserver_remote_client_Thread_GET_Sync(void *args)
{
   httpserver_test_v4v6_t * v4v6_item = (httpserver_test_v4v6_t *)args;
   SYSTEM_STATUS l_status = HTTP_API_E_OK;
   HTTP_API_Handle_t * http_session_hdl = NULL;
   void * my_user_data = v4v6_item;
   int http_code = 0;
   char * uri = v4v6_item->uri;
   struct stat buf_stat;
   int result = -1;
   size_t filelen = 0U;
   sem_t * Remote_client_sem = &(v4v6_item->Remote_client_sem);
   size_t * size_dl = &(v4v6_item->size_dl);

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

   /* Wait for API client to be ready */
   (void)sem_wait(Remote_client_sem);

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
   CU_ASSERT_EQUAL(filelen,*size_dl);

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
   httpserver_test_v4v6_t * v4v6_set = (httpserver_test_v4v6_t *)user_data;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Uri_CB"));
   HTTPSERVER_TEST_DIAG_LOG_INFO(("conn : %p, cb_status : %d, user_data : %p\n",conn,cb_status,user_data));

   (void)user_data;

   if(v4v6_set[0].conn == conn)
   {
      v4v6_set[0].conn = conn;
      v4v6_set[0].cb_status = cb_status;

      /* Post API client cb sem */
      (void)sem_post(&(v4v6_set[0].API_client_thread_sem));
   }
   else if(v4v6_set[1].conn == conn)
   {
      v4v6_set[1].conn = conn;
      v4v6_set[1].cb_status = cb_status;

      /* Post API client cb sem */
      (void)sem_post(&(v4v6_set[1].API_client_thread_sem));
   }
   else if(0U == v4v6_set[0].conn)
   {
      /* This is the first call */
      v4v6_set[0].conn = conn;
      v4v6_set[0].cb_status = cb_status;

      /* Post API client cb sem */
      (void)sem_post(&(v4v6_set[0].API_client_thread_sem));
   }
   else
   {
      /* This is the first call */
      v4v6_set[1].conn = conn;
      v4v6_set[1].cb_status = cb_status;

      /* Post API client cb sem */
      (void)sem_post(&(v4v6_set[1].API_client_thread_sem));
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
   httpserver_test_v4v6_t * v4v6_item = (httpserver_test_v4v6_t *)outstream;
   size_t len = 0U;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_http_write_cb"));

   (void)buffer;
   (void)outstream;

   len = size * nitems;

   v4v6_item->size_dl += len;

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

   HTTPSERVER_TEST_DIAG_LOG_INFO(("[cURL> %s\n", info));

   return size;
}
