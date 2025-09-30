/*
 * Copyright (c) NDS Limited 2005-2011
 *
 * PROPRIETARY & CONFIDENTIAL
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 */

#ifndef _HTTP_SAC_H_
#define _HTTP_SAC_H_

#include <string.h>
#include <systemutil_dlist.h>
#include <systemutil_ctx.h>
#include <http_async_int.h>
#include <http_api.h>
#include <stdbool.h>
#include <sac_support.h>
#include <semaphore.h>
#include <systemutil_thread.h>
#include <http_sac_multipart.h>
#include <system_common.h>

/* Defines */
#define HTTP_BIG_BUFFER_MAX_SIZE           512000U   /* 500kB */
#define HTTP_BIG_BUFFER_STEP_SIZE            4096U   /* 4kB */
#define HTTP_VGC_SECURITY_FIELD_MAX_SIZE     4096U
#define HTTP_HEADER_MAX_SIZE                 1024U
#define HTTP_SAC_MAX_URI_LEN                 1024U
#define HTTP_SAC_MAX_NUM_ITEMS_REQ              1U
#define PORT_STRING_MAX_LEN                     7U   /* Port is an uint16_t. Exemple :  ":65535" */
#define HTTP_SAC_VALID_MAGIC           0xABABABABU
#define HTTP_SAC_INVALID_MAGIC         0xAAAABBBBU
#define VGC_CB_TIMEOUT                         20U
#define MAX_RECV_SPEED                      102400
#define NDS_CUSTOM_CONTENT_TYPE_HEADER    "NDS-Original-Content-Type"
#define NDS_CUSTOM_CONTENT_LENGTH_HEADER  "NDS-Original-Content-Length"
#define NDS_CUSTOM_OVERHEAD_HEADER        "NDS-Original-"
#define NDS_CUSTOM_MULTIPART_HEADER       "multipart/"
#define CONTENT_TYPE_HEADER               "Content-Type"
#define CONTENT_LENGTH_HEADER             "Content-Length"
/**/


#undef HTTP_BODY_BUFFER_DBG

/* Extern */
extern SYSTEMUTIL_DLIST_List_t gHttpSacHandleList;
extern SYSTEMUTIL_CTX_Context gHTTP_SUCtx;

typedef enum _HTTP_SAC_Method_t
{
    HTTP_SAC_METHOD_UNDEF = 0,
    HTTP_SAC_METHOD_POST,
    HTTP_SAC_METHOD_PUT,
    HTTP_SAC_METHOD_GET_HEAD_DELETE,
    HTTP_SAC_METHOD_LAST
}HTTP_SAC_Method_t;

/* @breif SAC Session Information */
typedef struct http_sac_session_info
{
    SAC_SESSION_CONFIG   sac_session_config;
    SAC_SESSION_HANDLE   sac_session_handle;
} HTTP_SAC_SESSION_INFO;

