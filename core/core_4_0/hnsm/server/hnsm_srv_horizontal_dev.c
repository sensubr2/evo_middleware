/*
    Copyright (c) NDS Limited 2014

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the license that you have entered into with NDS Limited.
    Use of this material without an express license from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>
#include <stdlib.h>

/*xtv include include */
#include "xtvtypes.h"
#include "uplayer.h"

    /* ANSI includes */
#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "apicommon.h"

#include "parambagtypes.h"
#include "parambagapi.h"

#include "navitypes.h"
#include "naviapi.h"

/*cmcf include */
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "systemconfig.h"
#include "device.h"
#include "apisvm.h"
#include "apicontext.h"

/*ssm upnp  include */
#include "system_common.h"
#include "ssm_common.h"
#include "ssm_upnp.h"
#include "ssm_upnp_device.h"

/* Intermodule includes*/
#include "xt_t048.h"
#include "coredbg.h"
#include "ca_core.h"
#include "httpserver_api.h"
#include "content_util.h"
#include "ms.h"
#include "sac_support.h"

/* Component Includes */
#include "coredbg.h"
#include "content_util.h"

#include "svm_remote_device.h"
#include "svm_client.h"
#include "hnsm_api.h"
#include "hnsm_common.h"
#include "hnsm_internal.h"
#include "hnsm_xml.h"
#include "hnsm_mem.h"
#include "hnsm_xml_util.h"
#include "hnsm_srv_list.h"
#include "hnsm_srv.h"
#include "hnsm_srv_util.h"
#include "hnsm_srv_session.h"

#include "hnsm_srv_avt.h"
#include "hnsm_log.h"
#include "hnsm_srv_svm.h"
#include "hnsm_srv_horizontal_dev.h"


#include "sac_support.h"
#include "hnsm_srv_horizontal_dev_request_validator.h"
#include "hnsm_srv_transfer.h"



#define HNSM_HORIZONTAL_HEADER_SESSION_ID            "X-HN-SecureSessionID"
#define HNSM_HORIZONTAL_HEADER_CLIENT_FRIENDLY_NAME  "friendlyName.dlna.org"

#ifdef ENABLE_REF_API_SUPPORT
#define HNSM_PLAY_SESSION_ID                         "playSessionID"
#define HNSM_PLAY_SESSION_ID_VALUE_INDEX             (14)
#define HNSM_HPS_EXTN                                ".hps"
#endif /*ENABLE_REF_API_SUPPORT*/

static BOOLEAN f_content_streaming_feature_state=FALSE;
static BOOLEAN f_sync_n_go_feature_state=FALSE;
static BOOLEAN f_live_streaming_feature_state=FALSE;



extern MS_STATUS MS_NotifyNetworkClientRequestStatus(void * cookie, MS_STATUS  status);

extern void HNSMS_AddHandleToFreedSessionList(ULONG session_handle);

extern void HNSMS_RemoveHandleFromFreedSessionList(ULONG session_handle);

extern STATUS CONTEXT_GetContextByID(CONTEXT_ID context_id, CONTEXT **pcontext);

extern HNSMS_Session *HNSMS_SessionGetStreamingSessionByDeviceIp(_HNSM_IN_ UBYTE *dev_ip_addr, HNSMS_Session* session);

extern ULONG HNSMS_SessionGetNumberOfActiveStreamingClients();

extern ULONG HNSMS_SessionGetNumberOfStreamingSessionsByDeviceIp(_HNSM_IN_ UBYTE *dev_ip_addr);

extern ULONG HNSMS_SessionGetNumberOfTransferSessions();

extern void HNSMS_SetMSErrorInSession(HNSMS_Session *session);

extern void SVM_SetPlayToHttpContextParams(ULONG client_id, ULONG profile_id, UBYTE* content_identifier, CONTEXT *play_to_http_context);

extern STATUS CONTEXT_GetContextByID(CONTEXT_ID context_id, CONTEXT **pcontext);

static HNSM_INT_STATUS HNSMS_FetchURLAndQueryParamFromPayload(_HNSM_IN_ HTTPSERVER_API_Connection_t http_connection,
                                                 _HNSM_OUT_ char* http_uri,
                                                 _HNSM_OUT_ char* http_query_params,
                                                 _HNSM_OUT_ MS_STATUS *ms_error);

static HNSM_INT_STATUS HNSMS_ValidateForSAC4ForHorizontalDevice(_HNSM_IN_ HTTPSERVER_API_Connection_t http_connection, ULONG* drm_session_id);

static HNSM_INT_STATUS HNSMS_FetchIPAddressAndFriendlyName(_HNSM_IN_ HTTPSERVER_API_Connection_t http_connection,
                                                    _HNSM_OUT_ SVM_REMOTE_DEVICE *new_remote_device);


static HNSM_INT_STATUS HNSMS_GetContentIdentifierFromHorizontalURL(_HNSM_IN_OUT_ HNSMS_Session* session, UBYTE* content_identifier);

static HNSM_INT_STATUS HNSMS_StartPlayToHorizontaldevice(_HNSM_IN_ HNSMS_Session* session, UBYTE* content_identifier);

static HNSM_INT_STATUS HNSMS_ProcessHorizontalPlayRequest(_HNSM_IN_OUT_ HNSMS_Session* session ,
                                        _HNSM_IN_ SVM_REMOTE_DEVICE *new_remote_device,
                                        UBYTE* content_identifier);

static STATUS HNSMS_GetLanguagePreference(_HNSM_IN_ UBYTE *url, _HNSM_OUT_ ISO639 *language, UBYTE comp_type);

static HNSMS_Session* HNSMS_HorizontalDeviceFindSessionUsingPlaySessionId(
                                    _HNSM_IN_ HNSMS_SVM_HORIZENTAL_DEVICE_REQ_PAYLOAD *device_req_pl,
                                    MS_STATUS  *ms_error);

#ifdef ENABLE_REF_API_SUPPORT
static STATUS HNSMS_GetPlaySessionHandleFromQuery(_HNSM_IN_ UBYTE *url, _HNSM_OUT_ HNSMS_SESSION_HANDLE *play_ssn_handle);
static STATUS HNSMS_IsRequestForIndexFile(
                        _HNSM_IN_ HNSMS_SVM_HORIZENTAL_DEVICE_REQ_PAYLOAD *device_req_pl,
                        MS_STATUS  *ms_error);
#else
static BOOLEAN HNSMS_CheckIfSessionAllowed(_HNSM_IN_ HNSMS_SVM_HORIZENTAL_DEVICE_REQ_PAYLOAD *device_req_pl);

#endif /*ENABLE_REF_API_SUPPORT*/

/****************************************************************************
*
*  Function Name:  HNSMS_ValidateForSAC4ForHorizontalDevice
*  Description      :This function validates sac 4.1 session for the horizontal device streamign request
*  Parameters    :http_connection: connection identifier on which the request is rcvd
*                       drm_session_id: as read from the http header in the http request
*  Returns       : HNSM status
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMS_ValidateForSAC4ForHorizontalDevice(_HNSM_IN_ HTTPSERVER_API_Connection_t http_connection, ULONG* drm_session_id)
{
    SYSTEM_STATUS sys_status;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    char *http_header_value = NULL;
    size_t http_header_value_len = 0;
    SAC4_JOIN_SESSION_BY_ID_INFO  session_id_info;
    SAC_SESSION_HANDLE session_handle;

    HNSM_DECLARE_FUNCTION(("HNSMS_ValidateForSAC4ForHorizontalDevice"));
    HNSM_LOG_FN_ENTRY();

    do{

        /* Read the SAC 4.1 DRM Session ID */
        if (HTTPSERVER_API_STATUS_OK != (sys_status = HTTPSERVER_API_GetHeaderValue(
                                    http_connection,
                                    HNSM_HORIZONTAL_HEADER_SESSION_ID,
                                    &http_header_value,
                                    &http_header_value_len)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Reading SAC 4.1 DRM Session ID from http headers failed sys_status %d", sys_status));
            break;
        }

        /* SAC 4.1 DRM Session ID is expected in hexadecimal. */
        *drm_session_id = strtol(http_header_value, NULL, 16);

        session_id_info.session_id = *drm_session_id;

        if(CA_VGDRM_STATUS_OK !=  CA_DRM_JoinRunningSessionById(&session_id_info, &session_handle))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,"SAC 4.1 DRM Session ID Validation failed"));
            break;
        }

        (void)CA_DRM_DestroySACSession(SAC_SESSION_TYPE_4_0, session_handle);

        hnsm_status = HNSM_INT_STATUS_OK;

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "SAC 4.1 Validation passed [%d]", *drm_session_id));

       }while(0);

    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

HNSM_INT_STATUS HNSMS_EnableFeature(FEATURE_ID feature, BOOLEAN enabled)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_EnableFeature"));
    HNSM_INT_STATUS status = HNSM_INT_STATUS_OK;

    switch (feature)
    {
        case FEATURE_ID_CONTENT_STREAMING:
            f_content_streaming_feature_state = enabled;
            break;

        case FEATURE_ID_SYNC_AND_GO:
            f_sync_n_go_feature_state = enabled;
            break;

        case FEATURE_ID_LIVE_STREAMING:
            f_live_streaming_feature_state = enabled;
            break;

        default:
            status = HNSM_INT_STATUS_INVALID_PARAMS;
            break;
    }
    return status;
}


static HNSM_INT_STATUS HNSMS_FetchIPAddressAndFriendlyName(_HNSM_IN_ HTTPSERVER_API_Connection_t http_connection,
                                                    _HNSM_OUT_ SVM_REMOTE_DEVICE *new_remote_device)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status;
    char *http_header_value = NULL;
    size_t http_header_value_len = 0;
    size_t client_ipaddr_len = HNSM_REMOTE_DEVICE_IP_MAX_LENGTH;

    HNSM_DECLARE_FUNCTION(("HNSMS_FetchIPAddressAndFriendlyName"));
    HNSM_LOG_FN_ENTRY();

    do
    {
        /* Read the Device Friendly Name */
        sys_status = HTTPSERVER_API_GetHeaderValue(
                                    http_connection,
                                    HNSM_HORIZONTAL_HEADER_CLIENT_FRIENDLY_NAME,
                                    &http_header_value,
                                    &http_header_value_len);

        if (sys_status == HTTPSERVER_API_STATUS_OK)
        {
            memcpy((char *)new_remote_device->dev_name, http_header_value, http_header_value_len);
        }
        else
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Reading Device Friendly Name from http headers failed"));
        }

        /* Read the Client's IP Address. */
        sys_status = HTTPSERVER_API_GetDestIpAddr(
                                http_connection,
                                (char *)new_remote_device->dev_ip,
                                client_ipaddr_len);

        if (sys_status != HTTPSERVER_API_STATUS_OK)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Reading Destination IP Address failed"));
            break;
        }
        hnsm_status = HNSM_INT_STATUS_OK;
    }while(0);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Friendly name [%s] and Ip address [%s] hnsm_status %d",
        new_remote_device->dev_name, new_remote_device->dev_ip , hnsm_status));
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}

