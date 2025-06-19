/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine - MediaPlayer                             *
*  Task/Module Name    :  Media Player                                        *
*  File Name           :  mediaplayer.c                                       *
*  Author              :  Vijay Prakash                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Media Player implementation to provide a unified    *
*                         playback functionality for Live tuning, Recorded    *
*                         content playback, VOD / HTTP playback.              *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   0.01  $$Author:   vijayp  $$Date:   Jun 01 2013 15:56:06    $ *
*                                                                             *
******************************************************************************/
/* TODO: Clean the header inclusions */
#include "type.h"
#include "hditype.h"
#include "device.h"
#include <nds/xstd.h>
#include "xtv1_037.h"
#include <string.h>
#include <stdio.h>

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "api_ffs.h"
#include "apierror.h"
#include "apiplay.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apirtc.h"
#include "api_cmm.h"
#include "apicaprv.h"
#include "apixdbg.h"
#include "apicontext.h"
#include "locator.h"
#include "appevent.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "appbase.h"
#include "context.h"
#include "transportstream.h"
#include "networksearch.h"
#include "dvbsim.h"
#include "streamstate.h"
#include "appeng_mutex.h"

#include "mediaplayer.h"
#include "mpagent.h"
#include "mpliveagent.h"
#include "mpvodagent.h"
#include "mphttpagent.h"

/*For Logger*/
#include "appenglog.h"

#ifdef FEATURE_VOD_DLD_SUPPORT
/* data provider */
#include "system_common.h"
#include "dp_api.h"
#include "db_client_api.h"
#include "dp_db_planner.h"
#include "dp_xtvutil.h"
#include "pvr_internal.h"
#include "db_client_internal.h"
#include "content_util.h"
#endif

#ifdef FEATURE_ANALYTICS_LOGGER
#include "nwm.h"
#include "event_logger.h"
#endif

#include "safe_lib.h"

#ifdef FEATURE_DASH_WIDEVINE_DRM
#include "ucos.h"
#ifdef FEATURE_MULTIDRM_SUPPORT
#include "mdrm_api.h"
#endif /* FEATURE_MULTIDRM_SUPPORT */
#endif /*FEATURE_DASH_WIDEVINE_DRM*/


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)        EPGE_MEDIAPLAYER_DBG(params)
    #define EPGE_MIL_DBG(params)   \
               APPENG_INFO_HDR;       \
               EngineDebug params
#else
    #define EPGE_DBG(params)
    #define EPGE_MIL_DBG(params)
#endif

/* Macros and constants */
#define MAX_MEDIAPLAYER_SESSIONS    EPGE_MAX_NUMBER_OF_CONTEXTS

#define FILL_MP_REQ_INFO(mpReqInfo, sessionHandle, contextId) \
                    mpReqInfo.session_handle = sessionHandle; \
                    mpReqInfo.context_id = contextId;


#define ARR_ELEMENTS(array) (sizeof(array)/sizeof(array[0]))

#define HTTP_LOCAL_HOST_LENGTH          (16)
#define HTTP_LOCAL_HOST_IDENTIFIDER     ("http://127.0.0.1")

/* Structure definitions */

typedef struct _MP_CLIENT_INFO
{
    BOOLEAN is_active;
    UBYTE client_name[MAX_CLIENT_NAME_LENGTH];
    MEDIAPLAYER_CALLBACK_FUNC callback_fn;
    MEDIAPLAYER_CLIENT_HANDLE client_handle;
} MP_CLIENT_INFO;

typedef struct _MP_PENDING_REQ_INFO
{
    MP_AGENT mp_agent;
    MEDIAPLAYER_START_PARAM start_param;
    MEDIAPLAYER_SESSION_HANDLE pending_session_handle;
} MP_PENDING_REQ_INFO;

typedef struct _MP_CONTEXT_DATA
{
    MP_PENDING_REQ_INFO mp_pending_req; /* Information of pending play request on this context */
    MEDIAPLAYER_STREAMING_INFO stream_info;
    MEDIAPLAYER_SESSION_HANDLE active_session_handle; /* Handle for the active session on this context */
    MP_AGENT mp_agent;     /* Media player agent playing the content on this context */
    CONTEXT_ID context_id;
    BOOLEAN is_active;
    BOOLEAN is_tr_pending; /* is_transition_pending for this context. */
    BOOLEAN is_pending_session_being_stopped; /* Indicates that a 'stop' on a pending session (not fully started) is being processed */
#ifdef FEATURE_CMAF_2_0
    MEDIAPLAYER_CLIENT_HANDLE client_handle;
#endif
} MP_CONTEXT_DATA;

typedef struct PLAYER_AGENT_CONTENT_MAP_
{
    MP_AGENT agent;               /* Player agent type */
    BYTE *content_url_prefix_1;    /* Mediaplayer specific format */
    BYTE *content_url_prefix_2;    /* Unified content identifier specific format */
} PLAYER_AGENT_CONTENT_MAP;

#ifdef FEATURE_PCM_PLAYER_SUPPORT
static MEDIAPLAYER_PCM_DATA_INFO f_pcm_data[MAX_SESSIONS_FOR_PCM];
static ULONG f_total_pcm_buffer_size = 0;
static USHORT f_pcm_session_id = 0;
#endif

#ifdef FEATURE_DASH_WIDEVINE_DRM
#define WV_PROVISIONING_RESPONSE_TIMEOUT 1000 /* (10 sec) */
OS_EVENT        *f_sem_CDM_provisioning = NULL;
static uint32_t f_wv_prov_response_length;
static uint8_t *f_wv_prov_response_data = NULL;
#endif /* FEATURE_DASH_WIDEVINE_DRM */

/*---------------------- Static Data Definitions -----------------------------*/

static MP_AGENT_INTERFACES *f_mp_agent_interfaces[MP_AGENTS_MAX] = {NULL};

static MP_CLIENT_INFO f_mp_client_info[MAX_MEDIAPLAYER_CLIENTS] = {{0,{0}, NULL, 0}};

static MP_CONTEXT_DATA f_mp_context_data[MAX_MEDIAPLAYER_SESSIONS] = {{{0},{0}}};
/* Language To Override In Advance between Live & Playback switching scenarios */
static MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO f_mp_override_language_info = {{0}};

/*--------------------Static Functions Declaration----------------------------*/

static MEDIAPLAYER_SESSION_HANDLE GetNewSessionHandle(void);

static MEDIAPLAYER_SESSION_HANDLE GetNewClientHandle(void);

static MEDIAPLAYER_STATUS DeterminePlayerAgentForContent(UBYTE *content_identifier, MP_AGENT *agent);

static MEDIAPLAYER_STATUS HandlePlayTransition(_in_ MP_AGENT agent,
                                                _in_ MEDIAPLAYER_START_PARAM *start_param,
                                                _in_ MP_CONTEXT_DATA *mp_context_data);

static MEDIAPLAYER_STATUS ValidatePlayRequest(_in_ MEDIAPLAYER_START_PARAM *start_param);

static MEDIAPLAYER_STATUS GetConextDataFromSessionHandle(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                     _out_ MP_CONTEXT_DATA **mp_context_data);

static MEDIAPLAYER_STATUS GetContextDataFromPendingSessionHandle(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                                 _out_ MP_CONTEXT_DATA **mp_context_data);

static MEDIAPLAYER_STATUS GetContextDataFromContextID(_in_ CONTEXT_ID context_id,
                                                     _out_ MP_CONTEXT_DATA **mp_context_data);

static MEDIAPLAYER_STATUS GetFreeMediaPlayerContextSlot(_out_ MP_CONTEXT_DATA **mp_context_data, _in_ CONTEXT_ID context_id);

static MEDIAPLAYER_STATUS CheckConflict(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                        _in_ MP_AGENT agent,
                                        _out_ MEDIAPLAYER_PLAY_REQUEST *request_state);
static MEDIAPLAYER_STATUS StartPlay(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                    _in_out_ MP_CONTEXT_DATA *mp_context_data,
                                    _out_ MEDIAPLAYER_PLAY_REQUEST *request_state);

static MEDIAPLAYER_STATUS ProcessPendingRequest(_in_ MP_CONTEXT_DATA *mp_context_data);

static BOOLEAN IsStreamActive(_in_ MP_CONTEXT_DATA *mp_context_data);

#ifdef FEATURE_PCM_PLAYER_SUPPORT
static STATUS AcquirePcmFile(UBYTE* content_id,CONTEXT_ID context_id, MEDIAPLAYER_SESSION_HANDLE *session_handle);

static BOOLEAN CheckIfSlotExistsForObjectTag(ULONG object_tag, USHORT* slot);

static BOOLEAN RetrieveSessionSlot(USHORT session_handle, USHORT* free_slot);

static void HTTP_Callback( ULONG event, void* payload,USHORT payload_size);

static BOOLEAN CheckIfUrlSlotExists(UBYTE* content_id);

static STATUS RetrieveFreeSlot(USHORT* free_slot);

static void ClearPcmSessionData(MEDIAPLAYER_SESSION_HANDLE session_handle);

#endif

#if defined (FEATURE_PCM_PLAYER_SUPPORT) || defined (FEATURE_ANALYTICS_LOGGER)
static MEDIAPLAYER_STATUS GetActiveContextId(_out_ CONTEXT_ID* context_id);
#endif

#ifdef FEATURE_VOD_DLD_SUPPORT
static MEDIAPLAYER_STATUS CheckAndUpdatePlayParams(MEDIAPLAYER_START_PARAM *play_start_param, MP_AGENT *agent);
static BOOLEAN IsAbrVodDownloadContent(const char* content_identifier, uint32_t *prog_id);
static MEDIAPLAYER_STATUS GetVodDownloadContentDBProperties(uint32_t prog_id, char*mpd_url, char *abr_vod_download_dir);
#endif

static BOOLEAN IsLanguageEqual(ISO639 *language_a, ISO639 *language_b);

static void StoreAdvanceOverrideLanguageInfo(MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO *override_language_info);

static void ClearAdvanceOverrideLanguageInfo(void);

static STATUS SetAdvanceOverrideLanguageInfo(MEDIAPLAYER_SESSION_HANDLE session_handle);

/*******************************************************************************
 *                              PUBLIC APIs                                    *
 ******************************************************************************/

#ifdef FEATURE_MULTIDRM_SUPPORT
static MDRM_API_STATUS ProvisioningResponseCallback(MDRM_API_RESPONSE *client_response)
{
    EPGE_ENTRY_DBG(("ProvisioningResponseCallback"));
    EPGE_DBG(("ProvisioningResponseCallback recieved"));

    f_wv_prov_response_length = 0;
    f_wv_prov_response_data = NULL;
    if (client_response != NULL)
    {
        if (client_response->status == MDRM_API_STATUS_OK)
        {
            f_wv_prov_response_length = (uint32_t) strlen(client_response->response.provisionin_params->params->param.provisionResponseData);
            EPGE_DBG(("Provision response length : %d", f_wv_prov_response_length));

            f_wv_prov_response_data = APIMalloc(f_wv_prov_response_length +1);
            if (NULL != f_wv_prov_response_data)
            {
#ifdef SAFEC_LIB_SUPPORT
                memcpy_s((void*)f_wv_prov_response_data, f_wv_prov_response_length, (const void*)client_response->response.provisionin_params->params->param.provisionResponseData, f_wv_prov_response_length);
#else
                memcpy((void*)f_wv_prov_response_data, (const void*)client_response->response.provisionin_params->params->param.provisionResponseData, f_wv_prov_response_length);
#endif /* SAFEC_LIB_SUPPORT */
                f_wv_prov_response_data[f_wv_prov_response_length] = '\0';
            }
        }
        else
        {
            uint32_t http_code;
            http_code = MDRM_API_MapMDRMResponseCodeToHTTPCode(client_response->status);
            f_wv_prov_response_length = MAX_ERROR_STR_LEN;
            f_wv_prov_response_data = APIMalloc(f_wv_prov_response_length);
            if (NULL != f_wv_prov_response_data)
            {
                sprintf(f_wv_prov_response_data,"%s%d","error:",http_code);
                f_wv_prov_response_data[MAX_ERROR_STR_LEN - 1] = '\0';
            }
        }

        (void)MDRM_API_DestroyRequest(client_response->request_handle);
    }

    if(f_sem_CDM_provisioning != NULL )
    {
        OSSemPost(f_sem_CDM_provisioning);
        EPGE_DBG((" Posting of f_sem_CDM_provisioning from MDRM provision response"));
    }
    else
    {
        /* As provision semaphore time our and or destroyed free the memory allocated for provisioning response */
        if (NULL != f_wv_prov_response_data)
        {
            APIFree((void*)f_wv_prov_response_data);
            f_wv_prov_response_data = NULL;
            f_wv_prov_response_length = 0;
        }
    }

    EPGE_DBG(("ProvisioningResponseCallback: status %d", MDRM_API_STATUS_OK));
    EPGE_EXIT_DBG(("ProvisioningResponseCallback"));
    return( MDRM_API_STATUS_OK );
}
#endif /* FEATURE_MULTIDRM_SUPPORT */

static STATUS PerformProvisioningRequest (uint8_t *provision_req_data, uint32_t prov_re_data_len)
{
    STATUS status = ERROR;
#ifdef FEATURE_MULTIDRM_SUPPORT
    MDRM_API_REQUEST_PARAMETERS request_params = {0};
    MDRM_API_REQ_RESP_PARAM_TYPE provisioningRequest[] = {
                                                       MDRM_API_PARAM_TYPE_S_PROVISIONING_DATA,
                                                      };
    UBYTE  num_of_params = 0;
    UBYTE loop_count  = 0;
    UBYTE provisioningData[REQUEST_BUFFER_MAX]={0};

    EPGE_ENTRY_DBG(("PerformProvisioningRequest"));
    num_of_params = sizeof(provisioningRequest)/sizeof(MDRM_API_REQ_RESP_PARAM_TYPE);

    request_params.request.provisionin_params =
        (MDRM_API_PROVISIONING_PARAMS*)APIMalloc(sizeof(MDRM_API_PROVISIONING_PARAMS));

    if(NULL != request_params.request.provisionin_params)
    {
        request_params.request.provisionin_params->params  =
                    (MDRM_API_REQ_RESP_PARAM*)APIMalloc(sizeof(MDRM_API_REQ_RESP_PARAM) * num_of_params);
        if( NULL != request_params.request.provisionin_params->params)
        {
           request_params.request_type = MDRM_API_REQUEST_TYPE_PROVISIONING_REQUEST;
           request_params.request.provisionin_params->number_of_params = num_of_params;

           for(; (loop_count < num_of_params); loop_count++)
           {
               request_params.request.provisionin_params->params[loop_count].param_type = provisioningRequest[loop_count];
               switch(provisioningRequest[loop_count])
               {
                    case MDRM_API_PARAM_TYPE_S_PROVISIONING_DATA:
#ifdef SAFEC_LIB_SUPPORT
                        strncpy_s((char *)provisioningData,(rsize_t)REQUEST_BUFFER_MAX,(char *)provision_req_data,(rsize_t)prov_re_data_len);
#else
                        strncpy((char *)provisioningData,(char *)provision_req_data,(rsize_t)prov_re_data_len);
#endif /* SAFEC_LIB_SUPPORT */
                        request_params.request.provisionin_params->params[loop_count].param.provisioningRequestData= (char *)provisioningData;
                    break;

                    default:
                        break;
               }
           }
           if(loop_count == num_of_params)
           {
                MDRM_API_STATUS mdrm_status = MDRM_API_STATUS_NOT_OK;
                MDRM_API_REQUEST_HANDLE mdrm_request_handle = MDRM_API_INVALID_REQUEST_HANDLE;
                EPGE_DBG(("MDRM_API_PerformRequest" ));
                mdrm_status = MDRM_API_PerformRequest(&request_params, (MDRM_API_USER_TAG)0, ProvisioningResponseCallback, &mdrm_request_handle);
                if(mdrm_status == MDRM_API_STATUS_OK)
                {
                    status = OK;
                    EPGE_DBG(("MDRM_API_PerformRequest sucess"));
                }
                else
                {
                    EPGE_ERROR_DBG(("Updating MDRM_API_PerformRequest failure."));
                }
           }
        }
    }
    if(NULL != request_params.request.provisionin_params)
    {
        if ( NULL != request_params.request.provisionin_params->params)
        {
            APIFree(request_params.request.provisionin_params->params);
        }
        APIFree(request_params.request.provisionin_params);
    }
#endif /* FEATURE_MULTIDRM_SUPPORT */
    EPGE_DBG(("PerformProvisioningRequest: status %d", status));
    EPGE_EXIT_DBG(("PerformProvisioningRequest"));
    return status;
}

