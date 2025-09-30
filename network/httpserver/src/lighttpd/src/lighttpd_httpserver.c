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

#include <lighttpd_httpserver.h>
#include <log.h>
#include <errno.h>
#include <connections.h>
#include <plugin.h>
#include <configfile.h>
#include <netinet/in.h>
#include <buffer.h>
#include <fcntl.h>


#ifndef USE_SYSTEMUTIL_MD5
#include "md5.h"
#else
#include <systemutil_hash_md5.h>

typedef SYSTEMUTIL_HASH_MD5_Context_t li_MD5_CTX;
#endif

#ifndef HTTPSERVER_STBS  /* NDS : IN6ADDR_ANY_INIT not supported whereas it is posix subset compliant */
struct in6_addr g_in6addr_any = IN6ADDR_ANY_INIT;
#else
struct in6_addr g_in6addr_any;  /* How to initialize this correctly ? */
#endif

/****************************static functions declarations ******************/
static void Lighttpd_prepare_socket_creation(char * ipaddr_src,
                                             char * ipaddr_dst,
                                             size_t ipaddr_dst_len);

static int Lighttpd_socket_ipaddr_comparison(char * ipaddr_key,
                                             char * ipaddr_data,
                                             sa_family_t family_data,
                                             uint32_t count,
                                             uint32_t * idx,
                                             bool * should_break);

/****************************** Functions implementation ********************/
/**
 * @brief Extract the triplet (uri, IP, port) then look for registered pbag.
 *
 *  In case a callback is found :
 *  => In CON_STATE_HANDLE_REQUEST state :
 *  cb_status = HTTPSERVER_API_CB_STATUS_REQUEST_RECEIVED;
 *  => In CON_STATE_RESPONSE_END state :
 *  cb_status = HTTPSERVER_API_CB_STATUS_RESPONSE_SENT;
 *
 */
int32_t Lighttpd_Pbag_Lookup(connection * lighttpd_conn,
                             char * uri,
                             Lighttpd_Pbag_Lookup_Type_t lookup_type,
                             HTTPSERVER_PBag_t ** pbag)
{
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
   int32_t ret = 0;
   uint16_t port = 0U;
#ifdef HAVE_IPV6
   char ipaddr[INET6_ADDRSTRLEN] = {0};
#else
   char ipaddr[INET_ADDRSTRLEN] = {0};
#endif
   HTTPSERVER_API_PBag_t pbag_ref = HTTPSERVER_API_PBAG_ILLEGAL_VALUE;
   HTTPSERVER_PBag_t * pbag_ref_int = NULL;
   HTTPSERVER_PBag_t * pbag_int = NULL;
   SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
   server_socket * srv_socket = (server_socket *)lighttpd_conn->srv_socket;
   SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t search_func = NULL;

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_Pbag_Lookup");

   (void)l_status;
   (void)lighttpd_conn;

   /* Get the triplet (uri, IP addr, port number) */
#if defined(DEBUG) || defined(RELEASE_DBG)
   if(NULL != uri)
   {
      LIGHTTPD_DEBUG_PARAMS(("uri : %s",uri));
   }
#endif

   /* Get current IP connection info */
   if(AF_INET == (int)(srv_socket->addr.plain.sa_family))
   {
      port = htons(srv_socket->addr.ipv4.sin_port);
      (void)inet_ntop(AF_INET,
                      (const void *)(&srv_socket->addr.ipv4.sin_addr),
                      ipaddr,
                      (socklen_t)(sizeof(ipaddr)));
   }
#ifdef HAVE_IPV6
   else if(AF_INET6 == (int)(srv_socket->addr.plain.sa_family))
   {
      port = htons(srv_socket->addr.ipv6.sin6_port);
      (void)inet_ntop(AF_INET6,
                      (const void *)(&srv_socket->addr.ipv6.sin6_addr),
                      ipaddr,
                      (socklen_t)(sizeof(ipaddr)));
   }
   else
   {
      /* Misra */
   }
#endif

   /* Create a pbag with these parameters */
   if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_Create(&pbag_ref))))
   {
      LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_API_PBAG_Create failed  (status : %#x)",l_status));
      ret = -1;
   }
   else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_IpAddr(pbag_ref,
                                                                                ipaddr))))
   {
      LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_API_PBAG_SetParam_IpAddr failed  (status : %#x)",l_status));
      ret = -1;

      /* Destroy the pbag */
      l_status = HTTPSERVER_API_PBAG_Destroy(pbag_ref);
#if defined(DEBUG) || defined(RELEASE_DBG)
      if(!SYSTEM_STATUS_IS_OK(l_status))
      {
         LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
      }
#endif
   }
   else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_Port(pbag_ref,
                                                                              port))))
   {
      LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Port failed  (status : %#x)",l_status));
      ret = -1;

      /* Destroy the pbag */
      l_status = HTTPSERVER_API_PBAG_Destroy(pbag_ref);
#if defined(DEBUG) || defined(RELEASE_DBG)
      if(!SYSTEM_STATUS_IS_OK(l_status))
      {
         LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
      }
#endif
   }
   else if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_SetParam_Uri(pbag_ref,
                                                                             uri))))
   {
      LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_API_PBAG_SetParam_Uri failed  (status : %#x)",l_status));
      ret = -1;

      /* Destroy the pbag */
      l_status = HTTPSERVER_API_PBAG_Destroy(pbag_ref);
#if defined(DEBUG) || defined(RELEASE_DBG)
      if(!SYSTEM_STATUS_IS_OK(l_status))
      {
         LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
      }
#endif
   }
   /* Now look in the pbag dlist to find a matching triplet */
   else
   {
      switch(lookup_type)
      {
         case LIGHTTPD_PBAG_LOOKUP_TYPE_AUTH:
            search_func = HTTPSERVER_SU_DLIST_Auth;
            break;

         case LIGHTTPD_PBAG_LOOKUP_TYPE_CB:
            search_func = HTTPSERVER_SU_DLIST_CB;
            break;

         case LIGHTTPD_PBAG_LOOKUP_TYPE_ALIAS:
            search_func = HTTPSERVER_SU_DLIST_Alias;
            break;

         default:
            search_func = HTTPSERVER_SU_DLIST_Default;
            break;
      }

      pbag_ref_int = (HTTPSERVER_PBag_t *)pbag_ref;
      lnode = SYSTEMUTIL_DLIST_Find(g_HTTPSERVER_dlist_pbag,
                                    (const void *)pbag_ref_int,
                                    (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) search_func);

      /* Destroy the pbag */
      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_API_PBAG_Destroy(pbag_ref))))
      {
         LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_API_PBAG_Destroy failed  (status : %#x)",l_status));
         ret = -1;
      }

      if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == lnode)
      {
         ret = 0;
      }
      else
      {
         /* A matching pbag has been found */
         pbag_int = SYSTEMUTIL_DLIST_NodeGet(lnode);
         if(NULL == pbag_int)
         {
            LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed  (status : %#x)",l_status));
            ret = -1;
         }
         else
         {
            LIGHTTPD_DEBUG_INFO(("A matching pbag was found."));
            ret = 1;
         }
      }
   }

   *pbag = pbag_int;

   return ret;
}

int Lighttpd_Connection_Create(connection * lighttpd_conn,
                               server * lighttpd_srv)
{
   int ret = 0;
   SYSTEM_STATUS l_status = SYSTEMITC_NOT_OK;
   HTTPSERVER_Connection_t * httpserver_conn = NULL;

   LIGHTTPD_DEBUG_FN_ENTRY("Lighttpd_Connection_Create");
   LIGHTTPD_DEBUG_PARAMS(("lighttpd_conn (%p), lighttpd_srv (%p)",lighttpd_conn,lighttpd_srv));

   (void)lighttpd_srv;
   (void)l_status;

   if(NULL == lighttpd_conn)
   {
      LIGHTTPD_DEBUG_ERROR(("Invalid parameters "));
      ret = -1;
   }
   else
   {
      /* Allocate and init httpserver connection structure */
      httpserver_conn = HTTPSERVER_CTX_malloc(sizeof(HTTPSERVER_Connection_t));
      if(NULL == httpserver_conn)
      {
         LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_CTX_malloc failed "));
         ret = -1;
      }
      else
      {
         (void)memset(httpserver_conn,0,sizeof(HTTPSERVER_Connection_t));

         httpserver_conn->lighttpd_conn = (void *)lighttpd_conn;
         httpserver_conn->cb_status = HTTPSERVER_API_CB_STATUS_UNDEF;

         /* Link the httpserver conn to the lighttpd conn passed as arg */
         httpserver_conn->hasCb = false;
         httpserver_conn->hasAlias = false;
         httpserver_conn->isAuthentified = false;
         httpserver_conn->isAuthNeeded = false;
         httpserver_conn->leave_state_machine = false;
         httpserver_conn->isSuspended = false;

         lighttpd_conn->httpserver_conn = (void *)httpserver_conn;
      }
   }

   /* cleanup */
   if(-1 == ret)
   {
      if(NULL != httpserver_conn)
      {
         /* Free the connection */
         if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_CTX_free(httpserver_conn))))
         {
            LIGHTTPD_DEBUG_WARN(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
            ret = -1;
         }
      }
   }

   return ret;
}

int Lighttpd_Connection_Destroy(connection * lighttpd_conn)
{
   int ret = 0;
   SYSTEM_STATUS l_status = SYSTEMITC_NOT_OK;
   HTTPSERVER_Connection_t * httpserver_conn = (HTTPSERVER_Connection_t *)(lighttpd_conn->httpserver_conn);

   LIGHTTPD_DEBUG_FN_ENTRY("Lighttpd_Connection_Destroy");
   LIGHTTPD_DEBUG_PARAMS(("lighttpd_conn (%p)",lighttpd_conn));

   (void)l_status;

   if(NULL == lighttpd_conn)
   {
      LIGHTTPD_DEBUG_ERROR(("Invalid parameters "));
      ret = -1;
   }
   else if(NULL == lighttpd_conn->httpserver_conn)
   {
      LIGHTTPD_DEBUG_ERROR(("lighttpd_conn->httpserver_conn is NULL "));
      ret = -1;
   }
   else
   {
      /* Unlink the httpserver conn to the lighttpd conn passed as arg */
      lighttpd_conn->httpserver_conn = NULL;

      /* Free the connection */
      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_CTX_free(httpserver_conn))))
      {
         LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
         ret = -1;
      }
   }

   return ret;
}

handler_t Lighttpd_Http_Response_Prepare(server * srv,
                                         connection * con)
{
   HTTPSERVER_Connection_t * httpserver_conn = (HTTPSERVER_Connection_t *)con->httpserver_conn;
   handler_t r = HANDLER_FINISHED;

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_Http_Response_Prepare");

   httpserver_conn->leave_state_machine = false;
   httpserver_conn->hasCb = false;
   httpserver_conn->hasAlias = false;

   r = http_response_prepare(srv, con);

   return r;
}

int Lighttpd_Connection_Handle_response_end(server *srv,
                                            connection *con)
{
   int ret = -1;
   HTTPSERVER_Connection_t * httpserver_conn = (HTTPSERVER_Connection_t *)con->httpserver_conn;
   HTTPSERVER_PBag_t * pbag = NULL;
   int32_t rc = -1;
   char * uri = con->uri.path->ptr;

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_Connection_Handle_response_end");

   (void)srv;

   if(true == httpserver_conn->hasAlias)
   {
      uri = con->physical.path->ptr;
   }

   if(false == httpserver_conn->isSuspended)
   {
      if(true == httpserver_conn->hasCb)
      {
         /* Look for callback */
         rc = Lighttpd_Pbag_Lookup(con,
                                   uri,
                                   LIGHTTPD_PBAG_LOOKUP_TYPE_CB,
                                   &pbag);
         if(1 == rc)
         {
            /* the hasCb bool should be set only here (except for create and destroy)*/
            if(NULL != pbag->uri_cb)
            {
               /* Call the API Client Callback */

               httpserver_conn->cb_status = HTTPSERVER_API_CB_STATUS_RESPONSE_SENT;
               (void)pbag->uri_cb(httpserver_conn,
                                  httpserver_conn->cb_status,
                                  pbag->user_data);
               ret = 0;
            }
         }
      }
   }

   return ret;
}