static HNSM_INT_STATUS HNSMS_FetchURLAndQueryParamFromPayload(_HNSM_IN_ HTTPSERVER_API_Connection_t http_connection,
                                                 _HNSM_OUT_ char* http_uri,
                                                 _HNSM_OUT_ char* http_query_params,
                                                 _HNSM_OUT_ MS_STATUS *ms_error)
{
    SYSTEM_STATUS   sys_status;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    size_t uri_len = HNSM_URL_MAX_LENGTH;
    char *url_query_params = NULL;
    size_t url_query_params_len = HNSM_URL_QUERY_PARAMS_MAX_LENGTH;
    size_t query_params_size_to_copy = 0;

    HNSM_DECLARE_FUNCTION(("HNSMS_FetchURLAndQueryParamFromPayload"));
    HNSM_LOG_FN_ENTRY();

    do
    {
        /* Get the URI Length. */
        sys_status  = HTTPSERVER_API_GetUri(http_connection,
                                            (char *)NULL,
                                            &uri_len);

        if (sys_status != HTTPSERVER_API_STATUS_OK)
        {
            /* Failed to get the URI. */
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Failed to get URI with HTTP Connection 0x%X",
                                     http_connection));
            *ms_error = MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST;
            break;
        }

        if (uri_len > HNSM_URL_MAX_LENGTH)
        {
            /* Maximum number of Streaming context reached. */
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "URI Length %u Too Long. Max Length %u",
                            uri_len,
                            HNSM_URL_MAX_LENGTH));
            *ms_error = MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG;
            break;
        }

        /* Get the URI. */
        sys_status  = HTTPSERVER_API_GetUri(http_connection,
                                            http_uri,
                                            &uri_len);

        if (sys_status != HTTPSERVER_API_STATUS_OK)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Failed to get URI with HTTP Connection 0x%X",
                                                     http_connection));
            *ms_error = MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST;
            break;
        }

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "URL address [%s] and uri_len %d",
                                             http_uri, uri_len ));

        /* Get the Query Params. */
        sys_status  = HTTPSERVER_API_GetQuery(http_connection,
                                              &url_query_params,
                                              &url_query_params_len);

        if (sys_status != HTTPSERVER_API_STATUS_OK)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Failed to get URI with HTTP Connection 0x%X ,sys_status[%d]",
                                                     http_connection, sys_status));
            *ms_error = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
            break;
        }

        if (url_query_params_len > HNSM_URL_QUERY_PARAMS_MAX_LENGTH)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Query Length   %u Too Long. Max Length %u",
                            url_query_params_len,
                            HNSM_URL_QUERY_PARAMS_MAX_LENGTH));
            *ms_error = MS_STATUS_NETWORK_IP_ERR_REQUESTED_RANGE_NOT_SATISFIABLE;
            break;
        }

        query_params_size_to_copy = url_query_params_len < (HNSM_URL_QUERY_PARAMS_MAX_LENGTH -1) ?\
            url_query_params_len : (HNSM_URL_QUERY_PARAMS_MAX_LENGTH -1);

        strncpy((char *)http_query_params,
                 url_query_params,
                query_params_size_to_copy);
        http_query_params[query_params_size_to_copy] ='\0';

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Query Params http_query_params [%s] "
                                             "and query_Params_size_to_copy [%d]",
                                             http_query_params,
                                             query_params_size_to_copy));
        hnsm_status = HNSM_INT_STATUS_OK;
    }while(0);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "hnsm_status %d", hnsm_status));
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}


/****************************************************************************
*
*  Function Name:  HNSMS_GetContentIdentifierFromHorizontalURL
*  Description      :This function forms the content URL from the request URL
*  Parameters    :session: session on which the request is recevied
*                       content_identifier: OUT: created content identifier
*  Returns       : HNSM status
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMS_GetContentIdentifierFromHorizontalURL(_HNSM_IN_OUT_ HNSMS_Session* session, UBYTE* content_identifier)
{
    UBYTE* skipped_buffer = NULL;
    UBYTE event_ref_params_read = 0;
    SERVICE_REF serv_ref = {0};
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    ULONG program_id;
    UBYTE folder_name[64]; /*Random maximum size of folder name is defined*/
    UBYTE* temp_ptr = NULL;
    UBYTE* skip_string = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_GetContentIdentifierFromHorizontalURL"));

    if (session->src_url != NULL)
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "URL from Horizental device [%s]", session->src_url));

        /*If the request is for LIVE passthrough*/
        if((session->SessionInfo & E_HNSMS_SESSION_INFO_LIVE)
            && ((session->SessionInfo & E_HNSMS_SESSION_INFO_PASSTHRU)
                || (session->SessionInfo & E_HNSMS_SESSION_INFO_TRANSCODE)))
        {
            if(session->SessionInfo & E_HNSMS_SESSION_INFO_PASSTHRU)
            {
                skipped_buffer = (UBYTE *)strstr((const char *)session->src_url, HNSM_HORIZONTAL_DEVICE_PASSTHRU_LIVESTREAM);

                if(skipped_buffer != NULL)
                {
                    event_ref_params_read = sscanf(
                                (char *)skipped_buffer,
                                HNSM_HORIZONTAL_DEVICE_PASSTHRU_LIVESTREAM"%hx.%hx.%hx",
                                &serv_ref.original_network_id,
                                &serv_ref.transport_stream_id,
                                &serv_ref.service_id);
                }
            }
            else
            {
                skipped_buffer = (UBYTE *)strstr((const char *)session->src_url, HNSM_HORIZONTAL_DEVICE_TRANS_LIVESTREAM);
                if(skipped_buffer != NULL)
                {
                    event_ref_params_read = sscanf(
                                (char *)skipped_buffer,
                                HNSM_HORIZONTAL_DEVICE_TRANS_LIVESTREAM"%hx.%hx.%hx",
                                &serv_ref.original_network_id,
                                &serv_ref.transport_stream_id,
                                &serv_ref.service_id);
                }
            }

            if (event_ref_params_read == HNSM_HORIZANATL_DEVICE_SERV_REF_PARAM)
            {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "service_id [%d] ts_id [%d] on_id [%d]",
                            serv_ref.service_id,
                            serv_ref.transport_stream_id,
                            serv_ref.original_network_id));

                if (OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                               CU_CONTENT_TYPE_SERVICE, (void *)&serv_ref, content_identifier,
                               MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
                {
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "content identifier [%s]", content_identifier));
                    status = HNSM_INT_STATUS_OK;
                }
            }
        }
        /*If the request is for PVR passthrough OR If the request is for PVR transcode*/
        else if((session->SessionInfo & E_HNSMS_SESSION_INFO_PVR)
            && ((session->SessionInfo & E_HNSMS_SESSION_INFO_PASSTHRU) || (session->SessionInfo & E_HNSMS_SESSION_INFO_TRANSCODE)))
        {
            if(session->SessionInfo & E_HNSMS_SESSION_INFO_PASSTHRU)
            {
                skip_string = (UBYTE *)HNSM_HORIZONTAL_DEVICE_PASSTHRU_PVRSTREAM;
            }
            else
            {
                skip_string = (UBYTE *)HNSM_HORIZONTAL_DEVICE_TRANS_PVRSTREAM;
            }

            skipped_buffer = (UBYTE *)strstr((const char *)session->src_url, (const char*)skip_string);

            if(skipped_buffer != NULL)
            {
                skipped_buffer += strlen((char*)skip_string);

                temp_ptr = (UBYTE *)strstr((const char*)skipped_buffer, ":");

                /*extact folder name*/
                strncpy((char*)folder_name, (char*)skipped_buffer, temp_ptr - skipped_buffer);
                folder_name[temp_ptr - skipped_buffer] = '\0';

                /* Convert Folder name to Program ID */
                if ((folder_name[0] == 'P') || (folder_name[0] == 'R'))
                {
                    program_id = strtoul((char*)&folder_name[1],NULL, 16);
                }
                else
                {
                    program_id = strtoul((char*)&folder_name[0],NULL, 16);
                }


                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "folder name [%s] program_id[%d]",
                            folder_name, program_id));

                if (OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                           CU_CONTENT_TYPE_PVR, &program_id,
                                           content_identifier,
                                           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
                {
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "content identifier [%s]", content_identifier));
                    status = HNSM_INT_STATUS_OK;
                }
            }
        }
        else if(session->SessionInfo & E_HNSMS_SESSION_INFO_TRANSFER)
        {
            skip_string = (UBYTE *)HNSM_HORIZONTAL_DEVICE_TRANSFER_SYNC_AND_GO;
            skipped_buffer = (UBYTE *)strstr((const char *)session->src_url, (const char*)skip_string);

            if(skipped_buffer != NULL)
            {
                skipped_buffer += strlen((char*)skip_string);

                temp_ptr = (UBYTE *)strstr((const char*)skipped_buffer, ":");

                /*extact folder name*/
                strncpy((char*)folder_name, (char*)skipped_buffer, temp_ptr - skipped_buffer);
                folder_name[temp_ptr - skipped_buffer] = '\0';

                /* Convert Folder name to Program ID */
                if ((folder_name[0] == 'P') || (folder_name[0] == 'R')) //?
                {
                    program_id = strtoul((char*)&folder_name[1],NULL, 16);
                }
                else
                {
                    program_id = strtoul((char*)&folder_name[0],NULL, 16);
                }

                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "folder name [%s] program_id[%d]",
                            folder_name, program_id));

                if (OK == CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL, //?
                                           CU_CONTENT_TYPE_PVR, &program_id,
                                           content_identifier,
                                           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)) //?
                {
                    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "content identifier [%s]", content_identifier));
                    status = HNSM_INT_STATUS_OK;
                }
            }
        }

    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return  status [%d]", status));
    return status;
}


