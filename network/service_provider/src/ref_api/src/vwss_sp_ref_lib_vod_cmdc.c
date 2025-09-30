/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : REF API
*  Task/Module Name    : Service Provider pdl booking
*  File Name           : vwss_sp_ref_lib_vod_cmdc.c
*  Author              : Jaison Francis
*  Originated          : 01 Aug 2018
*
*  Description         : This file does the CMDC metadata fetching for VOD booking.

*
******************************************************************************/
/* standard library includes */
#include <stdio.h>
#include<string.h>

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_json.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ref_vod_cmdc.h"
/* HTTP includes */
#include "http_api.h"
#include "http_api_async.h"
#include "httpclient.h"
#include "vwsc_common.h"

#include "systemutil_thread.h"
#include "threadpool_api.h"
#include "vws_ref_error.h"
#include "vws_mem.h"

typedef enum VOD_METADATA_INPUT_
{
    VOD_METADATA_INPUT_NONE,
    VOD_METADATA_INPUT_ACQUIRE_CONTENT_ID,
    VOD_METADATA_INPUT_ACQUIRE_OFFERS,
    VOD_METADATA_INPUT_ACQUIRE_OFFER_DETAILS,
    VOD_METADATA_INPUT_ALL_DATA_ACQUIRED,
    VOD_METADATA_INPUT_ACQUISITION_FAILED,
    VOD_METADATA_INPUT_RESET_STATE,
    VOD_METADATA_INPUT_LAST
}VOD_METADATA_INPUT;

typedef enum VOD_METADATA_STATE_
{
    VOD_METADATA_STATE_NONE,
    VOD_METADATA_STATE_ACQUIRING_CONTENT_ID,
    VOD_METADATA_STATE_ACQUIRING_OFFERS,
    VOD_METADATA_STATE_ACQUIRING_OFFER_DETAILS,
    VOD_METADATA_STATE_SUCCESS,
    VOD_METADATA_STATE_FAILED,
    VOD_METADATA_STATE_LAST
}VOD_METADATA_STATE;

typedef enum VOD_HTTP_REQ_TYPE_
{
    VOD_HTTP_REQ_TYPE_NONE,
    VOD_HTTP_REQ_TYPE_CONTENT_ID,
    VOD_HTTP_REQ_TYPE_OFFERS,
    VOD_HTTP_REQ_TYPE_OFFER_DETAILS,
    VOD_HTTP_REQ_TYPE_LAST
}VOD_HTTP_REQ_TYPE;

#define E(w,x,y,z) {w,x,y,z}
#define OFFER_LIST_MAX_SIZE 5
#define VOD_MAX_URL_LENGTH (256)

#define CMDC_CONTENT "cmdc/content"
#define OFFERS "offers"
#define URI "uri"
#define REGION_PARAM_FORMAT "region="
#define SEARCH_PARAM_FORMAT "q=tara-Astro-"
#define PROGRAM_ID_FORMAT "programid%3A%2F%2F"

#define VWSS_SAFE_FREE(p)               do { if (NULL != (p)){ VWS_free((p)); (p) = NULL; } } while(0)

typedef SYSTEM_STATUS (*VOD_METADATA_ACTION) (void);

typedef struct VOD_METADATA_ENTRY_ {
    VOD_METADATA_STATE    internal_state;
    VOD_METADATA_INPUT         input;
    VOD_METADATA_STATE    internal_new_state;
    VOD_METADATA_ACTION          action;
} VOD_METADATA_ENTRY;

typedef struct VOD_METADATA_ {
    VOD_METADATA_ENTRY       *entry;
    uint16_t         no_of_entry;
    VOD_METADATA_STATE current_internal_state;
}VOD_METADATA;

typedef struct CMDC_REQ_METADATA_ {
    VWSS_SP_VOD_CMDC_METADATA vod_metadata;
    UBYTE content_identifier[VWS_TEMP_STRING_LENGTH_128B];
    uint32_t program_id;
    uint32_t offer_list[OFFER_LIST_MAX_SIZE];
    uint32_t best_offer;
    VWSS_SP_REF_VOD_CMDC_FetchMetadataCb callback;
    void *userdata;
} CMDC_REQ_METADATA;

