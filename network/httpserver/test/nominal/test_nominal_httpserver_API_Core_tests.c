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
#include <test_nominal_httpserver_API.h>
#include <systemutil_ctx.h>
#include <semaphore.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <poll.h>
#include <errno.h>
#include "http_api.h"
#include <unistd.h>
#include <fcntl.h>
#include <strings.h>

#define UNDEFINED_STATUS 0x0fffffff
#define SLEEP_VALUE   0U
#define MAX_STRING_LEN    256U
#define MAX_BUFFER_LEN   1024U
#define POLL_TIMEOUT_MS  1000
#define MAX_CONNECTION_TAB 20U

/*-----------------------------static vars-----------------------------*/
static SYSTEMUTIL_CTX_Context gHttpserver_test_Ctx;

/*SYSTEMUTIL_THR_Thread_t sock_thread;*/
/*----------------------------------------------------------------------------*/


/**********************************************************************************/
/************ DIGEST TESTS*****************
 *
 *********************************************************************************/


typedef  void *(*acs_routine) (void *arg);

typedef  struct s_myBag
{
        int                     test_index;
        int                     reg_mask; /*1 pour panorama, 2 pour acs, 3 pour les deux*/
        int                     wait_for_register;
        HTTPSERVER_API_PBag_t   pBag;
        SYSTEMUTIL_THR_Thread_t acs_thread;
        HTTPSERVER_API_Uri_CB_t cbk;
        acs_routine             acs_func;
        char                    acs_url[MAX_STRING_LEN];
        char*                   user;
        char*                   passwd; /*un passwd sans login n'est pas setté dans l'acs*/
        char*                   uri;
        char*                   ipaddr;
        uint16_t                port;
        char*                   realm; /*un realm sans login n'est pas testé */
        bool                    isSSL;
        char                    header[MAX_STRING_LEN];
        char*                   body;
        int                     response;
        HTTP_API_Option_t       method;
        sem_t                   panorama_sem;
        bool                    register_status;

}myBag_t;


/*int socketfd = -1;*/
typedef struct myconnection
{
        HTTPSERVER_API_Connection_t conn;
        int socketfd;
        pthread_t sock_thread;
}my_connection_t;
my_connection_t s_conn_tab[MAX_CONNECTION_TAB];
/*int counter = -1;*/

/*----------------------------------------------------------------------------*/
/*-----------------------------static functions-----------------------------*/
static void panorama_cbk(HTTPSERVER_API_Connection_t conn,
                         HTTPSERVER_API_CB_STATUS_t cb_status,
                         HTTPSERVER_API_UserData_t user_data);
static void silent_panorama_cbk(HTTPSERVER_API_Connection_t conn,
                                HTTPSERVER_API_CB_STATUS_t cb_status,
                                HTTPSERVER_API_UserData_t user_data);
static void* sock_func(void* arg);
static void panorama_cbk_getSocket(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data);

static void* acs_thread_base(int registerCBK_status, bool unregister_pbag, bool get_ip_addr, void* arg);
static void* acs_thread1(void* arg);
#if 0
static void* acs_thread_all_addr(void* arg);
#endif
static void* acs_thread_err_register(void* arg);
static void* acs_thread_exist_register(void* arg);
static void* acs_thread_listensockerr_register(void* arg);
static void* acs_thread_unregister(void* arg);
static void* acs_thread_sock(void* arg);
#if 0
static void* sock_func2(void* arg);
static void* acs_thread_max_register(void* arg);
#endif

static SYSTEM_STATUS HTTPSERVER_API_Test_PBag_SetAll(myBag_t *myBag);
static SYSTEM_STATUS SetNominalOptions(HTTP_API_Handle_t *handle);

#if 0
static int progressionCB (void *clientp, double dltotal, double dlnow, double ultotal, double ulnow);
#endif
static size_t bodyCB(char *buffer, size_t size, size_t nitems, void *outstream);
static size_t headerCB (void *ptr, size_t size, size_t nmemb, void *stream);
static size_t debugCB (HTTP_API_Handle_t *handle, HTTP_API_DebugInfoType_t infoType, char *info, size_t size, void *userData);
static void wait_for(int i);
void test_bags(int idx);
void acs_socket(int registerCBK_status, bool unregister_pbag, bool get_ip_addr, void* arg);
void acs_perform(int registerCBK_status, bool unregister_pbag, bool get_ip_addr, void* arg);
void register_panorama(int registerCBK_status, bool unregister_pbag, void* arg);
/***************************************************************************/

int g_current_bags = -1;
#define SIZE_MYBAG(i) (sizeof(myBags##i)/sizeof(myBags##i[0]))

