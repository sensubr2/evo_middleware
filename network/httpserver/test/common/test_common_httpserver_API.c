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
#include <test_httpserver.h>
#include <test_common_httpserver_API.h>
#include <systemutil_ctx.h>
#include <systemutil_hash_md5.h>
#include <semaphore.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <errno.h>
#include <unistd.h>

#define UNDEFINED_STATUS 0x0fffffff

#define HTTPSERVER_BODY  "MyBody"
#define REQUEST_BUFFER   "GET /test_uri?param1=2&param2=1#54 HTTP/1.1\r\n"  \
      "Host: www.w3.org\r\n"  \
      "Content-Length: 0\r\n"  \
      "\r\n"
#define REQUEST2_BUFFER  "GET /test_uri HTTP/1.1\r\n" \
      "Host: www.w3.org\r\n"  \
      "Content-Length: 0\r\n"  \
      "Authorization: Digest username=\"Username0\", realm=\"stb@host.com\", nonce=\"a271a57db6d657add53a16be212e0a14\", uri=\"/test_uri\", algorithm=MD5, qop=auth, nc=00000001, cnonce=\"1571c529029c02f5\", response=\"59a8df18f95f5c55fdc1289a39fab40c\"\r\n" \
      "\r\n"
#define REQUEST3_BUFFER  "POST /test_uri HTTP/1.1\r\n" \
      "Host: www.w3.org\r\n"  \
      "Content-Length: 9\r\n"  \
      "\r\n"  \
      "MyContent"
#define TEST_POLL_TIMEOUT   60000

#define HTTPSERVER_TEST_MAX_ITERATION 50

#define USERNAME      "Username0"
#define REALM         "stb@host.com"
#define PASSWD        "Passwd0"
#define URI           "/test_uri"
#define METHOD        "GET"
#define NC            "0000001"
#define QOP           "auth"
#define CNONCE        "1571c529029c02f5"

/*-----------------------------static vars-----------------------------*/
static SYSTEMUTIL_CTX_Context gHttpserver_test_Ctx;
static sem_t f_API_client_cb_sem;
static sem_t f_API_client_thread_sem;
static sem_t f_Remote_client_sem;
static HTTPSERVER_API_Connection_t f_conn;
static bool f_test1 = false;
static bool f_post = false;
static const char hex_chars[] = "0123456789abcdef";
/*----------------------------------------------------------------------------*/
/*-----------------------------static functions-----------------------------*/
static void HTTPSERVER_Test_Uri_CB(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data);

static void HTTPSERVER_Test_Uri_CB2(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data);

static void *TestHttpserver_remote_client_Thread(void *args);
static void *TestHttpserver_remote_client_Thread2(void *args);
static void TestHttpserver_CreateRequestWithAuthorization(char * request_buffer,
                                                          int nread);
static void Fake_CB(HTTPSERVER_API_Connection_t conn,
                    HTTPSERVER_API_CB_STATUS_t cb_status,
                    HTTPSERVER_API_UserData_t user_data);
static void TestHttpserver_ConvertHashToHexHash(unsigned char hash[16],
                                                unsigned char hashhex[32]);
static char int2hex(char c);
/*----------------------------------------------------------------------------*/

/*----------------------HTTPSERVER_API_tests----------------------------------*/

/*
 * Call to every API to reach 100% coverage target.
 */
