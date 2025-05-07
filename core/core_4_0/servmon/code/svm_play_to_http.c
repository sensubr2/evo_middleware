/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE 4.5
*  Task/Module Name    :  SERVICE MONITOR
*  File Name           :  svm_play_to_http.c
*  Author              :  Karthickr
*  Originated          :
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/* ANSI includes */
#include <string.h>

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"
#include "tv_core.h"

#include "system_common.h"

/* HDI includes */
#include "hditype.h"
#include "device.h"
#include "hdidemux.h"
#include "hdivideo.h"
#include "hdishim_transcoder.h"
#include "shim_ip.h"

/* API includes */
#include "apitype.h"
#include "apicommon.h"
#include "apisvm.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "apievent.h"
#include "apisienq.h"
#include "api_upnp.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "coretask.h"
#include "coredbg.h"
#include "ca_core.h"
#include "transcoder.h"
#if !defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
#include "ums_dm_mw_if.h"
#endif
#include "database.h"
#include "mhcmwif.h"
#include "dbmevent.h"
#include "xconn.h"
#include "httpserver_api.h"
#include "content_util.h"
#include "ms.h"
#include "plbsvm.h"
#include "sac_support.h"
#include "sys_eng.h"
#include "sienq.h"

/* Intramodule includes*/
#include "context.h"
#include "svmcmpnt.h"
#include "intevent.h"
#include "svmxconn.h"
#include "svm_trans.h"
#include "svm_remote_device.h"
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY)
#include "netutils.h" /*ULive01926749*/
#include "transcoder.h"
#endif
#include "svm_play_to_http.h"
#include "svm_client.h"

#ifdef ENABLE_MEDIA_GATEWAY
extern STATUS SVMHNSM_HandleHorizontalStartRequest( HTTPSERVER_API_Connection_t http_connection,
                                                    void* cookie);
extern STATUS NetworkConsumerGetPatPmtForHorizontalDevice(XCONNECTION xconnection, SHIM_MS_PAT_AND_PMT *pat_pmt);
#endif

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY)
void CORE_MsNetworkClientListenerCB(HTTPSERVER_API_Connection_t connection, void *cookie);
#endif

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY)

#define SVM_PLAY_TO_HTTP_HEADER_SESSION_ID            "X-HN-SecureSessionID"
#define SVM_PLAY_TO_HTTP_HEADER_CLIENT_FRIENDLY_NAME  "friendlyName.dlna.org"

typedef struct _svm_pl_initiate_play_to_http
{
    HTTPSERVER_API_Connection_t http_connection;
    void* cookie;
} SVM_PL_INITIATE_PLAY_TO_HTTP;

static STATUS SvmValidateDRMSessionID(ULONG drm_session_id);
static void SvmConvertCoreCommonErrorToMsStatus(ULONG error_code, MS_STATUS *ms_status);
static STATUS SVM_SetPlayToHttpUri(ULONG client_id, char *content_uri);
static STATUS SVM_SetPlayToHttpDRMSessionID(ULONG client_id, ULONG drm_session_id);
static STATUS SVM_SetPlayToHttpMsCookie(ULONG client_id, void *ms_cookie);

