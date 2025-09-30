/**********************************************************************
 *  Copyright (c) NDS Limited 2012-2013
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  NDS Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ***********************************************************************
 *
 *  Project Name         : AppEngine
 *  Task/Module Name     :Data Retriever
 *  File Name            : dataretriever.c
 *  Author               :  Kartikay Singh
 *  Originated           : 07.12.2012
 *  Description          : AppEngine spurce file for Data Retriever module.
 *                         Data Retriever module provides interfaces to internal
 *                         modules of AppEngine to fetch metadata they require.
 **********************************************************************/

#ifdef FEATURE_DATA_RETRIEVER

/* Std includes */
#include "type.h"
#include "device.h"

#include <string.h>
#include <stdlib.h>
#include <nds/xstd.h>

/* System common headers */
#include "xtv1_037.h"
#include "pcdbif_rmd.h"

/* Middleware includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "api_ffs.h"
#include "applog.h"
#include "appbase.h"
#include "api_cmm.h"
#include "apigui.h"

/* CMCF Inc */
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"

/*MW service include*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "vws_mem.h"

#include "dp_mdm.h"
#include "content_util.h"
#include "purchase.h"
#include "locator.h"
#include "dataretriever.h"
#include "dp_mem.h"


#include "dvbsim.h"
#include "dvbeim.h"
#include "xtveim.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)    EPGE_DR_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define MAX_REGION_ID_LEN 12
#define ARR_ELEMENTS(array) (sizeof(array)/sizeof(array[0]))
#define MAP_MDM_STATUS(status) \
        ((status == DP_RMD_STATUS_OK) ? OK : ERROR)

/*Below macro has been defined as per DR_REQ_TYPE_PLAYBACK_DATA
    While adding new DR_REQ_TYPE , this value should be updated, if required.*/
#define MAX_DATASET_INFO_COUNT (2)

/* MDM Property sets required to create DR request against specific DR_REQ_TYPE*/
#ifndef FEATURE_HEP_BILL_ON_VIEW
#define PB_CONTENT_DETAILS { DP_RMD_METADATA_BASE_CONTENT_DATA, DP_RMD_METADATA_GENRE_LIST, DP_RMD_METADATA_PDL_CONTENT_TYPE}      /*playback content details properties*/
#else
#define PB_CONTENT_DETAILS { DP_RMD_METADATA_BASE_CONTENT_DATA, DP_RMD_METADATA_GENRE_LIST, DP_RMD_METADATA_PDL_CONTENT_TYPE, DP_RMD_METADATA_IS_HEP_PURCHASED, DP_RMD_METADATA_REPORTED_VIEWED}      /*playback content details properties*/
#define PB_BILLING_DETAILS {DP_RMD_METADATA_REPORTED_VIEWED}
#endif /* FEATURE_HEP_BILL_ON_VIEW */
#define PB_DELIVERY_DETAILS {DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY}                                                              /*playback delivery details properties*/

/*It holds MDM Dataset informations */
typedef struct _DR_DATASET_INFO
{
    DP_RMD_MetadataSet_Handle handle;
    DP_RMD_METADATA_PROPERTIES *properties;    /* pointing to properties array against DR_REQ_TYPE*/
    USHORT num_properties;                     /* total num of properties which are pointing by properties pointer against DR_REQ_TYPE*/
} DR_DATASET_INFO;

typedef struct _DR_MDM_REQUEST_INFO
{
    DP_RMD_RETRIEVAL_TYPE retrieval_type;   /* mdm retrieval type corresponds to each request created for MDM query*/
    DR_DATASET_INFO *dataset_info;           /* data set handle and properties information per MDM request */
    DP_RMD_Request_Handle request_handle;   /* mdm requset handle */
    DP_RMD_Response_Handle response_handle; /* response handle corresponding to mdm request being initiated */
    DP_RMD_Object_Handle   object_handle;   /* response object handle */
    DR_RESPONSE_STATUS response_status;     /* status of DR request, which is used to send
                                                                                 along with the DR request response in DATARETRIEVER_ResponseCallbackHandler callback */
}DR_MDM_REQUEST_INFO;

/*DR request node information per client which is being persist
    in the DR client list */
typedef struct _DR_CLIENT_REQ_INFO
{
    DR_REQ_TYPE request_type;                                   /* DR request type */
    DR_MDM_REQUEST_INFO *request_info;                          /* MDM request informations created per client */
    DATARETRIEVER_ResponseCallbackHandler response_callbk;      /* DR callback through which client will be notified the response of Dr request. */
    LOCATOR locator;                                            /* Locator info is cached.It is used to filter out responses, if multiple delivery instances are present for
                                                                                                           for the given Locator as an input filter */
    DR_CLIENT_TAG client_tag;                                           /* DR client specific tag value */
    DR_REQUEST_ID dr_request_id;                                /* Data retriever request Id to identify the client associated responses */
    UBYTE num_requests;                                         /* Total number of MDM request made for requested client */
    UBYTE num_responses;                                        /* Total no of responses obtained for the requested client */
    BOOLEAN is_notified;                                          /* To check whether response is already notified to DR Calller.
                                                                                                            i.e. If any mdm response failed while creating DR response, then no
                                                                                                            need to wait for other response and notify to DR caller about the failed response.*/
}DR_CLIENT_REQ_INFO;

/*DR list information.*/
typedef struct _DR_CLIENT_REQ_INFO_LIST
{
    DR_CLIENT_REQ_INFO client_req_info;
    struct _DR_CLIENT_REQ_INFO_LIST *next;
}DR_CLIENT_REQ_INFO_NODE;

/*************************Static variables*********************************/
static DR_CLIENT_REQ_INFO_NODE *f_dr_client_list_head = NULL;
static USHORT f_dr_request_id = INVALID_DR_REQUEST_ID;

/********************Static Functions**************************************/
static DP_RMD_STATUS SetPlaybackDeliveryParams(_in_ DP_RMD_DATA *data_list, _in_ ULONG num_dataset,
                                                     _in_ LOCATOR *loc, _out_ DR_DATA_PLAYBACK *playback_data);
static DP_RMD_STATUS RetrieveDeliveryInstanceProperties(_in_ DR_MDM_REQUEST_INFO *dr_req_info,
                                                            _in_ DP_RMD_Object_Handle *obj_handle_array,
                                                            _in_ USHORT list_size, _in_ LOCATOR *loc,
                                                            _in_ DR_REQ_TYPE request_type, _out_ DR_DATA *dr_data);
static DP_RMD_STATUS RetrieveMetadataForAllResponses(_in_ DR_CLIENT_REQ_INFO *client_req_info,
                                                            _out_ DR_DATA *dr_data);
static DP_RMD_STATUS SetPlaybackDatasetProperties(DR_REQUEST *request,_in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info);
static DP_RMD_STATUS SetClientDatasetInfo(_in_ DR_REQUEST *request,
                                            _out_ DR_CLIENT_REQ_INFO * dr_client_req_info);
static DP_RMD_STATUS CreateMetadataSetHandles(_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info);
static DP_RMD_STATUS CreateAndConfigureMetadataRequests(_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info);
static DP_RMD_STATUS SendRequests(_in_ DR_REQUEST *request,_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info);
static DP_RMD_STATUS AddToDRClientList(_in_ DR_CLIENT_REQ_INFO *dr_client_req_info);
static BOOLEAN RetrieveClientRequestInfo(_in_ ULONG request_handle,
                                            _out_ DR_CLIENT_REQ_INFO **client_req_info,
                                            _out_ DR_MDM_REQUEST_INFO **mdm_req_info);
static DR_CLIENT_REQ_INFO_NODE* GetDRClientNode(_in_ DR_REQUEST_ID dr_request_id);
static void GenerateDRRequestId(_out_ DR_REQUEST_ID *dr_request_id);
static DP_RMD_FILTER_TYPE GetMDMFilterType(_in_ DR_FILTER_TYPE dr_filter_type);
static void RemoveFromDRClientList(_in_ DR_REQUEST_ID dr_request_id);
static void SendDRResponseToRequestedClient(_in_ DR_CLIENT_REQ_INFO *dr_client_req_info,
                                                      DR_RESPONSE_STATUS notify_status);
static void DATARETRIEVER_MdmResponseHandler(_in_ DP_RMD_Request_Handle request_handle,
                                                           _in_ UBYTE response_status, _in_ DP_RMD_RETRIEVAL_TYPE request_type,
                                                           _in_ DP_RMD_ERROR_RESPONSE *error_response,
                                                           _in_ DP_RMD_Response_Handle response_handle,
                                                           DP_RMD_Object_Handle object_handle);
static DP_RMD_STATUS PopulateDataSetInfo(_in_ DP_RMD_METADATA_PROPERTIES *props,
                                            _in_ UBYTE size, _out_ DR_DATASET_INFO **dr_dataset_info);
static DP_RMD_STATUS DestroyDRAllocatedResources(_in_ DR_CLIENT_REQ_INFO *client_req_info);
static DP_RMD_STATUS SetFilterData(_in_ void *filter_data , _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param);
static DP_RMD_STATUS SetStringFilterParams(_in_ UBYTE *string_data ,
                                              _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param);
static DP_RMD_STATUS SetLongFilterParams(_in_ uint32_t *filter_data , _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param);
static void FreeDataSetInfo(_in_ DR_DATASET_INFO **dataset_list, _in_ UBYTE num_requests);
static void FreeMetadataResource(_in_ DP_RMD_DATA *data_list,
                                      _in_ ULONG num_of_dataset, _in_ ULONG num_of_entry_per_dataset,
                                      _in_ ULONG property_type);
static void FreeFilterParams(_in_ DP_RMD_REQUEST_INFO *req_info);
static DP_RMD_RETRIEVAL_TYPE MapMdmPropertyTypeToReqType(DP_RMD_METADATA_PROPERTIES mdm_property);
static DP_RMD_METADATA_PROPERTIES MapMdmReqTypeToPropertyType(DP_RMD_RETRIEVAL_TYPE retrieval_type);

static void MapRMDErrorToDRResposeStatus(DP_RMD_ERROR_ID error_id,
                                         DR_RESPONSE_STATUS *notify_status);
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
static void SetBaseContentDetails(_in_ DP_RMD_BASE_CONTENT_DATA *mdm_base_content_data,
    _out_ DR_TERTIARY_METADATA *tertiary_data);

static void SetMarketingMessage(_in_ DP_RMD_DATA *data_list,
    _out_ DR_TERTIARY_METADATA *tertiary_data);

static void SetAudioLangList(_in_ DP_RMD_DATA *data_list,ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data);

static void SetSubtitleLangList(_in_ DP_RMD_DATA *data_list, ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data);

static void SetCriticsList(_in_ DP_RMD_DATA *data_list, ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data);

static void SetCreditList(_in_ DP_RMD_DATA *data_list,_in_ ULONG num_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data);

static void SetMediaInfoList(_in_ DP_RMD_DATA *data_list,_in_ ULONG num_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data);

static STATUS SetTertiaryPropertiesData(_in_ DP_RMD_METADATA_PROPERTIES mdm_property,
    _in_ DP_RMD_DATA *data_list,_in_ ULONG num_dataset, _in_ ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data);

static STATUS SetTertiaryEventProperties(_in_ DR_REQUEST *request, _in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info);
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
static STATUS SetGroupInfoPropertiesData(_in_ DP_RMD_BASE_CONTENT_DATA mdm_base_content_data,
                                         _out_ DR_GROUP_INFO *group_info);
static STATUS SetGroupProperties(_in_ DR_REQUEST *request, _in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info);
#endif  /* FEATURE_GROUP_PROP_IN_HDD */
static BOOLEAN IsListProperty(_in_ ULONG property_type);
static STATUS PopulateListProperty(_in_ DP_RMD_Response_Handle response_handle,
                                        _in_ DP_RMD_Object_Handle object_handle,
                                        _in_ DP_RMD_METADATA_PROPERTIES mdm_property,
                                        _in_ DP_RMD_RETRIEVAL_TYPE retrieval_type,
                                        _in_ DR_REQ_TYPE request_type,
                                        _out_ DR_DATA *dr_data);
