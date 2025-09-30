/*******************************************************************************
 *  Copyright (c) CISCO Limited
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  CISCO Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ********************************************************************************
 *
 *  Project Name         : Rich Metadata
 *  Task/Module Name     : Rich Metadata
 *  File Name            : dp_mdm.c
 *  Author               :
 *  Originated           :
 *
 *  Description          : DP source file for PCDB rich metadata module
 *
 *******************************************************************************/
/* Std includes */
#include "type.h"

#ifdef FEATURE_RICH_METADATA
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <nds/xstd.h>
#include <semaphore.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "content_util.h"
#include "service_common.h"

#include "memcfg.h"

#include "system_common.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "appevent.h"
#include "applog.h"

#include "dp_api.h"
#include "db_client_api.h"
#include "dp_internal.h"
#include "dp_db_planner.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvrqueryutil.h"
#include "pkr_task.h"
#include "dp_event.h"
#include "dp_mdm.h"
#include "pvr_prepared_query.h"
#include "pvrquery.h"
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"

#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"

#include "dp_mdm_internal.h"
#include "rmd_mda_interface.h"
#include "rmd_mda_cmdc.h"

#ifdef IP_CMDC_LINEAR_OFFERS
#include "utilevent.h"
#include "lpsapi_util.h"
typedef struct _PPD_REQ_PARAMS
{
    DVB_EVENT_REF *event_ref;
    UBYTE *content_identifier;
    uint32_t offer_id;
    UBYTE *offer_payload;
    uint32_t offer_payload_length;
}PPD_REQ_PARAMS;

#define NUM_FILTERS_PPD_CONTENT_DETAIL 4
#define NUM_FILTERS_PPD_OFFER_DETAIL 5
#endif

#if (defined _DEBUG  || defined WIN32)
    #define  EPGE_DBG(params)    EPGE_METADATA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

//#define EPGE_DBG(params) printf("dp_mdm.c: DBG %s() %d ", __FUNCTION__, __LINE__); printf params; printf ("\n");
//#define EPGE_ERROR_DBG(params) printf("dp_mdm.c: ERR %s() %d ", __FUNCTION__, __LINE__); printf params; printf ("\n");

/* Global semaphores for lock & unlock */
static sem_t f_rmd_access_mutex = {{0}};

#define MDM_USER_TAG_MASK (0xFF)

/* Below handle is used for handling sync mdm requests */
#define DP_MDM_INVALID_SYNC_HANDLE (0)

#define MAX_SYNC_REQUEST_COUNT (0XFFFF)

#define IS_LOCATOR_TYPE_DVB_EVENT(loc_type)    ((loc_type == LOCATOR_TYPE_DVB_EVENT) \
                                                 || (loc_type == LOCATOR_TYPE_DVB_REF_EVENT) \
                                                 || (loc_type == LOCATOR_TYPE_DVB_TS_EVENT))

#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

/* Structure to map dp booking status to MDM record status */
typedef struct {
    DBP_BOOKING_STATUS         booking_status;
    DP_RMD_RECORD_STATUS       dp_mdm_record_status;
} DP_MDM_RECORD_STATUS_MAP;

/* Structure to map dp content status to MDM content status */
typedef struct {
    DBP_CONTENT_STATUS          content_status;
    DP_RMD_CONTENT_STATUS       dp_mdm_content_status;
} DP_MDM_CONTENT_STATUS_MAP;

/* Extern functions */
extern STATUS LPS_API_UTIL_GetLocatorFromCU(
                    _in_ UBYTE *        content_identifier,
                    _out_ LOCATOR *     loc);

/* Static variables */
static const DP_MDM_RECORD_STATUS_MAP f_dp_mdm_record_status_map[] = {
        {DBP_BOOKING_STATUS_BOOKED, DP_RMD_RECORD_STATUS_BOOKED},
        {DBP_BOOKING_STATUS_STARTING, DP_RMD_RECORD_STATUS_STARTING},
        {DBP_BOOKING_STATUS_IN_PROGRESS, DP_RMD_RECORD_STATUS_RECORDING},
        {DBP_BOOKING_STATUS_ENDING, DP_RMD_RECORD_STATUS_STOPPING},
        {DBP_BOOKING_STATUS_ENDED, DP_RMD_RECORD_STATUS_FINISHED},
        {DBP_BOOKING_STATUS_SUSPENDED, DP_RMD_RECORD_STATUS_SUSPENDED},
        {DBP_BOOKING_STATUS_ILLEGAL, DP_RMD_RECORD_STATUS_UNDEF}
};

static const DP_MDM_CONTENT_STATUS_MAP f_dp_mdm_content_status_map[] = {
        {DBP_CONTENT_STATUS_NO_CONTENT, DP_RMD_CONTENT_STATUS_NO_CONTENT},
        {DBP_CONTENT_STATUS_PARTIAL, DP_RMD_CONTENT_STATUS_PARTIAL},
        {DBP_CONTENT_STATUS_ALL, DP_RMD_CONTENT_STATUS_ALL},
        {DBP_CONTENT_STATUS_CORRUPTED, DP_RMD_CONTENT_STATUS_CORRUPTED}
};


/********************************* Local Macros *******************************/

/********************************* Local Structures ***************************/

/*************************** Static Data **************************************/

static DP_RMD_SESSION_INFO f_mdm_info = {0};

/* Function pointers registered for Metadata response call backs.*/
static MetadataResponseCallbackHandler f_notify_metadata_response[DP_RMD_MODULE_TAG_MAX];

/****************************Static Functions Declaration *********************/

void MdmResponseListenerClbk(_in_ DP_RMD_REQUEST_INFO_NODE  *request_node,
                             _in_ DP_RMD_RESULT_INFO_NODE   *result_node,
                             _in_ STATUS                    status
                            );

#ifdef IP_CMDC_LINEAR_OFFERS
void NewCMDCResponseCallback(CMDC_API_Notify_Response_t *response);

static DP_RMD_STATUS SendRequest(PPD_REQ_PARAMS ppd_req_params, ULONG *req_id, DP_RMD_RETRIEVAL_TYPE request_type, DP_RMD_METADATA_PROPERTIES *integer_property_array, USHORT integer_param_len);

static DP_RMD_STATUS retrievePPDMetadata(_in_ DP_RMD_Request_Handle request_handle,
    _in_ UBYTE request_status, _in_ DP_RMD_RETRIEVAL_TYPE request_type,
    _in_ DP_RMD_ERROR_RESPONSE *error_response, _in_ DP_RMD_Response_Handle rmd_response_handle,
    _in_ DP_RMD_Response_Handle object_handle, DP_RMD_METADATA_PROPERTIES property_type, PPD_REQ_PARAMS *ppd_req_params);

static DP_RMD_STATUS SendOfferPayloadRequest(PPD_REQ_PARAMS ppd_req_params, ULONG *req_id);
static void Destroy_PPD_ReqAndResponse(DP_RMD_Request_Handle request_handle, DP_RMD_Response_Handle response_handle);
#endif

/* Request Details */

static DP_RMD_STATUS createRequestNode(
                                _in_out_ DP_RMD_Request_Handle  *request_handle,
                                DP_RMD_REQUEST_INFO_NODE        **node);

static DP_RMD_REQUEST_INFO_NODE * getRequestInfoNode(
                                    _in_ DP_RMD_Request_Handle request_handle);

static DP_RMD_RESULT_INFO_NODE * getResultInfoNode(
                                    _in_ DP_RMD_Response_Handle response_handle);

static DP_RMD_STATUS destroyRequestNode(_in_ DP_RMD_Request_Handle request_handle);

/* Response Details */
static DP_RMD_STATUS createResultNode(
                        _in_ DP_RMD_Response_Handle *   response_handle,
                        DP_RMD_RESULT_INFO_NODE **      node);

static DP_RMD_STATUS selectAgentBasedOnContentIdentifier(
                        uint8_t *                   content_identifier,
                        DP_RMD_RETRIEVAL_SOURCE *   retrieval_source);

static DP_RMD_STATUS selectAgentBasedOnRetrievalType(
                        DP_RMD_RETRIEVAL_TYPE       retrieval_type,
                        DP_RMD_RETRIEVAL_SOURCE *   retrieval_source,
                        BOOLEAN *                   agents_conflict);

static DP_RMD_STATUS selectAgentBasedOnFilters(
                        USHORT                          num_of_filters,
                        DP_RMD_FILTER_CONFIG_PARAMS *   filter_params,
                        DP_RMD_RETRIEVAL_TYPE           retrieval_type,
                        DP_RMD_RETRIEVAL_SOURCE *       retrieval_source);

static DP_RMD_STATUS createMetaDataSet(
                        USHORT                          num_of_items,
                        DP_RMD_METADATA_PROPERTIES *    metadata_list,
                        DP_RMD_MetadataSet_Handle *     dataset_handle);

static DP_RMD_METADATA_INFO_NODE * getMetadataSetNode(
                                        _in_ DP_RMD_MetadataSet_Handle  metadataset_handle);

static DP_RMD_STATUS destroyMetadataSetNode(_in_ DP_RMD_MetadataSet_Handle handle);

static DP_RMD_STATUS retrieveMetadata(
                                 _in_ DP_RMD_RESULT_INFO_NODE * res_node,
                                 _in_ ULONG                     num_elements,
                                 _out_ DP_RMD_DATA *            p_data);

static DP_RMD_STATUS performRequestToAgent(DP_RMD_REQUEST_INFO_NODE * request_node);

static DP_RMD_STATUS copyPVRRequestParams(
                        _in_ ULONG                          num_of_filters,
                        _in_ DP_RMD_FILTER_CONFIG_PARAMS *  filter_params,
                        _in_out_ DP_RMD_PVR_REQUEST_INFO *  pvr_req_params);

static DP_RMD_STATUS getListSize(
                        _in_ DP_RMD_Response_Handle         response_handle,
                        _in_ DP_RMD_METADATA_PROPERTIES     property_type,
                        _in_out_ ULONG *                    list_size);

static ULONG generateUniqueMetadataHandle(void);

static DP_RMD_STATUS rmdRequestCacheInfo(
                            DP_MDM_CACHE_REQUEST_INFO * cache_request_info,
                            DP_RMD_Request_Handle *     request_handle);

static uint8_t * rmdCacheRequest_GetContentIdentifier(
                    DP_MDM_CACHE_REQUEST_INFO * cache_request_info);

static DP_RMD_STATUS getXTVLocatorFromDVBLocator(
                            LOCATOR *dvb_event_locator,
                            LOCATOR *xtv_locator);

static DP_RMD_STATUS getXTVLocatorFromIPLocator(
                            LOCATOR *ip_event_locator,
                            LOCATOR *xtv_locator);

static DP_RMD_STATUS rmdRetrieveCacheInfo(
                        DP_RMD_Request_Handle   request_handle,
                        uint32_t                start_index,
                        uint32_t                p_num_elements,
                        DP_RMD_DATA *           p_data);

static DP_RMD_STATUS setPlannerPropertyIDForMetadataProperty(
                        ULONG                   num_elements,
                        DP_RMD_DATA *           p_data,
                        ULONG *                 ppvr_res_content,
                        ULONG *                 property_count);

static DP_RMD_STATUS setMetadataPropertyfromPlannerProperty(
                        ULONG                   num_elements,
                        DP_RMD_DATA *           p_data,
                        ULONG *                 ppvr_res_content);

static void convertToDPMDMBookingDetails(
                        ULONG                   *ppvr_res_content,
                        ULONG                   *property_count,
                        DP_RMD_BOOKING_DETAILS  *booking_details);

static DP_RMD_RECORD_STATUS convertToDPMDMRecordStatus(ULONG rec_status);

static DP_RMD_CONTENT_STATUS convertToDPMDMContentStatus(ULONG content_status);

/***************************** EXTERNAL FUNCTIONS *******************************/

DP_RMD_STATUS ENGAPIMDMCreateMetadataSet(
                    _in_ DP_RMD_METADATA_PROPERTIES *   integer_property_array,
                    _in_ USHORT                         integer_param_len,
                    _in_ UBYTE **                       string_property_array,
                    _in_ USHORT                         string_property_len,
                    _out_ DP_RMD_MetadataSet_Handle *   dataset_handle)
{
    DP_RMD_STATUS return_status = DP_RMD_STATUS_NOT_OK;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if(((0U == string_property_len) && (0U == integer_param_len)) ||
       ((0U != integer_param_len) && (NULL == integer_property_array)) ||
       ((0U != string_property_len) && (NULL == string_property_array)) ||
       (NULL == dataset_handle)
      )
    {
        return_status = DP_RMD_STATUS_INVALID_PARAMETER;
        EPGE_ERROR_DBG(("Invalid parameters passed"));
    }
    else
    {
        return_status = createMetaDataSet(
                            integer_param_len,
                            integer_property_array,
                            dataset_handle);
        if(DP_RMD_STATUS_OK == return_status)
        {
            EPGE_DBG(("MetadataSet is created, dataset_handle = %ld",
                *dataset_handle));
        }
        else
        {
            EPGE_ERROR_DBG(("createMetaDataSet failed, status = 0x%08X",
                return_status));
        }
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


DP_RMD_STATUS ENGAPIMDMDestroyMetaDataSet(
                    _in_ DP_RMD_MetadataSet_Handle dataset_handle)
{
    DP_RMD_STATUS return_status = DP_RMD_STATUS_NOT_OK;

    EPGE_ENTRY_DBG((__FUNCTION__));

    EPGE_DBG(("ENGAPIMDMDestroyMetaDataSet: dataset_handle: %ld", dataset_handle));

    if (dataset_handle == DP_RMD_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("ENGAPIMDMDestroyMetaDataSet: Invalid handle passed."));
        return_status = DP_RMD_STATUS_INVALID_PARAMETER;
    }
    else
    {
        return_status = destroyMetadataSetNode(dataset_handle);

        EPGE_DBG(("ENGAPIMDMDestroyMetaDataSet: APIMdmDestroyMetaDataSet() returned"
            " status: 0x%08X", return_status));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


DP_RMD_STATUS ENGAPIMDMCreateRequest(
                    _in_out_ DP_RMD_Request_Handle * request_handle)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_REQUEST_INFO_NODE *  node = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if(NULL == request_handle)
    {
        return_status = DP_RMD_STATUS_INVALID_PARAMETER;
        EPGE_ERROR_DBG(("Invalid parameters passed"));
    }
    else
    {
        if(DP_RMD_STATUS_OK != (return_status = createRequestNode(
                                                    request_handle,
                                                    &node)))
        {
            EPGE_ERROR_DBG(("createRequestNode failed, status = 0x%08X",
                return_status));
        }
        else
        {
            EPGE_DBG(("RequestNode is created, request_handle = %ld",
                *request_handle));
        }
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


DP_RMD_STATUS ENGAPIMDMConfigureRequest(
                            _in_ DP_RMD_MODULE_TAG          module_tag,
                            _in_ DP_RMD_Request_Handle      request_handle,
                            _in_ DP_RMD_RETRIEVAL_TYPE      request_type,
                            _in_ DP_RMD_MetadataSet_Handle  dataset_handle)
{
    DP_RMD_STATUS                   return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_REQUEST_INFO_NODE *      request_node = NULL;
    DP_RMD_METADATA_INFO_NODE *     metadaset_node = NULL;
    DP_RMD_REQUEST_CONFIG_PARAMS *  config_req_params = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if((DP_RMD_INVALID_HANDLE == request_handle) ||
       (request_type < DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL) ||
       (request_type > DP_RMD_RETRIEVAL_TYPE_CATALOGUE_ID)
      )
    {
        return_status = DP_RMD_STATUS_INVALID_PARAMETER;

        EPGE_ERROR_DBG(("Invalid parameters passed"));
    }
    else if (NULL == (request_node = getRequestInfoNode(request_handle)))
    {
        return_status = DP_RMD_STATUS_NOT_OK;

        EPGE_ERROR_DBG(("getRequestInfoNode failed, request_handle = %ld",
            request_handle));
    }
    else
    {
        if (NULL != (metadaset_node = getMetadataSetNode(dataset_handle)))
        {
            config_req_params = &(request_node->config_params.config_details.request_params);
            config_req_params->retrieval_type = request_type;
            config_req_params->retrieval_source = DP_RMD_RETRIEVAL_SOURCE_UNDEF;
            config_req_params->metadata_node = metadaset_node;
            config_req_params->user_tag = module_tag;
            config_req_params->res_callback = (DP_MdmResponseListenerClbk)MdmResponseListenerClbk;
            return_status = DP_RMD_STATUS_OK;

            EPGE_DBG(("request_handle = %ld is configured for retrieval_type = %d, "
                      "dataset_handle = %ld",
                      request_handle, request_type, dataset_handle));
        }
        else
        {
            return_status = DP_RMD_STATUS_NOT_OK;

            EPGE_ERROR_DBG(("getMetadataSetNode() failed, request_handle = %ld",
                request_handle));
        }
    }

    EPGE_DBG(("ENGAPIMDMConfigureRequest: returned status: 0x%08X", return_status));
    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


DP_RMD_STATUS ENGAPIMDMPerformRequest(
                                _in_ DP_RMD_Request_Handle  request_handle,
                                _in_ DP_RMD_REQUEST_INFO    *request_info
                               )
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_RETRIEVAL_SOURCE     retrieval_source = DP_RMD_RETRIEVAL_SOURCE_UNDEF;
    DP_RMD_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    EPGE_DBG(("ENGAPIMDMPerformRequest: request_handle: %ld", request_handle));

    if((DP_RMD_INVALID_HANDLE != request_handle) &&
       (NULL != request_info))
    {
        if(NULL == (request_node = getRequestInfoNode(request_handle)))
        {
            return_status = DP_RMD_STATUS_NOT_OK;

            EPGE_ERROR_DBG(("getRequestInfoNode failed, request_handle = %ld",
                request_handle));
        }
        else
        {
            return_status = selectAgentBasedOnFilters(
                                    request_info->num_of_filters,
                                    request_info->filter_params,
                                    request_node->config_params.config_details.request_params.retrieval_type,
                                    &retrieval_source);
            if(DP_RMD_STATUS_OK == return_status)
            {
                request_node->num_of_filters    = request_info->num_of_filters;
                request_node->filter_params     = request_info->filter_params;
                request_node->retrieval_source  = retrieval_source;
                request_node->request_state     = DP_RMD_REQUEST_STATUS_IN_PROGRESS;

                return_status = performRequestToAgent(request_node);
                if(DP_RMD_STATUS_OK != return_status)
                {
                    /* assign it to initial state incase if perform request failed. */
                    request_node->request_state = DP_RMD_REQUEST_STATUS_INITIAL;

                    EPGE_ERROR_DBG(("performRequestToAgent failed handles request:%u response:%u",
                                                                        request_node->request_handle,
                                                                        request_node->response_handle));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("Unable to decide RMD agent, request_handle = %ld",
                    request_handle));
            }
        }
    }
    else
    {
        return_status = DP_RMD_STATUS_INVALID_PARAMETER;
        EPGE_ERROR_DBG(("Invalid parameters passed"));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


DP_RMD_STATUS ENGAPIMDMCancelRequest(
                        _in_ DP_RMD_Request_Handle request_handle)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS               rmd_int_status = DP_RMD_STATUS_OK;
    DP_RMD_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));
    EPGE_DBG(("ENGAPIMDMCancelRequest: request_handle: %ld", request_handle));

    if (request_handle == DP_RMD_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("ENGAPIMDMCancelRequest: Invalid parameters passed."));
        return_status = DP_RMD_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == (request_node = getRequestInfoNode(request_handle)))
    {
        return_status = DP_RMD_STATUS_NOT_OK;

        EPGE_ERROR_DBG(("ENGAPIMDMCancelRequest: getRequestInfoNode Failed status[%d]",
            return_status));
    }
    else if (DP_RMD_REQUEST_STATUS_IN_PROGRESS == request_node->request_state)
    {
        request_node->request_state = DP_RMD_REQUEST_STATUS_MARKED_AS_CANCEL;

        rmd_int_status = RMD_MDA_CancelMetadataRequest(
                                request_node->agent_request_handle,
                                request_node->retrieval_source);

        EPGE_DBG(("ENGAPIMDMCancelRequest: RMD_MDA_CancelMetadataRequest, status[%d]",
            rmd_int_status));

        /* Always notifying as success */
        return_status = DP_RMD_STATUS_OK;
    }
    else
    {
        return_status = DP_RMD_STATUS_NOT_OK;

        EPGE_ERROR_DBG(("ENGAPIMDMCancelRequest: cannot cancel, request_state[%d]",
                request_node->request_state));
    }
    EPGE_DBG(("ENGAPIMDMCancelRequest: returned status: 0x%08X", return_status));
    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}

DP_RMD_STATUS ENGAPIMDMDestroyRequest(
                            _in_ DP_RMD_Request_Handle request_handle)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_REQUEST_INFO_NODE *  request_node = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));
    EPGE_DBG(("ENGAPIMDMDestroyRequest: request_handle: %ld", request_handle));

    if (request_handle == DP_RMD_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("ENGAPIMDMDestroyRequest: Invalid parameters passed."));
        return_status = DP_RMD_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == (request_node = getRequestInfoNode(request_handle)))
    {
        return_status = DP_RMD_STATUS_NOT_OK;

        EPGE_ERROR_DBG(("ENGAPIMDMDestroyRequest: getRequestInfoNode Failed status[%d]",
            return_status));
    }
    else
    {
        return_status = DP_RMD_STATUS_OK;

        EPGE_DBG(("Destroy request request_handle:0x%X response_handle:0x%X retrieval_source:%u",
                        request_handle, request_node->response_handle, request_node->retrieval_source));

        /* if the request state is initial , then the perform request of corresponding agent was not done/failed.
           in this case, we should destroy the reqest node here */
        if(DP_RMD_REQUEST_STATUS_INITIAL == request_node->request_state)
        {
            EPGE_DBG(("Destroy request_handle:0x%", request_node->request_handle));
            destroyRequestNode(request_node->request_handle);
        }
        else
        {
            RMD_MDA_DestroyMetadataRequest(
                                    request_node->retrieval_source,
                                    request_node);

            request_node->request_state = DP_RMD_REQUEST_STATUS_MARKED_AS_DESTROY;
        }
    }

    EPGE_DBG(("ENGAPIMDMDestroyRequest: returned status: 0x%08X", return_status));
    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}