int Lighttpd_Server_Init(server * srv)
{
   int ret = 0;

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_Server_Init");

   srv->httpserver_srv = (void *)g_httpserver_srv;
   g_httpserver_srv->lighttpd_srv = (void *)srv;
   g_httpserver_srv->itc_queue_fde_ndx = -1;

   return ret;
}

int Lighttpd_Server_Term(server * srv)
{
   int ret = 0;

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_Server_Term");

   g_httpserver_srv->lighttpd_srv = NULL;
   srv->httpserver_srv = NULL;

   return ret;
}

handler_t Lighttpd_ITC_Event_Handler(server *srv,
                                     void *context,
                                     int revents)
{
   handler_t handler = HANDLER_FINISHED;
   SYSTEM_STATUS l_status = SYSTEMITC_NOT_OK;
   int l_rc = -1;
   HTTPSERVER_ITC_msg_t l_msg;
#ifdef ENABLE_LP64_SUPPORT
   uintptr_t event = HTTPSERVER_ITC_EVENT_NONE;
   size_t l_msg_size = sizeof(HTTPSERVER_ITC_msg_t);
#else
   HTTPSERVER_ITC_Event_t event = HTTPSERVER_ITC_EVENT_NONE;
   uint32_t l_msg_size = (uint32_t)sizeof(HTTPSERVER_ITC_msg_t);
#endif
   uint32_t l_idx = 0xFFFFFFFFU;
   connection * conn = NULL;

   LIGHTTPD_DEBUG_FN_ENTRY(("Lighttpd_ITC_Event_Handler"));

   (void)context;
   (void)l_status;

   LINT_ERRORS_ONLY /* Macro is open source code */
   if (0 == (revents & FDEVENT_IN))
      LINT_RESTORE
      {
      LIGHTTPD_DEBUG_ERROR(("This handler should not be called for event different from FDEVENT_IN"));
      }
   else
   {
      if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_PendEvent(&g_httpserver_itc_event_qhandle,
                                                                  1000))))
      {
         LIGHTTPD_DEBUG_ERROR(("SYSTEMITC_API_PendEvent failed, status : %#x",l_status));
      }
      else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_ReadEvent(&g_httpserver_itc_event_qhandle,
#ifdef ENABLE_LP64_SUPPORT
                                                                       &event,
#else
                                                                       (uint32_t *)(&event),
#endif /*ENABLE_LP64_SUPPORT*/
                                                                       &l_msg,
                                                                       &l_msg_size))))

      {
         LIGHTTPD_DEBUG_ERROR(("SYSTEMITC_API_ReadEvent failed, status : %#x",l_status));
      }
      else
      {
         LIGHTTPD_DEBUG_INFO(("ITC Event received : %d",event));

         switch(event)
         {
            case HTTPSERVER_ITC_EVENT_REGISTER:

               /* Handle the digest authentication */
               l_rc = Lighttpd_add_to_dlist_authentication(srv,
                                                           l_msg.user,
                                                           l_msg.passwd,
                                                           l_msg.realm);
               if(-1 == l_rc)
               {
                  LIGHTTPD_DEBUG_ERROR(("Lighttpd_add_to_dlist_authentication failed"));
                  *l_msg.return_status = HTTPSERVER_API_STATUS_FAILURE;
               }
               else
               {
                  /* Handle the listening socket */
                  l_rc = Lighttpd_look_for_existing_socket(srv,
                                                           l_msg.ipaddr,
                                                           l_msg.port,
                                                           &l_idx);
                  if(-1 == l_rc)
                  {
                     LIGHTTPD_DEBUG_ERROR(("Lighttpd_look_for_existing_socket failed"));
                     *l_msg.return_status = HTTPSERVER_API_STATUS_LISTEN_SOCKET_ERROR;
                  }
                  else if(1 == l_rc)
                  {
                     LIGHTTPD_DEBUG_INFO(("Socket already exists."));
                     if(l_msg.snd_buf_size)
                    {
                        LIGHTTPD_DEBUG_ERROR(("SND_BUF connot be configured the size -> %u for listenining socket will use existing size",l_msg.snd_buf_size));
                    }
                     *l_msg.return_status = HTTPSERVER_API_STATUS_OK;
                  }
                  /* Listening socket does not exist, create it */
                  else
                  {
                    if(l_msg.snd_buf_size)
                    {
                        LIGHTTPD_DEBUG_INFO(("Overriding the Socket Buf Size SND_BUF with size ->%u",l_msg.snd_buf_size));
                        g_httpserver_srv->snd_buf_size = l_msg.snd_buf_size;
                    }                    
                    l_rc = Lighttpd_add_server_socket(srv,
                                                       l_msg.ipaddr,
                                                       l_msg.port,
                                                       l_msg.isSSL);
                     if(-1 == l_rc)
                     {
                        LIGHTTPD_DEBUG_ERROR(("Lighttpd_add_server_socket failed"));
                        *l_msg.return_status = HTTPSERVER_API_STATUS_LISTEN_SOCKET_ERROR;
                     }
                     else
                     {
                        *l_msg.return_status = HTTPSERVER_API_STATUS_OK;
                     }
                  }
               }

               /* Post the semaphore l_msg.sem here*/
               (void)sem_post(l_msg.sem);

               break;

            case HTTPSERVER_ITC_EVENT_UNREGISTER:

               /* Handle the digest authentication */
               l_rc = Lighttpd_remove_from_dlist_authentication(srv,
                                                                l_msg.user,
                                                                l_msg.passwd,
                                                                l_msg.realm);
               if(-1 == l_rc)
               {
                  LIGHTTPD_DEBUG_ERROR(("Lighttpd_remove_from_dlist_authentication failed"));
                  *l_msg.return_status = HTTPSERVER_API_STATUS_FAILURE;
               }
               else
               {
                  /* Handle the listening socket */
                  l_rc = Lighttpd_look_for_existing_socket(srv,
                                                           l_msg.ipaddr,
                                                           l_msg.port,
                                                           &l_idx);
                  if(-1 == l_rc)
                  {
                     LIGHTTPD_DEBUG_ERROR(("Lighttpd_look_for_existing_socket failed"));
                     *l_msg.return_status = HTTPSERVER_API_STATUS_FAILURE;
                  }
                  else if(0 == l_rc)
                  {
                     LIGHTTPD_DEBUG_ERROR(("No matching registered socket found."));
                     *l_msg.return_status = HTTPSERVER_API_STATUS_FAILURE;
                  }
                  else
                  {
                     /* Socket was found */
                     /* Check if the socket is no longer used and should be closed  */
                     if(false == l_msg.isSocketUsed)
                     {
                        /* Close the listening socket */
                        l_rc = Lighttpd_remove_server_socket(srv,
                                                             l_idx);
                        if(-1 == l_rc)
                        {
                           LIGHTTPD_DEBUG_ERROR(("Lighttpd_remove_server_socket failed"));
                           *l_msg.return_status = HTTPSERVER_API_STATUS_LISTEN_SOCKET_ERROR;
                        }
                        else
                        {
                           *l_msg.return_status = HTTPSERVER_API_STATUS_OK;
                        }
                     }
                     else
                     {
                        *l_msg.return_status = HTTPSERVER_API_STATUS_OK;
                     }
                  }
               }

               /* Post the semaphore l_msg.sem here*/
               (void)sem_post(l_msg.sem);

               break;

            case HTTPSERVER_ITC_EVENT_CLOSE_SOCKET:

               conn = (connection *)l_msg.lighttpd_conn;

               /* start NDS */
               /* Set again the O_NONBLOCK flag on the socket fd as an API client might have changed it */
#ifdef O_NONBLOCK
               (void)fcntl(conn->fd, F_SETFL, O_NONBLOCK);
#endif
               /* end NDS */

               if(CON_STATE_RESPONSE_END == conn->state)
               {
                  /* Set FDEVENT_OUT on the fd.*/
                  (void)fdevent_event_set(srv->ev,
                                          &(conn->fde_ndx),
                                          conn->fd,
                                          LINT_ERRORS_ONLY /* Macro is open source code */
                                          FDEVENT_OUT);
                  LINT_RESTORE

                  (void)connection_state_machine(srv, conn);
               }
               break;

            case HTTPSERVER_ITC_EVENT_SEND_BODY:

               conn = (connection *)l_msg.lighttpd_conn;

               if(CON_STATE_WAIT4CLIENT == conn->state)
               {
                  /* Set FDEVENT_OUT on the fd.*/
                  (void)fdevent_event_set(srv->ev,
                                          &(conn->fde_ndx),
                                          conn->fd,
                                          LINT_ERRORS_ONLY /* Macro is open source code */
                                          FDEVENT_OUT);
                  LINT_RESTORE

                  (void)connection_state_machine(srv, conn);
               }

               break;

            case HTTPSERVER_ITC_EVENT_ADD_CUSTOM_HDR:

               conn = (connection *)l_msg.lighttpd_conn;

               if(CON_STATE_WAIT4CLIENT == conn->state)
               {
                  /* Add the client header */
                  (void)response_header_overwrite(srv,
                                                  conn,
                                                  (const char *)l_msg.header_name,
                                                  strlen(l_msg.header_name),
                                                  (const char *)l_msg.header_value,
                                                  strlen(l_msg.header_value));
               }
               break;

            default:
               LIGHTTPD_DEBUG_ERROR(("This event is not handled : %u",event));
               break;
         }
      }
   }

   LIGHTTPD_DEBUG_FN_EXIT(handler);
   return handler;
}


/* DO NDS CONFIGURATION FOR LIGHTTPD HERE*/

/*
 * The work here is aimed to replace the parsing of the lighttpd config file
 * which we don't want to include in the httpserver component because of its complexity.
 *
 * The configuration must be built according to the way
 * the original lighttpd.conf config file is built.
 *
 * Some help at http://redmine.lighttpd.net/projects/lighttpd/wiki/TutorialConfiguration.
 */

/*
 * There are different types of data :
 * data_array,
 * data_string,
 * data_integer,
 * data_count,
 * data_config,
 * data_fastcgi.
 *
 * The first three are the one that are mainly used for our configuration.
 * Basically, each type of data has a field key and a field value.
 * The field key is a buffer and hidden behind the macro DATA_UNSET.
 * The field value can be anything : data_array, data_integer, data_string and so on.
 * All manipulation of these data must be done through methods related to the type of data
 * (except for integer), because allocation, free and other operations are managed by these methods.
 *
 * For type :
 *
 * T_CONFIG_ARRAY use data_array,
 * T_CONFIG_STRING use data_string,
 * T_CONFIG_SHORT use data_integer,
 * T_CONFIG_INT use data_integer,
 * T_CONFIG_BOOLEAN use data_string.
 *
 * (extracted from configfile-glue.c)
 *
 * To know the type of the piece of config,
 * look at the struct config_values_t cv[],
 * in the function config_insert().
 */