/* il faut ajouter des lignes à la fin et ne pas supprimer des lignes dans ce tableau*/
static myBag_t myBags1[]={
        {-1, 3,-1, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_err_register,"http://127.0.0.1:8080",NULL,NULL
                , "", "127.0.0.1",8080U, "stb@host_id.com", 0,"", "HELLO WORLD1!!", 0, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                {-1, 3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8081/",NULL,NULL
                        , "/test", "127.0.0.1",8081U, "stb@host_id.com", 0,"", "HELLO WORLD1-2!!", 404, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                        {-1, 3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8081/test_pattern/llll",NULL,NULL
                                , "/test_pattern/*", "127.0.0.1",8081U, "stb@host_id.com", 0,"", "HELLO WORLD1-2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                {-1, 3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8081/ddd",NULL,NULL
                                        , "/ddd/*", "127.0.0.1",8081U, "stb@host_id.com", 0,"", "HELLO WORLD1-2!!", 404, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                        {-1, 3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8082/",NULL,NULL
                                                , "/", "127.0.0.1",8082U, "stb@host_id.com", 0,"", "HELLO WORLD1-3!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                                {-1, 3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8082/test",NULL,NULL
                                                        , "/test", "127.0.0.1",8082U, "stb@host_id.com", 0,"", "HELLO WORLD1-3-2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                                                        {-1, 1,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_err_register,"http://127.0.0.1:8083",NULL,NULL
                                                                , NULL, "127.0.0.1",8083U, "stb@host_id.com", 0,"", "HELLO WORLD1-4!!", 0, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                                                                {-1, 3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/test_uri",NULL,NULL
                                                                        , "/test_uri", "127.0.0.1",8080U, "stb@host_id.com", 0,"", "HELLO WORLD2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                                                        {-1, 3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_err_register,"http://127.0.0.1:8080/test_uri",NULL,NULL
                                                                                , "/test_uri", "",8080U, "stb@host_id.com", 0,"", "HELLO WORLD3!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                                                                                {-1,1,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_err_register,"http://127.0.0.1:8080/test_uri",NULL,NULL
                                                                                        , "/test_uri", NULL,8080U, "stb@host_id.com", 0,"", "HELLO WORLD4!!", 0, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                                                                                        {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_err_register,"http://127.0.0.1:8080/test_uri",NULL,NULL
                                                                                                , "/test_uri", "127.0.0.1", 0U, "stb@host_id.com", 0,"", "HELLO WORLD5!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },




};

static myBag_t myBags2[]={

        /*hostname*/
        {-1,3,-1, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8111/test_uri_im",NULL,NULL
                , "/test_uri_im", "localhost",8111U, "stb.com", 0,"", "HELLO WORLD8!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                /*impossible sockets*/
                {-1,1,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_listensockerr_register,"http://127.0.0.1:8112/test_uri",NULL,NULL
                        , "/test_uri", "127.0.",8112U, "stb.com", 0,"", "HELLO WORLD9!!", 0, HTTP_API_OPT_HTTPGET, /*NULL*/ },
#if 0
                        {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_err_register,"http://127.0.0.1:8113/test_uri_impossible",NULL,NULL
                                , "/test_uri_impossible", "10.500.300.223",8113U, "stb.com", 0,"", "HELLO WORLD10!!", 0, HTTP_API_OPT_HTTPGET, /*NULL*/ },
#endif
                                /*register twice*/
                                {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8383/test_uri",NULL,NULL
                                        , "/test_uri", "127.0.0.1",8383U, "stb.com", 0,"", "HELLO WORLD twice!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                        {-1,3,10 , HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_exist_register,"http://127.0.0.1:8383/test_uri",NULL,NULL
                                                , "/test_uri", "127.0.0.1",8383U, "stb22.com", 0,"", "HELLO WORLD twice 2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                                                /*unregister tests; using same pBag through these 4 tests*/
                                                {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:5000/test_unregister1",NULL,NULL
                                                        , "/test_unregister1", "127.0.0.1",5000U, "stb1.com", 0,"", "Test unregister 1", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                                        {-1,3,12, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_unregister,"http://127.0.0.1:5500/test_unregister2",NULL,NULL
                                                                , "/test_unregister2", "127.0.0.1",5500U, "stb2.com", 0,"", "Test unregister 2", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                                                {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:5550/test_unregister3",NULL,NULL
                                                                        , "/test_unregister3", "127.0.0.1",5550U, "stb3.com", 0,"", "Test unregister 3", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                                                        {-1,3,14 , HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_unregister,"http://127.0.0.1:5555/test_unregister4",NULL,NULL
                                                                                , "/test_unregister4", "127.0.0.1",5555U, "stb4.com", 0,"", "Test unregister 4", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
};

static myBag_t myBags3[]={
        /*testing isGet method */
        {-1,3, -1, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:4000/test_is_get",NULL,NULL
                , "/test_is_get", "127.0.0.1", 4000U, "stb@host_id.com", 0,"", "is get test with post!!", 503, HTTP_API_OPT_POST /*NULL*/ },

                /*la-1*/{-1,2, 16, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:4000/test_is_get",NULL,NULL
                        , "/test_is_get", "127.0.0.1", 4000U, "stb@host_id.com", 0,"", "is get test with get!!", 200, HTTP_API_OPT_HTTPGET /*NULL*/ },
                        /*testing sendBody, set header*/
                        {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8081/test_body1",NULL,NULL
                                , "/test_body1", "127.0.0.1",8081U,  "stb.com", 0,"", "HELLO WORLD!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8082/test_body2",NULL,NULL
                                        , "/test_body2", "127.0.0.1",8082U,  "stb.com", 0,"", "", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                        {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8084/test_body3",NULL,NULL
                                                , "/test_body3", "127.0.0.1",8084U, "stb.com", 0,"", NULL, 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                                                /*test non responsive Panorama*/
                                                {-1, 3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, silent_panorama_cbk, acs_thread1,"http://127.0.0.1:6000/test_silent",NULL,NULL
                                                        , "/test_silent", "127.0.0.0",6000U, "stb_silent", 0,"", "silent_panorama!!", 0, HTTP_API_OPT_HTTPGET, /*NULL*/ },
};

static myBag_t myBags4[]={
        /*test ip address 0.0.0.0*/

        {-1,3,-1, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8000/test_add_zero",NULL,NULL
                , "/test_add_zero", "0.0.0.0",8000U, "stb_zero", 0,"", "Test Address Zero!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                {-1,3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_exist_register,"http://127.0.0.1:8000/test_add_zero",NULL,NULL
                        , "/test_add_zero", "127.0.0.1",8000U, "stb_zero", 0,"", "Test Adress Zero 2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                        /*test 200 OK same path-same @-diff ports*/
                        {-1,3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/test_ports",NULL,NULL
                                , "/test_ports", "127.0.0.1",8080U, "stb@port.com", 0,"", "Test ports1!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                {-1,3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9000/test_ports",NULL,NULL
                                        , "/test_ports", "127.0.0.1",9000U, "stb@port.com", 0,"", "Test ports2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                        /*test 200 OK same path-all @ (loopback, interface @)-same ports*/
                                        {-1,3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8088/test_address",NULL,NULL
                                                , "/test_address", "127.0.0.1", 8088U, "stb_all.com", 0,"","Test address1!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
#if 0
                                                {-1,3, 2, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8088/test_address",NULL,NULL
                                                        , "/test_address", "172.21.136.133",8088U, "stb_all.com", 0,"", "Test address2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
#endif
                                                        {-1,3, 2, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_exist_register,"http://127.0.0.1:8088/test_address",NULL,NULL
                                                                , "/test_address", "0.0.0.0",8088U, "stb_all.com", 0,"", "Test address2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
};

static myBag_t myBags5[]=
{
        /*test 200 OK diff path-same @-same ports*/
        {-1,3,-1, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9900/test_path",NULL,NULL
                , "/test_path", "127.0.0.1",9900U, "stb@host_id.com", 0,"", "CCCCCCCCCCCC!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9900/test_path2",NULL,NULL
                        , "/test_path2", "127.0.0.1", 9900U, "stb@host_id.com", 0,"","OOOOOOOOOOO!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                        /*test multiple GETs */
                        {-1,3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:10000/test_uri",NULL ,NULL
                                , "/test_uri", "127.0.0.1",10000U, "stb@host_id.com", 0,"", "Response to Get1!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                {-1,2, 31, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:10000/test_uri",NULL ,NULL
                                        , "/test_uri", "127.0.0.1",10000U, "stb@host_id.com", 0,"", "Response to Get2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },



                                        {-1,2, 32, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:10000/test_uri",NULL ,NULL
                                                , "/test_uri", "127.0.0.1",10000U, "stb@host_id.com", 0,"", "Response to Get3!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                                                /*test GETs to inexistant path/existant socket*/
                                                {-1,3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:10550/test_uri_dummy",NULL ,NULL
                                                        , "/test_uri_not_dummy", "127.0.0.1",10550U, "dummy", 0,"", "Failed to find to dummy path!!", 404, HTTP_API_OPT_HTTPGET, /*NULL*/ },
};

#if 0
static myBag_t myBags6[]=
{
        {-1,3,-1, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9901/test_path_max1",NULL,NULL
                , "/test_path_max1", "127.0.0.1",9901U, "stb@host_id.com", 0,"", "test max1!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9902/test_path_max2",NULL,NULL
                        , "/test_path_max2", "127.0.0.1",9902U, "stb@host_id.com", 0,"", "test max2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                        {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9903/test_path_max3",NULL,NULL
                                , "/test_path_max3", "127.0.0.1",9903U, "stb@host_id.com", 0,"", "test max3!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9904/test_path_max4",NULL,NULL
                                        , "/test_path_max4", "127.0.0.1",9904U, "stb@host_id.com", 0,"", "test max4!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                        {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9905/test_path_max5",NULL,NULL
                                                , "/test_path_max5", "127.0.0.1",9905U, "stb@host_id.com", 0,"", "test max1!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                                {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9906/test_path_max6",NULL,NULL
                                                        , "/test_path_max6", "127.0.0.1",9906U, "stb@host_id.com", 0,"", "test max2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                                        {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9907/test_path_max7",NULL,NULL
                                                                , "/test_path_max7", "127.0.0.1",9907U, "stb@host_id.com", 0,"", "test max3!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                                                {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9908/test_path_max8",NULL,NULL
                                                                        , "/test_path_max8", "127.0.0.1",9908U, "stb@host_id.com", 0,"", "test max4!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                                                        {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9909/test_path_max9",NULL,NULL
                                                                                , "/test_path_max9", "127.0.0.1",9909U, "stb@host_id.com", 0,"", "test max1!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                                                                {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9910/test_path_max10",NULL,NULL
                                                                                        , "/test_path_max10", "127.0.0.1",9910U, "stb@host_id.com", 0,"", "test max2!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
                                                                                        {-1,3,0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_max_register,"http://127.0.0.1:9911/test_path_max11",NULL,NULL
                                                                                                , "/test_path_max11", "127.0.0.1",9911U, "stb@host_id.com", 0,"", "test max3!!", 0, HTTP_API_OPT_HTTPGET, /*NULL*/ },
};
#endif

static myBag_t myBags7[]=
{
        {-1, 3, -1, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk_getSocket, acs_thread_sock,"http://127.0.0.1:9901/path_socket_0",NULL,NULL
                , "/path_socket_0", "127.0.0.1", 9901U, "stb@host_id.com", 0,"","HELLO panorama_cbk_getSocket 1000!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                {-1, 3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9901/path_socket_01",NULL,NULL
                        , "/path_socket_01", "127.0.0.1", 9901U, "stb@host_id.com", 0,"","HELLO world 1000!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                        {-1, 3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:9909/path_socket_11",NULL,NULL
                                , "/path_socket_11", "127.0.0.1", 9909U, "stb@host_id.com", 0,"","HELLO world 1000!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                                {-1, 3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk_getSocket, acs_thread_sock,"http://127.0.0.1:9902/path_socket_1",NULL,NULL
                                        , "/path_socket_1", "127.0.0.1", 9902U, "stb@host_id.com", 0,"","HELLO panorama_cbk_getSocket 2000!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                                        {-1, 3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk_getSocket, acs_thread_sock,"http://127.0.0.1:9908/path_socket_2",NULL,NULL
                                                , "/path_socket_2", "127.0.0.1", 9908U, "stb@host_id.com", 0,"","HELLO panorama_cbk_getSocket 3000!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },

                                                {-1, 2, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk_getSocket, acs_thread_sock,"http://127.0.0.1:9902/path_socket_2",NULL,NULL
                                                        , "/path_socket_2", "127.0.0.1", 9902U, "stb@host_id.com", 0,"","HELLO panorama_cbk_getSocket 6000!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },



                                                        {-1, 3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk_getSocket, acs_thread_sock,"http://127.0.0.1:9903/path_socket_3",NULL,NULL
                                                                , "/path_socket_3", "127.0.0.1",9903U, "stb@host_id.com", 0,"", "test max1!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },


                                                                {-1, 3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk_getSocket, acs_thread_sock,"http://127.0.0.1:9904/path_socket_5",NULL,NULL
                                                                        , "/path_socket_5", "127.0.0.1", 9904U, "stb@host_id.com", 0,"","HELLO 2000!!", 200, HTTP_API_OPT_HTTPGET, /*NULL*/ },
};

static myBag_t myBags8[]={
        {-1, 3, -1, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_3","nds",NULL
                , "/path_digest_3", "127.0.0.1", 8080U, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 200, HTTP_API_OPT_HTTPGET /*NULL*/ },
                {-1, 3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_3","",NULL
                        , "/path_digest_3", "127.0.0.1", 8080U, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 200, HTTP_API_OPT_HTTPGET /*NULL*/ },
                        {-1, 3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_3",NULL,""
                                , "/path_digest_3", "127.0.0.1", 8080U, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 200, HTTP_API_OPT_HTTPGET /*NULL*/ },
                                {-1, 3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_3","",""
                                        , "/path_digest_3", "127.0.0.1", 8080U, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 200, HTTP_API_OPT_HTTPGET /*NULL*/ },
                                        {-1, 3, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread_exist_register,"http://127.0.0.1:8080/path_digest_3","nds","password"
                                                , "/path_digest_3", "127.0.0.1", 8080U, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 503, HTTP_API_OPT_POST /*NULL*/ },
                                                {-1, 1, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_4","hello","secret"
                                                        , "/path_digest_4", "127.0.0.1", 8080U, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 200, HTTP_API_OPT_HTTPGET /*NULL*/ },
                                                        {-1, 2, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_4","nds","password"
                                                                , "/path_digest_4", "127.0.0.1", 8080U, "stb@host_id.com", 0,"", "HELLO WORLD DIGEST!!", 401, HTTP_API_OPT_HTTPGET /*NULL*/ },
                                                                {-1, 2, 0, HTTPSERVER_API_PBAG_ILLEGAL_VALUE, SYSTEMUTIL_THR_INITIALIZER, panorama_cbk, acs_thread1,"http://127.0.0.1:8080/path_digest_4",NULL,NULL
                                                                        , "/path_digest_4", "127.0.0.1", 8080U, "stb@host_id.com", 0,"","HELLO WORLD 1000!!", 401, HTTP_API_OPT_HTTPGET, /*NULL*/ },


};

myBag_t *mybags_tab[]={myBags1 , myBags2 ,myBags3, myBags4, myBags5,/*myBags6,*/ myBags7 , myBags8};
int bags_size[] = { (int)SIZE_MYBAG(1),(int)SIZE_MYBAG(2),(int)SIZE_MYBAG(3), (int)SIZE_MYBAG(4), (int)SIZE_MYBAG(5), /*(int)SIZE_MYBAG(6),*/ (int)SIZE_MYBAG(7), (int)SIZE_MYBAG(8)};

#define BAGS_NB (sizeof(mybags_tab)/sizeof(mybags_tab[0]))
#define DIGEST_IDX (BAGS_NB - 1U)

#if 0
static void* acs_thread_all_addr(void* arg)
{
    myBag_t* myBag =(myBag_t*) (arg);

    (void)myBag;

    return acs_thread_base(HTTPSERVER_API_STATUS_OK, false, false, arg);
}
#endif

void wait_for(int i)
{
    (void)sem_wait(&mybags_tab[g_current_bags][i].panorama_sem);
    (void)sem_post(&mybags_tab[g_current_bags][i].panorama_sem);
}
static void* acs_thread_unregister(void* arg)
{
    void * ptr = NULL;
    ptr = acs_thread_base((int)HTTPSERVER_API_STATUS_OK, true, false, arg);
    SYSTEMUTIL_THR_Exit(ptr);
    return ptr;
}
static void* acs_thread1(void* arg)
{
    void * ptr = NULL;
    ptr = acs_thread_base((int)HTTPSERVER_API_STATUS_OK, false, false, arg);
    SYSTEMUTIL_THR_Exit(ptr);
    return ptr;
}
static void* acs_thread_err_register(void* arg)
{
    void * ptr = NULL;
    ptr = acs_thread_base((int)HTTPSERVER_API_STATUS_FAILURE, false, false, arg);
    SYSTEMUTIL_THR_Exit(ptr);
    return ptr;
}

#if 0
static void* acs_thread_max_register(void* arg)
{
    void * ptr = NULL;
    ptr = acs_thread_base(HTTPSERVER_API_STATUS_TOO_MANY_CB, false, false, arg);
    SYSTEMUTIL_THR_Exit(ptr);
    return ptr;
}
#endif

static void* acs_thread_exist_register(void* arg)
{
    void * ptr = NULL;
    ptr = acs_thread_base((int)HTTPSERVER_API_STATUS_ALREADY_EXIST, false, false, arg);
    SYSTEMUTIL_THR_Exit(ptr);
    return ptr;
}

static void* acs_thread_listensockerr_register(void* arg)
{
    void * ptr = NULL;
    ptr = acs_thread_base((int)HTTPSERVER_API_STATUS_LISTEN_SOCKET_ERROR, false, false, arg);
    SYSTEMUTIL_THR_Exit(ptr);
    return ptr;
}

static void* acs_thread_sock(void* arg)
{
    void * ptr = NULL;
    ptr = acs_thread_base((int)HTTPSERVER_API_STATUS_OK, false, true, arg);
    SYSTEMUTIL_THR_Exit(ptr);
    return ptr;
}

void register_panorama(int registerCBK_status, bool unregister_pbag, void* arg)
{
    SYSTEM_STATUS status;
    myBag_t* myBag =(myBag_t*) (arg);
    /* char url[256]=""; */
    /* char lp[256]=""; */

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("register_panorama"));

    if((uint32_t)myBag->reg_mask & 0x00000001U)
    {

        if(unregister_pbag == false)
        {
            status = HTTPSERVER_API_PBAG_Create(&myBag->pBag);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Create failed  test_set:%d- index = %d (status : %#x)",
                        g_current_bags, myBag->test_index,status));
            }
            else
            {
                HTTPSERVER_TEST_DIAG_LOG_WARN(("HTTPSERVER_API_PBAG_Create OK pbag=%p  test_set:%d- index = %d (status : %#x)",
                        myBag->pBag, g_current_bags, myBag->test_index,status));
            }
            CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK, status);
        }
        else if(myBag->wait_for_register>-1)
        {

            /* myBag->pBag = mybags_tab[g_current_bags][myBag->wait_for_register].pBag;*/
            if((mybags_tab[g_current_bags][myBag->wait_for_register].pBag != HTTPSERVER_API_PBAG_ILLEGAL_VALUE)
                    && (mybags_tab[g_current_bags][myBag->wait_for_register].register_status == true) )
            {
                status = HTTPSERVER_API_Unregister_Uri_CB(mybags_tab[g_current_bags][myBag->wait_for_register].pBag);
                if(!SYSTEM_STATUS_IS_OK(status))
                {
                    HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  test_set:%d - index = %d (status : %#x)",
                            g_current_bags, myBag->test_index, status));
                }
                else
                {
                    HTTPSERVER_TEST_DIAG_LOG_WARN(("HTTPSERVER_API_Unregister_Uri_CB OK  test_set:%d - index = %d (status : %#x)",
                            g_current_bags, myBag->test_index, status));
                    mybags_tab[g_current_bags][myBag->wait_for_register].register_status = false;
                }

                CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK, status);
            }
            else
            {
                HTTPSERVER_TEST_DIAG_LOG_INFO(("Cannot unregister pBag (because %s) test_set:%d - index = %d",
                        mybags_tab[g_current_bags][myBag->wait_for_register].pBag?"not yet registerd":"pBag null",
                                g_current_bags, myBag->test_index ));
            }
            /*myBag->pBag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;*/
        }
        else
        {
            HTTPSERVER_TEST_DIAG_LOG_WARN(("ERROR IN THE CONF test_set:%d - index = %d",g_current_bags, myBag->test_index));
        }

        myBag->pBag = (unregister_pbag == true)?mybags_tab[g_current_bags][myBag->wait_for_register].pBag : myBag->pBag;
        status =    HTTPSERVER_API_Test_PBag_SetAll(myBag);
        /* CU_ASSERT_EQUAL(registerCBK_status, status); */
        if(!SYSTEM_STATUS_IS_OK(status))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Test_PBag_SetAll failed  pBag=%p, test_set:%d - index = %d (status : %#x)",
                    myBag->pBag, g_current_bags, myBag->test_index, status));
        }
        else
        {

            HTTPSERVER_TEST_DIAG_LOG_WARN(("HTTPSERVER_API_Test_PBag_SetAll OK  pBag=%p, test_set:%d - index = %d ",
                    myBag->pBag, g_current_bags, myBag->test_index));
            status = HTTPSERVER_API_Register_Uri_CB(myBag->pBag);
            if(!SYSTEM_STATUS_IS_OK(status))
            {
                HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Register_Uri_CB * Failed * expected_status=%#x, pBag=%p, test_set:%d - index = %d (status : %#x) <--",
                        registerCBK_status, myBag->pBag, g_current_bags, myBag->test_index, status));
            }
            else
            {
                HTTPSERVER_TEST_DIAG_LOG_WARN(("HTTPSERVER_API_Register_Uri_CB * OK * expected_status=%#x, pBag=%p, test_set:%d - index = %d ",
                        registerCBK_status, myBag->pBag, g_current_bags, myBag->test_index));
            }

            if(unregister_pbag == true)
            {
                mybags_tab[g_current_bags][myBag->wait_for_register].register_status = SYSTEM_STATUS_IS_OK(status)?true:false;
                myBag->register_status = false;
                myBag->pBag = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
            }
            else
            {
                myBag->register_status = SYSTEM_STATUS_IS_OK(status)?true:false;
            }

            HTTPSERVER_TEST_DIAG_LOG_INFO(("registerCBK_status : %#x, status : %#x %s",registerCBK_status,status,((SYSTEM_STATUS)registerCBK_status != status)?"<--":""));
            CU_ASSERT_EQUAL((SYSTEM_STATUS)registerCBK_status, status);
        }
    }

}

void acs_socket(int registerCBK_status, bool unregister_pbag, bool get_ip_addr, void* arg)
{
    myBag_t* myBag =(myBag_t*) (arg);
    char buffer[MAX_BUFFER_LEN]="";
    char request_buf[MAX_STRING_LEN] = "";
    int sock;
    struct sockaddr_in sa;
    int nread = 0;
    int response = -1;
#if 0
    int idx = -1;
#endif

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("acs_socket"));

    (void)response;

    (void)memset(&sa,0,sizeof(struct sockaddr_in));

    sa.sin_family = (sa_family_t)AF_INET;
    sa.sin_addr.s_addr = inet_addr(myBag->ipaddr?myBag->ipaddr:"127.0.0.1");
    sa.sin_port = htons((uint16_t) myBag->port);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if(-1 == sock)
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("socket failed (%d) !!!",errno));
        return;
    }

    if(0 != connect(sock, (struct sockaddr *)((void *)&sa),(socklen_t)sizeof(struct sockaddr_in)))
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("connect failed (%d) !!!",errno));
    }
    else
    {
        /* Mis ra*/
    }
    HTTPSERVER_TEST_DIAG_LOG_INFO(("socket ok (%d) !!!",sock));

    (void)snprintf(request_buf,MAX_STRING_LEN,    "GET %s HTTP/1.1\r\n\r\n", myBag->uri);

    if(0 >= send(sock, (const void *)request_buf, strlen(request_buf), 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("send failed (%d) !!!",errno));
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    nread = recv(sock, buffer, (sizeof buffer) - 1U , 0);
    buffer[(uint32_t)nread]='\0';
    if(nread > 0)
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("ACS SOCK -RECIEVING IN- socket=%d, read=%d, msg:[%s]", sock, nread, buffer));
    }
    else
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("ACS SOCK -RECIEVING IN- socket=%d, read=%d, msg:[nil]", sock, nread));
    }

    (void)snprintf(request_buf,MAX_STRING_LEN,"GET %s?param1=2&param2=1#54 HTTP/1.1\r\n\r\n" ,"/STOP");

    if(0 >= send(sock, (const void *)request_buf, strlen(request_buf), 0))
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("send failed (%d) !!!",errno));
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("request sent : %s",request_buf));

    nread = recv(sock, buffer, (sizeof buffer) - 1U , 0);
    if(nread > 0)
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("ACS SOCK -RECIEVING IN- socket=%d, read=%d, msg:[%s]", sock, nread, buffer));
    }
    else
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("ACS SOCK -RECIEVING IN- socket=%d, read=%d, msg:[nil]", sock, nread ));
    }

    if(strstr(buffer, "200") != NULL)
    {
        response = 200;
    }

    (void)close(sock);

#if 0
    if(myBag->wait_for_register>-1)
    {
        idx = myBag->wait_for_register;
    }
    else
    {
        idx = myBag->test_index;
    }

    (void)pthread_join(s_conn_tab[(uint32_t)(idx)%sizeof(s_conn_tab)].sock_thread,NULL);
#endif

    HTTPSERVER_TEST_DIAG_LOG_INFO(("Test finished current_test_set:%d, index:%d : response :%d (expected:%d), url :%s"
            ,g_current_bags
            ,myBag->test_index
            ,response
            ,myBag->response
            ,myBag->acs_url ));
}

void acs_perform(int registerCBK_status, bool unregister_pbag, bool get_ip_addr, void* arg)
{
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;
    myBag_t* myBag =(myBag_t*) (arg);
    char url[MAX_STRING_LEN]="";
    char lp[MAX_STRING_LEN]="";
    HTTP_API_Handle_t *handle = HTTP_API_SessionCreate();
    int response = -1;
    size_t temp_len = 0U;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("acs_perform"));

    (void)status;

    if((uint32_t)myBag->reg_mask & 0x00000002U)
    {
        (void)SetNominalOptions(handle);

        temp_len = strlen(myBag->acs_url);
        if((myBag->acs_url == NULL) || (temp_len == 0U))
        {
            if(myBag->ipaddr)
            {
                (void)snprintf(url,MAX_STRING_LEN,"http://%s:%d%s",myBag->ipaddr,myBag->port,myBag->uri?myBag->uri:"");
            }
            else
            {
                (void)snprintf(url,MAX_STRING_LEN,"http://127.0.0.1:%d%s",myBag->port,myBag->uri?myBag->uri:"");
            }
        }

        temp_len = strlen(myBag->user);
        if((myBag->user) && (temp_len > 0U))
        {
            temp_len = strlen(myBag->passwd);
            if(myBag->passwd && (temp_len > 0U))
            {
                (void)snprintf(lp,MAX_STRING_LEN,"%s:%s",myBag->user,myBag->passwd);
            }
            else
            {
                (void)snprintf(lp,MAX_STRING_LEN,"%s",myBag->user);
            }
            (void)HTTP_API_Setopt(handle, HTTP_API_OPT_HTTPAUTH, HTTP_API_AUTH_DIGEST);
            (void)HTTP_API_Setopt(handle, HTTP_API_OPT_USERPWD, lp);
        }

        (void)HTTP_API_Setopt(handle, myBag->method);
        if(strlen(url)>0U)
        {
            HTTPSERVER_TEST_DIAG_LOG_WARN(("Send Request (%s, expected=%d) OK  pBag=%p, test_set:%d - index = %d "
                    ,url,myBag->response, myBag->pBag, g_current_bags, myBag->test_index));
        }
        else
        {
            HTTPSERVER_TEST_DIAG_LOG_WARN(("Send Request (%s, expected=%d) OK  pBag=%p, test_set:%d - index = %d "
                    ,myBag->acs_url,myBag->response, myBag->pBag, g_current_bags, myBag->test_index));
        }

        /* Perform download on handle 1 */
        if(strlen(url)>0U)
        {
            (void)HTTP_API_Setopt(handle, HTTP_API_OPT_URL, url);
        }
        else
        {
            (void)HTTP_API_Setopt(handle, HTTP_API_OPT_URL, myBag->acs_url);
        }
        status = HTTP_API_Perform( handle);
        (void)HTTP_API_GetInfo(handle, HTTP_API_INFO_RESPONSE_CODE, &response);
        /*if (SYSTEM_STATUS_IS_OK(status))
        {
            HTTP_API_GetInfo(handle, HTTP_API_INFO_RESPONSE_CODE, &response);
        }
        else
        {
            //timeout => failure!
            response = 0;
        }*/

        if(strlen(url)>0U)
        {
            HTTPSERVER_TEST_DIAG_LOG_WARN(("Test finished current_test_set:%d, index:%d : response :%d (expected:%d), url :%s"
                    ,g_current_bags
                    ,myBag->test_index
                    ,response
                    ,myBag->response
                    ,url));
        }
        else
        {
            HTTPSERVER_TEST_DIAG_LOG_WARN(("Test finished current_test_set:%d, index:%d : response :%d (expected:%d), url :%s"
                    ,g_current_bags
                    ,myBag->test_index
                    ,response
                    ,myBag->response
                    ,myBag->acs_url ));
        }

        CU_ASSERT_EQUAL(response,myBag->response );

        /*  if(myBag->response == 200)
    {
        (void)sem_wait(&myBag->panorama_sem);
    }
         */
        HTTP_API_SessionDestroy(handle);
    }

}

static void* acs_thread_base(int registerCBK_status, bool unregister_pbag, bool get_ip_addr, void* arg)
{
    myBag_t* myBag =(myBag_t*) (arg);
    void * ptr = NULL;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("acs_thread_base"));

#if 0
    (void)sleep( 1 + (int) (5.0 * (rand() / (RAND_MAX + 1.0))) );
#else
    (void)sleep(SLEEP_VALUE);
#endif
    if(myBag->wait_for_register>-1)
    {
        wait_for(myBag->wait_for_register);
    }

    HTTPSERVER_TEST_DIAG_LOG_INFO(("Test ACS called (registerCBK_status:%#x, reg_mask=%d, unregister==%d)test_set:%d- index = %d",
            registerCBK_status, myBag->reg_mask, unregister_pbag, g_current_bags, myBag->test_index ));

    myBag->register_status = false;
    /* Register :this a Panorama part in fact*/
    if((uint32_t)myBag->reg_mask & 0x00000001U)
    {
        register_panorama(registerCBK_status, unregister_pbag, arg);
    }


    /*(void)sem_post(&myBag->panorama_sem); moved to the end*/
#if 0
    (void)sleep(1 + (int) (5.0 * (rand() / (RAND_MAX + 1.0))));
#else
    (void)sleep(SLEEP_VALUE);
#endif
    /*ACS part*/
    if((uint32_t)myBag->reg_mask & 0x00000002U)
    {
        if(get_ip_addr == false)
        {
            acs_perform(registerCBK_status, unregister_pbag, get_ip_addr, arg);
        }
        else
        {
            acs_socket(registerCBK_status, unregister_pbag, get_ip_addr, arg);
        }
    }

    (void)sem_post(&myBag->panorama_sem);

    return ptr;
}

