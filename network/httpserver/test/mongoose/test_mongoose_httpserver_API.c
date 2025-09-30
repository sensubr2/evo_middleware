/*
Copyright (c) NDS Limited 2010

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
 */

#include <httpserver.h>
#include <mongoose.h>
#include <test_mongoose_httpserver_API.h>
#include <test_httpserver.h>
#include <unistd.h>
#include <netinet/in.h>
#include <arpa/inet.h>

#define UNDEFINED_STATUS 0x0fffffff
#define STRING_BUFFER  64
#define MONGOOSE_VERSION "2.8"
#define ITERATION  2
#define TEST_CB_TIMEOUT 30
#define LISTENING_PORT "80"
#define LISTENING_ADDRESS "127.0.0.1"
#define INVALID_SOCKET    (-1)
#define R404MESSAGE_LEN sizeof("Error 404: Not Found")

extern MEMMAN_API_MemoryPoolHandle *g_HTTPSERVER_mem_pool;

static char * request1 = "GET /folder/test_get_uri_cb HTTP/1.1\r\n"
      "Host: "LISTENING_ADDRESS":"LISTENING_PORT"\r\n"
      "Connection: close\r\n\r\n";

static char * request3 = "GET /stream/rec/0123456789 HTTP/1.1\r\n"
      "Host: "LISTENING_ADDRESS":23456\r\n"
      "Connection: close\r\n\r\n";

static const char *standard_reply = "HTTP/1.1 200 OK\r\n"
      "Content-Type: text/plain\r\n"
      "Connection: close\r\n\r\n"
      "MyBody";

static const char *error_reply1 = "HTTP/1.1 404 Not Found\r\n"
      "Content-Type: text/plain\r\n"
      "Connection: close\r\n\r\n";

static const char *headerOK = "HTTP/1.1 200 OK";
static const char *header404 = "HTTP/1.1 404 Not Found";
static const char *headercontenttype = "Content-Type: text/plain";
static const char *headerconnectionclose = "Connection: close";
static const char *body = "MyBody";

static sem_t f_cb_sem;
static sem_t f_thread_sem;
static int f_socketfd = 0;
static SYSTEMUTIL_CTX_Context gClient_Ctx;
static char * userdata = "myData";

/*-----------------------------static functions-----------------------------*/
static void test_get_uri_cb(mg_conn *conn,
                            const mg_req_info *ri,
                            void *user_data);
static void test_getSocket_cb(mg_conn *conn,
                              const mg_req_info *ri,
                              void *user_data);
/*----------------------------------------------------------------------------*/
static void *Client_Thread(void *args);

/*----------------------Mongoose API tests----------------------------------*/