int Lighttpd_SetConfig(server * srv)
{
   data_string *ds = NULL;
   data_integer * di = NULL;
   int ret = 0;
   data_array *modules = NULL;
   data_array *mimetype = NULL;
   data_array *auth_require = NULL;
   data_array *auth_require_int = NULL;
   data_array *staticfile_excl_ext = NULL;
   data_array *proxy = NULL;
   data_array *extension = NULL;
   data_array *proxy_server = NULL;
#if 0
   data_array *userdir_excl_users = NULL;
   data_array *userdir_incl_users = NULL;
#endif
   data_array *alias = NULL;
   uint32_t i = 0U;
   uint32_t len = 0U;

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_SetConfig");

   (void)srv;

   modules = data_array_init();

   /*
    * server.modules : select the modules to be used
    *
    * TO ADD A MODULE DONT FORGET TO ADD IT IN plugin.c in function plugins_load() too.
    * and the extern modules function at the beginning of plugin.c
    *
    */
   LINT_ERRORS_ONLY /* Open source code functions */

   /* string type */
   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN("mod_auth"));
   array_insert_unique(modules->value, (data_unset *)ds);

   if (true == g_httpserver_config.mod_proxy_activate)
   {
      /* string type */
      ds = data_string_init();
      buffer_copy_string_len(ds->value, CONST_STR_LEN("mod_proxy"));
      array_insert_unique(modules->value, (data_unset *)ds);
   }

   /* string type */
   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN("mod_alias"));
   array_insert_unique(modules->value, (data_unset *)ds);

   /* string type */
   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN("mod_callback"));
   array_insert_unique(modules->value, (data_unset *)ds);

   /* string type */
   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN("mod_staticfile"));
   array_insert_unique(modules->value, (data_unset *)ds);

#if 0
   /* string type */
   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN("mod_userdir"));
   array_insert_unique(modules->value, (data_unset *)ds);