DP_RMD_STATUS ENGAPIMDMGetListSize( _in_ DP_RMD_Response_Handle     rmd_response_handle,
                                    _in_ DP_RMD_Response_Handle     object_handle,
                                    _in_ DP_RMD_METADATA_PROPERTIES property_type,
                                    _in_ DP_RMD_RETRIEVAL_TYPE      request_type,
                                    _in_out_ ULONG *                list_size)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_RESULT_INFO_NODE *   result_node = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));
    EPGE_DBG(("List Size object_handle:0x%X rmd_response_handle:0x%X property_type:%u request_type:%u ",
                                            object_handle, rmd_response_handle , property_type, request_type));

    if ((rmd_response_handle == DP_RMD_INVALID_HANDLE) ||
        (list_size == NULL) ||
        (request_type < DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL) ||
        (request_type > DP_RMD_RETRIEVAL_TYPE_CATALOGUE_ID))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMGetListSize: Invalid parameters passed."));

        return_status = DP_RMD_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == (result_node = getResultInfoNode(rmd_response_handle)))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMGetListSize: getResultInfoNode Failed status[%d]",
            return_status));
    }
    else if(DP_RMD_RETRIEVAL_SOURCE_CMDC == result_node->retrieval_source)
    {
        return_status = RMD_MDA_APIMdmGetNumDataSet(
                                            object_handle,
                                            request_type,
                                            property_type,
                                            (uint32_t*)list_size);
    }
    else
    {
        /* TODO: Due to PVR existing design constraints, we are not able to use object_handle
                 to get size to make it generic call */
        return_status = getListSize(rmd_response_handle, property_type, list_size);
    }

    EPGE_DBG(("rmd_response_handle = %ld, property_type = %d, request_type = %d, list_size = %ld",
        rmd_response_handle, property_type, request_type, *list_size));

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}

DP_RMD_STATUS ENGAPIMDMDestroyResponse(_in_ DP_RMD_Response_Handle response_handle)
{
    DP_RMD_STATUS                   return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_RESULT_INFO_NODE *       result_node = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    EPGE_DBG(("ENGAPIMDMDestroyResponse: response_handle: %ld", response_handle));

    if (response_handle == DP_RMD_INVALID_HANDLE)
    {
        return_status = DP_RMD_STATUS_INVALID_PARAMETER;

        EPGE_ERROR_DBG(("ENGAPIMDMDestroyResponse: Invalid parameters passed."));
    }
    else if (NULL != (result_node = getResultInfoNode(response_handle)))
    {
        RMD_MDA_DestroyResponse(
                        result_node->retrieval_source,
                        result_node->agent_response_handle);

        result_node->agent_response_handle = (DP_RMD_Object_Handle)NULL;

        return_status = destroyResultNode(result_node->mdm_response_handle);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIMDMDestroyResponse:Failed to get getResultInfoNode status[%d]",
                                                                                    return_status));
    }

    EPGE_DBG(("ENGAPIMDMDestroyResponse: returned status: 0x%08X", return_status));
    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}

DP_RMD_STATUS ENGAPIMDMGetDataSetHandles(
                    _in_ DP_RMD_Response_Handle rmd_response_handle,
                    _in_ DP_RMD_Object_Handle   object_handle,
                    _in_ ULONG requested_size,
                    _in_ ULONG property_type,
                    _in_ ULONG request_type,
                    _in_ ULONG start_index,
                    _in_out_ DP_RMD_Object_Handle *data_handle_array)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_RESULT_INFO_NODE *   result_node = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    EPGE_DBG(("object_handle = 0x%x, rmd_response_handle:0x%X property_type = %d, request_type = %d",
                                            object_handle, rmd_response_handle, property_type, request_type));

    if ((rmd_response_handle == DP_RMD_INVALID_HANDLE) ||
        (data_handle_array == NULL) ||
        (request_type < DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL) ||
        (request_type > DP_RMD_RETRIEVAL_TYPE_CATALOGUE_ID))
    {
        return_status = DP_RMD_STATUS_INVALID_PARAMETER;

        EPGE_ERROR_DBG(("ENGAPIMDMGetDataSetHandles: Invalid parameters passed."));
    }
    else
    {
        if (NULL == (result_node = getResultInfoNode(rmd_response_handle)))
        {
            EPGE_ERROR_DBG(("ENGAPIMDMGetListSize:Failed to get RES NODE status[%d]",
                return_status));
        }
        else if(DP_RMD_RETRIEVAL_SOURCE_CMDC == result_node->retrieval_source)
        {
            return_status = RMD_MDA_GetDataSetSubHandles(
                                                object_handle,
                                                request_type,
                                                property_type,start_index,
                                                (uint32_t *)&requested_size,
                                                data_handle_array);
        }
        else
        {
            data_handle_array[0] = rmd_response_handle;
            return_status = DP_RMD_STATUS_OK;
        }

        EPGE_DBG(("ENGAPIMDMGetDataSetHandles - property_type = %ld, requested_size = %ld, obj_hndl: %ld",
            property_type, requested_size, data_handle_array[0]));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}

