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
 
#include <string.h>
#include <system_common.h>
#include <systemutil_ctx.h>
#include <systemutil_thread.h>
#include <systemutil_handle.h>
#include <systemutil_dlist.h>
#include <systemutil_hash_md5.h>
#include <diag_log.h>
#include <systemconfig.h>
#include <systemtime.h>
#include <memman_api.h>
#include <systemitc_api.h>

#include <httpserver_api.h>
#include <httpserver_int.h>
#include <httpserver_lighttpd.h>

/* Strings found in the config file */
static const char MEMORY_CONFIGURATION[]   = "MEMORY_CONFIGURATION";
static const char POOL_FLAGS[] = "POOL_FLAGS";
static const char POOL_NAME[]  = "POOL_NAME";
static const char POOL_SIZE[]  = "POOL_SIZE";

/************************************* Global variables ***********************************/
HTTPSERVER_Config_t g_httpserver_config;
HTTPSERVER_Server_t * g_httpserver_srv = NULL;
MEMMAN_API_MemoryPoolHandle * g_HTTPSERVER_mem_pool = NULL;
SYSTEMUTIL_CTX_Context g_HTTPSERVER_context;
SYSTEMUTIL_THR_Thread_t g_httpserver_main_thread;
DIAG_LOG_uiSegmentId_t g_HTTPSERVER_diag_seg = DIAG_LOG_INVALID_SEGMENTID;
DIAG_LOG_uiSegmentId_t g_LIGHTTPD_diag_seg = DIAG_LOG_INVALID_SEGMENTID;
SYSTEMUTIL_DLIST_List_t g_HTTPSERVER_dlist_pbag = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
SYSTEMITC_API_QUEUE g_httpserver_itc_event_qhandle;
SYSTEMUTIL_DLIST_List_t g_HTTPSERVER_dlist_authentication;
sem_t g_httpserver_init_sem;
/**/

/******************************************** Externs **************************************/
extern int graceful_shutdown;
extern void main_thread_routine(void);
extern server g_lighttpd_srv;
extern int network_server_add_server_socket(server * srv,
                                            char * ipaddr,
                                            uint16_t port,
                                            bool isSSL);
/**/

/************************************Defines and vars *********************************/
/* http status code array */
#define NUM_HTTP_STATUS_CODE     54
static int32_t http_code[NUM_HTTP_STATUS_CODE] = {100,101,102,
      200,201,202,203,204,205,206,207,210,
      300,301,302,303,304,305,307,310,
      400,401,402,403,404,405,406,407,408,409,410,411,412,413,414,415,416,417,418,422,423,424,425,426,449,450,
      500,501,502,503,504,505,507,509};
/**/

#define HTTPSERVER_MAX_SECTION_LENGTH 48U

/* Local functions */
static SYSTEM_STATUS HTTPSERVER_SystemConfigWrapper_GetBooleanValue(
        SYSTEMCONFIG_HANDLE config_handle,
        const char *process_name,
        const char *section,
        const char *entry,
        bool *value);

static SYSTEM_STATUS HTTPSERVER_SystemConfigWrapper_GetIntegerValue(
        SYSTEMCONFIG_HANDLE config_handle,
        const char *process_name,
        const char *section,
        const char *entry,
        uint32_t *value);

static SYSTEM_STATUS HTTPSERVER_SystemConfigWrapper_GetStringValue(
        SYSTEMCONFIG_HANDLE config_handle,
        const char *process_name,
        const char *section,
        const char *entry,
        uint32_t *buf_len,
        char *buf);

/* Implementation */

static SYSTEM_STATUS HTTPSERVER_SystemConfigWrapper_GetStringValue(
        SYSTEMCONFIG_HANDLE config_handle,
        const char *process_name,
        const char *section,
        const char *entry,
        uint32_t *buf_len,
        char *buf)
{
   SYSTEM_STATUS l_status = SYSTEMCONFIG_STATUS_NOT_OK;
   char section_name[HTTPSERVER_MAX_SECTION_LENGTH];

   /* Prepare the section name with the name of the process attached */
   if (process_name[0U] != '\0')
   {
      (void) snprintf(section_name, HTTPSERVER_MAX_SECTION_LENGTH, "%s_%s", section, process_name);
      l_status = SYSTEMCONFIG_GetStringValue(config_handle, section_name, entry, buf_len, buf);
   }

   /* If the section+process_name was not found we try to read the section without process name */
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      l_status = SYSTEMCONFIG_GetStringValue(config_handle, section, entry, buf_len, buf);
   }

   return l_status;
}

SYSTEM_STATUS HTTPSERVER_SystemConfigWrapper_GetIntegerValue(
        SYSTEMCONFIG_HANDLE config_handle,
        const char *process_name,
        const char *section,
        const char *entry,
        uint32_t *value)
{
   SYSTEM_STATUS l_status = SYSTEMCONFIG_STATUS_NOT_OK;
   char section_name[HTTPSERVER_MAX_SECTION_LENGTH];

   /* Prepare the section name with the name of the process attached */
   if (process_name[0U] != '\0')
   {
      (void) snprintf(section_name, HTTPSERVER_MAX_SECTION_LENGTH, "%s_%s", section, process_name);
      l_status = SYSTEMCONFIG_GetIntegerValue(config_handle, section_name, entry, value);
   }

   /* If the section+process_name was not found we try to read the section without process name */
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      l_status = SYSTEMCONFIG_GetIntegerValue(config_handle, section, entry, value);
   }

   return l_status;
}

SYSTEM_STATUS HTTPSERVER_SystemConfigWrapper_GetBooleanValue(
        SYSTEMCONFIG_HANDLE config_handle,
        const char *process_name,
        const char *section,
        const char *entry,
        bool *value)
{
   SYSTEM_STATUS l_status = SYSTEMCONFIG_STATUS_NOT_OK;
   char section_name[HTTPSERVER_MAX_SECTION_LENGTH];

   /* Prepare the section name with the name of the process attached */
   if (process_name[0U] != '\0')
   {
      (void) snprintf(section_name, HTTPSERVER_MAX_SECTION_LENGTH, "%s_%s", section, process_name);
      l_status = SYSTEMCONFIG_GetBooleanValue(config_handle, section_name, entry, value);
   }

   /* If the section+process_name was not found we try to read the section without process name */
   if(!SYSTEM_STATUS_IS_OK(l_status))
   {
      l_status = SYSTEMCONFIG_GetBooleanValue(config_handle, section, entry, value);
   }

   return l_status;
}
/*********************************static function declaration***************************/
static void HTTPSERVER_IpAddrComparisonSequence(HTTPSERVER_PBag_t * pbag_data,
                                                HTTPSERVER_PBag_t * pbag_key,
                                                bool              * f_continue);