static void silent_panorama_cbk(HTTPSERVER_API_Connection_t conn,
                                HTTPSERVER_API_CB_STATUS_t cb_status,
                                HTTPSERVER_API_UserData_t user_data)
{
    /*silent */
    (void)conn;
    (void)cb_status;
    (void)user_data;
}

static void panorama_cbk(HTTPSERVER_API_Connection_t conn,
                         HTTPSERVER_API_CB_STATUS_t cb_status,
                         HTTPSERVER_API_UserData_t user_data)
{
    SYSTEM_STATUS l_status;
    char method[MAX_STRING_LEN]="";
    uint32_t response_code = 0U;
    myBag_t* myBag =(myBag_t*) (user_data);

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("panorama_cbk"));


    if(cb_status == HTTPSERVER_API_CB_STATUS_RESPONSE_SENT)
    {
        HTTPSERVER_TEST_DIAG_LOG_WARN(("PANORAMA SECOND CALL with myBag=%p, test_set: %d - index = %d (cb_status : %#x)",
                myBag, g_current_bags, myBag->test_index,cb_status));
        return;
    }

    HTTPSERVER_TEST_DIAG_LOG_WARN(("PANORAMA registered with myBag=%p, test_set: %d - index = %d (cb_status : %#x)",
            myBag, g_current_bags, myBag->test_index, cb_status));

    l_status = HTTPSERVER_API_GetMethod(conn, method, sizeof(method));
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_GetMethod failed test_set: %d - index = %d (status : %#x)",
                g_current_bags, myBag->test_index,l_status));
    }
    else
    {
        HTTPSERVER_TEST_DIAG_LOG_WARN(("HTTPSERVER_API_GetMethod OK test_set: %d - index = %d (method : %s)",
                g_current_bags, myBag->test_index, method));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    if(strcasecmp(method,"GET")==0)
    {
        response_code = 200U;
    }
    else
    {
        response_code = 503U;
    }

    (void)snprintf(myBag->header,MAX_STRING_LEN,"h_ipaddr_%s_port_%d",myBag->ipaddr,myBag->port);
    l_status = HTTPSERVER_API_Add_Custom_Header(conn, "CustomHeader", myBag->header);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Add_Custom_Header failed test_set: %d - index = %d (status : %#x)",
                g_current_bags, myBag->test_index,l_status));
    }
    else
    {
        HTTPSERVER_TEST_DIAG_LOG_WARN(("HTTPSERVER_API_Add_Custom_Header OK test_set: %d - index = %d",
                g_current_bags, myBag->test_index));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    l_status = HTTPSERVER_API_SendBody(conn,
                                       (uint8_t *)myBag->body,
                                       strlen(myBag->body?myBag->body:""),
                                       response_code);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_SendBody failed test_set: %d - index = %d (status : %#x)",
                g_current_bags, myBag->test_index,l_status));
    }
    else
    {
        HTTPSERVER_TEST_DIAG_LOG_WARN(("HTTPSERVER_API_SendBody OK test_set: %d - index = %d ",
                g_current_bags, myBag->test_index));

    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);



}