static STATUS PopulateProperty(_in_ DP_RMD_Response_Handle response_handle,
                               _in_ DP_RMD_Object_Handle object_handle,
                               _in_ DP_RMD_METADATA_PROPERTIES mdm_property,
                               _in_ DP_RMD_RETRIEVAL_TYPE retrieval_type,
                               _in_ DR_REQ_TYPE request_type,
                               _out_ DR_DATA *dr_data);
static DP_RMD_STATUS SetSystemLangFilterParams(_in_ UBYTE*string_data,
                                               _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param);
static STATUS RetrieveProperties(_in_ DR_MDM_REQUEST_INFO *dr_req_info,
                                 _in_ DP_RMD_Object_Handle obj_handle,
                                 _in_ DR_REQ_TYPE request_type,
                                 _out_ DR_DATA *dr_data);
#if (defined _DEBUG  || defined WIN32)
static void PrintDatasetProperties(_in_ DP_RMD_METADATA_PROPERTIES *properties,
                                   _in_ USHORT num_properties);
#endif  /*(defined _DEBUG  || defined WIN32) */

void DATARETRIEVER_Init(void)
{
    /* Register callback handler with MDM module */
    ENGAPIMDMRegisterResponseListener(DP_RMD_MODULE_TAG_DATARETRIEVER,
                                      DATARETRIEVER_MdmResponseHandler);
}

/*
*   Data retriever request creation to query metadata properties requested from caller.
*   Following are the steps involved to create DR request.
*    1: Calculate the number of MDM requests and datasets based on the DR_REQ_TYPE.
*    2: Obtain all metadata set handles and MDM request handles using MDM calls corresponding to
*       the DR_REQ_TYPE.
*    3: Configure all mdm requests with MDM along with respective dataset handles
*    4: Generate unique DR request Id, which is given back to caller to track its request.
*    5: Add all kind of handles and related information as DR_CLIENT_REQ_INFO node to global DR client list.
*    6: Construct filter configuration based on caller's provided filter data (DR_FILTER).
*    7: Final step to send the actual request (SendRequests). It performs all mdm requests sequencially
*       which were configured per DR_REQ_TYPE.
*    8: Wait for response from MDM, which is notified via DATARETRIEVER_MdmResponseHandler callback.
*/
STATUS DATARETRIEVER_RequestData(_in_ DR_REQUEST *request,_in_ DR_CLIENT_TAG client_tag,
                                           _in_ DATARETRIEVER_ResponseCallbackHandler handler,
                                           _out_ DR_REQUEST_ID *request_id)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    DR_CLIENT_REQ_INFO dr_client_req_info = {0};

    EPGE_ENTRY_DBG(("DATARETRIEVER_RequestData"));

    if ((request == NULL) || (handler == NULL) || (request_id == NULL))
    {
        EPGE_ERROR_DBG(("DATARETRIEVER_RequestData() Invalid parameters "));
        return ERROR;
    }

    /* Step 1.Build data set informations based on DR_REQ_TYPE.*/
    status = SetClientDatasetInfo(request,&dr_client_req_info);

    if (status == DP_RMD_STATUS_OK)
    {
        /* Step 2 & 3. Now create metadata set handles, request handles and configure with MDM */
        status = CreateMetadataSetHandles(&dr_client_req_info);

        if (status == DP_RMD_STATUS_OK)
        {
            status = CreateAndConfigureMetadataRequests(&dr_client_req_info);
        }

        if (status == DP_RMD_STATUS_OK)
        {
            /* step 4. Generate unique DR request Id for requested caller*/
            GenerateDRRequestId(request_id);

            dr_client_req_info.dr_request_id = *request_id;

            EPGE_DBG(("DATARETRIEVER_RequestData:: DR request Id [0x%x]",*request_id));

            /* Step 5,6,7,8. Add client handler callback to DR client node and perform
                        actual requests with MDM module.*/
            dr_client_req_info.response_callbk = handler;

            status = SendRequests(request,&dr_client_req_info);
        }
        if (status == DP_RMD_STATUS_OK)
        {
            /*Adding client tag value */
            dr_client_req_info.client_tag = client_tag;
            /*Add DR client information to the list.*/
            status = AddToDRClientList(&dr_client_req_info);
        }
        else
        {
            status = DestroyDRAllocatedResources(&dr_client_req_info);
            *request_id = INVALID_DR_REQUEST_ID;
        }
    }

    EPGE_DBG(("DATARETRIEVER_RequestData return status %d",status));

    EPGE_EXIT_DBG(("DATARETRIEVER_RequestData"));
    return MAP_MDM_STATUS(status);
}

/*
*    Retrieve metadata infomations from MDM for all cached responses which were notified in
*    DATARETRIEVER_MdmResponseHandler() callback function.Steps involved to fetch data are:

*    1. Finds list_entry (DR_CLIENT_REQ_INFO_NODE) against dr_request_id.
*    2. Retrieve all kind of metadata against all cached response handles in list_entry with the help of
*        cached property set and request type.
*    3. Filter out caller specific data from MDM fetched generic data and fills in dr_data(DR_DATA) buffer.
*/
STATUS DATARETRIEVER_FetchData(_in_ DR_REQUEST_ID dr_request_id, _in_out_ DR_DATA *dr_data)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    DR_CLIENT_REQ_INFO_NODE *list_entry = NULL;

    EPGE_ENTRY_DBG(("DATARETRIEVER_FetchData"));

    if ((dr_data == NULL) || (dr_request_id == INVALID_DR_REQUEST_ID))
    {
        EPGE_ERROR_DBG(("DATARETRIEVER_FetchData: Invalid parameter"));
        return ERROR;
    }

    list_entry = GetDRClientNode(dr_request_id);

    if (list_entry != NULL)
    {
        status = RetrieveMetadataForAllResponses(&list_entry->client_req_info,dr_data);
        EPGE_DBG(("DATARETRIEVER_FetchData: Input locator origin type [%d]",
                   list_entry->client_req_info.locator.origin_type));
    }
    else
    {
        EPGE_ERROR_DBG(("DATARETRIEVER_FetchData: failed To fetch data:Invalid Request Id !!"));
    }

    EPGE_DBG(("DATARETRIEVER_FetchData return status %d",status));
    EPGE_EXIT_DBG(("DATARETRIEVER_FetchData"));
    return MAP_MDM_STATUS(status);
}

STATUS DATARETRIEVER_DestroyRequest(_in_ DR_REQUEST_ID dr_request_id)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    DR_CLIENT_REQ_INFO_NODE *list_entry = NULL;

    EPGE_ENTRY_DBG(("DATARETRIEVER_DestroyRequest"));
    EPGE_DBG(("DATARETRIEVER_DestroyRequest: DR request Id =%x",dr_request_id));

    if (dr_request_id == INVALID_DR_REQUEST_ID)
    {
        return DP_RMD_STATUS_INVALID_PARAMETER;
    }

    list_entry = GetDRClientNode(dr_request_id);

    if (list_entry != NULL)
    {
        status = DestroyDRAllocatedResources(&list_entry->client_req_info);
        RemoveFromDRClientList(dr_request_id);
    }
    else
    {
        EPGE_ERROR_DBG(("DATARETRIEVER_DestroyRequest: Invalid DR requestId!!!"));
    }

    EPGE_DBG(("DATARETRIEVER_DestroyRequest: return status =%d",status));
    EPGE_EXIT_DBG(("DATARETRIEVER_DestroyRequest"));
    return MAP_MDM_STATUS(status);
}

/********************STATIC Functions*************************************/
/*
    Below callback handler is registered with MDM module at the time of creating DR request.
    1. It receives all the responses from MDM and fills response handles in DR_CLIENT_REQ_INFO structure against
        their request handles which were already cached in global DR_CLIENT_REQ_INFO_NODE node.
    2.  If any of the response status comes as FAILURE, is treated as DR_RESPONSE_STATUS_FAILED
         and same will be notified to Data retriver caller.
    3.  Once It receives all the responses, requested against DR_REQ_TYPE , DR caller will be notified
         overall response as DR_RESPONSE_STATUS with DR_REQUEST_ID, which is same that caller
         already received at DR request creation.
    4.  Now Dr caller can fetch the required data using DATARETRIEVER_FetchData().
        NOTE: In case of Failed status, DR Caller should destroy the DR request.
*/
static void DATARETRIEVER_MdmResponseHandler(_in_ DP_RMD_Request_Handle request_handle,
                                                           _in_ UBYTE response_status,
                                                           _in_ DP_RMD_RETRIEVAL_TYPE request_type,
                                                           _in_ DP_RMD_ERROR_RESPONSE *error_response,
                                                           _in_ DP_RMD_Response_Handle response_handle,
                                                           _in_ DP_RMD_Object_Handle object_handle)
{
    DR_CLIENT_REQ_INFO *client_req_info = NULL;
    DR_MDM_REQUEST_INFO *mdm_req_info = NULL;
    DR_RESPONSE_STATUS notify_status = DR_RESPONSE_STATUS_SUCCESS;

    if (RetrieveClientRequestInfo(request_handle,&client_req_info,&mdm_req_info) == TRUE)
    {
        EPGE_DBG(("DATARETRIEVER_MdmResponseHandler:MDM Response for request handle = 0x%X num_resp %d num_req %d",
                   request_handle, client_req_info->num_responses, client_req_info->num_requests));

        mdm_req_info->response_handle = response_handle;
        mdm_req_info->object_handle   = object_handle;
        mdm_req_info->response_status = response_status;

        if (response_status != DR_RESPONSE_STATUS_SUCCESS)
        {
            /*Any response failure will lead to the DR response failure.Its caller responsibility
                            to destroy the request */
            if(NULL != error_response)
            {
                MapRMDErrorToDRResposeStatus(error_response->error_id, &notify_status);
            }
        }

        /*update the num of responses against DR request ID. Num of responses fileld is being
                used to gather all response handles associated with respective DR request Id*/
        client_req_info->num_responses += 1;

        /*
              1. In case of any response failure, caller will be notified immediately.It will not
                  wait for others responses and it would be caller's responsibility to destroy the DR request.
              2. Caller will be notified response as success, when all responses against MDM requests created,
                  retrieved as success.
            */
        if (((notify_status != DR_RESPONSE_STATUS_SUCCESS) ||
            (client_req_info->num_requests == client_req_info->num_responses)) &&
            (client_req_info->is_notified == FALSE))
        {
            SendDRResponseToRequestedClient(client_req_info, notify_status);
            client_req_info->is_notified = TRUE;
        }
    }
    else
    {
        /*Unhandled response will be freed up to avoid memory leak.*/
        ENGAPIMDMDestroyResponse(response_handle);
        EPGE_ERROR_DBG(("DATARETRIEVER_MdmResponseHandler: Invalid response!!!"));
    }
}

static DP_RMD_STATUS SetPlaybackDeliveryParams(_in_ DP_RMD_DATA *data_list, _in_ ULONG num_dataset,
                                                    _in_ LOCATOR *loc, _out_ DR_DATA_PLAYBACK *playback_data)
{
    STATUS status = DP_RMD_STATUS_OK;
    UBYTE count = 0;
    BOOLEAN found = FALSE;
    CU_CONTENT_SOURCE content_source = CU_CONTENT_SOURCE_INVALID;

    EPGE_DBG(("SetPlaybackDeliveryParams: Cached locator origin type [%d]",loc->origin_type));
    (void)CU_GetContentSource(loc->content_identifier, &content_source);
    if((content_source == CU_CONTENT_SOURCE_PPS)||(content_source == CU_CONTENT_SOURCE_CMDC))
    {
        memset(playback_data->delivery_detail[0].pb_uri, 0, MAX_URI_LEN);
        for ( ; count < num_dataset; count++)
        {
            if(content_source == CU_CONTENT_SOURCE_CMDC)
            {
                playback_data->delivery_detail[0].delivery_type = data_list[count].request_data_ptr.content_instance.deliverytype;
            }
            if((data_list[count].request_data_ptr.content_instance.uri != NULL) &&
                strlen((char *)data_list[count].request_data_ptr.content_instance.uri) > 0 )
            {
                strncpy((char *)playback_data->delivery_detail[0].pb_uri,
                        (char *)data_list[count].request_data_ptr.content_instance.uri,
                        MAX_URI_LEN);
                playback_data->delivery_detail[0].pb_uri[MAX_URI_LEN - 1] = '\0';
                EPGE_DBG(("SetPlaybackDeliveryParams::URI [%s]",playback_data->delivery_detail[0].pb_uri));
                found = TRUE;
                break;
            }
        }
        if (!found)
        {
            status = DP_RMD_STATUS_NOT_OK;
            EPGE_ERROR_DBG(("SetPlaybackDeliveryParams::Delivery param not found!!!"));
        }
        EPGE_DBG(("SetPlaybackDeliveryParams: return status [%d]",status));
    }
    return status;
}