/*******************************************************************************
 *
 *  Function Name : SvmValidateDRMSessionID
 *  Description   : This function adds a client device to the play to http client list
 *
 *
 *
 *  Parameters     : new_client, client_dev_id
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
static STATUS SvmValidateDRMSessionID(ULONG drm_session_id)
{
    STATUS  status = NOT_OK;
    SAC_SESSION_HANDLE   drm_session_handle;
    SAC4_JOIN_SESSION_BY_ID_INFO    join;

    join.session_id = drm_session_id;

    if (CA_DRM_JoinRunningSessionById(&join,&drm_session_handle) == CA_VGDRM_STATUS_OK)
    {
        status = OK;
        CA_DRM_DestroySACSession(SAC_SESSION_TYPE_4_0, drm_session_handle);
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_AddPlayToHttpClient
 *  Description   : This function adds a client device to the client list
 *
 *
 *
 *  Parameters     : new_remote_device, client_id
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_AddPlayToHttpClient(SVM_REMOTE_DEVICE *new_remote_device, ULONG *client_id)
{
    SVM_CLIENT_PARAMS client_params;
    SVM_REMOTE_DEVICE_ID client_dev_id = SVM_REMOTE_DEVICE_ID_INVALID;
    STATUS  status = NOT_OK;

    memset(&client_params, 0, sizeof(client_params));

    status = SVM_ClientGetFreeSlot(SVM_CLIENT_INFO_TYPE_HORIZONTAL_DEVICE_INFO,
                                   client_id);

    if (status == OK)
    {
        status = SVM_AddRemoteDevice(new_remote_device, &client_dev_id);

        if (status == OK)
        {
            client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID;
            client_params.params.remote_device_id = client_dev_id;
            status = SVM_ClientSetInfo(*client_id, &client_params);
        }

        if (status != OK)
        {
            SVM_ClientFreeSlot(*client_id);
            /* After free set it as 0 */
            *client_id = 0;
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_RemovePlayToHttpClient
 *  Description   : This function removes a client device from the client list
 *
 *
 *
 *  Parameters     : client_id
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_RemovePlayToHttpClient(ULONG client_id)
{
    SVM_CLIENT_PARAMS client_params;
    STATUS  status = NOT_OK;
    client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID;
    status = SVM_ClientGetInfo(client_id, &client_params);

    if (status == OK)
    {
        status = SVM_RemoveRemoteDevice(client_params.params.remote_device_id);

        if (status == OK)
        {
            status = SVM_ClientFreeSlot(client_id);
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_SetPlayToHttpUri
 *  Description   : This function sets the uri to be streamed to the client
 *
 *  Parameters     : client_id, content_uri
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
static STATUS SVM_SetPlayToHttpUri(ULONG client_id, char *content_uri)
{
    SVM_CLIENT_PARAMS client_params;
    STATUS  status = NOT_OK;

    client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_CONTENT_URI;
    client_params.params.content_uri = content_uri;
    status = SVM_ClientSetInfo(client_id, &client_params);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_SetPlayToHttpMsCookie
 *  Description   : This function sets the MS Cookie in the client
 *
 *  Parameters     : client_id, ms_cookie
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
static STATUS SVM_SetPlayToHttpMsCookie(ULONG client_id, void *ms_cookie)
{
    SVM_CLIENT_PARAMS client_params;
    STATUS  status = NOT_OK;

    client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_MS_COOKIE;
    client_params.params.ms_cookie = ms_cookie;
    status = SVM_ClientSetInfo(client_id, &client_params);

    return status;
}

#if !defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
/*******************************************************************************
 *
 *  Function Name : SVM_GetContextIDByUriType
 *  Description   : This function creates a new context based on the URI type and
 *                  returns the context id
 *
 *  Parameters     : uri_type[in] - URI type specifying whether it is a streaming/transfer request
 *                 : context_id[out] - Context id created will be copied in this
 *  Changes        : None
 *  Returns        : OK - if succesfully created the context
 *                 : NOT_OK - Failed to created the context
 ******************************************************************************/

 STATUS SVM_GetContextIDByUriType(UMS_DM_CONTAINER_TYPE  container_type,
                                     UMS_DM_PVR_URI_TYPE uri_type,
                                 CONTEXT_ID *context_id)
{
    STATUS ret_status = NOT_OK;
    CONTEXT_GROUP context_group = CONTEXT_GROUP_UNDEFINED;

    switch (container_type)
    {
        case UMS_DM_CONTAINER_TYPE_PVR:

            switch(uri_type)
            {
                case UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING:
                     context_group = CONTEXT_GROUP_CONTENT_STREAMING;
                     break;

                case UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER:
                     context_group = CONTEXT_GROUP_CONTENT_TRANSFER;
                     break;

                default:
                    break;
            }
            break;

        case UMS_DM_CONTAINER_TYPE_TUNER:
            if (uri_type == UMS_DM_TUNER_URI_TYPE_LIVE_STREAMING)
            {
                context_group = CONTEXT_GROUP_CONTENT_STREAMING;
            }
            break;

        default:
             break;
    }

    if (context_group != CONTEXT_GROUP_UNDEFINED)
    {
        ret_status = CONTEXT_GetFreeContext(context_group,
                                            context_id);
    }

    return ret_status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : SVM_SetPlayToHttpCommonContextParams
 *  Description   : Sets the common context parameters
 *
 *  Parameters     : play_to_http_context[OUT] - context to update
 *  Changes        :
 *  Returns        : None
 *
 ******************************************************************************/

void SVM_SetPlayToHttpCommonContextParams(CONTEXT *play_to_http_context)
{
    play_to_http_context->component_context.b_audio_allowed    = TRUE;
    play_to_http_context->component_context.b_start_dsmcc      = FALSE;
    play_to_http_context->component_context.b_start_subtitle   = FALSE;
    play_to_http_context->component_context.b_start_teletext   = FALSE;
    play_to_http_context->b_primary = TRUE;
    play_to_http_context->display_context.b_apply_aspect_ratio = FALSE;
}

#if !defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)
/*******************************************************************************
 *
 *  Function Name : SVM_SetContextParamsBasedOnUriType
 *  Description   : Updates the context parameters based on the URI type
 *
 *  Parameters     : client_id[IN] - Client id
 *                   uri_extract[IN] - URI extract carrying the URI Info
 *                   play_to_http_context[OUT] - context to update
 *  Changes        :
 *  Returns        : OK - Success
 *                   NOT_OK -Failure
 *
 ******************************************************************************/

STATUS SVM_SetContextParamsBasedOnUriType(ULONG client_id,
                                                UMS_DM_URI_EXTRACT  *uri_extract,
                                                CONTEXT *play_to_http_context)
{
    STATUS status = NOT_OK;

    do
    {
        if (uri_extract->uri_type == UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING)
        {
            play_to_http_context->player_context.param.streaming.client_id = client_id;
            play_to_http_context->transcoder_context.transcoding_profile_id = uri_extract->extract.content_streaming.profile_id;

            status = CU_CreateContentIdentifier(
                                CU_CONTENT_SOURCE_LOCAL,
                                CU_CONTENT_TYPE_PVR,
                                &uri_extract->extract.content_streaming.program_id,
                                (UBYTE *)play_to_http_context->player_context.param.streaming.source_content_id,
                                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            if (status != OK)
            {
                PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SetContextParamsBasedOnUriType",
                                         "Making Content Identifier for program 0x%X Failed",
                                         uri_extract->extract.content_streaming.program_id));
                break;
            }
        }
        else if (uri_extract->uri_type == UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER)
        {
            play_to_http_context->player_context.param.transfer.client_id = client_id;

            status = CU_CreateContentIdentifier(
                                CU_CONTENT_SOURCE_LOCAL,
                                CU_CONTENT_TYPE_PVR,
                                &uri_extract->extract.content_transfer.program_id,
                                (UBYTE *)play_to_http_context->player_context.param.transfer.source_content_id,
                                MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            if (status != OK)
            {
                PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SetContextParamsBasedOnUriType",
                                         "Making Content Identifier for program 0x%X Failed",
                                         uri_extract->extract.content_transfer.program_id));
                break;
            }
         }
         else if (uri_extract->uri_type == UMS_DM_TUNER_URI_TYPE_LIVE_STREAMING )
         {
             SERVICE_REF serv_ref;
             play_to_http_context->player_context.param.streaming.client_id = client_id;
             serv_ref.original_network_id = uri_extract->extract.live_streaming.nw_id;
             serv_ref.transport_stream_id = uri_extract->extract.live_streaming.ts_id;
             serv_ref.service_id = uri_extract->extract.live_streaming.ser_id;
             play_to_http_context->transcoder_context.transcoding_profile_id = 1;



             status = CU_CreateContentIdentifier(
                                 CU_CONTENT_SOURCE_LOCAL,
                                 CU_CONTENT_TYPE_SERVICE,
                                 &serv_ref,
                                 (UBYTE *)&play_to_http_context->player_context.param.streaming.source_content_id,
                                 MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
             if (status != OK)
             {
                 PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                          "Making Content Identifier for Live URI"));

                 break;
             }
         }
         else
         {
            /* Can't come here */
            break;
        }

        status = OK;

    }while(0);

    return status;
}
#endif

/*******************************************************************************
 *
 *  Function Name : SVM_SetPlayToHttpDRMSessionID
 *  Description   : This function sets the DRM Session ID in the client
 *
 *  Parameters     : client_dev_id, drm_session_id
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
static STATUS SVM_SetPlayToHttpDRMSessionID(ULONG client_id, ULONG drm_session_id)
{
    SVM_CLIENT_PARAMS client_params;
    STATUS  status = NOT_OK;

    client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_DRM_SESSION_ID;
    client_params.params.drm_session_id = drm_session_id;
    status = SVM_ClientSetInfo(client_id, &client_params);

     return status;
}

/*******************************************************************************
 *
 *  Function Name : ActionInitiatePlayToHttp
 *  Description   : dispatches the Initiate play to http request.
 *
 *
 *
 *  Parameters     : payload
 *  Changes        :
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS ActionInitiatePlayToHttp(void *payload)
{
    STATUS          status = NOT_OK;
#if !defined(ENABLE_VWS_SUPPORT) || defined(ENABLE_TRANSCODING_OVER_UPNP)

    static char play_to_http_uri[SVM_PLAY_TO_HTTP_URL_MAX_LENGTH];
    ULONG       drm_session_id = 0;
    CONTEXT_ID context_id = CONTEXT_ID_INVALID;
    CONTEXT     *play_to_http_context = NULL;
    SYSTEM_STATUS   sys_status;

    char    *http_header_value;
    size_t  http_header_value_len;

    size_t  client_ipaddr_len = SVM_REMOTE_DEVICE_IP_MAX_LENGTH;
    size_t  uri_len = SVM_PLAY_TO_HTTP_URL_MAX_LENGTH;

    UMS_DM_URI_EXTRACT  uri_extract;
    ULONG client_id;
    SVM_REMOTE_DEVICE new_remote_device = {{0},{0}};

    PL_REQUEST_START_CONTENT_STREAMING  pl_content_streaming;
    PL_REQUEST_START_CONTENT_TRANSFER pl_content_transfer;
    void *pld = NULL;
    ULONG event = 0;

    SVM_PL_INITIATE_PLAY_TO_HTTP   *play_to_http_pl;
    MS_STATUS  ms_error = MS_STATUS_OK;

    do
    {
        play_to_http_pl    = (SVM_PL_INITIATE_PLAY_TO_HTTP *)payload;

        PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                        "Processing Req Http Connection 0x%X, cookie 0x%X",
                        play_to_http_pl->http_connection,
                        play_to_http_pl->cookie));

        /* Get the URI Length. */
        sys_status  = HTTPSERVER_API_GetUri(
                            play_to_http_pl->http_connection,
                            (char *)NULL,
                            &uri_len);


        if (uri_len > SVM_PLAY_TO_HTTP_URL_MAX_LENGTH)
        {
            /* Maximum number of transcoding context reached. */
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                            "[CONTENT STREAMING/ CONTENT TRANSFER] URI Length %u Too Long. Max Length %u",
                            uri_len,
                            SVM_PLAY_TO_HTTP_URL_MAX_LENGTH));
            ms_error = MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG;
            break;
        }

        /* Get the URI. */
        sys_status  = HTTPSERVER_API_GetUri(
                            play_to_http_pl->http_connection,
                            (char *)play_to_http_uri,
                            &uri_len);

        if (sys_status != HTTPSERVER_API_STATUS_OK)
        {
            /* Failed to get the URI. */
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Failed to get URI with HTTP Connection 0x%X",
                                     play_to_http_pl->http_connection));
            ms_error = MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST;
            break;
        }

        status = UMS_DM_MW_IF_ParseUri(
                        (UBYTE *)play_to_http_uri,
                        &uri_extract);

        if (status != OK)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Data extraction from URI failed"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST;
            break;
        }

        /* Get a free context based on the URI type. */
         status = SVM_GetContextIDByUriType(uri_extract.container_type,
                                            uri_extract.uri_type,
                                            &context_id);

        if (status != OK)
        {
            /* Maximum number of transcoding context reached. */
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Maximum number of transcoding context reached"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE;
            break;
        }