/*****************************************Functions implementation **************************/
SYSTEM_STATUS HTTPSERVER_Read_Config(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
   SYSTEMCONFIG_HANDLE config_handle = SYSTEMCONFIG_HANDLE_INVALID;
   SYSTEMCONFIG_HANDLE config_handle2 = SYSTEMCONFIG_HANDLE_INVALID;
   uint32_t buffer_len = MEMMAN_API_MAX_POOL_NAME_LEN;
   char process_name[SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN];
   uint32_t process_name_size = SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Read_Config");

   (void)l_status;

   /* Initialize process_name */
   process_name[0U] = '\0';

   (void)memset(&g_httpserver_config, 0, sizeof(g_httpserver_config));

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_OpenFile(HTTPSERVER_COMPONENT_CONFIG_FILE_NAME,
                                                             &config_handle))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMCONFIG_OpenFile failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }
   /* Read the process name to use it in the systemconfig wrappers */
   else if (!SYSTEM_STATUS_IS_OK(l_status = SYSTEMUTIL_THR_GetProcessName(process_name, &process_name_size)))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_GetProcessName failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }
   else
   {
      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "SYSTEMUTIL_THREAD",
                                                                       "HTTPSERVER_PRIO",
                                                                       &g_httpserver_config.thread_priority))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "SYSTEMUTIL_THREAD",
                                                                       "HTTPSERVER_STACKSIZE",
                                                                       &g_httpserver_config.thread_stacksize))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                                         MEMORY_CONFIGURATION,
                                                                                         POOL_FLAGS,
                                                                          &g_httpserver_config.memory_pool_flags))))
         {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
         }

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                                         MEMORY_CONFIGURATION,
                                                                                         POOL_SIZE,
                                                                          &g_httpserver_config.memory_pool_size))))
         {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
         }

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetStringValue(config_handle,
                                                                                        process_name,
                                                                                        MEMORY_CONFIGURATION,
                                                                                        POOL_NAME,
                                                                         &buffer_len,
                                                                         g_httpserver_config.memory_pool_name))))
         {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetStringValue failed, status : %#x",l_status));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
         }

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "HTTPSERVER",
                                                                       "DLIST_MAX_COUNT",
                                                                       &g_httpserver_config.dlist_maxcount))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
          HTTPSERVER_DIAG_LOG_INFO(("DLIST_MAX_COUNT : %u",g_httpserver_config.dlist_maxcount));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "HTTPSERVER",
                                                                       "PBAG_REG_MAX_COUNT",
                                                                       &g_httpserver_config.pbag_registered_maxcount))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
          HTTPSERVER_DIAG_LOG_INFO(("PBAG_REG_MAX_COUNT : %u",g_httpserver_config.pbag_registered_maxcount));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_CloseFile(config_handle))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMCONFIG_CloseFile failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
   }

   /* Read systemcommon.cfg to get ipv6 key */
   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_OpenFile(HTTPSERVER_SYSTEMCOMMON_COMPONENT_CONFIG_FILE_NAME,
                                                             &config_handle2))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMCONFIG_OpenFile failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }
   else
   {
      if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_GetBooleanValue(config_handle2,
                                                                       "IPV6",
                                                                       "is_ipv6_allowed",
                                                                       &g_httpserver_config.hasV6))))
      {
         HTTPSERVER_DIAG_LOG_WARN(("Cannot get IPv6 configuration from SYSTEMCOMMON, defaulting to false"));
         g_httpserver_config.hasV6 = false;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("HAS IPV6 : %d",g_httpserver_config.hasV6));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_CloseFile(config_handle2))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMCONFIG_CloseFile failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_ReadLighttpdConfig()
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
   SYSTEMCONFIG_HANDLE config_handle;
   uint32_t buffer_len = HTTPSERVER_CONFIG_MAX_STRING_SIZE;
   char process_name[SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN];
   uint32_t process_name_size = SYSTEMUTIL_THR_MAX_PROCESS_NAME_LEN;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_ReadLighttpdConfig");

   (void)l_status;

   /* Initialize process_name */
   process_name[0U] = '\0';

   g_httpserver_config.file_ext_mapping.EntriesNumber = 0U;
   g_httpserver_config.file_ext_mapping.FileExtensions = NULL;
   g_httpserver_config.file_ext_mapping.FileTypeInfos = NULL;

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_OpenFile(HTTPSERVER_COMPONENT_CONFIG_FILE_NAME,
                                                             &config_handle))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMCONFIG_OpenFile failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }
   /* Read the process name to use it in the systemconfig wrappers */
   else if (!SYSTEM_STATUS_IS_OK(l_status = SYSTEMUTIL_THR_GetProcessName(process_name, &process_name_size)))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_GetProcessName failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }
   else
   {

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetStringValue(config_handle,
                                                                                        process_name,
                                                                      "LIGHTTPD",
                                                                      "SERVER_DOCROOT_VALUE",
                                                                      &buffer_len,
                                                                      g_httpserver_config.server_docroot))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetStringValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("SERVER_DOCROOT_VALUE : %s",g_httpserver_config.server_docroot));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "LIGHTTPD",
                                                                       "NB_CONNS_STEP",
                                                                       (uint32_t *)&g_httpserver_config.nb_conns_step))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("NB_CONNS_STEP : %u",g_httpserver_config.nb_conns_step));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "LIGHTTPD",
                                                                       "MAX_CONNS",
                                                                       (uint32_t *)&g_httpserver_config.max_conns))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MAX_CONNS : %u",g_httpserver_config.max_conns));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "LIGHTTPD",
                                                                       "MAX_FDS",
                                                                       (uint32_t *)&g_httpserver_config.max_fds))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MAX_FDS : %u",g_httpserver_config.max_fds));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "LIGHTTPD",
                                                                       "MAX_KEEPALIVE_REQ",
                                                                       (uint32_t *)&g_httpserver_config.max_keep_alive_requests))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MAX_KEEPALIVE_REQ : %u",g_httpserver_config.max_keep_alive_requests));
      }