DP_RMD_STATUS ENGAPIMDMRetrieveMetadata(
                        _in_ DP_RMD_Response_Handle     rmd_response_handle,
                        _in_ DP_RMD_Object_Handle*      object_handle,
                        _in_ ULONG                      start_index,
                        _in_ ULONG                      num_elements,
                        _in_out_ DP_RMD_DATA *          p_req_metadata)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_RESULT_INFO_NODE *   res_node   = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));
    EPGE_DBG(("ENGAPIMDMRetrieveMetadata::rmd_response_handle : 0x%X object_handle = %ld, start_index = %ld, num_elements = %ld",
        rmd_response_handle, *object_handle, start_index, num_elements));

    if ((rmd_response_handle == DP_RMD_INVALID_HANDLE) ||
        (p_req_metadata == NULL) ||
        (0 == num_elements))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMRetrieveMetadata: Invalid parameters passed."));
        return_status=  DP_RMD_STATUS_INVALID_PARAMETER;
    }
    else if(NULL != (res_node = getResultInfoNode(rmd_response_handle)))
    {
        if(DP_RMD_RETRIEVAL_SOURCE_CMDC == res_node->retrieval_source)
        {
            return_status = RMD_MDA_RetrieveMetaData(res_node->retrieval_source,
                                                        object_handle,
                                                        p_req_metadata,
                                                        start_index,
                                                        num_elements);
        }
        else
        {
            return_status = retrieveMetadata(res_node, num_elements, p_req_metadata);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIMDMRetrieveMetadata: GetResultInfoNode failed"));
    }

    EPGE_DBG(("ENGAPIMDMRetrieveMetadata: returned status: 0x%08X", return_status));

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


#ifdef FEATURE_DEBUG_DIAGNOSTICS
STATUS ENGAPIMDMGetDiagnosticInfo(
                    _in_ ULONG          feature_id,
                    _out_ UBYTE *       diaginfo_buffer,
                    _in_ USHORT         buffer_size)
{
    STATUS ret_status = DP_RMD_STATUS_NOT_SUPPORTED;
#if (defined FEATURE_METADATA_IMAGE_CACHING || defined FEATURE_CHANNEL_LOGO)
    API_MDM_STATUS mdm_status = API_MDM_STATUS_NOT_OK;

    if ((feature_id != 0) && (diaginfo_buffer != NULL))
    {
        mdm_status = APIDBG_MDM_GetDiagnosticsInfo(
                        API_MDM_ASSET_PROP_TYPE_ASSET_THUMBNAIL, diaginfo_buffer, buffer_size);
    }
    if(API_MDM_STATUS_OK == mdm_status)
    {
        ret_status = DP_RMD_STATUS_OK;
    }
    else
    {
        ret_status = DP_RMD_STATUS_NOT_OK;
    }
#endif
    return ret_status;

}
#endif


void ENGAPIMDMRegisterResponseListener(
                    _in_ DP_RMD_MODULE_TAG                  module_tag,
                    _in_ MetadataResponseCallbackHandler    handler)
{
    EPGE_ENTRY_DBG((__FUNCTION__));

    if (module_tag < DP_RMD_MODULE_TAG_MAX )
    {
        EPGE_DBG(("ENGAPIMDMRegisterResponseListener: registered handler %p",
            handler));
        f_notify_metadata_response[module_tag] = handler;
    }

    EPGE_EXIT_DBG((__FUNCTION__));
}


DP_RMD_STATUS ENGAPIMDMRequestCacheInfo(_out_ DP_RMD_Request_Handle *req_handle,
    _in_out_ DP_MDM_CACHE_REQUEST_INFO* req_info)
{
    DP_RMD_STATUS return_status = DP_RMD_STATUS_NOT_OK;

    EPGE_ENTRY_DBG((__FUNCTION__));

    EPGE_DBG(("ENGAPIMDMRequestCacheInfo: req_info: %p req_handle: %p",
        req_info, req_handle));

    if ((req_handle == NULL) || (req_info == NULL) || (req_info->num_filters == 0))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMRequestCacheInfo: Invalid parameters passed."));
        EPGE_EXIT_DBG((__FUNCTION__));
        return DP_RMD_STATUS_INVALID_PARAMETER;
    }

    *req_handle = DP_MDM_INVALID_SYNC_HANDLE;
    /* Indicate the maximum number that to be requested from MDM. */
    req_info->request_count = MAX_SYNC_REQUEST_COUNT;

    return_status = rmdRequestCacheInfo(req_info, req_handle);

    EPGE_DBG(("ENGAPIMDMRequestCacheInfo: APIrmdRequestCacheInfo() returned"
        " status: 0x%08X req_handle: %ld", return_status, *req_handle));

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


DP_RMD_STATUS ENGAPIMDMRetrieveCacheInfo(_in_ DP_RMD_Request_Handle req_handle,
        _in_ ULONG start_index, _in_out_ ULONG* num_of_data,
        _in_out_ DP_RMD_DATA *req_metadata)
{
    DP_RMD_STATUS return_status = DP_RMD_STATUS_NOT_OK;

    EPGE_ENTRY_DBG((__FUNCTION__));

    EPGE_DBG(("ENGAPIMDMRetrieveCacheInfo: req_handle: %ld start_index: %ld"
        " num_of_data: %p req_metadata: %p",
        req_handle, start_index, num_of_data, req_metadata));

    if ((req_handle == DP_MDM_INVALID_SYNC_HANDLE) || (req_metadata == NULL) ||
        (num_of_data == NULL) || (*num_of_data == 0))
    {
        EPGE_ERROR_DBG(("ENGAPIMDMRetrieveCacheInfo: Invalid parameters passed."));
        EPGE_EXIT_DBG((__FUNCTION__));
        return DP_RMD_STATUS_INVALID_PARAMETER;
    }

    return_status = rmdRetrieveCacheInfo(
                        req_handle,
                        start_index,
                        *num_of_data,
                        req_metadata);

    EPGE_DBG(("ENGAPIMDMRetrieveCacheInfo: APIMdmRetrieveMetaData() returned"
        " status: 0x%08X num_of_data: [%ld]", return_status, *num_of_data));

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


DP_RMD_STATUS ENGAPIMDMDestroyCacheRequest(_in_ DP_RMD_Request_Handle req_handle)
{
    DP_RMD_STATUS return_status = DP_RMD_STATUS_INVALID_PARAMETER;

    EPGE_ENTRY_DBG((__FUNCTION__));

    EPGE_DBG(("ENGAPIMDMDestroyCacheRequest: req_handle: %ld", req_handle));

    if (req_handle == DP_MDM_INVALID_SYNC_HANDLE)
    {
        EPGE_ERROR_DBG(("ENGAPIMDMDestroyCacheRequest: Invalid parameters passed."));
    }
    else
    {
        DP_Free((void *) req_handle);
        return_status = DP_RMD_STATUS_OK;
    }

    EPGE_DBG(("ENGAPIMDMDestroyCacheRequest: status: [%d]", return_status));

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


/*******************************************************************************
                  FUNCTIONS USED INTERNALLY IN APPENGINE MODULE
*******************************************************************************/
void DP_RMD_InitGlobals(void)
{
    int int_status = ERROR;

    EPGE_ENTRY_DBG((__FUNCTION__));

    memset(f_notify_metadata_response, 0x00, sizeof(f_notify_metadata_response));

    int_status = sem_init(&f_rmd_access_mutex,
                          0,    /* shared with other process? */
                          1     /* initial value */
                         );
    if(0 != int_status)
    {
        EPGE_ERROR_DBG(("sem_init failed, status = %d", int_status));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return;
}


void DP_RMD_Init(void)
{
    EPGE_ENTRY_DBG((__FUNCTION__));

    RMD_MDA_InitAgent();

    EPGE_EXIT_DBG((__FUNCTION__));
    return;
}


STATUS MDM_Handler(_in_ ULONG   event,
                   _in_ void    *payload
                  )
{
    AP_PL_METADATA_EVENT       *event_payload = (AP_PL_METADATA_EVENT *)payload;
    DP_RMD_REQUEST_INFO_NODE   *request_node = NULL;
    DP_RMD_RESULT_INFO_NODE    *response_node = NULL;
    DP_RMD_NOTIFY_RESPONSE     *rmd_notify_response = NULL;
    DP_RMD_MODULE_TAG           module_tag = DP_RMD_MODULE_TAG_NATIVE;
    STATUS                      return_status = NOT_OK;

    if(NULL != event_payload)
    {
        switch(event_payload->event)
        {
            case MDM_EV_REQUEST:
            {
                rmd_notify_response = &(event_payload->data.pl_md_resp);
                if( (NULL != rmd_notify_response) &&
                    (NULL != (response_node = getResultInfoNode(rmd_notify_response->user_tag))) )
                {
                    if(NULL != (request_node = getRequestInfoNode(response_node->request_handle)))
                    {
                        /* if application called for cancel or destroy request, then we should not give
                           callback to application. hence we are doing condition check by request state */
                        if ((request_node->request_state == DP_RMD_REQUEST_STATUS_MARKED_AS_DESTROY) ||
                            (request_node->request_state == DP_RMD_REQUEST_STATUS_MARKED_AS_CANCEL))
                        {
                            /* destroy the result node which was allocated during perform request */
                            destroyResultNode(request_node->response_handle);

                            /* destroy the response of agent */
                            RMD_MDA_DestroyResponse(
                                    request_node->retrieval_source,
                                    rmd_notify_response->response_handle);

                            EPGE_DBG(("RESPONSE FREED AND MARKED AS DESTROY rmd_request_handle:0x%X rmd_response_handle:0x%X",
                                request_node->request_handle, request_node->response_handle));

                            return_status = OK;
                        }
                        else
                        {
                            /* application wants callback from data provide. this is happy use case and lets give callback */
                            response_node->agent_response_handle = rmd_notify_response->response_handle;
                            module_tag = request_node->config_params.config_details.request_params.user_tag & MDM_USER_TAG_MASK;
                            EPGE_DBG(("MDM_Handler: module_tag = [%u] ", module_tag));

                            if(NULL != f_notify_metadata_response[module_tag])
                            {
                                if (request_node->retrieval_source == DP_RMD_RETRIEVAL_SOURCE_PPS)
                                {
                                    /* Attaching RMD PPSC Agent Response buffer with the result node */
                                    response_node->data = (void *)rmd_notify_response->response_handle;
                                }

                                EPGE_DBG(("MDM_Handler: request_handle: %ld status: %d request_type: %d object_handle: %ld",
                                          rmd_notify_response->request_handle, rmd_notify_response->status,
                                          request_node->config_params.config_details.request_params.retrieval_type,
                                          response_node->agent_response_handle));

                                request_node->request_state = DP_RMD_REQUEST_STATUS_RESPONSE_NOTIFIED;

                                /*
                                 * Notification send to listeners(NotifyJava_MetadataRequestStatus).
                                 */
                                f_notify_metadata_response[module_tag](request_node->request_handle,
                                                                       rmd_notify_response->status,
                                                                       request_node->config_params.config_details.request_params.retrieval_type,
                                                                       rmd_notify_response->error_response,
                                                                       response_node->mdm_response_handle,
                                                                       response_node->agent_response_handle);

                                /* Free error_response */
                                if (NULL != rmd_notify_response->error_response)
                                {
                                    DP_Free((void *) rmd_notify_response->error_response);
                                    rmd_notify_response->error_response = NULL;
                                }

                                return_status = OK;
                            }
                        }
                    }
                    else
                    {
                        /* application already called destroy request which means they dont want result.
                           in this case, we should destroy the result node as well as agent response */

                        /* Destroy the Response of agent if */
                        RMD_MDA_DestroyResponse(
                                response_node->retrieval_source,
                                rmd_notify_response->response_handle);

                        /* Destroy the response handle as it is of no use now. */
                        destroyResultNode(response_node->mdm_response_handle);

                        EPGE_DBG(("RESPONSE FREED AND ALREADY DESTROY CALLED rmd_request_handle:0x%X rmd_response_handle:0x%X",
                            rmd_notify_response->request_handle, rmd_notify_response->response_handle));
                    }
                }
                else
                {
                    /* application already called destroy request and response node is deleted
                       as part of destroy request. Henceforth, we are not able to get response node here
                       and we are freeing the response handle of agent( like CMDC ..) */

                    EPGE_DBG(("node is destroyed and freeing the agent response"));

                    /* Destroy the Response of agent if */
                    RMD_MDA_DestroyResponse(
                            rmd_notify_response->retrieval_source,
                            rmd_notify_response->response_handle);
                }
            }
            break;

            case MDM_EV_DESTROYED:
            {
                rmd_notify_response = &(event_payload->data.pl_md_resp);
                if(NULL != rmd_notify_response)
                {
                    /* destroying the rmd request node alone */
                    destroyRequestNode(rmd_notify_response->request_handle);

                    EPGE_DBG(("DESTROY CALLED AND REQUEST FREED HERE rmd_response_handle:0x%X",
                              rmd_notify_response->request_handle));
                }
            }
            break;

            default:
            {
                EPGE_DBG(("MDM_Handler: Unknown MDM Event."));
                break;
            }
        }
    }

    return return_status;
}


/********************** Static methods. *************************************/
/* This is a callback function, registered with MDM for notifying the asynchronous
   activities. Engine will self post the response to the AppTask and no other
   operation will be performed here. */
void MdmResponseListenerClbk(_in_ DP_RMD_REQUEST_INFO_NODE  *request_node,
                             _in_ DP_RMD_RESULT_INFO_NODE   *result_node,
                             _in_ STATUS                    status
                            )
{
    AP_PL_METADATA_EVENT    md_event = {0};

    if((NULL != result_node) &&
       (NULL != request_node)
      )
    {
        EPGE_DBG(("RMD response received for request_handle = %ld, mdm_response_handle = %ld, "
            "status = 0x%08X, total = %ld",
            request_node->request_handle, result_node->mdm_response_handle,
            status, result_node->num_of_rows));

        md_event.event = MDM_EV_REQUEST;
        md_event.data.pl_md_resp.response_handle = 0U;
        md_event.data.pl_md_resp.request_handle = request_node->request_handle;
        md_event.data.pl_md_resp.total = result_node->num_of_rows;
        md_event.data.pl_md_resp.status = status;
        md_event.data.pl_md_resp.error_response = NULL;
        md_event.data.pl_md_resp.user_tag = request_node->response_handle;
        md_event.data.pl_md_resp.retrieval_source = DP_RMD_RETRIEVAL_SOURCE_LOCAL_PVR;

        status = APISendSelfEvent(AP_EV_MISC_RICH_METADATA_EVENT,
                                  &md_event,
                                  sizeof(AP_PL_METADATA_EVENT)
                                 );

        EPGE_DBG(("MdmResponseListenerClbk: APISendSelfEvent() returned: 0x%08X", status));
    }
    else
    {
        EPGE_ERROR_DBG(("MdmResponseListenerClbk: response NULL !"));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return;
}


/* Generic function to add node, this also takes care of synchronization. */
DP_RMD_STATUS RMD_Util_AddNodeToList(
                    DP_RMD_GENERIC_NODE **  list_head,
                    DP_RMD_GENERIC_NODE *   node )
{
    int             sem_status;
    DP_RMD_STATUS   return_status = DP_RMD_STATUS_NOT_OK;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if( (NULL == list_head) || (NULL == node) )
    {
        return_status = DP_RMD_STATUS_NOT_OK;

        EPGE_ERROR_DBG(("One of the input parameter is NULL node_head : %p, new_node: %p",
            list_head, node));
    }
    else if (0 != (sem_status = sem_wait(&f_rmd_access_mutex)))
    {
        return_status = DP_RMD_STATUS_NOT_OK;

        EPGE_ERROR_DBG(("sem_wait failed on f_rmd_access_mutex, status = %d",
            sem_status));
    }
    else
    {
        /*
        * If Head of the Node is NULL, add the node at the the Head of Node
        * Or add the node before Head
        */
        if(NULL == *list_head)
        {
            *list_head = node;
        }
        else
        {
            node->next = *list_head;
            *list_head = node;
        }

        return_status = DP_RMD_STATUS_OK;

        sem_post(&f_rmd_access_mutex);
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}

/* Generic function to remove node, this also takes care of synchronization. */
DP_RMD_STATUS RMD_Util_RemoveNodeFromList(
                    DP_RMD_GENERIC_NODE **  list_head,
                    DP_RMD_GENERIC_NODE *   node )
{
    int                     sem_status;
    DP_RMD_STATUS           return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_GENERIC_NODE *   temp_node_prev = NULL;
    DP_RMD_GENERIC_NODE *   temp_node_curr = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if( (NULL == list_head) || (NULL == node) )
    {
        return_status = DP_RMD_STATUS_NOT_OK;

        EPGE_ERROR_DBG(("One of the input parameter is NULL node_head : %p, new_node: %p",
            list_head, node));
    }
    else if (0 != (sem_status = sem_wait(&f_rmd_access_mutex)))
    {
        return_status = DP_RMD_STATUS_NOT_OK;

        EPGE_ERROR_DBG(("sem_wait failed on f_rmd_access_mutex, status = %d",
            sem_status));
    }
    else
    {
        temp_node_curr = *list_head;

        while (NULL != temp_node_curr)
        {
            if (node == temp_node_curr)
            {
                if(temp_node_curr == *list_head)
                {
                    *list_head = temp_node_curr->next;
                }
                else
                {
                    temp_node_prev->next = temp_node_curr->next;
                }

                /* Free the Node */
                (void)DP_Free((void *)temp_node_curr);
                temp_node_curr = NULL;

                return_status = DP_RMD_STATUS_OK;
                break;
            }
            else
            {
                temp_node_prev = temp_node_curr;
                temp_node_curr = temp_node_curr->next;
            }
        }

#ifdef MDM_TEST_CODE
        temp_node_curr = *list_head;

        while(NULL != temp_node_curr)
        {
            PVR_LOG_INFO1(("@@@@@@@@@\nREMOVE TEST NODE : 0x%08X\n@@@@@@\n", temp_node_curr));
            temp_node_curr = temp_node_curr->next;
        }
#endif

        sem_post(&f_rmd_access_mutex);
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


/* Below functions are added  to get the PPD offer for linear events. */
#ifdef IP_CMDC_LINEAR_OFFERS
static void getCurrency(USHORT currencyCode, UBYTE *curr)
{
    UBYTE cur_arr[4][3] = {{"sek"}, {"dkk"}, {"nok"}, {"eur"}};
    switch(currencyCode){
        case 1:
            memcpy(curr, cur_arr[0], 3);
            break;
        case 2:
            memcpy(curr, cur_arr[1], 3);
            break;
        case 3:
            memcpy(curr, cur_arr[2], 3);
            break;
        case 4:
            memcpy(curr, cur_arr[3], 3);
            break;
        }
    EPGE_DBG(("getCurrency(): currency = %s", curr));
}

/*******************************************************************************
 *  Function Name : SendOfferPayloadRequest
 *  Description   : Requests RMD for offerID
 *
 *  Parameters    : [In] PPD_REQ_PARAMS req_params
                    [Out] ULONG *req_id        unique id generated for each rmd request
 *
 *  Returns       : Status
 ******************************************************************************/
static DP_RMD_STATUS SendOfferPayloadRequest(PPD_REQ_PARAMS ppd_req_params, ULONG *req_id)
{
        DP_RMD_STATUS return_status = DP_RMD_STATUS_NOT_OK;
        USHORT integer_param_len = 1;

        DP_RMD_METADATA_PROPERTIES integer_property_array[1] = {DP_RMD_METADATA_LINEAR_OFFER_FECM};

        DP_RMD_RETRIEVAL_TYPE request_type = DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER;

        /* Make sure that ppd_req_params.event_ref is set to NULL to update the content identifier from ppd_req_params.content_identifier in filter params. */
        ppd_req_params.event_ref = NULL;

        EPGE_DBG(("SendOfferPayloadRequest(): ppd_req_params.content_identifier = %s, ppd_req_params.offer_id = %d. Sending RMD query to get Offer payload.", ppd_req_params.content_identifier, ppd_req_params.offer_id));

        return_status = SendRequest(ppd_req_params, req_id, request_type, integer_property_array, integer_param_len);
        EPGE_DBG(("Offer payload Request sent. *req_id = %lu", *req_id));

        return return_status;
}

static DP_RMD_STATUS retrieveOfferPayload(_in_ DP_RMD_Request_Handle request_handle,
    _in_ UBYTE request_status, _in_ DP_RMD_RETRIEVAL_TYPE request_type,
    _in_ DP_RMD_ERROR_RESPONSE *error_response, _in_ DP_RMD_Response_Handle rmd_response_handle,
    _in_ DP_RMD_Response_Handle object_handle, PPD_REQ_PARAMS *ppd_req_params)
{
        DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;

        /* First retrieve offer ID */
        DP_RMD_METADATA_PROPERTIES property_type = DP_RMD_METADATA_LINEAR_OFFER_FECM;

        EPGE_DBG(("Entered retrieveOfferPayload()"));
        return_status = retrievePPDMetadata(request_handle, request_status, request_type, error_response, rmd_response_handle, object_handle, property_type, ppd_req_params);
        EPGE_DBG(("retrieveOfferPayload(): After retrieving offer payload : ppd_req_params->offer_payload = %s", ppd_req_params->offer_payload));

        return return_status;
}

static DP_RMD_STATUS retrieveOfferIdAndContentIdentifier(_in_ DP_RMD_Request_Handle request_handle,
    _in_ UBYTE request_status, _in_ DP_RMD_RETRIEVAL_TYPE request_type,
    _in_ DP_RMD_ERROR_RESPONSE *error_response, _in_ DP_RMD_Response_Handle rmd_response_handle,
    _in_ DP_RMD_Response_Handle object_handle, PPD_REQ_PARAMS *ppd_req_params)
{
        DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;

        /* First retrieve offer ID */
        DP_RMD_METADATA_PROPERTIES property_type = DP_RMD_METADATA_OFFER_ID_LIST;

        EPGE_DBG(("Entered retrieveOfferIdAndContentIdentifier()"));
        return_status = retrievePPDMetadata(request_handle, request_status, request_type, error_response, rmd_response_handle, object_handle, property_type, ppd_req_params);
        EPGE_DBG(("retrieveOfferIdAndContentIdentifier(): After retrieving offer_id : ppd_req_params->offer_id = %u", ppd_req_params->offer_id));

        if(((ppd_req_params->offer_id != 0) && DP_RMD_STATUS_OK == return_status))
        {
            /* offer ID is retrieved successfully. Now retrieve content identifier */
            property_type = DP_RMD_METADATA_BASE_CONTENT_DATA;
            return_status = retrievePPDMetadata(request_handle, request_status, request_type, error_response, rmd_response_handle, object_handle, property_type, ppd_req_params);
        }

        return return_status;
}

static DP_RMD_STATUS retrievePPDMetadata(_in_ DP_RMD_Request_Handle request_handle,
    _in_ UBYTE request_status, _in_ DP_RMD_RETRIEVAL_TYPE request_type,
    _in_ DP_RMD_ERROR_RESPONSE *error_response, _in_ DP_RMD_Response_Handle rmd_response_handle,
    _in_ DP_RMD_Response_Handle object_handle, DP_RMD_METADATA_PROPERTIES property_type, PPD_REQ_PARAMS *ppd_req_params)
{
        DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
        DP_RMD_RESULT_INFO_NODE *   result_node = NULL;
        ULONG list_size = 0;
        DP_RMD_Object_Handle *data_handle_array = NULL;

        DP_RMD_DATA req_metadata = {0, };

        EPGE_DBG(("Entered: retrievePPDMetadata()"));

        if (NULL == (result_node = getResultInfoNode(rmd_response_handle)))
        {
            EPGE_ERROR_DBG(("retrievePPDMetadata(): getResultInfoNode Failed status[%d]", return_status));
        }
        else if(DP_RMD_RETRIEVAL_SOURCE_CMDC == result_node->retrieval_source)
        {
            return_status = RMD_MDA_APIMdmGetNumDataSet(
                                            object_handle,
                                            request_type,
                                            property_type,
                                            (uint32_t*)&list_size);

            EPGE_DBG(("retrievePPDMetadata(): rmd_response_handle = %ld, property_type = %d, request_type = %d, list_size = %ld",
                    rmd_response_handle, property_type, request_type, list_size));

            data_handle_array = (DP_RMD_Object_Handle *)DP_Malloc(sizeof(DP_RMD_Object_Handle) * list_size);
            if (data_handle_array != NULL)
            {
                memset(data_handle_array, 0, (sizeof(DP_RMD_Object_Handle) * list_size));
                /* Get Object handles from DP for the given response handle. */
                return_status = RMD_MDA_GetDataSetSubHandles(
                                                object_handle,
                                                request_type,
                                                property_type, 0/*start_index*/,
                                                (uint32_t *)&list_size,
                                                data_handle_array);

                EPGE_DBG(("retrievePPDMetadata(): After RMD_MDA_GetDataSetSubHandles(): - property_type = %d, requested_size = %ld, obj_hndl: %ld",
                                                property_type, list_size, data_handle_array[0]));

                /* retrieve metadata*/
                req_metadata.metadata_property_type = property_type;
                EPGE_DBG(("retrievePPDMetadata(): Going to retrieve content identifier/offer ID/offer payload >>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>>"));
                return_status = RMD_MDA_RetrieveMetaData(result_node->retrieval_source,
                                                        data_handle_array,
                                                        &req_metadata,
                                                        0/*start_index*/,
                                                        1/*This is not list size. It should be the num of items..list_size*/);

                 switch (req_metadata.metadata_property_type)
                 {
                     uint32_t str_len;
                     case DP_RMD_METADATA_BASE_CONTENT_DATA:
                         EPGE_DBG(("================ Received DP_RMD_METADATA_BASE_CONTENT_DATA ==============="));
                         if(NULL != req_metadata.request_data_ptr.base_content_data.content_identifier)
                         {
                             if(NULL != ppd_req_params)
                             {
                                 str_len = strlen((const char *) req_metadata.request_data_ptr.base_content_data.content_identifier);
                                 EPGE_DBG(("retrievePPDMetadata(): Retrieved content identifier = %s, length = %d", req_metadata.request_data_ptr.base_content_data.content_identifier, str_len));
                                 ppd_req_params->content_identifier = (UBYTE*)DP_Malloc(str_len * sizeof(UBYTE));
                                 if(NULL != ppd_req_params->content_identifier)
                                 {
                                     memcpy(ppd_req_params->content_identifier, req_metadata.request_data_ptr.base_content_data.content_identifier, str_len);
                                 }
                             }
                         }
                     break;

                     case DP_RMD_METADATA_OFFER_ID_LIST:
                         EPGE_DBG(("================ Received DP_RMD_METADATA_OFFER_ID_LIST ==============="));
                         EPGE_DBG(("retrievePPDMetadata(): req_metadata.request_data_ptr.offer.offer_id - %u", req_metadata.request_data_ptr.offer.offer_id));
                         if(NULL != ppd_req_params)
                         {
                             ppd_req_params->offer_id = req_metadata.request_data_ptr.offer.offer_id;
                         }
                     break;

                     case DP_RMD_METADATA_LINEAR_OFFER_FECM:
                         EPGE_DBG(("================ Received DP_RMD_METADATA_LINEAR_OFFER_FECM ==============="));
                         if(NULL != req_metadata.request_data_ptr.p_extended_content_data)
                         {
                             if(NULL != ppd_req_params)
                             {
                                 ppd_req_params->offer_payload_length = strlen((const char *) req_metadata.request_data_ptr.p_extended_content_data);
                                 EPGE_DBG(("retrievePPDMetadata(): Length of DP_RMD_METADATA_LINEAR_OFFER_FECM = %u", ppd_req_params->offer_payload_length));

                                 ppd_req_params->offer_payload = (UBYTE *)DP_Malloc((ppd_req_params->offer_payload_length) * sizeof(UBYTE));
                                 if(NULL != ppd_req_params->offer_payload)
                                 {
                                     memcpy(ppd_req_params->offer_payload, req_metadata.request_data_ptr.p_extended_content_data, ppd_req_params->offer_payload_length);
                                     EPGE_DBG(("retrievePPDMetadata(): Base64 encoded fecm received from CMDC = %s", ppd_req_params->offer_payload));
                                 }
                             }

                             DP_Free(req_metadata.request_data_ptr.p_extended_content_data);
                             req_metadata.request_data_ptr.p_extended_content_data = NULL;
                         }
                         else
                         {
                              EPGE_ERROR_DBG(("retrievePPDMetadata(): req_metadata.request_data_ptr.p_extended_content_data is NULL. Cannot retrieve offer payload!!!"));
                         }
                     break;


                     default:
                         EPGE_DBG(("retrievePPDMetadata(): Default case!!!"));
                     break;
                 }

                 DP_Free(data_handle_array);
                 data_handle_array = NULL;
             }
        }
        return return_status;
}

USHORT DP_RMD_Is_Valid_Response(void *payload, ULONG current_req_id)
{
    USHORT is_valid_response = 0;
    AP_PL_METADATA_EVENT *event_payload = (AP_PL_METADATA_EVENT *)payload;
    DP_RMD_NOTIFY_RESPONSE     *rmd_notify_response = NULL;
    DP_RMD_RESULT_INFO_NODE    *response_node = NULL;

    if (NULL != event_payload)
    {
        rmd_notify_response = &(event_payload->data.pl_md_resp);
        if( (NULL != rmd_notify_response) &&
                    (NULL != (response_node = getResultInfoNode(rmd_notify_response->user_tag))) )
        {
            EPGE_DBG(("Is_valid_Response():rmd_notify_response->user_tag = %lu, response_node->request_handle = %lu", rmd_notify_response->user_tag, response_node->request_handle));
            if(current_req_id == response_node->request_handle)
            {
                is_valid_response = 1;
                EPGE_DBG(("Is_valid_Response(): Response is valid. current_req_id = %lu, response_node->request_handle = %lu", current_req_id, response_node->request_handle));
            }
        }
    }
    return is_valid_response;
}

void DP_RMD_Destroy_ReqAndResponse(void *payload)
{
    AP_PL_METADATA_EVENT *event_payload = (AP_PL_METADATA_EVENT *)payload;
    DP_RMD_NOTIFY_RESPONSE     *rmd_notify_response = NULL;
    DP_RMD_RESULT_INFO_NODE    *response_node = NULL;
    DP_RMD_Response_Handle response_handle = DP_RMD_INVALID_HANDLE;
    DP_RMD_Request_Handle request_handle = DP_RMD_INVALID_HANDLE;

    EPGE_DBG(("Entered DP_RMD_Destroy_ReqAndResponse()"));
    if (NULL != event_payload)
    {
        rmd_notify_response = &(event_payload->data.pl_md_resp);
        if( (NULL != rmd_notify_response) &&
                    (NULL != (response_node = getResultInfoNode(rmd_notify_response->user_tag))) )
        {
            response_handle = rmd_notify_response->user_tag;
            request_handle = response_node->request_handle;
            Destroy_PPD_ReqAndResponse(request_handle, response_handle);
        }
        else
        {
            EPGE_ERROR_DBG(("DP_RMD_Destroy_ReqAndResponse(): rmd_notify_response OR response_node is NULL. Cannot delete request and response nodes."));
        }
    }
    else
    {
         EPGE_ERROR_DBG(("DP_RMD_Destroy_ReqAndResponse(): event payload is NULL. Cannot delete request and response nodes."));
    }
}


static void Destroy_PPD_ReqAndResponse(DP_RMD_Request_Handle request_handle, DP_RMD_Response_Handle response_handle)
{
        DP_RMD_RESULT_INFO_NODE    *response_node = NULL;
        DP_RMD_REQUEST_INFO_NODE   *request_node = NULL;
        DP_RMD_MetadataSet_Handle dataset_handle = DP_RMD_INVALID_HANDLE; 
        DP_RMD_REQUEST_CONFIG_PARAMS *config_req_params = NULL;

        EPGE_DBG(("Entered Destroy_PPD_ReqAndResponse()"));
        if (request_handle != DP_RMD_INVALID_HANDLE)
        {

            if(NULL != (request_node = getRequestInfoNode(request_handle)))
            {
                EPGE_DBG(("Destroy request request_handle:%lu response_handle:%lu retrieval_source:%u",
                                  request_handle, request_node->response_handle, request_node->retrieval_source));

                config_req_params = &(request_node->config_params.config_details.request_params);
                if((config_req_params != NULL)&&(config_req_params->metadata_node!=NULL))
                {
                    EPGE_DBG(("Destroy_PPD_ReqAndResponse(): METAHANDLE to be release:%ld", config_req_params->metadata_node->metadata_handle));
                    dataset_handle = config_req_params->metadata_node->metadata_handle;
                }

                /* if the request state is initial , then the perform request of corresponding agent was not done/failed.
                   in this case, we should destroy the reqest node here */
                if(DP_RMD_REQUEST_STATUS_INITIAL == request_node->request_state)
                {
                    EPGE_DBG(("Destroy request_handle:%lu", request_node->request_handle));
                    destroyRequestNode(request_node->request_handle);
                }
                else
                {
                    /* In below case, destroyRequestNode() will be happening from MDM_Handler() */
                    RMD_MDA_DestroyMetadataRequest(
                                    request_node->retrieval_source,
                                    request_node);

                    request_node->request_state = DP_RMD_REQUEST_STATUS_MARKED_AS_DESTROY;
                    EPGE_DBG(("Destroy_PPD_ReqAndResponse(): Done RMD_MDA_DestroyMetadataRequest() for request_handle = %lu", request_handle));
                }
            }
            else
            {
                EPGE_ERROR_DBG(("Destroy_PPD_ReqAndResponse: getRequestInfoNode Failed. Cannot destroy request node!!!"));
            }
        }
        else
        {
             EPGE_ERROR_DBG(("Destroy_PPD_ReqAndResponse(): request_handle is ivvalid. Cannot delete request node."));
        }

        if (response_handle != DP_RMD_INVALID_HANDLE)
        {
            /* Destroy the response */
            if(NULL != (response_node = getResultInfoNode(response_handle)))
            {
                /* Destroy the Response of agent if */
                RMD_MDA_DestroyResponse(
                                response_node->retrieval_source,
                                response_node->agent_response_handle);

                response_node->agent_response_handle = (DP_RMD_Object_Handle)NULL;

                /* Destroy the response handle as it is of no use now. */
                destroyResultNode(response_node->mdm_response_handle);

                EPGE_DBG(("RESPONSE FREED. request_handle:%lu response_handle:%lu",
                            request_handle, response_handle));
             }
             else
             {
                  EPGE_ERROR_DBG(("Destroy_PPD_ReqAndResponse(): Response node is NULL. Cannot delete."));
             }
        }
        else
        {
            EPGE_ERROR_DBG(("Destroy_PPD_ReqAndResponse(): response_handle is ivvalid. Cannot delete response node."));
        }

       EPGE_DBG(("Destroy_PPD_ReqAndResponse(): MetadataSethandle to be deleted = %ld\n", dataset_handle));
       if (dataset_handle != DP_RMD_INVALID_HANDLE)
       {
           destroyMetadataSetNode(dataset_handle);
           dataset_handle = DP_RMD_INVALID_HANDLE;
       }
}

void DP_RMD_Handle_PPD_MetadataResponse(void *payload, ULONG current_req_id,  ULONG *req_id)
{
   AP_PL_METADATA_EVENT *event_payload = (AP_PL_METADATA_EVENT *)payload;
   DP_RMD_RETRIEVAL_TYPE request_type = 0;

   DP_RMD_REQUEST_INFO_NODE   *request_node = NULL;
   DP_RMD_RESULT_INFO_NODE    *response_node = NULL;
   DP_RMD_NOTIFY_RESPONSE     *rmd_notify_response = NULL;
   DP_RMD_MODULE_TAG           module_tag = DP_RMD_MODULE_TAG_NATIVE;
   DP_RMD_STATUS return_status = DP_RMD_STATUS_NOT_OK;

   if(NULL != event_payload)
   {
       rmd_notify_response = &(event_payload->data.pl_md_resp);
       if( (NULL != rmd_notify_response) &&
                    (NULL != (response_node = getResultInfoNode(rmd_notify_response->user_tag))) )
       {
           if(NULL != (request_node = getRequestInfoNode(response_node->request_handle)))
           {
               /* if cancel or destroy request is already called, then we should not proceed to further CMDC calls or queries. */
               if ((request_node->request_state == DP_RMD_REQUEST_STATUS_MARKED_AS_DESTROY) ||
                            (request_node->request_state == DP_RMD_REQUEST_STATUS_MARKED_AS_CANCEL))
               {
                   /* destroy the result node which was allocated during perform request */
                   destroyResultNode(request_node->response_handle);
                   /* destroy the response of agent */
                   RMD_MDA_DestroyResponse(request_node->retrieval_source,
                                    rmd_notify_response->response_handle);

                   EPGE_DBG(("DP_RMD_Handle_PPD_MetadataResponse(): RESPONSE FREED AND MARKED AS DESTROY rmd_request_handle:%lu rmd_response_handle:%lu",
                                request_node->request_handle, request_node->response_handle));

                   return_status = DP_RMD_STATUS_OK;
               }
               else
               {
                   /* No cancel/destroy request called so far. So casm is still interested in getting the offer payload.
                      We need to proceed to retrive offer Id list or fire next cmdc query to get offer payload. */
                   response_node->agent_response_handle = rmd_notify_response->response_handle;
                   module_tag = request_node->config_params.config_details.request_params.user_tag & MDM_USER_TAG_MASK;
                   EPGE_DBG(("DP_RMD_Handle_PPD_MetadataResponse(): module_tag = [%u] ", module_tag));
                   request_type = request_node->config_params.config_details.request_params.retrieval_type;

                   if(request_type == DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL /*2*/)
                   {
                       PPD_REQ_PARAMS ppd_params = {0};

                       return_status = retrieveOfferIdAndContentIdentifier(request_node->request_handle,
                                                                       rmd_notify_response->status,
                                                                       request_node->config_params.config_details.request_params.retrieval_type,
                                                                       rmd_notify_response->error_response,
                                                                       response_node->mdm_response_handle,
                                                                       response_node->agent_response_handle, &ppd_params);
                       request_node->request_state = DP_RMD_REQUEST_STATUS_RESPONSE_NOTIFIED;

                       /* Free error_response : TODO: Is this required */
                       if (NULL != rmd_notify_response->error_response)
                       {
                            DP_Free((void *) rmd_notify_response->error_response);
                            rmd_notify_response->error_response = NULL;
                       }

                       /* free/delete the request and response nodes */
                       Destroy_PPD_ReqAndResponse(response_node->request_handle, rmd_notify_response->user_tag);

                       if((return_status == DP_RMD_STATUS_OK) && (ppd_params.offer_id != 0) && (ppd_params.content_identifier != NULL))
                       {
                           SendOfferPayloadRequest(ppd_params, req_id);
                       }
                       /* free the memory for content_identifier after sending the offer payload request */
                       if(NULL != ppd_params.content_identifier)
                       {
                           DP_Free(ppd_params.content_identifier);
                           ppd_params.content_identifier = NULL;
                       }
                   }
                   else if(request_type == DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER /* 4*/)
                   {
                       PPD_REQ_PARAMS ppd_params = {0};

                       /* extract offer payload and set it to casm through utiltask */
                        return_status = retrieveOfferPayload(request_node->request_handle,
                                                                       rmd_notify_response->status,
                                                                       request_node->config_params.config_details.request_params.retrieval_type,
                                                                       rmd_notify_response->error_response,
                                                                       response_node->mdm_response_handle,
                                                                       response_node->agent_response_handle, &ppd_params);

                       EPGE_DBG(("DP_RMD_Handle_PPD_MetadataResponse(): After retrieveOfferPayload() offerpayload = %s", ppd_params.offer_payload));

                       if(NULL != ppd_params.offer_payload)
                       {
                           EPGE_DBG(("DP_RMD_Handle_PPD_MetadataResponse(): ppd_params.offer_payload_length = %u", ppd_params.offer_payload_length));

                           /* Pass this offer payload to utiltask: This function is executing in Utiltask's context. So we can directly call the util api and do it. No need to post any event to Utiltask. */
                           Util_OfferPayloadRmd(ppd_params.offer_payload, ppd_params.offer_payload_length, response_node->request_handle);

                           /* free the memory for offer_payload after setting it to casm */
                           DP_Free(ppd_params.offer_payload);
                           ppd_params.offer_payload = NULL;
                       }

                       /* Free error_response : TODO: Is this required */
                       if (NULL != rmd_notify_response->error_response)
                       {
                            DP_Free((void *) rmd_notify_response->error_response);
                            rmd_notify_response->error_response = NULL;
                       }

                       /* free/delete the request and response nodes */
                       Destroy_PPD_ReqAndResponse(response_node->request_handle, rmd_notify_response->user_tag);
                   }
               }
           } /* if(NULL != (request_node = getRequestInfoNode(response_node->request_handle)))*/
           else
           {
               /* CASM already called destroy request, which means they dont want result.
                  in this case, we should destroy the result node as well as agent response */

               /* Destroy the Response of agent if */
               RMD_MDA_DestroyResponse(
                                response_node->retrieval_source,
                                rmd_notify_response->response_handle);

               /* Destroy the response handle as it is of no use now. */
               destroyResultNode(response_node->mdm_response_handle);
               EPGE_DBG(("DP_RMD_Handle_PPD_MetadataResponse(): RESPONSE FREED AND ALREADY DESTROY CALLED rmd_request_handle:%lu rmd_response_handle:%lu",
                            rmd_notify_response->request_handle, rmd_notify_response->response_handle));
           }
       } /*  (NULL != (response_node = getResultInfoNode(rmd_notify_response->user_tag)))*/
       else
       {
           /* casm already called destroy request and response node is deleted
              as part of destroy request. Henceforth, we are not able to get response node here
              and we are freeing the response handle of agent( like CMDC ..) */

           EPGE_DBG(("DP_RMD_Handle_PPD_MetadataResponse(): node is destroyed and freeing the agent response"));

           /* Destroy the Response of agent if */
           RMD_MDA_DestroyResponse(
                            rmd_notify_response->retrieval_source,
                            rmd_notify_response->response_handle);
       }
    }
    else
    {
        EPGE_ERROR_DBG(("DP_RMD_Handle_PPD_MetadataResponse(): ERROR!!! event_payload is null.\n"));
    }

}

void NewCMDCResponseCallback(CMDC_API_Notify_Response_t *response)
{
    AP_PL_METADATA_EVENT    md_event = {0};
    DP_RMD_STATUS           rmd_status = DP_RMD_STATUS_NOT_OK;

    EPGE_DBG(("Entered NewCMDCResponseCallback()"));
    if(NULL != response)
    {
        rmd_status = ((CMDC_API_STATUS_OK == response->status) ?
                      DP_RMD_STATUS_OK :
                      DP_RMD_STATUS_NOT_OK
                     );

       EPGE_DBG(("NewCMDCResponseCallback(): CMDC Callback received for response_hndl = %u, status = 0x%X",
                       response->user_tag, rmd_status));
       if(rmd_status != DP_RMD_STATUS_OK)
       {
           EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC returned error with response->status = %u", response->status));
           if(response->status == CMDC_API_STATUS_INVALID_PARAMETER)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_INVALID_PARAMETER"));
           }
           else if(response->status == CMDC_API_STATUS_NOT_SUPPORTED)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_NOT_SUPPORTED"));
           }
           else if(response->status == CMDC_API_STATUS_TIMEOUT)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_TIMEOUT"));
           }
           else if(response->status == CMDC_API_STATUS_FAILED)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_FAILED"));
           }
           else if(response->status == CMDC_API_STATUS_PARTIAL)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_PARTIAL"));
           }
           else if(response->status == CMDC_API_STATUS_MEMORY_UNAVAILABLE)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_MEMORY_UNAVAILABLE"));
           }
           else if(response->status == CMDC_API_STATUS_REQUEST_IN_PROGRESS)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_REQUEST_IN_PROGRESS"));
           }
           else if(response->status == CMDC_API_STATUS_PARSER_ERROR)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_PARSER_ERROR"));
           }
           else if(response->status == CMDC_API_STATUS_HTTP_COMM_ERROR)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_HTTP_COMM_ERROR"));
           }
           else if(response->status == CMDC_API_STATUS_SERVER_ERROR)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_SERVER_ERROR"));
           }
           else if(response->status == CMDC_API_STATUS_UNAVAILABLE)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_UNAVAILABLE"));
           }
           else if(response->status == CMDC_API_STATUS_ALREADY_EXIST)
           {
               EPGE_ERROR_DBG(("NewCMDCResponseCallback(): CMDC_API_STATUS_ALREADY_EXIST"));
           }
       }

       md_event.event = MDM_EV_REQUEST;
       md_event.data.pl_md_resp.user_tag = response->user_tag;
       md_event.data.pl_md_resp.retrieval_source = DP_RMD_RETRIEVAL_SOURCE_CMDC;
       md_event.data.pl_md_resp.request_handle = response->request_handle;
       md_event.data.pl_md_resp.response_handle = response->response_handle;
       md_event.data.pl_md_resp.total = response->total;
       md_event.data.pl_md_resp.status = rmd_status;
       md_event.data.pl_md_resp.error_response = NULL;

       EPGE_DBG(("NewCMDCResponseCallback(): md_event.data.pl_md_resp.request_handle = %lu, md_event.data.pl_md_resp.response_handle = %lu, md_event.data.pl_md_resp.user_tag = %lu", md_event.data.pl_md_resp.request_handle, md_event.data.pl_md_resp.response_handle, md_event.data.pl_md_resp.user_tag));

        /* Post this event to util task to initiate processing. Do this even if you get an error from CMDC. Need to delete the nodes in such cases */
        Util_OfferResponseRmd((void *)&md_event, sizeof(md_event));

    }
}