/*
    Below callback handler is registered with MDM module at the time of creating DR request.
    1. It receives all the responses from MDM and fills response handles in DR_CLIENT_REQ_INFO structure against
        their request handles which were already cached in global DR_CLIENT_REQ_INFO_NODE node.
    2.  If any of the response status comes as FAILURE, is treated as DR_RESPONSE_STATUS_FAILED
         and same will be notified to Data retriver caller.
    3.  Once It receives all the responses, requested against DR_REQ_TYPE , DR caller will be notified
         overall response as DR_RESPONSE_STATUS with DR_REQUEST_ID, which is same that caller
         already received at DR request creation.
    4.  Now Dr caller can fetch the required data using DATARETRIEVER_FetchData().
        NOTE: In case of Failed status, DR Caller should destroy the DR request.
*/
static DP_RMD_STATUS RetrieveDeliveryInstanceProperties(_in_ DR_MDM_REQUEST_INFO *dr_req_info,
                                                        _in_ DP_RMD_Object_Handle *obj_handle_array,
                                                        _in_ USHORT list_size, _in_ LOCATOR *loc,
                                                        _in_ DR_REQ_TYPE request_type, _out_ DR_DATA *dr_data)

{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    USHORT count  = 0;
    DP_RMD_DATA *data_list = NULL;

    /* Allocate memory for the data set. */
    data_list = (DP_RMD_DATA *)DP_Malloc(sizeof(DP_RMD_DATA) * list_size);
    if (data_list != NULL)
    {
        memset(data_list, 0, (sizeof(DP_RMD_DATA) * list_size));
        /* Allocate memory for corresponding data objects also. */
        for (count = 0; count < list_size; count++)
        {
            data_list[count].metadata_property_type = DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY;
            memset(&data_list[count].request_data_ptr.content_instance, 0,
                    sizeof(DP_RMD_CONTENT_INSTANCE_DELIVERY));
        }

        if (status == DP_RMD_STATUS_OK)
        {
            /*Retrieve metadata list of delivery objects*/
            status = ENGAPIMDMRetrieveMetadata(dr_req_info->response_handle,obj_handle_array,0, list_size, data_list);
        }

        if (status == DP_RMD_STATUS_OK)
        {
            if (request_type == DR_REQ_TYPE_PLAYBACK_DATA)
            {
                status = SetPlaybackDeliveryParams(data_list,list_size,loc,&(dr_data->playback_data));
            }
            else
            {
                status = DP_RMD_STATUS_NOT_OK;
            }
        }
        /* Free allocated memory*/
        FreeMetadataResource(data_list, list_size, 1, DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY);
        DP_Free(data_list);
        data_list = NULL;
     }
     else
     {
        status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
     }

    EPGE_DBG(("RetrieveDeliveryInstanceProperties return status = %d",status));
    return status;
}

/* Retrieves all properties from MDM and fill caller specific data to dr_data buffer */
static DP_RMD_STATUS RetrieveMetadataForAllResponses(_in_ DR_CLIENT_REQ_INFO *client_req_info,
                                                     _out_ DR_DATA *dr_data)
{
   DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
   UBYTE response_index = 0;
   ULONG list_size = 0;
   DR_MDM_REQUEST_INFO *dr_req_info = NULL;
   DP_RMD_Object_Handle *obj_handle_array = NULL;
   DP_RMD_Object_Handle  obj_handle = DP_RMD_INVALID_HANDLE;

   for (; response_index < client_req_info->num_responses; response_index++)
   {
      dr_req_info = &client_req_info->request_info[response_index];
      /*
      Get the list size metadata to be retrieved. List size  > 1 means , there are multiple instances
      present for given retreival type. i.e DP_RMD_RETRIEVAL_TYPE_CONTENT_DELIVERY,
      DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER_LIST, DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY
      will have size more than 1.
      Note: Since DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER_LIST and
      DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY retrieval types are mostly relevant for
      application use cases so not handled here. Need to be add in future, if any use case arrives
      for internal module.
      */
      status = ENGAPIMDMGetListSize(dr_req_info->response_handle, dr_req_info->object_handle,
                                    MapMdmReqTypeToPropertyType(dr_req_info->retrieval_type),
                                    dr_req_info->retrieval_type, &list_size );

      EPGE_DBG(("RetrieveMetadataForAllResponses : list size [%lu]",list_size));
      if ((status == DP_RMD_STATUS_OK ) && (list_size > 0))
      {
         if (list_size == 1)
         {
            obj_handle_array = &obj_handle;
         }
         else
         {
                obj_handle_array = (DP_RMD_Object_Handle *)DP_Malloc(sizeof(DP_RMD_Object_Handle) * list_size);
         }

         if (obj_handle_array != NULL)
         {
            memset(obj_handle_array, 0, (sizeof(DP_RMD_Object_Handle) * list_size));

            status = ENGAPIMDMGetDataSetHandles(dr_req_info->response_handle, dr_req_info->object_handle, list_size,
            MapMdmReqTypeToPropertyType(dr_req_info->retrieval_type),dr_req_info->retrieval_type,
            0/* start_index */, obj_handle_array);

            if (status == DP_RMD_STATUS_OK)
            {
               switch (dr_req_info->retrieval_type)
               {
                  case DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL:
                  case DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER:
                  case DP_RMD_RETRIEVAL_TYPE_CATALOGUE_ID:
                     status = RetrieveProperties(dr_req_info, *obj_handle_array,
                     client_req_info->request_type,dr_data);
                  break;
                  case DP_RMD_RETRIEVAL_TYPE_CONTENT_DELIVERY:
                     status = RetrieveDeliveryInstanceProperties(dr_req_info,
                     obj_handle_array,list_size,&client_req_info->locator,
                     client_req_info->request_type,dr_data);
                  break;
                  default:
                     status = DP_RMD_STATUS_NOT_OK;
                  break;
               }
            }
            if (list_size != 1)
            {
               /* Free the memory allocated. */
                    DP_Free(obj_handle_array);
               obj_handle_array = NULL;
            }
         }
         else
         {
            EPGE_ERROR_DBG(("RetrieveMetadataForAllResponses: Malloc failed"));
            status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
         }
      }
      if (status != DP_RMD_STATUS_OK)
      {
         EPGE_DBG(("RetrieveMetadataForAllResponses Error in Fething data!!!"));
         break;
      }
   }

   EPGE_DBG(("RetrieveMetadataForAllResponses return status = %d",status));
   return status;
}

static void FreeDataSetInfo(_in_ DR_DATASET_INFO **dataset_list, _in_ UBYTE num_requests)
{
    USHORT count = 0;

    if (dataset_list == NULL)
    {
        return;
    }
    for (count = 0; count < num_requests; count++)
    {
        DP_Free(dataset_list[count]->properties);
        DP_Free(dataset_list[count]);
    }
}

static DP_RMD_STATUS SetPlaybackDatasetProperties(DR_REQUEST *request,_in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    UBYTE req_count = 0;
    UBYTE count = 0;
    DP_RMD_METADATA_PROPERTIES content_delivery_prop[] = PB_DELIVERY_DETAILS;
    DR_DATASET_INFO *dataset_info[MAX_DATASET_INFO_COUNT] = {0};

    /* Set common MDM requests*/
     status = PopulateDataSetInfo(content_delivery_prop,
        ARR_ELEMENTS(content_delivery_prop), &dataset_info[req_count]);

    if(status == DP_RMD_STATUS_OK)
    {
        req_count++;
       /* Set additional property array based on DR_SUB_REQ_TYPE
                 DR_SUB_REQ_TYPE_ABR_PB_DATA : requires delivery details only.*/
        switch (request->sub_req_type)
        {
            case DR_SUB_REQ_TYPE_ABR_PB_DATA:
            /*As of now only delivery details are required for ABR VOD playback*/
            break;
            default:
            /* DR_SUB_REQ_TYPE_MRDVR_PB_DATA : to be handled */
                status = DP_RMD_STATUS_NOT_OK;
            break;
        }
    }

    if(status == DP_RMD_STATUS_OK)
    {
        dr_client_req_info->num_requests = req_count;
        dr_client_req_info->request_info = (DR_MDM_REQUEST_INFO *)DP_Malloc (sizeof (DR_MDM_REQUEST_INFO)*req_count);
        if (dr_client_req_info->request_info != NULL)
        {
            memset(dr_client_req_info->request_info,0,sizeof (DR_MDM_REQUEST_INFO)*req_count);
            for (count = 0; count < req_count; count++)
            {
                dr_client_req_info->request_info[count].request_handle  = DP_RMD_INVALID_HANDLE;
                dr_client_req_info->request_info[count].response_handle = DP_RMD_INVALID_HANDLE;
                dr_client_req_info->request_info[count].object_handle   = DP_RMD_INVALID_HANDLE;
                dr_client_req_info->request_info[count].dataset_info    = dataset_info[count];
            }
        }
        else
        {
            status = DP_RMD_STATUS_NOT_OK;
            /*Free already allocated memory for dataset informations to avoid memory leak.*/
            FreeDataSetInfo(dataset_info, req_count);
            EPGE_ERROR_DBG(("SetPlaybackDatasetProperties: memory allocation failed!!"));
        }
    }
    else
    {
        FreeDataSetInfo(dataset_info, req_count);
    }
    return status;
}

/*
Below functions intended to build dataset informations based on DR_REQ_TYPE.
1. It identifies how many dataset (DR_DATASET_INFO) to be created based on DR_REQ_TYPE.
2. Assign property array (MDM properties to be fetched) to repective DR_DATASET_INFO.
3. It also fills information that how many MDM requests to be made against client given DR_REQ_TYPE.

Note: Any newly added DR_REQ_TYPE, should be added here and addition of respective properties should be
        implemented correspondingly.
*/
static DP_RMD_STATUS SetClientDatasetInfo(_in_ DR_REQUEST *request,
                                          _out_ DR_CLIENT_REQ_INFO * dr_client_req_info)
{
   DP_RMD_STATUS status = DP_RMD_STATUS_OK;

   EPGE_DBG(("SetClientDatasetInfo: DR request Type %d",request->request_type));

   switch (request->request_type)
   {
      case DR_REQ_TYPE_PLAYBACK_DATA:
         status = SetPlaybackDatasetProperties(request, dr_client_req_info);
         EPGE_DBG(("SetClientDatasetInfo: SetPlaybackDatasetProperties status %d",status));
      break;
 #ifdef  FEATURE_RICH_METADATA_STORAGE_IN_DISK
      case DR_REQ_TYPE_TERTIARY_METADATA:
        status = SetTertiaryEventProperties(request, dr_client_req_info);
        break;
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */
#ifdef FEATURE_GROUP_PROP_IN_HDD
      case DR_REQ_TYPE_GROUP_INFO_DATA:
         status = SetGroupProperties(request, dr_client_req_info);
      break;
#endif  /* FEATURE_GROUP_PROP_IN_HDD */
      default:
         /* Have handled only playback data, other request type has to be added here */
         status = DP_RMD_STATUS_NOT_OK;
         EPGE_ERROR_DBG(("SetClientDatasetInfo::Invalid DR request type!!!"));
      break;
   }
   if (status == DP_RMD_STATUS_OK)
   {
      dr_client_req_info->request_type = request->request_type;
   }
   return status;
}