#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
        if ((uri_extract.uri_type != UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING) || (CA_IsSAC4ValidationRequired() == TRUE))
#endif /* ENABLE_FACTORY_CARD_STREAMING_SUPPORT */
        {

            http_header_value       = NULL;
            http_header_value_len   = 0;

            /* Read the SAC 4.1 DRM Session ID */
            sys_status = HTTPSERVER_API_GetHeaderValue(
                                        play_to_http_pl->http_connection,
                                        SVM_PLAY_TO_HTTP_HEADER_SESSION_ID,
                                        &http_header_value,
                                        &http_header_value_len);

            if (sys_status != HTTPSERVER_API_STATUS_OK)
            {
                PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                         "[CONTENT STREAMING/ CONTENT TRANSFER] Reading SAC 4.1 DRM Session ID from http headers failed"));
                ms_error = MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED;
                break;
            }

            /* SAC 4.1 DRM Session ID is expected in hexadecimal. */
            drm_session_id = strtol(http_header_value, NULL, 16);

            status = SvmValidateDRMSessionID(drm_session_id);

            if (status != OK)
            {
                PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                         "[CONTENT STREAMING/ CONTENT TRANSFER] SAC 4.1 DRM Session ID Validation failed"));
                ms_error = MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED;
                break;
            }
        }