static DP_RMD_STATUS SetRmdFilterParams(DP_RMD_FILTER_TYPE *filter_type, PPD_REQ_PARAMS req_params, DP_RMD_REQUEST_INFO *request_info)
{
   DP_RMD_STATUS return_status = DP_RMD_STATUS_NOT_OK;
   USHORT count = 0;
   USHORT str_len = 0;
   USHORT currency_code = 0;
   UBYTE temp_str[EPGE_MAX_LOCATOR_URI_LENGTH + 3] = {0};
   uint32_t *param = NULL;
   USHORT region_id = 0;

   for(count =0; count < request_info->num_of_filters; count++)
   {
       request_info->filter_params[count].filter_type = filter_type[count];
       request_info->filter_params[count].config_info.type = DP_RMD_SET_TYPE_SET;
       request_info->filter_params[count].config_info.num_of_values = 1;
       EPGE_DBG(("SetRmdFilterParams(): request_info->filter_params[count].filter_type = %d", request_info->filter_params[count].filter_type));

       switch(filter_type[count])
       {
           LOCATOR loc = {0};
           USHORT cas_id;

           case DP_RMD_FILTER_TYPE_CURRENCY:
               CA_GetCurrencyCode(&currency_code);
               EPGE_DBG(("SetRmdFilterParams: currency_code = %d", currency_code));
               getCurrency(currency_code, (UBYTE *)&temp_str);
               EPGE_DBG(("SetRmdFilterParams(): currency = %s", temp_str));
           break;


           case DP_RMD_FILTER_TYPE_REGION_ID:
               region_id = DBM_GetBouquetId();
               EPGE_DBG(("SetRmdFilterParams(): DBM_GetBouquetId() = %u", region_id));
               sprintf((char *)temp_str,"%u", region_id);
               EPGE_DBG(("SetRmdFilterParams(): boquet_string = %s", temp_str));
           break;

           case DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER:
               loc.loc_type = LOCATOR_TYPE_DVB_EVENT;
               if(NULL != req_params.event_ref)
               {
                   loc.loc.evt_ref = *(req_params.event_ref);
                   LPS_API_UTIL_GetContentIdentifierFromLocator(&loc, temp_str);
                   EPGE_DBG(("SetRmdFilterParams(): content_identifier returned by LPS_API_UTIL_GetContentIdentifierFromLocator() = %s", temp_str));
               }
               else if(NULL != req_params.content_identifier)
               {
                   str_len = strlen(req_params.content_identifier);
                   EPGE_DBG(("SetRmdFilterParams(): Length of content_identifier retrieved = %d", str_len));
                   memcpy(temp_str, req_params.content_identifier, str_len);
               }

           break;

           case DP_RMD_FILTER_TYPE_CA_SYSTEMID:
               param = (uint32_t *)DP_Malloc(sizeof(uint32_t));
               if (NULL != param)
               {
                   cas_id = GetCASystemId();
                   /* Copy the value to the memory allocated. */
                   *param = (uint32_t)cas_id;
                   request_info->filter_params[count].config_info.p_config_value = (void *)param;
               }
           break;

           case DP_RMD_FILTER_TYPE_OFFER_ID:
               param = (uint32_t *)DP_Malloc(sizeof(uint32_t));
               if (NULL != param)
               {
                   /* Copy the value to the memory allocated. */
                   *param = (uint32_t)req_params.offer_id;
                   request_info->filter_params[count].config_info.p_config_value = (void *)param;
               }
           break;

           default:
               EPGE_DBG(("SetRmdFilterParams(): default case!!!"));
           break;

       }
       if(NULL == request_info->filter_params[count].config_info.p_config_value) //for string values it will be NULL.
       {
           EPGE_DBG(("SetRmdFilterParams(): Allocating memory for string filter param: filter type=  %d", filter_type[count]));
           str_len = strlen((const char *) temp_str);
           request_info->filter_params[count].config_info.p_config_value = DP_Malloc(str_len + 1);
           if (NULL != request_info->filter_params[count].config_info.p_config_value)
           {
               memcpy(request_info->filter_params[count].config_info.p_config_value, &temp_str, str_len);
               ((UBYTE *)request_info->filter_params[count].config_info.p_config_value)[str_len] = '\0';
           }
           else
           {
               EPGE_ERROR_DBG(("SetRmdFilterParams(): <malloc fail for filter param>"));
           }
           memset(temp_str, 0, (EPGE_MAX_LOCATOR_URI_LENGTH + 3));
           str_len = 0;
       }
   }

   return return_status;
}

static void FreeFilterParams_ppd(_in_ DP_RMD_REQUEST_INFO *req_info)
{
   USHORT count = 0;

   if(NULL != req_info)
   {
       if(NULL != req_info->filter_params)
       {
           for (count = 0; count < req_info->num_of_filters; count++)
           {
               if (NULL != req_info->filter_params[count].config_info.p_config_value)
               {
                   DP_Free(req_info->filter_params[count].config_info.p_config_value);
                   req_info->filter_params[count].config_info.p_config_value = NULL;
               }
           }
           /* Release the memory allocated for Filter params. */
           DP_Free(req_info->filter_params);
           req_info->filter_params = NULL;
        }
    }
}

/*******************************************************************************
 *  Function Name : DP_RMD_SendOfferIdRequest
 *  Description   : Requests RMD for offerID
 *
 *  Parameters    : [In] DVB_EVENT_REF *event_ref
 *                  [Out] ULONG *req_id        unique id generated for each RMD request
 *
 *  Returns       : Status
 ******************************************************************************/
USHORT DP_RMD_SendOfferIdRequest(DVB_EVENT_REF *event_ref, ULONG *req_id)
{
    DP_RMD_STATUS return_status = DP_RMD_STATUS_NOT_OK;
    USHORT integer_param_len = 2; //change this when integer_property_array size changes
    DP_RMD_METADATA_PROPERTIES integer_property_array[2] = {DP_RMD_METADATA_BASE_CONTENT_DATA, DP_RMD_METADATA_OFFER_ID_LIST};

    DP_RMD_RETRIEVAL_TYPE request_type = DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL;

    PPD_REQ_PARAMS ppd_req_params;

    /* No need to fill offer ID and content identifier for firing content detail query for getting offer ID. Only event ref to be filled */
    ppd_req_params.event_ref = event_ref;
    ppd_req_params.content_identifier = NULL;

    return_status = SendRequest(ppd_req_params, req_id, request_type, integer_property_array, integer_param_len);
    EPGE_DBG(("DP_RMD_SendOfferIdRequest(): Offer Id Request sent. *req_id = %lu", *req_id));

    return (USHORT)return_status;
}

