/*
Copyright (c) {company} Limited 2005-2010
 
P R O P R I E T A R Y & C O N F I D E N T I A L
 
The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
{company} Limited and may not be used except in accordance with the terms
of the licence that you have entered into with {company} Limited.
Use of this material without an express licence from {company} Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/
/*
 * Contains structures and defines used in both httpserver and lighttpd.
 */

#ifndef HTTPSERVER_COMMON_H
#define HTTPSERVER_COMMON_H

#include <base.h>
#include <response.h>
#include <string.h>
#include <system_common.h>
#include <memman_api.h>
#include <diag_log.h>
#include <httpserver_api.h>
#include <systemutil_dlist.h>
#include <systemutil_thread.h>
#include <systemitc_api.h>

#define HTTPSERVER_HASH_LEN              16U
#define HTTPSERVER_MAGIC_IS_VALID        0xABABABAB
#define HTTPSERVER_MAGIC_IS_INVALID      0xBABAAAAA

#define HTTPSERVER_CONFIG_MAX_STRING_SIZE 32U

/*!
 * @brief
 *  Enumeration defining the different types of ITC events
 */
typedef enum _HTTPSERVER_ITC_Event_t
{
    HTTPSERVER_ITC_EVENT_NONE = 0,             /*!< @brief Never used */
    HTTPSERVER_ITC_EVENT_REGISTER,             /*!< @brief HTTPSERVER itc event register pbag api was called*/
    HTTPSERVER_ITC_EVENT_UNREGISTER,           /*!< @brief HTTPSERVER itc event unregister pbag api was called*/
    HTTPSERVER_ITC_EVENT_ADD_CUSTOM_HDR,       /*!< @brief HTTPSERVER itc event add custom header api was called*/
    HTTPSERVER_ITC_EVENT_SEND_BODY,            /*!< @brief HTTPSERVER itc event send body api was called*/
    HTTPSERVER_ITC_EVENT_CLOSE_SOCKET,         /*!< @brief HTTPSERVER itc event close socket api was called*/
    HTTPSERVER_ITC_EVENT_LAST                  /*!< @brief Never used */

} HTTPSERVER_ITC_Event_t;


/*!
 * @typedef #HTTPSERVER_ITC_msg_t
 * @brief
 *        ITC message struct.
 */
typedef struct _HTTPSERVER_ITC_msg_t
{
    char          * ipaddr;                     /*!< @brief IP address of the listening socket to create */
    uint16_t        port;                       /*!< @brief port of the listening socket to create */
    bool            isSSL;                      /*!< @brief SSL option of the listening socket to create */
    sem_t         * sem;                        /*!< @brief Semaphore to post once done */
    bool            isSocketUsed;               /*!< @Brief Specify if the listening socket matching this pbag can be closed */
    void          * lighttpd_conn;              /*!< @brief Pointer to lighttpd connection */
    char          * header_name;                /*!< @brief Custom header name to set */
    char          * header_value;               /*!< @brief Custom header value to set */
    char          * user;                       /*!< @brief user login */
    char          * passwd;                     /*!< @brief user password */
    char          * realm;                      /*!< @brief realm */
    uint32_t       snd_buf_size;                /*!<@brief size to be configured in SndBUF */ 
    SYSTEM_STATUS * return_status;              /*!< @brief return status of the operation */

}HTTPSERVER_ITC_msg_t;


/*!
 * @typedef #HTTPSERVER_authentication_t
 * @brief
 *        Authentication param struct
 */
typedef struct _HTTPSERVER_authentication_t
{
    unsigned char       * digest;                           /*!< @brief Digest is a md5 sum on username:realm:password */
    char                * username;                         /*!< @brief login of the user to be identified */
    char                * realm;                            /*!< @brief realm */

}HTTPSERVER_authentication_t;

/*!
 * @typedef #HTTPSERVER_FileExtensionMapping_t
 * @brief
 *        structure to handle file extension mapping entries
 */
typedef struct _HTTPSERVER_FileExtensionMapping_t
{
	uint32_t EntriesNumber;
	char **FileExtensions; /* pointer to a char* */
	char **FileTypeInfos; /* pointer to a char* */
} HTTPSERVER_FileExtensionMapping_t;