void HTTPSERVER_API_Mongoose_Test_Basic_Coverage(void)
{
   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Mongoose_Test_Basic_Coverage"));
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Mongoose_Test_Basic_Coverage\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));

   (void)HTTPSERVER_Init();

   (void)HTTPSERVER_Terminate();

   (void)mg_start();

   (void)mg_stop(NULL);

   (void)mg_get_option(NULL,
                       NULL);

   (void)mg_set_option(NULL,
                       NULL,
                       NULL);

   (void)mg_modify_passwords_file(NULL,
                                  NULL,
                                  NULL,
                                  NULL);

   (void)mg_set_uri_callback(NULL,
                             NULL,
                             NULL,
                             NULL);

   (void)mg_set_error_callback(NULL,
                               0,
                               NULL,
                               NULL);

   (void)mg_set_auth_callback(NULL,
                              NULL,
                              NULL,
                              NULL);

   (void)mg_set_log_callback(NULL,
                            NULL);

   (void)mg_write(NULL,
                  NULL,
                  0);

   (void)mg_printf(NULL,
                   "%p",
                   NULL);

   (void)mg_get_header(NULL,
                       NULL);

   (void)mg_authorize(NULL);

   (void)mg_get_var(NULL,
                    NULL);

   (void)mg_free(NULL);

   (void)mg_version();

   (void)mg_show_usage_string(NULL);

   (void)mg_get_socket(NULL,
                       NULL);

   (void)mg_close_socket(NULL,
                         0);

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Mongoose_Test_mg_start_mg_stop(void)
{
   int i = 0;
   mg_ctx *ctx = NULL;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Mongoose_Test_mg_start_mg_stop"));
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Mongoose_Test_mg_start_mg_stop\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));

   for(i = 0; i < ITERATION; i++)
   {
      /* Initialize the httpserver library */
      if(HTTPSERVER_STATUS_OK != HTTPSERVER_Init())
      {
         HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_Init failed !!!"));
         ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      }

      (void)mg_start();

      (void)mg_stop(ctx);

      /* Terminate the httpserver library */
      if( HTTPSERVER_STATUS_OK != HTTPSERVER_Terminate())
      {
         HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_Terminate failed !!!"));
         ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      }
   }

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Mongoose_Test_mg_set_uri_callback(void)
{
   char buffer[1024];
   mg_ctx *ctx = NULL;
   int sock;
   struct sockaddr_in sa;
   uint16_t port = (uint16_t)atoi(""LISTENING_PORT"");
   struct timespec tv;
   int nread = 0;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY("HTTPSERVER_API_Mongoose_Test_mg_set_uri_callback");
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Mongoose_Test_mg_set_uri_callback\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));

   /* Initialize the httpserver library */
   if(HTTPSERVER_STATUS_OK != HTTPSERVER_Init())
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_Init failed !!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err0;
   }
   else if(NULL == (ctx = mg_start()))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("mg_start failed !!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err1;
   }
   else
   {
      /* Mis Ra*/
      HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPS MEM POOL BEFORE MEMMAN_API_MemInfoPoolFreeSize=%d\n",MEMMAN_API_GetMemorySizeP( g_HTTPSERVER_mem_pool, MEMMAN_API_MemInfoPoolFreeSize )) );
   }

   /* Semaphore initialization */
   if(-1 == sem_init(&f_cb_sem, 0, 0U))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("sem_init failed on f_cb_sem (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err2;
   }

   /* Register uri callback */
   (void)mg_set_uri_callback(ctx, "/folder/test_get_uri_cb", (mg_callback_t)test_get_uri_cb, NULL);

   /* Open a socket */
   (void)memset(&sa,0,sizeof(struct sockaddr_in));

   sa.sin_family = (sa_family_t)AF_INET;
   sa.sin_addr.s_addr = inet_addr(LISTENING_ADDRESS);
   sa.sin_port = htons((uint16_t) port);

   sock = socket(AF_INET, SOCK_STREAM, 0);
   if(INVALID_SOCKET == sock)
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err3;
   }
   else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err4;
   }
   else
   {
      /* Mis ra*/
   }

   /* Send the request */
   if(0 >= send(sock, (const void *)request1, strlen(request1), 0))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err4;
   }

   /* Wait for sem to be released */
   (void)clock_gettime(CLOCK_REALTIME, &tv);
   tv.tv_sec += (time_t)(TEST_CB_TIMEOUT);

   if (0 != sem_timedwait(&f_cb_sem, &tv))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cb Semaphore timed out (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err4;
   }

   (void)sleep(1U);

   /* Process received data */
   /* Get the data from the server and compare to the expected answer */
   nread = recv(sock,(void *)buffer,(size_t)1024U,0);
   buffer[nread] = '\0';
   if(0 >= nread)
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err4;
   }
   else if(NULL == strstr(buffer,headerOK))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong answer !!!"));
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("buffer : \n %.150s\n does not contain \n %.150s",buffer,headerOK));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err4;
   }
   else if(NULL == strstr(buffer,headercontenttype))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong answer !!!"));
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("buffer : \n %.150s\n does not contain \n %.150s",buffer,headercontenttype));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err4;
   }
   else if(NULL == strstr(buffer,headerconnectionclose))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong answer !!!"));
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("buffer : \n %.150s\n does not contain \n %.150s",buffer,headerconnectionclose));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err4;
   }
   else if(NULL == strstr(buffer,body))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong answer !!!"));
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("buffer : \n %.150s\n does not contain \n %.150s",buffer,body));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err4;
   }
   else
   {
      /* Mis ra */
   }