#endif

   /* list type */
   buffer_copy_string_len(modules->key, CONST_STR_LEN("server.modules"));
   array_insert_unique(srv->config, (data_unset *)modules);


   /*
    * Configure max connections and max fds and max keep alive requests
    */

   /* integer type */
   di = data_integer_init();
   buffer_copy_string_len(di->key, CONST_STR_LEN("server.max-fds"));
   di->value = g_httpserver_config.max_fds;
   array_insert_unique(srv->config, (data_unset *)di);

   /* integer type */
   di = data_integer_init();
   buffer_copy_string_len(di->key, CONST_STR_LEN("server.max-connections"));
   di->value = g_httpserver_config.max_conns;
   array_insert_unique(srv->config, (data_unset *)di);

   /* integer type */
   di = data_integer_init();
   buffer_copy_string_len(di->key, CONST_STR_LEN("server.max-keep-alive-requests"));
   di->value = g_httpserver_config.max_keep_alive_requests;
   array_insert_unique(srv->config, (data_unset *)di);

   /* integer type */
   di = data_integer_init();
   buffer_copy_string_len(di->key, CONST_STR_LEN("server.max-request-size"));
   di->value = g_httpserver_config.max_request_size;
   array_insert_unique(srv->config, (data_unset *)di);

   /*WARNING : the below configuration is not taken into account by the opensource */
   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("server.reject-expect-100-with-417"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("enable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /*
    * Configure some timeouts
    */

   /* integer type */
   di = data_integer_init();
   buffer_copy_string_len(di->key, CONST_STR_LEN("server.max-read-idle"));
   di->value = g_httpserver_config.max_read_idle;
   array_insert_unique(srv->config, (data_unset *)di);

   /* integer type */
   di = data_integer_init();
   buffer_copy_string_len(di->key, CONST_STR_LEN("server.max-write-idle"));
   di->value = g_httpserver_config.max_write_idle;
   array_insert_unique(srv->config, (data_unset *)di);

   /* integer type */
   di = data_integer_init();
   buffer_copy_string_len(di->key, CONST_STR_LEN("server.max-keep-alive-idle"));
   di->value = g_httpserver_config.max_keep_alive_idle;
   array_insert_unique(srv->config, (data_unset *)di);

   /*
    * Configure mod_proxy
    *
    *
    * proxy.server = ( "<ext>" =>
    *                     ( "<host>" => ( ... ),
    *                       "<host>" => ( ... )
    *                     ),
    *                  "<ext>" => ... )
    *
    * proxy.debug   (kept to default, "0")
    * proxy.balance (kept to default, "fair")
    */

   if (true == g_httpserver_config.mod_proxy_activate)
   {
      LIGHTTPD_DEBUG_INFO(("mod_proxy enabled"));
   
      /* proxy server */
      proxy = data_array_init();
      /* extension */
      extension = data_array_init();
      /* server.proxy */
      proxy_server = data_array_init();
   
      ds = data_string_init();
      buffer_copy_string_len(ds->key, CONST_STR_LEN("host"));
      buffer_copy_string_len(ds->value, CONST_STR_LEN(g_httpserver_config.mod_proxy_host));
      array_insert_unique(proxy->value, (data_unset *)ds);
   
      di = data_integer_init();
      buffer_copy_string_len(di->key, CONST_STR_LEN("port"));
      di->value = g_httpserver_config.mod_proxy_port;
      array_insert_unique(proxy->value, (data_unset *)di);
   
      /* insert proxy in extension */
      array_insert_unique(extension->value, (data_unset *)proxy);
   
      buffer_copy_string_len(extension->key, g_httpserver_config.mod_proxy_extension, strlen(g_httpserver_config.mod_proxy_extension));
   
      /* insert extension in server.proxy */
      array_insert_unique(proxy_server->value, (data_unset *)extension);
   
      /* proxy.server option */
      buffer_copy_string_len(proxy_server->key, CONST_STR_LEN("proxy.server"));
   
      /* insert proxy.server option under the root (without conditional) */
      array_insert_unique(srv->config, (data_unset *)proxy_server);
   }

   /*
    * Configure mod_auth
    */

   /* Set require */
   auth_require_int = data_array_init();
   auth_require = data_array_init();

   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN("digest"));
   buffer_copy_string_len(ds->key, CONST_STR_LEN("method"));
   array_insert_unique(auth_require_int->value, (data_unset *)ds);

   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN("fake_realm"));
   buffer_copy_string_len(ds->key, CONST_STR_LEN("realm"));
   array_insert_unique(auth_require_int->value, (data_unset *)ds);

   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN("fake_user"));
   buffer_copy_string_len(ds->key, CONST_STR_LEN("require"));
   array_insert_unique(auth_require_int->value, (data_unset *)ds);

   buffer_copy_string_len(auth_require_int->key, CONST_STR_LEN(""));
   array_insert_unique(auth_require->value, (data_unset *)auth_require_int);

   /* Mapping type */
   buffer_copy_string_len(auth_require->key, CONST_STR_LEN("auth.require"));
   array_insert_unique(srv->config, (data_unset *)auth_require);


   /* Set userfile path */
   /* string type */
   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN("/tmp/fake_digest_file.txt"));
   buffer_copy_string_len(ds->key, CONST_STR_LEN("auth.backend.htdigest.userfile"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* Set auth type */
   /* string type */
   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN("htdigest"));
   buffer_copy_string_len(ds->key, CONST_STR_LEN("auth.backend"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* Set auth debug level */
   /* string type */
   di = data_integer_init();
   buffer_copy_string_len(di->key, CONST_STR_LEN("auth.debug"));
   di->value = 2; /* verbose */
   array_insert_unique(srv->config, (data_unset *)di);


   /*
    * Configure mod_staticfile
    */

   /* Set exclude extensions */
   staticfile_excl_ext= data_array_init();

   /* list type */
   buffer_copy_string_len(staticfile_excl_ext->key, CONST_STR_LEN("static-file.exclude-extensions"));
   array_insert_unique(srv->config, (data_unset *)staticfile_excl_ext);

#if 0
   /*
    * Configure mod_userdir
    */
   userdir_excl_users= data_array_init();
   userdir_incl_users= data_array_init();

   /* Set exclude user */
   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN(""));
   array_insert_unique(userdir_excl_users->value, (data_unset *)ds);

   /* list type */
   buffer_copy_string_len(userdir_excl_users->key, CONST_STR_LEN("userdir.exclude-user"));
   array_insert_unique(srv->config, (data_unset *)userdir_excl_users);

   /* Set include user */
   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN(""));
   array_insert_unique(userdir_incl_users->value, (data_unset *)ds);

   /* list type */
   buffer_copy_string_len(userdir_incl_users->key, CONST_STR_LEN("userdir.include-user"));
   array_insert_unique(srv->config, (data_unset *)userdir_incl_users);

   /* Set basepath */
   ds = data_string_init();

   /* string type */
   buffer_copy_string_len(ds->value, CONST_STR_LEN(""));
   buffer_copy_string_len(ds->key, CONST_STR_LEN("userdir.basepath"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* Set path */
   ds = data_string_init();

   /* string type */
   buffer_copy_string_len(ds->value, CONST_STR_LEN(""));
   buffer_copy_string_len(ds->key, CONST_STR_LEN("userdir.path"));
   array_insert_unique(srv->config, (data_unset *)ds);
#endif

   /*
    * Configure mod_alias
    */
   alias = data_array_init();

   ds = data_string_init();
   buffer_copy_string_len(ds->value, CONST_STR_LEN("/"));
   buffer_copy_string_len(ds->key, CONST_STR_LEN("/"));
   array_insert_unique(alias->value, (data_unset *)ds);

   /* mapping type */
   buffer_copy_string_len(alias->key, CONST_STR_LEN("alias.url"));
   array_insert_unique(srv->config, (data_unset *)alias);


   /*
    * server.document-root : select the root mount point for the server
    */
   /* string type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("server.document-root"));
   buffer_copy_string_len(ds->value, g_httpserver_config.server_docroot,strlen(g_httpserver_config.server_docroot));
   array_insert_unique(srv->config, (data_unset *)ds);

   /*
    * server.tag : server string to identify its version. Included in the response.
    * If the config value is "", keep the default one (i.e. don't configure it)
    */
   /* string type */
   len = strlen(g_httpserver_config.server_tag);
   if (len > 0)
   {
      ds = data_string_init();
      buffer_copy_string_len(ds->key, CONST_STR_LEN("server.tag"));
      buffer_copy_string_len(ds->value, g_httpserver_config.server_tag, len);
      array_insert_unique(srv->config, (data_unset *)ds);
   }

   /*
    * server.range-requests
    */
   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("server.range-requests"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("enable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /*
    * Configure ipv6 use (this means v6 only for both parameters)
    */
   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("server.use-ipv6"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("disable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("server.set-v6only"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("disable"));
   array_insert_unique(srv->config, (data_unset *)ds);


   /*
    * Configure ssl use
    */
   /* list type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("ssl.cipher-list"));
   buffer_copy_string_len(ds->value, g_httpserver_config.ssl_cipherlist,strlen(g_httpserver_config.ssl_cipherlist));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("ssl.use-sslv2"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("disable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("ssl.use-sslv3"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("disable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("ssl.engine"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("disable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* string type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("ssl.pemfile"));
   buffer_copy_string_len(ds->value, g_httpserver_config.ssl_pemfile,strlen(g_httpserver_config.ssl_pemfile));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* string type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("ssl.ca-file"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN(""));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("ssl.verifyclient.activate"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("disable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("ssl.verifyclient.enforce"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("disable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* integer type */
   di = data_integer_init();
   buffer_copy_string_len(di->key, CONST_STR_LEN("ssl.verifyclient.depth"));
   di->value = 0;
   array_insert_unique(srv->config, (data_unset *)di);

   /* string type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("ssl.verifyclient.username"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN(""));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("ssl.verifyclient.exportcert"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("disable"));
   array_insert_unique(srv->config, (data_unset *)ds);


   /*
    * Configure mimetypes
    */

   mimetype = data_array_init();

   if (  (g_httpserver_config.file_ext_mapping.FileExtensions != NULL) &&
         (g_httpserver_config.file_ext_mapping.FileTypeInfos != NULL))
   {
      for(i = 0U; i < g_httpserver_config.file_ext_mapping.EntriesNumber; i++)
      {
         /* string type */
         ds = data_string_init();
         (void)buffer_copy_string_len(ds->value, g_httpserver_config.file_ext_mapping.FileTypeInfos[i], strlen(g_httpserver_config.file_ext_mapping.FileTypeInfos[i]));
         (void)buffer_copy_string_len(ds->key, g_httpserver_config.file_ext_mapping.FileExtensions[i], strlen(g_httpserver_config.file_ext_mapping.FileExtensions[i]));
         (void)array_insert_unique(mimetype->value, (data_unset *)ds);

         (void)HTTPSERVER_CTX_free(g_httpserver_config.file_ext_mapping.FileTypeInfos[i]);
         g_httpserver_config.file_ext_mapping.FileTypeInfos[i] = NULL;
         (void)HTTPSERVER_CTX_free(g_httpserver_config.file_ext_mapping.FileExtensions[i]);
         g_httpserver_config.file_ext_mapping.FileExtensions[i] = NULL;
      }
      (void)HTTPSERVER_CTX_free(g_httpserver_config.file_ext_mapping.FileTypeInfos);
      g_httpserver_config.file_ext_mapping.FileTypeInfos = NULL;
      (void)HTTPSERVER_CTX_free(g_httpserver_config.file_ext_mapping.FileExtensions);
      g_httpserver_config.file_ext_mapping.FileExtensions = NULL;
      g_httpserver_config.file_ext_mapping.EntriesNumber = 0U;
   }

   /* mapping type */
   buffer_copy_string_len(mimetype->key, CONST_STR_LEN("mimetype.assign"));
   array_insert_unique(srv->config, (data_unset *)mimetype);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("mimetype.use-xattr"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("disable"));
   array_insert_unique(srv->config, (data_unset *)ds);


   /*
    * Configure debug traces
    */
   /*
    * TODO : there is a bug with these parameters :
    * if activated traces are lost.
    */
#if 0
   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("debug.log-request-header"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("enable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("debug.log-response-header"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("enable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("debug.log-ssl-noise"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("enable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("debug.log-request-handling"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("enable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("debug.log-file-not-found"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("enable"));
   array_insert_unique(srv->config, (data_unset *)ds);

   /* bool type */
   ds = data_string_init();
   buffer_copy_string_len(ds->key, CONST_STR_LEN("debug.log-timeouts"));
   buffer_copy_string_len(ds->value, CONST_STR_LEN("enable"));
   array_insert_unique(srv->config, (data_unset *)ds);
#endif
   LINT_RESTORE

   return ret;
}

/*
 *  allocate (if neccessary) enough space for 'size' bytes and
 *  set the 'used' counter to 0
 */

#define BUFFER_PIECE_SIZE 64

int buffer_prepare_copy(buffer *b, size_t size) {
	if (!b) return -1;

	if ((0 == b->size) ||
	    (size > b->size)) {
		if (b->size) free(b->ptr);

		b->size = size;

		/* always allocate a multiply of BUFFER_PIECE_SIZE */
		b->size += BUFFER_PIECE_SIZE - (b->size % BUFFER_PIECE_SIZE);

		b->ptr = malloc(b->size);
		assert(b->ptr);
	}
	b->used = 0;
	return 0;
}


int buffer_copy_string_len_int(buffer *b, const char *s, size_t s_len) {
	if (!s || !b) return -1;

	buffer_prepare_copy(b, s_len + 1);

	memcpy(b->ptr, s, s_len);
	b->ptr[s_len] = '\0';
	b->used = s_len + 1;

	return 0;
}


int buffer_copy_string_buffer(buffer *b, const buffer *src) {
	if (!src) return -1;

	if (src->used == 0) {
		buffer_reset(b);
		return 0;
	}
	return buffer_copy_string_len_int(b, src->ptr, src->used - 1);
}




int Lighttpd_add_server_socket(server * srv,
                               char * ipaddr,
                               uint16_t port,
                               bool isSSL)
{
   char host_token_string[BUFFER_PIECE_SIZE];
   specific_config *s = srv->config_storage[0];
#ifdef HAVE_IPV6
   char ipadd_modified[INET6_ADDRSTRLEN] = {0};
#else
   char ipadd_modified[INET_ADDRSTRLEN] = {0};
#endif
   int val;
   socklen_t addr_len;
   server_socket *srv_socket;
   char *sp;
   const char *host;
   buffer *b;
   buffer *host_token = NULL;
   size_t host_token_string_len = 0U;
   unsigned int port_int = 0U;
   unsigned int snd_buf = 0U;
   socklen_t    snd_buf_len = 0;

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_add_server_socket");
   LIGHTTPD_DEBUG_PARAMS(("ipaddr : %s, port : %u, isSSL : %d",ipaddr, port, isSSL));

   Lighttpd_prepare_socket_creation(ipaddr,
                                    ipadd_modified,
#ifdef HAVE_IPV6
                                    (size_t)INET6_ADDRSTRLEN);
#else
   (size_t)INET_ADDRSTRLEN);
#endif

   LIGHTTPD_DEBUG_INFO(("ipaddr_modified : %s",ipadd_modified));

   /* Create the host_token buffer */
   (void)memset(host_token_string,0,(size_t)(BUFFER_PIECE_SIZE));
   /* Determinate if the IP address is v6 or not : if this is v6, there will be at least one ":" */
   if(NULL != strchr((const char *)ipadd_modified, (int)':'))
   {
      (void)snprintf(host_token_string,(size_t)(BUFFER_PIECE_SIZE),"[%s]:%u",ipadd_modified,port);
   }
   else
   {
      (void)snprintf(host_token_string,(size_t)(BUFFER_PIECE_SIZE),"%s:%u",ipadd_modified,port);
   }
   host_token_string_len = strlen(host_token_string);

   host_token = buffer_init();
   (void)buffer_copy_string_len(host_token,
                                host_token_string,
                                host_token_string_len);

   srv_socket = calloc(1U, sizeof(*srv_socket));
   srv_socket->fd = -1;
   srv_socket->fde_ndx = -1;

   srv_socket->srv_token = buffer_init();
   (void)buffer_copy_string_buffer(srv_socket->srv_token, host_token);

   b = buffer_init();
   (void)buffer_copy_string_buffer(b, host_token);

   /* ipv4:port
    * [ipv6]:port
    */
   if (NULL == (sp = strrchr(b->ptr, ':')))
   {
      LIGHTTPD_DEBUG_ERROR(("host token is badly formated"));
      goto error_free_socket;
   }

   host = b->ptr;

   /* check for [ and ] */
   if ((b->ptr[0] == '[') && (*(sp-1) == ']')) {
      *(sp-1) = '\0';
      host++;

      s->use_ipv6 = 1U;
   }

   *(sp++) = '\0';

   port_int = (unsigned int)(strtol(sp, NULL, 10));

   if ((port_int == 0U) || (port_int > 65535U))
   {
      LIGHTTPD_DEBUG_ERROR(("host token is badly formated"));
      goto error_free_socket;
   }

   if (*host == '\0')
   {
      host = NULL;
   }

#ifdef HAVE_IPV6
   if (s->use_ipv6)
   {
      srv_socket->addr.plain.sa_family = (sa_family_t)AF_INET6;

      if (-1 == (srv_socket->fd = socket((int)(srv_socket->addr.plain.sa_family), (int)SOCK_STREAM, IPPROTO_TCP)))
      {
         LIGHTTPD_DEBUG_ERROR(("socket failed (errno : %d)",errno));
         goto error_free_socket;
      }
      srv_socket->use_ipv6 = 1U;
   }
#endif

   if (srv_socket->fd == -1)
   {
      srv_socket->addr.plain.sa_family = (sa_family_t)AF_INET;
      if (-1 == (srv_socket->fd = socket((int)srv_socket->addr.plain.sa_family, (int)SOCK_STREAM, IPPROTO_TCP)))
      {
         LIGHTTPD_DEBUG_ERROR(("socket failed (errno : %d)",errno));
         goto error_free_socket;
      }
   }

   /* */
   srv->cur_fds = srv_socket->fd;

   val = 1;
   if (setsockopt(srv_socket->fd, SOL_SOCKET, SO_REUSEADDR, &val, (socklen_t)(sizeof(val))) < 0)
   {
      LIGHTTPD_DEBUG_ERROR(("setsockopt failed (errno : %d)",errno));
      goto error_free_socket;
   }

    /* NDS this is required for Audio video socket, where the buffer size to be more, so overriding with setsockopt */
   if(g_httpserver_srv->snd_buf_size)
    {
       snd_buf = g_httpserver_srv->snd_buf_size;
       if( setsockopt(srv_socket->fd,SOL_SOCKET,SO_SNDBUF,&snd_buf,(socklen_t)(sizeof(snd_buf))) < 0)
        {
            LIGHTTPD_DEBUG_ERROR(("setsockopt failed for SND_BUF (errno : %d)",errno));
            LIGHTTPD_DEBUG_ERROR(("setsockopt size output param for SND_BUF (size : %d)",snd_buf));
        }
        else
        {
            LIGHTTPD_DEBUG_INFO(("setsockopt SND_BUF overriden with the size -> %u",snd_buf));
        }
        g_httpserver_srv->snd_buf_size = 0U;  /* Imp resetting it as it needs to be used only if SND_BUF option is use and the sock struct is generic */    
    }
    else
    {
        snd_buf_len = sizeof(snd_buf);
        if(getsockopt(srv_socket->fd,SOL_SOCKET, SO_SNDBUF, &snd_buf,&snd_buf_len)  < 0)
        {
            
            LIGHTTPD_DEBUG_ERROR(("getsockopt failed for SND_BUF (errno : %d)",errno));
            LIGHTTPD_DEBUG_ERROR(("getsockopt size output param for SND_BUF (size : %d)",snd_buf));
        }
        else
        {
            LIGHTTPD_DEBUG_INFO(("setsockopt SND_BUF DEFAULT size -> %u",snd_buf));
        }
    }

   switch(srv_socket->addr.plain.sa_family)
   {
#ifdef HAVE_IPV6
      case AF_INET6:
         memset(&srv_socket->addr, 0, sizeof(struct sockaddr_in6));
         srv_socket->addr.ipv6.sin6_family = (sa_family_t)AF_INET6;
         if (host == NULL)
         {
            LIGHTTPD_DEBUG_INFO(("Defaulting ipv6 address to wildcard"));
            srv_socket->addr.ipv6.sin6_addr = g_in6addr_any;
         }
         else
         {
            struct addrinfo hints, *res;
            int r = -1;

            (void)r;

            val = 1;

#if 0 /* NDS : removed for now to have dual stack socket */ 
#ifndef HTTPSERVER_STBS  /* NDS : IPV6_V6ONLY not supported whereas it is in posix subset */
            if (-1 == setsockopt(srv_socket->fd, IPPROTO_IPV6, IPV6_V6ONLY, &val, sizeof(val)))
            {
               LIGHTTPD_DEBUG_ERROR(("setsockopt failed (errno : %d)",errno));
               goto error_free_socket;
            }
#endif
#endif

            memset(&hints, 0, sizeof(hints));

            hints.ai_family   = AF_INET6;
            hints.ai_socktype = (int)SOCK_STREAM;
            hints.ai_protocol = IPPROTO_TCP;

            if (0 != (r = getaddrinfo(host, NULL, &hints, &res)))
            {
               LIGHTTPD_DEBUG_ERROR(("getaddrinfo failed (errno : %d)",errno));
               goto error_free_socket;
            }

            memcpy(&(srv_socket->addr), res->ai_addr, (size_t)(res->ai_addrlen));

            freeaddrinfo(res);
         }
         srv_socket->addr.ipv6.sin6_port = (in_port_t)htons((uint16_t)port_int);
         addr_len = (socklen_t)(sizeof(struct sockaddr_in6));
         break;
#endif
      case AF_INET:
         memset(&srv_socket->addr, 0, sizeof(struct sockaddr_in));
         srv_socket->addr.ipv4.sin_family = (sa_family_t)(AF_INET);
         if (host == NULL)
         {
            LIGHTTPD_DEBUG_INFO(("Defaulting ipv4 address to wildcard"));
            srv_socket->addr.ipv4.sin_addr.s_addr = htonl(INADDR_ANY);
         }
         else
         {
            struct hostent *he;
            if (NULL == (he = gethostbyname(host)))
            {
               LIGHTTPD_DEBUG_ERROR(("gethostbyname failed (errno : %d)",errno));
               goto error_free_socket;
            }

            if (he->h_addrtype != AF_INET)
            {
               LIGHTTPD_DEBUG_ERROR(("Mismatch is family type"));
               goto error_free_socket;
            }

            if (he->h_length != (short)(sizeof(struct in_addr)))
            {
               LIGHTTPD_DEBUG_ERROR(("Mismatch is host struct size"));
               goto error_free_socket;
            }

            memcpy(&(srv_socket->addr.ipv4.sin_addr.s_addr), he->h_addr_list[0], (size_t)((unsigned short)(he->h_length)));
         }
         srv_socket->addr.ipv4.sin_port = (in_port_t)(htons((uint16_t)port_int));

         addr_len = (socklen_t)sizeof(struct sockaddr_in);

         break;
      default:
         LIGHTTPD_DEBUG_ERROR(("Unknown family address"));
         goto error_free_socket;
   }

   if (0 != bind(srv_socket->fd, (struct sockaddr *) &(srv_socket->addr), addr_len))
   {
      LIGHTTPD_DEBUG_ERROR(("bind failed (errno : %d)",errno));
      goto error_free_socket;
   }

   if (-1 == listen(srv_socket->fd, 128 * 8))
   {
      LIGHTTPD_DEBUG_ERROR(("listen failed (errno : %d)",errno));
      goto error_free_socket;
   }

   if (isSSL)
   {
#ifdef USE_OPENSSL
      if (NULL == (srv_socket->ssl_ctx = s->ssl_ctx))
      {
         log_error_write(srv, __FILE__, __LINE__, "s", "ssl.pemfile has to be set");
         goto error_free_socket;
      }
#else
      (void)log_error_write(srv, __FILE__, (unsigned int)__LINE__, "ss", "SSL:",
                            "ssl requested but openssl support is not compiled in");

      goto error_free_socket;
#endif
   }

   if(true == isSSL)
   {
      srv_socket->is_ssl = 1U;
   }
   else
   {
      srv_socket->is_ssl = 0U;
   }

   if (srv->srv_sockets.size == 0U)
   {
      srv->srv_sockets.size = 4U;
      srv->srv_sockets.used = 0U;
      srv->srv_sockets.ptr = calloc(1U,srv->srv_sockets.size * sizeof(server_socket *));
   }
   else if (srv->srv_sockets.used == srv->srv_sockets.size)
   {
      srv->srv_sockets.size += 4U;
      srv->srv_sockets.ptr = realloc(srv->srv_sockets.ptr, srv->srv_sockets.size * sizeof(server_socket *));

      /* Initialise the newly allocated memory */
      {
         int m = 0;
         int n = (int)((int)srv->srv_sockets.size - 1);
         n -= 4;
         n++;
         for(m = n ; m < (int)(srv->srv_sockets.size) ; m++)
         {
            srv->srv_sockets.ptr[(size_t)m] = NULL;
         }
      }
   }
   else
   {
      /* misra */
   }

   {
      int k = 0;
      int j = (int)((int)srv->srv_sockets.size - 1);
      for(k = 0; k < (int)(srv->srv_sockets.size) ; k++)
      {
         /* Find an empty slot */
         if(NULL == srv->srv_sockets.ptr[(size_t)k])
         {
            srv->srv_sockets.ptr[(size_t)k] = srv_socket;
            srv->srv_sockets.used++;
            break;
         }
         else if(j == k)
         {
            LIGHTTPD_DEBUG_ERROR(("No more place in the server socket array when there should be ..."));
            goto error_free_socket;
         }
         else
         {
            /* misra */
         }
      }
   }

   (void)fdevent_register(srv->ev, srv_socket->fd, network_server_handle_fdevent, srv_socket);
   LINT_ERRORS_ONLY /*  Macro is open source code */
   (void)fdevent_event_set(srv->ev, &(srv_socket->fde_ndx), srv_socket->fd, FDEVENT_IN);
   LINT_RESTORE

   LIGHTTPD_DEBUG_INFO(("fd(%d) was added as listening socket", srv_socket->fd));

   buffer_free(b);
   buffer_free(host_token);

   /* Set the socket non blocking */
   if (-1 == fdevent_fcntl_set(srv->ev, srv_socket->fd))
   {
      LIGHTTPD_DEBUG_INFO(("fdevent_fcntl_set failed, errno : %d",errno));
   }
   g_httpserver_srv->snd_buf_size = 0U;

   return 0;

   error_free_socket:

   if (srv_socket->fd != -1)
   {
      close(srv_socket->fd);
   }
   buffer_free(srv_socket->srv_token);
   free(srv_socket);

   buffer_free(b);
   buffer_free(host_token);
   g_httpserver_srv->snd_buf_size = 0U;

   return -1;
}

int Lighttpd_remove_server_socket(server * srv,
                                  uint32_t idx)
{
   int ret = 0;
   server_socket *srv_socket = NULL;

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_remove_server_socket");

   if(0xFFFFFFFFU != idx)
   {
      srv_socket = srv->srv_sockets.ptr[idx];
      if (srv_socket->fd != -1)
      {
         /* check if server fd are already registered */
         if (srv_socket->fde_ndx != -1)
         {
            (void)fdevent_event_del(srv->ev, &(srv_socket->fde_ndx), srv_socket->fd);
            (void)fdevent_unregister(srv->ev, srv_socket->fd);
            srv->srv_sockets.used--;
         }

         LIGHTTPD_DEBUG_INFO(("fd(%d) was removed from listening sockets", srv_socket->fd));

         close(srv_socket->fd);
      }

      buffer_free(srv_socket->srv_token);

      srv_socket->fd = -1;

      free(srv_socket);
      srv->srv_sockets.ptr[idx] = NULL;
   }
   else
   {
      ret = -1;
   }

   return ret;
}

/*
 * -1 : error
 *  0 : no match
 *  1 : match
 */
int Lighttpd_look_for_existing_socket(server * srv,
                                      char * ipaddr,
                                      uint16_t port,
                                      uint32_t * idx)
{
   int ret = 0;
   int val = -1;
   server_socket *srv_socket = NULL;
   uint32_t count = 0U;
   int socket_fd = -1;
   uint16_t port_socket = 0U;
   struct sockaddr_storage plain_addr;
   struct sockaddr_in  * address = NULL;
   socklen_t addr_len = (socklen_t)(sizeof(struct sockaddr_storage));
#ifdef HAVE_IPV6
   struct sockaddr_in6  * address6 = NULL;
   char ipaddr_socket[INET6_ADDRSTRLEN] = {0};
#else
   char ipaddr_socket[INET_ADDRSTRLEN] = {0};
#endif

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_look_for_existing_socket");
   LIGHTTPD_DEBUG_PARAMS(("ipaddr : %s",ipaddr));
   LIGHTTPD_DEBUG_PARAMS(("port : %u",port));

   (void)ipaddr;
   (void)srv;

   if(NULL != srv)
   {
      LIGHTTPD_DEBUG_INFO(("srv->srv_sockets.used : %d",srv->srv_sockets.used));
      LIGHTTPD_DEBUG_INFO(("srv->srv_sockets.size : %u",srv->srv_sockets.size));

      count = 0U;
      while((0U < srv->srv_sockets.used) &&
            (count != srv->srv_sockets.size))
      {
         srv_socket = srv->srv_sockets.ptr[count];

         if(NULL != srv_socket)
         {
            socket_fd = srv_socket->fd;

            LIGHTTPD_DEBUG_INFO(("srv_socket->fd : %d",srv_socket->fd));

            /* Get the sockadd_in (sockaddr_in6) */
            (void)memset(&plain_addr,0,sizeof(struct sockaddr_storage));
            val = getsockname(socket_fd,
                              (struct sockaddr *)((void *)(&plain_addr)),
                              &addr_len);
            if(val < 0)
            {
               LIGHTTPD_DEBUG_ERROR(("getsockname failed !! (errno : %d)",errno));
               ret = -1;
               break;
            }
            else
            {
               (void)memset(ipaddr_socket,0,sizeof(ipaddr_socket));

               /* Extract IP and port and format them */
               if(AF_INET == (int)(plain_addr.ss_family))
               {
                  address = (struct sockaddr_in *)((void *)(&plain_addr));
                  port_socket = htons(address->sin_port);
                  (void)inet_ntop(AF_INET,
                                  &address->sin_addr,
                                  ipaddr_socket,
                                  (socklen_t)(sizeof(ipaddr_socket)));
               }
#ifdef HAVE_IPV6
               else if(AF_INET6 == (int)(plain_addr.ss_family))
               {
                  address6 = (struct sockaddr_in6 *)((void *)(&plain_addr));
                  port_socket = htons(address6->sin6_port);
                  (void)inet_ntop(AF_INET6,
                                  &address6->sin6_addr,
                                  ipaddr_socket,
                                  (socklen_t)(sizeof(ipaddr_socket)));
               }
               else
               {
                  /* Misra */
               }
#endif

               LIGHTTPD_DEBUG_INFO(("ipaddr_socket : %s",ipaddr_socket));
               LIGHTTPD_DEBUG_INFO(("port_socket : %u",port_socket));

               if(0 == strcmp(ipaddr_socket,"\0"))
               {
                  LIGHTTPD_DEBUG_ERROR(("inet_ntop failed !! (errno : %d) (count = %d)",errno,count));
                  ret = -1;
                  break;
               }
               else if(port_socket == port)
               {
                  bool should_break = false;
                  ret = Lighttpd_socket_ipaddr_comparison(ipaddr,
                                                          ipaddr_socket,
                                                          plain_addr.ss_family,
                                                          count,
                                                          idx,
                                                          &should_break);
                  if(true == should_break)
                  {
                     break;
                  }
               }
               else
               {
                  ret = 0;
               }
            }
         }

         count++;
      }
   }
   else
   {
      LIGHTTPD_DEBUG_ERROR(("Lighttpd server struct is NULL"));
   }

   return ret;
}

/*
 * !! Each auth module is linked to a pbag !!
 */
int Lighttpd_add_to_dlist_authentication(server * srv,
                                         char * user,
                                         char * passwd,
                                         char * realm)
{
   SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_OK;
   int ret = 0;
   SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
   li_MD5_CTX Md5Ctx;
   unsigned char HA1[HTTPSERVER_HASH_LEN];
   HTTPSERVER_authentication_t * auth_module = NULL;
   size_t l_size = 0U;

   LIGHTTPD_DEBUG_FN_ENTRY("Lighttpd_add_to_dlist_authentication");
   LIGHTTPD_DEBUG_PARAMS(("user : %s, passwd : %s, realm : %s",user,passwd,realm));

   (void)srv;
   (void)user;
   (void)passwd;
   (void)realm;
   (void)l_status;

   if((NULL != user) &&
         (NULL != passwd) &&
         (NULL != realm))
   {
      if(0 != strcmp(user,""))
      {
         if(0 != strcmp(passwd,""))
         {
            if(0 != strcmp(realm,""))
            {
               (void)memset(HA1,0,HTTPSERVER_HASH_LEN);

               /* Generate digest from user,realm and password */
               li_MD5_Init(&Md5Ctx);
               li_MD5_Update(&Md5Ctx, (unsigned char *)user, strlen(user));
               li_MD5_Update(&Md5Ctx, (unsigned char *)":", 1U);
               li_MD5_Update(&Md5Ctx, (unsigned char *)realm, strlen(realm));
               li_MD5_Update(&Md5Ctx, (unsigned char *)":", 1U);
               li_MD5_Update(&Md5Ctx, (unsigned char *)passwd, strlen(passwd));
               li_MD5_Final(HA1, &Md5Ctx);

               /* Create the auth module */
               auth_module = HTTPSERVER_CTX_malloc(sizeof(HTTPSERVER_authentication_t));
               if(NULL == auth_module)
               {
                  LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_CTX_malloc failed"));
                  ret = -1;
               }
               else
               {
                  (void)memset(auth_module,0,sizeof(HTTPSERVER_authentication_t));

                  l_size = strlen(user) + 1U;
                  auth_module->username = HTTPSERVER_CTX_malloc((uint32_t)l_size);
                  if(NULL == auth_module->username)
                  {
                     LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_CTX_malloc failed"));
                     ret = -1;
                  }
                  else
                  {
                     (void)memset(auth_module->username,0,l_size);
                     (void)strncat(auth_module->username,user,strlen(user));
                  }

                  l_size = strlen(realm) + 1U;
                  auth_module->realm = HTTPSERVER_CTX_malloc((uint32_t)l_size);
                  if(NULL == auth_module->realm)
                  {
                     LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_CTX_malloc failed"));
                     ret = -1;
                  }
                  else
                  {
                     (void)memset(auth_module->realm,0,l_size);
                     (void)strncat(auth_module->realm,realm,strlen(realm));
                  }

                  l_size = HTTPSERVER_HASH_LEN;
                  auth_module->digest = HTTPSERVER_CTX_malloc((uint32_t)(l_size));
                  if(NULL == auth_module->digest)
                  {
                     LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_CTX_malloc failed"));
                     ret = -1;
                  }
                  else
                  {
                     (void)memset(auth_module->digest,0,l_size);
                     (void)memcpy(auth_module->digest,HA1,l_size);
                  }

                  lnode = SYSTEMUTIL_DLIST_Find(g_HTTPSERVER_dlist_authentication,
                                                (const void *)auth_module,
                                                (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) SU_DLIST_FindMatchingAuthModule);
                  if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != lnode)
                  {
                     LIGHTTPD_DEBUG_ERROR(("Auth module already exists and should not"));
                     ret = -1;
                     lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
                  }
                  /* Create node */
                  else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_NodeCreate(&lnode,
                                                                                       g_HTTPSERVER_context,
                                                                                       (void *)auth_module))))
                  {
                     LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_DLIST_NodeCreate failed  (status : %#x)",l_status));
                     ret = -1;
                  }
                  /* Add the node to the list */
                  else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Append(g_HTTPSERVER_dlist_authentication,
                                                                                   lnode))))
                  {
                     LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_DLIST_Append failed  (status : %#x)",l_status));
                     ret = -1;
                  }
                  else
                  {
                     /* Misra */
                  }
               }

               /* cleanup */
               if(-1 == ret)
               {
                  if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE != lnode)
                  {
                     /* Remove node if it is in the list */
                     (void)SYSTEMUTIL_DLIST_Remove(g_HTTPSERVER_dlist_authentication,
                                                   lnode);

                     /* Destroy the node */
                     (void)SYSTEMUTIL_DLIST_NodeDestroy(lnode);
                  }

                  if(NULL != auth_module)
                  {
                     /* misra */
                     if(NULL != auth_module->username)
                     {
                        (void)HTTPSERVER_CTX_free(auth_module->username);
                        auth_module->username = NULL;
                     }

                     if(NULL != auth_module->realm)
                     {
                        (void)HTTPSERVER_CTX_free(auth_module->realm);
                        auth_module->realm = NULL;
                     }

                     if(NULL != auth_module->digest)
                     {
                        (void)HTTPSERVER_CTX_free(auth_module->digest);
                        auth_module->digest = NULL;
                     }

                     (void)HTTPSERVER_CTX_free(auth_module);
                     auth_module = NULL;
                  }
               }
#if defined(DEBUG) || defined(RELEASE_DBG)
               (void)SYSTEMUTIL_DLIST_Process(g_HTTPSERVER_dlist_authentication,
                                              g_HTTPSERVER_context,
                                              SU_DLIST_Dump_DigestListContent);
#endif
            }
         }
      }
   }

   return ret;
}

/*
 * !! Each auth module are linked to a pbag !!
 */
int Lighttpd_remove_from_dlist_authentication(server * srv,
                                              char * user,
                                              char * passwd,
                                              char * realm)
{
   SYSTEM_STATUS l_status = SYSTEMUTIL_STATUS_OK;
   int ret = 0;
   SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
   HTTPSERVER_authentication_t auth_module_ref;
   HTTPSERVER_authentication_t * auth_module = NULL;
   li_MD5_CTX Md5Ctx;
   unsigned char HA1[HTTPSERVER_HASH_LEN];
   bool dlist_isEmpty = false;

   LIGHTTPD_DEBUG_FN_ENTRY("Lighttpd_remove_from_dlist_authentication");
   LIGHTTPD_DEBUG_PARAMS(("user : %s, passwd : %s, realm : %s",user,passwd,realm));

   (void)srv;
   (void)passwd;
   (void)l_status;

   if((NULL != user) &&
         (NULL != passwd) &&
         (NULL != realm))
   {

      (void)memset(HA1,0,HTTPSERVER_HASH_LEN);
      /* Generate digest from user,realm and password */
      li_MD5_Init(&Md5Ctx);
      li_MD5_Update(&Md5Ctx, (unsigned char *)user, strlen(user));
      li_MD5_Update(&Md5Ctx, (unsigned char *)":", 1U);
      li_MD5_Update(&Md5Ctx, (unsigned char *)realm, strlen(realm));
      li_MD5_Update(&Md5Ctx, (unsigned char *)":", 1U);
      li_MD5_Update(&Md5Ctx, (unsigned char *)passwd, strlen(passwd));
      li_MD5_Final(HA1, &Md5Ctx);

      /* Create a reference auth module */
      (void)memset(&auth_module_ref,0,sizeof(HTTPSERVER_authentication_t));
      auth_module_ref.username = user;
      auth_module_ref.realm = realm;
      auth_module_ref.digest = HA1;

#if defined(DEBUG) || defined(RELEASE_DBG)
      (void)SYSTEMUTIL_DLIST_Process(g_HTTPSERVER_dlist_authentication,
                                     g_HTTPSERVER_context,
                                     SU_DLIST_Dump_DigestListContent);
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_IsEmpty(g_HTTPSERVER_dlist_authentication,
                                                                   &dlist_isEmpty))))
      {
         LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_DLIST_IsEmpty failed, status : %#x",l_status));
         ret = -1;
      }
      else if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == (lnode = SYSTEMUTIL_DLIST_Find(g_HTTPSERVER_dlist_authentication,
                                                                                    (const void *)&auth_module_ref,
                                                                                    (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) SU_DLIST_FindMatchingAuthModule)))
      {
         LIGHTTPD_DEBUG_ERROR(("Cannot find the auth module "));
         ret = -1;
      }
      /* The auth module has been found, remove it from list */
      else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Remove(g_HTTPSERVER_dlist_authentication,
                                                                       lnode))))
      {
         LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_DLIST_Remove failed  (status : %#x)",l_status));
         ret = -1;
      }
      /* Get node data */
      else if(NULL == (auth_module = SYSTEMUTIL_DLIST_NodeGet(lnode)))
      {
         LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed  (status : %#x)",l_status));
         ret = -1;
      }
      /* Now destroy the node */
      else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_NodeDestroy(lnode))))
      {
         LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_DLIST_NodeDestroy failed  (status : %#x)",l_status));
         ret = -1;
      }
      else
      {
         /* misra */
         if(NULL != auth_module->username)
         {
            (void)HTTPSERVER_CTX_free(auth_module->username);
            auth_module->username = NULL;
         }

         if(NULL != auth_module->realm)
         {
            (void)HTTPSERVER_CTX_free(auth_module->realm);
            auth_module->realm = NULL;
         }

         if(NULL != auth_module->digest)
         {
            (void)HTTPSERVER_CTX_free(auth_module->digest);
            auth_module->digest = NULL;
         }

         (void)HTTPSERVER_CTX_free(auth_module);
         auth_module = NULL;
      }
   }

   return ret;
}