static void panorama_cbk_getSocket(HTTPSERVER_API_Connection_t conn,
                                   HTTPSERVER_API_CB_STATUS_t cb_status,
                                   HTTPSERVER_API_UserData_t user_data)
{
    SYSTEM_STATUS l_status;
    myBag_t* myBag =(myBag_t*) (user_data);

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("panorama_cbk_getSocket"));
    if(cb_status == HTTPSERVER_API_CB_STATUS_RESPONSE_SENT)
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("PANORAMA SECOND CALL with myBag=%p, test_set: %d - index = %d (cb_status : %#x)",
                myBag, g_current_bags, myBag->test_index,cb_status));
        return;
    }

    s_conn_tab[(uint32_t)(myBag->test_index)%sizeof(s_conn_tab)].conn = conn;
    l_status = HTTPSERVER_API_Get_Socket(conn,  &s_conn_tab[(uint32_t)(myBag->test_index)%sizeof(s_conn_tab)].socketfd );
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Get_Socket failed test_set: %d - index = %d (status : %#x)",
                g_current_bags, myBag->test_index,l_status));
    }
    else
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Get_Socket OK test_set: %d - index = %d - socket=%d",
                g_current_bags, myBag->test_index, s_conn_tab[(uint32_t)(myBag->test_index)%sizeof(s_conn_tab)].socketfd ));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    (void)pthread_create(&s_conn_tab[(uint32_t)(myBag->test_index)%sizeof(s_conn_tab)].sock_thread,
                         NULL, &sock_func, (void *)(&s_conn_tab[(uint32_t)(myBag->test_index)%sizeof(s_conn_tab)]));
}