/****************************************************************************
*
*  Function Name:  HNSMS_StartPlayToHorizontaldevice
*  Description      :This function sets the player parameters depending on the request type and starts the uplayer
*  Parameters    :session: session on which the request is recevied
*                       content_identifier: content identifier as understood by uplayer
*  Returns       : HNSM status
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMS_StartPlayToHorizontaldevice(_HNSM_IN_ HNSMS_Session* session, UBYTE* content_identifier)
{
    STATUS plyr_status =ERROR;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    PLAYER_SESSION_START_PARAM start_params;

    HNSM_DECLARE_FUNCTION(("HNSMS_StartPlayToHorizontaldevice"));

    start_params.play_type = PLAYER_TYPE_STREAMING;

    /*if the request is for transcoding*/
    if(session->SessionInfo & E_HNSMS_SESSION_INFO_TRANSCODE)
    {
        start_params.destnDevType = PLAYER_DESTINATION_DEVICE_TYPE_HORIZINTAL_WITH_TRANSCODING;
    }
    else
    {
        start_params.destnDevType = PLAYER_DESTINATION_DEVICE_TYPE_HORIZINTAL_WITHOUT_TRANSCODING;
    }

    start_params.context_id = session->context_id;
    memcpy((UBYTE *)start_params.content_id,
            content_identifier, MAX_CONENTID_STRING_SIZE);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,": Calling PLAYER_StartSession with context id = %d and session handled %d",
        session->context_id, session->SessionHandle));

    plyr_status = PLAYER_StartSession(start_params, &session->player_session_handle);

    if ((plyr_status == PLAYER_STATUS_OK) || (plyr_status == PLAYER_STATUS_ASYNCHRONOUS))
    {
        hnsm_status = HNSM_INT_STATUS_OK;
        HNSMS_UpdateSessionState(session ,E_HNSMS_SESSION_STATE_STARTING) ;
    }
    else
    {
        session->notify_ms_session_cancelled = XTRUE;
        HNSMS_ConvertPlayerErrorToMsStatus(plyr_status, &session->ms_error);
        session->player_session_handle = PLAYER_INVALID_SESSION_HANDLE;
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"PLAYER_StartSession returns status = %d, "
        "session_handle = %d", plyr_status, session->player_session_handle));
    return hnsm_status;
}

static HNSM_INT_STATUS HNSMS_ProcessHorizontalPlayRequest(
                                        _HNSM_IN_OUT_ HNSMS_Session* session ,
                                        _HNSM_IN_ SVM_REMOTE_DEVICE *new_remote_device,
                                        _HNSM_IN_ UBYTE* content_identifier)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    STATUS plyr_status =ERROR;
    HNSMS_Session *OldSession = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_ProcessHorizontalPlayRequest"));

    /*only if the request is for streaming*/
    /* If one streaming is already active from the same device, then stop the previous
    streaming and start the new streaming */
    if(!(session->SessionInfo & E_HNSMS_SESSION_INFO_TRANSFER))
    {
        OldSession = (HNSMS_Session *)HNSMS_SessionGetStreamingSessionByDeviceIp((UBYTE*)new_remote_device->dev_ip, session);
    }

    if (NULL != OldSession)
    {
        /*this usecasewill come only for ref if playsesison was created but DLNA MT was not recevied*/
        if(OldSession->hnsms_session_state == E_HNSMS_SESSION_STATE_UNDEFINED)
        {
#ifdef ENABLE_REF_API_SUPPORT
            /*free the old session completely since the request form same
            client has come on new session and start new immediately*/
            HNSMS_AddHandleToFreedSessionList(OldSession->SessionHandle);
#endif
            HNSMS_SessionFree(OldSession);

            hnsm_status = HNSMS_StartPlayToHorizontaldevice(session, content_identifier);
        }
        /*starting pending, startiung or started or stopped*/
        else if(OldSession->hnsms_session_state != E_HNSMS_SESSION_STATE_STOPING)
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,": Calling PLAYER to stop old session "
                "with player handle %d SessionHandle = %d old session state [%d]",
                OldSession->player_session_handle,
                OldSession->SessionHandle,
                OldSession->hnsms_session_state));

            /*keep the keepalive timer ticking*/

            if (PLAYER_STATUS_OK == (plyr_status = PLAYER_StopSession(OldSession->player_session_handle,
                PLAYER_STOP_MODE_DEFAULT, (LONG)PLAYER_ERROR_REASON_OK)))
            {
                /*Mark the flag as TRUE , MS need error code "Cancelled" when session is closed
                  without callings the MS_OpenItem . Otherwise URL entry is never cleared seamlessly*/
                if (OldSession->hnsms_session_state < E_HNSMS_SESSION_STATE_STARTED)
                {
                    OldSession->ms_error = MS_STATUS_OPERATION_CANCELED;
                    OldSession->notify_ms_session_cancelled = TRUE;
                }
                HNSMS_UpdateSessionState(OldSession ,E_HNSMS_SESSION_STATE_STOPING);

                HNSMS_UpdateSessionState(session , E_HNSMS_SESSION_STATE_STARTING_PENDING);
                hnsm_status = HNSM_INT_STATUS_OK;
            }
            else
            {
                HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, " Player stop has failed  status %d", plyr_status));
            }
        }
        else
        {
            HNSMS_UpdateSessionState(session , E_HNSMS_SESSION_STATE_STARTING_PENDING);
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," session has been put to pending start state : old session is in stopping state "));
            hnsm_status = HNSM_INT_STATUS_OK;
        }
    }
    else
    {
        hnsm_status = HNSMS_StartPlayToHorizontaldevice(session, content_identifier);
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO," returns status = %d ", hnsm_status));

    return hnsm_status;
}


/****************************************************************************
*
*  Function Name:  HNSMS_GetSessionInfoFromSourceURL
*  Description      :This function checks the kind of request received (whether for transocde or passthru; for
*                       live or pvr etc ) afetr parsing the request URL
*  Parameters    :source_url: the request URL
*                       content_url: skipped request buffer
*                       session_type: OUT: kind of request received
*  Returns       : HNSM status
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMS_GetSessionInfoFromSourceURL(UBYTE* source_url, UBYTE** content_url, ULONG* session_type)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_OK;

    HNSM_DECLARE_FUNCTION(("HNSMS_GetSessionInfoFromSourceURL"));

    do
    {
        /*Check if the request is for Live passthtrough*/
        *content_url = (UBYTE*)strstr((const char *)source_url, HNSM_HORIZONTAL_DEVICE_PASSTHRU_LIVESTREAM);

        if(*content_url != NULL)
        {
            /*Horizontal live passthru*/
            *session_type = *session_type | (E_HNSMS_SESSION_INFO_HORIZONTAL_DEV | E_HNSMS_SESSION_INFO_LIVE | E_HNSMS_SESSION_INFO_PASSTHRU);
            break;
        }

        *content_url = (UBYTE*)strstr((const char *)source_url, HNSM_HORIZONTAL_DEVICE_TRANS_LIVESTREAM);
        if(*content_url != NULL)
        {
            *session_type = *session_type | (E_HNSMS_SESSION_INFO_HORIZONTAL_DEV | E_HNSMS_SESSION_INFO_LIVE | E_HNSMS_SESSION_INFO_TRANSCODE);
            break;
        }

        /*Check if the request is for PVR passthtrough*/
        *content_url = (UBYTE*)strstr((const char *)source_url, HNSM_HORIZONTAL_DEVICE_PASSTHRU_PVRSTREAM);

        if(*content_url != NULL)
        {
            /*Horizontal PVR passthru*/
            *session_type = *session_type | (E_HNSMS_SESSION_INFO_HORIZONTAL_DEV | E_HNSMS_SESSION_INFO_PVR | E_HNSMS_SESSION_INFO_PASSTHRU);
            break;
        }

        /*Check if the request is for PVR transocde*/
        *content_url = (UBYTE*)strstr((const char *)source_url, HNSM_HORIZONTAL_DEVICE_TRANS_PVRSTREAM);
        if(*content_url != NULL)
        {
            /*Horizontal PVR thanscoded*/
            *session_type = *session_type | (E_HNSMS_SESSION_INFO_HORIZONTAL_DEV | E_HNSMS_SESSION_INFO_PVR | E_HNSMS_SESSION_INFO_TRANSCODE);
            break;
        }

        /*Check if the request is for sync and go transfer*/
        *content_url = (UBYTE*)strstr((const char *)source_url, HNSM_HORIZONTAL_DEVICE_TRANSFER_SYNC_AND_GO);
        if(*content_url != NULL)
        {
            /*sync and go transfer*/
            *session_type = *session_type | (E_HNSMS_SESSION_INFO_HORIZONTAL_DEV | E_HNSMS_SESSION_INFO_TRANSFER);
            break;
        }

        if(*content_url == NULL)
        {
            hnsm_status = HNSM_INT_STATUS_NOT_OK;
        }
    }while(0);

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "session type for sourceurl[%s] is 0x[%x]", source_url, *session_type));


    return hnsm_status;
}


static FEATURE_ID HNSMS_GetFeatureFromSessionInfo(E_HNSMS_SESSION_INFO SessionInfo)
{
    FEATURE_ID feature = FEATURE_ID_NONE;

    HNSM_DECLARE_FUNCTION(("HNSMS_GetFeatureFromSessionInfo"));

    if ((SessionInfo & E_HNSMS_SESSION_INFO_LIVE) && (SessionInfo & E_HNSMS_SESSION_INFO_TRANSCODE))
    {
        feature = FEATURE_ID_LIVE_STREAMING;
    }

    if ((SessionInfo & E_HNSMS_SESSION_INFO_PVR) && (SessionInfo & E_HNSMS_SESSION_INFO_TRANSCODE))
    {
        feature = FEATURE_ID_CONTENT_STREAMING;
    }

    if (SessionInfo & E_HNSMS_SESSION_INFO_TRANSFER)
    {
        feature = FEATURE_ID_SYNC_AND_GO;
    }

    return feature;
}