#endif

      buffer_len = HTTPSERVER_CONFIG_MAX_STRING_SIZE;
      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetStringValue(config_handle,
                                                                                        process_name,
                                                                      "LIGHTTPD",
                                                                      "SSL_PEMFILE",
                                                                      &buffer_len,
                                                                      g_httpserver_config.ssl_pemfile))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetStringValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("SSL_PEMFILE : %s",g_httpserver_config.ssl_pemfile));
      }
#endif

      buffer_len = HTTPSERVER_CONFIG_MAX_STRING_SIZE;
      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetStringValue(config_handle,
                                                                                        process_name,
                                                                      "LIGHTTPD",
                                                                      "SSL_CIPHER_LIST",
                                                                      &buffer_len,
                                                                      g_httpserver_config.ssl_cipherlist))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetStringValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("SSL_CIPHER_LIST : %s",g_httpserver_config.ssl_cipherlist));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "LIGHTTPD",
                                                                       "MAX_READ_IDLE",
                                                                       (uint32_t *)&g_httpserver_config.max_read_idle))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MAX_READ_IDLE : %u",g_httpserver_config.max_read_idle));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "LIGHTTPD",
                                                                       "MAX_WRITE_IDLE",
                                                                       (uint32_t *)&g_httpserver_config.max_write_idle))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MAX_WRITE_IDLE : %u",g_httpserver_config.max_write_idle));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "LIGHTTPD",
                                                                       "MAX_KEEPALIVE_IDLE",
                                                                       (uint32_t *)&g_httpserver_config.max_keep_alive_idle))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MAX_KEEPALIVE_IDLE : %u",g_httpserver_config.max_keep_alive_idle));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "LIGHTTPD",
                                                                       "MAX_REQUEST_SIZE",
                                                                       (uint32_t *)&g_httpserver_config.max_request_size))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MAX_REQUEST_SIZE : %u",g_httpserver_config.max_request_size));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                       process_name,
                                                                       "LIGHTTPD",
                                                                       "MAX_CONTENT_LENGTH",
                                                                       (uint32_t *)&g_httpserver_config.max_content_length))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MAX_CONTENT_LENGTH : %u",g_httpserver_config.max_content_length));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((HTTPSERVER_SystemConfigWrapper_GetBooleanValue(config_handle,
                                                                              process_name,
    		                           "LIGHTTPD",
    		                           "MOD_PROXY_ACTIVATE",
    		                           &g_httpserver_config.mod_proxy_activate))))
      {
          HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetBooleanValue failed, status : %#x",l_status));
          ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MOD_PROXY_ACTIVATE : %d",g_httpserver_config.mod_proxy_activate));
      }
#endif

      buffer_len = HTTPSERVER_CONFIG_MAX_STRING_SIZE;
      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetStringValue(config_handle,
                                                                                        process_name,
                                                                      "LIGHTTPD",
                                                                      "MOD_PROXY_EXTENSION",
                                                                      &buffer_len,
                                                                      g_httpserver_config.mod_proxy_extension))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetStringValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MOD_PROXY_EXTENSION : %s",g_httpserver_config.mod_proxy_extension));
      }
#endif

      buffer_len = HTTPSERVER_CONFIG_MAX_STRING_SIZE;
      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetStringValue(config_handle,
                                                                                        process_name,
                                                                      "LIGHTTPD",
                                                                      "MOD_PROXY_HOST",
                                                                      &buffer_len,
                                                                      g_httpserver_config.mod_proxy_host))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetStringValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MOD_PROXY_HOST : %s",g_httpserver_config.mod_proxy_host));
      }
#endif


      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "LIGHTTPD",
                                                                       "MOD_PROXY_PORT",
                                                                       (uint32_t *)&g_httpserver_config.mod_proxy_port))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("MOD_PROXY_PORT : %u",g_httpserver_config.mod_proxy_port));
      }
#endif

      buffer_len = HTTPSERVER_CONFIG_MAX_STRING_SIZE;
      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetStringValue(config_handle,
                                                                                        process_name,
                                                                                        "LIGHTTPD",
                                                                                        "SERVER_TAG",
                                                                                        &buffer_len,
                                                                                        g_httpserver_config.server_tag))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetStringValue failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
#if defined(DEBUG) || defined(RELEASE_DBG)
      else
      {
         HTTPSERVER_DIAG_LOG_INFO(("SERVER_TAG : \"%s\"", g_httpserver_config.mod_proxy_host));
      }