handler_t Lighttpd_Alias_Prepare_Physical_Path(server *srv,
                                               connection *con)
{
   handler_t r = HANDLER_GO_ON;
   char * uri_path = con->uri.path->ptr;
   char * physical_path = NULL;
   buffer * physical_path_buf = con->physical.path;
   HTTPSERVER_Connection_t * httpserver_conn = (HTTPSERVER_Connection_t *)con->httpserver_conn;
   HTTPSERVER_PBag_t * pbag = NULL;
   char * alias = NULL;
   char * path_to_alias = NULL;
   char * ptr = NULL;
   int32_t rc = -1;

   LIGHTTPD_DEBUG_FN_ENTRY("Lighttpd_Alias_Prepare_Physical_Path");

   (void)srv;

   LIGHTTPD_DEBUG_INFO(("uri_path : %s",uri_path));

   /*
    * physical.basedir
    * physical.docroot = physical.basedir + something
    * or physical.docroot = document_root specified in conf.
    * physical.path = physical.docroot + physical.rel_path
    *
    * Only physical.path is important here as it is the true path to the data.
    *
    * Warning : the server tries to creates different paths using the aboves vars,
    * in order to find a valid resource at all costs.
    * For security matters, it is important that it never succeeds.
    * The only path that should be valid is the one defined here, using the alias.
    *
    * To track the use of the above vars, look in response.c
    * in function http_response_prepare().
    *
    */

   /* Look for an alias in the remote client uri */
   if(NULL == pbag)
   {
      rc = Lighttpd_Pbag_Lookup(con,
                                uri_path,
                                LIGHTTPD_PBAG_LOOKUP_TYPE_ALIAS,
                                &pbag);
      if(1 != rc)
      {
         pbag = NULL;
      }
   }

   /* If a valid alias was found in the remote client uri:
    * => append in the physical.path the first part till the alias start.
    * => append in the physical.path the equivalent path of the alias.
    * => append in the physical.path the end of the client uri without the query and fragment part.
    */

   if(NULL != pbag)
   {
      alias = pbag->alias;
      path_to_alias = pbag->path_to_alias;

      if((NULL != alias)
            && (NULL != path_to_alias))
      {
         httpserver_conn->hasAlias = true;

         if(NULL != (ptr = strstr(uri_path,alias)))
         {
            physical_path = HTTPSERVER_CTX_malloc((uint32_t)((uint32_t)(strlen(uri_path)) + (uint32_t)(strlen(path_to_alias)) + 1U));
            (void)memset(physical_path,0,strlen(uri_path) + strlen(path_to_alias) + 1U);
            if(NULL == physical_path)
            {
               LIGHTTPD_DEBUG_ERROR(("HTTPSERVER_CTX_malloc failed "));
            }
            else
            {
               (void)strncat(physical_path,uri_path, ptr - uri_path);
               (void)strncat(physical_path,path_to_alias,strlen(path_to_alias));
               ptr += strlen(alias);
               (void)strncat(physical_path,ptr, strlen(ptr));

               LIGHTTPD_DEBUG_INFO(("physical_path : %s",physical_path));

               (void)buffer_copy_string(physical_path_buf, physical_path);
            }
         }
      }
   }

   if(NULL != physical_path)
   {
      (void)HTTPSERVER_CTX_free(physical_path);
   }

   return r;
}