/* Payload for HTTP async response. */
typedef struct VOD_METATADA_HTTP_ASYNC_RESP_
{
    HTTP_API_ASYNC_Event_t      event;               /* Async event type of HTTP response. */
    HTTP_API_Handle_t           *http_session_hdl;   /* Session handle of HTTP request. */
    uint32_t                       user_data;
}VOD_METATADA_HTTP_ASYNC_RESP;

static SYSTEM_STATUS AcquireContentID(void);
static SYSTEM_STATUS AcquireVODOffers(void);
static SYSTEM_STATUS AcquireVODOfferDetails(void);
static SYSTEM_STATUS ResetState(void);
static SYSTEM_STATUS CMDCFailed(void);
static SYSTEM_STATUS AllDataAcquired(void);
static SYSTEM_STATUS HandleVODDownloadInput(VOD_METADATA_INPUT input);
static SYSTEM_STATUS SendHttpRequest(char* path, VOD_HTTP_REQ_TYPE req_type);
static void HttpAsyncNotificationCBForVOD( HTTP_API_Handle_t *session_handle,
                        HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData );
static size_t HttpWriteCBForVOD(char *buffer, size_t size, size_t nmemb, void *userdata);
static size_t HttpHeaderCBForVOD(void *ptr, size_t size, size_t nmemb, void *prv_data);
static void VodMetadataResponseHandler( void *resp);
static SYSTEM_STATUS HandleStateTransition(void *data);
static void FreeResponseBuffer(void);
static void SwitchToInputHandlerThread(VOD_METADATA_INPUT input);

static VOD_METADATA_ENTRY f_vwss_vod_metadata_entries[] = {

    E(  VOD_METADATA_STATE_NONE,                                      /* state */
        VOD_METADATA_INPUT_ACQUIRE_CONTENT_ID,                              /* input */
        VOD_METADATA_STATE_ACQUIRING_CONTENT_ID,                                 /* new state */
        (VOD_METADATA_ACTION)AcquireContentID ),             /* action */

    E(  VOD_METADATA_STATE_ACQUIRING_CONTENT_ID,                                      /* state */
        VOD_METADATA_INPUT_ACQUIRE_OFFERS,                                  /* input */
        VOD_METADATA_STATE_ACQUIRING_OFFERS,                              /* new state */
        (VOD_METADATA_ACTION)AcquireVODOffers ),                 /* action */

    E(  VOD_METADATA_STATE_ACQUIRING_OFFERS,                              /* state */
        VOD_METADATA_INPUT_ACQUIRE_OFFER_DETAILS,                              /* input */
        VOD_METADATA_STATE_ACQUIRING_OFFER_DETAILS,                                 /* new state */
        (VOD_METADATA_ACTION)AcquireVODOfferDetails ),             /* action */

    E(  VOD_METADATA_STATE_ACQUIRING_OFFER_DETAILS,                              /* state */
        VOD_METADATA_INPUT_ALL_DATA_ACQUIRED,                              /* input */
        VOD_METADATA_STATE_SUCCESS,                                 /* new state */
        (VOD_METADATA_ACTION)AllDataAcquired ),             /* action */

    E(  VOD_METADATA_STATE_SUCCESS,                              /* state */
        VOD_METADATA_INPUT_RESET_STATE,                              /* input */
        VOD_METADATA_STATE_NONE,                                 /* new state */
        (VOD_METADATA_ACTION)ResetState ),             /* action */

    E(  VOD_METADATA_STATE_ACQUIRING_CONTENT_ID,                                      /* state */
        VOD_METADATA_INPUT_ACQUISITION_FAILED,                              /* input */
        VOD_METADATA_STATE_FAILED,                                 /* new state */
        (VOD_METADATA_ACTION)CMDCFailed ),             /* action */

    E(  VOD_METADATA_STATE_ACQUIRING_OFFERS,                                      /* state */
        VOD_METADATA_INPUT_ACQUISITION_FAILED,                              /* input */
        VOD_METADATA_STATE_FAILED,                                 /* new state */
        (VOD_METADATA_ACTION)CMDCFailed ),             /* action */

    E(  VOD_METADATA_STATE_ACQUIRING_OFFER_DETAILS,                                      /* state */
        VOD_METADATA_INPUT_ACQUISITION_FAILED,                              /* input */
        VOD_METADATA_STATE_FAILED,                                 /* new state */
        (VOD_METADATA_ACTION)CMDCFailed ),             /* action */

    E(  VOD_METADATA_STATE_FAILED,                              /* state */
        VOD_METADATA_INPUT_RESET_STATE,                              /* input */
        VOD_METADATA_STATE_NONE,                                 /* new state */
        (VOD_METADATA_ACTION)ResetState ),             /* action */
};