/*!
 * @typedef #HTTPSERVER_Config_t
 * @brief
 *        Configuration structure to handle configs.
 */
typedef struct _HTTPSERVER_Config_t
{
      /* Memory */
      uint32_t memory_pool_flags;
      char memory_pool_name[MEMMAN_API_MAX_POOL_NAME_LEN];
      uint32_t memory_pool_size;

      /* Thread */
      uint32_t thread_priority;
      uint32_t thread_stacksize;

      /* Lighttpd */
      char server_docroot[HTTPSERVER_CONFIG_MAX_STRING_SIZE];
      size_t nb_conns_step;
      uint32_t max_conns;
      uint32_t max_request_size;
      uint32_t max_content_length;
      uint32_t max_fds;
      uint32_t max_keep_alive_requests;
      char ssl_pemfile[HTTPSERVER_CONFIG_MAX_STRING_SIZE];
      char ssl_cipherlist[HTTPSERVER_CONFIG_MAX_STRING_SIZE];
      uint32_t max_read_idle;
      uint32_t max_write_idle;
      uint32_t max_keep_alive_idle;
      bool mod_proxy_activate;
      char mod_proxy_extension[HTTPSERVER_CONFIG_MAX_STRING_SIZE];
      char mod_proxy_host[HTTPSERVER_CONFIG_MAX_STRING_SIZE];
      uint32_t mod_proxy_port;
      HTTPSERVER_FileExtensionMapping_t file_ext_mapping;
      char server_tag[HTTPSERVER_CONFIG_MAX_STRING_SIZE];

      /* Httpserver */
      SYSTEMUTIL_DLIST_Count_t dlist_maxcount;
      uint32_t pbag_registered_maxcount;
      bool hasV6;

}HTTPSERVER_Config_t;


/*!
 * @typedef #HTTPSERVER_PBag_t
 * @brief
 *        pbag structure to store all parameters to register.
 */
typedef struct _HTTPSERVER_PBag_t
{
   /* Management part */
   uint32_t                          magic;                    /*!< magic number */
   bool                              isRegistered;             /*!< Is the pbag registered ? */
   sem_t                             register_sem;             /*!< Semaphore for registration */
   sem_t                             unregister_sem;           /*!< Semaphore for unregistration */
   SYSTEM_STATUS                     register_status;          /*!< Registration status */
   SYSTEM_STATUS                     unregister_status;        /*!< Unregistration status */

   /* Configurable part */
   HTTPSERVER_API_Uri_CB_t           uri_cb;                   /*!< The callback to register */
   HTTPSERVER_API_UserData_t         user_data;                /*!< The data to pass with the callback */
   char *                            uri;                      /*!< The uri to register to */
   char *                            ipaddr;                   /*!< The IP address to register to */
   uint16_t                          port;                     /*!< The port to register to */
   bool                              isSSL;                    /*!< Should the connection be SSL-ed ? */
   char *                            realm;                    /*!< The realm parameter for digest authentification, if required */
   char *                            user;                     /*!< The user name parameter for authentification, if required */
   char *                            passwd;                   /*!< The passwd parameter for authentification, if required */
   char *                            path_to_alias;            /*!< The path to alias parameter, if required */
   char *                            alias;                    /*!< The alias parameter, if required */
   uint32_t                          snd_buf_size;             /*!< The SNDBUF size to be overriden after socket creation, applicable for av sockets */ 

}HTTPSERVER_PBag_t;

/*!
 * @typedef #HTTPSERVER_Connection_t
 * @brief
 *        Connection structure to handle all the settings of a connection.
 */
typedef struct _HTTPSERVER_Connection_t
{
      HTTPSERVER_API_CB_STATUS_t           cb_status;             /*!< Status returned with the callback */
      void                               * lighttpd_conn;         /*!< Lighttpd internal structure connection */
      char                               * write_buffer;          /*!< Write buffer provided by the api client */
      size_t                               write_buffer_len;      /*!< Write buffer length provided by the api client */
      bool                                 isAuthNeeded;          /*!< Should the connection use authentification ? */
      bool                                 isAuthentified;        /*!< Is the connection authentified ? */
      bool                                 hasCb;                 /*!< set to true if a callback is detected on a connection */
      bool                                 hasAlias;              /*!< set to true if an alias is detected on a connection */
      bool                                 isSuspended;           /*!< Is the connection suspended following a call to getSocket API ? */
      bool                                 leave_state_machine;   /*!< Should we leave the state machine ? */

}HTTPSERVER_Connection_t;