int32_t SU_DLIST_FindMatchingAuthModule(const void *data,
                                        const void *key)
{
   int32_t ret = -1;
   HTTPSERVER_authentication_t * auth_module_data = (HTTPSERVER_authentication_t *)data;
   HTTPSERVER_authentication_t * auth_module_key = (HTTPSERVER_authentication_t *)key;

   LIGHTTPD_DEBUG_DECLARE("SU_DLIST_FindMatchingAuthModule");

   LIGHTTPD_DEBUG_INFO(("auth_module_data->username : %s",auth_module_data->username));
   LIGHTTPD_DEBUG_INFO(("auth_module_data->realm : %s",auth_module_data->realm));
   LIGHTTPD_DEBUG_INFO(("auth_module_data->digest : %s",auth_module_data->digest));

   LIGHTTPD_DEBUG_INFO(("auth_module_key->username : %s",auth_module_key->username));
   LIGHTTPD_DEBUG_INFO(("auth_module_key->realm : %s",auth_module_key->realm));
   LIGHTTPD_DEBUG_INFO(("auth_module_key->digest : %s",auth_module_key->digest));

   if(!strcmp(auth_module_data->username, auth_module_key->username))
   {
      if(!strcmp(auth_module_data->realm,auth_module_key->realm))
      {
         if(!memcmp(auth_module_data->digest,auth_module_key->digest,HTTPSERVER_HASH_LEN))
         {
            ret = 0;
         }
      }
   }

   return ret;
}