#define MSG_302_FOUND "HTTP/1.1 302 FOUND\nContent-Length:15\r\n\r\nFIRST MESSAGE! \r\n\r\n"
#define MSG_200_OK "HTTP/1.1 200 OK\nContent-Length:14\r\n\r\nLAST MESSAGE! \r\n\r\n"
static void* sock_func(void* arg)
{
    SYSTEM_STATUS l_status;
    my_connection_t *myconn = (my_connection_t*) arg;
    struct pollfd ufds;
    int timeout = 1000; /*milli sec*/
    char buff1[250]="";
    int ret =-1;
    int count = -1;
    int nb_read = -1;
    int resend = 1;
    int stop=0;
    void * ptr = NULL;
    int loop = 1;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("sock_func"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("SOCK THREAD - socket=%d", myconn->socketfd ));

    (void)count;
    (void)stop;

    /*  (void)write( myconn->socketfd , "HTTP/1.1 200 OK\nHello EveryBody\r\n\r\n", 250); */

    /* (void)sleep(2);*/

    if(resend)
    {
        count = send( myconn->socketfd , MSG_302_FOUND, strlen(MSG_302_FOUND), 0);
        HTTPSERVER_TEST_DIAG_LOG_INFO(("SOCK THREAD -RESEND- socket=%d, sent=%d", myconn->socketfd, count ));
        resend =0;
    }

    (void)fcntl(myconn->socketfd, O_NONBLOCK);
    (void)memset(&ufds, 0 , sizeof(ufds));
    ufds.fd =  myconn->socketfd;
    ufds.events  = POLLIN;
    ufds.revents = 0;

    do{
        ret=poll(&ufds, 1, timeout);
        if(ret < 0)
        {
            break;
        }

        if(ret == 0)
        {
            HTTPSERVER_TEST_DIAG_LOG_INFO(("SOCK THREAD - TIMEOUT - socket=%d", myconn->socketfd ));
            continue;
        }

        if((unsigned short)ufds.revents != (unsigned short)POLLIN )
        {
            HTTPSERVER_TEST_DIAG_LOG_INFO(("SOCK THREAD -Connection CLOSED socket=%d", myconn->socketfd ));
            break;
        }

        memset(buff1, 0, sizeof(buff1));

        if((unsigned short)ufds.revents == (unsigned short)POLLIN )
        {
            nb_read = recv(ufds.fd, buff1, sizeof(buff1) - 1U , 0);
            if(nb_read <= 0)
            {
                HTTPSERVER_TEST_DIAG_LOG_INFO(("SOCK THREAD -RECIEVING IN- socket=%d, read=%d, msg:[nil]", myconn->socketfd, read ));
                break;
            }

            HTTPSERVER_TEST_DIAG_LOG_INFO(("SOCK THREAD -RECIEVING IN- socket=%d, read=%d, msg:[%s]", myconn->socketfd, read, buff1 ));

            if(strstr(buff1 ,"STOP") != NULL )
            {
                count = send( myconn->socketfd ,MSG_200_OK, strlen(MSG_200_OK), 0);
                stop = -1;
                HTTPSERVER_TEST_DIAG_LOG_INFO(("SOCK THREAD -STOP- socket=%d, sent=%d", myconn->socketfd, count ));
                break;
            }

        }

        ufds.revents = 0;
    }
    while(loop);

    HTTPSERVER_TEST_DIAG_LOG_INFO(("SOCK THREAD - TERMINATING "));
    l_status = HTTPSERVER_API_Close_Socket(myconn->conn);

    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Close_Socket failed socket=%d (status : %#x)", myconn->socketfd, l_status));
    }
    else
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPSERVER_API_Close_Socket OK  socket=%d", myconn->socketfd ));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    return ptr;
}