STATUS ENGAPIMEDIAPLAYER_GetProvisioningData (
                        _in_ const uint8_t *provisioning_request_data,
                        _in_ uint32_t provisioning_request_length,
                        _out_ uint8_t *provisioning_response_data,
                        _in_out_ uint32_t  *provisioning_response_data_length)
{
    STATUS status = ERROR;
    char *buff = NULL;
    uint32_t max_provision_response_size = *provisioning_response_data_length;

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYER_GetProvisioningData"));

    /* reset to zero and update the actual value when the provisioning request is succeed */
    *provisioning_response_data_length = 0;

#ifdef FEATURE_DASH_WIDEVINE_DRM
    f_sem_CDM_provisioning = OSSemCreate(0);
    if(f_sem_CDM_provisioning == NULL)
    {
        EPGE_DBG(("OSSemCreate of provisioning failed"));
    }
    else
    {
        status = PerformProvisioningRequest(provisioning_request_data, provisioning_request_length);
        if (status == OK)
        {
            UBYTE result;
            OSSemPend(f_sem_CDM_provisioning,WV_PROVISIONING_RESPONSE_TIMEOUT,&result);
            if(result != OS_NO_ERR)
            {
                EPGE_ERROR_DBG(("OSSemPend for f_sem_CDM_provisioning timedout/ error !!!"));
                status = ERROR;
            }
            else
            {
                if (f_wv_prov_response_length < max_provision_response_size)
                {
                    if ( f_wv_prov_response_data != NULL && f_wv_prov_response_length > 0)
                    {
                        *provisioning_response_data_length = f_wv_prov_response_length;
                        if (NULL != provisioning_response_data)
                        {
#ifdef SAFEC_LIB_SUPPORT
                            memcpy_s((void*)provisioning_response_data, f_wv_prov_response_length, (const void*)f_wv_prov_response_data, f_wv_prov_response_length);
#else
                            memcpy((void*)provisioning_response_data, (const void*)f_wv_prov_response_data, f_wv_prov_response_length);
#endif /* SAFEC_LIB_SUPPORT */
                            provisioning_response_data[f_wv_prov_response_length] = '\0';

                            EPGE_DBG(("SRV provisionresponse = %s", provisioning_response_data));
                            status = OK;
                        }
                        else
                        {
                            status = ERROR;
                        }
                    }
                }
                else
                {
                    status = ERROR;
                }
            }
        }
        EPGE_DBG(("SRV provisionresponse length = %d", *provisioning_response_data_length));

        /* free the memory allocated for provisioning response */
        if (NULL != f_wv_prov_response_data)
        {
            APIFree((void*)f_wv_prov_response_data);
            f_wv_prov_response_data = NULL;
            f_wv_prov_response_length = 0;
        }

        if (OSSemDestroy(f_sem_CDM_provisioning) != OS_NO_ERR)
        {
          EPGE_DBG((" f_sem_CDM_provisioning OSSemDestroy Failed"));
        }
        f_sem_CDM_provisioning = NULL;
    }
#endif /* FEATURE_DASH_WIDEVINE_DRM */

    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYER_GetProvisioningData"));
    return status;
}

STATUS ENGAPIMEDIAPLAYERRegisterClient (_in_ char *client_name,
                                         _in_ MEDIAPLAYER_CALLBACK_FUNC  callback_fn,
                                         _out_ MEDIAPLAYER_CLIENT_HANDLE *client_handle)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    USHORT count = 0;
    BOOLEAN is_client_registered = FALSE;
#ifdef FEATURE_PCM_PLAYER_SUPPORT
    USHORT indx = 0;
#endif

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERRegisterClient"));

    if ((client_name == NULL) || (callback_fn == NULL)
        || (client_handle == NULL))
    {
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERRegisterClient: client_name [%s]", client_name));
    for (count = 0; count < MAX_MEDIAPLAYER_CLIENTS; count++)
    {
        if (strcmp((char*)f_mp_client_info[count].client_name, client_name) == 0)
        {
            EPGE_DBG(("ENGAPIMEDIAPLAYERRegisterClient: requested client is already "
                "registered with client_handle[0x%x]", f_mp_client_info[count].client_handle));

            is_client_registered = TRUE;
            break;
        }
    }
    /* If requesting client is not registered already, find for free slot
       for it and register. */
    if (FALSE == is_client_registered)
    {
        for (count = 0; count < MAX_MEDIAPLAYER_CLIENTS; count++)
        {
            if (f_mp_client_info[count].is_active == FALSE)
            {
                f_mp_client_info[count].is_active = TRUE;
                strncpy((char*)f_mp_client_info[count].client_name, client_name, MAX_CLIENT_NAME_LENGTH);
                f_mp_client_info[count].client_name[MAX_CLIENT_NAME_LENGTH - 1] = '\0';
                f_mp_client_info[count].callback_fn = callback_fn;
                f_mp_client_info[count].client_handle = GetNewClientHandle();
                EPGE_DBG(("ENGAPIMEDIAPLAYERRegisterClient: Registered the Client"
                    " with client_handle[0x%x]", f_mp_client_info[count].client_handle));
                break;
            }
        }

        if (MAX_MEDIAPLAYER_CLIENTS == count)
        {
            mp_status = MP_STATUS_MAX_CLIENT_LIMIT_EXCEEDED;
        }

#ifdef FEATURE_PCM_PLAYER_SUPPORT
        for(indx = 0; indx < MAX_SESSIONS_FOR_PCM; indx++)
        {
            memset(&f_pcm_data[indx],0,sizeof(MEDIAPLAYER_PCM_DATA_INFO));
        }
        f_total_pcm_buffer_size = 0;
        f_pcm_session_id = START_SESSION_INDEX_FOR_PCM_DATA;
        status = APIOfsRegisterClient((OFSFNCLBK)HTTP_Callback);
        if(status != OK)
        {
            EPGE_DBG(("ENGAPIMEDIAPLAYERRegisterClient: OFS Client registration failed"
                " with status[0x%x]", status));
        }
#endif
    }

    if (MP_STATUS_OK == mp_status)
    {
        *client_handle = f_mp_client_info[count].client_handle;
    }

    EPGE_DBG(("ENGAPIMEDIAPLAYERRegisterClient: client_name [%s], mp_status [%d] client_handle[0x%x]",
                client_name, mp_status, *client_handle));

    MEDIAPLAYER_MODULE_UNLOCK;

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERRegisterClient"));

    return status;
}

STATUS ENGAPIMEDIAPLAYERDeRegisterClient (_in_ MEDIAPLAYER_CLIENT_HANDLE client_handle)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    UBYTE count = 0;

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERDeRegisterClient"));

    if (client_handle == INVALID_PLAYER_CLIENT_HANDLE)
    {
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;

    for (count = 0; count < MAX_MEDIAPLAYER_CLIENTS; count++)
    {
        if (f_mp_client_info[count].client_handle == client_handle)
        {
            memset(&f_mp_client_info[count], 0, sizeof(MP_CLIENT_INFO));
            break;
        }
    }

    if (count == MAX_MEDIAPLAYER_CLIENTS)
    {
        mp_status = MP_STATUS_ERROR;
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERDeRegisterClient: client_handle [%d], mp_status [%d]",
                client_handle, mp_status));

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERDeRegisterClient"));

    return status;
}

STATUS ENGAPIMEDIAPLAYERGetContextInfoList (_in_out_ MEDIAPLAYER_CONTEXT_INFO *context_info_list,
                                            _out_ USHORT *no_contexts)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    UBYTE count = 0;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetContextInfoList"));

    if ((context_info_list == NULL) || (no_contexts == NULL))
    {
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;

    status = ENGAPIStreamStateGetContextIDList(context_id_list, no_contexts);

    if (OK == status)
    {
        for (count = 0; count < *no_contexts; count++)
        {
            context_info_list[count].context_id = context_id_list[count];
            status = ENGAPIContextIsPrimaryContext(context_id_list[count],
                                    &context_info_list[count].is_primary_context);
        }
    }
    else
    {
        mp_status = MP_STATUS_REQ_FAILED;
    }

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetContextInfoList: mp_status [%d],"
                        " No of contexts [%d]", mp_status, *no_contexts));

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetContextInfoList: Exit mp_status [%d]", mp_status));

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetContextInfoList"));
    return status;
}

#ifdef FEATURE_CMAF_2_0
/* Addition of Client handle - Please reffer
 * below link for more info
 * https://cisco.jiveon.com/thread/141263 */
STATUS ENGAPIMEDIAPLAYERStartPlay (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                    _in_ MEDIAPLAYER_CLIENT_HANDLE client_handle,
                                    _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle,
                                    _out_ MEDIAPLAYER_PLAY_REQUEST *request_state)
#else
STATUS ENGAPIMEDIAPLAYERStartPlay (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                    _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle,
                                    _out_ MEDIAPLAYER_PLAY_REQUEST *request_state)
#endif
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_AGENT agent = MP_AGENT_INVALID;
    MEDIAPLAYER_PLAY_REQUEST mp_request_state = MEDIAPLAYER_PLAY_REQUEST_NONE;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    BOOLEAN is_transition_req = FALSE;
    MEDIAPLAYER_SESSION_HANDLE previous_session_handle = INVALID_PLAYER_SESSION_HANDLE;
    MP_AGENT previous_mp_agent = MP_AGENT_INVALID;

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERStartPlay"));

    /* ALGORITHM:
    * 1. Validate the request
    * 2. Determine the type of the plug-in need to be used, based on the content type
    * 3. Create a new session for the live tune / playback request
    * 4. Call the respective plug-in function to process the request.
    */

    if ((start_param == NULL) || (session_handle == NULL)
        || (request_state == NULL))
    {
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;

    EPGE_MIL_DBG(("ENGAPIMEDIAPLAYERStartPlay: content_id [%s], context_id [%d]",
                start_param->content_id, start_param->context_id));

    mp_status = ValidatePlayRequest(start_param);
    if (MP_STATUS_OK == mp_status)
    {
        mp_status = DeterminePlayerAgentForContent(start_param->content_id, &agent);

        EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: DeterminePlayerAgentForContent() returned"
            " mp_status [%d], Player Agent [%d]", mp_status, agent));

#ifdef FEATURE_VOD_DLD_SUPPORT
        /* ABR vod download playback Logic.
             1. Check if content_uri is of  PEL:PVR type.
             2. Check if it is ABR vod downloaded content.
             3. If it is ABR vod downloaded content, then get the MPD URL and asset directory details from planner db.
             4. Override the selected agent to Http player agent and upate MPD URL and asset directory.
             5. asset directory will get passed all the way to core http player to set with AVCU.
             6. AVCU during playback will check is cache folder is set. If yes, then it stream from disk.
        */
        mp_status = CheckAndUpdatePlayParams(start_param, &agent);
#endif

        if ((MP_AGENT_INVALID == agent) || (NULL == f_mp_agent_interfaces[agent]))
        {
            EPGE_ERROR_DBG(("ENGAPIMEDIAPLAYERStartPlay: CONTENT NOT SUPPORTED"));
            status = ILLEGAL_FEATURE;
        }
    }

    if (MP_STATUS_OK == mp_status)
    {
#ifdef FEATURE_PCM_PLAYER_SUPPORT
        /* check if the incoming data is of wav format */
        if(NULL != strstr((char *)start_param->content_id, ".wav"))
        {
            /* request OFS for the file acquisition */

            EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: URL is wav file" ));
            status = AcquirePcmFile(start_param->content_id,start_param->context_id,session_handle);
            if(status == OK)
            {
                *request_state = MEDIAPLAYER_PLAY_REQUEST_INITIATED;
            }
            else
            {
                *request_state = MEDIAPLAYER_PLAY_REQUEST_FAILED;
            }
        }
        else
#endif
        {
            /* ALGORITHM:
            * 1.
            * 1. Check if any playback request is already pending. If so, update the exisiting session or
            *     create a new session otherwise.
            * 2. Handle the state transition, if required.
            * 2. Request for starting the playback
            * 3. Update the out parameters, session_handle & request_state.
            */
            mp_status = GetContextDataFromContextID(start_param->context_id, &mp_context_data);

            if ((MP_STATUS_OK == mp_status) && IsStreamActive(mp_context_data))
            {
                /* A Media Player session is active on requested Context. Handle it. */
                if (mp_context_data->is_tr_pending == FALSE)
                {
                    if (agent != mp_context_data->mp_agent)
                    {
                        /*  Play request is for different agent / type of content. Media Player transition is required.*/
                        is_transition_req = TRUE;
                        EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: Play request for different Plug-in. Need MP transition."));
                    }
                    else
                    {
                        EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: Play request for same Plug-in. No MP transition required."));
                    }
                }
                else
                {
                    /* There is a pending play request. Update the pending session with new request. */
                    is_transition_req = TRUE;
                }

                if (is_transition_req == TRUE)
                {
                    previous_session_handle = mp_context_data->active_session_handle;
                    previous_mp_agent = mp_context_data->mp_agent;
                    mp_status = CheckConflict(start_param, agent, &mp_request_state);
                    *request_state = mp_request_state;
                    EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: CheckConflict returned mp_status [%d]", mp_status));
                    /* Handle transition. Session info will be updated after the transition. */
                    if((MP_STATUS_RESOURCE_UNAVAILABLE != mp_status) && (MP_STATUS_INVALID_PARAMETER != mp_status))
                    {
                        mp_status = HandlePlayTransition(agent, start_param, mp_context_data);

                        EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: HandlePlayTransition() returned mp_status [%d]", mp_status));

                        /* Procees for Playing the requested content, if nothing is pending in the transition. */
                        if (MP_STATUS_OK == mp_status)
                        {
                            /* Nothing need to be done. */
                            EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: Requested to stop existing playback session. "
                                                "Can process new play request."));
                        }
                        else if (MP_STATUS_ASYNC == mp_status)
                        {
                            mp_request_state = MEDIAPLAYER_PLAY_REQUEST_PENDING;
                            EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: Requested to stop existing playback session. "
                                                "Have to wait for STOP notification for processing play request."));
                        }
                        else
                        {
                            mp_request_state = MEDIAPLAYER_PLAY_REQUEST_FAILED;
                            EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: Failed to stop existing playback session. "
                                                "Can not process play request. :( "));
                        }
                    }
                }
            }
            else if (NULL == mp_context_data)
            {
                /* No session is active on requested Context. Get a slot for it. */
                mp_status = GetFreeMediaPlayerContextSlot(&mp_context_data, start_param->context_id);
            }

            if ((MP_STATUS_OK == mp_status) && (FALSE == mp_context_data->is_tr_pending))
            {
                previous_session_handle = mp_context_data->active_session_handle;
                previous_mp_agent = mp_context_data->mp_agent;
                mp_context_data->active_session_handle = GetNewSessionHandle();
                mp_context_data->mp_agent = agent;
                mp_context_data->is_pending_session_being_stopped = FALSE;

                mp_status = StartPlay(start_param, mp_context_data, &mp_request_state);
                EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: StartPlay() returned mp_status [%d]", mp_status));
                *request_state = mp_request_state;
            }

            /*  On processing the request successfully, fill the session handle &
                request status to be returned to Client.
                Both these will have valid values only on success. */
            if ((MP_STATUS_OK == mp_status) || (MP_STATUS_ASYNC == mp_status))
            {
                if (mp_context_data->is_tr_pending == TRUE)
                {
                    /* Get the new session handle and store it, once active session
                       is destroyed, reassign pending session handle to active
                       session handle. */
                    mp_context_data->mp_pending_req.pending_session_handle = GetNewSessionHandle();
                    mp_context_data->is_pending_session_being_stopped = FALSE;
                    *session_handle = mp_context_data->mp_pending_req.pending_session_handle;
                }
                else
                {
                    *session_handle = mp_context_data->active_session_handle;
                }
#ifdef FEATURE_CMAF_2_0
                mp_context_data->client_handle = client_handle;
#endif
                *request_state = mp_request_state;
                status = OK;
                EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: session_handle [%lu], request_state [%lu]",
                                *session_handle, *request_state));
            }
            else if (MP_STATUS_RESOURCE_UNAVAILABLE == mp_status)
            {
                mp_context_data->active_session_handle = previous_session_handle;
                mp_context_data->mp_agent = previous_mp_agent;
                *request_state = mp_request_state;
                status = ERROR;
            }
            else
            {
                EPGE_ERROR_DBG(("ENGAPIMEDIAPLAYERStartPlay: Failed to Start Play."));
                status = ERROR; /* STATUS_RESOURCE_UNAVAILABLE is not defined in apitype.h*/
            }
        }
    }