int Lighttpd_find_digest_from_user(server * srv,
                                   char * user,
                                   unsigned char ** digest)
{
   int ret = -2;
   SYSTEMUTIL_DLIST_ListNode_t lnode = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
   HTTPSERVER_authentication_t auth_module_ref;
   HTTPSERVER_authentication_t * auth_module = NULL;

   LIGHTTPD_DEBUG_FN_ENTRY("Lighttpd_find_digest_from_user");
   LIGHTTPD_DEBUG_PARAMS(("user : %s",user));

   (void)srv;

   auth_module_ref.username = user;
   auth_module_ref.realm = NULL;
   auth_module_ref.digest = NULL;

   lnode = SYSTEMUTIL_DLIST_Find(g_HTTPSERVER_dlist_authentication,
                                 (const void *)&auth_module_ref,
                                 (SYSTEMUTIL_DLIST_NodeDataMatchKeyFunc_t) SU_DLIST_FindUSer);
   if(SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE == lnode)
   {
      LIGHTTPD_DEBUG_INFO(("No matching entry found"));
      ret = 0;
   }
   else if(NULL == (auth_module = SYSTEMUTIL_DLIST_NodeGet(lnode)))
   {
      LIGHTTPD_DEBUG_ERROR(("SYSTEMUTIL_DLIST_NodeGet failed"));
      ret = -1;
   }
   else
   {
      *digest = auth_module->digest;
      ret = 1;

#if defined(DEBUG) || defined(RELEASE_DBG)
      if(NULL != *digest)
      {
         LIGHTTPD_DEBUG_INFO(("digest : %s",*digest));
      }
#endif
   }

#if defined(DEBUG) || defined(RELEASE_DBG)
   (void)SYSTEMUTIL_DLIST_Process(g_HTTPSERVER_dlist_authentication,
                                  g_HTTPSERVER_context,
                                  SU_DLIST_Dump_DigestListContent);
#endif

   return ret;
}

int32_t SU_DLIST_FindUSer(const void *data,
                          const void *key)
{
   int32_t ret = -1;
   HTTPSERVER_authentication_t * auth_module_data = (HTTPSERVER_authentication_t *)data;
   HTTPSERVER_authentication_t * auth_module_key = (HTTPSERVER_authentication_t *)key;

   if(!strcmp(auth_module_data->username, auth_module_key->username))
   {
      ret = 0;
   }

   return ret;
}

int Lighttpd_ITC_queue_handler_register(server *srv)
{
   int l_read_fd = -1;

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_ITC_queue_handler_register");

   (void)srv;

   (void)SYSTEMITC_API_GetFileDescriptor(&g_httpserver_itc_event_qhandle,
                                         &l_read_fd);

   (void)fdevent_register(srv->ev,
                          l_read_fd,
                          Lighttpd_ITC_Event_Handler,
                          NULL);

   (void)fdevent_event_set(srv->ev,
                           &(g_httpserver_srv->itc_queue_fde_ndx),
                           l_read_fd,
                           LINT_ERRORS_ONLY  /*  Macro is open source code */
                           FDEVENT_IN);
   LINT_RESTORE

   LIGHTTPD_DEBUG_INFO(("fd(%d) was added as ITC queue read fifo", l_read_fd));

   return 0;
}

int Lighttpd_ITC_queue_handler_unregister(server *srv)
{
   int l_read_fd = -1;

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_ITC_queue_handler_unregister");

   (void)srv;

   (void)SYSTEMITC_API_GetFileDescriptor(&g_httpserver_itc_event_qhandle,
                                         &l_read_fd);

   if (-1 != g_httpserver_srv->itc_queue_fde_ndx)
   {
      (void)fdevent_event_del(srv->ev,
                              &(g_httpserver_srv->itc_queue_fde_ndx),
                              l_read_fd);

      (void)fdevent_unregister(srv->ev,
                               l_read_fd);
   }

   LIGHTTPD_DEBUG_INFO(("fd(%d) was removed (ITC queue read fifo)", l_read_fd));

   return 0;
}


void Lighttpd_Connection_Leave_When_CB(server *srv,
                                       connection *con,
                                       int * done)
{
   HTTPSERVER_Connection_t * httpserver_conn = (HTTPSERVER_Connection_t *)con->httpserver_conn;

   LIGHTTPD_DEBUG_FN_ENTRY("Lighttpd_Connection_Leave_When_CB");

   (void)srv;
   (void)con;

   if(true == httpserver_conn->hasCb)
   {
      *done = 1;
   }
}

void Lighttpd_Prepare_Authentication(server *srv,
                                     connection *con,
                                     HTTPSERVER_PBag_t ** pbag)
{
   HTTPSERVER_PBag_t * pbag_int = NULL;
   HTTPSERVER_Connection_t * httpserver_conn = (HTTPSERVER_Connection_t *)con->httpserver_conn;
   int32_t rc = -1;
   char * uri = con->uri.path->ptr;

   LIGHTTPD_DEBUG_FN_ENTRY("Lighttpd_Prepare_Authentication");

   (void)srv;

   /* Look for authentication */
   rc = Lighttpd_Pbag_Lookup(con,
                             uri,
                             LIGHTTPD_PBAG_LOOKUP_TYPE_AUTH,
                             &pbag_int);
   if(1 == rc)
   {
      httpserver_conn->isAuthNeeded = true;
   }

   *pbag = pbag_int;
}

#if defined(DEBUG) || defined(RELEASE_DBG)
void SU_DLIST_Dump_DigestListContent(SYSTEMUTIL_DLIST_List_t list,
                                     SYSTEMUTIL_DLIST_ListNode_t lnode,
                                     void *context)
{
   HTTPSERVER_authentication_t * auth_module = NULL;

   LIGHTTPD_DEBUG_FN_ENTRY("SU_DLIST_Dump_DigestListContent");

   (void)list;
   (void)lnode;
   (void)context;

   if(NULL != lnode)
   {
      auth_module = SYSTEMUTIL_DLIST_NodeGet(lnode);
      if(NULL != auth_module)
      {
         LIGHTTPD_DEBUG_INFO(("auth_module->username (%p)",auth_module->username));
         if(NULL != auth_module->username)
         {
            LIGHTTPD_DEBUG_INFO(("auth_module->username : %s",auth_module->username));
         }

         if(NULL != auth_module->realm)
         {
            LIGHTTPD_DEBUG_INFO(("auth_module->realm : %s",auth_module->realm));
         }

         if(NULL != auth_module->digest)
         {
            LIGHTTPD_DEBUG_INFO(("auth_module->digest : %s",auth_module->digest));
         }
      }
   }
}
#endif

int Lighttpd_Custom_chunkqueue_append_buffer(chunkqueue *cq,
                                             const uint8_t * write_buffer,
                                             uint32_t write_buffer_len)
{
   chunk *c = NULL;

   if((0U == write_buffer_len) ||
         (NULL == write_buffer))
   {
      return 0;
   }

/* For fixing Warning Type - [-Wpointer-sign] */
#ifdef ENABLE_LP64_SUPPORT
   chunkqueue_append_mem(cq, (const char *) write_buffer, write_buffer_len);
#else
   chunkqueue_append_mem(cq, write_buffer, write_buffer_len);
#endif

   return 0;
}

data_unset *Lighttpd_Custom_array_get_element_name_by_id(array *a,
                                                         int ndx)
{
   (void)a;

   if((ndx < (int)(a->used))
         && ((data_unset *)NULL != a->data[ndx]))
   {
      LINT_ERRORS_ONLY  /* Open source code */
      return (data_unset *)(a->data[ndx]->key);
      LINT_RESTORE
   }
   else
   {
      return NULL;
   }
}

int Lighttpd_Proxy_Check_Condition(server *srv, connection *con)
{
   int val = -1;
   int socket_fd = -1;
   int condition_state = 0;
   struct sockaddr_storage plain_addr;
   uint16_t port_int = 0U;
   struct sockaddr_in  * address = NULL;
   socklen_t addr_len = (socklen_t)(sizeof(struct sockaddr_storage));
#ifdef HAVE_IPV6
   struct sockaddr_in6  * address6 = NULL;
   char ipaddr_int[INET6_ADDRSTRLEN] = {0};
#else
   char ipaddr_int[INET_ADDRSTRLEN] = {0};
#endif
   char host_ipv6_addr[INET6_ADDRSTRLEN] = "";
   char host_ipv4_addr[INET_ADDRSTRLEN] = "";
   char host_ip_addr[INET6_ADDRSTRLEN]= "";
   struct in6_addr * dst_v6 = NULL;
   struct in_addr * dst_v4 = NULL;
   int ip_len = 0;
   int host_len = 0;
   buffer *host = NULL;
   char *colon, *close_bracket;


   LIGHTTPD_DEBUG_DECLARE("Lighttpd_Proxy_Check_Condition");

   /*
    * Get LAN Gateway IP address
    */
   LIGHTTPD_DEBUG_INFO(("con->fd : %d",con->fd));
   socket_fd = con->fd;

   /* Get the sockadd_in (sockaddr_in6) */
   (void)memset(&plain_addr,0,sizeof(struct sockaddr_storage));
   val = getsockname(socket_fd,
                     (struct sockaddr *)((void *)(&plain_addr)),
                     &addr_len);

   if(val < 0)
   {
      LIGHTTPD_DEBUG_ERROR(("getsockname failed !! (errno : %d)",errno));
      return 0;
   }
   else
   {
      if(AF_INET == (int)(plain_addr.ss_family))
      {
         address = (struct sockaddr_in *)((void *)(&plain_addr));
         port_int = htons(address->sin_port);
         (void)inet_ntop(AF_INET,
                         &address->sin_addr,
                         ipaddr_int,
                         (socklen_t)(sizeof(ipaddr_int)));
      }
#ifdef HAVE_IPV6
      else if(AF_INET6 == (int)(plain_addr.ss_family))
      {
         address6 = (struct sockaddr_in6 *)((void *)(&plain_addr));
         port_int = htons(address6->sin6_port);
         (void)inet_ntop(AF_INET6,
                         &address6->sin6_addr,
                         ipaddr_int,
                         (socklen_t)(sizeof(ipaddr_int)));
      }
      else
      {
      /* Misra */
      }
#endif

      LIGHTTPD_DEBUG_INFO(("Gateway ip:port = %s:%d",ipaddr_int, port_int));
   }

   //LIGHTTPD_DEBUG_INFO(("Request = %s", con->request.request->ptr));


   /* Check if host IP address is a valid literal IP address  */


   host = con->request.http_host;

   LIGHTTPD_DEBUG_INFO(("Host = %s", host->ptr));

   /* no Host: */
   if (!host || host->used == 0)
   {
	   LIGHTTPD_DEBUG_ERROR(("Host IP address is NULL"));
	   return 0;
   }

   host_len = host->used - 1;

   /* IPv6 address */
   if (host->ptr[0] == '[')
   {
      /* find close bracket */
      if (NULL != (close_bracket = NDS_HTTPSERVER_memchr(host->ptr, ']', host_len)))
      {
	      ip_len = close_bracket - host->ptr -1;
      }
      /* close bracket not found */
      else
      {
    	  LIGHTTPD_DEBUG_ERROR(("Invalid IPv6 IP address : close bracket missing"));
    	  return 0;
      }
      strncpy(host_ipv6_addr, host->ptr+1, ip_len);
      host_ipv6_addr[ip_len]= '\0';

      dst_v6 = HTTPSERVER_CTX_malloc(sizeof(struct in6_addr));
      if ( 0 >= inet_pton(AF_INET6, host_ipv6_addr, dst_v6) )
      {
	      LIGHTTPD_DEBUG_ERROR(("Invalid IPv6 IP address !"));
	      HTTPSERVER_CTX_free(dst_v6);
	      return 0;
      }
      HTTPSERVER_CTX_free(dst_v6);
      strncpy(host_ip_addr, host_ipv6_addr, strlen(host_ipv6_addr));
   }
   /* IPv4 address*/
   else
   {
      /* host with port number: XX.XX.XX.XX:port */
      if (NULL != (colon = NDS_HTTPSERVER_memchr(host->ptr, ':', host_len)))
      {
	      ip_len = colon - host->ptr;
      }
      /* host without port number: XX.XX.XX.XX */
      else
      {
          ip_len = host_len;
      }
      strncpy(host_ipv4_addr, host->ptr, ip_len);
      host_ipv4_addr[ip_len]= '\0';

      dst_v4 = HTTPSERVER_CTX_malloc(sizeof(struct in_addr));
      if ( 0 >= inet_pton(AF_INET, host_ipv4_addr, dst_v4) )
      {
	      LIGHTTPD_DEBUG_ERROR(("Invalid IPv4 IP address !"));
	      HTTPSERVER_CTX_free(dst_v4);
	      return 0;
      }
      HTTPSERVER_CTX_free(dst_v4);
      strncpy(host_ip_addr, host_ipv4_addr, strlen(host_ipv4_addr));
   }


   LIGHTTPD_DEBUG_INFO(("host : %s , ip_len = %d , valid host_ip_addr = %s",host->ptr, ip_len, host_ip_addr));


   /*
    * Check: $HTTP["host"] != "gateway_ip_address" { }
    */
   if( strstr(host_ip_addr/*con->request.http_host->ptr*/, ipaddr_int) == NULL )
   {
 	 LIGHTTPD_DEBUG_INFO(("Host IP address (%s) != Gateway IP address (%s)", host_ip_addr, ipaddr_int));
      condition_state =  1;
   }


   return condition_state;
}