/* Structure containing SAC handle and related information */
typedef struct _HTTP_SAC_Handle_t
{
    /* Integrity */
    uint32_t                         magic;                         /* Magic to check if the SAC Handle has not been freed */

    /* HTTP */
    HTTP_ASYNC_Handle_t            * queueHandle;
    HTTP_API_Handle_t              * handle;                        /* Session handle */

    /* Client parameters */
    HTTP_API_ProgressCallback_t      client_progress_cb;            /* Client progress callback */
    HTTP_API_WriteCallback_t         client_header_write_cb;        /* Client write callback for headers */
    HTTP_API_WriteCallback_t         client_data_write_cb;          /* Client write callback for data */
    uint32_t                       * client_progress_cb_data;       /* Data of the client progress callback */
    uint32_t                       * client_header_write_cb_data;   /* Data of the client write callback for headers */
    uint32_t                       * client_data_write_cb_data;     /* Data of the client write callback for data */
    char                           * client_postfields;             /* Postfields provided by client */
    long                             client_postfieldsize;          /* Postfield size */
    long                             client_no_progress;            /* Is noprogress activated ? */
    HTTP_API_Slist_t               * client_headers;                /* Client headers */
    char                           * client_uri;                    /* Uri set by client */
    uint16_t                         client_port;                   /* Port set by client */

    /* Internal SAC changes */
    HTTP_API_SECURITY_MODE_t         security_mode;                 /* Security mode used : with or without SAC */
    HTTP_API_Slist_t               * headersIn;                     /* HTTP headers for SAC IN*/
    HTTP_API_Slist_t               * headersOut;                    /* HTTP headers for SAC OUT*/
    char                           * original_uri;                  /* Uri set by client */

    char                           * postfields;                    /* Postfields */
    long                             postfieldsize;                 /* Postfield size */
    HTTP_API_ReadCallback_t          client_data_read_cb;           /* Client read callback for data */
    uint32_t                       * client_data_read_cb_data;      /* Data of the client read callback for data */
    long                             client_data_infile_size;       /* Size of the file to download */
    long                             client_upload;                 /* Upload flag (meaning PUT) */
    long                             client_nobody;                 /* Nobody flag (meaning HEAD) */
    long                             client_delete;                 /* Delete flag (meaning DELETE)*/
    uint8_t                        * rcv_buffer;                    /* Receive buffer to store the data before they are decrypted by vgc */
    uint32_t                         rcv_buffer_offset;             /* Offset in the rcv buffer */
    uint32_t                         rcv_buffer_size;               /* Size of the rcv buffer */
    uint8_t                        * snd_buffer;                    /* Send buffer to store the data before they are decrypted by vgc */
    uint32_t                         snd_buffer_offset;             /* Offset in the send buffer */
    uint32_t                         snd_buffer_size;               /* Size of the send buffer */
    uint32_t                         snd_buffer_size_used;          /* Size of the send buffer that is actually used.*/
    uint32_t                         snd_buffer_size_to_cpy;        /* Size of the send buffer that remains to copy.*/
    bool                             shouldNextHeaderBeSkipped;     /* For the 100 Continue header */
    bool                             dontSentdHeaders;              /* In case of multipart, HTTP headers should be sent once */

    HTTP_SAC_SESSION_INFO            http_sac_info;                 /* Will hold the SAC session information */

    sem_t                            vgc_sem;                       /* Wait for the VGC notification */
    uint32_t                         vgc_scheme;
    char                           * auth_uri;                      /* Auth uri retrieved from client uri */

    /* Others */
    SYSTEMUTIL_THR_Mutex_t           sac_mutex;                     /* Mutex to protect SAC */

    /* Multi part */
    HTTP_SAC_Multipart_t             multipart_hdl;                 /* handle of multipart 'body parts' */

} HTTP_SAC_Handle_t ;
/**/

/* Functions declarations */


/* SAC internal API */
SYSTEM_STATUS HTTP_SAC_Init(void);

SYSTEM_STATUS HTTP_SAC_Term(void);

SYSTEM_STATUS HTTP_SAC_SYNC_TransferPreProcessing(HTTP_API_Handle_t *sessionHandle);

SYSTEM_STATUS HTTP_SAC_SYNC_TransferPostProcessing(HTTP_API_Handle_t *sessionHandle);

SYSTEM_STATUS HTTP_SAC_ProcessEncryption(HTTP_API_Handle_t *sessionHandle);

SYSTEM_STATUS HTTP_SAC_ProcessDecryption(HTTP_API_Handle_t *sessionHandle,
                                         HTTP_SAC_Multipart_Data_t * multipart_data);

SYSTEM_STATUS HTTP_SAC_CheckSessionValidity(HTTP_API_Handle_t *sessionHandle,
                                            bool isSAC,
                                            bool * isSessionValid);

SYSTEM_STATUS HTTP_SAC_Prepare_SAC_Handle(HTTP_ASYNC_Handle_t * queueHandle,
                                          HTTP_API_Handle_t *sessionHandle,
                                          bool *isSAC,
                                          HTTP_SAC_Handle_t ** sac_handle);

SYSTEM_STATUS HTTP_SAC_Prepare_SAC_Request(HTTP_SAC_Handle_t * sac_handle);