static DP_RMD_STATUS CreateMetadataSetHandles(_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    UBYTE count   = 0;
    DR_DATASET_INFO *dataset_info = NULL;

    for (;count < dr_client_req_info->num_requests; count++)
    {
        /*Fill MDM retrieval_type based on property set.First property of a set is being used to fetch
                 retrieval type.*/
        dataset_info = dr_client_req_info->request_info[count].dataset_info;
        dr_client_req_info->request_info[count].retrieval_type =
                MapMdmPropertyTypeToReqType(dataset_info->properties[0]);

        EPGE_DBG(("CreateMetadataSetHandles: retrieval type %d",
                        dr_client_req_info->request_info[count].retrieval_type));

        if ((dataset_info != NULL) && (dataset_info->handle == DP_RMD_INVALID_HANDLE) &&
            (DP_RMD_RETRIEVAL_TYPE_UNDEF != dr_client_req_info->request_info[count].retrieval_type))
        {

#if (defined _DEBUG  || defined WIN32)
            PrintDatasetProperties(dataset_info->properties,dataset_info->num_properties);
#endif
            /* String array property set is not supported as of now.*/
            status = ENGAPIMDMCreateMetadataSet(dataset_info->properties,
                                                dataset_info->num_properties, NULL,0,&dataset_info->handle);
            if (status != DP_RMD_STATUS_OK)
            {
                EPGE_ERROR_DBG(("CreateMetadataSetHandles: FAILED!!!"));
                break;
            }
        }
    }
    EPGE_DBG(("CreateMetadataSetHandles return status %d",status));
    return status;
}

static DP_RMD_STATUS CreateAndConfigureMetadataRequests(_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    UBYTE count = 0;
    DP_RMD_Request_Handle *request_handle = NULL;

    for (;count < dr_client_req_info->num_requests;count++)
    {
        /*1. Create all request handles, required for requested DR client*/
        request_handle = &dr_client_req_info->request_info[count].request_handle;

        status = ENGAPIMDMCreateRequest(request_handle);

        if (status == DP_RMD_STATUS_OK)
        {
            /*2. Now configure the request handles*/
            status = ENGAPIMDMConfigureRequest(DP_RMD_MODULE_TAG_DATARETRIEVER, *request_handle,
                dr_client_req_info->request_info[count].retrieval_type,
                dr_client_req_info->request_info[count].dataset_info->handle);

            if (status != DP_RMD_STATUS_OK)
            {
                EPGE_ERROR_DBG(("CreateAndConfigureMetadataRequests:ENGAPIMDMConfigureRequest FAILED!!!"));
                break;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("CreateAndConfigureMetadataRequests:ENGAPIMDMCreateRequest FAILED!!!"));
            break;
        }
    }

    EPGE_DBG(("CreateAndConfigureMetadataRequests: return status %d", status));
    return status;
}

static DP_RMD_STATUS SendRequests(_in_ DR_REQUEST *request,_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_REQUEST_INFO request_info = {0};
    UBYTE filter_count  = 0;
    UBYTE request_count = 0;
    UBYTE filter_param[MAX_REGION_ID_LEN] = {0};
    DP_RMD_FILTER_TYPE mdm_filter_type = DP_RMD_FILTER_TYPE_UNDEF;

    if (request->filter_array == NULL)
    {
        EPGE_ERROR_DBG(("SendRequests: Invalid DR request!!!"));
        status = DP_RMD_STATUS_INVALID_PARAMETER;
        return status;
    }
    /* Create memory for filter params.*/
    request_info.filter_params =
                (DP_RMD_FILTER_CONFIG_PARAMS *)
                    DP_Malloc(sizeof(DP_RMD_FILTER_CONFIG_PARAMS) * request->num_filters);

    if(request_info.filter_params != NULL)
    {
        memset(request_info.filter_params, 0,
               (sizeof(DP_RMD_FILTER_CONFIG_PARAMS) * request->num_filters));

        request_info.num_of_filters = request->num_filters;

        for (; filter_count < request_info.num_of_filters; filter_count++)
        {
            mdm_filter_type = GetMDMFilterType(request->filter_array[filter_count].filter_type);
            /* fill filter type to */
            request_info.filter_params[filter_count].filter_type = mdm_filter_type;
            /* In case of DP_MDM_FILTER_TYPE_LOCATOR filter type, content identifier is used to se the filter
                        param.*/
            if (mdm_filter_type == DP_RMD_FILTER_TYPE_LOCATOR)
            {
                /*caching Locator info for fetching the metadata properties*/
                memcpy(&dr_client_req_info->locator,
                  (LOCATOR *)request->filter_array[filter_count].filter_data,sizeof(LOCATOR));

                EPGE_DBG(("SendRequests:: locator origin type [%d]",
                                        dr_client_req_info->locator.origin_type));
                EPGE_DBG(("SendRequests:: locator content_identifier [%s]",
                                        dr_client_req_info->locator.content_identifier));

                request_info.filter_params[filter_count].filter_type = DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER;
                status = SetFilterData(dr_client_req_info->locator.content_identifier,
                                    &request_info.filter_params[filter_count]);
            }
            else if((mdm_filter_type == DP_RMD_FILTER_TYPE_REGION_ID) || (mdm_filter_type == DP_RMD_FILTER_TYPE_CATALOGUE_ID))
            {
                sprintf((char*)filter_param, "%d", (*(int *)request->filter_array[filter_count].filter_data));
                EPGE_DBG(("%s: %s", (((mdm_filter_type == DP_RMD_FILTER_TYPE_REGION_ID) ? "Region ID" : "Catalog ID")), filter_param));
                status = SetFilterData((void *)filter_param,
                                    &request_info.filter_params[filter_count]);
            }
            else if (mdm_filter_type == DP_RMD_FILTER_TYPE_LANGUAGE)
            {
                strncpy((char *)filter_param,(char*)request->filter_array[filter_count].filter_data,LANG_CODE_STR_LEN);
                filter_param[LANG_CODE_STR_LEN] ='\0';
                status = SetFilterData((void *)filter_param,
                                    &request_info.filter_params[filter_count]);
            }
            else
            {
                status = SetFilterData(request->filter_array[filter_count].filter_data,
                                    &request_info.filter_params[filter_count]);
            }
            if (status != DP_RMD_STATUS_OK)
            {
                break;
            }
        }

        if (status == DP_RMD_STATUS_OK)
        {
            /* Perform request for all cached request handles with filter data*/
            for (; request_count < dr_client_req_info->num_requests; request_count++)
            {
                status = ENGAPIMDMPerformRequest(dr_client_req_info->request_info[request_count].request_handle,
                                                 &request_info);
                if (status != DP_RMD_STATUS_OK)
                {
                    break;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("SendRequests: Adding DR information to list failed!!!"));
            status = DP_RMD_STATUS_NOT_OK;
        }

        /* Release the memory allocated for the filters, once set with the
                   MDM/CMDC. */
        FreeFilterParams(&request_info);

        /* Release the memory allocated for Filter params. */
        DP_Free(request_info.filter_params);
        request_info.filter_params = NULL;

    }
    else
    {
        status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
        EPGE_ERROR_DBG(("SendRequests: Malloc failed!!!!"));
    }

    EPGE_DBG(("SendRequests: return status %d", status));
    return status;
}

static void SendDRResponseToRequestedClient(_in_ DR_CLIENT_REQ_INFO *dr_client_req_info,
                                                       DR_RESPONSE_STATUS notify_status)
{
    DR_RESPONSE response = {0};

    response.request_type = dr_client_req_info->request_type;
    response.request_id = dr_client_req_info->dr_request_id;
    response.client_tag = dr_client_req_info->client_tag;
    response.response_status = notify_status;

    /*Send DR response to the designated DR client*/
    if (dr_client_req_info->response_callbk != NULL)
    {
        dr_client_req_info->response_callbk(&response);
    }
}

static DP_RMD_STATUS AddToDRClientList(_in_ DR_CLIENT_REQ_INFO *dr_client_req_info)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    DR_CLIENT_REQ_INFO_NODE *client_list_entry = NULL;

    if (dr_client_req_info != NULL)
    {
        client_list_entry = (DR_CLIENT_REQ_INFO_NODE *)DP_Malloc(sizeof(DR_CLIENT_REQ_INFO_NODE));
        if (client_list_entry != NULL)
        {
            memcpy(&client_list_entry->client_req_info,dr_client_req_info,sizeof(DR_CLIENT_REQ_INFO));
            client_list_entry->next = f_dr_client_list_head;
            f_dr_client_list_head = client_list_entry;
        }
        else
        {
            EPGE_ERROR_DBG(("AddToMdmClientList: Failed Memory allocation"));
            status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
        }
    }
    EPGE_DBG(("AddToMdmClientList: return status [%d]",status));
    return status;
}

static void RemoveFromDRClientList(_in_ DR_REQUEST_ID dr_request_id)
{
    DR_CLIENT_REQ_INFO_NODE *list_entry = f_dr_client_list_head;
    DR_CLIENT_REQ_INFO_NODE *prev_list_entry = NULL;

    /* Remove this listener from the linked list */
    while (list_entry != NULL)
    {
        if (list_entry->client_req_info.dr_request_id == dr_request_id)
        {
            if (list_entry == f_dr_client_list_head)
            {
                /* reset the head of the linked-list */
                f_dr_client_list_head = list_entry->next;
            }
            else
            {
                /* re-link the list around the node being removed */
                if (prev_list_entry != NULL)
                {
                    prev_list_entry->next = list_entry->next;
                }
            }

            DP_Free(list_entry);
            list_entry = NULL;
            break;  /* from while */
        }

        prev_list_entry = list_entry;
        list_entry = list_entry->next;
    }

}

static BOOLEAN RetrieveClientRequestInfo(_in_ ULONG request_handle,
                                             _out_ DR_CLIENT_REQ_INFO **client_req_info,
                                             _out_ DR_MDM_REQUEST_INFO **mdm_req_info)
{
    DR_CLIENT_REQ_INFO_NODE *list_entry = f_dr_client_list_head;
    UBYTE request_num_index = 0;
    BOOLEAN is_found = FALSE;

    /* Find the linked list entry based on request_handle */
    while (list_entry != NULL)
    {
        for (request_num_index=0 ; request_num_index < list_entry->client_req_info.num_requests; request_num_index++)
        {
            if (list_entry->client_req_info.request_info[request_num_index].request_handle
                                                                == request_handle)
            {
                is_found = TRUE;
                *mdm_req_info    = &list_entry->client_req_info.request_info[request_num_index];
                *client_req_info = &list_entry->client_req_info;
                break;
            }
        }
        if (is_found)
        {
            /*break from while loop*/
            break;
        }

        list_entry = list_entry->next;
    }

    return is_found;
}

static DR_CLIENT_REQ_INFO_NODE* GetDRClientNode(_in_ DR_REQUEST_ID dr_request_id)
{
    DR_CLIENT_REQ_INFO_NODE *list_entry = f_dr_client_list_head;

    /* Find the linked list entry based on dr_request_id */
    while (list_entry != NULL)
    {
        if (list_entry->client_req_info.dr_request_id == dr_request_id)
        {
            break;
        }
        list_entry = list_entry->next;
    }
    return list_entry;
}

static void GenerateDRRequestId(_out_ DR_REQUEST_ID *dr_request_id)
{
     --f_dr_request_id;
     if (INVALID_DR_REQUEST_ID == f_dr_request_id)
     {
         --f_dr_request_id;
     }
     *dr_request_id = f_dr_request_id;
}

static DP_RMD_FILTER_TYPE GetMDMFilterType(_in_ DR_FILTER_TYPE dr_filter_type)
{
    DP_RMD_FILTER_TYPE mdm_filter_type = DP_RMD_FILTER_TYPE_UNDEF;

    switch (dr_filter_type)
    {
        case DR_FILTER_TYPE_LOCATOR:
            mdm_filter_type = DP_RMD_FILTER_TYPE_LOCATOR;
        break;
        case DR_FILTER_TYPE_OFFER_ID:
            mdm_filter_type = DP_RMD_FILTER_TYPE_OFFER_ID;
        break;
        case DR_FILTER_TYPE_REGION_ID:
            mdm_filter_type = DP_RMD_FILTER_TYPE_REGION_ID;
        break;
        case DR_FILTER_TYPE_CATALOG_ID:
            mdm_filter_type = DP_RMD_FILTER_TYPE_CATALOGUE_ID;
        break;
        case DR_FILTER_TYPE_LANGUAGE:
            mdm_filter_type = DP_RMD_FILTER_TYPE_LANGUAGE;
        break;
        default:
        break;
   }
    return mdm_filter_type;
}