/**************************** static functions *************************/
static void Lighttpd_prepare_socket_creation(char * ipaddr_src,
                                             char * ipaddr_dst,
                                             size_t ipaddr_dst_len)
{
   /* Determine the type of ip address : v4, v6 , v6 mapped v4 */
   if(NULL != strchr((const char *)ipaddr_src, (int)':'))
   {
      /* This is an ipv6 mapped v4 address */
      if(false == g_httpserver_config.hasV6)
      {
         /* This is an ipv6 address : is it v6 mapped v4 */
         if(NULL != strstr((const char *)ipaddr_src, "::ffff:"))
         {
            /* Extract the v4 address */
            char * ptr = ipaddr_src;
            ptr += strlen("::ffff:");
            (void)snprintf(ipaddr_dst,ipaddr_dst_len,"%s",ptr);
         }
         else if((0 == strcmp(ipaddr_src,"::"))
               || (0 == strcmp(ipaddr_src,"::ffff:0.0.0.0")))
         {
            (void)snprintf(ipaddr_dst,ipaddr_dst_len,"0.0.0.0");
         }
         else if((0 == strcmp(ipaddr_src,"::1"))
               || (NULL != strstr(ipaddr_src,"::ffff:127.")))
         {
            (void)snprintf(ipaddr_dst,ipaddr_dst_len,"127.0.0.1");
         }
         else
         {
            (void)snprintf(ipaddr_dst,ipaddr_dst_len,"%s",ipaddr_src);
         }
      }
      else
      {
         (void)snprintf(ipaddr_dst,ipaddr_dst_len,"%s",ipaddr_src);
      }
   }
   else if(NULL != strchr((const char *)ipaddr_src, (int)'.'))
   {
      /* This is an ipv4 address */
      if(true == g_httpserver_config.hasV6)
      {
         /* Create a v6 address mapped v4 */
         if(0 == strcmp(ipaddr_src,"0.0.0.0"))
         {
            (void)snprintf(ipaddr_dst,ipaddr_dst_len,"::");
         }
         else
         {
            (void)snprintf(ipaddr_dst,ipaddr_dst_len,"::ffff:%s",ipaddr_src);
         }
      }
      else
      {
         (void)snprintf(ipaddr_dst,ipaddr_dst_len,"%s",ipaddr_src);
      }
   }
   else
   {
      /* error : malformatted ip address */
   }
}

LINT_ERRORS_ONLY
static int Lighttpd_socket_ipaddr_comparison(char * ipaddr_key,
                                             char * ipaddr_socket,
                                             sa_family_t family_socket,
                                             uint32_t count,
                                             uint32_t * idx,
                                             bool * should_break)
{
   int ret = 0;

   LIGHTTPD_DEBUG_DECLARE("Lighttpd_socket_ipaddr_comparison");

   (void)ipaddr_key;
   (void)ipaddr_socket;

#ifdef HAVE_IPV6
   if(AF_INET6 == (int)(family_socket))
   {
      /* First look for conflicts */
      if(
            (
                  (0 == strcmp(ipaddr_socket,"::"))
                  || (0 == strcmp(ipaddr_socket,"::ffff:0.0.0.0"))
            )
            && (0 != strcmp(ipaddr_key,"::"))
            && (0 != strcmp(ipaddr_key,"0.0.0.0"))
            && (0 != strcmp(ipaddr_key,"::ffff:0.0.0.0"))
      )
      {
         LIGHTTPD_DEBUG_ERROR(("Conflict with existing socket : %s and %s",ipaddr_socket,ipaddr_key));
         ret = -1;
         *should_break = true;
      }
      else if(
            (
                  (0 == strcmp(ipaddr_key,"::"))
                  || (0 == strcmp(ipaddr_key,"::ffff:0.0.0.0"))
                  || (0 == strcmp(ipaddr_key,"0.0.0.0"))
            )
            && (0 != strcmp(ipaddr_socket,"::"))
            && (0 != strcmp(ipaddr_socket,"::ffff:0.0.0.0"))
      )
      {
         LIGHTTPD_DEBUG_ERROR(("Conflict with existing socket : %s and %s",ipaddr_socket,ipaddr_key));
         ret = -1;
         *should_break = true;
      }
      /* Then look for match */
      else if(0 == strcmp(ipaddr_socket,ipaddr_key))
      {
         /* exact match ? */
         LIGHTTPD_DEBUG_INFO(("Listening socket exists : %s match %s",ipaddr_socket,ipaddr_key));
         *idx = count;
         ret = 1;
         *should_break = true;
      }
      else if(0 == strcmp((char *)(ipaddr_socket + strlen("::ffff:")),ipaddr_key))
      {
         /* v4 and v6 mapped v4 match */
         LIGHTTPD_DEBUG_INFO(("Listening socket exists : %s match %s",ipaddr_socket,ipaddr_key));
         *idx = count;
         ret = 1;
         *should_break = true;
      }
      else if(
            (
                  (0 == strcmp(ipaddr_socket,"::"))
                  || (0 == strcmp(ipaddr_socket,"::ffff:0.0.0.0"))
            )
            &&
            (
                  (0 == strcmp(ipaddr_key,"::"))
                  || (0 == strcmp(ipaddr_key,"::ffff:0.0.0.0"))
                  || (0 == strcmp(ipaddr_key,"0.0.0.0"))
            )
      )
      {
         /* Match with :: , ::ffff:0.0.0.0 , 0.0.0.0 */
         LIGHTTPD_DEBUG_INFO(("Listening socket exists : %s match %s",ipaddr_socket,ipaddr_key));
         *idx = count;
         ret = 1;
         *should_break = true;
      }
      else if(
            (
                  (0 == strcmp(ipaddr_socket,"::1"))
                  || (NULL != strstr(ipaddr_socket,"::ffff:127."))
            )
            &&
            (
                  (0 == strcmp(ipaddr_key,"::1"))
                  || (NULL != strstr(ipaddr_key,"::ffff:127."))
                  || (0 == strncmp(ipaddr_key,"127.",strlen("127.")))
            )
      )
      {
         /* Match with  ::ffff:127.x.x.x , 127.x.x.x*/
         LIGHTTPD_DEBUG_INFO(("Listening socket exists : %s match %s",ipaddr_socket,ipaddr_key));
         *idx = count;
         ret = 1;
         *should_break = true;
      }
      else
      {
         /* no conflict, no match */
         ret = 0;
      }
   }
   else
#endif
      if(AF_INET == (int)(family_socket))
      {
         /* First look for conflicts */
         if(
               (
                     (0 == strcmp(ipaddr_socket,"0.0.0.0"))
               )
               && (0 != strcmp(ipaddr_key,"0.0.0.0"))
               && (0 != strcmp(ipaddr_key,"::"))
               && (0 != strcmp(ipaddr_key,"::ffff:0.0.0.0"))
         )
         {
            LIGHTTPD_DEBUG_ERROR(("Conflict with existing socket : %s and %s",ipaddr_socket,ipaddr_key));
            ret = -1;
            *should_break = true;
         }
         else if(
               (
                     (0 == strcmp(ipaddr_key,"0.0.0.0"))
                     || (0 == strcmp(ipaddr_key,"::"))
                     || (0 == strcmp(ipaddr_key,"::ffff:0.0.0.0"))
               )
               && (0 != strcmp(ipaddr_socket,"0.0.0.0"))
         )
         {
            LIGHTTPD_DEBUG_ERROR(("Conflict with existing socket : %s and %s",ipaddr_socket,ipaddr_key));
            ret = -1;
            *should_break = true;
         }
         /* Then look for match */
         else if(0 == strcmp(ipaddr_socket,ipaddr_key))
         {
            /* exact match ? */
            LIGHTTPD_DEBUG_INFO(("Listening socket exists : %s match %s",ipaddr_socket,ipaddr_key));
            *idx = count;
            ret = 1;
            *should_break = true;
         }
         else if(
               (
                     (0 == strcmp(ipaddr_socket,"0.0.0.0"))
               )
               &&
               (
                     (0 == strcmp(ipaddr_key,"0.0.0.0"))
                     || (0 == strcmp(ipaddr_key,"::"))
                     || (0 == strcmp(ipaddr_key,"::ffff:0.0.0.0"))
               )
         )
         {
            /* Match with 0.0.0.0*/
            LIGHTTPD_DEBUG_INFO(("Listening socket exists : %s match %s",ipaddr_socket,ipaddr_key));
            *idx = count;
            ret = 1;
            *should_break = true;
         }
         else if(
               (
                     (0 == strncmp(ipaddr_socket,"127.",strlen("127.")))
               )
               &&
               (
                     (0 == strncmp(ipaddr_key,"127.",strlen("127.")))
                     || (NULL != strstr(ipaddr_key,"::ffff:127."))
                     || (0 == strcmp(ipaddr_key,"::1"))
               )
         )
         {
            /* Match with 127.x.x.x */
            LIGHTTPD_DEBUG_INFO(("Listening socket exists : %s match %s",ipaddr_socket,ipaddr_key));
            *idx = count;
            ret = 1;
            *should_break = true;
         }
         else
         {
            /* no conflict, no match */
            ret = 0;
         }
      }
      else
      {
         /* error */
         LIGHTTPD_DEBUG_ERROR(("Family is not supported (different from AF_INET and AF_INET6"));
         ret = -1;
         *should_break = true;
      }

   return ret;
}
LINT_RESTORE