static SYSTEM_STATUS HTTPSERVER_API_Test_PBag_SetAll(myBag_t *myBag)
{
    SYSTEM_STATUS l_status;
    SYSTEM_STATUS status = HTTPSERVER_API_STATUS_OK;
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_PBag_SetAll"));

    HTTPSERVER_TEST_DIAG_LOG_PARAMS(("HTTPSERVER_API_Test_PBag_SetAll pBag=%p, test_set:%d - index = %d",myBag->pBag, g_current_bags, myBag->test_index));

    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb(myBag->pBag, (HTTPSERVER_API_Uri_CB_t) myBag->cbk);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb failed  (status : %#x)",l_status));
    }
    status = SYSTEM_STATUS_IS_OK(l_status)?status: l_status;
    l_status = HTTPSERVER_API_PBAG_SetParam_UriCb_Data(myBag->pBag,  (HTTPSERVER_API_UserData_t) myBag);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_UriCb_Data failed  (status : %#x)",l_status));
    }
    status = SYSTEM_STATUS_IS_OK(l_status)?status: l_status;

    l_status = HTTPSERVER_API_PBAG_SetParam_Uri(myBag->pBag, myBag->uri);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
    }
    status = SYSTEM_STATUS_IS_OK(l_status)?status: l_status;


    l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(myBag->pBag, myBag->ipaddr);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
    }
    status = SYSTEM_STATUS_IS_OK(l_status)?status: l_status;


    l_status = HTTPSERVER_API_PBAG_SetParam_Port(myBag->pBag, myBag->port);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
    }
    status = SYSTEM_STATUS_IS_OK(l_status)?status: l_status;


    l_status = HTTPSERVER_API_PBAG_SetParam_Ssl(myBag->pBag,myBag->isSSL);
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Ssl failed  (status : %#x)",l_status));
    }
    status = SYSTEM_STATUS_IS_OK(l_status)?status: l_status;

    if(myBag->user && myBag->realm)
    {
        l_status = HTTPSERVER_API_PBAG_SetParam_Realm(myBag->pBag,myBag->realm);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Realm failed  (status : %#x)",l_status));
        }
        status = SYSTEM_STATUS_IS_OK(l_status)?status: l_status;
    }

    if(myBag->user)
    {
        l_status = HTTPSERVER_API_PBAG_SetParam_User(myBag->pBag, myBag->user);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_User failed  (status : %#x)",l_status));
        }
        status = SYSTEM_STATUS_IS_OK(l_status)?status: l_status;
    }

    if(myBag->passwd)
    {
        l_status = HTTPSERVER_API_PBAG_SetParam_Passwd(myBag->pBag,myBag->passwd);
        if(!SYSTEM_STATUS_IS_OK(l_status))
        {
            HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Passwd failed  (status : %#x)",l_status));
        }
        status = SYSTEM_STATUS_IS_OK(l_status)?status: l_status;
    }

    return status;
}