#endif

      if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetIntegerValue(config_handle,
                                                                                         process_name,
                                                                       "FILE_EXT_MAPPING",
                                                                       "EntriesNumber",
                                                                       &(g_httpserver_config.file_ext_mapping.EntriesNumber)))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetIntegerValue [EntriesNumber] failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
      else
      {
         /* File Extension Mapping Config */
         uint32_t entry = 0U;

         g_httpserver_config.file_ext_mapping.FileExtensions = (char**)HTTPSERVER_CTX_malloc((uint32_t)(g_httpserver_config.file_ext_mapping.EntriesNumber*sizeof(char**)));
         g_httpserver_config.file_ext_mapping.FileTypeInfos = (char**)HTTPSERVER_CTX_malloc((uint32_t)(g_httpserver_config.file_ext_mapping.EntriesNumber*sizeof(char**)));

         if (  (g_httpserver_config.file_ext_mapping.FileExtensions != NULL) &&
               (g_httpserver_config.file_ext_mapping.FileTypeInfos != NULL))
         {
            for(entry = 0U; entry < g_httpserver_config.file_ext_mapping.EntriesNumber; entry++)
            {
               char entry_str[HTTPSERVER_CONFIG_MAX_STRING_SIZE + 1U] = {0};
               buffer_len = HTTPSERVER_CONFIG_MAX_STRING_SIZE;
               (void)snprintf(entry_str, HTTPSERVER_CONFIG_MAX_STRING_SIZE, "FileExtension_%u", entry+1U);
               g_httpserver_config.file_ext_mapping.FileExtensions[entry] = HTTPSERVER_CTX_malloc((uint32_t)(HTTPSERVER_CONFIG_MAX_STRING_SIZE + 1U));
               (void)memset(g_httpserver_config.file_ext_mapping.FileExtensions[entry], 0, HTTPSERVER_CONFIG_MAX_STRING_SIZE + 1U);
               if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetStringValue(config_handle,
                                                                                                 process_name,
                                                                               "FILE_EXT_MAPPING",
                                                                               entry_str,
                                                                               &buffer_len,
                                                                               g_httpserver_config.file_ext_mapping.FileExtensions[entry]))))
               {
                  HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetStringValue failed, status : %#x",l_status));
                  ret_status = HTTPSERVER_API_STATUS_FAILURE;
               }

               buffer_len = HTTPSERVER_CONFIG_MAX_STRING_SIZE;
               (void)snprintf(entry_str, HTTPSERVER_CONFIG_MAX_STRING_SIZE, "FileTypeInfo_%u", entry+1U);
               g_httpserver_config.file_ext_mapping.FileTypeInfos[entry] = HTTPSERVER_CTX_malloc((uint32_t)(HTTPSERVER_CONFIG_MAX_STRING_SIZE + 1U));
               (void)memset(g_httpserver_config.file_ext_mapping.FileTypeInfos[entry], 0, HTTPSERVER_CONFIG_MAX_STRING_SIZE + 1U);
               if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_SystemConfigWrapper_GetStringValue(config_handle,
                                                                                                 process_name,
                                                                               "FILE_EXT_MAPPING",
                                                                               entry_str,
                                                                               &buffer_len,
                                                                               g_httpserver_config.file_ext_mapping.FileTypeInfos[entry]))))
               {
                  HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_SystemConfigWrapper_GetStringValue failed, status : %#x",l_status));
                  ret_status = HTTPSERVER_API_STATUS_FAILURE;
               }
            }
         }
         else
         {
            HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed"));
            ret_status = HTTPSERVER_API_STATUS_FAILURE;
         }
      }

      if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMCONFIG_CloseFile(config_handle))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMCONFIG_CloseFile failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Initialise_Memory(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   SYSTEM_STATUS memman_status;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Initialise_Memory");

   if(!SYSTEM_STATUS_IS_OK((memman_status = MEMMAN_Init())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("MEMMAN_Init failed, status : %#x",memman_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }
   else
   {
      memman_status = MEMMAN_API_MemoryPoolCreateP(&g_HTTPSERVER_mem_pool,
                                                   g_httpserver_config.memory_pool_name,
                                                   g_httpserver_config.memory_pool_flags,
                                                   NULL,
                                                   g_httpserver_config.memory_pool_size,
                                                   MEMMAN_API_MEMORY_POOL_NO_CHUNK,
                                                   0U);

      if (!SYSTEM_STATUS_IS_OK(memman_status))
      {
          if (memman_status != MEMMAN_API_STATUS_POOL_EXISTS)
          {
              /* FAILURE (other error code) */
              HTTPSERVER_DIAG_LOG_ERROR(("MEMMAN_API_MemoryPoolCreateP failed, status : %#x",memman_status));
              ret_status = HTTPSERVER_API_STATUS_FAILURE;
          }
      }
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Initialise_Traces(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Initialise_Traces");

   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = DIAG_LOG_Init())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("DIAG_LOG_Init failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }
   else
   {
      if(!SYSTEM_STATUS_IS_OK((l_status = DIAG_LOG_RegisterTraceSegment(HTTPSERVER_DIAG_NAME,
                                                                        (uint32_t)strlen(HTTPSERVER_DIAG_NAME),
                                                                        NULL,
                                                                        (DIAG_LOG_uiSegmentId_t*)&g_HTTPSERVER_diag_seg))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("DIAG_LOG_RegisterTraceSegment failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }

      (void)DIAG_LOG_FormatTraceSegment(g_HTTPSERVER_diag_seg,
                                        "",
                                        "",
                                        " %p %t %T %f@%m %l");

      if(!SYSTEM_STATUS_IS_OK((l_status = DIAG_LOG_RegisterTraceSegment(LIGHTTPD_DIAG_NAME,
                                                                        (uint32_t)strlen(LIGHTTPD_DIAG_NAME),
                                                                        NULL,
                                                                        (DIAG_LOG_uiSegmentId_t*)&g_LIGHTTPD_diag_seg))))
      {
         HTTPSERVER_DIAG_LOG_ERROR(("DIAG_LOG_RegisterTraceSegment failed, status : %#x",l_status));
         ret_status = HTTPSERVER_API_STATUS_FAILURE;
      }

      (void)DIAG_LOG_FormatTraceSegment(g_LIGHTTPD_diag_seg,
                                        "",
                                        "",
                                        " %p %t %T %f@%m %l");
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Initialise_Thread(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_FAILURE;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Initialise_Thread");

   (void)l_status;

   (void)sem_init(&g_httpserver_init_sem,
                  0,
                  0U);

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_Init())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Init failed, status : %#x",l_status));
   }
   else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_InitThreadParamFromConfigFile(&g_httpserver_main_thread,
                                                                                         HTTPSERVER_COMPONENT_CONFIG_FILE_NAME,
                                                                                         HTTPSERVER_THREAD_NAME))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_InitThreadParamFromConfigFile failed, status : %#x",l_status));
   }
   else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_SetDetachState(&g_httpserver_main_thread,
                                                                          SYSTEMUTIL_THR_STATE_JOINABLE))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_SetDetachState failed, status : %#x",l_status));
   }
   else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_Create(&g_httpserver_main_thread,
                                                                  HTTPSERVER_THREAD_NAME,
                                                                  (thread_routine_t)main_thread_routine,
                                                                  NULL,
                                                                  g_HTTPSERVER_context))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Create failed, status : %#x",l_status));
   }
   else
   {
      ret_status = HTTPSERVER_API_STATUS_OK;

      (void)sem_wait(&g_httpserver_init_sem);
   }

   return ret_status;
}

#if 0
#ifdef IP_SECURE_SOCKETS
SYSTEM_STATUS HTTPSERVER_Initialise_SSL(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Initialise_SSL");

   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = SSL_API_Init())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SSL_API_Init failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   return ret_status;
}
#endif
#endif