static DP_RMD_STATUS SendRequest(PPD_REQ_PARAMS ppd_req_params, ULONG *req_id, DP_RMD_RETRIEVAL_TYPE request_type, DP_RMD_METADATA_PROPERTIES *integer_property_array, USHORT integer_param_len)
{

   DP_RMD_STATUS return_status = DP_RMD_STATUS_NOT_OK;
   /* CreateMetadataSet */
   DP_RMD_MetadataSet_Handle dataset_handle = DP_RMD_INVALID_HANDLE;

   /* CreateRequest */
   DP_RMD_Request_Handle request_handle = 0;
   DP_RMD_REQUEST_INFO_NODE *  node = NULL;

   /* ConfigureRequest */
   DP_RMD_REQUEST_INFO_NODE *      request_node = NULL;
   DP_RMD_METADATA_INFO_NODE *     metadaset_node = NULL;
   DP_RMD_REQUEST_CONFIG_PARAMS *  config_req_params = NULL;

   DP_RMD_MODULE_TAG          module_tag = DP_RMD_MODULE_TAG_NATIVE;

   /* PerformRequest */
   USHORT num_of_filters = 0;
   DP_RMD_REQUEST_INFO request_info = {0,};
   DP_RMD_RETRIEVAL_SOURCE     retrieval_source = DP_RMD_RETRIEVAL_SOURCE_UNDEF;

   /* CreateMetadataSet */
   return_status = createMetaDataSet(
                            integer_param_len,
                            integer_property_array,
                            &dataset_handle);
   if(DP_RMD_STATUS_OK == return_status)
   {
       EPGE_DBG(("SendRequest(): MetadataSet is created, dataset_handle = %ld", dataset_handle));
   }
   else
   {
       EPGE_ERROR_DBG(("SendRequest(): createMetaDataSet failed. Cannot send Request. status = 0x%08X", return_status));
       return return_status;
   }

   /* CreateRequest */
   if(DP_RMD_STATUS_OK != (return_status = createRequestNode(&request_handle, &node)))
   {
       EPGE_ERROR_DBG(("SendRequest(): createRequestNode failed. Cannot send Request. status = 0x%08X",
                                                                       return_status));
       destroyMetadataSetNode(dataset_handle);
       return return_status;
   }
   else
   {
       EPGE_DBG(("SendRequest(): RequestNode is created, request_handle = %ld", request_handle));
   }


   /* ConfigureRequest */
   if (NULL == (request_node = getRequestInfoNode(request_handle)))
   {
       return_status = DP_RMD_STATUS_NOT_OK;

       EPGE_ERROR_DBG(("SendRequest(): getRequestInfoNode failed, request_handle = %ld", request_handle));
       destroyMetadataSetNode(dataset_handle);
       return return_status;
   }
   else
   {
   if (NULL != (metadaset_node = getMetadataSetNode(dataset_handle)))
       {
           config_req_params = &(request_node->config_params.config_details.request_params);
           config_req_params->retrieval_type = request_type;
           //config_req_params->retrieval_source = DP_RMD_RETRIEVAL_SOURCE_CMDC;
           config_req_params->retrieval_source = DP_RMD_RETRIEVAL_SOURCE_UNDEF;
           config_req_params->metadata_node = metadaset_node;
           config_req_params->user_tag = module_tag;
           config_req_params->my_cmdc_callback = (CMDC_API_ResponseListenerCb)NewCMDCResponseCallback;
           return_status = DP_RMD_STATUS_OK;

           EPGE_DBG(("SendRequest(): request_handle = %ld is configured for retrieval_type = %d, "
                      "dataset_handle = %ld", request_handle, request_type, dataset_handle));


           EPGE_DBG(("SendRequest(): request_node->config_params.config_details.request_params.retrieval_type = %d,  request_node->config_params.config_details.request_params.user_tag = %lu, request_node->config_params.config_details.request_params.res_callback = %p,  config_req_params->res_callback = %p", request_node->config_params.config_details.request_params.retrieval_type, request_node->config_params.config_details.request_params.user_tag, request_node->config_params.config_details.request_params.res_callback,  config_req_params->res_callback));
       }
       else
       {
           return_status = DP_RMD_STATUS_NOT_OK;

           EPGE_ERROR_DBG(("SendRequest(): getMetadataSetNode() failed, request_handle = %ld", request_handle));

           destroyRequestNode(request_node->request_handle);
           destroyMetadataSetNode(dataset_handle);
           return return_status;
       }
   }

   if (DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == request_type)
   {
       /* PerformRequest: We need to sent a content detail query to get the offerID list and a content offer query to get the offer payload */
       EPGE_DBG(("SendRequest(): DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == request_type"));
       num_of_filters = NUM_FILTERS_PPD_CONTENT_DETAIL; //4 filter params to fill for content detail query to get offer Id list.
   }
   else if(DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER == request_type)
   {
       num_of_filters = NUM_FILTERS_PPD_OFFER_DETAIL; //5 filter params to fill for content offer query to get offer payload.
   }

   /* Allocate memory for the filter params. */
   request_info.filter_params = (DP_RMD_FILTER_CONFIG_PARAMS *) DP_Malloc(sizeof(DP_RMD_FILTER_CONFIG_PARAMS) * num_of_filters);

   if (request_info.filter_params != NULL)
   {
       DP_RMD_FILTER_TYPE *filter_type_arr = (DP_RMD_FILTER_TYPE *) DP_Malloc(sizeof(DP_RMD_FILTER_TYPE) * num_of_filters);
       if(NULL != filter_type_arr)
       {
           if(DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == request_type)
           {
               DP_RMD_FILTER_TYPE filter_type[NUM_FILTERS_PPD_CONTENT_DETAIL] = {DP_RMD_FILTER_TYPE_REGION_ID, DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER, DP_RMD_FILTER_TYPE_CA_SYSTEMID, DP_RMD_FILTER_TYPE_CURRENCY};
               memcpy(filter_type_arr, &filter_type, (sizeof(DP_RMD_FILTER_TYPE) * NUM_FILTERS_PPD_CONTENT_DETAIL));
           }
           else if(DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER == request_type)
           {
               DP_RMD_FILTER_TYPE filter_type[NUM_FILTERS_PPD_OFFER_DETAIL] = {DP_RMD_FILTER_TYPE_OFFER_ID, DP_RMD_FILTER_TYPE_REGION_ID, DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER, DP_RMD_FILTER_TYPE_CA_SYSTEMID, DP_RMD_FILTER_TYPE_CURRENCY};
               memcpy(filter_type_arr, &filter_type, (sizeof(DP_RMD_FILTER_TYPE) * NUM_FILTERS_PPD_OFFER_DETAIL));
           }
           memset(request_info.filter_params, 0,(sizeof(DP_RMD_FILTER_CONFIG_PARAMS) * num_of_filters));
           request_info.num_of_filters = num_of_filters;

           SetRmdFilterParams(filter_type_arr, ppd_req_params, &request_info);
           DP_Free(filter_type_arr);
       }

       return_status = selectAgentBasedOnFilters(
                                    request_info.num_of_filters,
                                    request_info.filter_params,
                                    request_node->config_params.config_details.request_params.retrieval_type,
                                    &retrieval_source);
       if(DP_RMD_STATUS_OK == return_status)
       {
           request_node->num_of_filters    = request_info.num_of_filters;
           request_node->filter_params     = request_info.filter_params;
           request_node->retrieval_source  = retrieval_source;
           request_node->request_state     = DP_RMD_REQUEST_STATUS_IN_PROGRESS;

           EPGE_DBG(("SendRequest(): Calling performRequestToAgent(): request handle :%lu request_node->response_handle:%lu", request_node->request_handle,
                                                                        request_node->response_handle));
           return_status = performRequestToAgent(request_node);
           if(DP_RMD_STATUS_OK != return_status)
           {
               /* assign it to initial state incase if perform request failed. */
                request_node->request_state = DP_RMD_REQUEST_STATUS_INITIAL;

                EPGE_ERROR_DBG(("SendRequest(): performRequestToAgent failed. Cannot sent request. handles request:%lu response:%lu",
                                                                        request_node->request_handle,
                                                                        request_node->response_handle));
           }
           else
           {
               EPGE_DBG(("SendRequest(): After performRequestToAgent(): request handles :%lu request_node->response_handle:%lu", request_node->request_handle,
                                                                        request_node->response_handle));
               *req_id = request_node->request_handle;
               EPGE_DBG(("SendRequest(): req_id update to : %lu", *req_id));
           }
       }
       else
       {
           EPGE_ERROR_DBG(("SendRequest(): Unable to decide RMD agent. Returning from function. request not sent. request_handle = %lu", request_handle));
       }
   }
   else
   {
       EPGE_DBG(("SendRequest(): Could not allocate memory for filter params. request not sent. Returning from function."));
       return_status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
   }


   /* Free filter params before returning. */
   if (request_info.filter_params != NULL)
   {
       FreeFilterParams_ppd( &request_info);
   }

   if(DP_RMD_STATUS_OK != return_status)
   {
       EPGE_ERROR_DBG(("SendRequest(): return_status != DP_RMD_STATUS_OK. So Destroying request node. Sending RMD request is not successful."));

       /* Any error till here means request not sent to CMDC. So destroyRequestNode() and destroyMetadataSetNode() will be sufficient. */
       destroyRequestNode(request_node->request_handle);
       destroyMetadataSetNode(dataset_handle);
   }

   return return_status;
}
#endif //IP_CMDC_LINEAR_OFFERS
/* Above functions are added to get the PPD offer for linear events */