/****************************************************************************
*
*  Function Name:  HNSMS_SetContextparams
*  Description      :This function sets the contetn parameters based on the kind of request recieved
*  Parameters    :session: session on which the request is recieved
*                       content_identifier: content identofier of the requested URL
*  Returns       : HNSM status
*
*****************************************************************************/
static HNSM_INT_STATUS HNSMS_SetContextparams(HNSMS_Session* session, UBYTE* content_identifier)
{
    CONTEXT *play_to_http_context = NULL;
    STATUS  status = NOT_OK;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    ULONG profile_id;

    HNSM_DECLARE_FUNCTION(("HNSMS_SetContextparams"));

    /*Set below params for pvr transcode scenario*/
    if(((session->SessionInfo & E_HNSMS_SESSION_INFO_TRANSCODE)
        && ((session->SessionInfo & E_HNSMS_SESSION_INFO_PVR)
            || (session->SessionInfo & E_HNSMS_SESSION_INFO_LIVE)))
            || (session->SessionInfo & E_HNSMS_SESSION_INFO_TRANSFER))
    {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,
                            "Getting context from context ID[%d] transfer [%d]",
                             session->context_id,
                             (session->SessionInfo & E_HNSMS_SESSION_INFO_TRANSFER)));

        if(OK != (status = HNSMS_PerformPVRTranscodeSourceURLValidation(
                        (UBYTE *)session->src_url,
                        &profile_id)))

        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,
                                     "[CONTENT STREAMING] parsing session->src_url %s  failed",
                                     session->src_url));
        }
        else if( OK != (status = CONTEXT_GetContextByID(
                            session->context_id,
                            &play_to_http_context)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,
                            "Getting context from context ID[%d] failed",
                             session->context_id));
        }
        else
        {
            SVM_SetPlayToHttpContextParams(session->client_id, profile_id, content_identifier, play_to_http_context);

            hnsm_status = HNSM_INT_STATUS_OK;
        }
    }
    else
    {
        hnsm_status = HNSM_INT_STATUS_OK;
    }

    return hnsm_status;
}


#ifdef ENABLE_REF_API_SUPPORT


/****************************************************************************
*
*  Function Name : HNSMS_CheckIfSessionAllowed
*  Description   :Performs the number of sessions check per client
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
HNSM_STATUS HNSMS_CheckIfSessionAllowed(
                                        SP_REF_DEVICES_PLAY_SESSION_REQUEST_TYPE req_type,
                                        UBYTE* device_ip)
{
    ULONG num_active_sessions = 0;
    ULONG num_active_clients = 0;
    ULONG num_max_session_allowed = 0;
    HNSM_STATUS hnsm_status = HNSM_STATUS_ERROR;

    HNSM_DECLARE_FUNCTION(("HNSMS_CheckIfSessionAllowed"));

    if((req_type == PLAY_SESSION_REQUEST_TYPE_LIVE_STREAMING)
        || (req_type == PLAY_SESSION_REQUEST_TYPE_RECORDED_CONTENT_STREAMING))
    {
        /* If max number of alloweed session is achieved*/
        if (HNSMS_MAX_NUM_SESSIONS_PER_CLIENT == (num_active_sessions =
                            HNSMS_SessionGetNumberOfStreamingSessionsByDeviceIp(device_ip)))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,
                "Maximum number of sessions allowed [%d] on client[%s] is already acheived \
                Cannot honour this request",
                HNSMS_MAX_NUM_SESSIONS_PER_CLIENT,
                device_ip));

            /*still possible if streaming request are placed very fast; lets say 1 sesison is already in stopping astate;
            the other sesison is in starting penfing state and then the request for next session comes*/
            /*be default, hnsm status error will be sent which will map to
            internal server error; this is ok I feel*/
        }
        else
        {
            /*No session is already started on this client*/
            if(num_active_sessions == 0)
            {
                /*check is number of clients is not exceeded*/
                num_active_clients = HNSMS_SessionGetNumberOfActiveStreamingClients();
                num_max_session_allowed = HNSMS_GetMaxHorizontalStreamingSession();

                if(num_max_session_allowed == num_active_clients)
                {
                    /*cannot allow more than specified number of horizontal clients for streaming*/
                    hnsm_status = HNSM_STATUS_MAX_STREAMING_SESSIONS_USED;
                }
                else
                {
                    hnsm_status = HNSM_STATUS_SUCCESS;
                }
            }
            else
            {
                hnsm_status = HNSM_STATUS_SUCCESS;
            }
        }
    }
    else if(req_type == PLAY_SESSION_REQUEST_TYPE_TRANSFER)
    {
        if(HNSMS_MAX_TRANSFER_SESSIONS == HNSMS_SessionGetNumberOfTransferSessions())
        {
            hnsm_status = HNSM_STATUS_MAX_TRANSFER_SESSIONS_USED;
        }
        else
        {
            hnsm_status = HNSM_STATUS_SUCCESS;
        }
    }
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return [%d]", hnsm_status));

    return hnsm_status;
}


FEATURE_ID HNSMS_GetFeatureFromRequestType(SP_REF_DEVICES_PLAY_SESSION_REQUEST_TYPE req_type)
{
    FEATURE_ID feature = FEATURE_ID_NONE;

    HNSM_DECLARE_FUNCTION(("HNSMS_GetFeatureFromRequestType"));

    if(req_type == PLAY_SESSION_REQUEST_TYPE_LIVE_STREAMING)
    {
        feature = FEATURE_ID_LIVE_STREAMING;
    }

    if (req_type == PLAY_SESSION_REQUEST_TYPE_RECORDED_CONTENT_STREAMING)
    {
        feature = FEATURE_ID_CONTENT_STREAMING;
    }

    if (req_type == PLAY_SESSION_REQUEST_TYPE_TRANSFER)
    {
        feature = FEATURE_ID_SYNC_AND_GO;
    }

    return feature;
}

/****************************************************************************
*
*  Function Name:  HNSMS_GetPlaySessionHandleFromQuery
*  Description   :
*  Parameters    :
*  Returns       :
*****************************************************************************/

static STATUS HNSMS_GetPlaySessionHandleFromQuery(_HNSM_IN_ UBYTE *url, _HNSM_OUT_ HNSMS_SESSION_HANDLE *play_ssn_handle)
{
    HNSM_INT_STATUS status = HNSM_INT_STATUS_NOT_OK;
    UBYTE temp_string[HNSM_URL_QUERY_PARAMS_MAX_LENGTH +1] = {0};
    char *char_ptr = NULL;
    USHORT str_size = 0;
    HNSM_DECLARE_FUNCTION(("HNSMS_GetPlaySessionHandleFromQuery"));

    do
    {
        if ((url == NULL) || (play_ssn_handle == NULL))
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_INFO, " URL or Play_ssn_handle is NULL"));
            break;
        }

        str_size = strlen((char *)url);
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " url ::%s url length %d", url, str_size));

        if (str_size+1 > HNSM_URL_QUERY_PARAMS_MAX_LENGTH)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Query Length   %u Too Long. Max Length %u",
                            str_size,
                            HNSM_URL_QUERY_PARAMS_MAX_LENGTH));
            break;
        }

        strncpy((char *)temp_string, (const char*)url, str_size);
        temp_string[str_size] = '\0';

        char_ptr = (char *)strstr((char *)temp_string, HNSM_PLAY_SESSION_ID);
        if (char_ptr == NULL)
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR,"  Play Session Handle is not present in URL "));
            break;
        }
        sscanf(&char_ptr[HNSM_PLAY_SESSION_ID_VALUE_INDEX],"%d", (int*)play_ssn_handle);
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " play_ssn_handle %ld", *play_ssn_handle));
        if(*play_ssn_handle == HNSMS_SESSION_HANDLE_ILLEGAL)
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR,"  Play Session Handle is not Valid in URL "));
            break;
        }
        status = HNSM_INT_STATUS_OK;
    }while(0);

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " return status %d", status));
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_IsRequestForIndexFile
*  Description   :
*  Parameters    :
*  Returns       :
*****************************************************************************/
static STATUS HNSMS_IsRequestForIndexFile(
                        _HNSM_IN_ HNSMS_SVM_HORIZENTAL_DEVICE_REQ_PAYLOAD *device_req_pl,
                        MS_STATUS  *ms_error)
{
    SYSTEM_STATUS   sys_status;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    UBYTE src_url [HNSM_URL_MAX_LENGTH];
    size_t uri_len = HNSM_URL_MAX_LENGTH;
    char *char_ptr = NULL;

    HNSM_DECLARE_FUNCTION(("HNSMS_IsRequestForIndexFile"));

    do
    {

        /* Get the URI Length. */
        sys_status  = HTTPSERVER_API_GetUri(device_req_pl->http_connection,
                                            (char *)NULL,
                                            &uri_len);

        if (sys_status != HTTPSERVER_API_STATUS_OK)
        {
            /* Failed to get the URI. */
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Failed to get URI with HTTP Connection 0x%X",
                                     device_req_pl->http_connection));
            *ms_error = MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST;
            break;
        }

        if (uri_len > HNSM_URL_MAX_LENGTH)
        {
            /* Maximum number of Streaming context reached. */
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "URI Length %u Too Long. Max Length %u",
                            uri_len,
                            HNSM_URL_MAX_LENGTH));
            *ms_error = MS_STATUS_NETWORK_IP_ERR_REQUEST_URI_TOO_LONG;
            break;
        }

        /* Get the URI. */
        sys_status  = HTTPSERVER_API_GetUri(device_req_pl->http_connection,
                                            (char *)src_url,
                                            &uri_len);

        if (sys_status != HTTPSERVER_API_STATUS_OK)
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Failed to get URI with HTTP Connection 0x%X",
                                                     device_req_pl->http_connection));
            *ms_error = MS_STATUS_NETWORK_IP_ERR_BAD_REQUEST;
            break;
        }

        char_ptr = (char *)strstr((char *)src_url, HNSM_HPS_EXTN);
        if (char_ptr == NULL)
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_ERROR,"  HPS extn is not present in Query params "));
            break;
        }

    /* when CD requests this index file (.hps), GW either supplies the index file 
    or should reply with HTTP 404 response, indicating to the CD, that the file is not available (be the reason, because the box does not support/need it 
    because of constant bitrate or any other reason). The 404 will signal the CD device to slice the asset by every single second, as we did that in the 
    past for constant bitrate.  Since MW is not supporting to handle index file currently 404 is being returned to the CD */

        *ms_error = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
        hnsm_status = HNSM_INT_STATUS_OK;
    }while(0);

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " return status %d", hnsm_status));
    return hnsm_status;
}