SYSTEM_STATUS HTTPSERVER_Initialise_Context(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_FAILURE;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Initialise_Context");

   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_CTX_ContextCreate(&g_HTTPSERVER_context,
                                                                    HTTPSERVER_CTX_malloc,
                                                                    HTTPSERVER_CTX_free,
                                                                    HTTPSERVER_CTX_printMsg,
                                                                    HTTPSERVER_CTX_printErr))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_CTX_ContextCreate failed, status : %#x",l_status));
   }
   else
   {
      ret_status = HTTPSERVER_API_STATUS_OK;
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Initialise_Time(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_FAILURE;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Initialise_Time");

   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMTIME_Init())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMTIME_Init failed, status : %#x",l_status));
   }
   else
   {
      ret_status = HTTPSERVER_API_STATUS_OK;
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Initialise_ITC(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_FAILURE;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Initialise_ITC");

   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_Init())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMITC_API_Init failed, status : %#x",l_status));
   }
   else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_CreateEventQueue(&g_httpserver_itc_event_qhandle))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMITC_API_CreateEventQueue failed, status : %#x",l_status));
   }
   else
   {
      ret_status = HTTPSERVER_API_STATUS_OK;
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Initialise_Dlist(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_FAILURE;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Initialise_Dlist");

   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Init())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Init failed, status : %#x",l_status));
   }
   else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Create(&g_HTTPSERVER_dlist_pbag,
                                                                    g_HTTPSERVER_context,
                                                                    g_httpserver_config.dlist_maxcount))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Create failed, status : %#x",l_status));
   }
   else if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Create(&g_HTTPSERVER_dlist_authentication,
                                                                    g_HTTPSERVER_context,
                                                                    g_httpserver_config.dlist_maxcount))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Create failed, status : %#x",l_status));
   }
   else
   {
      ret_status = HTTPSERVER_API_STATUS_OK;
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Initialise_MD5(void)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_FAILURE;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("HTTPSERVER_Initialise_MD5");

    (void)l_status;

    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Init())))
    {
       HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Init failed, status : %#x",l_status));
    }
    else
    {
       ret_status = HTTPSERVER_API_STATUS_OK;
    }

    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Initialise_Lighttpd(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Initialise_Lighttpd");

   (void)l_status;


   if(!SYSTEM_STATUS_IS_OK((l_status = HTTPSERVER_ReadLighttpdConfig())))
   {
       HTTPSERVER_DIAG_LOG_FATAL(("HTTPSERVER_ReadLighttpdConfig failed  (status : %#x)",l_status));
       ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   g_httpserver_srv = HTTPSERVER_CTX_malloc(sizeof(HTTPSERVER_Server_t));
   if(NULL == g_httpserver_srv)
   {
      HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_malloc failed ")); \
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }
   else
   {
      (void)memset(g_httpserver_srv,0,sizeof(HTTPSERVER_Server_t));
      g_httpserver_srv->pbag_registered_count = 0U;
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Terminate_Memory(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Terminate_Memory");

   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = MEMMAN_API_MemoryPoolDestroyP(g_HTTPSERVER_mem_pool))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("MEMMAN_API_MemoryPoolDestroyP failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   if(!SYSTEM_STATUS_IS_OK((l_status = MEMMAN_API_Term())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("MEMMAN_API_Term failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Terminate_Traces(void)
{
   DIAG_DECLARE_FUNCTION("HTTPSERVER_Terminate_Traces");

   (void)DIAG_LOG_UnregisterTraceSegment(g_LIGHTTPD_diag_seg);

   (void)DIAG_LOG_UnregisterTraceSegment(g_HTTPSERVER_diag_seg);

   (void)DIAG_LOG_Term();

   return HTTPSERVER_API_STATUS_OK;
}

#if 0
#ifdef IP_SECURE_SOCKETS
SYSTEM_STATUS HTTPSERVER_Terminate_SSL(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Terminate_SSL");

   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = SSL_API_Term())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SSL_API_Term failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   return ret_status;
}
#endif
#endif

SYSTEM_STATUS HTTPSERVER_Terminate_Thread(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;
   int *thread_return = NULL;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Terminate_Thread");

   (void)l_status;

   graceful_shutdown = 1;

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_Join(&g_httpserver_main_thread,
                                                           (void **)&thread_return))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Join failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_THR_Term())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_THR_Term failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   (void)sem_destroy(&g_httpserver_init_sem);

   (void)thread_return;

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Terminate_Context(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_FAILURE;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Terminate_Context");

   (void)ret_status;
   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_CTX_ContextDestroy(g_HTTPSERVER_context))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_CTX_ContextDestroy failed, status : %#x",l_status));
   }
   else
   {
      ret_status = HTTPSERVER_API_STATUS_OK;
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Terminate_Time(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_FAILURE;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Terminate_Time");

   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMTIME_Term())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMTIME_Term failed, status : %#x",l_status));
   }
   else
   {
      ret_status = HTTPSERVER_API_STATUS_OK;
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Terminate_ITC(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Terminate_ITC");

   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_DeleteEventQueue(&g_httpserver_itc_event_qhandle))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMITC_API_DeleteEventQueue failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMITC_API_Term())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMITC_API_Term failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   return ret_status;
}


SYSTEM_STATUS HTTPSERVER_Terminate_Dlist(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Terminate_Dlist");

   (void)l_status;

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Destroy(g_HTTPSERVER_dlist_authentication))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Destroy(g_HTTPSERVER_dlist_pbag))))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Destroy failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_DLIST_Term())))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_DLIST_Term failed, status : %#x",l_status));
      ret_status = HTTPSERVER_API_STATUS_FAILURE;
   }

   return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Terminate_MD5(void)
{
    SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_FAILURE;
    SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

    DIAG_DECLARE_FUNCTION("HTTPSERVER_Terminate_MD5");

    (void)l_status;

    if(!SYSTEM_STATUS_IS_OK((l_status = SYSTEMUTIL_HASH_MD5_Term())))
    {
       HTTPSERVER_DIAG_LOG_ERROR(("SYSTEMUTIL_HASH_MD5_Term failed, status : %#x",l_status));
    }
    else
    {
       ret_status = HTTPSERVER_API_STATUS_OK;
    }

    return ret_status;
}