static DP_RMD_STATUS createRequestNode(
                                _in_out_ DP_RMD_Request_Handle  *request_handle,
                                DP_RMD_REQUEST_INFO_NODE        **node)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_REQUEST_INFO_NODE    *request_node = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    request_node = (DP_RMD_REQUEST_INFO_NODE *)DP_Malloc(sizeof(DP_RMD_REQUEST_INFO_NODE));
    if(NULL != request_node)
    {
        memset(request_node, 0X0, sizeof(DP_RMD_REQUEST_INFO_NODE));

        return_status = RMD_Util_AddNodeToList(
                            (DP_RMD_GENERIC_NODE **)&(f_mdm_info.request_head),
                            (DP_RMD_GENERIC_NODE *)request_node);
        if(DP_RMD_STATUS_OK == return_status)
        {
            request_node->request_handle = (DP_RMD_Request_Handle)generateUniqueMetadataHandle();
            request_node->request_state = DP_RMD_REQUEST_STATUS_INITIAL;
            request_node->agent_request_handle = 0U;
            *request_handle = request_node->request_handle;
            *node = request_node;
        }
        else
        {
            DP_Free(request_node);
            EPGE_ERROR_DBG(("Unable to add request_node to head node"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DP_Malloc memory request failed"));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


static DP_RMD_STATUS createMetaDataSet(
                        USHORT                          num_of_items,
                        DP_RMD_METADATA_PROPERTIES *    metadata_list,
                        DP_RMD_MetadataSet_Handle *     dataset_handle)
{
    ULONG                       indx = 0U;
    ULONG                       property_index = 0U;
    ULONG                       arr_index = 0U;
    ULONG                       mrdvr_metadata_prop = 0U;
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_METADATA_INFO_NODE   *metadata_set_info = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    metadata_set_info = (DP_RMD_METADATA_INFO_NODE *)DP_Malloc(sizeof(DP_RMD_METADATA_INFO_NODE));
    if(NULL != metadata_set_info)
    {
        memset(metadata_set_info, 0X0, sizeof(DP_RMD_METADATA_INFO_NODE));

        metadata_set_info->next = NULL;
        metadata_set_info->mdm_ret_src = DP_RMD_RETRIEVAL_SOURCE_UNDEF;
        metadata_set_info->property_collection_handle = DP_RMD_INVALID_PROPERTY_COLLECTION_HANDLE;
        metadata_set_info->num_of_metadata_properties = num_of_items;

        for(indx = 0U; indx < num_of_items; indx++)
        {
            property_index = 0U;
            arr_index = 0U;

            EPGE_DBG(("Indx = %ld, metadat_property requested = %d",
                      indx, metadata_list[indx]));

            if(metadata_list[indx] < (DP_RMD_METADATA_PROPERTIES)DP_RMD_MRDVR_OFFSET)
            {
                arr_index = (ULONG)((ULONG)(metadata_list[indx]) / DP_RMD_BITS_IN_UINT);
                property_index = (ULONG)((ULONG)(metadata_list[indx]) % DP_RMD_BITS_IN_UINT);
            }
            else
            {
                mrdvr_metadata_prop = (ULONG)((ULONG)metadata_list[indx] - DP_RMD_MRDVR_OFFSET);
                arr_index = (mrdvr_metadata_prop / DP_RMD_BITS_IN_UINT);
                property_index = (mrdvr_metadata_prop % DP_RMD_BITS_IN_UINT);
                arr_index += DP_RMD_MRDVR_ARRAY_INDEX_OFFSET;
            }

            metadata_set_info->metadata_property_list[arr_index] |= (1 << property_index);
        }

        return_status = RMD_Util_AddNodeToList(
                                (DP_RMD_GENERIC_NODE **)&(f_mdm_info.metadata_head),
                                (DP_RMD_GENERIC_NODE *)metadata_set_info);
        if(DP_RMD_STATUS_OK == return_status)
        {
            metadata_set_info->metadata_handle = (DP_RMD_MetadataSet_Handle)generateUniqueMetadataHandle();
            *dataset_handle = metadata_set_info->metadata_handle;
        }
        else
        {
            DP_Free(metadata_set_info);
            EPGE_ERROR_DBG(("Unable to add metadata_set_info node to head node"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DP_Malloc memory request failed"));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


static DP_RMD_METADATA_INFO_NODE * getMetadataSetNode(
                                        _in_ DP_RMD_MetadataSet_Handle  metadataset_handle)
{
    DP_RMD_METADATA_INFO_NODE * metadataset_node = NULL;
    DP_RMD_METADATA_INFO_NODE * temp_node = f_mdm_info.metadata_head;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if (DP_RMD_INVALID_HANDLE != metadataset_handle)
    {
        while (temp_node)
        {
            if (temp_node->metadata_handle == metadataset_handle)
            {
                metadataset_node = temp_node;
                EPGE_DBG(("metadataset_node found, metadataset_handle = %ld",
                    metadataset_handle));
                break;
            }
            temp_node = temp_node->next;
        }
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return metadataset_node;
}


static DP_RMD_STATUS destroyMetadataSetNode(_in_ DP_RMD_MetadataSet_Handle handle)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_METADATA_INFO_NODE * node = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if (NULL != (node = getMetadataSetNode(handle)))
    {
        return_status = RMD_MDA_DestroyMetadataSet(
                            node->property_collection_handle,
                            node->mdm_ret_src);
        EPGE_DBG(("destroyMetadataSetNode: RMD_MDA_DestroyMetadataSet: return_status[0x%X]",
            return_status));

        /* Reset the Node information */
        node->property_collection_handle = DP_RMD_INVALID_PROPERTY_COLLECTION_HANDLE;
        node->mdm_ret_src = DP_RMD_RETRIEVAL_SOURCE_UNDEF;

        return_status = RMD_Util_RemoveNodeFromList(
                            (DP_RMD_GENERIC_NODE **)&f_mdm_info.metadata_head,
                            (DP_RMD_GENERIC_NODE *)node);
    }
    else
    {
        return_status = DP_RMD_STATUS_NOT_OK;;

        EPGE_ERROR_DBG(("DestroyMetadataNode: getMetadataSetNode() failed  for handle: %ld",
            handle));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}

static DP_RMD_REQUEST_INFO_NODE * getRequestInfoNode(
                                    _in_ DP_RMD_Request_Handle request_handle)
{
    DP_RMD_REQUEST_INFO_NODE * request_node = NULL;
    DP_RMD_REQUEST_INFO_NODE * temp_node = f_mdm_info.request_head;

    EPGE_ENTRY_DBG((__FUNCTION__));
    EPGE_DBG(("getRequestInfoNode, request_handle = %ld", request_handle));

    if(DP_RMD_INVALID_HANDLE != request_handle)
    {
        while(temp_node)
        {
            if(temp_node->request_handle == request_handle)
            {
                request_node = temp_node;
                EPGE_DBG(("request_node found, request_handle = %ld",
                    request_handle));
                break;
            }
            temp_node = temp_node->next;
        }
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return request_node;
}


static DP_RMD_STATUS destroyRequestNode(_in_ DP_RMD_Request_Handle request_handle)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_REQUEST_INFO_NODE *  node  = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));
    EPGE_DBG(("destroyRequestNode, request_handle: %ld", request_handle));

    if (NULL == (node = getRequestInfoNode(request_handle)))
    {
        return_status = DP_RMD_STATUS_NOT_OK;

        EPGE_DBG(("destroyRequestNode: getRequestInfoNode() failed"));
    }
    else
    {
        if (node->config_params.config_details.request_params.p_dataset_id)
        {
            DP_Free(node->config_params.config_details.request_params.p_dataset_id);
        }

        return_status = RMD_Util_RemoveNodeFromList(
                            (DP_RMD_GENERIC_NODE **)&f_mdm_info.request_head,
                            (DP_RMD_GENERIC_NODE *)node);
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


/* Response Details */
static DP_RMD_STATUS createResultNode(
                        _in_     DP_RMD_Response_Handle *   response_handle,
                        _in_out_ DP_RMD_RESULT_INFO_NODE ** node)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_RESULT_INFO_NODE *   result_node = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    result_node = (DP_RMD_RESULT_INFO_NODE *)DP_Malloc(sizeof(DP_RMD_RESULT_INFO_NODE));
    if(NULL != result_node)
    {
        memset(result_node, 0x0, sizeof(DP_RMD_RESULT_INFO_NODE));

        return_status = RMD_Util_AddNodeToList(
                                (DP_RMD_GENERIC_NODE **)&f_mdm_info.result_head,
                                (DP_RMD_GENERIC_NODE *)result_node);
        if(DP_RMD_STATUS_OK == return_status)
        {
            result_node->mdm_response_handle = (DP_RMD_Response_Handle)generateUniqueMetadataHandle();
            *response_handle = result_node->mdm_response_handle;

            EPGE_DBG(("result node %ld created", *response_handle));
            *node = result_node;
        }
        else
        {
            DP_Free(result_node);
            EPGE_ERROR_DBG(("Unable to add result_node to head node"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("DP_Malloc memory request failed"));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}

static DP_RMD_RESULT_INFO_NODE * getResultInfoNode(
                                    _in_ DP_RMD_Response_Handle response_handle)
{
    DP_RMD_RESULT_INFO_NODE *   node = NULL;
    DP_RMD_RESULT_INFO_NODE *   temp_node = f_mdm_info.result_head;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if (response_handle == DP_RMD_INVALID_HANDLE)
    {
        EPGE_ERROR_DBG(("getResultInfoNode: Invalid parameter"));
    }
    else
    {
        while (temp_node)
        {
            if (temp_node->mdm_response_handle == response_handle)
            {
                node = temp_node;
                break;
            }

            temp_node = temp_node->next;
        }
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return node;
}

DP_RMD_STATUS destroyResultNode(_in_ DP_RMD_Response_Handle response_handle)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_RESULT_INFO_NODE *   node = NULL;
    DP_METADATA_EXTENDED_INT *  p_ex_data = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    if (NULL == (node = getResultInfoNode(response_handle)))
    {
        return_status = DP_RMD_STATUS_NOT_OK;
        EPGE_DBG(("destroyResultNode: getResultInfoNode failed for response_handle:0x%u",
                                                                                response_handle));
    }
    else
    {
        /* Freeing the internal memories allocated for specific properties */
        /* In case of source is PPS Server, the data memory freed in Agent as it is allocated by Agent */
        if ((NULL != node->data) &&
            (DP_RMD_RETRIEVAL_SOURCE_PPS != node->retrieval_source))
        {
            p_ex_data = (DP_METADATA_EXTENDED_INT *)node->data;
            if (NULL != p_ex_data->base_content_data.title)
            {
                DP_Free(p_ex_data->base_content_data.title);
                p_ex_data->base_content_data.title = NULL;
            }
            if (NULL != p_ex_data->base_content_data.episode_title)
            {
                DP_Free(p_ex_data->base_content_data.episode_title);
                p_ex_data->base_content_data.episode_title = NULL;
            }
            if (NULL != p_ex_data->base_content_data.production_location)
            {
                DP_Free(p_ex_data->base_content_data.production_location);
                p_ex_data->base_content_data.production_location = NULL;
            }
            if (NULL != p_ex_data->base_content_data.content_identifier)
            {
                DP_Free(p_ex_data->base_content_data.content_identifier);
                p_ex_data->base_content_data.content_identifier = NULL;
            }
            if (NULL != p_ex_data->base_content_data.channel_identifier)
            {
                DP_Free(p_ex_data->base_content_data.channel_identifier);
                p_ex_data->base_content_data.channel_identifier = NULL;
            }
            if (NULL != p_ex_data->base_content_data.parent_group_identifier)
            {
                DP_Free(p_ex_data->base_content_data.parent_group_identifier);
                p_ex_data->base_content_data.parent_group_identifier = NULL;
            }
            DP_Free(node->data);
            node->data = NULL;
        }

        /* Freeing the result node data */
        return_status = RMD_Util_RemoveNodeFromList(
                            (DP_RMD_GENERIC_NODE **)&f_mdm_info.result_head,
                            (DP_RMD_GENERIC_NODE *)node);
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}

static DP_RMD_STATUS selectAgentBasedOnContentIdentifier(
                        uint8_t *                   content_identifier,
                        DP_RMD_RETRIEVAL_SOURCE *   retrieval_source)
{
    DP_RMD_STATUS   return_status = DP_RMD_STATUS_NOT_OK;
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_INVALID;
    CU_CONTENT_TYPE content_type = CU_CONTENT_TYPE_INVALID;

    EPGE_ENTRY_DBG((__FUNCTION__));

    CU_GetContentSource(content_identifier,
                        &content_source);
    if(CU_CONTENT_SOURCE_INVALID != content_source)
    {
        CU_GetContentType(content_identifier,
                          &content_type);
        if(CU_CONTENT_TYPE_INVALID != content_type)
        {
            switch(content_source)
            {
                case CU_CONTENT_SOURCE_CMDC:
                {
                    *retrieval_source = DP_RMD_RETRIEVAL_SOURCE_CMDC;
                    return_status = DP_RMD_STATUS_OK;
                    EPGE_DBG(("CMDC Agent is selected for content_identifier = %s, "
                              "content_source = %d, content_type = %d",
                              content_identifier, content_source, content_type));
                    break;
                }

                case CU_CONTENT_SOURCE_LOCAL:
                {
                    if(CU_CONTENT_TYPE_PVR == content_type)
                    {
                        *retrieval_source = DP_RMD_RETRIEVAL_SOURCE_LOCAL_PVR;
                        EPGE_DBG(("Local Agent is selected for content_identifier = %s, "
                                  "content_source = %d, content_type = %d",
                                  content_identifier, content_source, content_type));
                    }
                    else
                    {
                        *retrieval_source = DP_RMD_RETRIEVAL_SOURCE_CMDC;
                        EPGE_DBG(("CMDC Agent is selected for content_identifier = %s, "
                                  "content_source = %d, content_type = %d",
                                  content_identifier, content_source, content_type));
                    }
                    return_status = DP_RMD_STATUS_OK;
                    break;
                }

                case CU_CONTENT_SOURCE_PPS:
                {
                    if((CU_CONTENT_TYPE_PVR == content_type) ||
                       (CU_CONTENT_TYPE_GROUP == content_type)
                       )
                    {
                        *retrieval_source = DP_RMD_RETRIEVAL_SOURCE_PPS;
                        EPGE_DBG(("PPSC Agent is selected for content_identifier = %s, "
                                  "content_source = %d, content_type = %d",
                                  content_identifier, content_source, content_type));
                        return_status = DP_RMD_STATUS_OK;
                    }
                    break;
                }

                default:
                {
                    *retrieval_source = DP_RMD_RETRIEVAL_SOURCE_UNDEF;
                    EPGE_ERROR_DBG(("Unsupported/Invalid content_identifier = %s, "
                              "content_source = %d, content_type = %d",
                              content_identifier, content_source, content_type));
                    break;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("CU_GetContentType failed, content_type = %d",
                            content_type));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("CU_GetContentSource failed, content_source = %d",
                        content_source));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


static DP_RMD_STATUS selectAgentBasedOnRetrievalType(
                        DP_RMD_RETRIEVAL_TYPE       retrieval_type,
                        DP_RMD_RETRIEVAL_SOURCE *   retrieval_source,
                        BOOLEAN *                   agents_conflict)
{
    DP_RMD_STATUS   return_status = DP_RMD_STATUS_NOT_OK;

    EPGE_ENTRY_DBG((__FUNCTION__));

    switch(retrieval_type)
    {
        case DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL:
        case DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY:
        case DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER:
        case DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER_LIST:
        case DP_RMD_RETRIEVAL_TYPE_CATALOGUE_ID:
        {
            *agents_conflict = FALSE;
            *retrieval_source = DP_RMD_RETRIEVAL_SOURCE_CMDC;
            return_status = DP_RMD_STATUS_OK;
            EPGE_DBG(("CMDC Agent is selected for RMD retrieval_type = %d", retrieval_type));
            break;
        }
        case DP_RMD_RETRIEVAL_TYPE_CONTENT_DELIVERY:
        case DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL:
        {
            *agents_conflict = TRUE;
            *retrieval_source = DP_RMD_RETRIEVAL_SOURCE_UNDEF;
            return_status = DP_RMD_STATUS_OK;
            EPGE_DBG(("Agents conflict araised for RMD retrieval_type = %d", retrieval_type));
            break;
        }
        default:
        {
            *retrieval_source = DP_RMD_RETRIEVAL_SOURCE_UNDEF;
            EPGE_ERROR_DBG(("Unsupported/Invalid retrieval_type = %d passed", retrieval_type));
            break;
        }
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


static DP_RMD_STATUS selectAgentBasedOnFilters(
                        USHORT                          num_of_filters,
                        DP_RMD_FILTER_CONFIG_PARAMS *   filter_params,
                        DP_RMD_RETRIEVAL_TYPE           retrieval_type,
                        DP_RMD_RETRIEVAL_SOURCE *       retrieval_source)
{
    USHORT          indx = 0U;
    BOOLEAN         agents_conflict = FALSE;
    DP_RMD_STATUS   return_status = DP_RMD_STATUS_NOT_OK;

    EPGE_ENTRY_DBG((__FUNCTION__));

    return_status = selectAgentBasedOnRetrievalType(retrieval_type,
                                                 retrieval_source,
                                                 &agents_conflict
                                                );
    if(DP_RMD_STATUS_OK == return_status)
    {
        if(TRUE == agents_conflict)
        {
            EPGE_DBG(("trying agent selection based on contentIdentifier"));
            for(indx = 0U; indx < num_of_filters; indx++)
            {
                if(DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER == filter_params[indx].filter_type)
                {
                    return_status = selectAgentBasedOnContentIdentifier(filter_params[indx].config_info.p_config_value,
                                                                     retrieval_source
                                                                    );
                    break;
                }
            }
        }
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}

static USHORT copySrcToDest(UBYTE **desc, UBYTE *src, USHORT str_len)
{
    if (NULL != src)
    {
        if (str_len  <= 0)
        {
            APIStrLen(src, &str_len);
            str_len++;
        }

        *desc = (UBYTE *)DP_Malloc(str_len);

        if (NULL != *desc)
        {
            memset(*desc, 0x00, str_len);
            memcpy(*desc, src, str_len);
        }
        else
        {
            str_len = 0;
        }
    }

    return str_len;
}

/******************************************************************************
 *  Function Name : retrieveMetadata
 *****************************************************************************/
 /*!
 *  \brief            The data corresponding to the object handle has to be
 *                    retrieved from the PCDB.
 *
 *  \param[in]       p_object_handle   -  object handle/Response Handle
 *  \param[in]       program_id        -  program_id
 *  \param[in]       start_index       -  start index
 *  \param[in/out]   p_num_elements    -  num of elemebts to be retrieved
 *  \param[out]      p_data            -  Data Pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS retrieveMetadata(
                                 _in_ DP_RMD_RESULT_INFO_NODE * res_node,
                                 _in_ ULONG                     num_elements,
                                 _out_ DP_RMD_DATA *            p_data)
{
    DP_RMD_STATUS return_status = DP_RMD_STATUS_OK;
    uint32_t      data_index = 0U;
    DP_METADATA_EXTENDED_INT *p_ex_data = (DP_METADATA_EXTENDED_INT *)res_node->data;

    EPGE_ENTRY_DBG((__FUNCTION__));
    EPGE_DBG(("Requested MDM Property: 0x%08X", p_data->metadata_property_type));

    switch(p_data->metadata_property_type)
    {
        case DP_RMD_METADATA_BASE_CONTENT_DATA:
        {
            memcpy(&p_data->request_data_ptr.base_content_data,
                    &p_ex_data->base_content_data, sizeof(DP_RMD_BASE_CONTENT_DATA));

            copySrcToDest(&p_data->request_data_ptr.base_content_data.production_location,
                          p_ex_data->base_content_data.production_location, 0);

            copySrcToDest(&p_data->request_data_ptr.base_content_data.title,
                          p_ex_data->base_content_data.title, 0);

            copySrcToDest(&p_data->request_data_ptr.base_content_data.episode_title,
                          p_ex_data->base_content_data.episode_title, 0);

            copySrcToDest(&p_data->request_data_ptr.base_content_data.content_identifier,
                          p_ex_data->base_content_data.content_identifier,
                          sizeof(UBYTE) * DP_RMD_MAX_IDENTIFIER_LENGTH);

            copySrcToDest(&p_data->request_data_ptr.base_content_data.channel_identifier,
                p_ex_data->base_content_data.channel_identifier,
                sizeof(UBYTE) * DP_RMD_MAX_IDENTIFIER_LENGTH);

            copySrcToDest(&p_data->request_data_ptr.base_content_data.parent_group_identifier,
                p_ex_data->base_content_data.parent_group_identifier,
                sizeof(UBYTE) * DP_RMD_MAX_IDENTIFIER_LENGTH);
        }
        break;

        case DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY:
        {
            memcpy(&p_data->request_data_ptr.content_instance,
                    &p_ex_data->content_instance, sizeof(DP_RMD_CONTENT_INSTANCE_DELIVERY));

            copySrcToDest((UBYTE **)&p_data->request_data_ptr.content_instance.instance_identifier,
                p_ex_data->content_instance.instance_identifier, 0);

            copySrcToDest((UBYTE **)&p_data->request_data_ptr.content_instance.uri,
                p_ex_data->content_instance.uri, 0);

            copySrcToDest((UBYTE **)&p_data->request_data_ptr.content_instance.physical_content_id,
                p_ex_data->content_instance.physical_content_id, 0);

            copySrcToDest((UBYTE **)&p_data->request_data_ptr.content_instance.keyfileurl,
                p_ex_data->content_instance.keyfileurl, 0);

            copySrcToDest((UBYTE **)&p_data->request_data_ptr.content_instance.drm_token,
                p_ex_data->content_instance.drm_token, 0);
        }
        break;

        case DP_RMD_METADATA_GENRE_LIST:
        {
            memcpy(&p_data->request_data_ptr.content_genre,
                &p_ex_data->content_genre,
                sizeof(DP_RMD_CONTENT_GENRE_DETAILS));

            copySrcToDest((UBYTE **)&p_data->request_data_ptr.content_genre.genre_name,
                p_ex_data->content_genre.genre_name, 0);
        }
        break;

        case DP_RMD_METADATA_DRM_FLAGS:
        {
            memcpy(&p_data->request_data_ptr.content_drm_flags,
                    &p_ex_data->content_drm_flags, sizeof(DP_RMD_CONTENT_DRM_FLAGS));
        }
        break;

        case DP_RMD_METADATA_PURCHASE_INFO:
        {
            memcpy(&p_data->request_data_ptr.purchase_info,
                    &p_ex_data->purchase_info, sizeof(DP_RMD_PURCHASE_INFO_DETAILS));
        }
        break;

        case DP_RMD_METADATA_BOOKING_TYPE:
        {
            memcpy(&p_data->request_data_ptr.booking_details,
                    &p_ex_data->booking_details, sizeof(DP_RMD_BOOKING_DETAILS));
        }
        break;

        case DP_RMD_METADATA_CONTENT_STATUS:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                    p_ex_data->extended_content_data.content_status;
        }
        break;

        case DP_RMD_METADATA_RECORD_STATUS:
        {
            memcpy(&p_data->request_data_ptr.record_details,
                    &p_ex_data->record_details,
                    sizeof(DP_RMD_RECORD_DETAILS));
        }
        break;

        case DP_RMD_METADATA_DISK_QUOTA_NAME:
        {
            copySrcToDest((UBYTE **)&p_data->request_data_ptr.p_extended_content_data,
                p_ex_data->extended_content_data.disk_quota_name, 0);
        }
        break;

        case DP_RMD_METADATA_CREDITLIST:
        {
            if (p_ex_data->credit_list.num_credits)
            {
                num_elements = p_ex_data->credit_list.num_credits;
                for (data_index = 0; data_index < num_elements; data_index ++)
                {
                    memcpy(&p_data[data_index].request_data_ptr.credit,
                        &p_ex_data->credit_list.credit[0],sizeof(DP_RMD_CREDIT));

                    p_data[data_index].request_data_ptr.credit.classification =
                        p_ex_data->credit_list.credit[data_index].classification;
                    EPGE_DBG(("SetCreditList: classification [%d]",
                        p_data[data_index].request_data_ptr.credit.classification));

                    copySrcToDest((UBYTE **)&p_data[data_index].request_data_ptr.credit.person_title,
                        p_ex_data->credit_list.credit[data_index].person_title, 0);
                    EPGE_DBG(("SetCreditList: person_title [%s]",
                        p_data[data_index].request_data_ptr.credit.person_title));

                    copySrcToDest((UBYTE **)&p_data[data_index].request_data_ptr.credit.person_given_name,
                        p_ex_data->credit_list.credit[data_index].person_given_name, 0);
                    EPGE_DBG(("SetCreditList: person_given_name [%s]",
                        p_data[data_index].request_data_ptr.credit.person_given_name));

                    copySrcToDest(&p_data[data_index].request_data_ptr.credit.person_family_name,
                        p_ex_data->credit_list.credit[data_index].person_family_name, 0);
                    EPGE_DBG(("SetCreditList: person_family_name [%s]",
                        p_data[data_index].request_data_ptr.credit.person_family_name));

                    copySrcToDest(&p_data[data_index].request_data_ptr.credit.organisation,
                        p_ex_data->credit_list.credit[data_index].organisation, 0);
                    EPGE_DBG(("SetCreditList: organisation [%s]",
                       p_data[data_index].request_data_ptr.credit.organisation));
                }
            }
        }
        break;

        case DP_RMD_METADATA_MEDIA_INFO_LIST:
        {
        /*Currently only one media poster URI can be stored/Retrieved from DB.This should be miodified later to Store/Retrieve more than one media data */
            if (NULL != p_ex_data->credit_media_list.media_list[0].uri)
            {
                    memcpy(&p_data[0].request_data_ptr.media,
                            &p_ex_data->credit_media_list.media_list[0],
                            sizeof(DP_RMD_MEDIA));
            }
        }
        break;

        case DP_RMD_METADATA_AUDIO_LANG_LIST:
        {
            if (p_ex_data->audio_lang.num_of_lang)
            {
                p_data[0].request_data_ptr.p_audio_lang =
                    (UBYTE **)DP_Malloc(sizeof(UBYTE *) * p_ex_data->audio_lang.num_of_lang);
                if (NULL != p_data[0].request_data_ptr.p_audio_lang)
                {
                    for (data_index = 0; data_index < p_ex_data->audio_lang.num_of_lang; data_index ++)
                    {
                        p_data[0].request_data_ptr.p_audio_lang[data_index] =
                            (UBYTE *)DP_Malloc(strlen(p_ex_data->audio_lang.audio_lang_list[data_index]) + 1);
                        if (NULL != p_data[0].request_data_ptr.p_audio_lang[data_index])
                        {
                            memset(p_data[0].request_data_ptr.p_audio_lang[data_index], 0x00,
                                (strlen((char *)p_ex_data->audio_lang.audio_lang_list[data_index]) + 1));
                            memcpy(p_data[0].request_data_ptr.p_audio_lang[data_index],
                                p_ex_data->audio_lang.audio_lang_list[data_index],
                                strlen((char *)p_ex_data->audio_lang.audio_lang_list[data_index]));
                        }
                    }
                }
            }
        }
        break;

        case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
        {
            if (p_ex_data->subtitle_lang.num_of_lang)
            {
                p_data[0].request_data_ptr.p_subtitle_lang =
                    (UBYTE **)DP_Malloc(sizeof(UBYTE *) * p_ex_data->subtitle_lang.num_of_lang);

                if (NULL != p_data[0].request_data_ptr.p_subtitle_lang)
                {
                    for (data_index = 0; data_index < num_elements; data_index ++)
                    {
                        p_data[0].request_data_ptr.p_subtitle_lang[data_index] =
                            (UBYTE *)DP_Malloc(strlen(p_ex_data->subtitle_lang.subtitle_lang_list[data_index]) + 1);
                        if (NULL != p_data[0].request_data_ptr.p_subtitle_lang[data_index])
                        {
                            memset(p_data[0].request_data_ptr.p_subtitle_lang[data_index], 0x00,
                                (strlen((char *)p_ex_data->subtitle_lang.subtitle_lang_list[data_index]) + 1));
                            memcpy(p_data[0].request_data_ptr.p_subtitle_lang[data_index],
                                    p_ex_data->subtitle_lang.subtitle_lang_list[data_index],
                                    strlen((char *)p_ex_data->subtitle_lang.subtitle_lang_list[data_index]));
                        }
                    }
                }
            }
        }
        break;

        case DP_RMD_METADATA_KEYWORDS_LIST:
        {
            if (p_ex_data->keywords.num_of_keyword)
            {
                p_data[0].request_data_ptr.p_keywords =
                    (UBYTE **)DP_Malloc(sizeof(UBYTE *) * p_ex_data->keywords.num_of_keyword);

                if (NULL != p_data[0].request_data_ptr.p_keywords)
                {
                    for (data_index = 0; data_index < num_elements; data_index ++)
                    {
                        memset(p_data[0].request_data_ptr.p_keywords[data_index], 0x00,
                            (sizeof(UBYTE) * strlen((char *)p_ex_data->keywords.keyword_list[data_index]) + 1));

                        memcpy(p_data[0].request_data_ptr.p_keywords[data_index],
                                p_ex_data->keywords.keyword_list[data_index],
                                strlen((char *)p_ex_data->keywords.keyword_list[data_index]));
                    }
                }
            }
        }
        break;

        case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
        {
            if (p_ex_data->critics_review.num_of_critics)
            {
                p_data[0].request_data_ptr.p_critics_review =
                    (UBYTE **)DP_Malloc(sizeof(UBYTE *) * p_ex_data->critics_review.num_of_critics);

                if (NULL != p_data[0].request_data_ptr.p_critics_review)
                {
                    for (data_index = 0; data_index < num_elements; data_index ++)
                    {
                        memset(p_data[0].request_data_ptr.p_critics_review[data_index], 0x00,
                            (sizeof(UBYTE) * strlen((char *)p_ex_data->critics_review.critics_review_list[data_index]) + 1));

                        memcpy(p_data[0].request_data_ptr.p_critics_review[data_index],
                                p_ex_data->critics_review.critics_review_list[data_index],
                                strlen((char *)p_ex_data->critics_review.critics_review_list[data_index]));
                    }
                }
            }
        }
        break;

        case DP_RMD_METADATA_AWARDS_LIST:
        {
            if (p_ex_data->awards_info.num_of_awards)
            {
                p_data[0].request_data_ptr.p_awards_info =
                    (UBYTE **)DP_Malloc(sizeof(UBYTE *) * p_ex_data->awards_info.num_of_awards);

                if (NULL != p_data[0].request_data_ptr.p_awards_info)
                {
                    for (data_index = 0; data_index < num_elements; data_index ++)
                    {
                        memset(p_data[0].request_data_ptr.p_awards_info[data_index], 0x00,
                            (sizeof(UBYTE) * strlen((char *)p_ex_data->awards_info.awards_list[data_index]) + 1));

                        memcpy(p_data[0].request_data_ptr.p_awards_info[data_index],
                                p_ex_data->awards_info.awards_list[data_index],
                                strlen((char *)p_ex_data->awards_info.awards_list[data_index]));
                    }
                }
            }
        }
        break;

        case DP_RMD_METADATA_SYNOPSIS:
        case DP_RMD_METADATA_SHORT_SYNOPSIS:
        {
            copySrcToDest((UBYTE **)&p_data->request_data_ptr.p_extended_content_data,
                p_ex_data->extended_content_data.short_synopsis, 0);
            EPGE_DBG(("retrieveMetadata: Short Synopsis : [%s]", p_data->request_data_ptr.p_extended_content_data));
        }
        break;
        case DP_RMD_METADATA_LONG_SYNOPSIS:
        {
            copySrcToDest((UBYTE **)&p_data->request_data_ptr.p_extended_content_data,
                p_ex_data->extended_content_data.long_synopsis, 0);
            EPGE_DBG(("retrieveMetadata: long_synopsis : [%s]", p_data->request_data_ptr.p_extended_content_data));
        }
        break;

        case DP_RMD_METADATA_MARKETING_MSG:
        {
            copySrcToDest((UBYTE **)&p_data->request_data_ptr.p_extended_content_data,
                p_ex_data->extended_content_data.marketing_message, 0);
            EPGE_DBG(("retrieveMetadata: marketing_message : [%s]", p_data->request_data_ptr.p_extended_content_data));
        }
        break;
        case DP_RMD_METADATA_CONTENT_URI:
        {
            copySrcToDest((UBYTE **)&p_data->request_data_ptr.p_extended_content_data,
                p_ex_data->extended_content_data.content_uri, 0);
            EPGE_DBG(("retrieveMetadata: content_uri : [%s]", p_data->request_data_ptr.p_extended_content_data));
        }
        break;
        case DP_RMD_METADATA_CHANNEL_NAME:
        {
            copySrcToDest((UBYTE **)&p_data->request_data_ptr.p_extended_content_data,
                p_ex_data->extended_content_data.channel_name, 0);
            EPGE_DBG(("retrieveMetadata: channel_name : [%s]", p_data->request_data_ptr.p_extended_content_data));
        }
        break;
        case DP_RMD_METADATA_OPPV_OPCODE:
        {
            copySrcToDest((UBYTE **)&p_data->request_data_ptr.p_extended_content_data,
                p_ex_data->extended_content_data.oppv_opcode, 0);
            EPGE_DBG(("retrieveMetadata: oppv_opcode : [%s]", p_data->request_data_ptr.p_extended_content_data));
        }
        break;
        case DP_RMD_METADATA_PDL_ASSET_ID:
        {
            copySrcToDest((UBYTE **)&p_data->request_data_ptr.p_extended_content_data,
                p_ex_data->extended_content_data.pdl_asset_id, 0);
            EPGE_DBG(("retrieveMetadata: pdl_asset_id : [%s]", p_data->request_data_ptr.p_extended_content_data));
        }
        break;
        case DP_RMD_METADATA_PDL_CONTENT_TYPE:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.pdl_content_type;
        }
        break;
        case DP_RMD_METADATA_DOWNLOAD_EXCEPTION_CODE:
        case DP_RMD_METADATA_RECORD_EXCEPTION_CODE:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.record_reason_code;
        }
        break;
        case DP_RMD_METADATA_REMINDER_STATUS:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.reminder_status;
        }
        break;
        case DP_RMD_METADATA_DOWNLOAD_STATUS:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.download_status;
        }
        break;
        case DP_RMD_METADATA_SERVICE_TYPE:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.service_type;
        }
        break;
        case DP_RMD_METADATA_RECORD_SIZE:
        {
            *((xuint64_t *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.record_size;
        }
        break;
        case DP_RMD_METADATA_LAST_PLAYBACK_POSITION:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.last_played_position;
        }
        break;
        case DP_RMD_METADATA_RECORDED_START_DATE_TIME:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.record_start_time;
        }
        break;
        case DP_RMD_METADATA_BOOKING_TIME:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.booking_start_time;
        }
        break;
        case DP_RMD_METADATA_RECORDED_DURATION:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.record_duration;
        }
        break;
        case DP_RMD_METADATA_DISK_ESTIMATED_SIZE:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.disk_estimated_size;
        }
        break;
        case DP_RMD_METADATA_RESTRICTED_FLAG:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.is_restricted;
        }
        break;
        case DP_RMD_METADATA_KEEP_FLAG:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.keep_flag;
        }
        break;
        case DP_RMD_METADATA_VIEWED_FLAG:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.is_viewed;
        }
        break;
        case DP_RMD_METADATA_IS_FULLY_VIEWED:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.is_fully_viewed;
        }
        break;
        case DP_RMD_METADATA_IS_HEP_PURCHASED:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.is_hep_purchased;
        }
        break;

        case DP_RMD_METADATA_PROGRAM_ID:
        {
            p_data->request_data_ptr.p_extended_content_data = (UBYTE *)DP_Malloc(sizeof(UBYTE) * DP_RMD_PROG_ID_LEN);
            if (NULL != p_data->request_data_ptr.p_extended_content_data)
            {
                sprintf((char *)p_data->request_data_ptr.p_extended_content_data,
                    (const char *)"dvb://%04x.%04x.%04x.%04x",
                    (unsigned int)p_ex_data->dvb_event_ref.original_network_id,
                    (unsigned int)p_ex_data->dvb_event_ref.transport_stream_id,
                    (unsigned int)p_ex_data->dvb_event_ref.service_id,
                    (unsigned int)p_ex_data->dvb_event_ref.event_id);
            }
        }
        break;

        case DP_RMD_METADATA_PDL_GROUP_ID:
        {
            p_data->request_data_ptr.p_extended_content_data = (UBYTE *)DP_Malloc(sizeof(UBYTE) * DP_RMD_PROG_ID_LEN);
            if(NULL != p_data->request_data_ptr.p_extended_content_data)
            {
                sprintf((char *)p_data->request_data_ptr.p_extended_content_data,
                        "%u",
                        (unsigned int)p_ex_data->extended_content_data.pdl_group_id);
            }
            break;
        }

        case DP_RMD_METADATA_OBJECT_ID:
        {
            /*
             * Create Object ID string with the format: "XPRG:programid"
             */
            p_data->request_data_ptr.p_extended_content_data = (UBYTE *)DP_Malloc(sizeof(UBYTE) * DP_RMD_PROG_ID_LEN);
            if (NULL != p_data->request_data_ptr.p_extended_content_data)
            {
                sprintf((char *)p_data->request_data_ptr.p_extended_content_data,
                        "%s%lu", DP_RMD_OBJECT_ID_HEADER,
                        p_ex_data->program_id);
            }
        }
        break;

        case DP_RMD_METADATA_CHANNEL_NUMBER:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.channel_number;
        }
        break;

        case DP_RMD_METADATA_PLAYING_FLAG:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.is_playing;
        }
        break;

        case DP_RMD_METADATA_LOCKED_FLAG:
        {
            *((UBYTE *)p_data->request_data_ptr.p_extended_content_data) =
                p_ex_data->extended_content_data.is_blocked;
        }
        break;

        default:
        {
            EPGE_ERROR_DBG(("Invalid MetaData Property"));
        }
        break;
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return(return_status);
}

static ULONG generateUniqueMetadataHandle(void)
{
    static ULONG last_metadata_handle = 0;

    ++last_metadata_handle;

    if (last_metadata_handle == DP_RMD_INVALID_HANDLE)
    {
        ++last_metadata_handle;
    }

    EPGE_DBG(("generateUniqueMetadataHandle: Session hanlde:[%ld]", last_metadata_handle));
    return last_metadata_handle;
}


static DP_RMD_STATUS performRequestToAgent(DP_RMD_REQUEST_INFO_NODE * request_node)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS               int_status = SYSTEM_STATUS_NOT_OK;
    DP_PKR_PAYLOAD              pvr_req_payload = {0};
    DP_RMD_Response_Handle      response_handle = 0;
    DP_RMD_RESULT_INFO_NODE *   result_node  = NULL;

    EPGE_ENTRY_DBG((__FUNCTION__));

    return_status = createResultNode(&response_handle, &result_node);
    if(DP_RMD_STATUS_OK == return_status)
    {
        /** TODO: The following code of invoking agent specific requests should
         * be part of MDA. And also one optimization is acheived if all the
         * agents operate on global filters, instead of copying specific filters.
         */
        result_node->request_handle     = request_node->request_handle;
        result_node->retrieval_source   = request_node->retrieval_source;
        request_node->response_handle   = response_handle;

        EPGE_DBG(("response_node is created, response_handle = %ld, request_handle = %ld",
            response_handle, request_node->request_handle));

        if(DP_RMD_RETRIEVAL_SOURCE_LOCAL_PVR == request_node->retrieval_source)
        {
            /* Allocating the memory for extended data to store the result data */
            result_node->data = (DP_METADATA_EXTENDED_INT *)DP_Malloc(sizeof(DP_METADATA_EXTENDED_INT));
            if (NULL != result_node->data)
            {
                memset(result_node->data, 0x0, sizeof(DP_METADATA_EXTENDED_INT));
            }
            return_status = copyPVRRequestParams(
                                request_node->num_of_filters,
                                request_node->filter_params,
                                &(request_node->agent_req_info.pvr_req_params));
            if(DP_RMD_STATUS_OK == return_status)
            {
                pvr_req_payload.caller_handler = MDM_PKR_Handler;
                pvr_req_payload.request_param = request_node;
                pvr_req_payload.response_param = result_node;

                /* Handle the request in DP context */
                if (!SYSTEM_STATUS_IS_OK(int_status = DP_PostEventToDPTask(DP_EVENT_MDM_START,
                                                          (const void *)&pvr_req_payload,
                                                          sizeof(DP_PKR_PAYLOAD))))
                {
                    return_status = DP_RMD_STATUS_NOT_OK;

                    EPGE_ERROR_DBG(("DP_PostEventToDPTask() failed, int_status = 0x%08X",
                        int_status));
                }
                else
                {
                    return_status = DP_RMD_STATUS_OK;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("copyPVRRequestParams failed, status = 0x%08X",
                    return_status));
            }
        }
        else
        {
            return_status = RMD_MDA_RequestMetadata(request_node);
        }

        if(DP_RMD_STATUS_OK != return_status)
        {
            destroyResultNode(response_handle);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("createResultNode failed, status = 0x%08X",
                        return_status));
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}

static DP_RMD_STATUS copyPVRRequestParams(
                        _in_ ULONG                          num_of_filters,
                        _in_ DP_RMD_FILTER_CONFIG_PARAMS *  filter_params,
                        _in_out_ DP_RMD_PVR_REQUEST_INFO *  pvr_req_params)
{
    USHORT          indx = 0U;
    STATUS          cu_status = ERROR;
    DP_RMD_STATUS   return_status = DP_RMD_STATUS_NOT_OK;

    EPGE_ENTRY_DBG((__FUNCTION__));

    for(indx = 0U; indx < num_of_filters; indx++)
    {
        if(DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER == filter_params[indx].filter_type)
        {
            cu_status = CU_GetContentReference(
                        (UBYTE *)filter_params[indx].config_info.p_config_value,
                        CU_GET_REF_TYPE_PROGRAM_ID,
                        &(pvr_req_params->program_id),
                        sizeof(ULONG)
                       );
            if(OK == cu_status)
            {
                strncpy_s(
                        (char *)pvr_req_params->content_identifier,
                        sizeof(pvr_req_params->content_identifier),
                        (const char *)filter_params[indx].config_info.p_config_value,
                        DP_RMD_MAX_IDENTIFIER_LENGTH
                       );
                return_status = DP_RMD_STATUS_OK;
            }
            else
            {
                EPGE_ERROR_DBG(("CU_GetContentReference failed, status = %d",
                                cu_status));
            }
            break;
        }
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return return_status;
}


static DP_RMD_STATUS getListSize(
                        _in_ DP_RMD_Response_Handle         response_handle,
                        _in_ DP_RMD_METADATA_PROPERTIES     property_type,
                        _in_out_ ULONG *                    list_size)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_RESULT_INFO_NODE *   res_node = NULL;
    DP_METADATA_EXTENDED_INT *  p_ex_data = NULL;

    if (NULL == (res_node = getResultInfoNode(response_handle)))
    {
        return_status = DP_RMD_STATUS_INVALID_PARAMETER;

        EPGE_ERROR_DBG(("getResultInfoNode() failed for response_handle: %ld",
            response_handle));
    }
    else
    {
        return_status = DP_RMD_STATUS_OK;
        p_ex_data = (DP_METADATA_EXTENDED_INT *)res_node->data;

        switch (property_type)
        {
            /* String Properties */
            case DP_RMD_METADATA_SHORT_SYNOPSIS:
            case DP_RMD_METADATA_SYNOPSIS:
                if (p_ex_data->extended_content_data.short_synopsis[0] != '\0')
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_LONG_SYNOPSIS:
                if (p_ex_data->extended_content_data.long_synopsis[0]!= '\0')
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_MARKETING_MSG:
                if (p_ex_data->extended_content_data.marketing_message[0]!= '\0')
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_CONTENT_URI:
                if (p_ex_data->extended_content_data.content_uri[0]!= '\0')
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_CHANNEL_NAME:

                if (p_ex_data->extended_content_data.channel_name[0]!= '\0')
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_DISK_QUOTA_NAME:

                if (p_ex_data->extended_content_data.disk_quota_name[0]!= '\0')
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_OPPV_OPCODE:

                if (p_ex_data->extended_content_data.oppv_opcode[0]!= '\0')
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_PDL_ASSET_ID:
                if (p_ex_data->extended_content_data.pdl_asset_id[0]!= '\0')
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_PDL_GROUP_ID:
                if (p_ex_data->extended_content_data.pdl_group_id != 0)
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_CREDITLIST:
                *list_size = p_ex_data->credit_list.num_credits;
                break;

            case DP_RMD_METADATA_MEDIA_INFO_LIST:
                /* Only one count is supported in pcdb */
                *list_size = p_ex_data->credit_media_list.num_of_media;
                break;

            case DP_RMD_METADATA_AUDIO_LANG_LIST:
                *list_size = p_ex_data->audio_lang.num_of_lang;
                break;

            case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
                *list_size = p_ex_data->subtitle_lang.num_of_lang;
                break;

            case DP_RMD_METADATA_KEYWORDS_LIST:
                *list_size = p_ex_data->keywords.num_of_keyword;
                break;

            case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
                *list_size = p_ex_data->critics_review.num_of_critics;
                break;

            case DP_RMD_METADATA_AWARDS_LIST:
                *list_size = p_ex_data->awards_info.num_of_awards;
                break;

            /*Integer Properties*/
            case DP_RMD_METADATA_CHANNEL_NUMBER:
                if (p_ex_data->extended_content_data.channel_number != 0)
                {
                    *list_size = 1;
                }
                break;
            case DP_RMD_METADATA_DOWNLOAD_EXCEPTION_CODE:
            case DP_RMD_METADATA_RECORD_EXCEPTION_CODE:
                if (p_ex_data->extended_content_data.record_reason_code != 0)
                {
                    *list_size = 1;
                }
                break;
            case DP_RMD_METADATA_CONTENT_STATUS:
                if (p_ex_data->extended_content_data.content_status != 0)
                {
                    *list_size = 1;
                }
                break;
            case DP_RMD_METADATA_REMINDER_STATUS:
                if (p_ex_data->extended_content_data.reminder_status != 0)
                {
                    *list_size = 1;
                }
                break;
            case DP_RMD_METADATA_DOWNLOAD_STATUS:
                if (p_ex_data->extended_content_data.download_status != 0)
                {
                    *list_size = 1;
                }
                break;
            case DP_RMD_METADATA_SERVICE_TYPE:
                if (p_ex_data->extended_content_data.service_type != 0)
                {
                    *list_size = 1;
                }
                break;
            case DP_RMD_METADATA_PDL_CONTENT_TYPE:
                if (p_ex_data->extended_content_data.pdl_content_type != 0)
                {
                    *list_size = 1;
                }
                break;

            /* Long Properties*/
            case DP_RMD_METADATA_RECORDED_START_DATE_TIME:
                if (p_ex_data->extended_content_data.record_start_time != 0)
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_BOOKING_TIME:
                if (p_ex_data->extended_content_data.booking_start_time != 0)
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_RECORDED_DURATION:
                if (p_ex_data->extended_content_data.record_duration != 0)
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_DISK_ESTIMATED_SIZE:
                if (p_ex_data->extended_content_data.disk_estimated_size != 0)
                {
                    *list_size = 1;
                }
                break;

            case DP_RMD_METADATA_KEEP_FLAG:
                if (p_ex_data->extended_content_data.keep_flag != 0)
                {
                    *list_size = 1;
                }
                break;

            /* For PCDB default count is 1 */
            default:
                *list_size = 1;
                break;
        }
    }

    EPGE_DBG(("getListSize: returned List Size: [%ld]", *list_size));

    return return_status;
}


/******************************************************************************
 *  Function Name : rmdRequestCacheInfo
 *****************************************************************************/
 /*!
 * @Brief   This function is used for getting the response handle for
 *          retrieving the Cache MetaData.
 *
 * @Params:
 *             [IN] :  cache_request_info   Pointer to the  Cache Request Info
 *                                          i.e., API_MDM_CACHE_REQUEST_INFO.
 *                                          Only DVB / XTV locator is expected to be
 *                                          set for MDM sync requests. Any other
 *                                          request info params set will be neglected.
 *
 *             [OUT]:  response_handle      Response Handle which will be used for
 *                                          retrieving the Cache MetaData. Internally
 *                                          response handle will hold XTV locator
 *
 *@return:
 *          DP_MDM_STATUS_OK                 - All is Well
 *          DP_MDM_STATUS_NOT_OK             - Failed to get the response Handle
 *          DP_MDM_STATUS_INVALID_PARAMETER  - Invalid Input Parameters
 *
 *****************************************************************************/
static DP_RMD_STATUS rmdRequestCacheInfo(
                            DP_MDM_CACHE_REQUEST_INFO * cache_request_info,
                            DP_RMD_Request_Handle *     request_handle)
{
    uint8_t *       content_identifier = NULL;
    DP_RMD_STATUS   return_status = DP_RMD_STATUS_NOT_OK;
    LOCATOR         loc = { 0 };
    LOCATOR         xtv_loc = { 0 };
    LOCATOR *       p_xtv_loc = NULL;
    uint32_t        actual_count = 0;

    EPGE_ENTRY_DBG((__FUNCTION__));

    do
    {
        /* 01. Get the Content Identifier from the Filter Params */
        content_identifier = rmdCacheRequest_GetContentIdentifier(cache_request_info);

        /* 02. Content identifier is not set, will not be able to process the request */
        if(NULL == content_identifier)
        {
            EPGE_ERROR_DBG(("Failed to get content_identifier"));
            return_status = DP_RMD_STATUS_INVALID_PARAMETER;
            break;
        }

        /* 03. Get locator from content identifier */
        if (OK != LPS_API_UTIL_GetLocatorFromCU(content_identifier, &loc))
        {
            EPGE_ERROR_DBG(("Failed to fetch locator from CI"));
            return_status = DP_RMD_STATUS_NOT_OK;
            break;
        }

        /* 04. Process as per locator type */
        if (IS_LOCATOR_TYPE_DVB_EVENT(loc.loc_type))
        {
            /* 04.1. If DVB locator fetch XTV locator */
            if (DP_RMD_STATUS_OK != getXTVLocatorFromDVBLocator(&loc, &xtv_loc))
            {
                /* This is also the case for event not booked */
                EPGE_ERROR_DBG(("Failed to fetch XTV locator from DVB locator"));
                actual_count = 0;
                break;
            }
            else
            {
                /* There is a valid XTV entry for given DVB locator */
                actual_count = 1;
            }
        }
        else if (LOCATOR_TYPE_XTV_EVENT == loc.loc_type)
        {
            /* 04.2. Already XTV locator */
            memcpy(&xtv_loc, &loc, sizeof(LOCATOR));
            actual_count = 1;
        }
        else if(LOCATOR_TYPE_IP_EVENT == loc.loc_type)
        {
            /* 04.3. If DVB locator fetch XTV locator */
            if (DP_RMD_STATUS_OK != getXTVLocatorFromIPLocator(&loc, &xtv_loc))
            {
                /* This is also the case for event not booked */
                EPGE_ERROR_DBG(("Failed to fetch XTV locator from IP locator"));
                actual_count = 0;
                break;
            }
            else
            {
                /* There is a valid XTV entry for given IP Event locator */
                actual_count = 1;
            }
        }
        else
        {
            /* 04.3. Unknown Locator type */
            EPGE_ERROR_DBG(("Unknown locator type [%ld]", loc.loc_type));
            return_status = DP_RMD_STATUS_NOT_OK;
            break;
        }

        EPGE_DBG(("Got XTV event xprog_id = [%ld]", xtv_loc.loc.xtv_prog_id));

        /* 05. If results are available */
        if (actual_count)
        {
            if (NULL == (p_xtv_loc = DP_Malloc(sizeof(LOCATOR))))
            {
                EPGE_ERROR_DBG(("Failed to allocate memory for LOCATOR"));
                break;
            }

            memset(p_xtv_loc, 0x00, sizeof(LOCATOR));
            memcpy(p_xtv_loc, &xtv_loc, sizeof(LOCATOR));
        }
        else
        {
            p_xtv_loc = (LOCATOR *)DP_RMD_INVALID_HANDLE;
        }

        *request_handle = (DP_RMD_Request_Handle)p_xtv_loc;
        cache_request_info->actual_count = actual_count;
        return_status = DP_RMD_STATUS_OK;

    } while(false);

    /* clean up memory in case of failure */
    if (DP_RMD_STATUS_OK != return_status)
    {
        if (NULL != p_xtv_loc)
        {
            DP_Free(p_xtv_loc);
        }
    }

    EPGE_EXIT_DBG((__FUNCTION__));

    return (return_status);
}

static uint8_t * rmdCacheRequest_GetContentIdentifier(
                    DP_MDM_CACHE_REQUEST_INFO * cache_request_info)
{
    uint8_t *   content_identifier = NULL;
    uint32_t    filter_index = 0;

    EPGE_ENTRY_DBG((__FUNCTION__));

    /* Get Content Identifier from given Filter Params */
    for(filter_index = 0;
        filter_index < cache_request_info->num_filters;
        filter_index++)
    {
        /* Check for Content ID Filter type */
        if(DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER ==
                cache_request_info->p_filter_params[filter_index].filter_type)
        {
            content_identifier =
                    (uint8_t *)cache_request_info->p_filter_params[filter_index].config_info.p_config_value;
            EPGE_DBG(("rmdCacheRequest_GetContentIdentifier: CI = [%s]", content_identifier));
            break;
        }
    }

    EPGE_EXIT_DBG((__FUNCTION__));
    return (content_identifier);
}

static DP_RMD_STATUS getXTVLocatorFromDVBLocator(
                            LOCATOR *dvb_event_locator,
                            LOCATOR *xtv_locator)
{
#define GET_XTV_LOC_RESULT_NUM  (4)
    DBP_CONTENT_RES_PROP_VALUE prop_val[GET_XTV_LOC_RESULT_NUM]
                                            = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_REQUEST request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT result               = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_REQUEST_RESULT req_res      = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    ULONG prop_id_list[]                    = {
                                                 EMD_PLANNER_PROP_PROGRAMID,
                                                 EMD_PLANNER_PROP_RECORD_BOOKING_STATUS,
                                                 EMD_PLANNER_PROP_CONTENT_STATUS,
                                                 EMD_PLANNER_PROP_XTV_EVENT_STATUS
                                              };
    ULONG result_list[GET_XTV_LOC_RESULT_NUM] = {0};
    DBP_CONTENT_PROPERTY ppvr_property[5]   = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DP_RMD_STATUS return_status             = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS sstatus                   = DP_API_STATUS_NOT_OK;
    GENRE_SCH_GRID_EVENT evt_grid_item      = {0};
    ULONG event_start_time                  = 0;
    NDS_TIME evt_time                       = {0};
    BOOLEAN is_event_booked                 = FALSE;
    ULONG prog_id                           = DBP_INVALID_PROGRAM_ID;
    ULONG rec_booking_status                = 0;
    ULONG content_status                    = 0;
    ULONG xtv_event_status                  = 0;
    USHORT no_of_result                     = GET_XTV_LOC_RESULT_NUM;
    UBYTE offset                            = 0;

    /* Need to fetch the event start time */
    if (OK == DVBEIM_GetSchGridEventInfo(dvb_event_locator, &evt_grid_item))
    {
        evt_time.mutc = evt_grid_item.event_start_time;
        evt_time.mjd  = evt_grid_item.event_start_day;
        APINdsTimeToAnsiTimeType(&evt_time, &event_start_time);

        /* Request properties */
        req_res.request = &request;
        request.prep_stmt_idx = PVRDB_SQL_PREPARE_STMT_GET_CONTENT_BY_EVENT_REF_START_TIME;
        request.content_req_prop.num_props = sizeof(prop_id_list)/sizeof(ULONG);
        request.content_req_prop.prop_id_list = &prop_id_list[0];
        request.filter_content.content_property = &ppvr_property[0];
        request.num_of_req_results = 1;

        DBP_UPDATE_PRIV_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_EVENT_REF,
            &dvb_event_locator->loc.evt_ref, sizeof(DVB_EVENT_REF), request.filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_EVENT_START_TIME,
            event_start_time, request.filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_TEMP_BOOKED,
            FALSE, request.filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IS_SHOW,
            TRUE, request.filter_content.num_of_properties);

        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_IS_DELETED,
            FALSE, request.filter_content.num_of_properties);

        /* Responce properties */
        req_res.result = &result;
        result.content_res_props = &prop_val[0];
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &prog_id, offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &rec_booking_status, offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &content_status, offset);
        DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &xtv_event_status, offset);

        sstatus = DBP_GetContentPropertiesEx(&req_res);

        DBP_Util_IsEventBooked(rec_booking_status, content_status, xtv_event_status, &is_event_booked);

        EPGE_DBG(("status: 0x%0X is_event_booked[%u] prog_id[%u] rec_s[%u] cont_s[%u] evt_s[%u]",
            sstatus, is_event_booked, prog_id, rec_booking_status, content_status, xtv_event_status));

        if ((SYSTEM_STATUS_IS_OK(sstatus)) && (TRUE == is_event_booked) &&
            (DBP_INVALID_PROGRAM_ID != prog_id))
        {
            xtv_locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_locator->loc.xtv_prog_id = prog_id;
            return_status = DP_RMD_STATUS_OK;
        }
    }
    /* For IP service, out of bound case should not depend on start time */
    else if (ORIGIN_TYPE_REMOTE_NETWORK == dvb_event_locator->origin_type)
    {
        sstatus = PVRQUERY_Util_GetNumberPropertiesByEvtRef(&dvb_event_locator->loc.evt_ref,
                                            0, (EMD_PLANNER_PROP *)&prop_id_list, &result_list[0],
                                            &no_of_result, UPDATE_FROM_APP);

        prog_id = result_list[0];

        DBP_Util_IsEventBooked(result_list[1], result_list[2], result_list[3], &is_event_booked);

        EPGE_DBG(("status: 0x%0X is_event_booked[%u] prog_id[%u] rec_s[%u] cont_s[%u] evt_s[%u]",
            sstatus, is_event_booked, prog_id, result_list[1], result_list[2], result_list[3]));

        if ((SYSTEM_STATUS_IS_OK(sstatus)) && (TRUE == is_event_booked) &&
            (DBP_INVALID_PROGRAM_ID != prog_id))
        {
            xtv_locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
            xtv_locator->loc.xtv_prog_id = prog_id;
            return_status = DP_RMD_STATUS_OK;
        }
    }
    else
    {
        return_status = DP_RMD_STATUS_NOT_OK;
        EPGE_ERROR_DBG(("DVBEIM_GetSchGridEventInfo() failed status: 0x%08X", sstatus));
    }

    return return_status;
}