SYSTEM_STATUS HTTP_SAC_Prepare_Upload_Data(HTTP_SAC_Handle_t * sac_handle);

SYSTEM_STATUS HTTP_SAC_Prepare_Client_Response(HTTP_SAC_Handle_t * sac_handle);

SYSTEM_STATUS HTTP_SAC_Clean_Destroy(HTTP_SAC_Handle_t * sac_handle);

SYSTEM_STATUS HTTP_SAC_DestroyPart(HTTP_SAC_Handle_t * sac_handle,
                                   HTTP_SAC_Multipart_Data_t * multipart_data);

SYSTEM_STATUS HTTP_SAC_TriggerDecrypt(HTTP_SAC_Handle_t * sac_handle);

/* Other functions declarations */
/* Handle SAC */
SYSTEM_STATUS HTTP_SAC_Create_SAC_Handle(HTTP_ASYNC_Handle_t * queueHandle,
                                         HTTP_API_Handle_t *sessionHandle,
                                         char * auth_uri,
                                         SAC_SESSION_TYPE security_scheme,
                                         HTTP_SAC_Handle_t ** sac_handle);

SYSTEM_STATUS HTTP_SAC_Destroy_SAC_Handle(HTTP_SAC_Handle_t * sac_handle);

SYSTEM_STATUS HTTP_SAC_useSAC(HTTP_API_Handle_t * sessionHandle,
                              bool *useSAC);

SYSTEM_STATUS HTTP_SAC_getSacSessionType(HTTP_API_Handle_t * sessionHandle,
                                            SAC_SESSION_TYPE *sac_session_type);

SYSTEM_STATUS HTTP_SAC_getAuthUri(HTTP_API_Handle_t * sessionHandle,
                                  char ** auth_uri);

HTTP_API_SECURITY_MODE_t HTTP_SAC_GetTokenFromUri(char *uri);

SYSTEM_STATUS HTTP_SAC_HandleSyncPartProcessing(HTTP_SAC_Handle_t * sac_handle,
                                                HTTP_SAC_Multipart_Data_t * multipart_data);

SYSTEM_STATUS HTTP_SAC_HandleAsyncPartProcessing(HTTP_SAC_Handle_t * sac_handle,
                                                 HTTP_SAC_Multipart_Data_t * multipart_data);

SYSTEM_STATUS HTTP_SAC_Handle_Req_Content(HTTP_SAC_Handle_t * sac_handle);

void HTTP_SAC_IsMultipart(HTTP_SAC_Handle_t * sac_handle,
                          bool * isMultipart);

SYSTEM_STATUS HTTP_SAC_Handle_Resp_Content(HTTP_SAC_SESSION_INFO http_sac_handle,
                                           HTTP_API_Slist_t * slist,
                                           uint8_t ** data,
                                           uint32_t * data_len,
                                           uint32_t nb_part);

SYSTEM_STATUS HTTP_SAC_Request_Prepare(HTTP_SAC_Handle_t * sac_handle,
                                       HTTP_API_WriteCallback_t HTTP_SAC_Internal_header_callback,
                                       HTTP_API_WriteCallback_t HTTP_SAC_Internal_write_callback);

SYSTEM_STATUS HTTP_SAC_Response_Send(HTTP_API_WriteCallback_t headerCb,
                                     uint32_t * headerCbData,
                                     HTTP_API_WriteCallback_t writeCb,
                                     uint32_t * writeCbData,
                                     HTTP_API_Slist_t * slist,
                                     uint8_t ** data,
                                     uint32_t * datalen,
                                     uint32_t nb_part);

SYSTEM_STATUS HTTP_SAC_Extract_True_Content_Headers(HTTP_API_Slist_t * received_slist,
                                                    HTTP_API_Slist_t ** to_client_list);

SYSTEM_STATUS HTTP_SAC_PrepareUri(HTTP_API_Handle_t *handle,
                                  char ** uri);