SYSTEM_STATUS HTTPSERVER_Terminate_Lighttpd(void)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_FAILURE;
   SYSTEM_STATUS l_status = HTTPSERVER_API_STATUS_OK;

   DIAG_DECLARE_FUNCTION("HTTPSERVER_Terminate_Lighttpd");

   l_status = HTTPSERVER_CTX_free(g_httpserver_srv);
   if(!SYSTEM_STATUS_IS_OK((l_status)))
   {
      HTTPSERVER_DIAG_LOG_ERROR(("HTTPSERVER_CTX_free failed  (status : %#x)",l_status));
   }
   else
   {
      ret_status = HTTPSERVER_API_STATUS_OK;
   }

   return ret_status;
}

/**
 * @brief SYSTEMUTIL Thread malloc
 */
void * HTTPSERVER_CTX_malloc (uint32_t size)
{
   return MEMMAN_API_AllocStaticP(g_HTTPSERVER_mem_pool, size);
}


/**
 * @brief SYSTEMUTIL Thread free
 */
SYSTEM_STATUS HTTPSERVER_CTX_free (void * ptr)
{
   return MEMMAN_API_FreeStaticP(g_HTTPSERVER_mem_pool, ptr);
}

/**
 * @brief SYSTEMUTIL Thread print messages
 */
int HTTPSERVER_CTX_printMsg (char *msg)
{
   return printf("[Info] %s\n",msg);
}

/**
 * @brief SYSTEMUTIL Thread print errors
 */
int HTTPSERVER_CTX_printErr (char *msg)
{
   return printf("[Err] %s\n",msg);
}

int32_t HTTPSERVER_Check_Pbag_Rules(HTTPSERVER_PBag_t * pbag)
{
    int32_t ret = 0;

    DIAG_DECLARE_FUNCTION("HTTPSERVER_Check_Pbag_Rules");

    (void)pbag;

    /* Rule 1 : either a uri callback or an alias must be defined */
    if((NULL == pbag->uri_cb)
            && (NULL == pbag->alias))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Rule 1 : either a uri callback or an alias must be defined"));
        ret = -1;
    }

    /* Rule 2 : if a uri callback is defined, an uri must have been set */
    if((NULL != pbag->uri_cb)
            && (NULL == pbag->uri))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Rule 2 : if a uri callback is defined, an uri must have been set"));
        ret = -1;
    }

    /* Rule 3 : if an alias is defined, a path to alias must have been set */
    if((NULL != pbag->alias)
            && (NULL == pbag->path_to_alias))
    {
        HTTPSERVER_DIAG_LOG_ERROR(("Rule 3 : if an alias is defined, a path to alias must have been set"));
        ret = -1;
    }

    /* Rule 4 : if an alias is defined, path to alias must be different from alias */
   if((NULL != pbag->alias)
         && (NULL != pbag->path_to_alias))
    {
        if(0 == strcmp(pbag->alias,pbag->path_to_alias))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("Rule 4 : if an alias is defined, path to alias must be different from alias"));
            ret = -1;
        }
    }

    /* Rule 5 : if an alias and a uri are defined, the uri must not contain the alias */
    if((NULL != pbag->alias)
            && (NULL != pbag->uri))
    {
        if(NULL != strstr(pbag->uri,pbag->alias))
        {
            HTTPSERVER_DIAG_LOG_ERROR(("Rule 5 : if an alias and a uri are defined, the uri must not contain the alias"));
            ret = -1;
        }
    }

    return ret;
}

/**
 * @brief Comparison function for PBAG Handle
 */
int32_t HTTPSERVER_SU_DLIST_PBAG_Hdl(const void *data,
                                     const void *key)
{
    int32_t ret = -1;
    HTTPSERVER_PBag_t * pbag_data = (HTTPSERVER_PBag_t *)data;
    HTTPSERVER_PBag_t * pbag_key = (HTTPSERVER_PBag_t *)key;

    if(pbag_data == pbag_key)
    {
        ret = 0;
    }

    return ret;
}

/**
 * @brief Comparison function for PBAG to be registered
 * 1) check port
 * 2) check uri, alias
 * 3) check ip address
 *
 * 0 match
 * -1 no match
 */