static HNSMS_Session* HNSMS_HorizontalDeviceFindSessionUsingPlaySessionId(
                                    _HNSM_IN_ HNSMS_SVM_HORIZENTAL_DEVICE_REQ_PAYLOAD *device_req_pl,
                                    MS_STATUS  *ms_error)
{
    HNSMS_Session* session = NULL;
    /*below used for ref; session is already created; extract it*/
    char *url_query_params;
    size_t url_query_params_len = HNSM_URL_QUERY_PARAMS_MAX_LENGTH;
    HNSMS_SESSION_HANDLE play_ssn_handle = HNSMS_SESSION_HANDLE_ILLEGAL;
    SVM_REMOTE_DEVICE new_remote_device = {{"0"},{"0.0.0.0"}};

    HNSM_DECLARE_FUNCTION(("HNSMS_HorizontalDeviceFindSessionUsingPlaySessionId"));

    do
    {
        /* Get the Query Params form the query to know the playsesison ID. */
        if (HTTPSERVER_API_STATUS_OK != HTTPSERVER_API_GetQuery(
                                                device_req_pl->http_connection,
                                                 &url_query_params,
                                                 &url_query_params_len))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Failed to get URI with HTTP Connection 0x%X ,sys_status[%d]",
                                                     device_req_pl->http_connection));

            *ms_error = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
            break;
        }

        if(HNSM_INT_STATUS_OK != HNSMS_GetPlaySessionHandleFromQuery((UBYTE *)url_query_params, &play_ssn_handle))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Failed to fetch Play Session Handle"));

            *ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
            break;
        }

        if(NULL == (session = HNSMS_SessionGetByHNSMSSessionHandle(play_ssn_handle)))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Failed to fetch HNSM Session Handle by Play Session Handle"));

             *ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
             break;
        }

        if (HNSM_INT_STATUS_OK != HNSMS_FetchIPAddressAndFriendlyName(device_req_pl->http_connection,
                                                         &new_remote_device))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "IP address and Friendly name retrival is failed"));

            *ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;

            /*donot return this session*/
            session = NULL;

            break;
        }
        else
        {
            /*IP was already set in the sesison when playsession was created*/
            if(!strncmp((char *)session->horizontal_dev_ip_addr, (char *)new_remote_device.dev_ip, HNSM_REMOTE_DEVICE_IP_MAX_LENGTH))
            {
                /*request has come from legitimate client; allow*/

                /*do state check; to handle usecase where multiple dlna mt request is received on same playsession when
                seek is performed; happens when seek request is delayed from client and is made after the clientreconnectiontimer
                times out in MS; ideal sequence is that previous dlna mt session should be closed once player error
                is raised and then new dlna mt request is made;
                but there could be a possibility new dlna mt request is recieved from ms even before we have error recieved
                on the running session since error is raised only when the xconnection is stopped;
                in this case the whole state machine goes for a toss; better to return error in such a scenario to handle it
                gracefully will handle */
                if(session->hnsms_session_state != E_HNSMS_SESSION_STATE_UNDEFINED)
                {
                    HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,
                        "New DLNA request received while thje prevous DLNA MT request is already running; cannot hnour"));

                    *ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;

                    /*donot return this session*/
                    session = NULL;

                    break;
                }
                /*if seek request for livestreaming is made before clientreconnectiontimer times out in MS, MS internally
                handles it;
                if seek request is received after timeout , MS already triggers stop for the active connection,
                in this case, hnsm shouldnot honor the dlna mt request since rb is already destoryed and seek from
                position is not possible*/
                else if(session->param.req_type == PLAY_SESSION_REQUEST_TYPE_LIVE_STREAMING)
                {
                    if(session->SessionInfo & E_HNSMS_SESSSION_INFO_DLNAMT_HONORED)
                    {
                        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,
                            "New DLNA request received on the same playsession for live streaming; will not honor"));

                        *ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;

                        /*donot return this session*/
                        session = NULL;

                        break;
                    }
                }

                HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Sessionr etrieved by Play Session Handle[%d]", session->SessionHandle));
            }
            else
            {
                *ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;

                /*donot return this session*/
                session = NULL;

                break;
            }
        }
    }while(0);

    return session;
}




/****************************************************************************
*
*  Function Name:  HNSMS_HorizontalDeviceStartRequest
*  Description      :This function starts the hnsm session and does all preliminary checks o the equest recieved
*  Parameters    :device_req_pl: device request paylaod
*  Returns       : HNSM status
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_HorizontalDeviceStartRequest(_HNSM_IN_ HNSMS_SVM_HORIZENTAL_DEVICE_REQ_PAYLOAD *device_req_pl)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    MS_STATUS  ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
    SVM_REMOTE_DEVICE_ID client_dev_id = SVM_REMOTE_DEVICE_ID_INVALID;
    SVM_CLIENT_PARAMS client_params;
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    CONTEXT streaming_context;
    UBYTE* content_uri = NULL;
    ULONG drm_session_id = 0;
    HNSMS_Session* session = NULL;
    SVM_REMOTE_DEVICE new_remote_device = {{"0"},{"0.0.0.0"}};
    BOOLEAN is_feature_allowed = FALSE;
    BOOLEAN is_hps_extn_exists = FALSE;

#if (defined ENABLE_SYNC_AND_GO)
    PL_REQUEST_START_CONTENT_TRANSFER payload;
#endif /* ENABLE_SYNC_AND_GO */

    HNSM_DECLARE_FUNCTION(("HNSMS_HorizontalDeviceStartRequest"));
    HNSM_LOG_FN_ENTRY();

    do
    {

    if(NULL == (session = HNSMS_HorizontalDeviceFindSessionUsingPlaySessionId(device_req_pl, &ms_error)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Not able to locate hnsm session by playsession ID"));
            break;
        }

    /* when CD requests index file (.hps in query params of the request), GW either supplies the index file
    or should reply with HTTP 404 response, indicating to the CD, that the file is not available (be the reason, because the box does not support/need it
    because of constant bitrate or any other reason). The 404 will signal the CD device to slice the asset by every single second, as we did that in the
    past for constant bitrate.  Since MW is not supporting to handle index file currently 404 is being returned to the CD. This is currently for Sideloading */
        if(HNSM_INT_STATUS_OK == (hnsm_status = HNSMS_IsRequestForIndexFile(device_req_pl, &ms_error)))
        {
            is_hps_extn_exists = TRUE;
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "No index file support"));
            break;
        }

        /*previous alarm on this session has been cleared and new is set to monitor that
        client is alive*/
        HNSMS_CLEAR_TIMER_INFO(session->SessionInfo);

        HNSMS_UtilTimeOut_setAlarm(session, HNSMS_SESSION_KEEPALIVE_SECS);

        session->SessionInfo |= E_HNSMS_SESSION_INFO_KEEPALIVE_TIMER_RUNNING;

        /* Get the URI */
        if (HNSM_INT_STATUS_OK != (hnsm_status = HNSMS_FetchURLAndQueryParamFromPayload(device_req_pl->http_connection,
                                       (char *)session->src_url,
                                       (char *)session->http_query_params,
                                       &ms_error)))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Failed to fetch the URL for device"));
            break;
        }

        /*retrieve the kind of request ionto the session*/
        /*still keeping this part; though request tuype is retrieved from playsession request type*/
        if(HNSM_INT_STATUS_OK != HNSMS_GetSessionInfoFromSourceURL(
                                                        session->src_url,
                                                        &content_uri,
                                                        (ULONG*)&session->SessionInfo))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Not able to fetch content URL from URI"));
            break;
        }

        /*better to perform the vlaidation of the request type coming from DLNA MT and the one that came from
        create playsession*/
        if(HNSMS_GetFeatureFromRequestType(session->param.req_type)
            != HNSMS_GetFeatureFromSessionInfo(session->SessionInfo))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR,
                "Request type that was made in playsession doesnot match with DLNA MT requtst"));
            break;
        }


        /*the validation is again performed during dlna mt start request;*/
        if (TRUE != (is_feature_allowed = HNSMS_IsFeatureEnabled(HNSMS_GetFeatureFromRequestType(session->param.req_type))))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Feature is not enabled"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;
            break;
        }

        /* Get the URI */
        /* Validate URI should be done here */
        if (HNSM_INT_STATUS_OK != (hnsm_status = HNSMS_ValidateForSAC4ForHorizontalDevice(
                                                        device_req_pl->http_connection,
                                                        &drm_session_id)))
         {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SAC4.1 validation has failed"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED;
            break;
         }

        if (HNSM_INT_STATUS_OK != (hnsm_status = HNSMS_FetchIPAddressAndFriendlyName(
                                                    device_req_pl->http_connection,
                                                     &new_remote_device)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "IP address and Friendly name retrival is failed"));
            break;
        }

        /* Create a new context */
        if (OK != APICreateContext(FEATURE_ID_MEDIA_GATEWAY, 0, &session->context_id))
        {
            /* Maximum number of context reached. */
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_INFO, "Maximum number of context reached"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE;
            break;
        }

        /* Get the free client slot to set all the information */
        if (OK != SVM_ClientGetFreeSlot(SVM_CLIENT_INFO_TYPE_HORIZONTAL_DEVICE_INFO,
                               &session->client_id))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Get Client Free Slot for horizonal device failed"));
            break;
        }

        /* Create horizontal device with IP Address and Friendly name */
        if (OK != SVM_AddRemoteDevice(&new_remote_device, &client_dev_id))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Add Remote device failed"));
            break;
        }

        /* Store the Horizontal Device id in Client */
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID;
        client_params.params.remote_device_id = client_dev_id;

        if (OK != SVM_ClientSetInfo(session->client_id, &client_params))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "setting device id failed"));
            break;
        }

        /* Set the URI in client which will be used by CORE and will be passed to MS */
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_CONTENT_URI;
        client_params.params.content_uri = (char*)content_uri;

        if (OK != SVM_ClientSetInfo(session->client_id, &client_params))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "setting content_uri failed"));
            break;
        }

        /* Set the session ID in client which will be used by CORE and will be passed to MS */
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_DRM_SESSION_ID;
        client_params.params.drm_session_id = drm_session_id;

        if (OK != SVM_ClientSetInfo(session->client_id, &client_params))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "setting drm session ID failed"));
            break;
        }

        /* Set the MS Cookie in client which will be used by CORE and will be passed Error to MS */
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_MS_COOKIE;
        client_params.params.ms_cookie = device_req_pl->cookie;

        if (OK != SVM_ClientSetInfo(session->client_id, &client_params))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "setting MS Cokie got failed"));
            break;
        }

        streaming_context.player_context.param.streaming.client_id = session->client_id;
        if (OK != (APIUpdateContext(session->context_id, &streaming_context, CONTEXT_TYPE_PLAYER)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "APIUpdateContext failed context_id %d client_id %d",
                            session->context_id,
                            session->client_id));
            break;
        }

        if (HNSM_INT_STATUS_OK != (hnsm_status = HNSMS_GetContentIdentifierFromHorizontalURL(session, content_identifier)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "CU creation has failed from URL hnsm_status %d", hnsm_status));
            break;
        }

        if(HNSM_INT_STATUS_OK != (hnsm_status = HNSMS_SetContextparams(session, content_identifier)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "HNSMS_SetContextparams failed context_id %d client_id %d",
                            session->context_id,
                            session->client_id));
            break;
        }