#ifdef FEATURE_ANALYTICS_LOGGER
    /* When tune is initiated from QML, session creation has to be notified to logging service
    * when there is no conflict detected and when tune is success.
    */
    if (status == OK && agent == MP_AGENT_LIVE_TUNE)
    {
        NotifyLiveStartSession(start_param->content_id, start_param->context_id);
    }
#endif

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERStartPlay: Exit mp_status [%d], return status [%d]", mp_status, status));
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERStartPlay"));
    return status;
}

/* Method to Request playback stop.
 * After play stop requested the session handle is not valid.
 */
STATUS ENGAPIMEDIAPLAYERStopPlay (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle )
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    BOOLEAN stopping_inactive = FALSE;
    MP_REQ_INFO mp_req_info = {0};
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_str_notify_pl = {0};
    MP_AGENT agent = MP_AGENT_INVALID;
#ifdef FEATURE_PCM_PLAYER_SUPPORT
    MEDIAPLAYER_PCM_AUDIO_STOPPED_PL stop_payload;
#endif

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERStopPlay"));

    if (session_handle == INVALID_PLAYER_SESSION_HANDLE)
    {
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;
#ifdef FEATURE_PCM_PLAYER_SUPPORT
    if((session_handle >= START_SESSION_INDEX_FOR_PCM_DATA) && (session_handle < END_SESSION_INDEX_FOR_PCM_DATA))
    {
        status = APIStopPCMPlay();
        if(status == OK)
        {
            stop_payload.session_handle = session_handle;
            APISendSelfEvent(AP_EV_MISC_PCM_AUDIO_STOPPED, (void *)&stop_payload,sizeof(MEDIAPLAYER_PCM_AUDIO_STOPPED_PL));
            mp_status = MP_STATUS_OK;
        }
    }
    else
#endif
    {
        mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);

        if (MP_STATUS_OK == mp_status)
        {
            FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
            if (f_mp_agent_interfaces[mp_context_data->mp_agent])
                mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->stop_play(&mp_req_info);
        }
        else if (MP_STATUS_INVALID_SESSION == mp_status)
        {
            mp_status = GetContextDataFromPendingSessionHandle(session_handle, &mp_context_data);
            if ((MP_STATUS_OK == mp_status) && (NULL != mp_context_data))
            {
                mp_context_data->is_pending_session_being_stopped = TRUE;
                stopping_inactive = TRUE;
            }
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    if (stopping_inactive)
    {
        mp_str_notify_pl.content_type = MEDIAPLAYER_CONTENT_TYPE_LAST;

        DeterminePlayerAgentForContent(mp_context_data->mp_pending_req.start_param.content_id, &agent);
        if ((MP_AGENT_INVALID != agent)
            && (NULL != f_mp_agent_interfaces[agent])
            && (NULL != f_mp_agent_interfaces[agent]->query_agent))
        {
            f_mp_agent_interfaces[agent]->query_agent(MP_QUERY_CONTENT_TYPE,
                                                      &(mp_context_data->mp_pending_req.start_param),
                                                      (void*) &mp_str_notify_pl.content_type);
        }
        mp_str_notify_pl.context_id = mp_context_data->mp_pending_req.start_param.context_id; /* Is this right ? */
        mp_str_notify_pl.session_handle = session_handle;
        mp_str_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PLAY_STOPPED;
        mp_str_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_NONE;
        mp_str_notify_pl.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
        EPGE_DBG(("ENGAPIMEDIAPLAYERStopPlay: Notifying stop complete on inactive sesssion [%d]", session_handle));
        MEDIAPLAYER_Notify(&mp_str_notify_pl);
    }
    EPGE_DBG(("ENGAPIMEDIAPLAYERStopPlay: Exit mp_status [%d]", mp_status));

    status = ((MP_STATUS_OK == mp_status) || (MP_STATUS_ASYNC == mp_status))? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERStopPlay"));
    return status;
}

/* Method to set playback speed.
 * No validation for the given speed value as the capability is dependent to target platform.
 */
STATUS ENGAPIMEDIAPLAYERSetSpeed (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                  _in_ LONG speed,
                                  _out_ MEDIAPLAYER_REQUEST_STATUS *req_status)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};
#ifdef FEATURE_PCM_PLAYER_SUPPORT
    USHORT session_slot = 0;
    PCM_DATA pcm_data = {0};
    MEDIAPLAYER_PCM_AUDIO_PAUSE_STATE_PL pause_payload;
    MEDIAPLAYER_PCM_AUDIO_PLAYING_PL    play_payload;
#endif

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERSetSpeed"));

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (NULL == req_status))
    {
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;
   EPGE_DBG(("ENGAPIMEDIAPLAYERSetSpeed:  session_handle [%d] speed [%d]", session_handle,speed));

#ifdef FEATURE_PCM_PLAYER_SUPPORT
    if((session_handle >= START_SESSION_INDEX_FOR_PCM_DATA) && (session_handle < END_SESSION_INDEX_FOR_PCM_DATA))
    {
        if(speed == 0)
        {
            pause_payload.session_handle = session_handle;
            APISendSelfEvent(AP_EV_MISC_PCM_AUDIO_PAUSED, (void *)&pause_payload,
                sizeof(MEDIAPLAYER_PCM_AUDIO_PAUSE_STATE_PL));
            mp_status = MP_STATUS_OK;
        }
        else
        {
            if((RetrieveSessionSlot(session_handle,&session_slot) == TRUE) &&
                (f_pcm_data[session_slot].pcm_buffer_size != 0))
            {
                pcm_data.pcm_buffer = f_pcm_data[session_slot].pcm_buffer;
                pcm_data.length = f_pcm_data[session_slot].pcm_buffer_size;
                pcm_data.channels = f_pcm_data[session_slot].channels;
                pcm_data.sample_rate = f_pcm_data[session_slot].sample_rate;
                pcm_data.sample_size = f_pcm_data[session_slot].sample_size;
                status = APIStartPCMPlay(pcm_data);
                if(status == OK)
                {
                    f_pcm_data[session_slot].is_playing = TRUE;
                    play_payload.session_handle = session_handle;
                    APISendSelfEvent(AP_EV_MISC_PCM_AUDIO_PLAYING, (void *)&play_payload,
                        sizeof(MEDIAPLAYER_PCM_AUDIO_PLAYING_PL));
                    mp_status = MP_STATUS_OK;
                    EPGE_DBG(("ENGAPIMEDIAPLAYERSetSpeed: APIPlayPCMData status %d",status));

                }
            }
            else
            {
                mp_status = MP_STATUS_ERROR;
            }
        }
    }
    else
#endif
    {
        mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);

        if (MP_STATUS_OK == mp_status)
        {
            FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
            if (f_mp_agent_interfaces[mp_context_data->mp_agent])
                mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->set_speed(&mp_req_info, speed, req_status);
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERSetSpeed: Exit mp_status [%d]", mp_status));

    status = ((MP_STATUS_OK == mp_status) || (MP_STATUS_ASYNC == mp_status))? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERSetSpeed"));
    return status;
}

/* Method to Set the playback position
 */
STATUS ENGAPIMEDIAPLAYERSetPosition (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                     _in_ MEDIAPLAYER_OFFSET origin,
                                     _in_ LONG position )
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERSetPosition"));

    if (session_handle == INVALID_PLAYER_SESSION_HANDLE)
    {
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;

#ifdef FEATURE_PCM_PLAYER_SUPPORT
    if((session_handle >= START_SESSION_INDEX_FOR_PCM_DATA) && (session_handle < END_SESSION_INDEX_FOR_PCM_DATA))
    {
        mp_status = MP_STATUS_OK;
    }
    else
#endif
    {
        mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);

        if (MP_STATUS_OK == mp_status)
        {
            FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
            if (f_mp_agent_interfaces[mp_context_data->mp_agent])
                mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->set_position(&mp_req_info,
                                                            origin, position);
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERSetPosition: Exit mp_status [%d]", mp_status));

    status = ((MP_STATUS_OK == mp_status) || (MP_STATUS_ASYNC == mp_status))? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERSetPosition"));
    return status;
}


/* Method to get playback speed
 */
STATUS ENGAPIMEDIAPLAYERGetSpeed (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                  _out_ LONG *speed )
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetSpeed"));

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (speed == NULL))
    {
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;

 #ifdef FEATURE_PCM_PLAYER_SUPPORT
    if((session_handle >= START_SESSION_INDEX_FOR_PCM_DATA) && (session_handle < END_SESSION_INDEX_FOR_PCM_DATA))
    {
        *speed = 0;
        mp_status = MP_STATUS_OK;
     }
    else
#endif
    {
        mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);

        if (MP_STATUS_OK == mp_status)
        {
            FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
            if (f_mp_agent_interfaces[mp_context_data->mp_agent])
                mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_speed(&mp_req_info, speed);
        }
    }
    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetSpeed: Exit mp_status [%d]", mp_status));

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetSpeed"));
    return status;
}

/* Method to get the playback position
 */
STATUS ENGAPIMEDIAPLAYERGetPosition (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                     _out_ LONG *position )
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetPosition"));

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (position == NULL))
    {
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;

#ifdef FEATURE_PCM_PLAYER_SUPPORT
    if((session_handle >= START_SESSION_INDEX_FOR_PCM_DATA) && (session_handle < END_SESSION_INDEX_FOR_PCM_DATA))
    {
        *position = 0;
        mp_status = MP_STATUS_OK;
        EPGE_DBG(("ENGAPIMEDIAPLAYERGetPosition: position %d",*position));
     }
    else
#endif
    {
        mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);

        if (MP_STATUS_OK == mp_status)
        {
            FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
            if (f_mp_agent_interfaces[mp_context_data->mp_agent])
                mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_position(&mp_req_info, position);
        }
    }
    MEDIAPLAYER_MODULE_UNLOCK;

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetPosition"));
    return status;
}

/* Method to get the content duration
 */
STATUS ENGAPIMEDIAPLAYERGetContentDuration (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                            _out_ ULONG *duration )
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};
#ifdef FEATURE_PCM_PLAYER_SUPPORT
    USHORT free_slot;
#endif

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetContentDuration"));

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (duration == NULL))
    {
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;

#ifdef FEATURE_PCM_PLAYER_SUPPORT
    if((session_handle >= START_SESSION_INDEX_FOR_PCM_DATA) && (session_handle < END_SESSION_INDEX_FOR_PCM_DATA))
    {
        if(RetrieveSessionSlot(session_handle,&free_slot) == TRUE)
        {
            *duration = f_pcm_data[free_slot].duration;
            mp_status = MP_STATUS_OK;
        }
    }
    else
#endif
    {
        mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);

        if (MP_STATUS_OK == mp_status)
        {
            FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
            if (f_mp_agent_interfaces[mp_context_data->mp_agent])
                mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_duration(&mp_req_info, duration);
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetContentDuration"));
    return status;
}


/* Method to get the available audio track of playback
*/
STATUS  ENGAPIMEDIAPLAYERGetAudioTrackList(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ MEDIAPLAYER_AUDIO_TRACK_LIST *audio_track_list)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackList"));

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (audio_track_list == NULL))
        return status;

    MEDIAPLAYER_MODULE_LOCK;

    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->get_audio_track_list)
        {
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_audio_track_list(&mp_req_info,
                audio_track_list);
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackList"));
    return status;
}

/* Method to get the available ads in this playback
*/
STATUS  ENGAPIMEDIAPLAYERGetAdList(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ MEDIAPLAYER_AD_LIST *ad_list)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};
    int i=0;

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetAdList"));

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (ad_list == NULL))
        return status;

    MEDIAPLAYER_MODULE_LOCK;

    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->get_ad_list)
        {
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_ad_list(&mp_req_info,
                                                                                        ad_list);
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;

    EPGE_MIL_DBG(("ENGAPIMEDIAPLAYERGetAdList AdListcount=%u status=%d mp_status=%d",ad_list->ad_count,status,mp_status));
    for(i=0;i<ad_list->ad_count;i++)
    {
        EPGE_MIL_DBG(("ENGAPIMEDIAPLAYERGetAdList Adindex=%d startpos=%d endpos=%d iframes=%d total=%u",i,ad_list->ad_info[i].start_position,ad_list->ad_info[i].end_position,ad_list->ad_info[i].iframe_count,ad_list->ad_count));
    }
    EPGE_MIL_DBG(("ENGAPIMEDIAPLAYERGetAdList [contentInfo start=%lu end=%lu]",ad_list->content_info.start_position,ad_list->content_info.end_position));
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetAdList"));
    return status;
}

/* Method to get count of ads in this playback
*/
STATUS  ENGAPIMEDIAPLAYERGetAdListCount(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ USHORT *ad_list_count)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};
    MEDIAPLAYER_AD_LIST ad_list;

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetAdListCount"));

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (NULL == ad_list_count))
        return status;

    MEDIAPLAYER_MODULE_LOCK;

    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->get_ad_list)
        {
            ad_list.ad_info = NULL;
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_ad_list(
                            &mp_req_info, &ad_list);

            *ad_list_count = ad_list.ad_count;
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_MIL_DBG(("ENGAPIMEDIAPLAYERGetAdListCount mp_status %ld ad_list_count %d",
        mp_status, *ad_list_count));

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;

    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetAdListCount"));
    return status;
}

/* Method to get important metadat in this playback
*/
STATUS  ENGAPIMEDIAPLAYERGetMetadata(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ MEDIAPLAYER_METADATA *mp_metadata)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetMetadata"));

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (NULL == mp_metadata))
        return status;

    MEDIAPLAYER_MODULE_LOCK;

    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);

        /* Fill the content_type based on the agent. */
        if(mp_context_data->mp_agent == MP_AGENT_HTTP_PLAYER)
        {
            mp_metadata->content_type = CONTENT_TYPE_VOD;
        }
        else if(mp_context_data->mp_agent == MP_AGENT_LIVE_TUNE)
        {
            mp_metadata->content_type = CONTENT_TYPE_LINEAR;
        }
        else
        {
            mp_metadata->content_type = CONTENT_TYPE_UNKNOWN;
        }

        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->get_metadata)
        {
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_metadata(
                            &mp_req_info, mp_metadata);
        }
        else
        {
            EPGE_DBG(("ENGAPIMEDIAPLAYERGetMetadata(): mp_agent OR mp_agent]->get_metadata not available."));
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetMetadata mp_status %ld content_type = %d",
        mp_status, mp_metadata->content_type));

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;

    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetMetadata"));

    return status;
}

STATUS ENGAPIMEDIAPLAYERGetBufferProgressMetadata  ( _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                                    _out_ MEDIAPLAYER_BUFFER_PROGRESS_METADATA *mp_buffer_progress_metadata)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetBufferProgressMetadata"));

    if ((mp_buffer_progress_metadata == NULL) || (session_handle == INVALID_PLAYER_SESSION_HANDLE))
    {
        status =  ILLEGAL_PARAMETER;
    }
    else
    {
        MEDIAPLAYER_MODULE_LOCK;

        EPGE_DBG(("ENGAPIMEDIAPLAYERGetBufferProgressMetadata: session_handle [%d]",session_handle));

        mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
        if (MP_STATUS_OK == mp_status)
        {
            FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
            if((f_mp_agent_interfaces[mp_context_data->mp_agent]) && (mp_context_data->mp_agent == MP_AGENT_HTTP_PLAYER))
            {
                mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_play_buffer_progress_metadata(&mp_req_info, mp_buffer_progress_metadata);
                if(mp_status != MP_STATUS_OK)
                {
                    EPGE_DBG(("ENGAPIMEDIAPLAYERGetBufferProgressMetadata: failed with mp_status [%d]", mp_status));
                }
            }
        }
        MEDIAPLAYER_MODULE_UNLOCK;
    }
    EPGE_DBG(("ENGAPIMEDIAPLAYERGetBufferProgressMetadata mp_status %ld",mp_status));

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetBufferProgressMetadata"));
    return status;

}

/* Method to enable metioned audio track.
*/
STATUS  ENGAPIMEDIAPLAYEREnableAudioTrack(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _in_ USHORT audio_track_id)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYEREnableAudioTrack"));

    if (session_handle == INVALID_PLAYER_SESSION_HANDLE)
        return status;

    MEDIAPLAYER_MODULE_LOCK;

    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->enable_audio_track)
        {
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->enable_audio_track(&mp_req_info,
                audio_track_id);
#ifdef FEATURE_ANALYTICS_LOGGER
            NotifyTrackChange(session_handle, mp_context_data->context_id, TrackTypeAudio, audio_track_id);
#endif
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackList"));
    return status;
}