int32_t HTTPSERVER_SU_DLIST_PBAG_to_Register(const void *data,
                                             const void *key)
{
   int32_t ret = -1;
   HTTPSERVER_PBag_t * pbag_data = (HTTPSERVER_PBag_t *)data;
   HTTPSERVER_PBag_t * pbag_key = (HTTPSERVER_PBag_t *)key;
   bool l_continue = false;

   if(pbag_data->port == pbag_key->port)
   {
            /* Check for uri match */
            if(NULL != pbag_key->uri)
            {
                if(NULL != pbag_data->uri)
                {
                    if(true == HTTPSERVER_Compare_Uri(pbag_data->uri,
                                                      pbag_key->uri))
                    {
                        l_continue = true;
                    }
                }
            }

            if(NULL != pbag_key->alias)
            {
         /* If at least of them match, then we have a match*/

                if(NULL != pbag_data->alias)
                {
                    if(true == HTTPSERVER_Compare_Uri(pbag_data->alias,
                                                      pbag_key->alias))
                    {
                        l_continue = true;
                    }
                }

                if(NULL != pbag_data->path_to_alias)
                {
                    if(true == HTTPSERVER_Compare_Uri(pbag_data->path_to_alias,
                                                      pbag_key->path_to_alias))
                    {
                        l_continue = true;
                    }
                }
            }

      if(true == l_continue)
      {
         l_continue = false;

         /*
          * If we are here, it means that port and uri or alias are matching.
          * So ip address has to be checked with all variables to prevent
          * having two "similar" ip addresses. (v4 and v6 are considered here).
          */

         /* Wildcard IP address */
         if(0 == strcmp(pbag_data->ipaddr,"::"))
         {
            /* All addresses for this port:uri are already reserved */
            l_continue = true;
         }
         else if(0 == strcmp(pbag_data->ipaddr,"0.0.0.0"))
         {
            /* All addresses for this port:uri are already reserved */
            l_continue = true;
         }
         else if(0 == strcmp(pbag_data->ipaddr,"::ffff:0.0.0.0"))
         {
            /* All addresses for this port:uri are already reserved */
            l_continue = true;
         }
         else if(0 == strcmp(pbag_key->ipaddr,"::"))
         {
            /* All addresses for this port:uri are already reserved */
            l_continue = true;
         }
         else if(0 == strcmp(pbag_key->ipaddr,"0.0.0.0"))
         {
            /* All addresses for this port:uri are already reserved */
            l_continue = true;
         }
         else if(0 == strcmp(pbag_key->ipaddr,"::ffff:0.0.0.0"))
         {
            /* All addresses for this port:uri are already reserved */
            l_continue = true;
         }
         LINT_ERRORS_ONLY
         /* Localhost match */
         else if(
               (
                     (0 == strcmp(pbag_data->ipaddr,"::1"))
                     || (NULL != strstr(pbag_data->ipaddr,"::ffff:127."))
                     || (0 == strncmp(pbag_data->ipaddr,"127.",strlen("127.")))
               )
               &&
               (
                     (0 == strcmp(pbag_data->ipaddr,"::1"))
                     || (NULL != strstr(pbag_data->ipaddr,"::ffff:127."))
                     || (0 == strncmp(pbag_data->ipaddr,"127.",strlen("127.")))
               )
         )
         {
            /* All addresses for this port:uri are already reserved */
            l_continue = true;
         }
         LINT_RESTORE
         /* Some IP address match */
         else if(0 == strcmp(pbag_data->ipaddr, pbag_key->ipaddr))
         {
            /* Cannot reserve this address for this port:uri as it is already reserved */
            l_continue = true;
         }
         else if(0 == strcmp((char *)(pbag_data->ipaddr + strlen("::ffff:")), pbag_key->ipaddr))
         {
            /* Cannot reserve this address for this port:uri as it is already reserved */
            l_continue = true;
         }
         else if(0 == strcmp(pbag_data->ipaddr, (char *)(pbag_key->ipaddr + strlen("::ffff:"))))
         {
            /* Cannot reserve this address for this port:uri as it is already reserved */
            l_continue = true;
         }
         else
         {
            /* misra */
         }
        }
    }

    if(true == l_continue)
    {
        ret = 0;
    }

    return ret;
}

/**
 * @brief Comparison function for CB
 */
int32_t HTTPSERVER_SU_DLIST_CB(const void *data,
                               const void *key)
{
   int32_t ret = -1;
   HTTPSERVER_PBag_t * pbag_data = (HTTPSERVER_PBag_t *)data;
   HTTPSERVER_PBag_t * pbag_key = (HTTPSERVER_PBag_t *)key;
   bool l_continue = false;

   if((NULL != pbag_data->uri)
           && (NULL != pbag_key->uri))
   {
       if(true == HTTPSERVER_Compare_Uri(pbag_data->uri,
                                         pbag_key->uri))
       {
           if(pbag_data->port == pbag_key->port)
           {
            HTTPSERVER_IpAddrComparisonSequence(pbag_data,
                                                pbag_key,
                                                &l_continue);
               }

         if(true == l_continue)
         {
            ret = 0;
           }
       }
   }

   return ret;
}

/**
 * @brief Comparison function for Authentication.
 */
int32_t HTTPSERVER_SU_DLIST_Auth(const void *data,
                                 const void *key)
{
    int32_t ret = -1;
    HTTPSERVER_PBag_t * pbag_data = (HTTPSERVER_PBag_t *)data;
    HTTPSERVER_PBag_t * pbag_key = (HTTPSERVER_PBag_t *)key;
    bool l_continue = false;

    if((NULL != pbag_data->uri)
            && (NULL != pbag_key->uri))
    {
        if(true == HTTPSERVER_Compare_Uri(pbag_data->uri,
                                          pbag_key->uri))
        {
            if(pbag_data->port == pbag_key->port)
            {
            HTTPSERVER_IpAddrComparisonSequence(pbag_data,
                                                pbag_key,
                                                &l_continue);
            }
        }
    }

    if(true == l_continue)
    {
        /* Check if an authentication is needed */
        if((NULL != pbag_data->user) &&
                (NULL != pbag_data->passwd) &&
                (NULL != pbag_data->realm))
        {
            ret = 0;
        }
    }

    return ret;
}

int32_t HTTPSERVER_SU_DLIST_Alias(const void *data,
                                  const void *key)
{
    int32_t ret = -1;
    HTTPSERVER_PBag_t * pbag_data = (HTTPSERVER_PBag_t *)data;
    HTTPSERVER_PBag_t * pbag_key = (HTTPSERVER_PBag_t *)key;
   bool l_continue = false;

    if(NULL != pbag_data->alias)
    {
        if(NULL != strstr(pbag_key->uri,pbag_data->alias))
        {
            if(pbag_data->port == pbag_key->port)
            {
            HTTPSERVER_IpAddrComparisonSequence(pbag_data,
                                                pbag_key,
                                                &l_continue);
                }

         if(true == l_continue)
         {
            ret = 0;
            }
        }
    }

    return ret;
}

int32_t HTTPSERVER_SU_DLIST_Default(const void *data,
                                    const void *key)
{
    (void)data;
    (void)key;

    return -1;
}

/**
 * @brief Comparison function for PBag with interest in hosts
 */
int32_t HTTPSERVER_FindMatchingHost(const void *data,
                                    const void *key)
{
   int32_t ret = -1;
   HTTPSERVER_PBag_t * pbag_data = (HTTPSERVER_PBag_t *)data;
   HTTPSERVER_PBag_t * pbag_key = (HTTPSERVER_PBag_t *)key;
   bool l_continue = false;

   if(pbag_data->port == pbag_key->port)
   {
      /* Found a host with a matching port, look for matching ip address */
      HTTPSERVER_IpAddrComparisonSequence(pbag_data,
                                          pbag_key,
                                          &l_continue);
   }

   if(true == l_continue)
   {
      ret = 0;
   }

   return ret;
}