void HTTPSERVER_API_Test_Common_Basic_Coverage()
{
   SYSTEM_STATUS l_status;
   HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   HTTPSERVER_API_Connection_t fake_conn = (HTTPSERVER_API_Connection_t)((void *)pbag);
   char * fake_char = "fake_char";
   char * fake_empty_char = "";
   size_t fake_size = 0U;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Common_Basic_Coverage"));
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Test_Common_Basic_Coverage\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));


   /***** Call all the API with invalid pbag handle ******/
   l_status = HTTPSERVER_API_Register_Uri_CB(HTTPSERVER_API_PBAG_ILLEGAL_VALUE);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_Unregister_Uri_CB(HTTPSERVER_API_PBAG_ILLEGAL_VALUE);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_Get_Socket(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                        NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_Close_Socket(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_Add_Custom_Header(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                               NULL,
                                               NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_SendBody(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                      NULL,
                                      0U,
                                      0U);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_Create(NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_Destroy(HTTPSERVER_API_PBAG_ILLEGAL_VALUE);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                 NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                      HTTPSERVER_API_USERDATA_ILLEGAL_VALUE);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                               NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                  NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                0U);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                               false);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Realm(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                 NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_User(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                  NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Alias(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                 NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                         NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_GetMethod(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                       NULL,
                                       0U);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_GetHeaderById(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                           0,
                                           NULL,
                                           NULL,
                                           NULL,
                                           NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_GetHeaderValue(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                            NULL,
                                            NULL,
                                            NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_GetPostPayload(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                            NULL,
                                            NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_GetQuery(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                      NULL,
                                      NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_GetPath(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                     NULL,
                                     NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_GetRawPath(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                     NULL,
                                     NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_GetDestIpAddr(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                           NULL,
                                           0U);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_GetUri(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                    NULL,
                                    NULL);
   CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_GetVersionString(NULL);

   /***** Now tests invalid parameters with the lib started ******/
   l_status = HTTPSERVER_API_Init();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /** Invalid pbag or connection **/
   l_status = HTTPSERVER_API_Register_Uri_CB(HTTPSERVER_API_PBAG_ILLEGAL_VALUE);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_Unregister_Uri_CB(HTTPSERVER_API_PBAG_ILLEGAL_VALUE);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_Get_Socket(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                         NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_Close_Socket(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_Add_Custom_Header(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                                NULL,
                                                NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_SendBody(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                       NULL,
                                       0U,
                                       0U);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_Create(NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_Destroy(HTTPSERVER_API_PBAG_ILLEGAL_VALUE);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                  NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                       HTTPSERVER_API_USERDATA_ILLEGAL_VALUE);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Uri(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                   NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Port(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                 0U);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                false);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Realm(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                  NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_User(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                 NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                   NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Alias(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                  NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(HTTPSERVER_API_PBAG_ILLEGAL_VALUE,
                                                          NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_GetMethod(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                        NULL,
                                        0U);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_GetHeaderById(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                            0,
                                            NULL,
                                            NULL,
                                            NULL,
                                            NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_GetHeaderValue(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                             NULL,
                                             NULL,
                                             NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_GetPostPayload(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                             NULL,
                                             NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_GetQuery(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                       NULL,
                                       NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_GetPath(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                      NULL,
                                      NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_GetRawPath(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                      NULL,
                                      NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_GetDestIpAddr(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                            NULL,
                                            0U);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_GetUri(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                     NULL,
                                     NULL);
    CU_ASSERT_NOT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    /** Other invalid params with a valid pbag**/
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

   /* Call uri set param function */
   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                               NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                               NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                               "");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                               " ");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                               "..");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call alias set param function */
   l_status = HTTPSERVER_API_PBAG_SetParam_Alias(pbag,
                                                 NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Alias(pbag,
                                                 "");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Alias(pbag,
                                                 " ");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Alias(pbag,
                                                 "..");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Alias(pbag,
                                                 "*");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call path to alias set param function */
   l_status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(pbag,
                                                         NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(pbag,
                                                         "");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(pbag,
                                                         " ");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(pbag,
                                                         "..");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Path_to_Alias(pbag,
                                                         "*");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call user set param function */
   l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag,
                                                NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag,
                                                "");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call realm set param function */
   l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag,
                                                 NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag,
                                                 "");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call passwd set param function */
   l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag,
                                                  NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag,
                                                  "");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call uri cb set param function */
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag,
                                                  NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call ip addr set param function */
   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                  NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag,
                                                  "");
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call port set param function */
   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag,
                                                0U);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call method get param function */
   l_status = HTTPSERVER_API_GetMethod(fake_conn,
                                       NULL,
                                       0U);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetMethod(fake_conn,
                                       "fake_allocated_char",
                                       0U);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call header by id get param function */
   l_status = HTTPSERVER_API_GetHeaderById(fake_conn,
                                           0,
                                           NULL,
                                           NULL,
                                           NULL,
                                           NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderById(fake_conn,
                                           1,
                                           NULL,
                                           NULL,
                                           NULL,
                                           NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderById(fake_conn,
                                           1,
                                           &fake_char,
                                           NULL,
                                           NULL,
                                           NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderById(fake_conn,
                                           1,
                                           &fake_char,
                                           &fake_size,
                                           NULL,
                                           NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderById(fake_conn,
                                           1,
                                           &fake_char,
                                           &fake_size,
                                           &fake_char,
                                           NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call header value get param function */
   l_status = HTTPSERVER_API_GetHeaderValue(fake_conn,
                                            NULL,
                                            NULL,
                                            NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderValue(fake_conn,
                                            fake_char,
                                            NULL,
                                            NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderValue(fake_conn,
                                            fake_char,
                                            &fake_char,
                                            NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call post payload get param function */
   l_status = HTTPSERVER_API_GetPostPayload(fake_conn,
                                            NULL,
                                            NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetPostPayload(fake_conn,
                                            &fake_char,
                                            NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call query get param function */
   l_status = HTTPSERVER_API_GetQuery(fake_conn,
                                      NULL,
                                      NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetQuery(fake_conn,
                                      &fake_char,
                                      NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call path get param function */
   l_status = HTTPSERVER_API_GetPath(fake_conn,
                                     NULL,
                                     NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetPath(fake_conn,
                                     &fake_char,
                                     NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call raw path get param function */
   l_status = HTTPSERVER_API_GetRawPath(fake_conn,
                                     NULL,
                                     NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetRawPath(fake_conn,
                                     &fake_char,
                                     NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call destination IP address get param function */
   l_status = HTTPSERVER_API_GetDestIpAddr(fake_conn,
                                           NULL,
                                           0U);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetDestIpAddr(fake_conn,
                                           fake_char,
                                           0U);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call destination URI get param function */
   l_status = HTTPSERVER_API_GetUri(fake_conn,
                                    NULL,
                                    NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Call add custom headers function */
   l_status = HTTPSERVER_API_Add_Custom_Header(fake_conn,
                                               NULL,
                                               NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_Add_Custom_Header(fake_conn,
                                               fake_char,
                                               NULL);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_Add_Custom_Header(fake_conn,
                                               fake_empty_char,
                                               fake_empty_char);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_Add_Custom_Header(fake_conn,
                                               fake_char,
                                               fake_empty_char);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);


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

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/*
 * One remote client is performing a GET request without authentication.
 * An API client has registered one pbag on the IP and port used by remote client.
 */
void HTTPSERVER_API_Test_Common_Nominal_Scenario(void)
{
   SYSTEM_STATUS l_status;
   HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   char * uri = "/test_uri";
   size_t uri_len = 0U;
   char * ipaddr = "127.0.0.1";
   uint16_t port = 8080U;
   int handle = 0;
   SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;
   char * body = ""HTTPSERVER_BODY"";
   char * method = NULL;
   size_t method_len = 0U;
   char * header_name = NULL;
   size_t header_name_len = 0U;
   char * header_value = NULL;
   size_t header_value_len = 0U;
   char * query = NULL;
   size_t query_len = 0U;
   char * path = NULL;
   size_t path_len = 0U;
   char * dest_ip_addr = NULL;
   size_t dest_ip_addr_len = 0U;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Common_Nominal_Scenario"));
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Test_Common_Nominal_Scenario\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));

   (void)httpserver_remote_client_thread;
   (void)handle;

   f_test1 = true;

   /* Init the 3 semaphores */
   (void)sem_init(&f_API_client_cb_sem,
                  0,
                  0U);
   (void)sem_init(&f_Remote_client_sem,
                  0,
                  0U);
   (void)sem_init(&f_API_client_thread_sem,
                  0,
                  0U);

   /* Init 2 times */
   l_status = HTTPSERVER_API_Init();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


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
                                               uri);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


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


   l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag,
                                               false);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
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
                               TestHttpserver_remote_client_Thread,
                               NULL,
                               gHttpserver_test_Ctx);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Post remote client sem */
   (void)sem_post(&f_Remote_client_sem);

   /* Wait for API client thread sem */
   (void)sem_wait(&f_API_client_thread_sem);

   /* Wait for API client cb sem */
   (void)sem_wait(&f_API_client_cb_sem);

   /* Call Get APIs */
   /* Call Get Method. "VERSION_CONTROL is the longest name of the handled methods */
   method_len = 16U;
   method = HTTPSERVER_TEST_UTIL_malloc((uint32_t)method_len);
   l_status = HTTPSERVER_API_GetMethod(f_conn,
                                       method,
                                       method_len);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetMethod failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
   HTTPSERVER_TEST_DIAG_LOG_INFO(("method : %s", method));
  (void)HTTPSERVER_TEST_UTIL_free(method);

   /* Call Get header value from name. */
   l_status = HTTPSERVER_API_GetHeaderValue(f_conn,
                                            "Host",
                                            &header_value,
                                            &header_value_len);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderValue failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
   HTTPSERVER_TEST_DIAG_LOG_INFO(("header_value : %s", header_value));

   /* Call Get header by id */
   l_status = HTTPSERVER_API_GetHeaderById(f_conn,
                                           1,
                                           &header_name,
                                           &header_name_len,
                                           &header_value,
                                           &header_value_len);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderById failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
   HTTPSERVER_TEST_DIAG_LOG_INFO(("header_name[1] : %s", header_name));
   HTTPSERVER_TEST_DIAG_LOG_INFO(("header_value[1] : %s", header_value));

   /* This one should fail */
   l_status = HTTPSERVER_API_GetHeaderById(f_conn,
                                           27,
                                           &header_name,
                                           &header_name_len,
                                           &header_value,
                                           &header_value_len);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderById should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_ITEM_NOT_FOUND,l_status);

   /* Call Get query. */
   l_status = HTTPSERVER_API_GetQuery(f_conn,
                                      &query,
                                      &query_len);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetQuery failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
   HTTPSERVER_TEST_DIAG_LOG_INFO(("query : %s", query));

   /* Call Get path. */
   l_status = HTTPSERVER_API_GetRawPath(f_conn,
                                     &path,
                                     &path_len);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetRawPath failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_GetPath(f_conn,
                                     &path,
                                     &path_len);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetPath failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
   HTTPSERVER_TEST_DIAG_LOG_INFO(("path : %s", path));

   /* Call Destination IP address API */
   dest_ip_addr_len = (size_t)(INET_ADDRSTRLEN + 1);
   dest_ip_addr = HTTPSERVER_TEST_UTIL_malloc((uint32_t)dest_ip_addr_len);
   l_status = HTTPSERVER_API_GetDestIpAddr(f_conn,
                                           dest_ip_addr,
                                           dest_ip_addr_len);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetDestIpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
   HTTPSERVER_TEST_DIAG_LOG_INFO(("dest_ip_addr : %s", dest_ip_addr));
   (void)HTTPSERVER_TEST_UTIL_free(dest_ip_addr);

   /* Call Get URI. */
   l_status = HTTPSERVER_API_GetUri(f_conn,
                                    uri,
                                    &uri_len);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetUri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_ITEM_NOT_FOUND,l_status);
   HTTPSERVER_TEST_DIAG_LOG_INFO(("uri : %s", uri));

   /* Call Add Custom header API */
   l_status = HTTPSERVER_API_Add_Custom_Header(f_conn,
                                               "CustomHeader",
                                               "customheadervalue1254");
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Call send body API */
   l_status = HTTPSERVER_API_SendBody(f_conn,
                                      (uint8_t *)body,
                                      strlen(body),
                                      200U);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Wait for API client cb sem */
   (void)sem_wait(&f_API_client_cb_sem);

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

   /* Term 2 times */
   l_status = HTTPSERVER_API_Term();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_Term();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Destroy the 3 semaphores */
   (void)sem_destroy(&f_API_client_cb_sem);
   (void)sem_destroy(&f_Remote_client_sem);
   (void)sem_destroy(&f_API_client_thread_sem);

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/*
 * Test one remote client that perform a request and the server is expecting an authentication.
 * Two requests are performed by the remote client.
 * The authentication is here expected to fail at the second time the request is sent.
 */
void HTTPSERVER_API_Test_Common_Digest_Authentication(void)
{
   SYSTEM_STATUS l_status;
   HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   char * ipaddr = "127.0.0.1";
   uint16_t port = 8080U;
   int handle = 0;
   char * body = ""HTTPSERVER_BODY"";
   SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Common_Digest_Authentication"));
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Test_Common_Digest_Authentication\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));


   /*########## Init part ###############*/
   f_test1 = false;

   /* Init the 3 semaphores */
   (void)sem_init(&f_API_client_cb_sem,
                  0,
                  0U);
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
                               TestHttpserver_remote_client_Thread,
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

   /*########## STEP 2 : Wait for the remote client to have received the Unauthorized response ###############*/
   /* Wait for API client thread sem */
   (void)sem_wait(&f_API_client_thread_sem);

   /*########## STEP 3 : Wait for the httpserver to grant the access ###############*/
   /* Wait for API client cb sem */
   (void)sem_wait(&f_API_client_cb_sem);

   /*########## STEP 4 : Send a response to the remote client ###############*/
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

   /*########## STEP 5 : Wait for the remote client to have received the response ###############*/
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


   /* Destroy the 3 semaphores */
   (void)sem_destroy(&f_API_client_cb_sem);
   (void)sem_destroy(&f_Remote_client_sem);
   (void)sem_destroy(&f_API_client_thread_sem);

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void HTTPSERVER_API_Test_Common_Register_Unregister(void)
{
   SYSTEM_STATUS l_status;
   HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   char * uri = "/test_uri";
   char * ipaddr = "127.0.0.1";
   uint16_t port = 8080U;
   int handle = 0;
   int i = 0;
   SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Common_Register_Unregister"));
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Test_Common_Register_Unregister\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));

   (void)httpserver_remote_client_thread;
   (void)handle;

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
                                               uri);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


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


   l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag,
                                               false);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag,
                                                "Username0");
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag,
                                                  "Passwd0");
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


   for(i = 0; i < HTTPSERVER_TEST_MAX_ITERATION ; i++)
   {
       /* Register pbag */
       l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
       if(!SYSTEM_STATUS_IS_OK(l_status))
       {
           HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
       }
       CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

       /* Unregister pbag */
       l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag);
       if(!SYSTEM_STATUS_IS_OK(l_status))
       {
           HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
       }
       CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
   }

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

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/*
 * One remote client is performing a GET request without authentication.
 * An API client has registered many pbags on the IP and port used by remote client.
 * This tests the setparams/register/unregister part.
 */
void HTTPSERVER_API_Test_Common_Usual_Use_Cases(void)
{
   SYSTEM_STATUS l_status;
   HTTPSERVER_API_PBag_t pbag0 = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   HTTPSERVER_API_PBag_t pbag1 = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   HTTPSERVER_API_PBag_t pbag2 = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   HTTPSERVER_API_PBag_t pbag3 = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   HTTPSERVER_API_PBag_t pbag4 = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   HTTPSERVER_API_PBag_t pbag5 = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   HTTPSERVER_API_PBag_t pbag6 = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   HTTPSERVER_API_PBag_t pbag7 = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   HTTPSERVER_API_PBag_t pbag8 = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   char * uri1 = "/test_uri1";
   char * uri2 = "/test_uri2";
   char * uri3 = "/*";
   char * ipaddr0 = "localhost";
   char * ipaddr1 = "127.0.0.1";
   char * ipaddr2 = "0.0.0.0";
   char * ipaddr3 = "[3ffe::127.0.0.1]";
   char * ipaddr4 = "[::]";
   uint16_t port1 = 8080U;
   uint16_t port2 = 8081U;
   uint16_t port3 = 8082U;
   uint16_t port4 = 8083U;
   uint16_t port5 = 8084U;
   uint16_t port6 = 8085U;
   uint32_t unused = 0U;
   HTTPSERVER_API_Connection_t fake_conn = (HTTPSERVER_API_Connection_t)&unused;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Common_Usual_Use_Cases"));
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Test_Common_Usual_Use_Cases\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));

   (void)port5;
   (void)ipaddr3;
   (void)ipaddr4;
   (void)pbag6;
   (void)pbag7;

   l_status = HTTPSERVER_API_Init();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /*######################Test schemes registration #####################"*/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("##Test schemes registration ##"));

   /*************Add pbag1 127.0.0.1:8083 / * pattern ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag1 127.0.0.1:8083 /* **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag1)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag1,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag1,
                                               uri3);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag1,
                                                  ipaddr1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag1,
                                                port4);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /*************Add pbag2 127.0.0.1:8080 /test_uri1 ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag2 127.0.0.1:8080 /test_uri1 **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag2)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag2,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag2,
                                               uri1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag2,
                                                  ipaddr1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag2,
                                                port4);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag2);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB is ok and should not  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_ALREADY_EXIST,l_status);

   /* Destroy unregistered pbag */
   l_status = HTTPSERVER_API_PBAG_Destroy(pbag2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Unregister pbag */
   l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Destroy pbag */
   l_status = HTTPSERVER_API_PBAG_Destroy(pbag1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /*###################Tests different valid parameters for the triplets ip:port uri #########*/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("##Tests different valid parameters for the triplets ip:port uri ##"));

   /*************Add pbag0 localhost:8080 /test_uri1 ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag0 localhost:8080 /test_uri1 **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag0);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag0)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag0,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag0,
                                               uri1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag0,
                                                  ipaddr0);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag0,
                                                port1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag0);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag0);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_PBAG_Destroy(pbag0);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   /*************Add pbag1 127.0.0.1:8080 /test_uri1 ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag1 127.0.0.1:8080 /test_uri1 **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag1)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag1,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag1,
                                               uri1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag1,
                                                  ipaddr1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag1,
                                                port1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Try to set params again : should fail */
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Try to set params again : should fail **"));

   /* Set pbag params */
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag1,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag1,
                                               uri1);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag1,
                                                  ipaddr1);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag1,
                                                port1);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag1,
                                                      NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb_Data should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag1,
                                               false);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag1,
                                                 "realm");
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag1,
                                                "user");
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag1,
                                                  "passwd");
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   /*************Add pbag2 127.0.0.1:8080 /test_uri1 ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag2 127.0.0.1:8080 /test_uri1 **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag2)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag2,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag2,
                                               uri1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag2,
                                                  ipaddr1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag2,
                                                port1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag2);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB is ok and should not  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_ALREADY_EXIST,l_status);

   /* Destroy unregistered pbag */
   l_status = HTTPSERVER_API_PBAG_Destroy(pbag2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /*************Add pbag2 127.0.0.1:8080 /test_uri2 ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag2 127.0.0.1:8080 /test_uri2 **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag2)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag2,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag2,
                                               uri2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag2,
                                                  ipaddr1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag2,
                                                port1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /*************Add pbag3 0.0.0.0:8080 /test_uri1 ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag3 0.0.0.0:8080 /test_uri1 **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag3);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag3)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag3,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag3,
                                               uri1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag3,
                                                  ipaddr2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag3,
                                                port1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag3);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_ALREADY_EXIST,l_status);

   /* Destroy unregistered pbag */
   l_status = HTTPSERVER_API_PBAG_Destroy(pbag3);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /*************Add pbag3 0.0.0.0:8081 /test_uri1 ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag3 0.0.0.0:8081 /test_uri1 **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag3);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag3)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag3,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag3,
                                               uri1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag3,
                                                  ipaddr2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag3,
                                                port2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag3);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /*************Add pbag4 127.0.0.1:8082 /test_uri1 ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag4 127.0.0.1:8082 /test_uri1 **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag4);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag4)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag4,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag4,
                                               uri1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag4,
                                                  ipaddr1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag4,
                                                port3);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag4);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

#if 0 /*ipv6 not ready */
   /*************Add pbag6 [3ffe::127.0.0.1]:8084 /test_uri1 ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag6 [3ffe::127.0.0.1]:8084 /test_uri1 **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag6);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag6)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag6,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag6,
                                               uri1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag6,
                                                  ipaddr3);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag6,
                                                port5);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag6);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /*************Add pbag7 [::]:8084 /test_uri1 ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag7 [::]:8084 /test_uri1 **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag7);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag7)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag7,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag7,
                                               uri1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag7,
                                                  ipaddr4);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag7,
                                                port5);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag7);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_PBAG_Destroy(pbag7);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
#endif

   /*************Add pbag8 127.0.0.1:8085 ssl /test_uri1 ******************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Add pbag8 127.0.0.1:8085 ssl /test_uri1 **"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag8);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag8)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag8,
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag8,
                                               uri1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag8,
                                                  ipaddr1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag8,
                                                port6);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag8,
                                               true);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag8);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB should currently failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_LISTEN_SOCKET_ERROR,l_status);

   /************* Unregister all pbags ************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("** Unregister all pbags **"));

   l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag3);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag4);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

#if 0 /*ipv6 not ready */
   l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag6);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
#endif

#if 0  /* SSL is not yet ready */
   l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag8);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
#endif

   /******************* Destroy all pbags *************/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("** Destroy all pbags **"));

   l_status = HTTPSERVER_API_PBAG_Destroy(pbag1);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_PBAG_Destroy(pbag2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_PBAG_Destroy(pbag3);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_PBAG_Destroy(pbag4);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

#if 0 /*ipv6 not ready */
   l_status = HTTPSERVER_API_PBAG_Destroy(pbag6);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
#endif

   l_status = HTTPSERVER_API_PBAG_Destroy(pbag8);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /*###################Tests different invalid parameters for the triplets ip:port uri #########*/
   HTTPSERVER_TEST_DIAG_LOG_INFO(("##Tests different invalid parameters for the triplets ip:port uri ##"));

   /* Create pbag */
   l_status = HTTPSERVER_API_PBAG_Create(&pbag5);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
   }
   else if(HTTPSERVER_API_PBAG_ILLEGAL_VALUE == pbag5)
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
   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag5,
                                                0U);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag5,
                                                  "");
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag5,
                                                  NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag5,
                                               "");
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag5,
                                               NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag5,
                                                 "");
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag5,
                                                 NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag5,
                                                "");
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag5,
                                                NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag5,
                                                  "");
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag5,
                                                  NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag5,
                                                 NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag5,
                                                      NULL);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb_Data failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   /* Destroyed pbag */
   l_status = HTTPSERVER_API_PBAG_Destroy(pbag5);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /*###################Calls to API with invalid parameters but with the library started #########*/

   l_status = HTTPSERVER_API_Register_Uri_CB(HTTPSERVER_API_PBAG_ILLEGAL_VALUE);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_Register_Uri_CB(pbag1);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_Unregister_Uri_CB(HTTPSERVER_API_PBAG_ILLEGAL_VALUE);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_Unregister_Uri_CB(pbag1);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_Get_Socket(fake_conn,
                                        NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Get_Socket should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_Close_Socket(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Close_Socket should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_Add_Custom_Header(fake_conn,
                                               NULL,
                                               NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Add_Custom_Header should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_Add_Custom_Header(fake_conn,
                                               "",
                                               NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Add_Custom_Header should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_Add_Custom_Header(fake_conn,
                                               "",
                                               "");
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Add_Custom_Header should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_Add_Custom_Header(fake_conn,
                                               uri1,
                                               "");
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Add_Custom_Header should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_SendBody(HTTPSERVER_API_CONNECTION_ILLEGAL_VALUE,
                                      NULL,
                                      0U,
                                      0U);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_Create(NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_Destroy(HTTPSERVER_API_PBAG_ILLEGAL_VALUE);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_PBAG_Destroy(pbag1);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(pbag1,
                                                 Fake_CB);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(pbag1,
                                                      (HTTPSERVER_API_UserData_t)((void *)uri1));
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb_Data should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag1,
                                               uri1);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag1,
                                                  uri1);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag1,
                                                1U);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag1,
                                               false);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Realm(pbag1,
                                                 uri1);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_User(pbag1,
                                                uri1);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(pbag1,
                                                  uri1);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   l_status = HTTPSERVER_API_GetMethod(fake_conn,
                                       NULL,
                                       0U);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetMethod should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetMethod(fake_conn,
                                       uri1,
                                       0U);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetMethod should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderById(fake_conn,
                                           0,
                                           NULL,
                                           NULL,
                                           NULL,
                                           NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderById should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderById(fake_conn,
                                           -1,
                                           NULL,
                                           NULL,
                                           NULL,
                                           NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderById should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderById(fake_conn,
                                           -1,
                                           (void *)uri1,
                                           NULL,
                                           NULL,
                                           NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderById should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderById(fake_conn,
                                           -1,
                                           (void *)uri1,
                                           (void *)uri1,
                                           NULL,
                                           NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderById should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderById(fake_conn,
                                           -1,
                                           (void *)uri1,
                                           (void *)uri1,
                                           (void *)uri1,
                                           NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderById should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderValue(fake_conn,
                                            NULL,
                                            NULL,
                                            NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderValue should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderValue(fake_conn,
                                            uri1,
                                            NULL,
                                            NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderValue should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetHeaderValue(fake_conn,
                                            uri1,
                                            (void *)uri1,
                                            NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetHeaderValue should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetPostPayload(fake_conn,
                                            NULL,
                                            NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetPostPayload should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetPostPayload(fake_conn,
                                            (void *)uri1,
                                            NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetPostPayload should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetQuery(fake_conn,
                                      (void *)NULL,
                                      NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetQuery should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetQuery(fake_conn,
                                      (void *)uri1,
                                      NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetQuery should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetPath(fake_conn,
                                     (void *)NULL,
                                     NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetPath should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetPath(fake_conn,
                                     (void *)uri1,
                                     NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetPath should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetRawPath(fake_conn,
                                     (void *)NULL,
                                     NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetRawPath should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetRawPath(fake_conn,
                                     (void *)uri1,
                                     NULL);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetRawPath should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetDestIpAddr(fake_conn,
                                           (void *)NULL,
                                           0U);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetDestIpAddr should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_GetDestIpAddr(fake_conn,
                                           (void *)uri1,
                                           0U);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
       HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetDestIpAddr should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   /* Term */
   l_status = HTTPSERVER_API_Term();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}


/*
 * API client takes the management of the socket, then gives it back to httpserver.
 */
void HTTPSERVER_API_Test_Common_GetCloseSocket_Scenario(void)
{
   SYSTEM_STATUS l_status;
   HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   char * uri = "/test_uri";
   char * ipaddr = "127.0.0.1";
   uint16_t port = 8080U;
   int handle = 0;
   int socketfd = -1;
   SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread2 = SYSTEMUTIL_THR_INITIALIZER;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Common_GetCloseSocket_Scenario"));
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Test_Common_GetCloseSocket_Scenario\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));

   /* Init the 3 semaphores */
   (void)sem_init(&f_API_client_cb_sem,
                  0,
                  0U);
   (void)sem_init(&f_Remote_client_sem,
                  0,
                  0U);
   (void)sem_init(&f_API_client_thread_sem,
                  0,
                  0U);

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
                                                 (HTTPSERVER_API_Uri_CB_t) HTTPSERVER_Test_Uri_CB2);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag,
                                               uri);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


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


   l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag,
                                               false);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   /* Launch the remote client thread */
   (void)SYSTEMUTIL_THR_Init();
   (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                      HTTPSERVER_TEST_UTIL_malloc,
                                      HTTPSERVER_TEST_UTIL_free,
                                      HTTPSERVER_TEST_UTIL_PrintMsg,
                                      HTTPSERVER_TEST_UTIL_PrintErrFunc);

   (void)SYSTEMUTIL_THR_SetDetachState(&httpserver_remote_client_thread2,
                                       SYSTEMUTIL_THR_STATE_JOINABLE);

   (void)SYSTEMUTIL_THR_Create(&httpserver_remote_client_thread2,
                               "REMOTE_CLIENT_THREAD",
                               TestHttpserver_remote_client_Thread2,
                               NULL,
                               gHttpserver_test_Ctx);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Post remote client sem */
   (void)sem_post(&f_Remote_client_sem);

   /* Wait for API client thread sem */
   (void)sem_wait(&f_API_client_thread_sem);

   /* Wait for API client cb sem */
   (void)sem_wait(&f_API_client_cb_sem);

   /* Call APIs : should fail */
   HTTPSERVER_TEST_DIAG_LOG_INFO(("**Call APIs : should fail**"));

   /* Call to getSocket */
   l_status = HTTPSERVER_API_Get_Socket(f_conn,
                                        &socketfd);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Get_Socket should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   /* Call Add Custom header API */
   l_status = HTTPSERVER_API_Add_Custom_Header(f_conn,
                                               "CustomHeader",
                                               "customheadervalue1254");
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Add_Custom_Header should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   /* Call send body API */
   l_status = HTTPSERVER_API_SendBody(f_conn,
                                      (uint8_t *)"MyBody",
                                      strlen("MyBody"),
                                      200U);
   if(SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody should have failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_FAILURE,l_status);

   /* Give back the socket management to httpserver */
   l_status = HTTPSERVER_API_Close_Socket(f_conn);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Close_Socket failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Give back the socket management to httpserver again*/
   l_status = HTTPSERVER_API_Close_Socket(f_conn);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Close_Socket failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Post remote client sem */
   (void)sem_post(&f_Remote_client_sem);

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
   (void)SYSTEMUTIL_THR_Join(&httpserver_remote_client_thread2,
                             (void *)&handle);

   l_status = HTTPSERVER_API_Term();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   /* Destroy the 3 semaphores */
   (void)sem_destroy(&f_API_client_cb_sem);
   (void)sem_destroy(&f_Remote_client_sem);
   (void)sem_destroy(&f_API_client_thread_sem);

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/*
 * One remote client is performing a GET request without authentication.
 * An API client has registered one pbag on the IP and port used by remote client.
 */
void HTTPSERVER_API_Test_Common_POST_Scenario(void)
{
   SYSTEM_STATUS l_status;
   HTTPSERVER_API_PBag_t pbag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   char * uri = "/test_uri";
   char * ipaddr = "127.0.0.1";
   uint16_t port = 8080U;
   int handle = 0;
   SYSTEMUTIL_THR_Thread_t httpserver_remote_client_thread = SYSTEMUTIL_THR_INITIALIZER;
   char * body = ""HTTPSERVER_BODY"";
   char * method = NULL;
   size_t method_len = 0U;
   char * payload = NULL;
   size_t payload_len = 0U;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Common_POST_Scenario"));
   my_printf(("##################################################\n"));
   my_printf(("HTTPSERVER_API_Test_Common_POST_Scenario\n"));
   my_printf(("##################################################\n"));
   my_printf(("\n"));

   f_test1 = true;
   f_post = true;

   /* Init the 3 semaphores */
   (void)sem_init(&f_API_client_cb_sem,
                  0,
                  0U);
   (void)sem_init(&f_Remote_client_sem,
                  0,
                  0U);
   (void)sem_init(&f_API_client_thread_sem,
                  0,
                  0U);

   /*Init*/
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
                                               uri);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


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


   l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(pbag,
                                               false);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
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
                               TestHttpserver_remote_client_Thread,
                               NULL,
                               gHttpserver_test_Ctx);

   /* Register pbag */
   l_status = HTTPSERVER_API_Register_Uri_CB(pbag);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Post remote client sem */
   (void)sem_post(&f_Remote_client_sem);

   /* Wait for API client thread sem */
   (void)sem_wait(&f_API_client_thread_sem);

   /* Wait for API client cb sem */
   (void)sem_wait(&f_API_client_cb_sem);

   /* Call Get APIs */
   /* Call Get Method. "VERSION_CONTROL is the longest name of the handled methods */
   method_len = 16U;
   method = HTTPSERVER_TEST_UTIL_malloc((uint32_t)method_len);
   l_status = HTTPSERVER_API_GetMethod(f_conn,
                                       method,
                                       method_len);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetMethod failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
   HTTPSERVER_TEST_DIAG_LOG_INFO(("method : %s", method));
  (void)HTTPSERVER_TEST_UTIL_free(method);

  /* Call get post payload */
  l_status = HTTPSERVER_API_GetPostPayload(f_conn,
                                           &payload,
                                           &payload_len);
  if(!SYSTEM_STATUS_IS_OK(l_status))
  {
     HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetPostPayload failed  (status : %#x)",l_status));
  }
  CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
  HTTPSERVER_TEST_DIAG_LOG_INFO(("Post payload : %s",payload));

   /* Call send body API */
   l_status = HTTPSERVER_API_SendBody(f_conn,
                                      (uint8_t *)body,
                                      strlen(body),
                                      200U);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Wait for API client cb sem */
   (void)sem_wait(&f_API_client_cb_sem);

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


   /* Destroy the 3 semaphores */
   (void)sem_destroy(&f_API_client_cb_sem);
   (void)sem_destroy(&f_Remote_client_sem);
   (void)sem_destroy(&f_API_client_thread_sem);

   f_post = false;

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

/*---------------------------------------------------------------------------*/

/************Callbacks ***********************************************************/

static void HTTPSERVER_Test_Uri_CB(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data)
{
   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Uri_CB"));
   HTTPSERVER_TEST_DIAG_LOG_PARAMS(("conn : %p, cb_status : %d, user_data : %p",conn,cb_status,user_data));

   (void)user_data;

   f_conn = conn;

   /* Post API client cb sem */
   (void)sem_post(&f_API_client_cb_sem);

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

static void HTTPSERVER_Test_Uri_CB2(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data)
{
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
   int socketfd = -1;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_Test_Uri_CB2"));
   HTTPSERVER_TEST_DIAG_LOG_PARAMS(("conn : %p, cb_status : %d, user_data : %p",conn,cb_status,user_data));

   (void)user_data;

   f_conn = conn;

   /* Get the socket management */
   l_status = HTTPSERVER_API_Get_Socket(conn,
                                        &socketfd);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Get_Socket failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   /* Post API client cb sem */
   (void)sem_post(&f_API_client_cb_sem);

   HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

static void *TestHttpserver_remote_client_Thread(void *args)
{
   char buffer[1024U];
   char * request_buf = REQUEST_BUFFER;
   char * request3_buf = REQUEST3_BUFFER;
   char * request1_buf_tmp = NULL;
   size_t request1_buf_tmp_len = 0U;
   int sock;
   struct sockaddr_in sa;
   uint16_t port = 8080U;
   int nread = 0;
   struct pollfd pollfd_sock;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread"));
   my_printf(("TestHttpserver_remote_client_Thread\n"));
   my_printf(("===================================\n"));
   my_printf(("\n"));

   (void)args;

   /*########## Init part ###############*/
   if(true == f_post)
   {
      request1_buf_tmp = request3_buf;
      request1_buf_tmp_len = strlen(request3_buf);
   }
   else
   {
      request1_buf_tmp = request_buf;
      request1_buf_tmp_len = strlen(request_buf);
   }

   (void)memset(buffer,0,sizeof(1024U));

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
   }
   else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
   }
   else
   {
      /* Mis ra*/
   }

   /*########## STEP 2 : Send a request to the httpserver###############*/
   /* Send the request */
   if(0 >= send(sock, (const void *)request1_buf_tmp, request1_buf_tmp_len, 0))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
   }

   HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request1_buf_tmp));

   /*########## STEP 3 : Tell the API client that the first message has been sent###############*/
   /* Post the client thread sem */
   (void)sem_post(&f_API_client_thread_sem);

   (void)memset(buffer,0,sizeof(1024U));

   /*########## STEP 4 : Wait for the httpserver to respond with Unauthorized###############*/
   /* Poll on the socket fd */
   pollfd_sock.fd = sock;
   pollfd_sock.events = POLLIN;
   pollfd_sock.revents = 0;
   if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
   }

   /* Process received data */
   /* Get the data from the server and compare to the expected answer */
   nread = recv(sock,(void *)buffer,1024U,0);
   buffer[nread] = '\0';
   if(0 >= nread)
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
   }

   HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer received : %s",buffer));

   if(f_test1)
   {
      goto end;
   }

   TestHttpserver_CreateRequestWithAuthorization(buffer,
                                                 nread);

   /*########## STEP 5 : Send the request with the right Authorization header###############*/
   /* Send the 2nd request */
   if(0 >= send(sock, (const void *)buffer, strlen(buffer), 0))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
   }

   HTTPSERVER_TEST_DIAG_LOG_INFO(("request2 sent : %s",buffer));

   (void)memset(buffer,0,sizeof(1024U));

   /*########## STEP 6 : Wait for the API client to send a response using httpserver API###############*/
   /* Poll on the socket fd */
   pollfd_sock.fd = sock;
   pollfd_sock.events = POLLIN;
   pollfd_sock.revents = 0;
   if(0 >= poll(&pollfd_sock,1,TEST_POLL_TIMEOUT))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("poll failed, errno %d",errno));
   }

   /* Process received data */
   /* Get the data from the server and compare to the expected answer */
   nread = recv(sock,(void *)buffer,1024U,0);
   buffer[nread] = '\0';
   if(0 >= nread)
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("recv on socket failed (%d) !!!",errno));
   }

   HTTPSERVER_TEST_DIAG_LOG_INFO(("buffer2 received : %s",buffer));

   /*########## STEP 7 : Tell the API client that the response has been received###############*/
   (void)sem_post(&f_API_client_thread_sem);

   end:
   (void)close(sock);
   my_printf(("Leaving TestHttpserver_remote_client_Thread\n"));
   my_printf(("\n"));

   SYSTEMUTIL_THR_Exit(NULL);

   return NULL;
}

static void *TestHttpserver_remote_client_Thread2(void *args)
{
   char buffer[1024U];
   char * request_buf = REQUEST_BUFFER;
   int sock;
   struct sockaddr_in sa;
   uint16_t port = 8080U;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_remote_client_Thread2"));
   my_printf(("TestHttpserver_remote_client_Thread2\n"));
   my_printf(("====================================\n"));
   my_printf(("\n"));

   (void)args;

   (void)memset(buffer,0,sizeof(1024U));

   /* Open a socket */
   (void)memset(&sa,0,sizeof(struct sockaddr_in));

   sa.sin_family = (sa_family_t)AF_INET;
   sa.sin_addr.s_addr = inet_addr("127.0.0.1");
   sa.sin_port = htons((uint16_t) port);

   /* Wait for remote client sem */
   (void)sem_wait(&f_Remote_client_sem);

   sock = socket(AF_INET, SOCK_STREAM, 0);
   if(-1 == sock)
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("socket failed (%d) !!!",errno));
   }
   else if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("connect failed (%d) !!!",errno));
   }
   else
   {
      /* Mis ra*/
   }

   /* Send the request */
   if(0 >= send(sock, (const void *)request_buf, strlen(request_buf), 0))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("send failed (%d) !!!",errno));
   }

   HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

   /* Post the client thread sem */
   (void)sem_post(&f_API_client_thread_sem);

   /* Wait for remote client sem */
   (void)sem_wait(&f_Remote_client_sem);

   (void)close(sock);

   my_printf(("Leaving TestHttpserver_remote_client_Thread2\n"));
   my_printf(("\n"));

   SYSTEMUTIL_THR_Exit(NULL);

   return NULL;
}