#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
        else
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "SAC 4.1 DRM Session ID Not Validated"));

        }
#endif /* ENABLE_FACTORY_CARD_STREAMING_SUPPORT */

        http_header_value       = NULL;
        http_header_value_len   = 0;


        /* Read the Device Friendly Name */
        sys_status = HTTPSERVER_API_GetHeaderValue(
                                    play_to_http_pl->http_connection,
                                    SVM_PLAY_TO_HTTP_HEADER_CLIENT_FRIENDLY_NAME,
                                    &http_header_value,
                                    &http_header_value_len);

        if (sys_status == HTTPSERVER_API_STATUS_OK)
        {
            memcpy(&new_remote_device.dev_name, http_header_value, http_header_value_len);
        }
        else
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "Reading Device Friendly Name from http headers failed"));

        }


        /* Read the Client's IP Address. */
        sys_status = HTTPSERVER_API_GetDestIpAddr(
                                play_to_http_pl->http_connection,
                                (char *)new_remote_device.dev_ip,
                                client_ipaddr_len);

        if (sys_status != HTTPSERVER_API_STATUS_OK)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Reading Destination IP Address failed"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;
        }

        /* Store the Client Device */
        status = SVM_AddPlayToHttpClient(
                                        &new_remote_device,
                                        &client_id);

        if (status != OK)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Adding a new client device failed"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;
        }

        status = CONTEXT_GetContextByID(
                            context_id,
                            &play_to_http_context);

        if (status != OK)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Reading Content %u from context store failed",
                                     context_id));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;
        }

        SVM_SetPlayToHttpCommonContextParams(play_to_http_context);

        status = SVM_SetContextParamsBasedOnUriType(client_id, &uri_extract,
                                                    play_to_http_context);

        if (status != OK)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Updating context params failed",
                                     context_id));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;
        }

        if (uri_extract.uri_type == UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING] Requesting App",
                                     context_id));
            pl_content_streaming.context_id = context_id;
            memcpy(
                  pl_content_streaming.content_id,
                  play_to_http_context->player_context.param.streaming.source_content_id,
                  MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            event = EV_REQUEST_START_CONTENT_STREAMING;
            pld  = (void *)&pl_content_streaming;
        }
        else if (uri_extract.uri_type == UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT TRANSFER] Requesting App",
                                     context_id));
            pl_content_transfer.context_id = context_id;
            pl_content_transfer.offset = 0;
            memcpy(pl_content_transfer.content_id,
                   play_to_http_context->player_context.param.transfer.source_content_id,
                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            event = EV_REQUEST_START_CONTENT_TRANSFER;
            pld  = (void *)&pl_content_transfer;
        }
        else if(uri_extract.uri_type == UMS_DM_TUNER_URI_TYPE_LIVE_STREAMING)
        {

            pl_content_streaming.context_id = context_id;

            memcpy(
               pl_content_streaming.content_id,
               play_to_http_context->player_context.param.streaming.source_content_id,
               MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

            event = EV_REQUEST_START_CONTENT_STREAMING;
            pld  = (void *)&pl_content_streaming;

        }
        else
        {
            /* Should not come here */
        }

        status = SendToAppNotificationHandler(event,
                                              pld);

        if (status != OK)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Requesting App failed with %u",
                                     status));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;
        }

        sys_status = HTTPSERVER_API_GetPath(
                        play_to_http_pl->http_connection,
                        &http_header_value,
                        &http_header_value_len);

        if (sys_status != HTTPSERVER_API_STATUS_OK)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Getting Path Failed"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;
        }

        strncpy(
                (char *)play_to_http_uri,
                http_header_value,
                SVM_PLAY_TO_HTTP_URL_MAX_LENGTH);
        play_to_http_uri[SVM_PLAY_TO_HTTP_URL_MAX_LENGTH - 1] = 0;


        status = SVM_SetPlayToHttpUri(
                            client_id,
                            play_to_http_uri);


        if (status != OK)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Setting Streaming URI failed"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;
        }

        status = SVM_SetPlayToHttpMsCookie(
                            client_id,
                            play_to_http_pl->cookie);

        if (status != OK)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Setting Ms Cookie Failed"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;
        }

        status = SVM_SetPlayToHttpDRMSessionID(
                            client_id,
                            drm_session_id);

        if (status != OK)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "ActionInitiatePlayToHttp",
                                     "[CONTENT STREAMING/ CONTENT TRANSFER] Setting Streaming URI failed"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;
        }

        status = OK;

    }while(0);

    if ((sys_status != HTTPSERVER_API_STATUS_OK)||(status != OK))
    {
        (void)CONTEXT_FreeContext(context_id);
        (void)SVM_RemovePlayToHttpClient(client_id);

        (void)MS_NotifyNetworkClientRequestStatus(
                                play_to_http_pl->cookie,
                                ms_error);
 }