STATUS  ENGAPIMEDIAPLAYERGetAudioTrackInfo(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _in_ USHORT audio_track_id, _out_ MEDIAPLAYER_AUDIO_TACK_INFO *audio_track_info)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackInfo"));

    if (session_handle == INVALID_PLAYER_SESSION_HANDLE)
        return status;

    MEDIAPLAYER_MODULE_LOCK;


    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->get_audio_track_info)
        {
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_audio_track_info(&mp_req_info,
                audio_track_id, audio_track_info);
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;
    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackInfo audio_track_id %ld ", audio_track_id));

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetAudioTrackInfo"));
    return status;
}

/* Method to get the count of audio tracks available for playback.
 */
STATUS  ENGAPIMEDIAPLAYERGetNumberOfAudioTracks(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ USHORT *audio_tracks_count)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetNumberOfAudioTracks"));

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (NULL == audio_tracks_count))
        return status;

    MEDIAPLAYER_MODULE_LOCK;

    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->get_number_of_audio_tracks)
        {
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_number_of_audio_tracks(
                            &mp_req_info, audio_tracks_count);
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetNumberOfAudioTracks mp_status %ld audio_tracks_count %d",
        mp_status, *audio_tracks_count));

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetNumberOfAudioTracks"));
    return status;
}
/* Method to get the count of text tracks available for playback.
 */
STATUS  ENGAPIMEDIAPLAYERGetNumberOfTextTracks(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _out_ USHORT *text_tracks_count)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetNumberOfTextTracks"));

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (NULL == text_tracks_count))
        return status;

    MEDIAPLAYER_MODULE_LOCK;

    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->get_number_of_text_tracks)
        {
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_number_of_text_tracks(
                            &mp_req_info, text_tracks_count);
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetNumberOfTextTracks mp_status %ld text_tracks_count %d",
        mp_status, *text_tracks_count));

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetNumberOfTextTracks"));
    return status;
}

STATUS  ENGAPIMEDIAPLAYERGetTextTrackInfo(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _in_ USHORT text_track_id, _out_ MEDIAPLAYER_TEXT_TRACK_INFO *text_track_info)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetTextTrackInfo"));

    if (session_handle == INVALID_PLAYER_SESSION_HANDLE)
        return status;

    MEDIAPLAYER_MODULE_LOCK;


    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->get_text_track_info)
        {
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_text_track_info(&mp_req_info,
                text_track_id, text_track_info);
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetTextTrackInfo text_track_id %ld ", text_track_id));

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetTextTrackInfo"));
    return status;
}

STATUS  ENGAPIMEDIAPLAYEREnableTextTrack(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
    _in_ USHORT text_track_id)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYEREnableTextTrack"));

    if (session_handle == INVALID_PLAYER_SESSION_HANDLE)
        return status;

    MEDIAPLAYER_MODULE_LOCK;

    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->enable_text_track)
        {
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->enable_text_track(&mp_req_info,
                text_track_id);
#ifdef FEATURE_ANALYTICS_LOGGER
            NotifyTrackChange(session_handle, mp_context_data->context_id, TrackTypeText, text_track_id);
#endif
        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYEREnableTextTrack"));
    return status;
}

STATUS ENGAPIMEDIAPLAYERSetLanguageInAdvance(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                _in_ MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO *override_language_info)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERSetLanguageInAdvance"));

    EPGE_DBG(("audio[%c%c%c] subtitle[%c%c%c] content_type [%s] audio_type: %d sub_std: %d subt_type: %d\n",
                    override_language_info->audio_language.lang[0],override_language_info->audio_language.lang[1],override_language_info->audio_language.lang[2],
                    override_language_info->subtitle_language.lang[0],override_language_info->subtitle_language.lang[1],override_language_info->subtitle_language.lang[2],
                    override_language_info->content_type, override_language_info->audio_type,
                    override_language_info->subtitle_info.standard, override_language_info->subtitle_info.sub_type));

    if (session_handle == INVALID_PLAYER_SESSION_HANDLE || override_language_info == NULL)
        return status;

    MEDIAPLAYER_MODULE_LOCK;

    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        /* Store the given audio & subtitle language to override in mediaplayer & core cache, while
           switching to Live to Playback (Restart Playback or Playback content) and Vice-versa */
        StoreAdvanceOverrideLanguageInfo(override_language_info);

        SetAdvanceOverrideLanguageInfo(session_handle);
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERSetLanguageInAdvance"));
    return status;
}

/* Method to update the current session handle in case of tuning to same service*/
STATUS ENGAPIMEDIAPLAYERUpdateCurrentHandle(CONTEXT_ID context_id,MEDIAPLAYER_SESSION_HANDLE cur_session_handle)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    BOOLEAN is_valid = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERUpdateCurrentHandle"));
    MEDIAPLAYER_MODULE_LOCK;

    status = ENGAPIContextIsValid(context_id, &is_valid);
    if (FALSE == is_valid)
    {
        mp_status = MP_STATUS_INVALID_PARAMETER;
    }
      if (MP_STATUS_OK == mp_status)
    {
        mp_status = GetContextDataFromContextID(context_id, &mp_context_data);
        if (MP_STATUS_OK == mp_status)
        {
            /* Updating the current active session handle with  current session handle*/
            mp_context_data->active_session_handle = cur_session_handle;
        }
    }
    MEDIAPLAYER_MODULE_UNLOCK;
    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetCurrentStreamingInfo"));
    return status;
}


/* Method to get the current decoding streaming content information
 */
STATUS ENGAPIMEDIAPLAYERGetCurrentStreamingInfo (_in_ CONTEXT_ID context_id,
                                                 _out_ MEDIAPLAYER_STREAMING_INFO *streaming_info)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    BOOLEAN is_valid = FALSE;

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetCurrentStreamingInfo"));

    if (streaming_info == NULL)
    {
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;

    status = ENGAPIContextIsValid(context_id, &is_valid);
    if (FALSE == is_valid)
    {
        mp_status = MP_STATUS_INVALID_PARAMETER;
    }

    if (MP_STATUS_OK == mp_status)
    {
        mp_status = GetContextDataFromContextID(context_id, &mp_context_data);

        if (MP_STATUS_OK == mp_status)
        {
            *streaming_info = mp_context_data->stream_info;
            streaming_info->session_handle = mp_context_data->active_session_handle;

        }
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetCurrentStreamingInfo"));
    return status;
}


STATUS  ENGAPIMEDIAPLAYERCatchUpWithLive(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,  _out_ XULONG * conflict_handle)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};
    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERCatchUpWithLive"));

    if ((session_handle == INVALID_PLAYER_SESSION_HANDLE) || (conflict_handle == NULL))
        return status;

    MEDIAPLAYER_MODULE_LOCK;
    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->catch_up_with_live)
        {
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->catch_up_with_live(&mp_req_info,
            conflict_handle);
        }
    }
    MEDIAPLAYER_MODULE_UNLOCK;

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    return status;
}

/* Method to release audio resources
*/
STATUS ENGAPIMEDIAPLAYERReleaseAudioResources(void)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERReleaseAudioResources"));

    MEDIAPLAYER_MODULE_LOCK;

    status = APIReleaseAudioResources();

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERReleaseAudioResources status = %u",status));
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERReleaseAudioResources"));

    return status;
}

/* Method to reacquire audio resources
*/
STATUS ENGAPIMEDIAPLAYERReacquireAudioResources(void)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERReacquireAudioResources"));

    MEDIAPLAYER_MODULE_LOCK;

    status = APIReacquireAudioResources();

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERReacquireAudioResources status = %u",status));
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERReacquireAudioResources"));

    return status;
}

/* Method to get audio resources release status
*/
STATUS ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus(BOOLEAN *is_released)
{
    STATUS status = NOT_OK;

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus"));

    MEDIAPLAYER_MODULE_LOCK;

    if (NULL != is_released)
    {
        status = APIGetAudioResourcesReleaseStatus(is_released);
        EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus: status: %u is_released: %d",
            status, *is_released));
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus status = %u",status));
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetAudioResourcesReleaseStatus"));

    return status;
}

/* Method to Get Secure Video Pipeline (SVP) enabled status from client config
 */

STATUS ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus(_out_ BOOLEAN *secure_video_pipeline_status)
{
  STATUS status = NOT_OK;
  EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus"));
  if (NULL != secure_video_pipeline_status) {
     *secure_video_pipeline_status  =  CLIENT_IsSecureVideoPipelineEnabled();
     status = OK;
  }
  EPGE_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus status = %u",status));
  EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetSecureVideoPiplineEnabledStatus Exit"));
  return status;
}

STATUS ENGAPIMEDIAPLAYERPlayPcmData(_in_ PCM_DATA *pcmdata)
{
  STATUS status = NOT_OK;
  PCM_AUDIO_DATA pcm_data = {0};
  EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERPlayPcmData"));
  pcm_data.pcm_buffer = pcmdata->pcm_buffer;
  pcm_data.length = pcmdata->length;
  pcm_data.channels = pcmdata->channels;
  pcm_data.sample_rate = pcmdata->sample_rate;
  pcm_data.sample_size = pcmdata->sample_size;

  status = APIPcmPlayerInjectData(pcm_data);

  EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERPlayPcmData Exit"));
  return status;
}

STATUS ENGAPIMEDIAPLAYERStopPcmPlay(void)
{
    STATUS status = NOT_OK;
    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERStopPcmData"));

    status = APIPcmPlayerStopInjectingData();

    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERStopPcmData Exit"));
    return status;
}


/*******************************************************************************
 *                          Public Function Within AppEngine                                                             *
 ******************************************************************************/

void MEDIAPLAYER_Init(void)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    mp_status = MPLiveAgent_Initialise();

#if ( defined FEATURE_CABLE_VOD || defined FEATURE_IP_VOD )
    mp_status |= MPVodAgent_Initialise();
#endif

#if ( defined FEATURE_IP_HTTP_TS_PLAYBACK || defined FEATURE_NONTS_PLAYBACK )
    mp_status |= MPHttpAgent_Initialise();
#endif

    EPGE_DBG(("MEDIAPLAYER_Init(): Exit mp_status [%d]", mp_status));
}

/* Method to notify the event happened at plug-in to mediaplayer.
 */
BOOLEAN MEDIAPLAYER_Notify (_in_ MEDIAPLAYER_NOTIFY_PAYLOAD *mp_str_notify_pl)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    BOOLEAN is_event_consumed = FALSE;
    UBYTE count = 0;
    int32_t ret_strcmp = 0; /* Safec strcmp_s return value */
    BOOLEAN notification_for_pending_handle = FALSE;

    EPGE_ENTRY_DBG(("MEDIAPLAYER_Notify"));

    if (mp_str_notify_pl == NULL)
    {
        mp_status = MP_STATUS_INVALID_PARAMETER;
    }

    MEDIAPLAYER_MODULE_LOCK;

#ifdef FEATURE_PCM_PLAYER_SUPPORT
    if((mp_str_notify_pl->session_handle >= START_SESSION_INDEX_FOR_PCM_DATA) && (mp_str_notify_pl->session_handle < END_SESSION_INDEX_FOR_PCM_DATA))
    {
        /* Notify events to clients. */
        for (count = 0; count < MAX_MEDIAPLAYER_CLIENTS; count++)
        {
            if ((f_mp_client_info[count].is_active) &&
                (f_mp_client_info[count].callback_fn != NULL))
            {
                /* Notify the Media Player Event in the caller context itself.*/
                f_mp_client_info[count].callback_fn(f_mp_client_info[count].client_handle, mp_str_notify_pl);
            }
        }
        is_event_consumed = TRUE;
    }
    else