static DP_RMD_STATUS PopulateDataSetInfo(_in_ DP_RMD_METADATA_PROPERTIES *props,
    _in_ UBYTE size, _out_ DR_DATASET_INFO **dr_dataset_info)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    DR_DATASET_INFO *dataset_info = NULL;
    DP_RMD_METADATA_PROPERTIES *properties = NULL;

    dataset_info = (DR_DATASET_INFO *) DP_Malloc(sizeof(DR_DATASET_INFO));

    if (dataset_info != NULL)
    {
        properties = (DP_RMD_METADATA_PROPERTIES*) DP_Malloc(sizeof(DP_RMD_METADATA_PROPERTIES) * size);
        if (properties != NULL)
        {
            memcpy(properties, props, sizeof(DP_RMD_METADATA_PROPERTIES) * size);
            dataset_info->handle         = DP_RMD_INVALID_HANDLE;
            dataset_info->properties     = properties;
            dataset_info->num_properties = size;
           *dr_dataset_info              = dataset_info;
            status                       = DP_RMD_STATUS_OK;
        }
        else
        {
            DP_Free(dataset_info);
        }
    }
    return status;
}

static DP_RMD_STATUS DestroyDRAllocatedResources(_in_ DR_CLIENT_REQ_INFO *client_req_info)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    UBYTE request_count = 0;
    DP_RMD_Request_Handle request_handle   = DP_RMD_INVALID_HANDLE;
    DP_RMD_Response_Handle response_handle = DP_RMD_INVALID_HANDLE;
    DR_DATASET_INFO *dataset_info = NULL;

    if (client_req_info->request_info != NULL)
    {
        for (;request_count < client_req_info->num_requests; request_count++)
        {
            /*Destroying all the responses associated with DR request Id */
            response_handle = client_req_info->request_info[request_count].response_handle;
            if (response_handle != DP_RMD_INVALID_HANDLE)
            {
                status = ENGAPIMDMDestroyResponse(response_handle);
            }
            /*Destroying all the requests associated with DR request Id */
            request_handle = client_req_info->request_info[request_count].request_handle;
            if (request_handle != DP_RMD_INVALID_HANDLE)
            {
                status = ENGAPIMDMDestroyRequest(request_handle);
            }

            /*Destroy dataset handles associated with DR request*/
            dataset_info = client_req_info->request_info[request_count].dataset_info;
            if (dataset_info != NULL)
            {
                if (dataset_info->handle != DP_RMD_INVALID_HANDLE)
                {
                    status = ENGAPIMDMDestroyMetaDataSet(dataset_info->handle);
                }
                /* Free memory allocated for dataset properties and dataset_info */
                if (dataset_info->properties != NULL)
                {
                    DP_Free(dataset_info->properties);
                    dataset_info->properties = NULL;
                }
                DP_Free(dataset_info);
                dataset_info = NULL;
            }
        }
        /* Free memory allocated for request informations*/
        DP_Free(client_req_info->request_info);
        client_req_info->request_info = NULL;
    }
    return status;
}

static DP_RMD_STATUS SetLongFilterParams(_in_ uint32_t *filter_data ,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param)
{
    STATUS status = DP_RMD_STATUS_NOT_OK;
    uint32_t * long_val = NULL;
    EPGE_DBG(("SetLongFilterParams: long val: [%d]", *filter_data));
    long_val = (uint32_t *)DP_Malloc(sizeof(uint32_t));
    if (long_val != NULL)
    {
        *long_val = *filter_data;
        filter_param->config_info.p_config_value = (void *)long_val;
        status = DP_RMD_STATUS_OK;
    }
    EPGE_DBG(("SetLongFilterParams: return status = %d",status));
    return status;
}
static DP_RMD_STATUS SetStringFilterParams(_in_ UBYTE *string_data ,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    USHORT str_len = 0;

    APIStrLen((const UBYTE *)string_data, &str_len);
    if (0 < str_len)
    {
        filter_param->config_info.p_config_value = (void *)DP_Malloc(str_len);
        if (NULL != filter_param->config_info.p_config_value)
        {
            memcpy(filter_param->config_info.p_config_value, string_data, str_len);
            ((UBYTE *)filter_param->config_info.p_config_value)[str_len - 1] = '\0';
            status = DP_RMD_STATUS_OK;
        }
        else
        {
            EPGE_ERROR_DBG(("SetStringFilterParams() <malloc fail> "));
        }
    }

    EPGE_DBG(("SetStringFilterParams: return status = %d",status));
    return status;
}

static DP_RMD_STATUS SetFilterData(_in_ void *filter_data , _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    EPGE_DBG(("SetFilterData: Filter type: [%d]", filter_param->filter_type));

    switch (filter_param->filter_type)
    {
         case DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER:
         case DP_RMD_FILTER_TYPE_REGION_ID:
         case DP_RMD_FILTER_TYPE_CATALOGUE_ID:
              status = SetStringFilterParams((UBYTE *)filter_data, filter_param);
         break;
         case DP_RMD_FILTER_TYPE_OFFER_ID:
            status = SetLongFilterParams((uint32_t *)filter_data, filter_param);
         break;
         case DP_RMD_FILTER_TYPE_LANGUAGE:
              status = SetSystemLangFilterParams((UBYTE *)filter_data, filter_param);
         break;
         default:
              EPGE_ERROR_DBG(("SetFilterData: Unknown Filter type."));
         break;
    }

    if(status == DP_RMD_STATUS_OK)
    {
        /* Since MDM can support a list of parameters for the same filter type
           and as of now Engine is supporting only 1 parameter for 1 filter type
           number of values are set as 1 with MDM. */
        filter_param->config_info.type = DP_RMD_SET_TYPE_SET;
        filter_param->config_info.num_of_values = 1;
    }
    else
    {
        /* Set invalid Filter type. */
        filter_param->filter_type = DP_RMD_FILTER_TYPE_UNDEF;
    }
    EPGE_DBG(("SetFilterData: return status = %d",status));
    return status;
}

static void FreeFilterParams(_in_ DP_RMD_REQUEST_INFO *req_info)
{
    USHORT count = 0;

    for (count = 0; count < req_info->num_of_filters; count++)
    {
        switch (req_info->filter_params[count].filter_type)
        {
            case DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER:
            case DP_RMD_FILTER_TYPE_LANGUAGE:
            case DP_RMD_FILTER_TYPE_REGION_ID:
            case DP_RMD_FILTER_TYPE_CATALOGUE_ID:
            case DP_RMD_FILTER_TYPE_OFFER_ID:
                if (NULL != req_info->filter_params[count].config_info.p_config_value)
                {
                    DP_Free(req_info->filter_params[count].config_info.p_config_value);
                    req_info->filter_params[count].config_info.p_config_value = NULL;
                }
            break;
            default:
                EPGE_ERROR_DBG(("ENGAPIMdmUtilFreeFilterParams: Unknown Filter type."));
            break;
        }
    }
}

static DP_RMD_RETRIEVAL_TYPE MapMdmPropertyTypeToReqType(DP_RMD_METADATA_PROPERTIES mdm_property)
{
    DP_RMD_RETRIEVAL_TYPE retrieval_type = DP_RMD_RETRIEVAL_TYPE_UNDEF;
    switch(mdm_property)
    {
       case DP_RMD_METADATA_BASE_CONTENT_DATA:
           retrieval_type = DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL;
           break;
       case DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY:
           retrieval_type = DP_RMD_RETRIEVAL_TYPE_CONTENT_DELIVERY;
           break;
       case DP_RMD_METADATA_CATALOGUE_ID:
           retrieval_type = DP_RMD_RETRIEVAL_TYPE_CATALOGUE_ID;
           break;
       default:
           break;
    }
    return(retrieval_type);
}

static DP_RMD_METADATA_PROPERTIES MapMdmReqTypeToPropertyType(DP_RMD_RETRIEVAL_TYPE retrieval_type)
{
    DP_RMD_METADATA_PROPERTIES base_property_type = DP_RMD_METADATA_UNDEF;

    switch (retrieval_type) {
       case DP_RMD_RETRIEVAL_TYPE_CONTENT_DELIVERY:
           base_property_type = DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY;
           break;
       case DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL:
           base_property_type = DP_RMD_METADATA_BASE_CONTENT_DATA;
           break;
       default:
           break;
    }
    return(base_property_type);
}

static void FreeMetadataResource(_in_ DP_RMD_DATA *data_list,
                                 _in_ ULONG num_of_dataset,
                                 _in_ ULONG num_of_entry_per_dataset,
                                 _in_ ULONG property_type)
{
   ULONG dataset_idx = 0;
   ULONG dataentry_idx = 0;
   switch (property_type)
   {
      case DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY:
      {
         for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
         {
            DP_Free(data_list[dataset_idx].request_data_ptr.content_instance.instance_identifier);
            DP_Free(data_list[dataset_idx].request_data_ptr.content_instance.uri);
            DP_Free(data_list[dataset_idx].request_data_ptr.content_instance.physical_content_id);
            DP_Free(data_list[dataset_idx].request_data_ptr.content_instance.keyfileurl);
            DP_Free(data_list[dataset_idx].request_data_ptr.content_instance.drm_token);
         }
      }
      break;
      case DP_RMD_METADATA_BASE_CONTENT_DATA:
      {
      /* Destroy the SYSTEMSTRING and SYSTEMLOCATOR handles before freeing the memory. */
         for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
         {
            DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.production_location);
            DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.title);
            DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.episode_title);


            DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.content_identifier);
            DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.channel_identifier);
            DP_Free(data_list[dataset_idx].request_data_ptr.base_content_data.parent_group_identifier);
         }
      }
      break;

        case DP_RMD_METADATA_SYNOPSIS:
        case DP_RMD_METADATA_SHORT_SYNOPSIS:
        case DP_RMD_METADATA_LONG_SYNOPSIS:
        case DP_RMD_METADATA_MARKETING_MSG:
        case DP_RMD_METADATA_BROADCASTER:
        case DP_RMD_METADATA_LOCATOR:
        case DP_RMD_METADATA_COLLAPSING_LOCATOR:
        case DP_RMD_METADATA_CLASSIFICATION_DESCRIPTION:
        case DP_RMD_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
        case DP_RMD_METADATA_OFFER_FECM:
        case DP_RMD_METADATA_CONTENT_URI:
        case DP_RMD_METADATA_CLASSIFICATION_ROOT_TYPE:
        case DP_RMD_METADATA_OFFER_NAME:
        case DP_RMD_METADATA_OBJECT_ID:
        case DP_RMD_METADATA_CHANNEL_NAME:
        case DP_RMD_METADATA_DISK_QUOTA_NAME:
        /* For this property, engine will get the string from MDM and parse it
           to extract the frequency and the same is returned to EPG. */
        case DP_RMD_METADATA_SIGNUP_CRID_INFO:
        case DP_RMD_METADATA_OPPV_OPCODE:
        case DP_RMD_METADATA_VOD_ASSET_PROVIDER_NAME:
        case DP_RMD_METADATA_FRIENDLY_NAME:

        case DP_RMD_METADATA_CLASSIFICATION_ID:
        case DP_RMD_METADATA_PDL_ASSET_ID:
        case DP_RMD_METADATA_PDL_CATALOGUE_ID:
        case DP_RMD_METADATA_PDL_GROUP_ID:
        case DP_RMD_METADATA_PROGRAM_ID:
        for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
        {
            if (data_list[dataset_idx].request_data_ptr.p_extended_content_data != NULL)
            {
                  DP_Free(data_list[dataset_idx].request_data_ptr.p_extended_content_data);
                  data_list[dataset_idx].request_data_ptr.p_extended_content_data = NULL;
             }
        }
        break;
        case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
        case DP_RMD_METADATA_KEYWORDS_LIST:
        case DP_RMD_METADATA_AWARDS_LIST:
        case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
        case DP_RMD_METADATA_AUDIO_LANG_LIST:
        {
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                for (dataentry_idx = 0; dataentry_idx < num_of_entry_per_dataset; dataentry_idx++)
                {
                    if (NULL != data_list[dataset_idx].request_data_ptr.p_awards_info)
                    {
                        if (NULL != (data_list[dataset_idx].request_data_ptr.p_awards_info[dataentry_idx]))
                        {
                            DP_Free(data_list[dataset_idx].request_data_ptr.p_awards_info[dataentry_idx]);
                            data_list[dataset_idx].request_data_ptr.p_awards_info[dataentry_idx] = NULL;
                        }
                        DP_Free(data_list[dataset_idx].request_data_ptr.p_awards_info);
                        data_list[dataset_idx].request_data_ptr.p_awards_info = NULL;
                    }
                }
            }
        }
      break;
       case DP_RMD_METADATA_CREDITLIST:
       for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
       {
           if (NULL != data_list[dataset_idx].request_data_ptr.credit.person_title)
           {
               DP_Free(data_list[dataset_idx].request_data_ptr.credit.person_title);
               data_list[dataset_idx].request_data_ptr.credit.person_title = NULL;
           }
           if (NULL != data_list[dataset_idx].request_data_ptr.credit.person_given_name)
           {
               DP_Free(data_list[dataset_idx].request_data_ptr.credit.person_given_name);
               data_list[dataset_idx].request_data_ptr.credit.person_given_name = NULL;
           }
           if (NULL != data_list[dataset_idx].request_data_ptr.credit.person_family_name)
           {
               DP_Free(data_list[dataset_idx].request_data_ptr.credit.person_family_name);
               data_list[dataset_idx].request_data_ptr.credit.person_family_name = NULL;
           }
           if (NULL != data_list[dataset_idx].request_data_ptr.credit.organisation)
           {
               DP_Free(data_list[dataset_idx].request_data_ptr.credit.organisation);
               data_list[dataset_idx].request_data_ptr.credit.organisation = NULL;
           }
       }
       break;

       case DP_RMD_METADATA_CREDIT_MEDIALIST:
       case DP_RMD_METADATA_CLASSIFICATION_MEDIALIST:
       case DP_RMD_METADATA_MEDIA_INFO_LIST:
            for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
            {
                if (NULL != data_list[dataset_idx].request_data_ptr.media.uri)
                {
                    DP_Free(data_list[dataset_idx].request_data_ptr.media.uri);
                    data_list[dataset_idx].request_data_ptr.media.uri = NULL;
                }
            }
        break;
      default:
         EPGE_ERROR_DBG(("FreeMetadataResource: Unknown property type."));
      break;
   }
}