#if (defined ENABLE_SYNC_AND_GO)
       /*Check if the request is for sync and go transfer, MSP will take care the uplayer session */
        if((session->SessionInfo & E_HNSMS_SESSION_INFO_HORIZONTAL_DEV)
            && (session->SessionInfo & E_HNSMS_SESSION_INFO_TRANSFER))
        {
            /*sync and go transfer*/
            payload.context_id = (CONTEXT_ID) session->context_id;
            strcpy((char *)payload.content_id, (const char *)content_identifier);
            payload.offset = 0;

            HNSMS_Transfer_ProcessTransferStartRequest( &payload);
        }
        else
#endif /* ENABLE_SYNC_AND_GO */
        if (HNSM_INT_STATUS_OK != HNSMS_ProcessHorizontalPlayRequest(session, &new_remote_device, content_identifier))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Play request has failed "));
            break;
        }


        /*below flag is set to indicate that atleast one dlna mt request has been honored on this
        hnsm session; the flag is later used to decide if to allow multiple dlna mt on the same session*/
        session->SessionInfo |= E_HNSMS_SESSSION_INFO_DLNAMT_HONORED;

        hnsm_status = HNSM_INT_STATUS_OK;

        ms_error = MS_STATUS_OK;

        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "HNSMS_HorizontalDevice tune Request success"));
    }while(0);

    if ((hnsm_status != HNSM_INT_STATUS_OK) || (ms_error != MS_STATUS_OK))
    {
        if(session)
        {
            if(is_hps_extn_exists == FALSE)
            {
                if(session->notify_ms_session_cancelled)
                {
                    ms_error = session->ms_error;
                }

                /*Free the session ; donmot want any other dlna mt request on this since
                validation for the first has been failed*/
                HNSMS_AddHandleToFreedSessionList(session->SessionHandle);

                (void)HNSMS_SessionFree(session);
            }
        }

        (void)MS_NotifyNetworkClientRequestStatus(
                                device_req_pl->cookie,
                                ms_error);
    }

    HNSM_LOG_FN_EXIT();

    return hnsm_status;
}

#else


/****************************************************************************
*
*  Function Name : HNSMS_CheckIfSessionAllowed
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
static BOOLEAN HNSMS_CheckIfSessionAllowed(_HNSM_IN_ HNSMS_SVM_HORIZENTAL_DEVICE_REQ_PAYLOAD *device_req_pl)
{
    ULONG num_active_sessions = 0;
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    BOOLEAN session_allowed = FALSE;

    SVM_REMOTE_DEVICE new_remote_device = {{"0"},{"0.0.0.0"}};

    HNSM_DECLARE_FUNCTION(("HNSMS_CheckIfSessionAllowed"));

    if (HNSM_INT_STATUS_OK == (hnsm_status = HNSMS_FetchIPAddressAndFriendlyName(device_req_pl->http_connection,
                                                 &new_remote_device)))
    {
        /* If max number of allowed session is achieved*/
        if (HNSMS_MAX_NUM_SESSIONS_PER_CLIENT == (num_active_sessions = HNSMS_SessionGetNumberOfSessionsByDeviceIp((UBYTE*)new_remote_device.dev_ip)))
        {
                HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO,"Maximum number of sessions allowed [%d] on client is already acheived "
                    "Cannot honour this request",
                    HNSMS_MAX_NUM_SESSIONS_PER_CLIENT));

        }
        else
        {
            session_allowed = TRUE;
        }
    }
    else
    {
        HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "IP address and Friendly name retrival is failed"));
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return [%d]", session_allowed));

    return session_allowed;
}


/****************************************************************************
*
*  Function Name:  HNSMS_HorizontalDeviceStartRequest
*  Description      :This function starts the hnsm session and does all preliminary checks o the equest recieved
*  Parameters    :device_req_pl: device request paylaod
*  Returns       : HNSM status
*
*****************************************************************************/
HNSM_INT_STATUS HNSMS_HorizontalDeviceStartRequest(_HNSM_IN_ HNSMS_SVM_HORIZENTAL_DEVICE_REQ_PAYLOAD *device_req_pl)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    HNSMS_Session* session = NULL;
    SVM_REMOTE_DEVICE new_remote_device = {{"0"},{"0.0.0.0"}};
    MS_STATUS  ms_error = MS_STATUS_NETWORK_IP_ERR_SERVER_ERROR;
    SVM_REMOTE_DEVICE_ID client_dev_id = SVM_REMOTE_DEVICE_ID_INVALID;
    SVM_CLIENT_PARAMS client_params;
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    CONTEXT streaming_context;
    UBYTE* content_uri = NULL;
    ULONG drm_session_id = 0;
    BOOLEAN is_session_allowed = FALSE;
    BOOLEAN is_feature_allowed = FALSE;
#ifdef ENABLE_REF_API_SUPPORT
    HNSMS_SESSION_HANDLE play_ssn_handle = HNSMS_SESSION_HANDLE_ILLEGAL;
#endif /*ENABLE_REF_API_SUPPORT*/

#if (defined ENABLE_SYNC_AND_GO)
    PL_REQUEST_START_CONTENT_TRANSFER payload;
#endif /* ENABLE_SYNC_AND_GO */

    HNSM_DECLARE_FUNCTION(("HNSMS_HorizontalDeviceStartRequest"));
    HNSM_LOG_FN_ENTRY();

    do
    {
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "Processing Req Http Connection 0x%X, cookie 0x%X",
                                              device_req_pl->http_connection,
                                              device_req_pl->cookie));

        if(FALSE == (is_session_allowed = HNSMS_CheckIfSessionAllowed(device_req_pl)))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Session Allocation not allowed"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE;
            break;
        }

        /* Allocate a new session */
        if (NULL == (session = HNSMS_AllocateNewSession()))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Session Allocation Failed"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE;
            break;
        }

        /* Initialize the session */
        if(HNSM_INT_STATUS_NOT_OK == HNSMS_SessionInitialize(session, HNSM_CONNECTION_ID_ILLEGAL))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "HNSMS_SessionInitialize failed"));
            break;
        }

        /* Get the URI */
        if (HNSM_INT_STATUS_OK != (hnsm_status = HNSMS_FetchURLAndQueryParamFromPayload(device_req_pl->http_connection,
                                       (char *)session->src_url,
                                       (char *)session->http_query_params,
                                       &ms_error)))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Failed to fetch the URL for device"));
            break;
        }

        /*retrieve the kind of request ionto the session*/
        if(HNSM_INT_STATUS_OK != HNSMS_GetSessionInfoFromSourceURL(session->src_url, &content_uri, (ULONG*)&session->SessionInfo))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Not able to fetch content URL from URI"));
            break;
        }

        if (TRUE != (is_feature_allowed = HNSMS_IsFeatureEnabled(HNSMS_GetFeatureFromSessionInfo(session->SessionInfo))))
        {
            HNSM_LOG_INFO((HNSM_TRACE_INFO_ERROR, "Feature %d is not enabled", HNSMS_GetFeatureFromSessionInfo(session->SessionInfo)));
            ms_error = MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;
            break;
        }
        /* Get the URI */
        /* Validate URI should be done here */
        if (HNSM_INT_STATUS_OK != (hnsm_status = HNSMS_ValidateForSAC4ForHorizontalDevice(device_req_pl->http_connection, &drm_session_id)))
         {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "SAC4.1 validation has failed"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED;
            break;
         }

        if (HNSM_INT_STATUS_OK != (hnsm_status = HNSMS_FetchIPAddressAndFriendlyName(device_req_pl->http_connection,
                                                     &new_remote_device)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "IP address and Friendly name retrival is failed"));
            break;
        }

        /* Create a new context */
        if (OK != APICreateContext(FEATURE_ID_MEDIA_GATEWAY, 0, &session->context_id))
        {
            /* Maximum number of context reached. */
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_INFO, "Maximum number of context reached"));
            ms_error = MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE;
            break;
        }

        /* Get the free client slot to set all the information */
        if (OK != SVM_ClientGetFreeSlot(SVM_CLIENT_INFO_TYPE_HORIZONTAL_DEVICE_INFO,
                               &session->client_id))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Get Client Free Slot for horizonal device failed"));
            break;
        }

        /* Create horizontal device with IP Address and Friendly name */
        if (OK != SVM_AddRemoteDevice(&new_remote_device, &client_dev_id))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Add Remote device failed"));
            break;
        }

        /* Store the Horizontal Device id in Client */
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_REMOTE_DEVICE_ID;
        client_params.params.remote_device_id = client_dev_id;
        if (OK != SVM_ClientSetInfo(session->client_id, &client_params))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "setting device id failed"));
            break;
        }

        /* Set the URI in client which will be used by CORE and will be passed to MS */
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_CONTENT_URI;
        client_params.params.content_uri = (char*)content_uri;

        if (OK != SVM_ClientSetInfo(session->client_id, &client_params))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "setting content_uri failed"));
            break;
        }

        /* Set the session ID in client which will be used by CORE and will be passed to MS */
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_DRM_SESSION_ID;
        client_params.params.drm_session_id = drm_session_id;

        if (OK != SVM_ClientSetInfo(session->client_id, &client_params))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "setting drm session ID failed"));
            break;
        }

        /* Set the MS Cookie in client which will be used by CORE and will be passed Error to MS */
        client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_MS_COOKIE;
        client_params.params.ms_cookie = device_req_pl->cookie;
        if (OK != SVM_ClientSetInfo(session->client_id, &client_params))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "setting MS Cokie got failed"));
            break;
        }

        streaming_context.player_context.param.streaming.client_id = session->client_id;
        if (OK != (APIUpdateContext(session->context_id, &streaming_context, CONTEXT_TYPE_PLAYER)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "APIUpdateContext failed context_id %d client_id %d",
                            session->context_id,
                            session->client_id));
            break;
        }


        if (HNSM_INT_STATUS_OK != (hnsm_status = HNSMS_GetContentIdentifierFromHorizontalURL(session, content_identifier)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "CU creation has failed from URL hnsm_status %d", hnsm_status));
            break;
        }

        if(HNSM_INT_STATUS_OK != (hnsm_status = HNSMS_SetContextparams(session, content_identifier)))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "HNSMS_SetContextparams failed context_id %d client_id %d",
                            session->context_id,
                            session->client_id));
            break;
        }


        /* update the IP in session before starting the session*/
        memcpy((UBYTE *)session->horizontal_dev_ip_addr, (UBYTE *)new_remote_device.dev_ip,
            HNSM_REMOTE_DEVICE_IP_MAX_LENGTH);