#endif
    {

        if (MP_STATUS_OK == mp_status)
        {   /* Check if the given session is valid. */
            mp_status = GetConextDataFromSessionHandle(mp_str_notify_pl->session_handle, &mp_context_data);
        }

        if (mp_status == MP_STATUS_INVALID_SESSION)
        {
            mp_status = GetContextDataFromPendingSessionHandle(mp_str_notify_pl->session_handle, &mp_context_data);
            notification_for_pending_handle = (mp_status != MP_STATUS_INVALID_SESSION);
        }

        /* If the session is valid, notify event to all registered Clients. */
        if (MP_STATUS_OK == mp_status)
        {
            mp_str_notify_pl->context_id = notification_for_pending_handle ? mp_context_data->mp_pending_req.start_param.context_id : mp_context_data->context_id;

            if ((MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE == mp_str_notify_pl->event_type)
                /* Bulk of the mp_context_data is not applicable to the pending handle
                 * - its for the active session, avoid updating its stream_info. */
                && (!notification_for_pending_handle))
            {
                mp_context_data->stream_info.play_state = mp_str_notify_pl->event_payload.state_change_data.play_state;
                mp_context_data->stream_info.failure_reason_data.failure_reason = mp_str_notify_pl->event_payload.state_change_data.failure_reason_data.failure_reason;

                /* Notify the failure reason for VOD Playback errors */
                switch(mp_str_notify_pl->event_payload.state_change_data.failure_reason_data.failure_reason)
                {
                    case MEDIAPLAYER_ERR_REASON_NETWORK_INVALID_URL:
                    case MEDIAPLAYER_ERR_REASON_NETWORK_ACCESS_DENIED:
                    case MEDIAPLAYER_ERR_REASON_NETWORK_CONNECTION_ERROR:
                    case MEDIAPLAYER_ERR_REASON_NETWORK_CONTENT_NOT_FOUND:
                    case MEDIAPLAYER_ERR_REASON_DRM_PROV_CERTIFICATE_ERROR:
                    case MEDIAPLAYER_ERR_REASON_DRM_LIC_CERTIFICATE_ERROR:
                    case MEDIAPLAYER_ERR_REASON_DRM_PROV_UPDATE_ERROR:
                    case MEDIAPLAYER_ERR_REASON_DRM_LIC_UPDATE_ERROR:
                    case MEDIAPLAYER_ERR_REASON_CONTENT_ERROR:
                    case MEDIAPLAYER_ERR_REASON_DRM_SERVICE_CERT_ERROR:
                    case MEDIAPLAYER_ERR_REASON_DISK_ERROR:
                    case MEDIAPLAYER_ERR_REASON_INTERNAL_API_FAILURE:
                        strncpy(mp_context_data->stream_info.failure_reason_data.failure_reason_str , mp_str_notify_pl->event_payload.state_change_data.failure_reason_data.failure_reason_str, strlen(mp_str_notify_pl->event_payload.state_change_data.failure_reason_data.failure_reason_str));
                        mp_context_data->stream_info.failure_reason_data.failure_reason_str[strlen(mp_str_notify_pl->event_payload.state_change_data.failure_reason_data.failure_reason_str)] = '\0';
                        mp_context_data->stream_info.failure_reason_data.http_response_code = mp_str_notify_pl->event_payload.state_change_data.failure_reason_data.http_response_code;
                    break;

                    default:
                    break;
                }
            }
            /* If any transition is pending, process it once previous stream is stopped. */
            if ((TRUE == mp_context_data->is_tr_pending) &&
                (!mp_context_data->is_pending_session_being_stopped) && /* The 'chaining' of startplay applicable only if session was an authentic agent level stop. */
                (MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE == mp_str_notify_pl->event_type) &&
                (MEDIAPLAYER_STATE_PLAY_STOPPED == mp_str_notify_pl->event_payload.state_change_data.play_state))
            {
                /* Set the given audio & subtitle language to override in core cache, on STREAM_STATE_STOPPED
                   notification of current session & before starting the new session and clear the
                   mediaplayer cache while switching to Live to Playback (Restart Playback or
                   Playback content) and Vice-versa */
                SetAdvanceOverrideLanguageInfo(mp_str_notify_pl->session_handle);

                /* Reset this mediaplayer cache value as soon as set the audio/subtitle language to core */
                ClearAdvanceOverrideLanguageInfo();

#ifdef FEATURE_ANALYTICS_LOGGER
                /* For Logging_Client, need to be sent STOP notification for logging mechanism from here. */
                for (count = 0; count < MAX_MEDIAPLAYER_CLIENTS; count++)
                {
                    if ((f_mp_client_info[count].is_active) &&
                            (f_mp_client_info[count].callback_fn != NULL))
                    {
                        strcmp_s((char*)f_mp_client_info[count].client_name,sizeof(f_mp_client_info[count].client_name), "logger",&ret_strcmp);
                        if(0 == ret_strcmp)
                        {
                            f_mp_client_info[count].callback_fn(f_mp_client_info[count].client_handle, mp_str_notify_pl);
                            break;
                        }
                    }
                }
#endif
                /* Process pending transition for new play start request.*/
                ProcessPendingRequest(mp_context_data);
            }
            else
            {
                if ((TRUE == mp_context_data->is_tr_pending) && (mp_context_data->is_pending_session_being_stopped))
                {
                    /* Clear the pending item (which has been 'ENGAPI_StopPlay()-ed' before starting) the way ProcessPendingRequest() does */
                    EPGE_DBG(("MEDIAPLAYER_Notify: cleaning up pending session [%d] which was stopped prematurely.",
                              mp_context_data->mp_pending_req.pending_session_handle));
                    mp_context_data->is_tr_pending = FALSE;
                    mp_context_data->is_pending_session_being_stopped = FALSE;
                    mp_context_data->mp_pending_req.pending_session_handle = INVALID_PLAYER_SESSION_HANDLE;
                }

#ifdef FEATURE_CMAF_2_0
                /* Get Client-handle correspondig to Session handle */
                for (count = 0; count < MAX_MEDIAPLAYER_CLIENTS; count++)
                {
                    if ((f_mp_client_info[count].is_active) &&
                            (f_mp_client_info[count].callback_fn != NULL))
                    {
#ifdef FEATURE_ANALYTICS_LOGGER
                        if (0 == strcmp((char*)f_mp_client_info[count].client_name, "logger"))
                        {
                            f_mp_client_info[count].callback_fn(f_mp_client_info[count].client_handle, mp_str_notify_pl);
                        }
#endif
#ifdef ENABLE_VC_SUPPORT
#ifdef SAFEC_LIB_SUPPORT
                        strcmp_s((char*)f_mp_client_info[count].client_name,sizeof(f_mp_client_info[count].client_name), "voicecontroller",&ret_strcmp);
                        if (0 == ret_strcmp)
#else
                        if (0 == strcmp((char*)f_mp_client_info[count].client_name, "voicecontroller"))
#endif   /* SAFEC_LIB_SUPPORT   */
                        {
                             f_mp_client_info[count].callback_fn(f_mp_client_info[count].client_handle, mp_str_notify_pl);
                        }
#endif   /*ENABLE_VC_SUPPORT*/
                        /* NWM DND (Do Not Disturb) feature takes input from the Media player status */
                        strcmp_s((char*)f_mp_client_info[count].client_name,sizeof(f_mp_client_info[count].client_name), "NWM",&ret_strcmp);
                        if (0 == ret_strcmp)
                        {
                            f_mp_client_info[count].callback_fn(f_mp_client_info[count].client_handle, mp_str_notify_pl);
                        }

                        strcmp_s((char*)f_mp_client_info[count].client_name,sizeof(f_mp_client_info[count].client_name), "CRASH_HANDLER",&ret_strcmp);
                        if (0 == ret_strcmp)
                        {
                            f_mp_client_info[count].callback_fn(f_mp_client_info[count].client_handle, mp_str_notify_pl);
                        }

                        /* valid client - send if this is the one registerd for this session. */
                        MP_CONTEXT_DATA * mp_ctx_data;
                        GetConextDataFromSessionHandle(mp_str_notify_pl->session_handle, &mp_ctx_data);
                        if (f_mp_client_info[count].client_handle == mp_ctx_data->client_handle)
                        {
                            /* Notify the Media Player Event in the caller context itself.*/
                            f_mp_client_info[count].callback_fn(f_mp_client_info[count].client_handle, mp_str_notify_pl);
                        }
                    }
                }
                if ( count == MAX_MEDIAPLAYER_CLIENTS)
                {
                    /* We can reach this, when Browser closes the session, but EPG still not created a session */
                    EPGE_DBG(("MEDIAPLAYER_Notify: Event is not notfied as no valid client registred"));
                }
#else
                /* Notify events to clients. */
                for (count = 0; count < MAX_MEDIAPLAYER_CLIENTS; count++)
                {
                    if ((f_mp_client_info[count].is_active) &&
                        (f_mp_client_info[count].callback_fn != NULL))
                    {
                        /* Notify the Media Player Event in the caller context itself.*/
                        f_mp_client_info[count].callback_fn(f_mp_client_info[count].client_handle, mp_str_notify_pl);
                    }
                }
#endif
            }
            is_event_consumed = TRUE;
            EPGE_DBG(("MEDIAPLAYER_Notify: Event is notified to registered Clients and consumed by MediaPlayer. mp_status [%d]", mp_status));
        }
#if defined (FEATURE_PCM_PLAYER_SUPPORT) || defined (FEATURE_ANALYTICS_LOGGER)
        else
        {
            mp_status = GetActiveContextId(&mp_str_notify_pl->context_id);
            if(MP_STATUS_OK == mp_status)
            {
                for (count = 0; count < MAX_MEDIAPLAYER_CLIENTS; count++)
                {
                    if ((f_mp_client_info[count].is_active) &&
                        (f_mp_client_info[count].callback_fn != NULL))
                    {
#ifdef FEATURE_ANALYTICS_LOGGER
                        strcmp_s((char*)f_mp_client_info[count].client_name,sizeof(f_mp_client_info[count].client_name), "logger",&ret_strcmp);
                        if(0 == ret_strcmp)
                        {
                            /* Notify the Media Player Event in the caller context itself.*/
                            f_mp_client_info[count].callback_fn(f_mp_client_info[count].client_handle, mp_str_notify_pl);
                            break;
                        }
#else
                        /* Notify the Media Player Event in the caller context itself.*/
                        f_mp_client_info[count].callback_fn(f_mp_client_info[count].client_handle, mp_str_notify_pl);
#endif //FEATURE_ANALYTICS_LOGGER
                    }
                }
                is_event_consumed = TRUE;
            }
            else
            {
                /* is_event_consumed is FALSE by default. No need to assign again. */
                EPGE_ERROR_DBG(("MEDIAPLAYER_Notify: Not a valid event for MediaPlayer. Event ignored. mp_status [%d]", mp_status));
            }
        }
#endif /*(FEATURE_PCM_PLAYER_SUPPORT || FEATURE_ANALYTICS_LOGGER)*/
    }
    MEDIAPLAYER_MODULE_UNLOCK;

    EPGE_EXIT_DBG(("MEDIAPLAYER_Notify"));
    return is_event_consumed;
}

MEDIAPLAYER_STATUS MEDIAPLAYER_RegisterPlayerAgent(MP_AGENT agent_type,
                                                   MP_AGENT_INTERFACES *agent_functions)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;

    EPGE_ENTRY_DBG(("MediaPlayer_RegisterAgent"));

    if (agent_functions != NULL)
    {
        f_mp_agent_interfaces[agent_type] = agent_functions;
        mp_status = OK;
    }
    else
    {
        mp_status = MP_STATUS_INVALID_PARAMETER;
    }

    EPGE_EXIT_DBG(("MediaPlayer_RegisterAgent"));
    return mp_status;
}

void MEDIAPLAYER_DeRegisterPlayerAgent(MP_AGENT agent_type)
{
    EPGE_DBG(("MediaPlayer_DeRegisterAgent: agent_id [%d]", agent_type));

    if (agent_type < MP_AGENTS_MAX)
    {
        f_mp_agent_interfaces[agent_type] = NULL;
    }
}

#ifdef FEATURE_PCM_PLAYER_SUPPORT
void MEDIAPLAYER_HandlePcmAudioPaused(void* payload)
{
    MEDIAPLAYER_PCM_AUDIO_PAUSE_STATE_PL* audio_pause= (MEDIAPLAYER_PCM_AUDIO_PAUSE_STATE_PL*)payload;
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_str_notify_pl;
    USHORT slot = 0;

    EPGE_ENTRY_DBG(("MEDIAPLAYER_HandlePcmAudioPaused session_id %d",audio_pause->session_handle));

    /* Notify the Client that the Audio has been paused */
    if(RetrieveSessionSlot(audio_pause->session_handle, &slot) == TRUE)
    {
        mp_str_notify_pl.content_type = MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY;
        mp_str_notify_pl.context_id = f_pcm_data[slot].context_id;
        mp_str_notify_pl.session_handle = f_pcm_data[slot].session_id;
        mp_str_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PAUSE;
        mp_str_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_NONE;
        mp_str_notify_pl.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
        MEDIAPLAYER_Notify(&mp_str_notify_pl);
    }
    EPGE_EXIT_DBG(("MEDIAPLAYER_HandlePcmAudioPaused"));
}

void MEDIAPLAYER_HandlePcmAudioPlaying(void* payload)
{
    MEDIAPLAYER_PCM_AUDIO_PLAYING_PL* audio_play = (MEDIAPLAYER_PCM_AUDIO_PLAYING_PL*)payload;
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_str_notify_pl;
    USHORT slot = 0;

    EPGE_ENTRY_DBG(("MEDIAPLAYER_HandlePcmAudioPlaying session_id %d",audio_play->session_handle));

    /* Notify the Client that the Audio has been paused */
    if(RetrieveSessionSlot(audio_play->session_handle, &slot) == TRUE)
    {
        mp_str_notify_pl.content_type = MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY;
        mp_str_notify_pl.context_id = f_pcm_data[slot].context_id;
        mp_str_notify_pl.session_handle = f_pcm_data[slot].session_id;
        mp_str_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PLAY_STARTED;
        mp_str_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_NONE;
        mp_str_notify_pl.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
        MEDIAPLAYER_Notify(&mp_str_notify_pl);
    }
    EPGE_EXIT_DBG(("MEDIAPLAYER_HandlePcmAudioPlaying"));
}

void MEDIAPLAYER_HandlePcmAudioStopped(void* payload)
{
    MEDIAPLAYER_PCM_AUDIO_STOPPED_PL* audio_stopped_pl = (MEDIAPLAYER_PCM_AUDIO_STOPPED_PL*)payload;
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_str_notify_pl;
    USHORT slot = 0;

    EPGE_ENTRY_DBG(("MEDIAPLAYER_HandlePcmAudioStopped session_id %d",audio_stopped_pl->session_handle));

    /* Notify the Client that the Audio has been stopped */
    if(RetrieveSessionSlot(audio_stopped_pl->session_handle, &slot) == TRUE)
    {
        mp_str_notify_pl.content_type = MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY;
        mp_str_notify_pl.context_id = f_pcm_data[slot].context_id;
        mp_str_notify_pl.session_handle = f_pcm_data[slot].session_id;
        mp_str_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PLAY_STOPPED;
        mp_str_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_NONE;
        mp_str_notify_pl.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
        MEDIAPLAYER_Notify(&mp_str_notify_pl);
    }
    ClearPcmSessionData(f_pcm_data[slot].session_id);
    EPGE_EXIT_DBG(("MEDIAPLAYER_HandlePcmAudioStopped"));
}

void MEDIAPLAYER_HandlePcmDataAcquisitionFailure(void* payload)
{
    MEDIAPLAYER_PCM_AUDIO_STOPPED_PL* audio_stopped_pl = (MEDIAPLAYER_PCM_AUDIO_STOPPED_PL*)payload;
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_str_notify_pl;
    USHORT slot = 0;

    EPGE_ENTRY_DBG(("MEDIAPLAYER_HandlePcmDataAcquisitionFailure session_id %d",audio_stopped_pl->session_handle));

    /* Notify the Client that the Audio data acquisition has failed */
    if(RetrieveSessionSlot(audio_stopped_pl->session_handle, &slot) == TRUE)
    {
        mp_str_notify_pl.content_type = MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY;
        mp_str_notify_pl.context_id = f_pcm_data[slot].context_id;
        mp_str_notify_pl.session_handle = f_pcm_data[slot].session_id;
        mp_str_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PLAY_STOPPED;
        mp_str_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_NONE;
        mp_str_notify_pl.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;
        MEDIAPLAYER_Notify(&mp_str_notify_pl);
    }
    ClearPcmSessionData(f_pcm_data[slot].session_id);
    EPGE_EXIT_DBG(("MEDIAPLAYER_HandlePcmAudioStopped"));
}

void MEDIAPLAYER_ParsePcmData(void* payload)
{
    MEDIAPLAYER_PCM_DATA_PAYLOAD* pl_obj_acq = NULL;
    UBYTE* string = NULL;
    ULONG chunkSize = 0;
    ULONG pos = 0, samples = 0,indx = 0;
    USHORT channels = 0;
    USHORT slot = 0;
    MEDIAPLAYER_NOTIFY_PAYLOAD mp_str_notify_pl = {0};

    EPGE_ENTRY_DBG(("MEDIAPLAYER_ParsePcmData"));

    MEDIAPLAYER_MODULE_LOCK;
    pl_obj_acq = (MEDIAPLAYER_PCM_DATA_PAYLOAD *)payload;

    EPGE_DBG(("MEDIAPLAYER_ParsePcmData session handle %d",pl_obj_acq->session_handle));

    /* Parsing the PCM data */
    if(RetrieveSessionSlot(pl_obj_acq->session_handle, &slot) == TRUE)
    {
        EPGE_DBG(("MEDIAPLAYER_ParsePcmData slot %d",slot));
        string = f_pcm_data[slot].pcm_raw_data;

        APIOfsObjectCloseEx(pl_obj_acq->object_tag,NULL);
        channels = string[22];
        pos = 12;
        while(!(string[pos]==100 && string[pos+1]==97 && string[pos+2]==116 && string[pos+3]==97))
        {
            pos += 4;
            chunkSize = string[pos] + string[pos + 1] * 256 + string[pos + 2] * 65536 + string[pos + 3] * 16777216;
            pos += 4 + chunkSize;
        }
        pos += 8;
        samples = (f_pcm_data[slot].pcm_raw_data_size - pos)/2;
        if (channels == 2)
        {
            samples /= 2;
        }

        f_pcm_data[slot].sample_rate = ((string[24]) | (string[25] << 8) | (string[26] << 16) |  (string[27] << 24)) / 1000;
        f_pcm_data[slot].sample_size = (string[34]) | (string[35] << 8);
        f_pcm_data[slot].channels = string[22] | (string[23] << 8);
        f_pcm_data[slot].duration = (((f_pcm_data[slot].pcm_raw_data_size - pos) * 1000)/ ((f_pcm_data[slot].sample_rate * f_pcm_data[slot].channels * f_pcm_data[slot].sample_size) / 8));
        if(f_pcm_data[slot].duration < 1000)
        {
            f_pcm_data[slot].duration = 1;
        }
        else
        {
            f_pcm_data[slot].duration = f_pcm_data[slot].duration / 1000;
        }
        f_pcm_data[slot].pcm_buffer = APIMalloc(samples * 2);
        if(f_pcm_data[slot].pcm_buffer != NULL)
        {
            f_pcm_data[slot].pcm_buffer_size = samples * 2;
            f_total_pcm_buffer_size += f_pcm_data[slot].pcm_buffer_size;

            while (pos < f_pcm_data[slot].pcm_raw_data_size)
            {
                f_pcm_data[slot].pcm_buffer[indx] = string[pos];
                f_pcm_data[slot].pcm_buffer[indx+1] = string[pos + 1];
                pos += 2;
                if (channels == 2)
                {
                    pos += 2;
                }
                indx+=2;
            }
            APIFree(f_pcm_data[slot].pcm_raw_data);
            f_pcm_data[slot].pcm_raw_data_size = 0;
            f_pcm_data[slot].pcm_raw_data = NULL;

            MEDIAPLAYER_MODULE_UNLOCK;

            mp_str_notify_pl.content_type = MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY;
            mp_str_notify_pl.context_id = f_pcm_data[slot].context_id;
            mp_str_notify_pl.session_handle = f_pcm_data[slot].session_id;
            mp_str_notify_pl.event_payload.state_change_data.play_state = MEDIAPLAYER_STATE_PAUSE;
            mp_str_notify_pl.event_payload.state_change_data.failure_reason_data.failure_reason = MEDIAPLAYER_ERR_REASON_NONE;
            mp_str_notify_pl.event_type = MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE;

            MEDIAPLAYER_Notify(&mp_str_notify_pl);
        }
        else
        {
            APIFree(f_pcm_data[slot].pcm_raw_data);
            f_pcm_data[slot].pcm_raw_data_size = 0;
            f_pcm_data[slot].pcm_raw_data = NULL;
            EPGE_DBG(("MEDIAPLAYER_ParsePcmData malloc fail - Data cleanup"));
        }
    }
    EPGE_EXIT_DBG(("MEDIAPLAYER_ParsePcmData"));
}
#endif

/*******************************************************************************
 *                                  Static Functions                           *
 ******************************************************************************/

/* Creates a unique session handle for the Live Tune / Playback request made
   by Application. */