static DP_RMD_STATUS getXTVLocatorFromIPLocator(
                            LOCATOR *ip_event_locator,
                            LOCATOR *xtv_locator)
{
    DP_RMD_STATUS   return_status = DP_RMD_STATUS_NOT_OK;
    ULONG           program_id = DBP_INVALID_PROGRAM_ID;

    xtv_locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
    if (DP_API_STATUS_OK == PVRQUERY_Util_GetPlannerProgramIDFromIPProgramID(
                                    ip_event_locator->loc.ip_evt_loc.programme_id,
                                    &program_id))
    {
        xtv_locator->loc.xtv_prog_id = program_id;
        return_status = DP_RMD_STATUS_OK;
    }
    else
    {
        return_status = DP_RMD_STATUS_NOT_OK;

        EPGE_ERROR_DBG(("getXTVLocatorFromDVBLocator: DBP_Util_GetPlannerProgramIDFromIPProgramID() failed"));
    }

    return return_status;
}

static DP_RMD_STATUS rmdRetrieveCacheInfo(
                        DP_RMD_Request_Handle   request_handle,
                        uint32_t                start_index,
                        uint32_t                p_num_elements,
                        DP_RMD_DATA *           p_data)
{
#define NUM_PROPS (11)
    DP_RMD_STATUS           return_status  = DP_RMD_STATUS_NOT_OK;
    DBP_CONTENT_RES_PROP_VALUE prop_val[NUM_PROPS]
                                            = {INITIALIZE_DBP_CONTENT_RES_PROP_VALUE};
    DBP_CONTENT_REQUEST request             = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT result               = INITIALIZE_DBP_CONTENT_RESULT;
    DBP_CONTENT_REQUEST_RESULT req_res      = INITIALIZE_DBP_CONTENT_REQUEST_RESULT;
    DBP_CONTENT_PROPERTY ppvr_property[]    = {INITIALIZE_DBP_CONTENT_PROPERTY};
    ULONG prop_id_list[NUM_PROPS]           = {0};
    ULONG result_list[NUM_PROPS]            = {0};
    UBYTE                   offset          = 0;

    EPGE_ENTRY_DBG((__FUNCTION__));

    do
    {
        /* Request properties */
        req_res.request = &request;
        request.content_req_prop.prop_id_list = &prop_id_list[0];
        request.filter_content.content_property = &ppvr_property[0];
        request.num_of_req_results = 1;

        DBP_UPDATE_INT_CONTENT_PROP(ppvr_property, EMD_PLANNER_PROP_PROGRAMID,
            ((LOCATOR *)request_handle)->loc.xtv_prog_id, request.filter_content.num_of_properties);

        if (DP_RMD_STATUS_OK !=
                setPlannerPropertyIDForMetadataProperty(p_num_elements, p_data,
                                                prop_id_list, &request.content_req_prop.num_props))
        {
            EPGE_DBG(("setPlannerPropertyIDForMetadataProperty failed"));
            break;
        }

        if (0 == request.content_req_prop.num_props)
        {
            EPGE_DBG(("Property count is zero"));
            break;
        }

        /* Responce properties */
        req_res.result = &result;
        result.content_res_props = &prop_val[0];

        for (offset = 0; offset < request.content_req_prop.num_props; /* Inc is NA */)
        {
            DBP_UPDATE_INT_CONTENT_RES_PROP(prop_val, &result_list[offset], offset);
        }

        if (DP_API_STATUS_OK != DBP_GetContentPropertiesEx(&req_res))
        {
            EPGE_DBG(("DBP_GetContentProperties: failed"));
            break;
        }

        return_status = setMetadataPropertyfromPlannerProperty(
                            p_num_elements,
                            p_data,
                            &result_list[0]);

    }while(0);

    EPGE_EXIT_DBG((__FUNCTION__));

    return (return_status);
}