void HTTPSERVER_API_Test_Nominal_Core_Scenario(void)
{
    SYSTEM_STATUS l_status;
    int handle = 0;
    int idx=0;
    int bags_nb = (int)DIGEST_IDX;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Nominal_Core_Scenario"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPSERVER_API_Test_Nominal_Core_Scenario"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    (void)handle;

    (void)SYSTEMUTIL_THR_Init();
    (void)SYSTEMUTIL_THR_SetProcessName("SCD_Process",(uint32_t)strlen("SCD_Process"));
    (void)HTTP_API_Init();
    l_status = HTTPSERVER_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
    }

    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);

    (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                       HTTPSERVER_TEST_UTIL_malloc,
                                       HTTPSERVER_TEST_UTIL_free,
                                       HTTPSERVER_TEST_UTIL_PrintMsg,
                                       HTTPSERVER_TEST_UTIL_PrintErrFunc);



    for(idx=0; idx<bags_nb; idx++)
    {
        g_current_bags = idx;
        HTTPSERVER_TEST_DIAG_LOG_WARN(("BEGIN Testing Test_Nominal_Core bags set %d",idx));
        test_bags(idx);
        HTTPSERVER_TEST_DIAG_LOG_WARN(("END Testing Test_Nominal_Core bags set %d",idx));
        g_current_bags = -1;
    }
    (void)SYSTEMUTIL_CTX_ContextDestroy(gHttpserver_test_Ctx);

    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
    (void)HTTP_API_Term();
    (void)SYSTEMUTIL_THR_Term();

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}