static MEDIAPLAYER_SESSION_HANDLE GetNewSessionHandle(void)
{
    static MEDIAPLAYER_SESSION_HANDLE last_session_handle = 0xFFFF; /* Holds session hanlde for last
                                                                       live tune / playback session created */
    --last_session_handle;

    if (last_session_handle == INVALID_PLAYER_SESSION_HANDLE)
    {
        last_session_handle = 0xFFFE;
    }

    EPGE_DBG(("CreateSessionHandle: Current Session hanlde: [%d]", last_session_handle));
    return last_session_handle;
}

static MEDIAPLAYER_SESSION_HANDLE GetNewClientHandle(void)
{
    static MEDIAPLAYER_CLIENT_HANDLE last_client_handle = 0xFFFF; /* Holds session hanlde for last
                                                                       live tune / playback session created */
    --last_client_handle;

    if (last_client_handle == INVALID_PLAYER_SESSION_HANDLE)
    {
        last_client_handle = 0xFFFE;
    }

    EPGE_DBG(("CreateSessionHandle: Current Session hanlde: [%d]", last_client_handle));
    return last_client_handle;
}

#ifdef FEATURE_VOD_DLD_SUPPORT
static MEDIAPLAYER_STATUS CheckAndUpdatePlayParams(MEDIAPLAYER_START_PARAM *play_start_param, MP_AGENT *agent)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    uint32_t prog_id = 0;
    char mpd_url[MEDIAPLAYER_MAX_URL_LENGTH] = {0};
    char abr_vod_download_dir[MEDIAPLAYER_MAX_DLD_DIR_PATH_LENGTH  + 1] = {0};

    if (!IsAbrVodDownloadContent((const char*)&play_start_param->content_id[0], &prog_id))
    {
        /* If it is not downloaded content. */
        return (mp_status);
    }

    /* Get MPD URL and Cache Folder Name. */
    if (GetVodDownloadContentDBProperties(prog_id, &mpd_url[0], &abr_vod_download_dir[0]) != MP_STATUS_OK)
    {
        mp_status = MP_STATUS_ERROR;
        EPGE_DBG(("CheckAndUpdatePlayParams: GetVodDownloadContentDBProperties failed..!!"));
        return (mp_status);
    }

    mp_status = MP_STATUS_OK;

   *agent = MP_AGENT_HTTP_PLAYER;

    /* override content_id with MPD URL. */
    memcpy((char*)&play_start_param->content_id[0], &mpd_url[0], MEDIAPLAYER_MAX_URL_LENGTH);

    /* copy download directory to start parameters. */
    memcpy((char*)&play_start_param->abr_vod_download_dir[0], &abr_vod_download_dir[0], MEDIAPLAYER_MAX_DLD_DIR_PATH_LENGTH + 1);

   /* update speed, start position...etc */
   play_start_param->start_param.play_control_param.speed = 1000;
   play_start_param->start_param.play_control_param.origin = XPOSITION_OFFSET_START;
   /* ignore network status validation */
   play_start_param->start_param.play_control_param.mp_lo_player_noIpCheck = TRUE;

    return (mp_status);
}

static MEDIAPLAYER_STATUS GetVodDownloadContentDBProperties(uint32_t prog_id, char*mpd_url, char *abr_vod_download_dir)
{
    SYSTEM_STATUS system_status;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT    content_result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[2] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    EMD_PLANNER_PROP pvr_prop_id[2] = INITIALIZE_EMD_PLANNER_PROP;
    uint32_t  offset = 0;
    uint32_t ip_event_type = 0;

    EPGE_ENTRY_DBG(("GetVodDownloadContentDBProperties"));

    EPGE_DBG(("GetVodDownloadContentDBProperties: prog_id %d \n", prog_id));

    /* Initialize the request properties */
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

    /* Initialize the result properties */
    content_result.content_res_props = &ppvr_result_prop[0];

    /* Sort as NONE and Index to begin with as Zero. */
    content_request.num_of_req_results = 1;

    /* Initialize the filter properties */
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
        prog_id, content_request.filter_content.num_of_properties);

    content_request.filter_content.content_property = &ppvr_property[0];

    /* Fetch MPD URL Property. */
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_CONTENT_SRC_URL, content_request.content_req_prop.num_props);

    DBP_UPDATE_CHAR_CONTENT_RES_PROP(content_result.content_res_props, mpd_url, MEDIAPLAYER_MAX_URL_LENGTH, offset);

    /* Fetch FILE NAME Property. */
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_FILE_NAME, content_request.content_req_prop.num_props);

    DBP_UPDATE_CHAR_CONTENT_RES_PROP(content_result.content_res_props, abr_vod_download_dir, MEDIAPLAYER_MAX_URL_LENGTH, offset);

    if ((system_status = DBP_GetContent(&content_request, &content_result)) != DP_API_STATUS_OK)
    {
        EPGE_DBG(("Get Content query failed %d", prog_id));
    }
    else
    {
        EPGE_DBG(("Fetched content details: mpd_url : %s abr_vod_download_directory %s \n", mpd_url, abr_vod_download_dir));
    }

    return (system_status == DP_API_STATUS_OK) ? MP_STATUS_OK : MP_STATUS_ERROR;
}

static BOOLEAN IsAbrVodDownloadContent(const char* content_identifier, uint32_t *prog_id)
{
    SYSTEM_STATUS system_status;
    DBP_CONTENT_REQUEST content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT    content_result = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop[1] = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    EMD_PLANNER_PROP pvr_prop_id[1] = INITIALIZE_EMD_PLANNER_PROP;
    uint32_t  offset = 0;
    uint32_t ip_event_type = 0;
    const uint32_t IP_EVENT_TYPE_ABR_VOD = 2;

    EPGE_ENTRY_DBG(("IsAbrVodDownloadContent"));

    if ((!(strstr((char *)content_identifier, MEDIAPLAYER_PVR_CONTENT_PREFIX_2) == (char *)content_identifier)) &&
        (!(strstr((char *)content_identifier, MEDIAPLAYER_PVR_DEVICE_CONTENT_PREFIX_2) == (char *)content_identifier)))
    {
        EPGE_DBG(("IsAbrVodDownloadContent: content identifier is of not type PEL:PVR & PED:PVR \n"));
        return (FALSE);
    }

    if ((OK != CU_GetContentReference((UBYTE*)content_identifier,
                            CU_GET_REF_TYPE_PROGRAM_ID,
                            (void *)prog_id, sizeof(*prog_id))) ||(*prog_id == DBP_INVALID_PROGRAM_ID))
    {
        EPGE_DBG(("IsAbrVodDownloadContent: prog_id failed \n"));
        return (FALSE);
    }

    EPGE_DBG(("IsAbrVodDownloadContent: prog_id %d \n", *prog_id));

    /* Initialize the request properties */
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

    /* Initialize the result properties */
    content_result.content_res_props = &ppvr_result_prop[0];

    /* Sort as NONE and Index to begin with as Zero. */
    content_request.num_of_req_results = 1;

    /* Initialize the filter properties */
    DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
        *prog_id, content_request.filter_content.num_of_properties);

    content_request.filter_content.content_property = &ppvr_property[0];

    /* Fetch IP event type Property. */
    DBP_UPDATE_PROP_ID(content_request.content_req_prop.prop_id_list,
        EMD_PLANNER_PROP_IP_EVENT_TYPE, content_request.content_req_prop.num_props);

    DBP_UPDATE_INT_CONTENT_RES_PROP(content_result.content_res_props, &ip_event_type, offset);

    if ((system_status = DBP_GetContent(&content_request, &content_result)) != DP_API_STATUS_OK)
    {
        EPGE_DBG(("Get Content query failed %d", *prog_id));
    }
    else
    {
        EPGE_DBG(("Fetched content details: ip_event_type : %d \n", ip_event_type));
    }
    return (ip_event_type == IP_EVENT_TYPE_ABR_VOD) ? TRUE:FALSE;
}
#endif /* FEATURE_VOD_DLD_SUPPORT */

static MEDIAPLAYER_STATUS DeterminePlayerAgentForContent(UBYTE *content_identifier,
                                                         MP_AGENT *agent)
{
    STATUS status       = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    UBYTE count         = 0;
    UBYTE max_content_types = 0;
    PLAYER_AGENT_CONTENT_MAP agent_map[] = {
        {MP_AGENT_LIVE_TUNE,    MEDIAPLAYER_DVB_CONTENT_PREFIX_1,  MEDIAPLAYER_DVB_CONTENT_PREFIX_2},
        {MP_AGENT_LIVE_TUNE,    MEDIAPLAYER_RB_CONTENT_PREFIX_1,   MEDIAPLAYER_RB_CONTENT_PREFIX_2},
        {MP_AGENT_LIVE_TUNE,    MEDIAPLAYER_PVR_CONTENT_PREFIX_1,  MEDIAPLAYER_PVR_CONTENT_PREFIX_2},
        {MP_AGENT_LIVE_TUNE,    MEDIAPLAYER_PVR_CONTENT_PREFIX_1,  MEDIAPLAYER_PVR_DEVICE_CONTENT_PREFIX_2},
        {MP_AGENT_VOD_PLAYER,   MEDIAPLAYER_RTSP_CONTENT_PREFIX_1, MEDIAPLAYER_RTSP_CONTENT_PREFIX_2},
        {MP_AGENT_HTTP_PLAYER,  MEDIAPLAYER_HTTP_CONTENT_PREFIX_1, MEDIAPLAYER_HTTP_CONTENT_PREFIX_2}
    };

#ifdef FEATURE_UNIFIED_CONTENT_IDENTIFIER
    /*
     **  Assigning agent as MP_AGENT_HTTP_PLAYER For AVCU:// urls.
     **  At present it is only required for Stream Injection flow.
     **  If metadata or other functionality is expected for this prefix
     **  or other similar content prefixes then we would require a new
     **  Content Identifier in Content Utils.
     **/
    if(NULL != strstr((char *)content_identifier, "avcu:"))
    {
        *agent = MP_AGENT_HTTP_PLAYER;
        status = OK;
    }
    else
    {

        LOCATOR_TYPE loc_type = LOCATOR_TYPE_UNKNOWN;

        /* Find the type of the content from the given URL */
        status = APPBASE_GetLocatorTypeFromCU(content_identifier, &loc_type);

        EPGE_DBG(("DeterminePlayerAgentForContent: loc_type [%d]", loc_type));

        if (OK == status)
        {
            switch (loc_type)
            {
                case LOCATOR_TYPE_DVB_SERVICE:
                case LOCATOR_TYPE_DVB_REF_SERVICE:
                case LOCATOR_TYPE_DVB_TS_SERVICE:
                case LOCATOR_TYPE_XTV_EVENT:
                    /* Service Locator */
                    *agent = MP_AGENT_LIVE_TUNE;
                    break;
                case LOCATOR_TYPE_IP_EVENT:
                    /* VOD Content */
                    *agent = MP_AGENT_VOD_PLAYER;
                    break;
                case LOCATOR_TYPE_HND_OBJECT:
                    /* HTTP Content */
                    /* TODO: For HTTP content streaming ??? */
                    *agent = MP_AGENT_HTTP_PLAYER;
                    break;
                case LOCATOR_TYPE_DVB_EVENT:
                case LOCATOR_TYPE_DVB_REF_EVENT:
                case LOCATOR_TYPE_DVB_TS_EVENT:
                case LOCATOR_TYPE_GROUP_CONTENT:
                case LOCATOR_TYPE_LINK_EVENT:
                    /* No player plug-in is available for these content types. */
                    mp_status = MP_STATUS_CONTENT_NOT_SUPPORTED;
                    *agent = MP_AGENT_INVALID;
                    break;
                default:
                    mp_status = MP_STATUS_CONTENT_NOT_SUPPORTED;
                    *agent = MP_AGENT_INVALID;
                    break;
            }
        }
    }
#endif

    /* Either if FEATURE_UNIFIED_CONTENT_IDENTIFIER is not enabled, or Content Util module
       failed to parse the Content Identifier (if Content_Id is not in MW standard), parse
       the content identifier to know the content type. */
    if (OK != status)
    {
        max_content_types = ARR_ELEMENTS(agent_map);

        for (count = 0; count < max_content_types; count++)
        {
            /* Identify the Player Agent with the prefix of the content_identifier */
            if ((strstr((char *)content_identifier, (char *)agent_map[count].content_url_prefix_1) == (char *)content_identifier)
                || (strstr((char *)content_identifier, (char *)agent_map[count].content_url_prefix_2) == (char *)content_identifier))
            {
                *agent = agent_map[count].agent;
                EPGE_DBG(("DeterminePlayerAgentForContent: Agent[%d]", *agent));
                break;
            }
        }

        if (count == max_content_types)
        {
            mp_status = MP_STATUS_CONTENT_NOT_SUPPORTED;
            *agent = MP_AGENT_INVALID;
        }
    }

    EPGE_DBG(("DeterminePlayerAgentForContent: Exit mp_status [%d], Player agent [%d]", mp_status, *agent));
    return mp_status;
}

static MEDIAPLAYER_STATUS HandlePlayTransition(_in_ MP_AGENT agent,
                                                _in_ MEDIAPLAYER_START_PARAM *start_param,
                                                _in_ MP_CONTEXT_DATA *mp_context_data)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_DBG(("HandlePlayTransition: player_agent[%d], session_handle [%d], context_id [%d]",
            agent, mp_context_data->active_session_handle, mp_context_data->context_id));

    /* ALGORITHM:
    * 1. Check the current state if it is already pending for any transition
    * 2. Request for stopping the current playback on the requested Context
    * 3. Keep the state pending for STOP notification, if it is asynchronous
    * 4. On STOP notification, Request for the live tune / playback
    *    Call the respective plug-in function to process the request.
    */

    FILL_MP_REQ_INFO(mp_req_info, mp_context_data->active_session_handle, mp_context_data->context_id);

    /* If there is an active playback session, stop it.  */
    if (FALSE == mp_context_data->is_tr_pending)
    {
        if (f_mp_agent_interfaces[mp_context_data->mp_agent])
        {
            EPGE_DBG(("HandlePlayTransition: Stopping currently playing stream."));
            mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->stop_play(&mp_req_info);

            if ((MP_STATUS_ASYNC == mp_status) || (MP_STATUS_OK == mp_status))
            {
                /* Transition is still pending. Wait for async notifications from plug-in. */
                mp_context_data->is_tr_pending = TRUE;
                mp_context_data->stream_info.play_state = MEDIAPLAYER_STATE_PLAY_STOPPING;
                mp_context_data->mp_pending_req.mp_agent = agent;
                mp_context_data->mp_pending_req.start_param = *start_param;
#ifdef FEATURE_MULTIDRM_SUPPORT
                mp_context_data->mp_pending_req.start_param.mp_drm_info.content_source = start_param->mp_drm_info.content_source;
                if(start_param->mp_drm_info.content_source == CONTENT_SOURCE_SYNAMEDIA)
                {
                    if (start_param->mp_drm_info.asset_id_len != 0)
                    {
                        /* ALLOCATE MEMORY FOR ASSETID */
                        mp_context_data->mp_pending_req.start_param.mp_drm_info.asset_id = (char *)APIMalloc(start_param->mp_drm_info.asset_id_len);
                        if(mp_context_data->mp_pending_req.start_param.mp_drm_info.asset_id != NULL)
                        {
                            memcpy(mp_context_data->mp_pending_req.start_param.mp_drm_info.asset_id,
                                start_param->mp_drm_info.asset_id,
                                start_param->mp_drm_info.asset_id_len);
                        }
                        else
                        {
                            mp_status = MP_STATUS_ERROR;
                            EPGE_ERROR_DBG(("HandlePlayTransition: asset id memory allocation failed. "));
                        }
                        mp_context_data->mp_pending_req.start_param.mp_drm_info.asset_id_len = start_param->mp_drm_info.asset_id_len;
                    }

                    if (start_param->mp_drm_info.token_id_len != 0)
                    {
                        /* ALLOCATE MEMORY FOR TOKENID */
                        mp_context_data->mp_pending_req.start_param.mp_drm_info.token_id = (char *)APIMalloc(start_param->mp_drm_info.token_id_len);
                        if(mp_context_data->mp_pending_req.start_param.mp_drm_info.token_id != NULL)
                        {
                            memcpy(mp_context_data->mp_pending_req.start_param.mp_drm_info.token_id,
                                start_param->mp_drm_info.token_id,
                                start_param->mp_drm_info.token_id_len);
                        }
                        else
                        {
                            mp_status = MP_STATUS_ERROR;
                            EPGE_ERROR_DBG(("HandlePlayTransition: token id memory allocation failed. "));
                        }
                        mp_context_data->mp_pending_req.start_param.mp_drm_info.token_id_len = start_param->mp_drm_info.token_id_len;
                    }

                    mp_context_data->mp_pending_req.start_param.mp_drm_info.content_type = start_param->mp_drm_info.content_type;
                }
                else if(start_param->mp_drm_info.content_source == CONTENT_SOURCE_THIRD_PARTY)
                {
                    if(start_param->mp_drm_info.tp_cp_blob_len!=0)
                    {
                        /* ALLOCATE MEMORY FOR tpCpBlob */
                        mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_cp_blob= (char *)APIMalloc(start_param->mp_drm_info.tp_cp_blob_len);
                        if(mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_cp_blob != NULL)
                        {
                            memcpy(mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_cp_blob,
                                start_param->mp_drm_info.tp_cp_blob,
                                start_param->mp_drm_info.tp_cp_blob_len);
                            mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_cp_blob_len = start_param->mp_drm_info.tp_cp_blob_len;

                            if(start_param->mp_drm_info.tp_token_len!=0)
                            {
                                /* ALLOCATE MEMORY FOR tpToken */
                                mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_tokens = (char *)APIMalloc(start_param->mp_drm_info.tp_token_len);
                                if(mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_tokens != NULL)
                                {
                                    memcpy(mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_tokens,
                                        start_param->mp_drm_info.tp_tokens,
                                        start_param->mp_drm_info.tp_token_len);
                                    mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_token_len = start_param->mp_drm_info.tp_token_len;
                                }
                                else
                                {
                                    mp_status = MP_STATUS_ERROR;
                                    EPGE_ERROR_DBG(("HandlePlayTransition: tpToken memory allocation failed. "));
                                }
                            }
                        }
                        else
                        {
                            mp_status = MP_STATUS_ERROR;
                            EPGE_ERROR_DBG(("HandlePlayTransition: tp_cp_blob memory allocation failed. "));
                        }
                    }
                }
#endif
            }
        }
        else
        {
            EPGE_ERROR_DBG(("HandlePlayTransition: Player Agent interfaces not available. "));
        }
    }
    else
    {
        EPGE_DBG(("HandlePlayTransition: Transition is already in pending."));
        /* The existing playback is already requested for Stop. Just update the pending play request. */
        mp_context_data->mp_pending_req.mp_agent = agent;
        mp_context_data->mp_pending_req.start_param = *start_param;
    }

    EPGE_DBG(("HandlePlayTransition: Current player_agent[%d], Requested player_agent [%d],"
        " mp_status [%d]", mp_context_data->mp_agent, agent, mp_status));

    return mp_status;
}