static void MapRMDErrorToDRResposeStatus(DP_RMD_ERROR_ID error_id,
                                         DR_RESPONSE_STATUS *notify_status)
{
    switch(error_id)
    {
        case DP_RMD_ERROR_ID_PPSC_INTERNAL_ERROR:
            *notify_status = DP_RESPONSE_STATUS_PPSC_INTERNAL_ERROR;
            break;

        case DP_RMD_ERROR_ID_PPS_COMMUNICATION_ERROR:
            *notify_status = DP_RESPONSE_STATUS_PPS_COMMUNICATION_ERROR;
            break;

        case DP_RMD_ERROR_ID_PPS_INTERNAL_SERVER_ERROR:
            *notify_status = DP_RESPONSE_STATUS_PPS_INTERNAL_SERVER_ERROR;
            break;

        case DP_RMD_ERROR_ID_PPS_SERVER_NOT_IMPLEMENTED:
            *notify_status = DP_RESPONSE_STATUS_PPS_SERVER_NOT_IMPLEMENTED;
            break;

        case DP_RMD_ERROR_ID_PPS_SERVICE_UNAVAILABLE:
            *notify_status = DP_RESPONSE_STATUS_PPS_SERVICE_UNAVAILABLE;
            break;

        case DP_RMD_ERROR_ID_PPS_BAD_REQUEST:
            *notify_status = DP_RESPONSE_STATUS_PPS_BAD_REQUEST;
            break;

        case DP_RMD_ERROR_ID_PPS_NOT_AUTHORIZED:
            *notify_status = DP_RESPONSE_STATUS_PPS_NOT_AUTHORIZED;
            break;

        case DP_RMD_ERROR_ID_PPS_RESOURCE_DOES_NOT_EXIST:
            *notify_status = DP_RESPONSE_STATUS_PPS_RESOURCE_DOES_NOT_EXIST;
            break;

        case DP_RMD_ERROR_ID_PPS_INVALID_ACCEPT_HEADER:
            *notify_status = DP_RESPONSE_STATUS_PPS_INVALID_ACCEPT_HEADER;
            break;

        case DP_RMD_ERROR_ID_PPS_TRANSACTION_TIMEOUT:
            *notify_status = DP_RESPONSE_STATUS_PPS_TRANSACTION_TIMEOUT;
            break;

        case DP_RMD_ERROR_ID_PPS_MISSING_METADATA:
            *notify_status = DP_RESPONSE_STATUS_PPS_MISSING_METADATA;
            break;

        case DP_RMD_ERROR_ID_PPS_UNKNOWN:
        default:
            *notify_status = DP_RESPONSE_STATUS_PPS_UNKNOWN_ERROR;
            break;
    }
}

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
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

static void SetBaseContentDetails(_in_ DP_RMD_BASE_CONTENT_DATA *base_content_data,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    UBYTE len = 0;
    /* Filling the base content data */
    tertiary_data->episode_number = base_content_data->episode_number;
    tertiary_data->season_number = base_content_data->season_number;
    tertiary_data->year_of_release = base_content_data->production_year;
    tertiary_data->star_rating = base_content_data->star_rating;
    tertiary_data->audio_format = base_content_data->audio_type;
    tertiary_data->aspect_ratio = base_content_data->aspect_ratio;
    //tertiary_data->country_of_release = base_content_data->production_location;

    EPGE_DBG(("SetBaseContentDetails: Episode_number   =   [%d]",
        tertiary_data->episode_number));
    EPGE_DBG(("SetBaseContentDetails: Season_number    =   [%d]",
        tertiary_data->season_number));
    EPGE_DBG(("SetBaseContentDetails: Production_year  =   [%d]",
        tertiary_data->year_of_release));
    EPGE_DBG(("SetBaseContentDetails: Star_rating      =   [%d]",
        tertiary_data->star_rating));
    EPGE_DBG(("SetBaseContentDetails: Audio_type       =   [%d]",
        tertiary_data->audio_format));
    EPGE_DBG(("SetBaseContentDetails: Aspect_ratio     =   [%d]",
        tertiary_data->aspect_ratio));
}

static void SetMarketingMessage(_in_ DP_RMD_DATA *data_list,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    USHORT str_len = 0;
    if (NULL != data_list[0].request_data_ptr.p_extended_content_data)
    {
        APIStrLen(data_list[0].request_data_ptr.p_extended_content_data, &str_len);
        str_len++;
        memcpy( (void *)tertiary_data->dp_marketing_message,(void*)data_list[0].request_data_ptr.p_extended_content_data,str_len );
    }
}

static void SetAudioLangList(_in_ DP_RMD_DATA *data_list,ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    ULONG dataset_idx = 0;

    for (dataset_idx = 0; dataset_idx < num_entries_per_dataset; dataset_idx++)
    {
            memcpy(tertiary_data->dp_audio_lang_list.audio_lang_list[dataset_idx], data_list[0].request_data_ptr.p_audio_lang[dataset_idx],
            sizeof (data_list[0].request_data_ptr.p_audio_lang[dataset_idx]));

            EPGE_DBG(("SetAudioLangList: audio_lan_data[%d] = [%s]",
                dataset_idx, tertiary_data->dp_audio_lang_list.audio_lang_list[dataset_idx]));
    }

    tertiary_data->dp_audio_lang_list.num_of_lang = num_entries_per_dataset;
    EPGE_DBG(("SetAudioLangList: num_audio_language = [%d]",
        tertiary_data->dp_audio_lang_list.num_of_lang));
}

static void SetSubtitleLangList(_in_ DP_RMD_DATA *data_list,ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    ULONG dataset_idx = 0;

    for (dataset_idx = 0; dataset_idx < num_entries_per_dataset; dataset_idx++)
    {
            memcpy(tertiary_data->dp_subtitle_lang_list.subtitle_lang_list[dataset_idx], data_list[0].request_data_ptr.p_subtitle_lang[dataset_idx],
            sizeof (data_list[0].request_data_ptr.p_subtitle_lang[dataset_idx]));

            EPGE_DBG(("SetSubtitleLangList : subtitle_lang_list[%d] = [%s]",
                dataset_idx, tertiary_data->dp_subtitle_lang_list.subtitle_lang_list[dataset_idx]));
    }
    tertiary_data->dp_subtitle_lang_list.num_of_lang= num_entries_per_dataset;
    EPGE_DBG(("SetSubtitleLangList: num_subtitle_language = [%d]",
        tertiary_data->dp_subtitle_lang_list.num_of_lang));
}

static void SetCriticsList(_in_ DP_RMD_DATA *data_list, ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    ULONG dataset_idx = 0;

for (dataset_idx = 0; dataset_idx < num_entries_per_dataset; dataset_idx++)
    {
            memcpy(tertiary_data->dp_critics_list.critics_review_list[dataset_idx],
                data_list[0].request_data_ptr.p_critics_review[dataset_idx],sizeof (data_list[0].request_data_ptr.p_critics_review[dataset_idx]));

            EPGE_DBG(("SetCriticsList : critics_review_list[%d] = [%s]",
                dataset_idx, tertiary_data->dp_critics_list.critics_review_list[dataset_idx]));
    }
    tertiary_data->dp_critics_list.num_of_critics = num_entries_per_dataset;
    EPGE_DBG(("SetCriticsList: num_event_crirics = [%d]",tertiary_data->dp_critics_list.num_of_critics));
}


static void SetCreditList(_in_ DP_RMD_DATA *data_list,_in_ ULONG num_dataset,  _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    ULONG dataset_idx = 0;

    for (dataset_idx = 0; (dataset_idx < num_dataset && dataset_idx < DP_RMD_MAX_CREDITS); dataset_idx++)
    {
        tertiary_data->dp_credit_list.credit[dataset_idx].classification =
            data_list[dataset_idx].request_data_ptr.credit.classification;
        EPGE_DBG(("SetCreditList: credit_type [%d]",
            data_list[dataset_idx].request_data_ptr.credit.classification));

        if(NULL != data_list[dataset_idx].request_data_ptr.credit.person_title)
        {
            copySrcToDest(&(tertiary_data->dp_credit_list.credit[dataset_idx].person_title),
                data_list[dataset_idx].request_data_ptr.credit.person_title,0);
            EPGE_DBG(("SetCreditList: person_title [%s]",
                tertiary_data->dp_credit_list.credit[dataset_idx].person_title));
        }

        if(NULL != data_list[dataset_idx].request_data_ptr.credit.person_given_name)
        {
            copySrcToDest(&(tertiary_data->dp_credit_list.credit[dataset_idx].person_given_name),
                data_list[dataset_idx].request_data_ptr.credit.person_given_name, 0);
            EPGE_DBG(("SetCreditList: person_given_name [%s]",
                tertiary_data->dp_credit_list.credit[dataset_idx].person_given_name));
        }

        if(NULL != data_list[dataset_idx].request_data_ptr.credit.person_family_name)
        {
            copySrcToDest(&(tertiary_data->dp_credit_list.credit[dataset_idx].person_family_name),
                data_list[dataset_idx].request_data_ptr.credit.person_family_name, 0);
            EPGE_DBG(("SetCreditList: person_family_name [%s]",
                tertiary_data->dp_credit_list.credit[dataset_idx].person_family_name));
        }

        if(NULL != data_list[dataset_idx].request_data_ptr.credit.organisation)
        {
            copySrcToDest(&(tertiary_data->dp_credit_list.credit[dataset_idx].organisation),
                data_list[dataset_idx].request_data_ptr.credit.organisation, 0);
            EPGE_DBG(("SetCreditList: organization [%s]",
                tertiary_data->dp_credit_list.credit[dataset_idx].organisation));
        }
        /*Memory assigned to members of the credit_list will be freed in LPS layer after storing the data to DB*/
    }
    tertiary_data->dp_credit_list.num_credits = num_dataset;
    EPGE_DBG(("SetCreditList: Number of credits: [%d]", tertiary_data->dp_credit_list.num_credits));
}