void HTTPSERVER_API_Test_Nominal_Digest_Scenario(void)
{
    SYSTEM_STATUS l_status;
    int handle = 0;
    int idx=0;
    int bags_nb = (int)BAGS_NB;

    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("HTTPSERVER_API_Test_Nominal_Digest_Scenario"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("HTTPSERVER_API_Test_Nominal_Digest_Scenario"));
    HTTPSERVER_TEST_DIAG_LOG_INFO(("##################################################"));

    (void)handle;

    (void)SYSTEMUTIL_THR_Init();
    (void)SYSTEMUTIL_THR_SetProcessName("SCD_Process",(uint32_t)strlen("SCD_Process"));
    (void)HTTP_API_Init();
    l_status = HTTPSERVER_API_Init();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Init failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);


    (void)SYSTEMUTIL_CTX_ContextCreate(&gHttpserver_test_Ctx,
                                       HTTPSERVER_TEST_UTIL_malloc,
                                       HTTPSERVER_TEST_UTIL_free,
                                       HTTPSERVER_TEST_UTIL_PrintMsg,
                                       HTTPSERVER_TEST_UTIL_PrintErrFunc);



    for(idx=(int)DIGEST_IDX; idx<bags_nb; idx++)
    {
        g_current_bags = idx;
        HTTPSERVER_TEST_DIAG_LOG_WARN(("BEGIN Testing bags set %d",idx));
        test_bags(idx);
        HTTPSERVER_TEST_DIAG_LOG_WARN(("END Testing bags set %d",idx));
        g_current_bags = -1;
    }

    l_status = HTTPSERVER_API_Term();
    if(!SYSTEM_STATUS_IS_OK(l_status))
    {
        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Term failed  (status : %#x)",l_status));
    }
    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
    (void)HTTP_API_Term();
    (void)SYSTEMUTIL_THR_Term();

    HTTPSERVER_TEST_DIAG_LOG_FN_EXIT(0);
}

void test_bags(int idx)
{
    SYSTEM_STATUS l_status;
    int handle = 0;
    int i =0;
    myBag_t* myBags = mybags_tab[idx];
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("test_bags"));

    for(i=0; i<bags_size[idx]; i++)
    {
        (void)sem_init(&myBags[i].panorama_sem,  0,  0U);
        myBags[i].test_index = i;
        if(myBags[i].wait_for_register > -1)
        {
            myBags[i].wait_for_register = i-1;
        }

        HTTPSERVER_TEST_DIAG_LOG_ERROR(("*******************TEST %d**********************",i));
        (void)SYSTEMUTIL_THR_SetDetachState(&myBags[i].acs_thread, SYSTEMUTIL_THR_STATE_JOINABLE);
        (void)SYSTEMUTIL_THR_Create(&myBags[i].acs_thread,
                                    "ACS_THREAD",
                                    myBags[i].acs_func,
                                    &myBags[i],
                                    gHttpserver_test_Ctx);
        (void)sleep(5U);

    }


    for(i=0; i<bags_size[idx]; i++)
    {
        if((uint32_t)myBags[i].reg_mask & 0x00000002U)
        {

            (void)SYSTEMUTIL_THR_Join(&myBags[i].acs_thread, (void *)&handle);

        }
    }


    for(i=0; i<bags_size[idx]; i++)
    {
        (void)sem_destroy(&myBags[i].panorama_sem);
        if((uint32_t)myBags[i].reg_mask & 0x00000001U)
        {
            if((myBags[i].pBag != HTTPSERVER_API_PBAG_ILLEGAL_VALUE))
            {
                if(myBags[i].register_status == true)
                {
                    l_status = HTTPSERVER_API_Unregister_Uri_CB(myBags[i].pBag);
                    myBags[i].register_status = false;
                    if(!SYSTEM_STATUS_IS_OK(l_status))
                    {
                        HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_Unregister_Uri_CB failed  (status : %#x)",l_status));
                    }
                    CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
                }
                l_status = HTTPSERVER_API_PBAG_Destroy(myBags[i].pBag);
                if(!SYSTEM_STATUS_IS_OK(l_status))
                {
                    HTTPSERVER_TEST_DIAG_LOG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
                }
                CU_ASSERT_EQUAL(HTTPSERVER_API_STATUS_OK,l_status);
            }
        }
    }


}

#if 0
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
#endif

static uint32_t s_total_dl_bytes = 0U;
static size_t bodyCB(char *buffer, size_t size, size_t nitems, void *outstream)
{
    HTTPSERVER_TEST_DIAG_LOG_FN_ENTRY(("bodyCB"));

    (void)s_total_dl_bytes;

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

    (void)info;

    if (infoType == HTTP_API_DEBUG_INFO_TEXT)
    {
        HTTPSERVER_TEST_DIAG_LOG_INFO(("[cURL> %s", info));
    }
    (void)handle;   /* MISRA */
    (void)userData; /* MISRA */

    return size;
}

static char errorBuffer[1000];
static SYSTEM_STATUS SetNominalOptions(HTTP_API_Handle_t *handle)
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