static MEDIAPLAYER_STATUS ValidatePlayRequest(_in_ MEDIAPLAYER_START_PARAM *start_param)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;

    /* TODO: Validation logic ... */
    if (CONTEXT_ID_INVALID == start_param->context_id)
    {
        mp_status = MP_STATUS_INVALID_REQUEST;
    }

    return mp_status;
}

static MEDIAPLAYER_STATUS GetContextDataFromPendingSessionHandle(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                                 _out_ MP_CONTEXT_DATA **mp_context_data)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_INVALID_SESSION;
    UBYTE count = 0;

    do
    {
        if (INVALID_PLAYER_SESSION_HANDLE == session_handle)
        {
            EPGE_ERROR_DBG(("GetContextDataFromPendingSessionHandle: INVALID_PLAYER_SESSION_HANDLE"));
            break;
        }

        for (count = 0; count < MAX_MEDIAPLAYER_SESSIONS; count++)
        {
            if(f_mp_context_data[count].mp_pending_req.pending_session_handle == session_handle)
            {
                *mp_context_data = &f_mp_context_data[count];
                mp_status = MP_STATUS_OK;
            }
        }
    } while (0);

    EPGE_DBG(("GetContextDataFromPendingSessionHandle: session_handle[%d], mp_status [%d]",
                    session_handle, mp_status));
    return mp_status;
}

static MEDIAPLAYER_STATUS GetConextDataFromSessionHandle(_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                                         _out_ MP_CONTEXT_DATA **mp_context_data)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_INVALID_SESSION;
    UBYTE count = 0;

    do
    {
        if (INVALID_PLAYER_SESSION_HANDLE == session_handle)
        {
            EPGE_ERROR_DBG(("GetConextDataFromSessionHandle: INVALID_PLAYER_SESSION_HANDLE"));
            break;
        }

        for (count = 0; count < MAX_MEDIAPLAYER_SESSIONS; count++)
        {
            if((f_mp_context_data[count].is_active) &&
               (f_mp_context_data[count].active_session_handle == session_handle))
            {
                *mp_context_data = &f_mp_context_data[count];
                mp_status = MP_STATUS_OK;
            }
        }
    } while (0);

    EPGE_DBG(("GetConextDataFromSessionHandle: session_handle[%d], mp_status [%d]",
                    session_handle, mp_status));
    return mp_status;
}

static MEDIAPLAYER_STATUS GetContextDataFromContextID(_in_ CONTEXT_ID context_id,
                                                     _out_ MP_CONTEXT_DATA **mp_context_data)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_INVALID_SESSION;
    UBYTE count = 0;

    do
    {
        if (CONTEXT_ID_INVALID == context_id)
        {
            EPGE_ERROR_DBG(("GetContextDataFromContextID: CONTEXT_ID_INVALID"));
            break;
        }

        for (count = 0; count < MAX_MEDIAPLAYER_SESSIONS; count++)
        {
            if((f_mp_context_data[count].is_active) &&
               (f_mp_context_data[count].context_id == context_id))
            {
                *mp_context_data = &f_mp_context_data[count];
                mp_status = MP_STATUS_OK;
            }
        }
    } while (0);

    EPGE_DBG(("GetContextDataFromContextID: context_id[%d], mp_status [%d]",
                    context_id, mp_status));

    return mp_status;
}

static MEDIAPLAYER_STATUS GetFreeMediaPlayerContextSlot(_out_ MP_CONTEXT_DATA **mp_context_data, _in_ CONTEXT_ID context_id)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_MAX_SESSION_LIMIT_EXCEEDED;
    UBYTE count = 0;

    for (count = 0; count < MAX_MEDIAPLAYER_SESSIONS; count++)
    {
        if(f_mp_context_data[count].is_active == FALSE)
        {
            f_mp_context_data[count].context_id = context_id;
            f_mp_context_data[count].is_active = TRUE;
            f_mp_context_data[count].is_pending_session_being_stopped = FALSE;
            *mp_context_data = &f_mp_context_data[count];
            mp_status = MP_STATUS_OK;
            break;
        }
    }

    EPGE_DBG(("GetFreeMediaPlayerContextSlot: mp_status [%d]", mp_status));

    return mp_status;
}

static MEDIAPLAYER_STATUS CheckConflict(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                    _in_ MP_AGENT agent,
                                    _out_ MEDIAPLAYER_PLAY_REQUEST *request_state)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_RESPONSE_INFO mp_response = {0,0,{0}};

    EPGE_ENTRY_DBG(("CheckConflict"));

    if (f_mp_agent_interfaces[agent])
        mp_status = f_mp_agent_interfaces[agent]->check_conflict(start_param,&mp_response);

    *request_state = mp_response.request_state;

    EPGE_DBG(("CheckConflict: Exit mp_status [%d], content_type [%d], failure_reason_data [%d, %d]",
            mp_status, mp_response.content_type, mp_response.failure_reason_data.remote_error_type,
            mp_response.failure_reason_data.failure_reason));

    EPGE_EXIT_DBG(("CheckConflict"));

    return mp_status;
}

static MEDIAPLAYER_STATUS StartPlay(_in_ MEDIAPLAYER_START_PARAM *start_param,
                                    _in_out_ MP_CONTEXT_DATA *mp_context_data,
                                    _out_ MEDIAPLAYER_PLAY_REQUEST *request_state)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_RESPONSE_INFO mp_response = {0,0,{0}};
    char *substring = NULL;

	EPGE_ENTRY_DBG(("StartPlay"));

    if (f_mp_agent_interfaces[mp_context_data->mp_agent])
        mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->start_play(start_param,
                                    mp_context_data->active_session_handle, &mp_response);

    EPGE_DBG(("StartPlay: Plug-in start_play() returned mp_status [%d], request_state [%lu] content_type[%d]",
                mp_status, mp_response.request_state, mp_response.content_type));

    /*  On processing the request successfully, fill request status to be returned to Client. */
    if ((MP_STATUS_OK == mp_status) || (MP_STATUS_ASYNC == mp_status))
    {
        /* Set the details into Session info list. */
        mp_context_data->is_active = TRUE;
        mp_context_data->stream_info.play_state = (MP_STATUS_OK == mp_status)?
                                MEDIAPLAYER_STATE_PLAY_STARTED : MEDIAPLAYER_STATE_PLAY_STARTING;
    }
    else if (MP_STATUS_RESOURCE_UNAVAILABLE == mp_status)
    {
        EPGE_DBG(("StartPlay: Resource unavailable"));
    }
    else
    {
        EPGE_DBG(("StartPlay: Error in playback."));
        mp_context_data->stream_info.play_state = MEDIAPLAYER_STATE_ERROR;
    }

    if (MP_STATUS_RESOURCE_UNAVAILABLE != mp_status)
    {
        mp_context_data->stream_info.content_type = mp_response.content_type;
        mp_context_data->stream_info.failure_reason_data = mp_response.failure_reason_data;

        if ((mp_response.content_type == MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY) &&
#ifdef SAFEC_LIB_SUPPORT
            (EOK == strstr_s((char *) start_param->content_id, MEDIAPLAYER_MAX_URL_LENGTH,
            (const char *) HTTP_LOCAL_HOST_IDENTIFIDER, HTTP_LOCAL_HOST_LENGTH, &substring) && (NULL != substring))
#else /* !SAFEC_LIB_SUPPORT */
            (strstr((char *) start_param->content_id, (const char *) HTTP_LOCAL_HOST_IDENTIFIDER) == HTTP_LOCAL_HOST_IDENTIFIDER)
#endif /* SAFEC_LIB_SUPPORT */
            )
        {
            mp_context_data->stream_info.is_http_local_playback = TRUE;
        }
        else
        {
            mp_context_data->stream_info.is_http_local_playback = FALSE;
        }
    }
    *request_state = mp_response.request_state;

#ifdef FEATURE_MULTIDRM_SUPPORT
    if(mp_context_data->mp_pending_req.start_param.mp_drm_info.asset_id != NULL)
    {
        APIFree(mp_context_data->mp_pending_req.start_param.mp_drm_info.asset_id);
        mp_context_data->mp_pending_req.start_param.mp_drm_info.asset_id = NULL;
    }
    mp_context_data->mp_pending_req.start_param.mp_drm_info.asset_id_len = 0;

    if(mp_context_data->mp_pending_req.start_param.mp_drm_info.token_id != NULL)
    {
        APIFree(mp_context_data->mp_pending_req.start_param.mp_drm_info.token_id);
        mp_context_data->mp_pending_req.start_param.mp_drm_info.token_id = NULL;
    }
    mp_context_data->mp_pending_req.start_param.mp_drm_info.token_id_len = 0;

    if(mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_cp_blob!= NULL)
    {
        APIFree(mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_cp_blob);
        mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_cp_blob = NULL;
    }
    mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_cp_blob_len = 0;

    if(mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_tokens!= NULL)
    {
        APIFree(mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_tokens);
        mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_tokens = NULL;
    }
    mp_context_data->mp_pending_req.start_param.mp_drm_info.tp_token_len = 0;
#endif

#ifdef FEATURE_ANALYTICS_LOGGER
    strcpy((char*)mp_context_data->mp_pending_req.start_param.content_id, start_param->content_id);
#endif
    EPGE_DBG(("StartPlay: Exit mp_status [%d], content_type [%d], failure_reason_data [%d, %d]",
            mp_status, mp_response.content_type, mp_response.failure_reason_data.remote_error_type,
            mp_response.failure_reason_data.failure_reason));
    return mp_status;
}

static MEDIAPLAYER_STATUS ProcessPendingRequest(_in_ MP_CONTEXT_DATA *mp_context_data)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;
    MEDIAPLAYER_PLAY_REQUEST request_state = MEDIAPLAYER_PLAY_REQUEST_NONE;

    if ((TRUE == mp_context_data->is_tr_pending) && (!mp_context_data->is_pending_session_being_stopped))
    {
        mp_context_data->active_session_handle = mp_context_data->mp_pending_req.pending_session_handle;
        mp_context_data->mp_agent = mp_context_data->mp_pending_req.mp_agent;

        EPGE_DBG(("ProcessPendingRequest: Calling StartPlay() for pending request."));
        mp_status = StartPlay(&mp_context_data->mp_pending_req.start_param, mp_context_data, &request_state);
        mp_context_data->is_tr_pending = FALSE;
        mp_context_data->mp_pending_req.pending_session_handle = INVALID_PLAYER_SESSION_HANDLE;
    }

    EPGE_DBG(("ProcessPendingRequest: Exit mp_status [%d]", mp_status));
    return mp_status;
}

static BOOLEAN IsStreamActive(_in_ MP_CONTEXT_DATA *mp_context_data)
{

    MEDIAPLAYER_STATE play_state = mp_context_data->stream_info.play_state;
    BOOLEAN stream_active_flag = FALSE;

    EPGE_ENTRY_DBG(("IsStreamActive"));
    switch(play_state)
    {
        case MEDIAPLAYER_STATE_NONE:
        case MEDIAPLAYER_STATE_PLAY_STOPPED:
            stream_active_flag = FALSE;
        break;
        case MEDIAPLAYER_STATE_ERROR:
            /* In case of OTT streaming stream won't be stopped  during n/w error*/
            /* Should other errors also consider here 	*/
            if((mp_context_data->mp_agent == MP_AGENT_HTTP_PLAYER) && \
               ( (mp_context_data->stream_info.failure_reason_data.failure_reason == MEDIAPLAYER_ERR_REASON_NETWORK_INVALID_URL) || \
               (mp_context_data->stream_info.failure_reason_data.failure_reason == MEDIAPLAYER_ERR_REASON_NETWORK_ACCESS_DENIED) || \
               (mp_context_data->stream_info.failure_reason_data.failure_reason == MEDIAPLAYER_ERR_REASON_NETWORK_CONNECTION_ERROR) || \
               (mp_context_data->stream_info.failure_reason_data.failure_reason == MEDIAPLAYER_ERR_REASON_NETWORK_CONTENT_NOT_FOUND) || \
               (mp_context_data->stream_info.failure_reason_data.failure_reason == MEDIAPLAYER_ERR_REASON_NETWORK_ERROR) ))
            {
                stream_active_flag = TRUE;
            }
            else
            {
                stream_active_flag = FALSE;
            }
            break;
        default:
            stream_active_flag = TRUE;
         break;
    }
    EPGE_DBG(("IsStreamActive: Exit IsStreamActive [%d]", stream_active_flag));
    return stream_active_flag;

}

#ifdef FEATURE_PCM_PLAYER_SUPPORT
static BOOLEAN CheckIfSlotExistsForObjectTag(ULONG object_tag, USHORT* slot)
{
    USHORT indx = 0;
    BOOLEAN status = FALSE;

    EPGE_ENTRY_DBG(("CheckIfSlotExistsForObjectTag"));

    /* Retrieve the slot specific to the OFS object tag */
    for(indx = 0; indx< MAX_SESSIONS_FOR_PCM; indx++)
    {
        if((f_pcm_data[indx].in_use == TRUE) && (object_tag == f_pcm_data[indx].object_tag))
        {
            status = TRUE;
            *slot = indx;
            break;
        }
    }
    EPGE_DBG(("CheckIfSlotExistsForObjectTag object_tag %d slot %d status %d",object_tag,*slot,status));
    EPGE_EXIT_DBG(("CheckIfSlotExistsForObjectTag"));

    return status;
}

static BOOLEAN RetrieveSessionSlot(USHORT session_handle, USHORT* free_slot)
{
    USHORT indx = 0;
    BOOLEAN status = FALSE;

    EPGE_ENTRY_DBG(("RetrieveSessionSlot"));

    /* Retriev the slot specific to the session handle */
    for(indx = 0; indx < MAX_SESSIONS_FOR_PCM; indx++)
    {
        if(f_pcm_data[indx].in_use == TRUE)
        {
            if(f_pcm_data[indx].session_id == session_handle)
            {
                status = TRUE;
                *free_slot = indx;
                break;
            }
        }
    }
    EPGE_EXIT_DBG(("RetrieveSessionSlot"));

    return status;
}