static void TestHttpserver_CreateRequestWithAuthorization(char * request_buffer,
                                                          int nread)
{
    char HA1[16] = {0};
    char HA2[16] = {0};
    char a1[33] = {0};
    char a2[33] = {0};
    SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_OK;
    SYSTEMUTIL_HASH_MD5_Context_t mdContext = NULL;
    char nonce[33U] = {0};
    char response[16U] = {0};
    char responseHex[33U] = {0};
    char * ptr = NULL;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("TestHttpserver_CreateRequestWithAuthorization"));

    (void)nread;
    (void)l_status;

    /* Parse the received buffer to get needed informations */
    if(NULL != (ptr = strstr(request_buffer,"WWW-Authenticate:")))
    {
        if(NULL != (ptr = strstr(request_buffer,"nonce=")))
        {
            ptr = ptr + strlen("nonce=") + 1U;
            (void)strncat(nonce,ptr,32U);
        }
    }

    /*** Prepare Authorization header ****/
    /* Create HA1 : username:realm:passwd */
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_CreateContext(&mdContext,
                                                                          gHttpserver_test_Ctx))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_CreateContext failed !!! (%#x)",l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Update(mdContext,
                                                                        (uint8_t *)""USERNAME":"REALM":"PASSWD"",
                                                                        (uint32_t)strlen(""USERNAME":"REALM":"PASSWD"")))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Update failed !!! (%#x)",l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Final(mdContext,
                                                                       (uint8_t *)HA1))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Final failed !!! (%#x)",l_status));
    }
    else
    {

    }
    /* Destroy md5 context */
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_DestroyContext(&mdContext,
                                                                           gHttpserver_test_Ctx))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_CreateContext failed !!! (%#x)",l_status));
    }

    /* Convert HA1 to a1 */
    TestHttpserver_ConvertHashToHexHash((unsigned char *)HA1,
                                        (unsigned char *)a1);
    a1[32] = '\0';
    HTTPSERVER_TEST_DIAG_LOG_INFO(("a1 : %s",a1));

    /* Create HA2 : method:uri */
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_CreateContext(&mdContext,
                                                                          gHttpserver_test_Ctx))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_CreateContext failed !!! (%#x)",l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Update(mdContext,
                                                                        (uint8_t *)""METHOD":"URI"",
                                                                        (uint32_t)strlen(""METHOD":"URI"")))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Update failed !!! (%#x)",l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Final(mdContext,
                                                                       (uint8_t *)HA2))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Final failed !!! (%#x)",l_status));
    }
    else
    {

    }
    /* Destroy md5 context */
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_DestroyContext(&mdContext,
                                                                           gHttpserver_test_Ctx))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_CreateContext failed !!! (%#x)",l_status));
    }

    /* Convert HA2 to a2 */
    TestHttpserver_ConvertHashToHexHash((unsigned char *)HA2,
                                        (unsigned char *)a2);
    a2[32] = '\0';
    HTTPSERVER_TEST_DIAG_LOG_INFO(("a2 : %s",a2));



    /* Create Response : a1:nonce:nc:cnonce:qop:a2 */
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_CreateContext(&mdContext,
                                                                          gHttpserver_test_Ctx))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_CreateContext failed !!! (%#x)",l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Update(mdContext,
                                                                        (uint8_t *)a1,
                                                                        32U))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Update failed !!! (%#x)",l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Update(mdContext,
                                                                        (uint8_t *)":",
                                                                        (uint32_t)strlen(":")))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Update failed !!! (%#x)",l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Update(mdContext,
                                                                        (uint8_t *)nonce,
                                                                        (uint32_t)strlen(nonce)))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Update failed !!! (%#x)",l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Update(mdContext,
                                                                        (uint8_t *)":"NC":"CNONCE":"QOP":",
                                                                        (uint32_t)strlen(":"NC":"CNONCE":"QOP":")))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Update failed !!! (%#x)",l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Update(mdContext,
                                                                        (uint8_t *)a2,
                                                                        32U))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Update failed !!! (%#x)",l_status));
    }
    else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Final(mdContext,
                                                                       (uint8_t *)response))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Final failed !!! (%#x)",l_status));
    }
    else
    {

    }
    /* Destroy md5 context */
    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_DestroyContext(&mdContext,
                                                                           gHttpserver_test_Ctx))))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_CreateContext failed !!! (%#x)",l_status));
    }

    /* Convert response to responseHex */
    TestHttpserver_ConvertHashToHexHash((unsigned char *)response,
                                        (unsigned char *)responseHex);
    responseHex[32] = '\0';

    HTTPSERVER_TEST_DIAG_LOG_INFO(("responseHex : %s",responseHex));

    HTTPSERVER_TEST_DIAG_LOG_INFO(("nonce : %.32s",nonce));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("responseHex : %.32s",responseHex));

    (void)memset(request_buffer,0,1024U);

    /* Create the new request */
    (void)snprintf(request_buffer,
                   1024U,
                   "GET /test_uri HTTP/1.1\r\n"
                   "Host: www.w3.org\r\n"
                   "Content-Length: 0\r\n"
                   "Authorization: Digest username=\""USERNAME"\", realm=\""REALM"\", nonce=\"%s\", uri=\""URI"\", algorithm=MD5, qop="QOP", nc="NC", cnonce=\""CNONCE"\", response=\"%s\"\r\n"
                   "\r\n",
                   nonce,
                   responseHex);
}