static void SetMediaInfoList(_in_ DP_RMD_DATA *data_list,_in_ ULONG num_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    ULONG dataset_idx = 0;

    for (dataset_idx = 0; (dataset_idx < num_dataset && dataset_idx < DP_RMD_MAX_MEDIA_POSTER); dataset_idx++)
    {
        copySrcToDest(&(tertiary_data->dp_media_list.media_list[dataset_idx].uri),
            data_list[dataset_idx].request_data_ptr.media.uri,0);
         EPGE_DBG(("SetMediaInfoList: file_path [%s]",
            tertiary_data->dp_media_list.media_list[dataset_idx].uri));

        tertiary_data->dp_media_list.media_list[dataset_idx].media_type=
            data_list[dataset_idx].request_data_ptr.media.media_type;
        EPGE_DBG(("SetMediaInfoList: media_type [%d]",
            tertiary_data->media_list.media_info[dataset_idx].media_type));
   }
    tertiary_data->dp_media_list.num_of_media = num_dataset;
    EPGE_DBG(("SetMediaInfoList: Number of medias: [%d]", tertiary_data->dp_media_list.num_of_media));
}

static STATUS SetTertiaryPropertiesData(_in_ DP_RMD_METADATA_PROPERTIES mdm_property,
    _in_ DP_RMD_DATA *data_list,_in_ ULONG num_dataset, ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;

    switch (mdm_property)
    {
    case DP_RMD_METADATA_BASE_CONTENT_DATA:
         SetBaseContentDetails(&data_list[0].request_data_ptr.base_content_data,
                tertiary_data);
        break;
    case DP_RMD_METADATA_MARKETING_MSG:
        SetMarketingMessage(data_list, tertiary_data);
        break;
    case DP_RMD_METADATA_AUDIO_LANG_LIST:
        SetAudioLangList(data_list, num_entries_per_dataset,tertiary_data);
        break;
    case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
        SetSubtitleLangList(data_list,num_entries_per_dataset,tertiary_data);
        break;
    case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
        SetCriticsList(data_list,num_entries_per_dataset,tertiary_data);
        break;
    case DP_RMD_METADATA_AWARDS_LIST:
    case DP_RMD_METADATA_KEYWORDS_LIST:
        /*Not implemented. No requirement currently to store these properties in DB*/
        break;
    case DP_RMD_METADATA_CREDITLIST:
        SetCreditList(data_list, num_dataset,tertiary_data);
        break;
    case DP_RMD_METADATA_MEDIA_INFO_LIST:
        SetMediaInfoList(data_list, num_dataset,tertiary_data);
        break;
    default:
        status = DP_RMD_STATUS_NOT_OK;
        break;
    }
    return status;
}
static STATUS SetTertiaryEventProperties(_in_ DR_REQUEST *request,
    _in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    UBYTE count = 0;
    DR_DATASET_INFO *dataset_info = NULL;
    STORAGE_METADATA_CONFIGURATION configuration = {0};

    EPGE_DBG(("SetTertiaryEventProperties: DR request Type %d",request->request_type));

    CLIENT_GetMetadataStorageConfiguration((void *)&configuration);
    status = PopulateDataSetInfo(configuration.properties,
        configuration.size, &dataset_info);

    if (status == DP_RMD_STATUS_OK)
    {
        dr_client_req_info->num_requests = 1;
        dr_client_req_info->request_info =
            (DR_MDM_REQUEST_INFO *) DP_Malloc (sizeof (DR_MDM_REQUEST_INFO));

        EPGE_DBG(("SetTertiaryEventProperties: DR dr_client_req_info->request_info address 0x%x",dr_client_req_info->request_info));

        if(dr_client_req_info->request_info != NULL)
        {
            memset(dr_client_req_info->request_info, 0, sizeof(DR_MDM_REQUEST_INFO));

            dr_client_req_info->request_info[0].response_handle = DP_RMD_INVALID_HANDLE;
            dr_client_req_info->request_info[0].request_handle = DP_RMD_INVALID_HANDLE;
            dr_client_req_info->request_info[0].dataset_info = dataset_info;
        }
        else
        {
            status = DP_RMD_STATUS_NOT_OK;
            /*Free already allocated memory for dataset informations to avoid memory leak.*/
            FreeDataSetInfo(&dataset_info, 1);
            EPGE_DBG(("SetTertiaryEventProperties: memory allocation failed!!"));
        }
    }
    else
    {
        FreeDataSetInfo(&dataset_info, 1);
    }
    EPGE_DBG(("SetTertiaryEventProperties: status %d",status));
    return status;
}

/*This functionality should be finally merged as part of DATARETRIEVER_DestroyRequest.
 *This activity will be taken up by  OSN team in upcoming sprints.*/

void DATARETRIEVER_DestroyTertiaryResource(_in_ DR_TERTIARY_METADATA *tertiary_data)
{
   USHORT dataset_idx = 0;
   USHORT num_of_dataset = tertiary_data->dp_credit_list.num_credits;

    for (dataset_idx = 0; dataset_idx < num_of_dataset; dataset_idx++)
    {
        if (NULL != tertiary_data->dp_credit_list.credit[dataset_idx].person_title)
           {
               DP_Free(tertiary_data->dp_credit_list.credit[dataset_idx].person_title);
               tertiary_data->dp_credit_list.credit[dataset_idx].person_title = NULL;
           }
           if (NULL != tertiary_data->dp_credit_list.credit[dataset_idx].person_given_name)
           {
               DP_Free(tertiary_data->dp_credit_list.credit[dataset_idx].person_given_name);
               tertiary_data->dp_credit_list.credit[dataset_idx].person_given_name = NULL;
           }
           if (NULL != tertiary_data->dp_credit_list.credit[dataset_idx].person_family_name)
           {
               DP_Free(tertiary_data->dp_credit_list.credit[dataset_idx].person_family_name);
               tertiary_data->dp_credit_list.credit[dataset_idx].person_family_name = NULL;
           }
           if (NULL != tertiary_data->dp_credit_list.credit[dataset_idx].organisation)
           {
               DP_Free(tertiary_data->dp_credit_list.credit[dataset_idx].organisation);
               tertiary_data->dp_credit_list.credit[dataset_idx].organisation = NULL;
           }
        }
}
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

static STATUS RetrieveProperties(_in_ DR_MDM_REQUEST_INFO *dr_req_info,
                                 _in_ DP_RMD_Object_Handle obj_handle,
                                 _in_ DR_REQ_TYPE request_type,
                                 _out_ DR_DATA *dr_data)
{
    STATUS status = DP_RMD_STATUS_NOT_OK;
    USHORT property_index = 0;
    DP_RMD_METADATA_PROPERTIES mdm_property = DP_RMD_RETRIEVAL_TYPE_UNDEF;

    /*Retrieve all properties one by one and fill the client data based on property retrieved*/
    for ( ; property_index < dr_req_info->dataset_info->num_properties; property_index++)
    {
        mdm_property = dr_req_info->dataset_info->properties[property_index];

        EPGE_DBG(("RetrieveProperties: is_list_property [%d], property_type =%d",
            IsListProperty(mdm_property),mdm_property));

        if (IsListProperty(mdm_property) == TRUE)
        {
            status = PopulateListProperty(dr_req_info->response_handle,obj_handle,mdm_property,
                    dr_req_info->retrieval_type,request_type,dr_data);
        }
        else
        {
            status = PopulateProperty(dr_req_info->response_handle ,obj_handle,mdm_property,
                        dr_req_info->retrieval_type,request_type,dr_data);
        }
        if (status != DP_RMD_STATUS_OK)
        {
            EPGE_ERROR_DBG(("RetrieveProperties: mdm_property: [%x] ERROR!!", mdm_property));
            status = DP_RMD_STATUS_OK;
        }
    }
    EPGE_DBG(("RetrieveProperties return status = %d",status));
    return status;
}

static BOOLEAN IsListProperty(_in_ ULONG property_type)
{
    BOOLEAN is_list = FALSE;

    switch (property_type) {
        case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
        case DP_RMD_METADATA_CREDITLIST:
        case DP_RMD_METADATA_CREDIT_MEDIALIST:
        case DP_RMD_METADATA_CLASSIFICATION_MEDIALIST:
        case DP_RMD_METADATA_WEBKEY_INFO_LIST:
        case DP_RMD_METADATA_KEYWORDS_LIST:
        case DP_RMD_METADATA_AWARDS_LIST:
        case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
        case DP_RMD_METADATA_AUDIO_LANG_LIST:
        case DP_RMD_METADATA_MEDIA_INFO_LIST:
        case DP_RMD_METADATA_GENRE_LIST:
        case DP_RMD_METADATA_RELATED_MATERIAL_LIST:
        case DP_RMD_METADATA_CLASSIFICATION_FILTERS:
        case DP_RMD_METADATA_EXTENDED_DESCRIPTION:
        case DP_RMD_METADATA_CONTENT_CLASSIFICATION_KEYS:
            is_list = TRUE;
            break;
        default:
            break;
    }
    return is_list;
}

static STATUS FillPropertiesToClientBuffer(_in_ DP_RMD_METADATA_PROPERTIES mdm_property,
                                           _in_ DP_RMD_DATA *data_list,
                                           _in_ ULONG num_dataset,
                                           _in_ ULONG num_entries_per_dataset,
                                           _in_ DR_REQ_TYPE request_type,
                                           _out_  DR_DATA *dr_data)
{

    STATUS status = DP_RMD_STATUS_OK;

    switch (request_type)
    {
 #ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    case DR_REQ_TYPE_TERTIARY_METADATA:
        SetTertiaryPropertiesData(mdm_property, data_list, num_dataset, num_entries_per_dataset,
                                        &dr_data->tertiary_data);
        break;
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
    case DR_REQ_TYPE_GROUP_INFO_DATA:
        SetGroupInfoPropertiesData(data_list[0].request_data_ptr.base_content_data,
                                        &dr_data->group_info);
        break;
#endif  /* FEATURE_GROUP_PROP_IN_HDD */

    default:
        status = DP_RMD_STATUS_NOT_OK;
        break;
    }
    EPGE_DBG(("FillPropertiesToClientBuffer: MDM property [%d], return status [%d]",mdm_property,status));
    return status;
}

static STATUS PopulateListProperty(_in_ DP_RMD_Response_Handle response_handle,
                                        _in_ DP_RMD_Object_Handle object_handle,
                                        _in_ DP_RMD_METADATA_PROPERTIES mdm_property,
                                        _in_ DP_RMD_RETRIEVAL_TYPE retrieval_type,
                                        _in_ DR_REQ_TYPE request_type,
                                        _out_ DR_DATA *dr_data)