#endif
    return status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_GetContentStreamingInfo
 *  Description   : Gives the content streaming information
 *
 *
 *
 *  Parameters     : connection, streaming_info
 *  Changes        : streaming_info
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_GetContentStreamingInfo(XCONNECTION xconnection, PLAYBACK_STREAMING_INFO *streaming_info)
{
    SVM_CLIENT_PARAMS client_params;
    SVM_REMOTE_DEVICE *client_dev;
    CONTEXT *pcontext = NULL;
    STATUS  ret_status = NOT_OK;

    PLAY_TO_HTTP_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SVM_GetContentStreamingInfo",
                             "xconnection = %d",xconnection));

    if (CONTEXT_GetContextByXconnection(xconnection, &pcontext) == OK)
    {
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID;

        XCGetLock();

        if(SVM_ClientGetInfo(pcontext->player_context.param.streaming.client_id, &client_params)== OK)
        {
            if (SVM_GetRemoteDeviceInfo(client_params.params.remote_device_id,
                                       &client_dev) == OK)
            {
                streaming_info->ip_addr = &client_dev->dev_ip[0];
                client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_CONTENT_URI;

                if(SVM_ClientGetInfo(pcontext->player_context.param.streaming.client_id, &client_params)== OK)
                {
                    streaming_info->content_uri = client_params.params.content_uri;
                    ret_status = OK;
                }
            }
        }

        XCFreeLock();
    }
    PLAY_TO_HTTP_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "SVM_GetContentStreamingInfo",
                      "ip_addr = %s streaming_info->content_uri = %s ret_status = %d",
                      streaming_info->ip_addr,streaming_info->content_uri,ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_GetContentTransferInfo
 *  Description   : Gives the content transfer information
 *
 *
 *
 *  Parameters     : connection, transfer_info
 *  Changes        : transfer_info
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_GetContentTransferInfo(XCONNECTION xconnection, PLAYBACK_TRANSFER_INFO *transfer_info)
{
    SVM_CLIENT_PARAMS client_params;
    SVM_REMOTE_DEVICE *client_dev = NULL;
    CONTEXT *pcontext = NULL;
    STATUS  ret_status = NOT_OK;

    PLAY_TO_HTTP_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "SVM_GetContentTransferInfo",
                             "xconnection = %d",xconnection));


    if (CONTEXT_GetContextByXconnection(xconnection, &pcontext) == OK)
    {
        XCGetLock();

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID;
        if(SVM_ClientGetInfo(pcontext->player_context.param.transfer.client_id, &client_params)== OK)
        {
            if (SVM_GetRemoteDeviceInfo(
                                client_params.params.remote_device_id,
                                &client_dev) == OK)
            {
                transfer_info->ip_addr = &client_dev->dev_ip[0];

                client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_CONTENT_URI;

                if(SVM_ClientGetInfo(pcontext->player_context.param.transfer.client_id, &client_params)== OK)
                {
                    transfer_info->content_uri = client_params.params.content_uri;
                    ret_status = OK;
                }
            }
        }

        XCFreeLock();
    }
    PLAY_TO_HTTP_MSG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "SVM_GetContentTransferInfo",
                      "ip_addr = %s streaming_info->content_uri = %s ret_status = %d",
                      transfer_info->ip_addr,transfer_info->content_uri,ret_status));

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_GetDRMSessionIDByXconnection
 *  Description   : Gives the SAC 4.1 DRM session id associated with an xconnection
 *
 *
 *
 *  Parameters     : xconnection, drm_session_id
 *  Changes        : drm_session_id
 *  Returns        : STATUS
 *
 ******************************************************************************/