/*
 * uri_data refers to the uri registered in pbag
 * uri_key refers to the uri received from the distant client.
 */
bool HTTPSERVER_Compare_Uri(const char *uri_data,
                            const char *uri_key)
{
   if (*uri_data == '\0')
   {
      if(*uri_key == '\0')
      {
         return true;
      }
      else
      {
         return false;
      }
   }

   if (*uri_data == '*')
   {
      do
      {
         if (HTTPSERVER_Compare_Uri(uri_data + 1, uri_key))
         {
            return (true);
         }
      } while (*uri_key++ != '\0');
   }

   if ((*uri_key != '\0') &&
         (*uri_data == *uri_key))
   {
      return (HTTPSERVER_Compare_Uri(uri_data + 1, uri_key + 1));
   }

   return false;
}

#ifdef HTTPSERVER_DEBUG
void SU_DLIST_Dump_PbagListContent(SYSTEMUTIL_DLIST_List_t list,
                                   SYSTEMUTIL_DLIST_ListNode_t lnode,
                                   void *context)
{
   HTTPSERVER_PBag_t * pbag = NULL;

   HTTPSERVER_DIAG_LOG_FN_ENTRY(("SU_DLIST_Dump_PbagListContent"));

   (void)list;
   (void)lnode;
   (void)context;

   if(NULL != lnode)
   {
      pbag = SYSTEMUTIL_DLIST_NodeGet(lnode);
      if(NULL != pbag)
      {
         HTTPSERVER_DIAG_LOG_INFO(("pbag->magic : %#x",pbag->magic));

         HTTPSERVER_DIAG_LOG_INFO(("pbag->isRegistered : %u",pbag->isRegistered));

         HTTPSERVER_DIAG_LOG_INFO(("pbag->ipaddr (%p)",pbag->ipaddr));
         if(NULL != pbag->ipaddr)
         {
            HTTPSERVER_DIAG_LOG_INFO(("pbag->ipaddr : %s",pbag->ipaddr));
         }

         HTTPSERVER_DIAG_LOG_INFO(("pbag->port : %u",pbag->port));

         if(NULL != pbag->uri)
         {
            HTTPSERVER_DIAG_LOG_INFO(("pbag->uri : %s",pbag->uri));
         }

         if(NULL != pbag->user)
         {
            HTTPSERVER_DIAG_LOG_INFO(("pbag->user : %s",pbag->user));
         }

         if(NULL != pbag->passwd)
         {
            HTTPSERVER_DIAG_LOG_INFO(("pbag->passwd : %s",pbag->passwd));
         }

         if(NULL != pbag->realm)
         {
            HTTPSERVER_DIAG_LOG_INFO(("pbag->realm : %s",pbag->realm));
         }

         if(NULL != pbag->alias)
         {
            HTTPSERVER_DIAG_LOG_INFO(("pbag->alias : %s",pbag->alias));
         }

         if(NULL != pbag->path_to_alias)
         {
            HTTPSERVER_DIAG_LOG_INFO(("pbag->path_to_alias : %s",pbag->path_to_alias));
         }

         HTTPSERVER_DIAG_LOG_INFO(("pbag->uri_cb (%p)",pbag->uri_cb));

         HTTPSERVER_DIAG_LOG_INFO(("pbag->user_data (%p)",pbag->user_data));

         HTTPSERVER_DIAG_LOG_INFO(("pbag->isSSL : %d",pbag->isSSL));
      }
   }
}
#endif

/**
 * @brief Check status code provided by API client.
 */
SYSTEM_STATUS HTTPSERVER_Check_StatusCode(int32_t http_status,
                                          bool * isValidCode)
{
   SYSTEM_STATUS ret_status = HTTPSERVER_API_STATUS_OK;
   int i = 0;

   (void)ret_status;

   *isValidCode = false;

   for(i = 0; i < NUM_HTTP_STATUS_CODE ; i++)
   {
      if(http_status == http_code[i])
      {
         *isValidCode = true;
         break;
      }
   }

   return ret_status;
}

/********************************************static functions implementations ************/
static void HTTPSERVER_IpAddrComparisonSequence(HTTPSERVER_PBag_t * pbag_data,
                                                HTTPSERVER_PBag_t * pbag_key,
                                                bool              * f_continue)
{
   bool l_continue = *f_continue;

   (void)pbag_data;
   (void)pbag_key;

LINT_ERRORS_ONLY
   /* Wildcard match */
   if(
         (
               (0 == strcmp(pbag_data->ipaddr,"::"))
               || (0 == strcmp(pbag_data->ipaddr,"0.0.0.0"))
               || (0 == strcmp(pbag_data->ipaddr,"::ffff:0.0.0.0"))
         )
         &&
         (
               (0 == strcmp(pbag_key->ipaddr,"::"))
               || (0 == strcmp(pbag_key->ipaddr,"0.0.0.0"))
               || (0 == strcmp(pbag_key->ipaddr,"::ffff:0.0.0.0"))
         )
   )
   {
      l_continue = true;
   }
   /* localhost match */
   else if(
         (
               (0 == strcmp(pbag_data->ipaddr,"::1"))
               || (NULL != strstr(pbag_data->ipaddr,"::ffff:127."))
               || (0 == strncmp(pbag_data->ipaddr,"127.",strlen("127.")))
         )
         &&
         (
               (0 == strcmp(pbag_key->ipaddr,"::1"))
               || (NULL != strstr(pbag_key->ipaddr,"::ffff:127."))
               || (0 == strncmp(pbag_key->ipaddr,"127.",strlen("127.")))
         )
   )
   {
      l_continue = true;
   }
LINT_RESTORE
   /* Some  IP address match */
   else if(0 == strcmp(pbag_data->ipaddr,pbag_key->ipaddr))
   {
      l_continue = true;
   }
   else if(0 == strcmp((char *)(pbag_data->ipaddr + strlen("::ffff:")),pbag_key->ipaddr))
   {
      l_continue = true;
   }
   else if((0 == strcmp(pbag_data->ipaddr,(char *)(pbag_key->ipaddr + strlen("::ffff:")))))
   {
      l_continue = true;
   }
   else
   {
      /* misra */
   }

   *f_continue = l_continue;
}