{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    DP_RMD_DATA *data_list = NULL;
    DP_RMD_Object_Handle *obj_handle_array = DP_RMD_INVALID_HANDLE;
    ULONG num_of_data_set = 0;
    ULONG num_of_entry_per_data_set = 0;
    ULONG count = 0;
    BOOLEAN fetch_handle = FALSE;
    ULONG list_size = 0;

    status = ENGAPIMDMGetListSize(response_handle,object_handle, mdm_property,
        retrieval_type, &list_size);

    if (list_size > 0)
    {
        /* For the below property types MDM will return the list of SYSTEMSTRING's
           Hence data_list should be an array of size 1, where as
           for other properties it should be of size of mdm_property_list */
    if ((mdm_property == DP_RMD_METADATA_SUBTITLE_LANG_LIST) ||
        (mdm_property == DP_RMD_METADATA_KEYWORDS_LIST) ||
        (mdm_property == DP_RMD_METADATA_AWARDS_LIST) ||
        (mdm_property == DP_RMD_METADATA_CRITICS_REVIEW_LIST) ||
        (mdm_property == DP_RMD_METADATA_AUDIO_LANG_LIST) ||
        (mdm_property == DP_RMD_METADATA_EXTENDED_DESCRIPTION) ||
        (mdm_property == DP_RMD_METADATA_CONTENT_CLASSIFICATION_KEYS) ||
        (mdm_property == DP_RMD_METADATA_CLASSIFICATION_FILTERS))
        {
            num_of_data_set = 1;
            num_of_entry_per_data_set = list_size;
        }
        else
        {
            num_of_data_set = list_size;
            num_of_entry_per_data_set = 1;
            fetch_handle = TRUE;
        }

        /* Allocate memory for the data set. */
        data_list = (DP_RMD_DATA *)DP_Malloc(sizeof(DP_RMD_DATA) * num_of_data_set);
        if (data_list != NULL)
        {
            memset(data_list, 0, (sizeof(DP_RMD_DATA) * num_of_data_set));
            switch (mdm_property)
            {
            case DP_RMD_METADATA_CLASSIFICATION_FILTERS:
            case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
            case DP_RMD_METADATA_KEYWORDS_LIST:
            case DP_RMD_METADATA_AWARDS_LIST:
            case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
            case DP_RMD_METADATA_AUDIO_LANG_LIST:
            case DP_RMD_METADATA_CONTENT_CLASSIFICATION_KEYS:
                /* For the above property types MDM will return the list of SYSTEMSTRING's
                   Hence num_of_data_set is 1, and  num_of_entry_per_data_set is
                   jNumOfElements. */
                data_list[0].request_data_ptr.p_awards_info = (UBYTE **)
                    DP_Malloc(sizeof(UBYTE *) * num_of_entry_per_data_set);
                if (data_list[0].request_data_ptr.p_awards_info != NULL)
                {
                    memset(data_list[0].request_data_ptr.p_awards_info, 0,
                        (sizeof(UBYTE *) * num_of_entry_per_data_set));
                    /* This is a single property which returns the list of
                       SYSTEMSTRING_Handles. */
                    data_list[0].metadata_property_type = mdm_property;
                }
                else
                {
                    status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
                }
                break;

            case DP_RMD_METADATA_EXTENDED_DESCRIPTION:
                /* Allocate memory for corresponding data objects also. */
                data_list[0].metadata_property_type = mdm_property;
                data_list[0].request_data_ptr.p_extended_desc_data =
                    (DP_RMD_EXTENDED_DESCRIPTION *)
                        DP_Malloc(sizeof(DP_RMD_EXTENDED_DESCRIPTION) * num_of_entry_per_data_set);

                if (data_list[0].request_data_ptr.p_extended_desc_data != NULL)
                {
                    memset(data_list[0].request_data_ptr.p_extended_desc_data, 0,
                        sizeof(DP_RMD_EXTENDED_DESCRIPTION) * num_of_entry_per_data_set);
                }
                else
                {
                    status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
                    break;
                }
                fetch_handle = FALSE;
                break;

            case DP_RMD_METADATA_GENRE_LIST:
                for (count = 0; count < num_of_data_set; count++)
                {
                    data_list[count].metadata_property_type = mdm_property;
                }
                fetch_handle = FALSE;
                break;

            case DP_RMD_METADATA_CREDITLIST:
                for (count = 0; count < num_of_data_set; count++)
                {
                    data_list[count].metadata_property_type = mdm_property;
                }
                break;

            case DP_RMD_METADATA_CREDIT_MEDIALIST:
            case DP_RMD_METADATA_CLASSIFICATION_MEDIALIST:
            case DP_RMD_METADATA_MEDIA_INFO_LIST:
                for (count = 0; count < num_of_data_set; count++)
                {
                    data_list[count].metadata_property_type = mdm_property;
                }
                break;
            case DP_RMD_METADATA_RELATED_MATERIAL_LIST:
                for (count = 0; count < num_of_data_set; count++)
                {
                    data_list[count].metadata_property_type = mdm_property;
                }
                break;

            default:
                EPGE_ERROR_DBG(("DP_dataretriever.c: Unknown property type."));
                status = DP_RMD_STATUS_NOT_OK;
                break;
            }
        }
        else
        {
            EPGE_ERROR_DBG(("DP_dataretriever.c: Memory allocation failed."));
            status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
        }

        if (status == DP_RMD_STATUS_OK)
        {
            obj_handle_array = (DP_RMD_Object_Handle *)
                    DP_Malloc(sizeof(DP_RMD_Object_Handle) * num_of_data_set);
            if (NULL != obj_handle_array)
            {
                memset(obj_handle_array, 0,
                        sizeof(DP_RMD_Object_Handle) * num_of_data_set);

                /* For the below property types MDM will return the list of SYSTEMSTRING's
                   Hence data set handles retrieval is not required for these property types,
                   for all other MDM returns structure instances, hence ENGAPIMDMGetDataSetHandles()
                   is required to get the structure handles. */
                if (fetch_handle == FALSE)
                {
                    obj_handle_array[0] = object_handle;
                    status = DP_RMD_STATUS_OK;
                }
                else
                {
                    /* Get the dataset handles. */
                    status = ENGAPIMDMGetDataSetHandles(
                        response_handle,object_handle,num_of_data_set,
                        mdm_property,retrieval_type,0,obj_handle_array);
                }
            }
            else
            {
                status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
            }

            if (status == DP_RMD_STATUS_OK)
            {
                   status = ENGAPIMDMRetrieveMetadata(response_handle, obj_handle_array, 0 /* start_index */,
                    list_size, data_list);

                if (status == DP_RMD_STATUS_OK)
                {
                    status = FillPropertiesToClientBuffer(mdm_property,data_list,
                        num_of_data_set,num_of_entry_per_data_set,request_type,dr_data);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("DP_dataretriever.c: ENGAPIMDMRetrieveMetadata" " failed."));
            }

            /* Free the memory allocated. */
            DP_Free(obj_handle_array);
            obj_handle_array = NULL;
        }

        /* Free up the resources allocated. */
        if (NULL != data_list)
        {
            FreeMetadataResource(data_list, num_of_data_set, num_of_entry_per_data_set, mdm_property);
            DP_Free(data_list);
            data_list = NULL;
        }
    }
    EPGE_DBG(("DP_dataretriever.c: returned status: [%d]", status));
    return status;
}


static STATUS PopulateProperty( _in_ DP_RMD_Response_Handle response_handle,
                                _in_ DP_RMD_Object_Handle object_handle,
                                _in_ DP_RMD_METADATA_PROPERTIES mdm_property,
                                _in_ DP_RMD_RETRIEVAL_TYPE retrieval_type,
                                _in_ DR_REQ_TYPE request_type,
                                _out_ DR_DATA *dr_data)
{
   STATUS status = DP_RMD_STATUS_OK;
   DP_RMD_DATA request_data = {0};
   DP_RMD_Object_Handle obj_handle = DP_RMD_INVALID_HANDLE;

   memset(&request_data,0, sizeof(DP_RMD_DATA));
   request_data.metadata_property_type = mdm_property;

   /* Fetch the object handle, if property passed is Content DRM
    Flags or Offer DRM Flags. */
   if ((mdm_property == DP_RMD_METADATA_OFFER_DRM_FLAGS) ||
         (mdm_property == DP_RMD_METADATA_DRM_FLAGS))
   {
      /* Todo: Implement mdm_property */
      EPGE_ERROR_DBG(("DRM support is not yet implmented "));
      status = ERROR;
   }
   else
   {
      obj_handle = object_handle;
   }

   if (status == DP_RMD_STATUS_OK)
   {
      status = ENGAPIMDMRetrieveMetadata(response_handle, &obj_handle,
         0 /* start_index */, 1 /* No of data. */, &request_data);

      /* Fill Client buffer. */
      if (status == DP_RMD_STATUS_OK)
      {
         /*Since these properties are not list properties so num_dataset = 1 and num_entries_per_dataset =1 */
         status = FillPropertiesToClientBuffer(mdm_property,&request_data,1,1,
                                               request_type,dr_data);
      }
   }
   /* Free the memory allocated. */
   FreeMetadataResource(&request_data, 1, 1, mdm_property);

   EPGE_DBG(("PopulateProperty: returned status: [%d]", status));
   return status;
}

static DP_RMD_STATUS SetSystemLangFilterParams(_in_ UBYTE*string_data,
    _in_out_ DP_RMD_FILTER_CONFIG_PARAMS *filter_param)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_NOT_OK;
    UBYTE *sys_lang = NULL;

    sys_lang = (UBYTE*)DP_Malloc(sizeof(UBYTE) * (strlen((char *)string_data) + 1));
    if (sys_lang != NULL)
    {
        strcpy((char *)sys_lang, (char *)string_data);
        if (sys_lang != NULL)
        {
            filter_param->config_info.p_config_value = (void *)sys_lang;
            EPGE_DBG(("SetSystemLangFilterParams: sys_lang: [%x]",
                *sys_lang));
            status = DP_RMD_STATUS_OK;
        }
        else
        {
            /* SYSTEMLANG_Handle creation failed. Free the memory allocated for it. */
            DP_Free(sys_lang);
            sys_lang = NULL;
            EPGE_ERROR_DBG(("SetSystemLangFilterParams: SYSTEMLANG_MapIso639() failed."));
        }
    }
    return status;
}
#ifdef FEATURE_GROUP_PROP_IN_HDD
static STATUS SetGroupProperties(_in_ DR_REQUEST *request,
    _in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;
    DR_DATASET_INFO *dataset_info = NULL;

    DP_RMD_METADATA_PROPERTIES props[] = {DP_RMD_METADATA_BASE_CONTENT_DATA};
    EPGE_DBG(("SetGroupProperties: DR request Type %d",request->request_type));
    status = PopulateDataSetInfo(props,1, &dataset_info);
    if (status == DP_RMD_STATUS_OK)
    {
        dr_client_req_info->num_requests = 1;
        dr_client_req_info->request_info =
            (DR_MDM_REQUEST_INFO *) DP_Malloc (sizeof (DR_MDM_REQUEST_INFO));

        EPGE_DBG(("SetGroupProperties: DR dr_client_req_info->request_info address 0x%x",dr_client_req_info->request_info));
        if (dr_client_req_info->request_info != NULL)
        {
            memset(dr_client_req_info->request_info, 0, sizeof(DR_MDM_REQUEST_INFO));

            dr_client_req_info->request_info[0].response_handle = DP_RMD_INVALID_HANDLE;
            dr_client_req_info->request_info[0].request_handle = DP_RMD_INVALID_HANDLE;
            dr_client_req_info->request_info[0].dataset_info = dataset_info;
        }
        else
        {
            status = DP_RMD_STATUS_NOT_OK;
            /*Free already allocated memory for dataset informations to avoid memory leak.*/
            FreeDataSetInfo(&dataset_info, 1);
            EPGE_DBG(("SetGroupProperties: memory allocation failed!!"));
        }
    }
    else
    {
        FreeDataSetInfo(&dataset_info, 1);
    }
    EPGE_DBG(("SetGroupProperties: status %d",status));
    return status;
}

static STATUS SetGroupInfoPropertiesData(_in_ DP_RMD_BASE_CONTENT_DATA mdm_base_content_data,
                                        _out_ DR_GROUP_INFO *group_info)
{
    DP_RMD_STATUS status = DP_RMD_STATUS_OK;

    group_info->group_type = mdm_base_content_data.group_type;
    /* need to revisit this when we need to store series-id for PDL downloads to support PVR/PDL collapsing */
    if (group_info->group_type == DP_RMD_CONTENT_GROUP_SERIES)
    {
        group_info->series_id= mdm_base_content_data.series_id;
    }

    EPGE_DBG(("SetGroupInfoPropertiesData::content_detail:  content_identifier [%s]",mdm_base_content_data.content_identifier));
    status = APPBASE_GetContentIDFromCU(mdm_base_content_data.content_identifier, group_info->group_id, EPGE_MAX_LOCATOR_URI_LENGTH);
    strcpy((char *)group_info->group_title,(char *)mdm_base_content_data.title);
    EPGE_DBG(("SetGroupInfoPropertiesData::content_detail:  group title [%s]",group_info->group_title));
    EPGE_DBG(("SetGroupInfoPropertiesData::content_detail:  group_type [%d]",group_info->group_type));
    EPGE_DBG(("SetGroupInfoPropertiesData::content_detail:  group_id [%s]",group_info->group_id));
    EPGE_DBG(("SetGroupInfoPropertiesData::content_detail:  series_id [%d]",group_info->series_id));
    return status;
}
#endif  /* FEATURE_GROUP_PROP_IN_HDD */

/*******************************DEBUG Functions*********************************/
#if (defined _DEBUG  || defined WIN32)
static void PrintDatasetProperties(_in_ DP_RMD_METADATA_PROPERTIES *properties,
    _in_ USHORT num_properties)
{
    USHORT count = 0;
    for (;count < num_properties;count++)
    {
        EPGE_DBG(("Dataset Properties[%d]= %d",count,properties[count]));
    }
}
#endif  /*(defined _DEBUG  || defined WIN32) */

#endif /*#FEATURE_DATA_RETRIEVER*/