err4:
   /* Close the socket */
   if(0 != close(sock))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("close on socket failed (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

err3:
   if(0 != sem_destroy(&f_cb_sem))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("sem_destroy failed on f_cb_sem (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }
   /*Check the unregistration of the callback */
   (void)mg_set_uri_callback(ctx, "/folder/test_get_uri_cb", NULL, NULL);

err2:
   HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPS MEM POOL AFTER MEMMAN_API_MemInfoPoolFreeSize=%d\n",MEMMAN_API_GetMemorySizeP( g_HTTPSERVER_mem_pool, MEMMAN_API_MemInfoPoolFreeSize )) );
   (void)mg_stop(ctx);

err1:
   /* Terminate the httpserver library */
   if( HTTPSERVER_STATUS_OK != HTTPSERVER_Terminate())
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_Terminate failed !!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

err0:
   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Mongoose_Test_Get_CloseSocket(void)
{
   char buffer[1024];
   mg_ctx *ctx = NULL;
   int sock, sock2;
   struct sockaddr_in sa;
   struct timespec tv;
   int nread = 0;
   SYSTEMUTIL_THR_Thread_t client_thread = SYSTEMUTIL_THR_INITIALIZER;
   SYSTEM_STATUS status;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Mongoose_Test_Get_CloseSocket"));
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Mongoose_Test_Get_CloseSocket\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));

   /* STEP 1 : Launch the library */
   /* Initialize the httpserver library */
   if(HTTPSERVER_STATUS_OK != HTTPSERVER_Init())
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_Init failed !!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err0;
   }
   else if(NULL == (ctx = mg_start()))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("mg_start failed !!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err1;
   }
   else
   {
      /* Mis Ra*/
      HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPS MEM POOL BEFORE MEMMAN_API_MemInfoPoolFreeSize=%d\n",MEMMAN_API_GetMemorySizeP( g_HTTPSERVER_mem_pool, MEMMAN_API_MemInfoPoolFreeSize )) );
   }

   /* Semaphore initialization */
   if(-1 == sem_init(&f_cb_sem,
                     0,
                     0U))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("sem_init failed on f_cb_sem (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err2;
   }

   /* Register uri callback */
   (void)mg_set_uri_callback(ctx,
                             "/stream/rec/*",
                             (mg_callback_t)test_getSocket_cb,
                             userdata);
   (void)mg_set_uri_callback(ctx,
                             "/folder/test_get_uri_cb",
                             (mg_callback_t)test_get_uri_cb,
                             NULL);

   /* STEP 2 : Create a client thread */
   /* Create a client thread */
   status = SYSTEMUTIL_THR_Init();
   if(!SYSTEM_STATUS_IS_OK(status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Init() failed !!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err3;
   }

   status = SYSTEMUTIL_CTX_ContextCreate(&gClient_Ctx,
                                         HTTPSERVER_TEST_UTIL_malloc,
                                         HTTPSERVER_TEST_UTIL_free,
                                         NULL,
                                         NULL);
   if(!SYSTEM_STATUS_IS_OK(status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Context creation failed !!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err4;
   }

   status = SYSTEMUTIL_THR_Create(&client_thread,
                                  "Client_Thread",
                                  Client_Thread,
                                  (void *)ctx,
                                  gClient_Ctx);
   if(!SYSTEM_STATUS_IS_OK(status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Client Thread creation failed !!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err5;
   }

   /* STEP 3 : Create a socket and send a first request */
   /* Open a socket */
   (void)memset(&sa,0,sizeof(struct sockaddr_in));

   sa.sin_family = (sa_family_t)AF_INET;
   sa.sin_addr.s_addr = inet_addr(LISTENING_ADDRESS);
   sa.sin_port = htons((uint16_t) 80);

   sock = socket(AF_INET,
                 SOCK_STREAM,
                 0);
   if(INVALID_SOCKET == sock)
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err5;
   }
   else
   {
      if(0 != connect(sock,
                      (struct sockaddr *)((void *)&sa),
                      (socklen_t)sizeof(struct sockaddr_in)))
      {
         HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
         ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
         goto err6;
      }
   }

   /* Send the request */
   if(0 >= send(sock,
                (const void *)request3,
                strlen(request3),
                0))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }

   /* STEP 4 : Wait for the callback of the first request returns */
   /* Wait for sem to be released */
   (void)clock_gettime(CLOCK_REALTIME,
                       &tv);
   tv.tv_sec += (time_t)(TEST_CB_TIMEOUT);

   if (0 != sem_timedwait(&f_cb_sem,
                          &tv))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cb Semaphore timed out (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }

   /* STEP 5 : Create a second socket and send a second request */
   /* Open a socket */
   (void)memset(&sa,
                0,
                sizeof(struct sockaddr_in));

   sa.sin_family = (sa_family_t)AF_INET;
   sa.sin_addr.s_addr = inet_addr(LISTENING_ADDRESS);
   sa.sin_port = htons((uint16_t) 80);

   sock2 = socket(AF_INET,
                  SOCK_STREAM,
                  0);
   if(INVALID_SOCKET == sock2)
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err5;
   }
   else
   {
      if(0 != connect(sock2,
                      (struct sockaddr *)((void *)&sa),
                      (socklen_t)sizeof(struct sockaddr_in)))
      {
         HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
         ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
         goto err6;
      }
   }

   /* Send a new request on a second socket*/
   if(0 >= send(sock2,
                (const void *)request1,
                strlen(request1),
                0))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }

   /* STEP 6 : Wait for the callback of the second request to return */
   /* Wait for sem to be released */
   (void)clock_gettime(CLOCK_REALTIME,
                       &tv);
   tv.tv_sec += (time_t)(TEST_CB_TIMEOUT);

   if (0 != sem_timedwait(&f_cb_sem,
                          &tv))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cb Semaphore timed out (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }

   /* STEP 7 : Check that the answer is the one that is expected */
   /* Check the answer */
   if(0 >= (nread = recv(sock2,
                         (void *)buffer,
                         (size_t)(1024-1),
                         0)))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d)!!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }
   else
   {
      buffer[nread] = '\0';
      HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer : \n %s",buffer));
   }

   if(NULL == strstr(buffer,headerOK))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong answer !!!"));
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("buffer : \n %.150s\n does not contain \n %.150s",buffer,headerOK));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }
   else if(NULL == strstr(buffer,headercontenttype))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong answer !!!"));
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("buffer : \n %.150s\n does not contain \n %.150s",buffer,headercontenttype));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }
   else if(NULL == strstr(buffer,headerconnectionclose))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong answer !!!"));
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("buffer : \n %.150s\n does not contain \n %.150s",buffer,headerconnectionclose));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }
   else if(NULL == strstr(buffer,body))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong answer !!!"));
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("buffer : \n %.150s\n does not contain \n %.150s",buffer,body));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }
   else
   {
      /* Mis ra */
   }

   /* STEP 8 : Wake up the client thread for it to answer to the first request */
   /*Post semaphore */
   if(0 != sem_post(&f_thread_sem))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("sem_post failed on f_thread_sem (%d)!!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }

   /* STEP 9 : Wait for the client thread to answer */
   /* Wait for sem to be released */
   (void)clock_gettime(CLOCK_REALTIME,
                       &tv);
   tv.tv_sec += (time_t)(TEST_CB_TIMEOUT);

   if (0 != sem_timedwait(&f_cb_sem,
                          &tv))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Cb Semaphore timed out (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }


   /* STEP 10 : Check that the answer is the one that is expected */
   /* Check the answer */
   if(0 >= (nread = recv(sock,
                         (void *)buffer,
                         (size_t)(1024-1),
                         0)))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d)!!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }
   else
   {
      buffer[nread] = '\0';
      HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer : \n %s",buffer));
   }

   if(NULL == strstr(buffer,header404))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong answer !!!"));
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("buffer : \n %.150s\n does not contain \n %.150s",buffer,header404));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }
   else if(NULL == strstr(buffer,headercontenttype))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong answer !!!"));
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("buffer : \n %.150s\n does not contain \n %.150s",buffer,headercontenttype));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }
   else if(NULL == strstr(buffer,headerconnectionclose))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong answer !!!"));
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("buffer : \n %.150s\n does not contain \n %.150s",buffer,headerconnectionclose));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }
   else
   {
      /* Mis ra */
   }

   /* STEP 11 : Wake up the client thread for it to close the socket */
   /*Post semaphore */
   if(0 != sem_post(&f_thread_sem))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("sem_post failed on f_thread_sem (%d)!!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }

   HTTPSERVER_TEST_DIAG_LOG_INFO(("Wait client thread to finish..."));

   status = SYSTEMUTIL_THR_Join(&client_thread,
                                NULL);
   if(!SYSTEM_STATUS_IS_OK(status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Join failed !!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto err6;
   }

   err6:
   /* Close the socket */
   if(0 != close(sock))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("close on socket failed (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

   err5:
   (void)SYSTEMUTIL_CTX_ContextDestroy(gClient_Ctx);

   err4:
   (void)SYSTEMUTIL_THR_Term();

   err3:
   if(0 != sem_destroy(&f_cb_sem))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("sem_destroy failed on f_cb_sem (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

   /*Check the unregistration of uri callback */
   (void)mg_set_uri_callback(ctx,
                             "/stream/rec/*",
                             NULL,
                             NULL);

   (void)mg_set_uri_callback(ctx,
                             "/folder/test_get_uri_cb",
                             NULL,
                             NULL);

   err2:
   HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPS MEM POOL AFTER MEMMAN_API_MemInfoPoolFreeSize=%d\n",MEMMAN_API_GetMemorySizeP( g_HTTPSERVER_mem_pool, MEMMAN_API_MemInfoPoolFreeSize )) );
   (void)mg_stop(ctx);

   err1:
   /* Terminate the httpserver library */
   if( HTTPSERVER_STATUS_OK != HTTPSERVER_Terminate())
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_Terminate failed !!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

   err0:
   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/

/*----------------------Callbacks----------------------------------------------*/

static void test_get_uri_cb(mg_conn *conn,
                            const mg_req_info *ri,
                            void *user_data)
{
   const char *name = "Host";
   const char * value = NULL;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("test_get_uri_cb"));

   user_data = user_data;

   /* Test mg_get_header */
   value = mg_get_header(conn,
                         name);
   if(NULL == value)
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("mg_get_header failed!!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
      goto end;
   }
   else
   {
      HTTPSERVER_TEST_DIAG_LOG_INFO(("header [%s] has value [%s]", name,value));
      if(0 != strcmp(value,""LISTENING_ADDRESS":"LISTENING_PORT""))
      {
         HTTPSERVER_TEST_DIAG_LOG_ERROR(("Got the wrong header !!!"));
         ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
         goto end;
      }
   }

   /* Send reply */
   (void)mg_printf(conn, "%s", standard_reply);

   (void)sleep(1U);

   /*Post semaphore */
   if(0 != sem_post(&f_cb_sem))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("sem_post failed on f_cb_sem (%d)!!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

   end:

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

static void test_getSocket_cb(mg_conn *conn,
                              const mg_req_info *ri,
                              void *user_data)
{
   int socketfd = 0;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("test_getSocket_cb"));

   user_data = user_data;

   if(0 != strcmp(user_data,
                  userdata))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("strcmp failed (%d)!!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

   if(0 != mg_get_socket(conn,
                         &socketfd))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("mg_getSocket failed !!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }
   else
   {
      HTTPSERVER_TEST_DIAG_LOG_INFO(("Socket %d has been passed to the client", socketfd));
   }

   /* Pass the file descriptor to the client thread */
   f_socketfd = socketfd;

   /*Post semaphore */
   if(0 != sem_post(&f_cb_sem))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("sem_post failed on f_cb_sem (%d)!!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

static void *Client_Thread(void *args)
{
   mg_ctx *ctx = (mg_ctx *)args;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("Client_Thread"));

   /* Semaphore initialization */
   if(-1 == sem_init(&f_thread_sem, 0, 0U))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("sem_init failed on thread_sem (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

   (void)sem_wait(&f_thread_sem);

   HTTPSERVER_TEST_DIAG_LOG_INFO(("f_thread_sem has been released..."));

   (void)sleep(1U);

   /* Write a response to the client */
   if(0 >= send(f_socketfd,
                (const void *)error_reply1,
                strlen(error_reply1),
                0))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

   /*Post semaphore */
   if(0 != sem_post(&f_cb_sem))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("sem_post failed on f_cb_sem (%d)!!!",errno));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

   (void)sem_wait(&f_thread_sem);

   HTTPSERVER_TEST_DIAG_LOG_INFO(("f_thread_sem has been released..."));

   /* Close the socket */
   if(0 != mg_close_socket(ctx,
                           f_socketfd))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("mg_closeSocket failed!!!"));
      ASSERT_TRUE(TEST_PASSED == TEST_FAILED);
   }

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
   (void)SYSTEMUTIL_THR_Exit(NULL);
   return NULL;
}