static void Fake_CB(HTTPSERVER_API_Connection_t conn,
                    HTTPSERVER_API_CB_STATUS_t cb_status,
                    HTTPSERVER_API_UserData_t user_data)
{
    (void)conn;
    (void)cb_status;
    (void)user_data;
}

LINT_ERRORS_ONLY /* Tests */
static void TestHttpserver_ConvertHashToHexHash(unsigned char hash[16],
                                                unsigned char hashhex[32])
{
    unsigned short i;

    for (i = 0; i < 16; i++)
    {
        hashhex[i*2] = int2hex((hash[i] >> 4) & 0xf);
        hashhex[i*2+1] = int2hex(hash[i] & 0xf);
    }
}

static char int2hex(char c)
{
    return hex_chars[(c & 0x0F)];
}
LINT_RESTORE


void HTTPSERVER_API_Test_GetDocRoot(void)
{
   SYSTEM_STATUS l_status;
   char *doc_root = NULL;
   size_t doc_root_len;
   bool test = false;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_GetDocRoot"));

   l_status = HTTPSERVER_API_Init();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


   l_status = HTTPSERVER_API_GetDocRoot(&doc_root, &doc_root_len);
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetDocRoot failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
   test = (doc_root != NULL);
   CU_ASSERT_TRUE(test);

   l_status = HTTPSERVER_API_Term();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
}

void HTTPSERVER_API_Test_GetDocRoot_LibNotInitialized(void)
{
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
   char *doc_root = NULL;
   size_t doc_root_len;
   bool test = false;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_GetDocRoot_LibNotInitialized"));

   l_status = HTTPSERVER_API_GetDocRoot(&doc_root, &doc_root_len);

   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_LIB_NOT_INITIALISED,l_status);
   test = (doc_root == NULL);
   CU_ASSERT_TRUE(test);
}

void HTTPSERVER_API_Test_GetDocRoot_InvalidParam(void)
{
   SYSTEM_STATUS l_status;
   char **doc_root = NULL;
   size_t doc_root_len;

   HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_GetDocRoot_InvalidParam"));

   l_status = HTTPSERVER_API_Init();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

   l_status = HTTPSERVER_API_GetDocRoot(doc_root, &doc_root_len);
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_INVALID_PARAMETER,l_status);

   l_status = HTTPSERVER_API_Term();
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
   }
   CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
}