#if (defined ENABLE_SYNC_AND_GO)
       /*Check if the request is for sync and go transfer, MSP will take care the uplayer session */
        if((session->SessionInfo & E_HNSMS_SESSION_INFO_HORIZONTAL_DEV)
            && (session->SessionInfo & E_HNSMS_SESSION_INFO_TRANSFER))
        {
            /*sync and go transfer*/
            payload.context_id = (CONTEXT_ID) session->context_id;
            strcpy((char *)payload.content_id, (const char *)content_identifier);
            payload.offset = 0;

            HNSMS_Transfer_ProcessTransferStartRequest( &payload);
        }
        else
#endif /* ENABLE_SYNC_AND_GO */
        if (HNSM_INT_STATUS_OK != HNSMS_ProcessHorizontalPlayRequest(session, &new_remote_device, content_identifier))
        {
            HNSM_LOG_ERROR((HNSM_TRACE_INFO_ERROR, "Play request has failed "));
            break;
        }
        hnsm_status = HNSM_INT_STATUS_OK;
        ms_error = MS_STATUS_OK;
        HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "HNSMS_HorizontalDevice tune Request success"));
    }while(0);

    if ((hnsm_status != HNSM_INT_STATUS_OK) || (ms_error != MS_STATUS_OK))
    {
        if(session)
        {
            if(session->notify_ms_session_cancelled)
            {
                ms_error = session->ms_error;
            }
            (void)HNSMS_SessionFree(session);
        }
        (void)MS_NotifyNetworkClientRequestStatus(
                                device_req_pl->cookie,
                                ms_error);
    }
    HNSM_LOG_FN_EXIT();
    return hnsm_status;
}
#endif


BOOLEAN HNSMS_IsFeatureEnabled(FEATURE_ID feature)
{
    BOOLEAN is_enable = FALSE;

    HNSM_DECLARE_FUNCTION(("HNSMS_IsFeatureEnabled"));

    switch(feature)
    {
        case FEATURE_ID_CONTENT_STREAMING:
            if (f_content_streaming_feature_state == TRUE)
            {
                is_enable = TRUE;
            }
        break;

        case FEATURE_ID_LIVE_STREAMING:
            if (f_live_streaming_feature_state == TRUE)
            {
                is_enable = TRUE;
            }
        break;

        case FEATURE_ID_SYNC_AND_GO:
            if (f_sync_n_go_feature_state == TRUE)
            {
                is_enable = TRUE;
            }
        break;

        default:
        break;
    }


    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " is_enable [%s]",is_enable?"TRUE":"FALSE"));
    return is_enable;
}


HNSM_INT_STATUS HNSMS_HorizontalPendingStartRequest(_HNSM_IN_ HNSMS_Session* session)
{
    HNSM_INT_STATUS hnsm_status = HNSM_INT_STATUS_NOT_OK;
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    HNSM_DECLARE_FUNCTION(("HNSMS_HorizontalPendingStartRequest"));
    HNSM_LOG_FN_ENTRY();

    hnsm_status = HNSMS_GetContentIdentifierFromHorizontalURL(session, (UBYTE*)content_identifier);

    if (hnsm_status == HNSM_INT_STATUS_OK)
    {
        hnsm_status = HNSMS_StartPlayToHorizontaldevice(session, content_identifier);
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return status %d", hnsm_status));
    return hnsm_status;
}

STATUS HNSMS_GetStreamingPreferredLang(_HNSM_IN_ CONTEXT_ID context_id, _HNSM_IN_OUT_ ISO639 *language, UBYTE comp_type)
{
     STATUS status = NOT_OK;
     HNSMS_Session *session = NULL;

     HNSM_DECLARE_FUNCTION(("HNSMS_GetStreamingPreferredLang"));
     HNSM_LOG_FN_ENTRY();

    session = HNSMS_SessionGetByContextID(context_id);
    if (session != NULL)
    {
           status = HNSMS_GetLanguagePreference(session->http_query_params, language, comp_type);
    }
    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "return status %d", status));
    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_NotifyErrorToMS
*  Description   : This notifies error status To Companion devices through MS
                   (Note : currently, It  not mapped all the error code to Core)
*  Parameters    :
*  Returns       :
*****************************************************************************/
void HNSMS_NotifyErrorToMS(HNSMS_Session *session)
{
    STATUS status;
    SVM_CLIENT_PARAMS client_params;

    HNSM_DECLARE_FUNCTION(("HNSMS_NotifyErrorToMS"));

    client_params.client_params_type = SVM_CLIENT_PARAMS_TYPE_HORIZONTAL_DEVICE_INFO_MS_COOKIE;

    status = SVM_ClientGetInfo(session->client_id, &client_params);

    if (status == OK)
    {
        (void)MS_NotifyNetworkClientRequestStatus(
                                client_params.params.ms_cookie,
                                session->ms_error);
    }

    HNSM_LOG_INFO((HNSM_TRACE_INFO_INFO, "hnsm sesison[%d] to be notified %d ms_cookie  cookie 0x%X  ms status %d",
        session->SessionHandle, session->notify_ms_session_cancelled , client_params.params.ms_cookie, session->ms_error));

}

/****************************************************************************
*
*  Function Name:  HNSMS_ConvertPlayerErrorReasonToMsStatus
*  Description   : This maps the Uplayer error reason to MS status
                   (Note : currently, It  not mapped all the error code to Core)
*  Parameters    :
*  Returns       :
*****************************************************************************/
void HNSMS_ConvertPlayerErrorReasonToMsStatus(_HNSM_IN_ ULONG error_code, _HNSM_IN_OUT_ MS_STATUS *ms_status)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_ConvertPlayerErrorReasonToMsStatus"));

    switch(error_code)
    {
        case PLAYER_ERROR_REASON_DRM_PLAYBACK_NOT_ALLOWED:
        case PLAYER_ERROR_REASON_CONTENT_NOT_AUTHORISED:
        case PLAYER_ERROR_REASON_DRM_ACCESS_DENIED:
        case PLAYER_ERROR_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED:
        case PLAYER_ERROR_REASON_DRM_NOT_ENTITLED:
        case PLAYER_ERROR_REASON_DRM_ENTITLEMENT_EXPIRED:
        case PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_FAILED:
        case PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_TIMEDOUT:
        case PLAYER_ERROR_REASON_DRM_CONCURRENCY_ERROR:
        case PLAYER_ERROR_REASON_DRM_DOMAIN_RESTRICTED:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED;
            break;

        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ERROR:
        case PLAYER_ERROR_REASON_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME:
        case PLAYER_ERROR_REASON_DRM_SUBLICENSE_MISSING:
        case PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_ACCESS_FORBIDDEN;
            break;

        case PLAYER_ERROR_REASON_TUNE_FAILED:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_BAD_GATEWAY;
            break;

        default:
            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "unhandled reason: Converting the deafult %d", error_code));
            *ms_status = MS_STATUS_NOT_ALLOWED;
            break;
    }

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " Status error_code %u ms_status %u",
                    error_code, *ms_status));
}

/****************************************************************************
*
*  Function Name:  HNSMS_ConvertPlayerErrorToMsStatus
*  Description   : This maps the Uplayer error to MS status
                   (Note : currently, It  not mapped all the error code to Core)
*  Parameters    :
*  Returns       :
*****************************************************************************/
void HNSMS_ConvertPlayerErrorToMsStatus(_HNSM_IN_ ULONG error_code, _HNSM_IN_OUT_ MS_STATUS *ms_status)
{
    HNSM_DECLARE_FUNCTION(("HNSMS_ConvertPlayerErrorToMsStatus"));

    switch(error_code)
    {

        case PLAYER_ERROR_MAX_LIMIT_REACHED:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_SERVICE_UNAVAILABLE;
            break;

        case PLAYER_ERROR_NOT_ENTITLED:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_UNAUTHORIZED;
            break;

        case PLAYER_ERROR_PROG_NOT_FOUND:
            *ms_status = MS_STATUS_NETWORK_IP_ERR_CONTENT_NOT_FOUND;
            break;

        default:
            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, "unhandled reason: Converting the deafult %d", error_code));
            *ms_status = MS_STATUS_NOT_ALLOWED;
            break;
    }

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " Status error_code %u ms_status %u",
                    error_code, *ms_status));
}