STATUS SVM_GetDRMSessionIDByXconnection(XCONNECTION xconnection, ULONG *drm_session_id)
{
    SVM_CLIENT_PARAMS client_params;
    CONTEXT *pcontext = NULL;
    STATUS  ret_status = NOT_OK;

    if (CONTEXT_GetContextByXconnection(xconnection, &pcontext) == OK)
    {
        XCGetLock();

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_DRM_SESSION_ID;
        if(SVM_ClientGetInfo(pcontext->player_context.param.streaming.client_id, &client_params)== OK)
        {
            *drm_session_id = client_params.params.drm_session_id;
            ret_status = OK;
        }
        XCFreeLock();
    }


    PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_GetDRMSessionIDByXconnection",
                    "SAC 4 Session ID 0x%X, xconnection %u status %u",
                    *drm_session_id,
                    xconnection,
                    ret_status));

    return ret_status;
}

/*********************************************************************************
* Function: APIGetRemoteClientInfo
*********************************************************************************/
/*!
*
* \brief             This API will get the remote device information based on
*                    the passed client id.
*
* \param            IN: remote_client_id: Client id for which information is
*                       required
*                   OUT: client_info:     Remote client information
*
* \return       : STATUS:
*                : OK                : Successful call
*                : INVALID_PARAMETER : If input parameters are not valid
*                : NOT_OK            : Not Successful
*
*********************************************************************************/
STATUS APIGetRemoteClientInfo(ULONG remote_client_id, REMOTE_CLIENT_INFO *client_info)
{
    SVM_REMOTE_DEVICE *client_dev = NULL;
    STATUS  ret_status = NOT_OK;
    SVM_CLIENT_PARAMS client_params;

    PLAY_TO_HTTP_MSG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "APIGetRemoteClientInfo",
                      "remote_client_id = %lu client_info = %p",
                      remote_client_id, client_info));

    if (client_info != NULL)
    {
        XCGetLock();

        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID;
        ret_status = SVM_ClientGetInfo(remote_client_id, &client_params);

        if (ret_status == OK)
        {
            ret_status = SVM_GetRemoteDeviceInfo(
                            client_params.params.remote_device_id,
                            &client_dev);

            if (ret_status == OK)
            {
                memcpy (
                    client_info->dev_ip,
                    client_dev->dev_ip,
                    REMOTE_DEVICE_IP_MAX_LENGTH);

                memcpy (
                    client_info->dev_name,
                    client_dev->dev_name,
                    REMOTE_DEVICE_NAME_MAX_LENGTH);
            }
        }

        XCFreeLock();
    }
    else
    {
        ret_status = INVALID_PARAMETER;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : SvmConvertCoreCommonErrorToMsStatus
 *  Description   : Converts all core errors to corresponding MS_STATUS
 *                  Currently SVM is reporting errors to MS only in
 *                  Content Streaming and Content Transfer use cases
 *
 *
 *  Parameters     : error_code, ms_status
 *  Changes        : ms_status
 *  Returns        : none
 *
 ******************************************************************************/
void SvmConvertCoreCommonErrorToMsStatus(ULONG error_code, MS_STATUS *ms_status)
{
    switch(error_code)
    {
        case XCON_STOP_REASON_DECODER_NOT_AVAILABLE:
        case XCON_STOP_REASON_RESOURCE_NOT_AVAILABLE:
        case REMOTE_ACTION_ERROR_RESOURCE_NOT_AVAILABLE:
        case REMOTE_ACTION_ERROR_DECODER_NOT_AVAILABLE:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE;
            break;

        case XCON_STOP_REASON_DRM_PLAYBACK_NOT_ALLOWED:
        case XCON_STOP_REASON_CONTENT_NOT_AUTHORISED:
        case XCON_STOP_REASON_DRM_ACCESS_DENIED:
        case XCON_STOP_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
        case XCON_STOP_REASON_DRM_NOT_ENTITLED:
        case XCON_STOP_REASON_DRM_ENTITLEMENT_EXPIRED:
        case XCON_STOP_REASON_DRM_IDENTITY_RENEWAL_FAILED:
        case XCON_STOP_REASON_DRM_SERVER_COMMUNICATION_FAILED:
        case XCON_STOP_REASON_DRM_SERVER_COMMUNICATION_TIMEDOUT:
        case XCON_STOP_REASON_DRM_CONCURRENCY_ERROR:
        case XCON_STOP_REASON_DRM_DOMAIN_RESTRICTED:
        case REMOTE_ACTION_ERROR_CONTENT_UNAUTHORIZED:
        case XCON_STOP_REASON_CA_DESCRAMBLING_NOT_ALLOWED:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED;
            break;

        case REMOTE_ACTION_ERROR_CONTENT_NOT_FOUND:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
            break;

        case REMOTE_ACTION_ERROR_INVALID_CARD:
        case REMOTE_ACTION_ERROR_CARD_NOT_INSERTED:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD;
            break;

        case XCON_STOP_REASON_FEATURE_DISABLED:
        case REMOTE_ACTION_ERROR_FEATURE_DISABLED:
            *ms_status = MS_STATUS_FEATURE_DISABLED;
            break;

        case XCON_STOP_REASON_FILE_ERROR:
        case XCON_STOP_REASON_PROGRAM_FAILED:
        case XCON_STOP_REASON_META_DATA_CORRUPTED:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;

        case XCON_STOP_REASON_DRM_LICENSE_TEMPLATE_ERROR:
        case XCON_STOP_REASON_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
        case XCON_STOP_REASON_DRM_SUBLICENSE_MISSING:
        case XCON_STOP_REASON_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT:
        case XCON_STOP_REASON_NETWORK_CONNECTION_FAILED:
        case XCON_STOP_REASON_NETWORK_DOWN:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;
            break;

        case XCON_STOP_REASON_RUNTIME_DEVICE_ERROR:
        case XCON_STOP_REASON_DEVICE_CONFIGURATION_FAILED:
            /* This is temporary. New MS error code will be defined later. */
            *ms_status = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;


        case XCON_STOP_REASON_INVALID_CARD:
        case XCON_STOP_REASON_CARD_NOT_INSERTED:
            /* This is temporary. New MS error code will be defined later. */
            *ms_status = MS_STATUS_NETWORK_IP_ERR_CA_BAD_CARD;
            break;

        case XCON_STOP_REASON_CARD_REMOVED:
        	*ms_status = MS_STATUS_SMART_CARD_REMOVED;
			break;


        case XCON_STOP_REASON_STOPPED_FOR_SCANNING:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;

        case XCON_STOP_REASON_THERMAL_SHUTDOWN:
            *ms_status = MS_STATUS_THERMAL_SHUTDOWN_STARTED;
            break;

        case XCON_STOP_REASON_STOPPED_FOR_SOFTWARE_UPDATE:
            *ms_status = MS_STATUS_SW_UPDATE_STARTED;
            break;

        case XCON_STOP_REASON_HDD_DOWN:
            *ms_status = MS_STATUS_HDD_FORMAT_STARTED;
            break;

        default:
            *ms_status = MS_STATUS_OK;
            break;
    }
}

/*******************************************************************************
 *
 *  Function Name : SVM_NotifyPlayToHttpError
 *  Description   : Nofities the error on an play to http xconnection
 *
 *
 *
 *  Parameters     : xcon, error_code
 *  Changes        : None
 *  Returns        : None
 *
 ******************************************************************************/
void SVM_NotifyPlayToHttpError(XCONNECTION xcon, ULONG error_code)
{
    MS_STATUS   ms_status;

	/* ULive02231461[CONTENT STREAMING] Unexpected HTTP response received when the same CD requesting for a different Content */
	if (error_code != XSTATUS_OK)
	{
		/* MS is not relying on middleware in success cases. */
	    SvmConvertCoreCommonErrorToMsStatus(error_code, &ms_status);
	    MS_NotifyNetworkClientConnectionStatus(xcon, ms_status);

	    PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_NotifyPlayToHttpError",
	                    "[CONTENT STREAMING/ CONTENT TRANSFER] Notify Network Client Connection Status xconn %u error_code %u ms_status %u",
	                    xcon,
	                    error_code,
	                    ms_status));
	}
}