static void HTTP_Callback( ULONG    event,
                           void *   payload,
                           USHORT   payload_size)
{
    MEDIAPLAYER_PCM_DATA_PAYLOAD pl_obj_acq = {0};
    PL_OFS_OBJECT_ACQUIRED *payload_data = NULL;
    PL_OFS_OBJECT_NOT_ACQUIRED *payload_data_failure = NULL;
    USHORT slot = 0;

    EPGE_ENTRY_DBG(("HTTP_Callback"));

    switch(event)
    {
        case EV_OFS_OBJECT_ACQUIRED:
        {
            EPGE_DBG(("EV_OFS_OBJECT_ACQUIRED"));
            payload_data = (PL_OFS_OBJECT_ACQUIRED *)payload;
            MEDIAPLAYER_MODULE_LOCK;
            if(payload_data != NULL)
            {
                EPGE_DBG(("HTTP_Callback object tag %d",payload_data->object_tag));
                if(CheckIfSlotExistsForObjectTag(payload_data->object_tag, &slot) == TRUE)
                {
                    f_pcm_data[slot].pcm_raw_data_size = payload_data->object_size;
                    f_pcm_data[slot].pcm_raw_data = APIMalloc(f_pcm_data[slot].pcm_raw_data_size);
                    if(f_pcm_data[slot].pcm_raw_data != NULL)
                    {
                        memcpy(f_pcm_data[slot].pcm_raw_data,payload_data->obj_ptr,f_pcm_data[slot].pcm_raw_data_size);
                        pl_obj_acq.session_handle = f_pcm_data[slot].session_id;
                        pl_obj_acq.object_tag = payload_data->object_tag;
                        APISendSelfEvent(AP_EV_MISC_PCM_AUDIO_DATA_ACQUIRED, &pl_obj_acq,sizeof(MEDIAPLAYER_PCM_DATA_PAYLOAD));
                    }
                    else
                    {
                        EPGE_DBG(("HTTP_Callback mem alloc failed"));
                    }
                }
            }
            else
            {
                EPGE_DBG(("HTTP_Callback Payload is null"));
            }
            MEDIAPLAYER_MODULE_UNLOCK;
        }
        break;

        case EV_OFS_OBJECT_NOT_ACQUIRED:
        {
            EPGE_DBG(("EV_OFS_OBJECT_NOT_ACQUIRED"));
            payload_data_failure = (PL_OFS_OBJECT_NOT_ACQUIRED*)payload;
            MEDIAPLAYER_MODULE_LOCK;
            if(payload_data != NULL)
            {
                EPGE_DBG(("HTTP_Callback object tag %d",payload_data->object_tag));
                if(CheckIfSlotExistsForObjectTag(payload_data->object_tag, &slot) == TRUE)
                {
                    pl_obj_acq.session_handle = f_pcm_data[slot].session_id;
                    pl_obj_acq.object_tag = payload_data_failure->object_tag;
                    APISendSelfEvent(AP_EV_MISC_PCM_AUDIO_DATA_ACQUISITION_FAILED, &pl_obj_acq,sizeof(MEDIAPLAYER_PCM_DATA_PAYLOAD));
                }
                else
                {
                    EPGE_DBG(("HTTP_Callback slot not available for object tag %d",payload_data_failure->object_tag));
                }
            }
            else
            {
                EPGE_DBG(("HTTP_Callback Payload is null"));
            }
            MEDIAPLAYER_MODULE_UNLOCK;
        }
        break;
    }

    EPGE_EXIT_DBG(("HTTP_Callback"));

}

static BOOLEAN CheckIfUrlSlotExists(UBYTE* content_id)
{
    USHORT  indx;
    BOOLEAN slot_exists = FALSE;

    EPGE_ENTRY_DBG(("CheckIfUrlSlotExists"));

    /* Retriev the slot specific to the content_id */
    for(indx = 0; indx< MAX_SESSIONS_FOR_PCM; indx++)
    {
        if(f_pcm_data[indx].in_use == TRUE)
        {
            if(0 == strcmp((char*)f_pcm_data[indx].url, (char*)content_id))
            {
                slot_exists = TRUE;
                break;
            }
        }
    }
    EPGE_DBG(("CheckIfUrlSlotExists: status %d", slot_exists));
    EPGE_EXIT_DBG(("CheckIfUrlSlotExists"));

    return slot_exists;
}

static STATUS RetrieveFreeSlot(USHORT* free_slot)
{
    STATUS  status = NOT_OK;
    USHORT  indx;
    BOOLEAN free_slot_found = FALSE;

    EPGE_ENTRY_DBG(("RetrieveFreeSlot"));

    /* Retriev the slot specific to the content_id */
    for(indx = 0; indx< MAX_SESSIONS_FOR_PCM; indx++)
    {
        if(f_pcm_data[indx].in_use == FALSE)
        {
            *free_slot = indx;
            status = OK;
            break;
        }
    }
    EPGE_DBG(("RetrieveFreeSlot: free slot %d status %d", *free_slot, status));
    EPGE_EXIT_DBG(("RetrieveFreeSlot"));

    return status;
}


static STATUS AcquirePcmFile(UBYTE* content_id,CONTEXT_ID context_id, MEDIAPLAYER_SESSION_HANDLE *session_handle)
{
    STATUS  status = NOT_OK;
    OBJ_TAG object_tag = 0;
    USHORT  free_slot = 0;

    EPGE_ENTRY_DBG(("AcquirePcmFile"));

    /* Request the OFS for the acquisition of the PCM data */
    if(CheckIfUrlSlotExists(content_id) == FALSE)
    {
        if((RetrieveFreeSlot(&free_slot) == OK) && (f_total_pcm_buffer_size < MAX_MEMORY_FOR_PCM_DATA))
        {
            status = APIOfsCreateObjectTag(&object_tag, (OFSFNCLBK)HTTP_Callback);
            if(OK == status)
            {
                /* Open object via the OFS */
                status = APIOfsObjectOpenEx(
                                (UBYTE*)content_id,
                                (UBYTE*)"w",
                                0,
                                object_tag,
                                (OFSFNCLBK)HTTP_Callback);
                if(status == OK)
                {
                    f_pcm_data[free_slot].in_use = TRUE;
                    f_pcm_data[free_slot].object_tag = object_tag;
                    f_pcm_data[free_slot].session_id = f_pcm_session_id++;
                    f_pcm_data[free_slot].context_id = context_id;
                    memcpy(f_pcm_data[free_slot].url,content_id,strlen((char*)content_id));
                    *session_handle = f_pcm_data[free_slot].session_id;
                    EPGE_DBG(("AcquirePcmFile: content_id [%s], session_handle [%d] object_tag [%d]",
                    f_pcm_data[free_slot].url, *session_handle,f_pcm_data[free_slot].object_tag));
                }
            }
            else
            {
                EPGE_DBG(("AcquirePcmFile: creating tag failed with status %d", status));
            }
        }
        else
        {
            EPGE_DBG(("AcquirePcmFile: free slot does not exists or insufficient memory %d", status));
        }
    }
    else
    {
        EPGE_DBG(("AcquirePcmFile: URL slot already exists"));
    }

    EPGE_EXIT_DBG(("AcquirePcmFile"));

    return status;
}

static void ClearPcmSessionData(MEDIAPLAYER_SESSION_HANDLE session_handle)
{
    USHORT indx = 0;

    EPGE_ENTRY_DBG(("ClearPcmSessionData"));

    /* clear the PCM data structure */
    for(indx = 0; indx < MAX_SESSIONS_FOR_PCM; indx++)
    {
        if((f_pcm_data[indx].in_use == TRUE) && (f_pcm_data[indx].session_id == session_handle))
        {
            f_total_pcm_buffer_size = f_total_pcm_buffer_size - f_pcm_data[indx].pcm_buffer_size;
            memset(&f_pcm_data[indx],0,sizeof(MEDIAPLAYER_PCM_DATA_INFO));
            f_pcm_session_id--;
        }
    }
    EPGE_EXIT_DBG(("ClearPcmSessionData"));
}
#endif /* FEATURE_PCM_PLAYER_SUPPORT */

#if defined (FEATURE_PCM_PLAYER_SUPPORT) || defined (FEATURE_ANALYTICS_LOGGER)
static MEDIAPLAYER_STATUS GetActiveContextId(_out_ CONTEXT_ID* context_id)
{
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_INVALID_SESSION;
    UBYTE count = 0;

    do
    {
        for (count = 0; count < MAX_MEDIAPLAYER_SESSIONS; count++)
        {
            if(f_mp_context_data[count].is_active)
            {
                *context_id = f_mp_context_data[count].context_id;
                mp_status = MP_STATUS_OK;
                break;
            }
        }
    }while (0);

    EPGE_DBG(("GetActiveContextId: context_id[%d], mp_status [%d]",
                    *context_id, mp_status));
    return mp_status;
}
#endif /* FEATURE_PCM_PLAYER_SUPPORT || FEATURE_ANALYTICS_LOGGER */

#ifdef FEATURE_ANALYTICS_LOGGER
STATUS MEDIAPLAYER_GetCurrentContentId(_out_ UBYTE* content_id,_in_ USHORT max_length)
{
    STATUS status = ERROR;
    UBYTE count = 0;

    if(NULL == content_id)
        return ERROR;

    for (count = 0; count < MAX_MEDIAPLAYER_SESSIONS; count++)
    {
        if(f_mp_context_data[count].is_active)
        {
            status = (ERR_IS_OK(strcpy_s((char*)content_id,
                  max_length,
                  (char*)f_mp_context_data[count].mp_pending_req.start_param.content_id)))? OK : ERROR;
            break;
        }
    }

    return status;
}

STATUS ENGAPIMEDIAPLAYERSetStreamingSessionObject(_in_ STREAMING_SESSION_INFO *streaming_session_info)
{
    STATUS status = MP_STATUS_OK;

    EPGE_DBG(("sessionID[%s] type[%s] id[%s] url[%s] channelName[%s] eventName[%s]\n",
                    streaming_session_info->session_id, streaming_session_info->content_type,
                    streaming_session_info->content_id, streaming_session_info->url,
                    streaming_session_info->channel_name, streaming_session_info->event_name));

    NotifyStreamingSessionObjectChange(streaming_session_info);

    return status;
}

STATUS ENGAPIMEDIAPLAYERSetPlaybackFailureReason(
                                _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                _in_ const char *failure_reason)
{
    STATUS status = MP_STATUS_OK;
    EPGE_DBG(("failure_reason[%s] \n", failure_reason));
    NotifyPlaybackFailureReason(failure_reason);
    return status;
}

#endif

STATUS ENGAPIMEDIAPLAYERGetPlayStatusInfo  ( _in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                            _out_ MEDIAPLAYER_PLAY_STATUS_INFO *plbk_status_info)
{
    STATUS status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_ERROR;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};

    EPGE_ENTRY_DBG(("ENGAPIMEDIAPLAYERGetPlayStatusInfo"));

    if ((plbk_status_info == NULL) || (session_handle == INVALID_PLAYER_SESSION_HANDLE))
    {
        status =  ILLEGAL_PARAMETER;
    }
    else
    {
        MEDIAPLAYER_MODULE_LOCK;

        EPGE_DBG(("ENGAPIMEDIAPLAYERGetPlayStatusInfo: session_handle [%d]",session_handle));

        mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);
        if (MP_STATUS_OK == mp_status)
        {
            FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);
            if ((f_mp_agent_interfaces[mp_context_data->mp_agent]) && (mp_context_data->mp_agent) == MP_AGENT_HTTP_PLAYER)
            {
                mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->get_play_status_info(&mp_req_info, plbk_status_info);
                if(mp_status != MP_STATUS_OK)
                {
                    EPGE_DBG(("ENGAPIMEDIAPLAYERGetPlayStatusInfo: failed with mp_status [%d]", mp_status));
                }
                if(mp_context_data->mp_agent == MP_AGENT_HTTP_PLAYER)
                {
                    plbk_status_info->failure_reason = mp_context_data->stream_info.failure_reason_data.failure_reason;
                    plbk_status_info->http_response_code = mp_context_data->stream_info.failure_reason_data.http_response_code;
                }
            }
            else
            {
                mp_status = MP_STATUS_ERROR;
            }
        }
        MEDIAPLAYER_MODULE_UNLOCK;
    }
    EPGE_DBG(("ENGAPIMEDIAPLAYERGetPlayStatusInfo: Exit mp_status [%d]", mp_status));

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("ENGAPIMEDIAPLAYERGetPlayStatusInfo"));
    return status;

}

static BOOLEAN IsLanguageEqual(ISO639 *language_a, ISO639 *language_b)
{
    BOOLEAN status = FALSE;

    if ( (language_a->lang[0] == language_b->lang[0]) &&
         (language_a->lang[1] == language_b->lang[1]) &&
         (language_a->lang[2] == language_b->lang[2]) )
    {
        status = TRUE;
    }

    return (status);
}

/* API to store the audio & subtitle language given by application in mediaplayer cache */
static void StoreAdvanceOverrideLanguageInfo(MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO *override_language_info)
{
#ifdef SAFEC_LIB_SUPPORT
    memcpy_s((UBYTE *)&f_mp_override_language_info, sizeof(MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO),
                                override_language_info, sizeof(MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO));
#else
    memcpy((UBYTE *)&f_mp_override_language_info, override_language_info,
                                sizeof(MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO));
#endif
}

/* API to clear mediaplayer cache of overriden audio & subtitle language */
static void ClearAdvanceOverrideLanguageInfo(void)
{
#ifdef SAFEC_LIB_SUPPORT
    memset_s(&f_mp_override_language_info, sizeof(MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO), 0, sizeof(MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO));
#else
    memset(&f_mp_override_language_info, 0, sizeof(MEDIAPLAYER_OVERRIDE_LANGUAGE_INFO));
#endif
}

/* API to set the given audio & subtitle language to core cache before giving play request on
   stopped notification of previous session/xconnection */
static STATUS SetAdvanceOverrideLanguageInfo(MEDIAPLAYER_SESSION_HANDLE session_handle)
{
    STATUS  status = ERROR;
    MEDIAPLAYER_STATUS mp_status = MP_STATUS_OK;
    MP_CONTEXT_DATA *mp_context_data = NULL;
    MP_REQ_INFO mp_req_info = {0};
    ISO639 no_language = {{0}};

    EPGE_ENTRY_DBG(("SetAdvanceOverrideLanguageInfo"));

    EPGE_DBG(("audio[%c%c%c] audio_type: %d subtitle[%c%c%c] subtitle_standard: %d sub_type: %d content_type[%s]\n",
                        f_mp_override_language_info.audio_language.lang[0],
                        f_mp_override_language_info.audio_language.lang[1],
                        f_mp_override_language_info.audio_language.lang[2],
                        f_mp_override_language_info.audio_type,
                        f_mp_override_language_info.subtitle_language.lang[0],
                        f_mp_override_language_info.subtitle_language.lang[1],
                        f_mp_override_language_info.subtitle_language.lang[2],
                        f_mp_override_language_info.subtitle_info.standard,
                        f_mp_override_language_info.subtitle_info.sub_type,
                        f_mp_override_language_info.content_type));

    /* Check if the given session is valid. */
    if (session_handle == INVALID_PLAYER_SESSION_HANDLE)
    {
        EPGE_DBG(("Session Handle is invalid!!!"));
        return status;
    }

    MEDIAPLAYER_MODULE_LOCK;

    mp_status = GetConextDataFromSessionHandle(session_handle, &mp_context_data);

    if (MP_STATUS_OK == mp_status)
    {
        FILL_MP_REQ_INFO(mp_req_info, session_handle, mp_context_data->context_id);

        if (f_mp_agent_interfaces[mp_context_data->mp_agent] &&
            f_mp_agent_interfaces[mp_context_data->mp_agent]->set_language_in_advance)
        {
            /* If box is booting up without signal and changed language in restart content,
               switching back to live, audio & subtitle language should retain.
               If null language is sent to core, it will reset to settings language.
               Added condition check, to avoid resetting to settings language */
            if (IsLanguageEqual(&f_mp_override_language_info.audio_language, &no_language) == FALSE)
            {
                EPGE_DBG(("Call Mediaplayer Agent API set_language_in_advance"));
                mp_status = f_mp_agent_interfaces[mp_context_data->mp_agent]->set_language_in_advance(
                                &mp_req_info, &f_mp_override_language_info);
            }
            else
            {
                EPGE_DBG(("In Mediaplayer cache language is NULL!!!"));
            }
        }
        else
        {
            EPGE_DBG(("No API registered for set_language_in_advance!!!"));
        }
    }
    else
    {
        EPGE_DBG(("GetConextDataFromSessionHandle Failed for session: %d", session_handle));
    }

    MEDIAPLAYER_MODULE_UNLOCK;

    status = (MP_STATUS_OK == mp_status)? OK : ERROR;
    EPGE_EXIT_DBG(("SetAdvanceOverrideLanguageInfo"));
    return status;
}