/****************************************************************************
*
*  Function Name:  HNSMS_GetLanguagePreference
*  Description   : Depending on the comp type (Audio/Subtitles), pref lang
*                   is returned.
*  Parameters    :
*  Returns       :
*****************************************************************************/
static STATUS HNSMS_GetLanguagePreference(_HNSM_IN_ UBYTE *url, _HNSM_OUT_ ISO639 *language, UBYTE comp_type)
{
    STATUS status = NOT_OK;
    UBYTE temp_string[HNSM_URL_QUERY_PARAMS_MAX_LENGTH +1];
    char *char_ptr = NULL;
    USHORT str_size = 0;
    const char* token;

    HNSM_DECLARE_FUNCTION(("HNSMS_GetLanguagePreference"));

    do
    {
        if ((url == NULL) && (language == NULL))
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_INFO, " URL or lang is NULL"));
            break;
        }

        memset(temp_string, 0x00, (HNSM_URL_QUERY_PARAMS_MAX_LENGTH +1));

        str_size = strlen((char *)url);
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " url ::%s url length %d", url, str_size));

        strncpy((char *)temp_string, (const char*)url, str_size);
        temp_string[str_size] = '\0';

        if (comp_type == CT_AUDIO)
        {
            /*Check if the request is for "audioLanguages=" */
            char_ptr = (char *)strstr((char *)temp_string, HNSM_AUDIO_LANG);
            str_size = strlen(HNSM_AUDIO_LANG);
        }
        else if (comp_type == CT_SUBTITLES)
        {
            /*Check if the request is for "subtitleLanguages=" */
            char_ptr = (char *)strstr((char *)temp_string, HNSM_SUBTITLE_LANG);
            str_size = strlen(HNSM_SUBTITLE_LANG);
        }

        if (char_ptr == NULL)
        {
            HNSM_LOG_ERROR ((HNSM_TRACE_INFO_INFO," %s String is not present in URL ",
                (comp_type ==CT_AUDIO)? "AUDIO" : "SUBTITLE"));
            break;
        }

        char_ptr += str_size;
        if (char_ptr != NULL)
        {
            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " temp_string ::%s", char_ptr));

            /*Atleast One audio/subtitle should be present in URL then status will be OK
                        otherwise status is set to ERROR*/
            token = strtok( char_ptr, ",");
            if (token != NULL)
            {
                strncpy((char *)&(language[0].lang), token, HNSM_MAX_LANG_LEN);
                status = OK;
            }

            token = strtok( NULL, "," );
            if (token != NULL)
            {
                strncpy((char *)&(language[1].lang), token, HNSM_MAX_LANG_LEN);
            }

            token = strtok( NULL, "," );
            if (token != NULL)
            {
                strncpy((char *)&(language[2].lang), token, HNSM_MAX_LANG_LEN);
            }
        }
    }while(0);

     HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " return status %d", status));
    return status;
}



/****************************************************************************
*
*  Function Name:  HNSMS_HandleSVMEventAudioAndSubtitleUpdate
*  Description   :
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
 STATUS HNSMS_HandleSVMEventAudioAndSubtitleUpdate( _HNSM_IN_ HNSMS_SVM_AUDIO_SUBTITLE_LANG_UPDATE_PAYLOAD *payload)
{
    STATUS status = NOT_OK;
    char content_uri[HNSM_XHN_APPIFO_STRING_MAX_SIZE];
    char *char_ptr;
    USHORT idx = 0;
    USHORT counter = 0;
#ifdef ENABLE_REF_API_SUPPORT
    HNSMS_Session *session = NULL;
#endif
    HNSM_DECLARE_FUNCTION(("HNSMS_HandleSVMEventAudioAndSubtitleUpdate"));

#ifdef ENABLE_REF_API_SUPPORT
    session = HNSMS_SessionGetByContextID(payload->context_id);
    if (session != NULL)
    {
        if ((payload->component_type == CT_AUDIO) && (payload->num_of_lang > 0))
        {
            strncpy(session->get_audio_resp.audio_langs,payload->langauge,(payload->num_of_lang*HNSM_MAX_LANG_LEN));
            strcat(session->get_audio_resp.audio_langs,"\0");
            session->get_audio_resp.no_of_aud_lang = payload->num_of_lang;
            status = OK;
            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " Populated audio langs to VWS [%s] status [%d]", (char *)session->get_audio_resp.audio_langs, status));
        }
        else if ((payload->component_type == CT_SUBTITLES) && (payload->num_of_lang > 0 ))
        {
            strncpy(session->get_subt_resp.subt_langs,payload->langauge,(payload->num_of_lang*HNSM_MAX_LANG_LEN));
            strcat(session->get_subt_resp.subt_langs,"\0");
            session->get_subt_resp.no_of_subt_lang = payload->num_of_lang;
            HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " Populated Subtitle langs to VWS [%s] status [%d]", (char *)session->get_subt_resp.subt_langs, status));
            status = OK;
        }
    }
#else
        memset(content_uri, 0x00, HNSM_XHN_APPIFO_STRING_MAX_SIZE);
        char_ptr = content_uri;

        if (payload->component_type == CT_AUDIO)
        {
            strcat((char *)char_ptr,(const char *)HNSM_AUDIO_LANG);
            char_ptr += strlen(HNSM_AUDIO_LANG);
        }
        else if (payload->component_type == CT_SUBTITLES)
        {
            strcat((char *)char_ptr,(const char *)HNSM_SUBTITLE_LANG);
            char_ptr += strlen(HNSM_SUBTITLE_LANG);
        }

        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " payload->langauge [%s] url [%s]", payload->langauge, content_uri));
        for (idx = 0; idx < payload->num_of_lang; idx++)
        {
             strncpy((char *)char_ptr, (char *)&(payload->langauge[counter]), HNSM_MAX_LANG_LEN);

             char_ptr+= HNSM_MAX_LANG_LEN;
             counter+= HNSM_MAX_LANG_LEN;
             strcat((char *)char_ptr, ",");
             char_ptr++;
        }
        /* Reduce the pointer by 1 , so it will remove , as it is additional and add null charectar
        and Then add ; to complete the formatted URL  */
        *(--char_ptr) = '\0';
        strcat((char *)char_ptr, ";");

        status = MS_SendAppInfo(payload->xcon, content_uri,FALSE);
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " Send data to MS content_uri[%s] status [%d]", content_uri, status));
#endif

    return status;
}

/****************************************************************************
*
*  Function Name:  HNSMS_HandlePlayerStopEventForHorizontalDevice
*  Description   :Player is successfully stopped
*  Parameters    :
*  Returns       :
*
*****************************************************************************/
STATUS HNSMS_HandlePlayerStopEventForHorizontalDevice(_HNSM_IN_OUT_ HNSMS_Session* session)
{
    HNSMS_Session *pending_session = NULL;
    UBYTE session_dev_ip_addr[HNSM_REMOTE_DEVICE_IP_MAX_LENGTH];

    HNSM_DECLARE_FUNCTION(("HNSMS_HandlePlayerStopEventForHorizontalDevice"));
    HNSM_LOG_FN_ENTRY();

    /*below condition may come when player is stopped for some reason; for instance, rb start
    has filled; in this case player is not stopped with some error*/
    if(session->hnsms_session_state < E_HNSMS_SESSION_STATE_STARTED)
    {
        /*The below funciton will set*/
        HNSMS_SetMSErrorInSession(session);
    }

    if (session->notify_ms_session_cancelled)
    {
        HNSMS_NotifyErrorToMS(session);
    }

    HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " session handle [%d] state[%d] session error [%d] notify MS [%s]",
        session->SessionHandle,
        session->hnsms_session_state,
        session->session_error,
        session->notify_ms_session_cancelled ? "TRUE":"FALSE"));

    HNSMS_UpdateSessionState(session ,E_HNSMS_SESSION_STATE_STOPPED);

    /*before free; copy the ip address to retrieve the pending session from same IP*/
    memcpy(session_dev_ip_addr, session->horizontal_dev_ip_addr, HNSM_REMOTE_DEVICE_IP_MAX_LENGTH);


/*Player has been stopped; could be due to some DLNA MT error/ timeout / services going down/ teardown
For services going down, handle need not be pushed and session should be completely freed;
For timeout of streaming start, handle should be pushed and session should be completely freed;
For timeout of keepalive, let the handle be pushed and session should be completely freed;
For teardown, session should be freed completely;
For DLNA MT error, session should not be freed if caller has set the wait for teardown flag otherwise
the handle should be pushed and session should be freed*/

#ifdef ENABLE_REF_API_SUPPORT
    if(session->session_error == E_HNSMS_SESSION_ERROR_TYPE_SERVICES_STOPPED)
    {
        /*free the sesion comepltely*/
        HNSMS_RemoveHandleFromFreedSessionList(session->SessionHandle);
        HNSMS_SessionFree(session);
    }
    else if (session->session_error == E_HNSMS_SESSION_ERROR_TYPE_TIMEOUT)
    {
        /*free the session completel; for both streaming start and keepalive timeout
        go for freeing the session completely; shold not honor any dlna mt request if
        timeout has happened*/
        HNSMS_AddHandleToFreedSessionList(session->SessionHandle);
        HNSMS_SessionFree(session);
    }
    else if(session->SessionInfo & E_HNSMS_SESSION_INFO_PLAYSESSION_STOPPED)
    {
        /*the stop event has come from teardown of playsession*/
        /*free the sesion comepltely*/
        HNSMS_SessionFree(session);
    }
    else
    {
        /*DLNA MT failure or channel change*/
        /*stop event has come; caller before calling player stop does set if the session is
        to be waited for teardown*/

        /*DLNA MT failure*/
        if(session->SessionInfo & E_HNSMS_SESSION_INFO_WAIT_FOR_TEARDOWN)
        {
            /*session should be waited for teardown*/
            /*donot free the session completely since the second dlna mt requets on the same play session
            should be honoured*/
            /*Clear only the params corresponding to old dlnamt request*/
            HNSMS_SessionFreeDLNAMTParams(session);

        }
        /*channel change*/
        else
        {
            /*this usecase will come when internal stop is invoked during channel change from the same client*/
            /*donot wait for teardown; free the session immedaitely*/
            HNSMS_AddHandleToFreedSessionList(session->SessionHandle);
            HNSMS_SessionFree(session);
        }

    }
#else
    HNSMS_SessionFree(session);
#endif

    if(NULL != (pending_session = HNSMS_SessionGetPendingHorizontalDevice(session_dev_ip_addr)))
    {
        HNSM_LOG_INFO ((HNSM_TRACE_INFO_INFO, " PENDING SESSION going to start session->handle: [%d] IP[%s] state [%d]",
            pending_session->SessionHandle,
            pending_session->horizontal_dev_ip_addr,
            pending_session->hnsms_session_state));

        HNSMS_HorizontalPendingStartRequest(pending_session);
    }

    return OK;
}