static DP_RMD_STATUS setPlannerPropertyIDForMetadataProperty(
                        ULONG                   num_elements,
                        DP_RMD_DATA *           p_data,
                        ULONG *                 ppvr_res_content,
                        ULONG *                 property_count)
{
    uint32_t        indx = 0;
    DP_RMD_STATUS   return_status  = DP_RMD_STATUS_OK;
    DP_RMD_DATA *   mdm_data = NULL;

    for (indx = 0; indx < num_elements; indx++)
    {
        mdm_data = &p_data[indx];
        switch (p_data[indx].metadata_property_type)
        {
            case DP_RMD_METADATA_BOOKING_TYPE:
            {
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_BOOKING_TYPE;
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_STRATEGY_RECORD;
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_STRATEGY_REMIND;
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_IS_MANUAL_RECORD;
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT;
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_IS_AUTO_TUNE;
            }
            break;

            case DP_RMD_METADATA_RECORD_STATUS:
            {
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_IS_FAILED;
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_RECORD_BOOKING_STATUS;
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_CONTENT_STATUS;
            }
            break;

            case DP_RMD_METADATA_CONTENT_STATUS:
            {
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_CONTENT_STATUS;
                break;
            }

            case DP_RMD_METADATA_PLAYBACK_AVAILABLE_STATUS:
            {
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_IS_PROGRESSIVE_VIEW_ALLOWED;
                break;
            }

            case DP_RMD_METADATA_LOCKED_FLAG:
            case DP_RMD_METADATA_KEEP_FLAG:
            {
                ppvr_res_content[(*property_count)++] = EMD_PLANNER_PROP_KEEP_FLAG;
            }
            break;

            default:
            {
                EPGE_ERROR_DBG(("Invalid Cache MDM Property. mdm_property : 0x%08X",
                                p_data->metadata_property_type));
                return_status = DP_RMD_STATUS_NOT_OK;
            }
            break;
        }

        if (return_status != DP_RMD_STATUS_OK)
        {
            break;
        }
    }

    return return_status;
}


static DP_RMD_STATUS setMetadataPropertyfromPlannerProperty(
                        ULONG                   num_elements,
                        DP_RMD_DATA *           p_data,
                        ULONG *                 ppvr_res_content)
{
    ULONG           indx = 0;
    DP_RMD_STATUS   return_status  = DP_RMD_STATUS_OK;
    DP_RMD_DATA *   mdm_data = NULL;
    ULONG           property_count = 0;

    for (indx = 0, property_count = 0; indx < num_elements; indx++)
    {
        mdm_data = &p_data[indx];
        switch (mdm_data->metadata_property_type)
        {
            case DP_RMD_METADATA_BOOKING_TYPE:
            {
                convertToDPMDMBookingDetails(ppvr_res_content, &property_count,
                                    &mdm_data->request_data_ptr.booking_details);
            }
            break;

            case DP_RMD_METADATA_RECORD_STATUS:
            {
                /* EMD_PLANNER_PROP_IS_FAILED property is checked to determine record status */
                if (false == (bool)(ppvr_res_content[property_count++]))
                {
                    mdm_data->request_data_ptr.record_details.record_status =
                        convertToDPMDMRecordStatus(ppvr_res_content[property_count++]);
                }
                else
                {
                    mdm_data->request_data_ptr.record_details.record_status = DP_RMD_RECORD_STATUS_FAILED;
                    property_count++;
                }
                mdm_data->request_data_ptr.record_details.content_status =
                    convertToDPMDMContentStatus(ppvr_res_content[property_count++]);
            }
            break;

            case DP_RMD_METADATA_CONTENT_STATUS:
            {
                *((ULONG *)(mdm_data->request_data_ptr.p_extended_content_data)) =
                    (ULONG)(convertToDPMDMContentStatus(ppvr_res_content[property_count++]));
                break;
            }

            case DP_RMD_METADATA_PLAYBACK_AVAILABLE_STATUS:
            {
                *((bool *)mdm_data->request_data_ptr.p_extended_content_data) =
                    (bool)(ppvr_res_content[property_count++]);
                break;
            }

            case DP_RMD_METADATA_KEEP_FLAG:
            {
                *((UBYTE *)mdm_data->request_data_ptr.p_extended_content_data) =
                        ppvr_res_content[property_count++];
            }
            break;

            case DP_RMD_METADATA_LOCKED_FLAG:
            {
                *((UBYTE *)mdm_data->request_data_ptr.p_extended_content_data) =
                        ppvr_res_content[property_count++];
            }
            break;

            default:
            {
                EPGE_ERROR_DBG(("Invalid Cache MDM Property. mdm_property : 0x%08X",
                                mdm_data->metadata_property_type));
                return_status = DP_RMD_STATUS_NOT_OK;
            }
            break;
        }

        if (return_status != DP_RMD_STATUS_OK)
        {
            /* Error reading MDM property */
            break;
        }
    }

    return return_status;
}


static void convertToDPMDMBookingDetails(
                        ULONG                   *ppvr_res_content,
                        ULONG                   *property_count,
                        DP_RMD_BOOKING_DETAILS  *booking_details)
{
    DBP_BOOKING_TYPE booking_type = DBP_BOOKING_TYPE_UNDEF;
    bool is_record = false;
    bool is_remind = false;
    bool is_manual = false;
    bool is_download = false;
    bool is_auto_tune = false;

    booking_type = ppvr_res_content[(*property_count)++];
    is_record =  ppvr_res_content[(*property_count)++];
    is_remind = ppvr_res_content[(*property_count)++];
    is_manual = ppvr_res_content[(*property_count)++];
    is_download = ppvr_res_content[(*property_count)++];
    is_auto_tune = ppvr_res_content[(*property_count)++];

    EPGE_DBG(("convertToDPMDMBookingDetails : booking_type : %u, is_record : %d, \
                is_remind : %d, is_manual : %d, is_download : %d, is_auto_tune : %d\n",
                booking_type, is_record, is_remind, is_manual, is_download, is_auto_tune));

    if(is_manual)
    {
        booking_details->booking_type = DP_RMD_BOOKING_TYPE_RECORD;
        booking_details->base_type = DP_RMD_BASE_TYPE_TIMER;

        if(booking_type & DBP_BOOKING_TYPE_RECURRING)
        {
            booking_details->booking_source = DP_RMD_BOOKING_SOURCE_TIME_BASED_SIGNUP;
        }
        else
        {
            booking_details->booking_source = DP_RMD_BOOKING_SOURCE_USER;
        }
    }
    else if (is_download || is_remind)
    {
        if(is_download)
        {
            booking_details->booking_type = DP_RMD_BOOKING_TYPE_DOWNLOAD;
            booking_details->base_type = DP_RMD_BASE_TYPE_DOWNLOAD;
        }
        else if(is_remind)
        {
            booking_details->booking_type = DP_RMD_BOOKING_TYPE_REMINDER;
            if (is_auto_tune)
            {
                booking_details->base_type = DP_RMD_BASE_TYPE_AUTOTUNE;
            }
            else
            {
                booking_details->base_type = DP_RMD_BASE_TYPE_EPG;
            }
        }

        if(booking_type & DBP_BOOKING_TYPE_REMBOOK)
        {
            booking_details->booking_source = DP_RMD_BOOKING_SOURCE_REMOTE;
        }
        else
        {
            booking_details->booking_source = DP_RMD_BOOKING_SOURCE_USER;
        }
    }
    else if(booking_type & DBP_BOOKING_TYPE_PUSH)
    {
        booking_details->booking_type = DP_RMD_BOOKING_TYPE_RECORD;
        booking_details->base_type = DP_RMD_BASE_TYPE_EPG;
        booking_details->booking_source = DP_RMD_BOOKING_SOURCE_PUSH_SIGNUP;
    }
    else if(is_record)
    {
        booking_details->booking_type = DP_RMD_BOOKING_TYPE_RECORD;
        booking_details->base_type = DP_RMD_BASE_TYPE_EPG;
        if(booking_type & DBP_BOOKING_TYPE_SERIES)
        {
            booking_details->booking_source = DP_RMD_BOOKING_SOURCE_SERIES_SIGNUP;
        }
        else if(booking_type & DBP_BOOKING_TYPE_REMBOOK)
        {
            booking_details->booking_source = DP_RMD_BOOKING_SOURCE_REMOTE;
        }
        else
        {
            booking_details->booking_source = DP_RMD_BOOKING_SOURCE_USER;
        }
    }
}


static DP_RMD_RECORD_STATUS convertToDPMDMRecordStatus(ULONG rec_status)
{
    DP_RMD_RECORD_STATUS dp_mdm_record_status = DP_RMD_RECORD_STATUS_UNDEF;
    uint8_t indx = 0;

    for (indx = 0; indx < NELEMENTS(f_dp_mdm_record_status_map); indx++)
    {
        if (rec_status == f_dp_mdm_record_status_map[indx].booking_status)
        {
            dp_mdm_record_status = f_dp_mdm_record_status_map[indx].dp_mdm_record_status;
            break;
        }
    }

    return dp_mdm_record_status;
}


static DP_RMD_CONTENT_STATUS convertToDPMDMContentStatus(ULONG content_status)
{
    DP_RMD_CONTENT_STATUS dp_mdm_content_status = DP_RMD_CONTENT_STATUS_UNDEF;
    uint8_t indx = 0;

    for (indx = 0; indx < NELEMENTS(f_dp_mdm_content_status_map); indx++)
    {
        if (content_status == f_dp_mdm_content_status_map[indx].content_status)
        {
            dp_mdm_content_status = f_dp_mdm_content_status_map[indx].dp_mdm_content_status;
            break;
        }
    }

    return dp_mdm_content_status;
}
#endif /* FEATURE_RICH_METADATA */