/*******************************************************************************
 *
 *  Function Name : SVM_NotifyPlayToHt	tpStartError
 *  Description   : Nofities the error in processing a play to http request
 *
 *
 *
 *  Parameters     : client_id, error_code
 *  Changes        : None
 *  Returns        : None
 *
 ******************************************************************************/
void SVM_NotifyPlayToHttpStartError(ULONG client_id, ULONG error_code)
{
    STATUS status;
    MS_STATUS   ms_status;
    SVM_CLIENT_PARAMS client_params;

    XCGetLock();

    client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_MS_COOKIE;
    status = SVM_ClientGetInfo(client_id, &client_params);

    XCFreeLock();

    if (status == OK)
    {
        SvmConvertCoreCommonErrorToMsStatus(error_code, &ms_status);

        PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_NotifyPlayToHttpError",
                    "[CONTENT STREAMING/ CONTENT TRANSFER] Notify Network Client Request Status error_code %u ms_status %u",
                    error_code,
                    ms_status));
        (void)MS_NotifyNetworkClientRequestStatus(
                                client_params.params.ms_cookie,
                                ms_status);
    }
}
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY)


/*******************************************************************************
 *
 *  Function Name : SVM_SetPlayToHttpCommonContextParams
 *  Description   : Sets the common context parameters
 *
 *  Parameters     : play_to_http_context[OUT] - context to update
 *  Changes        :
 *  Returns        : None
 *
 ******************************************************************************/