/*!
 * @typedef #HTTPSERVER_Server_t
 * @brief
 *        Connection structure to handle all the settings of a connection.
 */
typedef struct _HTTPSERVER_Server_t
{
      void     *                         lighttpd_srv;               /*!< Lighttpd internal structure server */
      int                                itc_queue_fde_ndx;          /*!< itc queue file descriptor index in poll readfd set */
      uint32_t                           pbag_registered_count;      /*!< Number of pbag already registered */
      uint32_t                           snd_buf_size;               /*!< SND_BUF_SIZE per socket, will be reset after socket creation and using the socketop() */   

}HTTPSERVER_Server_t;

/* externs */
extern DIAG_LOG_uiSegmentId_t g_HTTPSERVER_diag_seg;
extern HTTPSERVER_Server_t * g_httpserver_srv;
extern HTTPSERVER_Config_t g_httpserver_config;
extern SYSTEMUTIL_DLIST_List_t g_HTTPSERVER_dlist_pbag;
extern SYSTEMUTIL_CTX_Context g_HTTPSERVER_context;
extern SYSTEMITC_API_QUEUE g_httpserver_itc_event_qhandle;
extern SYSTEMUTIL_DLIST_List_t g_HTTPSERVER_dlist_authentication;
extern sem_t g_httpserver_init_sem;
/**/

/* Macros */
#define HTTPSERVER_DIAG_LOG_FN_ENTRY(msg)   DIAG_DECLARE_FUNCTION(msg); do{DIAG_LOG_FN_ENTRY(g_HTTPSERVER_diag_seg);}while(0)
#define HTTPSERVER_DIAG_LOG_FN_EXIT(value)  do{DIAG_LOG_FN_EXIT(g_HTTPSERVER_diag_seg, value);}while(0)
#define HTTPSERVER_DIAG_LOG_PARAMS(msg)     do{DIAG_LOG_PARAMS(g_HTTPSERVER_diag_seg, msg);}while(0)
#define HTTPSERVER_DIAG_LOG_RETURN(msg)     do{DIAG_LOG_RETURN(g_HTTPSERVER_diag_seg, msg);}while(0)
#define HTTPSERVER_DIAG_LOG_INFO(msg)       do{DIAG_LOG_INFO(g_HTTPSERVER_diag_seg, msg);}while(0)
#define HTTPSERVER_DIAG_LOG_EVENT(msg)      do{DIAG_LOG_EVENT(g_HTTPSERVER_diag_seg, msg);}while(0)
#define HTTPSERVER_DIAG_LOG_WARN(msg)       do{DIAG_LOG_WARN(g_HTTPSERVER_diag_seg, msg);}while(0)
#define HTTPSERVER_DIAG_LOG_ERROR(msg)      do{DIAG_LOG_ERROR(g_HTTPSERVER_diag_seg, msg);}while(0)
#define HTTPSERVER_DIAG_LOG_FATAL(msg)      do{DIAG_LOG_FATAL(g_HTTPSERVER_diag_seg, msg);}while(0)
/**/

/* Functions declaration */
int32_t HTTPSERVER_Check_Pbag_Rules(HTTPSERVER_PBag_t * pbag);

int32_t HTTPSERVER_SU_DLIST_PBAG_Hdl(const void *data,
                                     const void *key);

int32_t HTTPSERVER_SU_DLIST_PBAG_to_Register(const void *data,
                                             const void *key);

int32_t HTTPSERVER_SU_DLIST_CB(const void *data,
                               const void *key);

int32_t HTTPSERVER_SU_DLIST_Auth(const void *data,
                                 const void *key);

int32_t HTTPSERVER_SU_DLIST_Alias(const void *data,
                                  const void *key);

int32_t HTTPSERVER_SU_DLIST_Default(const void *data,
                                    const void *key);

void * HTTPSERVER_CTX_malloc (uint32_t size);

SYSTEM_STATUS HTTPSERVER_CTX_free (void * ptr);
/**/

#endif /* HTTPSERVER_COMMON_H */