static VOD_METADATA f_vod_metadata_obj = {0};
static CMDC_REQ_METADATA f_cmdc_req_metadata = {0};

static uint8_t * f_vod_http_response_buffer = NULL;
static uint32_t f_vod_http_response_buffer_len = 0;
static VOD_METADATA_INPUT f_vod_metadata_input = VOD_METADATA_INPUT_NONE;

/*********************************************************************************************************************
                                                        PUBLIC APIs
**********************************************************************************************************************/

SYSTEM_STATUS  VWSS_SP_REF_VOD_CMDC_FetchMetadata(
                    UBYTE *content_identifier ,
                    VWSS_SP_REF_VOD_CMDC_FetchMetadataCb callback,
                    void *user_data)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char content_id[VWS_TEMP_STRING_LENGTH_64B] = {0};
    char inst_id[VWS_TEMP_STRING_LENGTH_64B] = {0};

    VWSS_LOG_FN_ENTRY();

    if(content_identifier == NULL)
    {
        VWSS_LOG_ERROR(("Invalid Argument"));
        status =  VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else if(f_vod_metadata_obj.current_internal_state != VOD_METADATA_STATE_NONE)
    {
        VWSS_LOG_ERROR(("Invalid State [%d] ", f_vod_metadata_obj.current_internal_state));
    }
    else
    {
        VWSS_LOG_INFO(("VWSS_SP_REF_VOD_CMDC_FetchMetadata cont_id[%s]", content_identifier));

        (void)sscanf((const char*)content_identifier, "%[^~]~%s", content_id, inst_id);

        if(!ERR_IS_OK(strncpy_s((char *)f_cmdc_req_metadata.content_identifier, VWS_TEMP_STRING_LENGTH_128B, (const char *)inst_id,
                                                strnlen_s((const char*)inst_id, VWS_TEMP_STRING_LENGTH_64B))))
        {
            VWSS_LOG_ERROR(("Copying content_identifier[%s] failed", content_identifier ));
        }
        else
        {
            f_cmdc_req_metadata.callback = callback;
            f_cmdc_req_metadata.userdata = user_data;

            SwitchToInputHandlerThread(VOD_METADATA_INPUT_ACQUIRE_CONTENT_ID);
            status = VWSS_API_STATUS_OK;
        }
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_SP_REF_VOD_CMDCInit(void)
{
    f_vod_metadata_obj.current_internal_state = VOD_METADATA_STATE_NONE;
    f_vod_metadata_obj.entry = f_vwss_vod_metadata_entries;
    f_vod_metadata_obj.no_of_entry = sizeof(f_vwss_vod_metadata_entries) / sizeof(VOD_METADATA_ENTRY);

    return VWSS_API_STATUS_OK;
}

/*********************************************************************************************************************
                                                        Private APIs
**********************************************************************************************************************/
static void SwitchToInputHandlerThread(VOD_METADATA_INPUT input)
{
    THREADPOOL_API_JOB_HANDLE job_handle;

    VWSS_LOG_FN_ENTRY();

    f_vod_metadata_input = input;

#ifdef THREAD_POOL_ENABLE
    (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                   THREADPOOL_HIGH_PRIORITY,
                                   (THREADPOOL_JOB_FUNC)HandleStateTransition,
                                   (void *) &f_vod_metadata_input,
                                   NULL,
                                   &job_handle);
#else
    HandleStateTransition(&f_vod_metadata_input);
#endif /* THREAD_POOL_ENABLE */

}

static SYSTEM_STATUS AcquireContentID(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char path[VOD_MAX_URL_LENGTH]={0};
    uint32_t region = 24808; /* Have to retrieve this */

    VWSS_LOG_FN_ENTRY();

    snprintf(path, VOD_MAX_URL_LENGTH,
                        "%s?%s%d&%s%s",
                        CMDC_CONTENT,
                        REGION_PARAM_FORMAT,
                        region,
                        SEARCH_PARAM_FORMAT,
                        f_cmdc_req_metadata.content_identifier);

    status = SendHttpRequest(path, VOD_HTTP_REQ_TYPE_CONTENT_ID);

    if(status != VWSS_API_STATUS_OK)
    {
        SwitchToInputHandlerThread(VOD_METADATA_INPUT_ACQUISITION_FAILED);
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AcquireVODOffers(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char path[VOD_MAX_URL_LENGTH]={0};
    uint32_t region = 24808U; /* Have to retrieve this */

    VWSS_LOG_FN_ENTRY();

    snprintf((char*)path, VOD_MAX_URL_LENGTH,
                                "%s/%s%d~%s%d/%s?%s%d",
                                CMDC_CONTENT,
                                PROGRAM_ID_FORMAT,
                                f_cmdc_req_metadata.program_id,
                                PROGRAM_ID_FORMAT,
                                f_cmdc_req_metadata.program_id,
                                OFFERS,
                                REGION_PARAM_FORMAT,
                                region);

    status = SendHttpRequest(path, VOD_HTTP_REQ_TYPE_OFFERS);

    if(status != VWSS_API_STATUS_OK)
    {
        SwitchToInputHandlerThread(VOD_METADATA_INPUT_ACQUISITION_FAILED);
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AcquireVODOfferDetails(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    char path[VOD_MAX_URL_LENGTH]={0};
    uint32_t region = 24808; /* Have to retrieve this */

    VWSS_LOG_FN_ENTRY();

    snprintf((char*)path, VOD_MAX_URL_LENGTH,
                                "%s/%s%d~%s%d/%d/%s?%s%d",
                                CMDC_CONTENT,
                                PROGRAM_ID_FORMAT,
                                f_cmdc_req_metadata.program_id,
                                PROGRAM_ID_FORMAT,
                                f_cmdc_req_metadata.program_id,
                                f_cmdc_req_metadata.best_offer,
                                URI,
                                REGION_PARAM_FORMAT,
                                region);

    status = SendHttpRequest(path, VOD_HTTP_REQ_TYPE_OFFER_DETAILS);

    if(status != VWSS_API_STATUS_OK)
    {
        SwitchToInputHandlerThread(VOD_METADATA_INPUT_ACQUISITION_FAILED);
        status = VWSS_API_STATUS_OK;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


static SYSTEM_STATUS ResetState(void)
{
    memset_s(&f_cmdc_req_metadata, sizeof(f_cmdc_req_metadata), 0U, sizeof(f_cmdc_req_metadata));
    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS HandleStateTransition(void *data)
{
    VOD_METADATA_INPUT *input = (VOD_METADATA_INPUT*)data;

    VWSS_DECLARE_FN();

    if(input != NULL)
    {
        HandleVODDownloadInput(*input);
    }

    return VWSS_API_STATUS_OK;
}

static SYSTEM_STATUS AllDataAcquired(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    /* Call listener and reset state to NONE*/
    if(f_cmdc_req_metadata.callback != NULL)
    {
        f_cmdc_req_metadata.callback(VWSS_API_STATUS_OK, &f_cmdc_req_metadata.vod_metadata, f_cmdc_req_metadata.userdata);
        f_cmdc_req_metadata.callback = NULL;
    }

    SwitchToInputHandlerThread(VOD_METADATA_INPUT_RESET_STATE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS CMDCFailed(void)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    VWSS_LOG_FN_ENTRY();

    /* Call listener and reset state to NONE*/
    if(f_cmdc_req_metadata.callback != NULL)
    {
        f_cmdc_req_metadata.callback(VWSS_API_STATUS_ERROR, NULL, f_cmdc_req_metadata.userdata);
    }

    SwitchToInputHandlerThread(VOD_METADATA_INPUT_RESET_STATE);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static void HandleContentIDResponce(SYSTEMUTIL_JSON_Item root)
{
    SYSTEM_STATUS status    = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item content_item = NULL;
    uint32_t size = 0U;

    VWSS_DECLARE_FN();

    if (!(json_item = SYSTEMUTIL_JSON_Object_GetItem(root, "contents")))
    {
        VWSS_LOG_ERROR(("couldn't find \"contents\""));
    }
    else if(SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY !=
            SYSTEMUTIL_JSON_Item_GetType((const SYSTEMUTIL_JSON_Item) json_item))
    {
        VWSS_LOG_ERROR(("\"contents\"not an array"));
    }
    else if (1U != (size =SYSTEMUTIL_JSON_Array_GetSize(json_item)))
    {
        VWSS_LOG_ERROR(("\"contents\" size is [%d]. Expected: 1", size));
    }
    else if(!(content_item = SYSTEMUTIL_JSON_Array_GetItem((const SYSTEMUTIL_JSON_Item)json_item,0U)))
    {
        VWSS_LOG_ERROR((" Couldn't find first element of \"contents\""));
    }
    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(content_item,
                                                     "instanceId",
                                                     (char*)f_cmdc_req_metadata.vod_metadata.content_id,
                                                     VWS_TEMP_STRING_LENGTH_64B))
    {
        VWSS_LOG_ERROR((" \"instanceId\" is not available"));
    }
    else
    {
        (void)sscanf((const char*)f_cmdc_req_metadata.vod_metadata.content_id, "programid://%d", &f_cmdc_req_metadata.program_id);

        VWSS_LOG_INFO((" contentID[%s] ProgramID[%d]",f_cmdc_req_metadata.vod_metadata.content_id,  f_cmdc_req_metadata.program_id));
        status = VWSS_API_STATUS_OK;
    }

    FreeResponseBuffer();

    if(status == VWSS_API_STATUS_OK)
    {
        HandleVODDownloadInput(VOD_METADATA_INPUT_ACQUIRE_OFFERS);
    }
    else
    {
        HandleVODDownloadInput(VOD_METADATA_INPUT_ACQUISITION_FAILED);
    }

    return;
}

static void HandleOffersResponce(SYSTEMUTIL_JSON_Item root)
{
    SYSTEM_STATUS status    = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item offer_item = NULL;

    VWSS_DECLARE_FN();

    if (!(json_item = SYSTEMUTIL_JSON_Object_GetItem(root, "offers")))
    {
        VWSS_LOG_ERROR(("couldn't find \"offers\""));
    }
    else if(SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY !=
            SYSTEMUTIL_JSON_Item_GetType((const SYSTEMUTIL_JSON_Item) json_item))
    {
        VWSS_LOG_ERROR(("\"offers\"not an array"));
    }
    else if(!(offer_item = SYSTEMUTIL_JSON_Array_GetItem((const SYSTEMUTIL_JSON_Item)json_item,0U)))
    {
        VWSS_LOG_ERROR((" Couldn't find first element of \"offers\""));
    }
    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetItemValueFromJSON(offer_item,
                                                     "id",
                                                     &f_cmdc_req_metadata.best_offer))
    {
        VWSS_LOG_ERROR((" \"id\" is not available in \"offers\""));
    }
    else if(VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(offer_item,
                                                    "offerPayload",
                                                    (char*)f_cmdc_req_metadata.vod_metadata.fecm_url,
                                                    VWS_TEMP_STRING_LENGTH_256B))
    {
        VWSS_LOG_ERROR((" \"offerPayload\" is not available in \"offers\""));
    }
    else
    {
        VWSS_LOG_INFO((" OfferID[%d]",f_cmdc_req_metadata.best_offer));
        VWSS_LOG_INFO((" FECM URL[%s]",f_cmdc_req_metadata.vod_metadata.fecm_url));
        status = VWSS_API_STATUS_OK;
    }

    FreeResponseBuffer();

    if(status == VWSS_API_STATUS_OK)
    {
        HandleVODDownloadInput(VOD_METADATA_INPUT_ACQUIRE_OFFER_DETAILS);
    }
    else
    {
        HandleVODDownloadInput(VOD_METADATA_INPUT_ACQUISITION_FAILED);
    }

    return;
}

static void HandleOfferDetailsResponce(SYSTEMUTIL_JSON_Item root)
{
    SYSTEM_STATUS status    = VWSS_API_STATUS_ERROR;
    SYSTEMUTIL_JSON_Item json_item = NULL;
    SYSTEMUTIL_JSON_Item offer_details = NULL;
    uint32_t size = 0U;

    VWSS_DECLARE_FN();

    if (!(json_item = SYSTEMUTIL_JSON_Object_GetItem(root, "deliveries")))
    {
        VWSS_LOG_ERROR(("couldn't find \"deliveries\""));
    }
    else if(SYSTEMUTIL_JSON_ITEM_TYPE_ARRAY !=
            SYSTEMUTIL_JSON_Item_GetType((const SYSTEMUTIL_JSON_Item) json_item))
    {
        VWSS_LOG_ERROR(("\"deliveries\"not an array"));
    }
    else if (1U != (size =SYSTEMUTIL_JSON_Array_GetSize(json_item)))
    {
        VWSS_LOG_ERROR(("\"deliveries\" size is [%d]. Expected: 1", size));
    }
    else if(!(offer_details = SYSTEMUTIL_JSON_Array_GetItem((const SYSTEMUTIL_JSON_Item)json_item,0U)))
    {
        VWSS_LOG_ERROR((" Couldn't find first element of \"deliveries\""));
    }
    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(offer_details,
                                                     "uri",
                                                     (char*)f_cmdc_req_metadata.vod_metadata.asset_uri,
                                                     VWS_TEMP_STRING_LENGTH_256B))
    {
        VWSS_LOG_ERROR((" \"uri\" is not available in \"deliveries\""));
    }
    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(offer_details,
                                                     "physicalContentId",
                                                     (char*)f_cmdc_req_metadata.vod_metadata.asset_id,
                                                     VWS_TEMP_STRING_LENGTH_64B))
    {
        VWSS_LOG_ERROR((" \"physicalContentId\" is not available in \"deliveries\""));
    }
    else if (VWSS_API_STATUS_OK != VWSS_UTIL_GetStringValueFromJSON(offer_details,
                                                     "keyfileUrl",
                                                     (char*)f_cmdc_req_metadata.vod_metadata.oecm_url,
                                                     VWS_TEMP_STRING_LENGTH_256B))
    {
        VWSS_LOG_ERROR((" \"keyfileUrl\" is not available in \"deliveries\""));
    }
    else
    {
        status = VWSS_API_STATUS_OK;
    }

    FreeResponseBuffer();

    if(status == VWSS_API_STATUS_OK)
    {
        VWSS_LOG_INFO(("URI[%s]",f_cmdc_req_metadata.vod_metadata.asset_uri));
        VWSS_LOG_INFO(("Asset ID[%s]",f_cmdc_req_metadata.vod_metadata.asset_id));
        VWSS_LOG_INFO(("OECM URI[%s]",f_cmdc_req_metadata.vod_metadata.oecm_url));

        HandleVODDownloadInput(VOD_METADATA_INPUT_ALL_DATA_ACQUIRED);
    }
    else
    {
        HandleVODDownloadInput(VOD_METADATA_INPUT_ACQUISITION_FAILED);
    }

    return;
}

/* VOD CMDC  internal state machine handler */
static SYSTEM_STATUS HandleVODDownloadInput(VOD_METADATA_INPUT input)
{
    SYSTEM_STATUS ret_status    = VWSS_API_STATUS_ERROR;
    uint16_t client_arr_index = 0;
    VOD_METADATA_ENTRY *vwss_sp_entry = f_vod_metadata_obj.entry;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HandleVODDownloadInput Input[%d] Curstate[%d]", input, f_vod_metadata_obj.current_internal_state));

    for (client_arr_index = 0; client_arr_index < f_vod_metadata_obj.no_of_entry ; client_arr_index++)
    {
        if((vwss_sp_entry[client_arr_index].internal_state == f_vod_metadata_obj.current_internal_state) &&
            (vwss_sp_entry[client_arr_index].input == input))
        {
            ret_status = vwss_sp_entry[client_arr_index].action();

            if(ret_status == VWSS_API_STATUS_OK)
            {
                f_vod_metadata_obj.current_internal_state = vwss_sp_entry[client_arr_index].internal_new_state;
                ret_status =VWS_STATUS_OK;
                break;
            }
            else
            {
                SwitchToInputHandlerThread(VOD_METADATA_INPUT_ACQUISITION_FAILED);

                VWSS_LOG_ERROR(("Action failed:current_internal_state[%d], new_state[%d],Input[%d] ",
                               f_vod_metadata_obj.current_internal_state,vwss_sp_entry[client_arr_index].internal_new_state, input));
            }
        }
    }

    if((client_arr_index == f_vod_metadata_obj.no_of_entry) && (ret_status == VWSS_API_STATUS_ERROR))
    {
        VWSS_LOG_ERROR(("No Handling for :current_internal_state[%d],Input[%d] ", f_vod_metadata_obj.current_internal_state, input));
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static SYSTEM_STATUS SendHttpRequest(char* path, VOD_HTTP_REQ_TYPE req_type)
{
    SYSTEM_STATUS ret_status    = VWSS_API_STATUS_ERROR;
    char url[VOD_MAX_URL_LENGTH]={0};
    VWSC_SERVER_t *server = NULL;
    HTTP_API_Handle_t *http_session_handle;

    VWSS_LOG_FN_ENTRY();

    server = VWSC_GET_UHE_SERVER(VWSC_SERVER_CMDC);

    snprintf((char*)url, VOD_MAX_URL_LENGTH, "%s://%s:%d/%s"
                                ,server->scheme
                                , server->name
                                , server->portnum
                                , path);

    VWSS_LOG_INFO (("HTTPCLIENT_SendAsyncRequest URL <%s>", url));
    if (OK != HTTPCLIENT_API_SendAsyncRequest((UBYTE *)url,
                                    HttpAsyncNotificationCBForVOD,
                                    HttpWriteCBForVOD,
                                    HttpHeaderCBForVOD,
                                    HTTP_REQUEST_METHOD_GET,
                                    req_type,
                                    NULL,0U, &http_session_handle))
    {
        VWSS_LOG_ERROR(("Sending http request failed req_type[%d]", req_type));
    }
    else
    {
        ret_status    = VWSS_API_STATUS_OK;
    }


    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

static size_t HttpWriteCBForVOD(char *buffer, size_t size, size_t nmemb, void *userdata)
{
    size_t length = 0;
    size_t realloc_size = 0U;
    size_t buffer_len = 0U;

    VWSS_LOG_FN_ENTRY();

    length = (size * nmemb);

    if ((length > 0)&&(buffer != NULL))
    {
        if (NULL != f_vod_http_response_buffer)
        {
            realloc_size = f_vod_http_response_buffer_len + length;
            /* Reallocating the buffer if response data comes chunk by chunk */
            f_vod_http_response_buffer = (uint8_t*)VWS_realloc(f_vod_http_response_buffer, realloc_size);
            buffer_len = length/*realloc_size*/;
        }
        else
        {
            /* Considers the first chunk of http response */
            f_vod_http_response_buffer = (uint8_t*)VWS_calloc(nmemb, size);
            buffer_len = length;
        }

        if (f_vod_http_response_buffer != NULL)
        {
            /* Copy the chunk received newly from the 'buffer' */
            memcpy_s((f_vod_http_response_buffer + f_vod_http_response_buffer_len),
                buffer_len, buffer, length);
            f_vod_http_response_buffer_len += length;
        }
        else
        {
            length = 0;
            VWSS_LOG_ERROR(("HTTP Response buffer memory allocation failed, Alloc size:%u",length));
        }
    }

    VWSS_LOG_FN_EXIT(length);
    return length;
}

static size_t HttpHeaderCBForVOD(void *ptr, size_t size, size_t nmemb, void *prv_data)
{
    return (size * nmemb);
}

static void HttpAsyncNotificationCBForVOD( HTTP_API_Handle_t *session_handle,
                        HTTP_API_ASYNC_Event_t event, SYSTEM_STATUS status, void *userData )
{
    VOD_METATADA_HTTP_ASYNC_RESP *async_response = NULL;
    THREADPOOL_API_JOB_HANDLE job_handle;

    VWSS_DECLARE_FN();

    VWSS_LOG_INFO(("HttpAsyncNotification is called event [%d] status[%x]", event,status));

    async_response = (VOD_METATADA_HTTP_ASYNC_RESP *)VWS_calloc(1, sizeof(VOD_METATADA_HTTP_ASYNC_RESP));
    if (async_response != NULL)
    {
        async_response->http_session_hdl = session_handle;
        async_response->event = event;
        async_response->user_data = (uint32_t)userData;

        /* Switching the context to vwss */
#ifdef THREAD_POOL_ENABLE
    (void) THREADPOOL_API_AddJob(  VWSS_SP_GetThreadPoolHandle(),
                                   THREADPOOL_HIGH_PRIORITY,
                                   (THREADPOOL_JOB_FUNC)VodMetadataResponseHandler,
                                   (void *) async_response,
                                   NULL,
                                   &job_handle);
#else
    VodMetadataResponseHandler((void *)async_response);
#endif /* THREAD_POOL_ENABLE */
    }
    else
    {
        VWSS_LOG_ERROR(("Not able to allocate memory for size[%d] ", sizeof(VOD_METATADA_HTTP_ASYNC_RESP)));
    }

    return;
}

static void VodMetadataResponseHandler( void *resp)
{
    VOD_METATADA_HTTP_ASYNC_RESP *async_resp = (VOD_METATADA_HTTP_ASYNC_RESP *)resp;
    VOD_HTTP_REQ_TYPE req= VOD_HTTP_REQ_TYPE_NONE;
    SYSTEMUTIL_CTX_Context sysutil_ctx = NULL;
    SYSTEMUTIL_JSON_Item json_root = NULL;
    ULONG http_code = 0U;

    VWSS_DECLARE_FN();

    if(async_resp != NULL)
    {
        HTTP_API_GetInfo(async_resp->http_session_hdl, HTTP_API_INFO_RESPONSE_CODE, &http_code);

        if((HTTP_API_ASYNC_EVENT_DOWNLOAD_SUCCEEDED == async_resp->event) &&
                                                            (HTTP_STATUS_CODE_200 == http_code) &&
                                                            (f_vod_http_response_buffer != NULL))
        {
            json_root = VWSS_UTIL_InitSystemUtilJson(&sysutil_ctx,
                               (const char *)f_vod_http_response_buffer);

            req= (VOD_HTTP_REQ_TYPE)async_resp->user_data;

            switch (req)
            {
                case VOD_HTTP_REQ_TYPE_CONTENT_ID:
                    HandleContentIDResponce(json_root);
                break;

                case VOD_HTTP_REQ_TYPE_OFFERS:
                    HandleOffersResponce(json_root);
                break;

                case VOD_HTTP_REQ_TYPE_OFFER_DETAILS:
                    HandleOfferDetailsResponce(json_root);
                break;

                default:
                    VWSS_LOG_ERROR(("Invalid Input [%d]", req));
                break;
            }
        }
        else
        {
            VWSS_LOG_ERROR(("Fetching CMDC metadata failed"));
            FreeResponseBuffer();
            HandleVODDownloadInput(VOD_METADATA_INPUT_ACQUISITION_FAILED);
        }

        /* Destroy session created in HTTPCLIENT_API_SendAsyncRequest(). */
        if (NULL != async_resp->http_session_hdl)
        {
            HTTP_API_SessionDestroy(async_resp->http_session_hdl);
        }

        VWSS_SAFE_FREE(async_resp);
        async_resp = NULL;
    }

    /* Destroy JSON items */
    SYSTEMUTIL_JSON_Item_Delete(json_root);
    VWSS_UTIL_TermSystemUtilJson(&sysutil_ctx);

    return;
}

static void FreeResponseBuffer(void)
{
    if(f_vod_http_response_buffer != NULL)
    {
        VWSS_SAFE_FREE(f_vod_http_response_buffer);
        f_vod_http_response_buffer = NULL;
        f_vod_http_response_buffer_len = 0;
    }

    return;
}