void SVM_SetPlayToHttpContextParams(ULONG client_id, ULONG profile_id, UBYTE* content_identifier, CONTEXT *play_to_http_context)
{
    play_to_http_context->component_context.b_audio_allowed    = TRUE;
    play_to_http_context->component_context.b_start_dsmcc      = FALSE;
    play_to_http_context->component_context.b_start_subtitle   = FALSE;
    play_to_http_context->component_context.b_start_teletext   = FALSE;
    play_to_http_context->b_primary = TRUE;
    play_to_http_context->display_context.b_apply_aspect_ratio = FALSE;


    play_to_http_context->player_context.param.streaming.client_id = client_id;
    play_to_http_context->transcoder_context.transcoding_profile_id = profile_id;

    strncpy((char *)play_to_http_context->player_context.param.streaming.source_content_id,
            (char *)content_identifier,
            strlen(content_identifier) +1);


    PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "SVM_SetPlayToHttpContextParams",
                             "Contetn IDentifier formed is:[%s]",
                             content_identifier));
}
/*******************************************************************************
 *
 *  Function Name : CORE_MsNetworkClientListenerCB
 *  Description   : This function is Callback listener. It is registered with MS
 *                  MS will call the listener whenever a companion device
 *                  requests play to http of a program stored in hdd.
 *
 *  Parameters     : connection, cookie
 *  Changes        :
 *  Returns        :
 *
 ******************************************************************************/
void CORE_MsNetworkClientListenerCB(HTTPSERVER_API_Connection_t connection, void * cookie)
{
    STATUS  status;
    char http_method[16] = {0};
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    SVM_PL_INITIATE_PLAY_TO_HTTP   msg;

    msg.http_connection = connection;
    msg.cookie          = cookie;
#endif

    XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORE_MsNetworkClientListenerCB",
                      "Entering with Http Connection 0x%X, cookie 0x%X",
                      connection,
                      cookie));



    if ((HTTPSERVER_API_GetMethod(connection, http_method, sizeof(http_method)) != HTTPSERVER_API_STATUS_OK)
        || (strcmp(http_method, "GET") != 0))
    {
        XCONN_LEVEL1_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORE_MsNetworkClientListenerCB",
                        "Un Expected Request 0x%X, cookie 0x%X",
                        connection,
                        cookie));


        /* On Failure notify MS about the failure. */
        MS_NotifyNetworkClientRequestStatus(cookie, MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST);
    }
    else
    {
        /*route through hnsm for any kind iof request for media gateway profuile*/
#ifdef ENABLE_MEDIA_GATEWAY
        status = SVMHNSM_HandleHorizontalStartRequest( connection, cookie);
#else
        /* Post an event to Service Monitor Task */
        status = OSQEasyPost((void*)&msg,
                            sizeof(SVM_PL_INITIATE_PLAY_TO_HTTP),
                            SVM_EV_QUEUE,
                            OSGetTaskID(),
                            SVM_TASK,
                            SVM_EV_INITIATE_PLAY_TO_HTTP);
#endif

        if (status != OK)
        {
            PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "CORE_MsNetworkClientListenerCB",
                            "MSG Post to SVM Failed with %u",
                            status));
            /* On Failure notify MS about the failure. */
            MS_NotifyNetworkClientRequestStatus(cookie, MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR);
        }
    }
}

/*******************************************************************************
 *
 *  Function Name : COREGetPatPMTContent
 *  Description   : Gets the PAT PMT associated with transcoding
 *
 *
 *  Parameters    : xconnection, pat_pmt
 *  Changes       :
 *
 *  Returns       : HDI_STATUS
 *
 ******************************************************************************/
HDI_STATUS COREGetPatPMTContent(XCONNECTION xconnection, SHIM_MS_PAT_AND_PMT *pat_pmt)
{
    HDI_STATUS ret_status = NOT_OK;
    STATUS  status = OK;
    XCONNTYPE xconn_type;
    CORE_CONNECTION *pcc = NULL;

    XCGetLock();

    status = XCGetCoreConnection(xconnection, &pcc);

    if (status == OK)
    {
        if (pcc->state >= XC_CONFIGURED)
        {
            switch (pcc->conn_type)
            {
#ifdef ENABLE_MEDIA_GATEWAY
                case XCONNTYPE_LIVE_TO_HORIZONTAL_DEVICE:
                case XCONNTYPE_PLAY_DRM_TO_NETWORK:
                {
                     status = NetworkConsumerGetPatPmtForHorizontalDevice(xconnection, pat_pmt);
            }
                break;
#endif /* ENABLE_MEDIA_GATEWAY */
#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
            case XCONNTYPE_TRANSCODE_PLAY_TO_NETWORK:
            case XCONNTYPE_TRANSCODE_PLAY_TO_STORAGE:
            {
                    status = TranscoderGetPSI(pcc->pcons->cons_device.dev_no, pat_pmt);
            }
                break;
#endif
                default:
            {
                PLAY_TO_HTTP_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "COREGetPatPMTContent",
                    "Failed to get PAT PMT xconn_type %d xconnection %d", xconn_type, xconnection));
            }
                break;
            }
        }
    }

    XCFreeLock();

    if (status == OK)
    {
        ret_status = OK;
    }

    return ret_status;
}

/*******************************************************************************
 *
 *  Function Name : SVM_PlayToHttpInit
 *  Description   : This function is initialise the play to http.
 *
 *  Parameters     :
 *  Changes        :
 *  Returns        :
 *
 ******************************************************************************/
void SVM_PlayToHttpInit(void)
{
    /* Resigster the MS Callback listener */
    MS_RegisterNetworkClientListener(CORE_MsNetworkClientListenerCB);
}

#endif /* (ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO) || defined(ENABLE_MEDIA_GATEWAY) */