SYSTEM_STATUS HTTP_SAC_GetPortBoundariesFromUri(char * uri,
                                                char ** start,
                                                char ** end,
                                                bool * found);

char *HTTP_SAC_GetPath(const char * uri);

char *HTTP_SAC_GetQuery(const char * uri);

char *HTTP_SAC_GetFragment(const char * uri);

SYSTEM_STATUS HTTP_SAC_GetTokens(char * query,
                                 char *** token_startptr_array,
                                 char *** token_endptr_array,
                                 bool ** token_keep_array,
                                 uint32_t * token_array_len);

SYSTEM_STATUS HTTP_SAC_DestroyTokens(char *** token_startptr_array,
                                     char *** token_endptr_array,
                                     bool ** token_keep_array);

SYSTEM_STATUS HTTP_SAC_DisableToken(char * token,
                                    char ** token_startptr_array,
                                    char ** token_endptr_array,
                                    bool * token_keep_array,
                                    uint32_t token_array_len);

SYSTEM_STATUS HTTP_SAC_TokensToKeep(bool * token_keep_array,
                                    uint32_t token_array_len,
                                    uint32_t * tokenToKeep);

SYSTEM_STATUS HTTP_SAC_CopyPostfields(HTTP_API_Handle_t *handle,
                                      char ** postfields_original,
                                      size_t * postfields_original_len);

#if 0 /* Both 7.15.2 and 7.21.3 can be used acording to the defines CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH and HTTP_CURL_SGW */
#if !defined (CA_VIDEOGUARD_NDS_SECURE_RETURN_PATH) && !defined (HTTP_CURL_SGW)
SYSTEM_STATUS HTTP_SAC_CopyUri(HTTP_API_Handle_t *handle,
                               char ** uri);
#endif
#else /* In all case 7.21.3 is used */
SYSTEM_STATUS HTTP_SAC_CopyUri(HTTP_API_Handle_t *handle,
                               char ** uri);
#endif

SYSTEM_STATUS HTTP_SAC_Backup(HTTP_SAC_Handle_t * sac_handle);

SYSTEM_STATUS HTTP_SAC_Reset(HTTP_SAC_Handle_t * sac_handle);

/* Handle SAC handle dlist */
SYSTEM_STATUS HTTP_SAC_InsertIntoList(HTTP_SAC_Handle_t * sac_handle);

SYSTEM_STATUS HTTP_SAC_RemoveAndDestroyFromList(HTTP_SAC_Handle_t * sac_handle_ref);

SYSTEM_STATUS HTTP_SAC_FindSessionInList(HTTP_API_Handle_t *handle,
                                         HTTP_SAC_Handle_t ** sac_handle);

int32_t HTTP_SAC_SU_Find_Session_Handle(const void *data,
                                        const void *key);

void HTTP_SAC_Is_Decrypting(HTTP_SAC_Handle_t * sac_handle,
                            bool * isDecrypting);

void HTTP_SAC_Async_SU_Process(SYSTEMUTIL_DLIST_List_t list,
                               SYSTEMUTIL_DLIST_ListNode_t lnode,
                               void *context);


size_t HTTP_SAC_Internal_sync_write_callback(char *buffer,
                                        size_t size,
                                        size_t nitems,
                                        void *outstream);

size_t HTTP_SAC_Internal_async_write_callback(char *buffer,
                                              size_t size,
                                              size_t nitems,
                                              void *outstream);

size_t HTTP_SAC_Internal_sync_header_callback(char *buffer,
                                              size_t size,
                                              size_t nitems,
                                              void *outstream);

size_t HTTP_SAC_Internal_async_header_callback(char *buffer,
                                         size_t size,
                                         size_t nitems,
                                         void *outstream);

int HTTP_SAC_Internal_progress_callback(void *clientp,
                                        double dltotal,
                                        double dlnow,
                                        double ultotal,
                                        double ulnow);

size_t HTTP_SAC_Internal_read_callback(char *buffer,
                                       size_t size,
                                       size_t nitems,
                                       void *instream);
/**/

#endif /* _HTTP_SAC_H_*/
