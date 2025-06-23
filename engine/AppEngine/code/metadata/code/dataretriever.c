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
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* CMCF Inc */
#include "systemtime.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"

/* MDM Specific includes. */
#include "apimdm.h"

/*MW service include*/
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "memcfg.h"
#include "appbase.h"
#include "mdm.h"
#include "cmc_util.h"
#include "applog.h"
#include "purchase.h"
#include "xtvsim.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "xtveim.h"
#include "dataretriever.h"
#include "mdm_util.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_DR_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define MAX_REGION_ID_LEN 12
#define ARR_ELEMENTS(array) (sizeof(array)/sizeof(array[0]))
#define MAP_MDM_STATUS(status) \
        ((status == MDM_STATUS_OK) ? OK : ERROR)

/*Below macro has been defined as per DR_REQ_TYPE_PLAYBACK_DATA
    While adding new DR_REQ_TYPE , this value should be updated, if required.*/
#define MAX_DATASET_INFO_COUNT (2)

/* MDM Property sets required to create DR request against specific DR_REQ_TYPE*/
#ifndef FEATURE_HEP_BILL_ON_VIEW
#define PB_CONTENT_DETAILS {API_MDM_METADATA_BASE_CONTENT_DATA, API_MDM_METADATA_GENRE_LIST, API_MDM_METADATA_PDL_CONTENT_TYPE, API_MDM_METADATA_BOOKING_TYPE, API_MDM_METADATA_RECORDED_DURATION, API_MDM_METADATA_CHANNEL_NUMBER}      /*playback content details properties*/
#else
#define PB_CONTENT_DETAILS { API_MDM_METADATA_BASE_CONTENT_DATA, API_MDM_METADATA_GENRE_LIST, API_MDM_METADATA_PDL_CONTENT_TYPE, API_MDM_METADATA_BOOKING_TYPE, API_MDM_METADATA_RECORDED_DURATION, API_MDM_METADATA_IS_HEP_PURCHASED, API_MDM_METADATA_REPORTED_VIEWED, API_MDM_METADATA_CHANNEL_NUMBER}      /*playback content details properties*/
#define PB_BILLING_DETAILS {API_MDM_METADATA_REPORTED_VIEWED}
#endif /* FEATURE_HEP_BILL_ON_VIEW */
#define PB_DELIVERY_DETAILS {API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY}                                                              /*playback delivery details properties*/

/*It holds MDM Dataset informations */
typedef struct _DR_DATASET_INFO
{
    API_MDM_MetadataSet_Handle handle;
    API_MDM_METADATA_PROPERTIES *properties;    /* pointing to properties array against DR_REQ_TYPE*/
    USHORT num_properties;                     /* total num of properties which are pointing by properties pointer against DR_REQ_TYPE*/
} DR_DATASET_INFO;

typedef struct _DR_MDM_REQUEST_INFO
{
    API_MDM_RETRIEVAL_TYPE retrieval_type;   /* mdm retrieval type corresponds to each request created for MDM query*/
    DR_DATASET_INFO *dataset_info;           /* data set handle and properties information per MDM request */
    API_MDM_Request_Handle request_handle;   /* mdm requset handle */
    API_MDM_Response_Handle response_handle; /* response handle corresponding to mdm request being initiated */
    DR_RESPONSE_STATUS response_status;      /* status of DR request, which is used to send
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
static void SetPlaybackData(_in_ API_MDM_METADATA_PROPERTIES mdm_property,
    _in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset, _in_ ULONG num_entries_per_dataset,
    _out_ DR_DATA_PLAYBACK *playback_data);
static STATUS FillPropertiesToClientBuffer(_in_ API_MDM_METADATA_PROPERTIES mdm_property,
    _in_ API_MDM_DATA *data_list, _in_ ULONG num_dataset, _in_ ULONG num_entries_per_dataset,
    _in_ DR_REQ_TYPE request_type, _out_  DR_DATA *dr_data);
static STATUS PopulateListProperty(_in_ API_MDM_Object_Handle object_handle,
    _in_ API_MDM_METADATA_PROPERTIES mdm_property, _in_ API_MDM_RETRIEVAL_TYPE retrieval_type,
   _in_ DR_REQ_TYPE request_type, _out_ DR_DATA *dr_data);
static STATUS PopulateProperty(_in_ API_MDM_Object_Handle object_handle,
    _in_ API_MDM_METADATA_PROPERTIES mdm_property, _in_ API_MDM_RETRIEVAL_TYPE retrieval_type,
    _in_ DR_REQ_TYPE request_type,_out_ DR_DATA *dr_data);
static STATUS RetrieveProperties(_in_ DR_MDM_REQUEST_INFO *dr_req_info,
    _in_ API_MDM_Object_Handle obj_handle, _in_ DR_REQ_TYPE request_type, _out_ DR_DATA *dr_data);
static STATUS SetPlaybackDeliveryParams(_in_ API_MDM_DATA *data_list,
    _in_ ULONG num_dataset, _in_ LOCATOR *loc, _out_ DR_DATA_PLAYBACK *playback_data);
static STATUS RetrieveDeliveryInstanceProperties(_in_ DR_MDM_REQUEST_INFO *dr_req_info,
    _in_ API_MDM_Object_Handle *obj_handle_array,_in_ USHORT list_size,
    _in_ LOCATOR *loc, _in_ DR_REQ_TYPE request_type, _out_ DR_DATA *dr_data);
static STATUS RetrieveMetadataForAllResponses(_in_ DR_CLIENT_REQ_INFO *client_req_info,
    _out_ DR_DATA *dr_data);
static STATUS SetPlaybackDatasetProperties(_in_ DR_REQUEST *request,
    _in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info);
static STATUS SetClientDatasetInfo(_in_ DR_REQUEST *request,
    _out_ DR_CLIENT_REQ_INFO * dr_client_req_info);
static STATUS CreateMetadataSetHandles(_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info);
static STATUS CreateAndConfigureMetadataRequests(_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info);
static STATUS SendRequests(_in_ DR_REQUEST *request,_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info);
static void SendDRResponseToRequestedClient(_in_ DR_CLIENT_REQ_INFO *dr_client_req_info,
    _in_ DR_RESPONSE_STATUS notify_status);
static STATUS AddToDRClientList(_in_ DR_CLIENT_REQ_INFO *dr_client_req_info);
static void RemoveFromDRClientList(_in_ DR_REQUEST_ID dr_request_id);
static BOOLEAN RetrieveClientRequestInfo(_in_ ULONG request_handle,
    _out_ DR_CLIENT_REQ_INFO **client_req_info,_out_ DR_MDM_REQUEST_INFO **mdm_req_info);
static DR_CLIENT_REQ_INFO_NODE* GetDRClientNode(_in_ DR_REQUEST_ID dr_request_id);
static void GenerateDRRequestId(_out_ DR_REQUEST_ID *dr_request_id);
static STATUS SetPlaybackContentDetails(_in_ API_MDM_BASE_CONTENT_DATA *mdm_base_content_data,
    _out_ DR_DATA_PLAYBACK *playback_data);
static API_MDM_FILTER_TYPE GetMDMFilterType(_in_ DR_FILTER_TYPE dr_filter_type);
static void DATARETRIEVER_MdmResponseHandler(_in_ API_MDM_Request_Handle request_handle,
    _in_ UBYTE response_status, _in_ API_MDM_RETRIEVAL_TYPE request_type,
    _in_ API_MDM_ERROR_RESPONSE *error_response, _in_ API_MDM_Response_Handle response_handle);
static STATUS PopulateDataSetInfo(_in_ API_MDM_METADATA_PROPERTIES *props,
    _in_ UBYTE size, _out_ DR_DATASET_INFO **dr_dataset_info);
static STATUS DestroyDRAllocatedResources(_in_ DR_CLIENT_REQ_INFO *client_req_info);
static void FreeDataSetInfo(_in_ DR_DATASET_INFO **dataset_list, _in_ UBYTE num_requests);

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
static STATUS SetTertiaryPropertiesData(_in_ API_MDM_METADATA_PROPERTIES mdm_property,
    _in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset, _in_ ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data);
static STATUS SetTertiaryEventProperties(_in_ DR_REQUEST *request,
    _in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info);
static STATUS SetBaseContentDetails(_in_ API_MDM_BASE_CONTENT_DATA *mdm_base_content_data,
    _out_ DR_TERTIARY_METADATA *tertiary_data);
static STATUS SetMarketingMessage(_in_ API_MDM_DATA *data_list,
    _out_ DR_TERTIARY_METADATA *tertiary_data);
static STATUS SetAudioLangList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset,
    ULONG num_entries_per_dataset,_out_ DR_TERTIARY_METADATA *tertiary_data);
static STATUS SetSubtitleLangList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset,
    ULONG num_entries_per_dataset,_out_ DR_TERTIARY_METADATA *tertiary_data);
static STATUS SetCriticsList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset,
    ULONG num_entries_per_dataset,_out_ DR_TERTIARY_METADATA *tertiary_data);
static STATUS SetAwardInfoList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset,
    ULONG num_entries_per_dataset,_out_ DR_TERTIARY_METADATA *tertiary_data);
static STATUS SetKeywordList(_in_ API_MDM_DATA *data_list, _in_ ULONG num_dataset,
    _in_ ULONG num_entries_per_dataset, _out_ DR_TERTIARY_METADATA *tertiary_data);
static STATUS SetCreditList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset,
    ULONG num_entries_per_dataset,_out_ DR_TERTIARY_METADATA *tertiary_data);
static STATUS SetMediaInfoList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset,
    _in_ ULONG num_entries_per_dataset, _out_ DR_TERTIARY_METADATA *tertiary_data);
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
static STATUS SetGroupInfoPropertiesData(_in_ API_MDM_BASE_CONTENT_DATA *mdm_base_content_data,
  _out_ DR_GROUP_INFO *group_info);
static STATUS GetUTF8StringWithPrefix(_in_ SYSTEMSTRING_Handle handle, _in_ ULONG buffer_len,
        _out_ ULONG *actual_len, _out_ UBYTE *buffer);
#endif  /* FEATURE_GROUP_PROP_IN_HDD */
static STATUS SetBaseContentProperties(_in_ DR_REQUEST *request,
                                       _in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info);

#ifdef FEATURE_HEP_BILL_ON_VIEW
static void SetViewReportData(_in_ API_MDM_METADATA_PROPERTIES mdm_property,
    _in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset, ULONG num_entries_per_dataset,
    _out_ DR_DATA_VIEW_REPORT *view_report_data);
#endif
static STATUS SetSeriesInfoPropertiesData(_in_ API_MDM_BASE_CONTENT_DATA    *mdm_base_content_data,
                                          _out_ DR_SERIES_INFO              *series_info);

#if (defined _DEBUG  || defined WIN32)
static void PrintDatasetProperties(_in_ API_MDM_METADATA_PROPERTIES *properties,
                                                      _in_ USHORT num_properties);
static void PrintDRClientRequestInfo(_in_ DR_MDM_REQUEST_INFO *dr_req_info);
#endif  /*(defined _DEBUG  || defined WIN32) */

/***********************************************************************/

void DATARETRIEVER_Init(void)
{
    /*Register callback handler with MDM module */
    ENGAPIMDMRegisterResponseListener(MDM_MODULE_TAG_DATARETRIEVER,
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
    _in_ DATARETRIEVER_ResponseCallbackHandler handler, _out_ DR_REQUEST_ID *request_id)
{
    STATUS status = MDM_STATUS_NOT_OK;
    DR_CLIENT_REQ_INFO dr_client_req_info = {0};

    EPGE_ENTRY_DBG(("DATARETRIEVER_RequestData"));

    if ((request == NULL) || (handler == NULL) || (request_id == NULL))
    {
        EPGE_ERROR_DBG(("DATARETRIEVER_RequestData() Invalid parameters "));
        return MDM_STATUS_INVALID_PARAMETER;
    }

    /* Step 1.Build data set informations based on DR_REQ_TYPE.*/
    status = SetClientDatasetInfo(request,&dr_client_req_info);

    if (status == MDM_STATUS_OK)
    {
        /* Step 2 & 3. Now create metadata set handles, request handles and configure with MDM */
        status = CreateMetadataSetHandles(&dr_client_req_info);

        if (status == MDM_STATUS_OK)
        {
            status = CreateAndConfigureMetadataRequests(&dr_client_req_info);
        }

        if (status == MDM_STATUS_OK)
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

        if (status == MDM_STATUS_OK)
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
            status = MDM_STATUS_NOT_OK;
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
    STATUS status = MDM_STATUS_NOT_OK;
    DR_CLIENT_REQ_INFO_NODE *list_entry = NULL;

    EPGE_ENTRY_DBG(("DATARETRIEVER_FetchData"));

    if ((dr_data == NULL) || (dr_request_id == INVALID_DR_REQUEST_ID))
    {
        EPGE_ERROR_DBG(("DATARETRIEVER_FetchData: Invalid parameter"));
        return MDM_STATUS_INVALID_PARAMETER;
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
    STATUS status = MDM_STATUS_NOT_OK;
    DR_CLIENT_REQ_INFO_NODE *list_entry = NULL;

    EPGE_ENTRY_DBG(("DATARETRIEVER_DestroyRequest"));
    EPGE_DBG(("DATARETRIEVER_DestroyRequest: DR request Id =%x",dr_request_id));

    if (dr_request_id == INVALID_DR_REQUEST_ID)
    {
        return MDM_STATUS_INVALID_PARAMETER;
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
static void DATARETRIEVER_MdmResponseHandler(_in_ API_MDM_Request_Handle request_handle,
    _in_ UBYTE response_status, _in_ API_MDM_RETRIEVAL_TYPE request_type,
    _in_ API_MDM_ERROR_RESPONSE *error_response, _in_ API_MDM_Response_Handle response_handle)

{
    DR_CLIENT_REQ_INFO *client_req_info = NULL;
    DR_MDM_REQUEST_INFO *mdm_req_info = NULL;
    DR_RESPONSE_STATUS notify_status = DR_RESPONSE_STATUS_SUCCESS;

    if (RetrieveClientRequestInfo(request_handle,&client_req_info,&mdm_req_info) == TRUE)
    {
        EPGE_DBG(("DATARETRIEVER_MdmResponseHandler:MDM Response for request handle = %x num_resp %d num_req %d",
        request_handle,client_req_info->num_responses, client_req_info->num_requests));

        mdm_req_info->response_handle = response_handle;
        mdm_req_info->response_status = response_status;

        if (response_status != DR_RESPONSE_STATUS_SUCCESS)
        {
            /*Any response failure will lead to the DR response failure.Its caller responsibility
                            to destroy the request */
            notify_status = DR_RESPONSE_STATUS_FAILED;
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
        if (((notify_status == DR_RESPONSE_STATUS_FAILED) ||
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

static STATUS SetPlaybackContentDetails(_in_ API_MDM_BASE_CONTENT_DATA *mdm_base_content_data,
    _out_ DR_DATA_PLAYBACK *playback_data)
{
    STATUS status = MDM_STATUS_OK;
    LOCATOR locator = {0};
    uint32_t len = 2;
    UBYTE user_nibbles[2] = {0};

    /*service reference*/
    if (OK == APPBASE_GetLocatorFromCU(mdm_base_content_data->channel_identifier, &locator))
    {
        status = APPBASE_GetServiceReferenceFromLocator(&locator,
                            &playback_data->content_detail.service_ref);

        EPGE_DBG(("SetPlaybackData:: status [%d], SERV REF - [SID - %d TID - %d NID - %d]",
                status,playback_data->content_detail.service_ref.service_id,
                playback_data->content_detail.service_ref.transport_stream_id,
                playback_data->content_detail.service_ref.original_network_id));
    }

    /*recorded time*/
    playback_data->content_detail.recorded_time =
                        mdm_base_content_data->broadcast_date_time;

    /*content duration*/
    playback_data->content_detail.duration = mdm_base_content_data->duration;

    /*parental rating*/
    playback_data->content_detail.parental_rating =
        (UBYTE)mdm_base_content_data->parental_rating_info.parental_rating;

    EPGE_DBG(("SetPlaybackData::content_details: recorded time [%lu],duration [%lu] rating [%d]",
    playback_data->content_detail.recorded_time, playback_data->content_detail.duration,
    playback_data->content_detail.parental_rating));

    /*User nibbles*/
    if (ENGAPICmcUtilGetCByteArrayFromSystemString( mdm_base_content_data->user_nibbles,
            user_nibbles,len) == OK)
    {
        playback_data->content_detail.content_bits = user_nibbles[0];
        EPGE_DBG(("SetPlaybackData::content_detail: user nibbles [%x]",
                                playback_data->content_detail.content_bits));
    }
    else
    {
        status = MDM_STATUS_NOT_OK;
    }

    EPGE_DBG(("SetPlaybackContentDetails::return status [%d]",status));
    return status;
}

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
static STATUS SetBaseContentDetails(_in_ API_MDM_BASE_CONTENT_DATA *mdm_base_content_data,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    STATUS status = MDM_STATUS_OK;
    UBYTE len = 0;
    /* Filling the base content data */

    tertiary_data->episode_number = mdm_base_content_data->episode_number;
    tertiary_data->season_number = mdm_base_content_data->season_number;
    tertiary_data->year_of_release = mdm_base_content_data->production_year;
    tertiary_data->star_rating = mdm_base_content_data->star_rating;
    tertiary_data->audio_format = mdm_base_content_data->audio_type;
    tertiary_data->aspect_ratio = mdm_base_content_data->aspect_ratio;

    EPGE_DBG(("SetBaseContentDetails: Episode_number   =   [%d]",
        mdm_base_content_data->episode_number));
    EPGE_DBG(("SetBaseContentDetails: Season_number    =   [%d]",
        mdm_base_content_data->season_number));
    EPGE_DBG(("SetBaseContentDetails: Production_year  =   [%d]",
        mdm_base_content_data->production_year));
    EPGE_DBG(("SetBaseContentDetails: Star_rating      =   [%d]",
        mdm_base_content_data->star_rating));
    EPGE_DBG(("SetBaseContentDetails: Audio_type       =   [%d]",
        mdm_base_content_data->audio_type));
    EPGE_DBG(("SetBaseContentDetails: Aspect_ratio     =   [%d]",
        mdm_base_content_data->aspect_ratio));

    ENGAPICmcUtilGetCByteArrayFromSystemString(mdm_base_content_data->production_location,
            tertiary_data->country_of_release, PCDB_RMD_COUNTRY_RELEASE_LEN);
    EPGE_DBG(("SetBaseContentDetails::content_detail: country_of_release [%s]",
                            tertiary_data->country_of_release));
    return status;
}

static STATUS SetMarketingMessage(_in_ API_MDM_DATA *data_list,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    ENGAPICmcUtilGetCByteArrayFromSystemString(
        *((SYSTEMSTRING_Handle *)data_list[0].request_data_ptr.p_extended_content_data),
        tertiary_data->marketing_message, PCDB_RMD_MARKET_MSG_MAX_LEN);

    return MDM_STATUS_OK;
}

static STATUS SetAudioLangList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset, ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    STATUS status = MDM_STATUS_OK;
    ULONG dataset_idx = 0;
    ULONG data_entry_idx = 0;

    /* For Audio lang list num_of_entry_per_dataset can be greater than 1 also but
       num_of_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_dataset; dataset_idx++)
    {
        for (data_entry_idx = 0;
            (data_entry_idx < num_entries_per_dataset && data_entry_idx < PCDB_RMD_MAX_AUDIO_LANGUAGE);
            data_entry_idx++)
        {
            /* Audio Lang. */
            status = ENGAPICmcUtilGetCByteArrayFromSystemString(
                data_list[dataset_idx].request_data_ptr.p_audio_lang[data_entry_idx],
                tertiary_data->audio_lang_list.audio_lang[data_entry_idx], PCDB_RMD_MAX_LENGTH_OF_AUDIO_LANG);
            EPGE_DBG(("SetAudioLangList: audio_lan_data[%d][%d] = [%s]",
                dataset_idx, data_entry_idx, tertiary_data->audio_lang_list.audio_lang[data_entry_idx]));
        }
    }

    tertiary_data->audio_lang_list.num_of_lang = num_entries_per_dataset;
    EPGE_DBG(("SetAudioLangList: num_audio_language = [%d]",
        tertiary_data->audio_lang_list.num_of_lang));
    return status;
}

static STATUS SetSubtitleLangList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset, ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    STATUS status = MDM_STATUS_OK;
    ULONG dataset_idx = 0;
    ULONG data_entry_idx = 0;

    /* For Subtitle lang list num_of_entry_per_dataset can be greater than 1 also but
       num_of_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_dataset; dataset_idx++)
    {
        for (data_entry_idx = 0;
            (data_entry_idx < num_entries_per_dataset && data_entry_idx < PCDB_RMD_MAX_SUBTITLE_LANGUAGE);
            data_entry_idx++)
        {
            /* Subtitle string. */
            status = ENGAPICmcUtilGetCByteArrayFromSystemString(
                data_list[dataset_idx].request_data_ptr.p_subtitle_lang[data_entry_idx],
                tertiary_data->subtitle_lang_list.audio_subtitle_lang[data_entry_idx], PCDB_RMD_MAX_LENGTH_OF_SUBTITLE_LANG);
            EPGE_DBG(("SetSubtitleLangList: subtitle_lan_data[%d][%d] = [%s]",
                dataset_idx, data_entry_idx, tertiary_data->subtitle_lang_list.audio_subtitle_lang[data_entry_idx]));
            }
        }
    tertiary_data->subtitle_lang_list.num_of_subtitle_lang = num_entries_per_dataset;
    EPGE_DBG(("SetSubtitleLangList: num_subtitle_language = [%d]",
        tertiary_data->subtitle_lang_list.num_of_subtitle_lang));
    return status;
}

static STATUS SetCriticsList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset, ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    STATUS status = MDM_STATUS_OK;
    ULONG dataset_idx = 0;
    ULONG data_entry_idx = 0;

    /* For Event critics list num_of_entry_per_dataset can be greater than 1 also but
       num_of_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_dataset; dataset_idx++)
    {
        for (data_entry_idx = 0;
            (data_entry_idx < num_entries_per_dataset && data_entry_idx < PCDB_RMD_MAX_CRITIC_REVIEWS);
            data_entry_idx++)
        {
            /* critics string. */
            status = ENGAPICmcUtilGetCByteArrayFromSystemString(
                data_list[dataset_idx].request_data_ptr.p_critics_review[data_entry_idx],
                tertiary_data->critics_list.event_critics[data_entry_idx], PCDB_RMD_MAX_CRITIC_REVIEW_LEN);
            EPGE_DBG(("SetCriticsList: critics_data[%d][%d] = [%s]",
                dataset_idx, data_entry_idx,tertiary_data->critics_list.event_critics[data_entry_idx]));
        }
    }
    tertiary_data->critics_list.num_of_event_critics = num_entries_per_dataset;
    EPGE_DBG(("SetCriticsList: num_event_crirics = [%d]",
        tertiary_data->critics_list.num_of_event_critics));
    return status;
}

static STATUS SetAwardInfoList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset, ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    STATUS status = MDM_STATUS_OK;
    ULONG dataset_idx = 0;
    ULONG data_entry_idx = 0;

    /* For Event Award list num_of_entry_per_dataset can be greater than 1 also but
       num_of_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_dataset; dataset_idx++)
    {
        for (data_entry_idx = 0;
            (data_entry_idx < num_entries_per_dataset && data_entry_idx < PCDB_RMD_MAX_AWARDS);
            data_entry_idx++)
        {
            /* Award string. */
            status = ENGAPICmcUtilGetCByteArrayFromSystemString(
                data_list[dataset_idx].request_data_ptr.p_awards_info[data_entry_idx],
                tertiary_data->award_info_list.awards_list[data_entry_idx], PCDB_RMD_MAX_AWARDS_LEN);
            EPGE_DBG(("SetAwardInfoList: award_information[%d][%d] = [%s]",
                dataset_idx, data_entry_idx,tertiary_data->award_info_list.awards_list[data_entry_idx]));
        }
    }
    tertiary_data->award_info_list.num_of_awards = num_entries_per_dataset;
    EPGE_DBG(("SetAwardInfoList: num_awards = [%d]",
        tertiary_data->award_info_list.num_of_awards));
    return status;
}

static STATUS SetKeywordList(_in_ API_MDM_DATA *data_list, _in_ ULONG num_dataset,
    _in_ ULONG num_entries_per_dataset, _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    STATUS status = MDM_STATUS_OK;
    ULONG dataset_idx = 0;
    ULONG data_entry_idx = 0;

    /* For Event Keywords list num_of_entry_per_dataset can be greater than 1 also but
       num_of_dataset can be 1 only. */
    for (dataset_idx = 0; dataset_idx < num_dataset; dataset_idx++)
    {
        for (data_entry_idx = 0;
            (data_entry_idx < num_entries_per_dataset && data_entry_idx < PCDB_RMD_MAX_KEY_TAGS);
            data_entry_idx++)
        {
            /* Keyword string. */
            status = ENGAPICmcUtilGetCByteArrayFromSystemString(
                data_list[dataset_idx].request_data_ptr.p_keywords[data_entry_idx],
                tertiary_data->keyword_tag_list.keyword_list[data_entry_idx], PCDB_RMD_MAX_KEY_TAG_LEN);
            EPGE_DBG(("SetKeywordList: key_word_tag[%d][%d] = [%s]",
                dataset_idx, data_entry_idx,tertiary_data->keyword_tag_list.keyword_list[data_entry_idx]));
        }
    }
    tertiary_data->keyword_tag_list.num_of_keyword = num_entries_per_dataset;
    EPGE_DBG(("SetKeywordList: num_keyword_tags = %d",
        tertiary_data->keyword_tag_list.num_of_keyword));
    return status;
}

static STATUS SetCreditList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset, ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    STATUS status = MDM_STATUS_OK;
    ULONG dataset_idx = 0;
    ULONG data_entry_idx = 0;

    for (dataset_idx = 0; (dataset_idx < num_dataset && dataset_idx < PCDB_RMD_MAX_CREDITS); dataset_idx++)
    {
        for (data_entry_idx = 0; data_entry_idx < num_entries_per_dataset; data_entry_idx++)
        {
            status |= ENGAPICmcUtilGetCByteArrayFromSystemString(
                data_list[dataset_idx].request_data_ptr.p_credit[data_entry_idx].person_title,
                tertiary_data->credit_list.credit_info[dataset_idx].person_title, PCDB_RMD_PERSON_TITLE_MAX_LEN);
            EPGE_DBG(("SetCreditList: person_title [%s]",
                tertiary_data->credit_list.credit_info[dataset_idx].person_title));

            status |= ENGAPICmcUtilGetCByteArrayFromSystemString(
                data_list[dataset_idx].request_data_ptr.p_credit[data_entry_idx].person_given_name,
                tertiary_data->credit_list.credit_info[dataset_idx].person_given_name,
                PCDB_RMD_PERSON_GIVEN_NAME_MAX_LEN);
            EPGE_DBG(("SetCreditList: person_given_name [%s]",
                tertiary_data->credit_list.credit_info[dataset_idx].person_given_name));

            status |= ENGAPICmcUtilGetCByteArrayFromSystemString(
                data_list[dataset_idx].request_data_ptr.p_credit[data_entry_idx].person_family_name,
                tertiary_data->credit_list.credit_info[dataset_idx].person_family_name,
                PCDB_RMD_PERSON_FAMILY_NAME_MAX_LEN);
            EPGE_DBG(("SetCreditList: person_family_name [%s]",
                tertiary_data->credit_list.credit_info[dataset_idx].person_family_name));

            status |= ENGAPICmcUtilGetCByteArrayFromSystemString(
                data_list[dataset_idx].request_data_ptr.p_credit[data_entry_idx].organisation,
                tertiary_data->credit_list.credit_info[dataset_idx].organisation,
                PCDB_RMD_PERSON_ORGANISATION_NAME_MAX_LEN);
            EPGE_DBG(("SetCreditList: organization [%s]",
                tertiary_data->credit_list.credit_info[dataset_idx].organisation));

            tertiary_data->credit_list.credit_info[dataset_idx].credit_type =
                data_list[dataset_idx].request_data_ptr.p_credit[data_entry_idx].classification;
            EPGE_DBG(("SetCreditList: credit_type [%d]",
                data_list[dataset_idx].request_data_ptr.p_credit[data_entry_idx].classification));
        }
    }
    tertiary_data->credit_list.num_of_credits = num_dataset;
    EPGE_DBG(("SetCreditList: Number of credits: [%d]", tertiary_data->credit_list.num_of_credits));
    return status;
}

static STATUS SetMediaInfoList(_in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset,
    _in_ ULONG num_entries_per_dataset, _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    STATUS status = MDM_STATUS_OK;
    ULONG dataset_idx = 0;
    ULONG data_entry_idx = 0;

    for (dataset_idx = 0; (dataset_idx < num_dataset && dataset_idx < EPGE_MAX_MEDIA_LIST_SIZE); dataset_idx++)
    {
        for (data_entry_idx = 0; data_entry_idx < num_entries_per_dataset; data_entry_idx++)
        {
            status = ENGAPICmcUtilGetCByteArrayFromSystemString(
                data_list[dataset_idx].request_data_ptr.p_media[data_entry_idx].uri,
                tertiary_data->media_list.media_info[dataset_idx].media_uri,
                PCDB_RMD_MEDIA_POSTER_URI_MAX_LEN);
            EPGE_DBG(("SetMediaInfoList: file_path [%s]",
                tertiary_data->media_list.media_info[dataset_idx].media_uri));

            tertiary_data->media_list.media_info[dataset_idx].media_type =
                data_list[dataset_idx].request_data_ptr.p_media[data_entry_idx].media_type;
            EPGE_DBG(("SetMediaInfoList: media_type [%d]",
                tertiary_data->media_list.media_info[dataset_idx].media_type));
        }
    }
    tertiary_data->media_list.num_medias = num_dataset;
    EPGE_DBG(("SetMediaInfoList: Number of medias: [%d]", tertiary_data->media_list.num_medias));
    return status;
}

static STATUS SetTertiaryPropertiesData(_in_ API_MDM_METADATA_PROPERTIES mdm_property,
    _in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset, ULONG num_entries_per_dataset,
    _out_ DR_TERTIARY_METADATA *tertiary_data)
{
    STATUS status = MDM_STATUS_OK;

    switch (mdm_property)
    {
    case API_MDM_METADATA_BASE_CONTENT_DATA:
            status = SetBaseContentDetails(data_list[0].request_data_ptr.p_base_content_data,
                tertiary_data);
        break;
    case API_MDM_METADATA_MARKETING_MSG:
        status = SetMarketingMessage(data_list, tertiary_data);
        break;
    case API_MDM_METADATA_AUDIO_LANG_LIST:
        status = SetAudioLangList(data_list, num_dataset, num_entries_per_dataset,
            tertiary_data);
        break;
    case API_MDM_METADATA_SUBTITLE_LANG_LIST:
        status = SetSubtitleLangList(data_list, num_dataset,num_entries_per_dataset,
            tertiary_data);
        break;
    case API_MDM_METADATA_CRITICS_REVIEW_LIST:
        status = SetCriticsList(data_list, num_dataset,num_entries_per_dataset,
            tertiary_data);
        break;
    case API_MDM_METADATA_AWARDS_LIST:
        status = SetAwardInfoList(data_list, num_dataset,num_entries_per_dataset,
            tertiary_data);
        break;
    case API_MDM_METADATA_KEYWORDS_LIST:
        status = SetKeywordList(data_list, num_dataset,num_entries_per_dataset,
            tertiary_data);
        break;
    case API_MDM_METADATA_CREDITLIST:
        status = SetCreditList(data_list, num_dataset,num_entries_per_dataset,
            tertiary_data);
        break;
    case API_MDM_METADATA_MEDIA_INFO_LIST:
        status = SetMediaInfoList(data_list, num_dataset,num_entries_per_dataset,
            tertiary_data);
        break;

    default:
        status = MDM_STATUS_NOT_OK;
        break;
    }

    return status;
}

static STATUS SetTertiaryEventProperties(_in_ DR_REQUEST *request,
    _in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    UBYTE count = 0;
    DR_DATASET_INFO *dataset_info = NULL;
    STORAGE_METADATA_CONFIGURATION configuration = {0};

    EPGE_DBG(("SetTertiaryEventProperties: DR request Type %d",request->request_type));

    CLIENT_GetMetadataStorageConfiguration((void *)&configuration);
    status = PopulateDataSetInfo(configuration.properties,
        configuration.size, &dataset_info);

    if (status == MDM_STATUS_OK)
    {
        dr_client_req_info->num_requests = 1;
        dr_client_req_info->request_info =
            (DR_MDM_REQUEST_INFO *) APIMalloc (sizeof (DR_MDM_REQUEST_INFO));

        EPGE_DBG(("SetTertiaryEventProperties: DR dr_client_req_info->request_info address 0x%x",dr_client_req_info->request_info));

        if (dr_client_req_info->request_info != NULL)
        {
            memset(dr_client_req_info->request_info, 0, sizeof(DR_MDM_REQUEST_INFO));

            dr_client_req_info->request_info[0].response_handle = API_MDM_INVALID_HANDLE;
            dr_client_req_info->request_info[0].request_handle = API_MDM_INVALID_HANDLE;
            dr_client_req_info->request_info[0].dataset_info = dataset_info;
        }
        else
        {
            status = MDM_STATUS_NOT_OK;
            /*Free already allocated memory for dataset informations to avoid memory leak.*/
            FreeDataSetInfo(dataset_info, 1);
            EPGE_DBG(("SetTertiaryEventProperties: memory allocation failed!!"));
        }
    }
    else
    {
        FreeDataSetInfo(dataset_info, 1);
    }
    EPGE_DBG(("SetTertiaryEventProperties: status %d",status));
    return status;
}
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

static STATUS SetBaseContentProperties(_in_ DR_REQUEST *request,
    _in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    DR_DATASET_INFO *dataset_info = NULL;
    API_MDM_METADATA_PROPERTIES props[] = {API_MDM_METADATA_BASE_CONTENT_DATA};

    EPGE_DBG(("SetBaseContentProperties: DR request Type %d",request->request_type));

    status = PopulateDataSetInfo(props, 1, &dataset_info);
    if (status == MDM_STATUS_OK)
    {
        dr_client_req_info->num_requests = 1;
        dr_client_req_info->request_info =
            (DR_MDM_REQUEST_INFO *) APIMalloc (sizeof (DR_MDM_REQUEST_INFO));

        EPGE_DBG(("SetBaseContentProperties: DR dr_client_req_info->request_info address 0x%x",dr_client_req_info->request_info));
        if (dr_client_req_info->request_info != NULL)
        {
            memset(dr_client_req_info->request_info, 0, sizeof(DR_MDM_REQUEST_INFO));

            dr_client_req_info->request_info[0].response_handle = API_MDM_INVALID_HANDLE;
            dr_client_req_info->request_info[0].request_handle = API_MDM_INVALID_HANDLE;
            dr_client_req_info->request_info[0].dataset_info = dataset_info;
        }
        else
        {
            status = MDM_STATUS_NOT_OK;
            /*Free already allocated memory for dataset informations to avoid memory leak.*/
            FreeDataSetInfo(dataset_info, 1);
            EPGE_DBG(("SetBaseContentProperties: memory allocation failed!!"));
        }
    }
    else
    {
        FreeDataSetInfo(dataset_info, 1);
    }
    EPGE_DBG(("SetBaseContentProperties: status %d",status));
    return status;
}

#ifdef FEATURE_GROUP_PROP_IN_HDD
static STATUS SetGroupInfoPropertiesData(_in_ API_MDM_BASE_CONTENT_DATA *mdm_base_content_data,
                                        _out_ DR_GROUP_INFO *group_info)
{
    STATUS status = MDM_STATUS_OK;
    ULONG actual_len = 0;

    group_info->group_type = mdm_base_content_data->group_type;
    if (group_info->group_type == API_MDM_CONTENT_GROUP_SERIES)
    {
            group_info->series_id= mdm_base_content_data->series_id;
    }

    EPGE_DBG(("SetGroupInfoPropertiesData::content_detail:  content_identifier [%s]",mdm_base_content_data->content_identifier));
    status = APPBASE_GetContentIDFromCU(mdm_base_content_data->content_identifier, group_info->group_id, EPGE_MAX_LOCATOR_URI_LENGTH);

    EPGE_DBG(("SetGroupInfoPropertiesData::content_detail:  content_identifier [%s]",mdm_base_content_data->parent_group_identifier));
    memcpy(group_info->parent_group_id, mdm_base_content_data->parent_group_identifier, EPGE_MAX_LOCATOR_URI_LENGTH);

    status |= GetUTF8StringWithPrefix(mdm_base_content_data->title,EPGE_MAX_EVENT_NAME_SIZE,&actual_len,group_info->group_title);
    EPGE_DBG(("SetGroupInfoPropertiesData::content_detail:  status [%d] and actual_len[%d]",status,actual_len));

    EPGE_DBG(("SetGroupInfoPropertiesData::content_detail:  group_type [%d]",group_info->group_type));
    EPGE_DBG(("SetGroupInfoPropertiesData::content_detail:  group_id [%s]",group_info->group_id));
    EPGE_DBG(("SetGroupInfoPropertiesData::content_detail:  series_id [%d]",group_info->series_id));
    return status;
}

static STATUS GetUTF8StringWithPrefix(_in_ SYSTEMSTRING_Handle handle, _in_ ULONG buffer_len,
        _out_ ULONG *actual_len, _out_ UBYTE *buffer)
{

    SYSTEM_STATUS system_status = SYSTEMSTRING_STATUS_FAILED;
    uint32_t byte_len = 0;
    UBYTE i =0;

    system_status = SYSTEMSTRING_GetByteLength(handle, SYSTEMSTRING_ENCODING_UTF8, &byte_len);
    if (system_status == SYSTEMSTRING_STATUS_OK)
    {
        buffer[0] =UTF8_PREFIX;
        buffer_len--; /* prefix length*/
        /* if the string length is more than EPGE_MAX_EVENT_NAME_SIZE, string will be truncated*/
        if ((byte_len+1) > (buffer_len))
        {
            /*1 is for the NULL character which need to be appended*/
            byte_len = buffer_len-1;
        }
        if (SYSTEMSTRING_STATUS_OK == SYSTEMSTRING_GetBytes(handle,
                                        SYSTEMSTRING_ENCODING_UTF8, byte_len, (uint32_t*)actual_len, buffer+1))
        {
            buffer[byte_len+1] = '\0';
            (*actual_len) += 1;/*1 for denoting the encoding type*/
        }
        else
        {
            buffer[0] = '\0';
            EPGE_DBG(("GetUTF8StringWithPrefix: SYSTEMSTRING_GetBytes() failed."));
        }
    }
    else
    {
        EPGE_DBG(("GetUTF8StringWithPrefix: SYSTEMSTRING_GetByteLength() failed."));
    }
    EPGE_DBG(("GetUTF8StringWithPrefix::system_status [%d]",system_status));

    return ((system_status == SYSTEMSTRING_STATUS_OK)? MDM_STATUS_OK : MDM_STATUS_NOT_OK);
}

#endif  /* FEATURE_GROUP_PROP_IN_HDD */

/*
Below function fills client requested metadata to client provided buffer. DR doesnt validate metadata
reqested from caller and should be validated at caller's end, if required.
*/
static void SetPlaybackData(_in_ API_MDM_METADATA_PROPERTIES mdm_property,
    _in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset, ULONG num_entries_per_dataset,
    _out_ DR_DATA_PLAYBACK *playback_data)
{
    STATUS status = MDM_STATUS_NOT_OK;

    switch (mdm_property)
    {
    case API_MDM_METADATA_BASE_CONTENT_DATA:
            status = SetPlaybackContentDetails(data_list[0].request_data_ptr.p_base_content_data,
                playback_data);
            EPGE_DBG(("SetPlaybackData::API_MDM_METADATA_BASE_CONTENT_DATA:return status [%d]",status));
        break;

    case API_MDM_METADATA_PDL_CONTENT_TYPE:
        playback_data->content_detail.content_type =
        (UBYTE)ENGAPIMdmUtilMapIPContentType(*((ULONG *) (data_list[0].request_data_ptr.p_extended_content_data)));

        EPGE_DBG(("SetPlaybackData::content_detail: content_type [%d]",playback_data->content_detail.content_type));
        break;

    case API_MDM_METADATA_GENRE_LIST:

        playback_data->content_detail.main_genre = (UBYTE)data_list[0].request_data_ptr.p_content_genre[0].genre;
        playback_data->content_detail.sub_genre = (UBYTE)data_list[0].request_data_ptr.p_content_genre[0].sub_genre;

        EPGE_DBG(("SetPlaybackData::content_detail: main genre [%d] and sub genre[%d]",playback_data->content_detail.main_genre,
           playback_data->content_detail.sub_genre));
        break;

#ifdef FEATURE_HEP_BILL_ON_VIEW
    case API_MDM_METADATA_IS_HEP_PURCHASED:
    case API_MDM_METADATA_REPORTED_VIEWED:
        SetViewReportData(mdm_property, data_list, num_dataset, num_entries_per_dataset, &(playback_data->content_detail.view_report));
        break;
#endif /* FEATURE_HEP_BILL_ON_VIEW */

    case API_MDM_METADATA_BOOKING_TYPE:
        playback_data->content_detail.booking_type = (ULONG)data_list[0].request_data_ptr.p_booking_details->booking_type;
        playback_data->content_detail.booking_base_type = (ULONG)data_list[0].request_data_ptr.p_booking_details->base_type;
        playback_data->content_detail.booking_source = (ULONG)data_list[0].request_data_ptr.p_booking_details->booking_source;

        EPGE_DBG(("SetPlaybackData::content_detail: Booking type [%d], Booking base type [%d] and Booking source type [%d]",
                playback_data->content_detail.booking_type,
                playback_data->content_detail.booking_base_type,
                playback_data->content_detail.booking_source
                ));
        break;

    case API_MDM_METADATA_RECORDED_DURATION:
        playback_data->content_detail.duration_real = *((ULONG *) (data_list[0].request_data_ptr.p_extended_content_data));
        break;

    case API_MDM_METADATA_CHANNEL_NUMBER:
        playback_data->content_detail.channel_number = *((ULONG *) (data_list[0].request_data_ptr.p_extended_content_data));
        break;

    default:
        break;
    }

}

#ifdef FEATURE_HEP_BILL_ON_VIEW
static void SetViewReportData(_in_ API_MDM_METADATA_PROPERTIES mdm_property,
    _in_ API_MDM_DATA *data_list,_in_ ULONG num_dataset, ULONG num_entries_per_dataset,
    _out_ DR_DATA_VIEW_REPORT *view_report_data)
{
    /* View Report info is extracted as a HEX string & then converted to a byte array.
        Hence the buffer size (for hex string) should be twice MAX_VIEW_REPORT_BUFFER_SIZE.*/
    UBYTE view_report_buffer[(2*MAX_VIEW_REPORT_BUFFER_SIZE) +1] = {0};
    SYSTEMSTRING_Handle handle = SYSTEMSTRING_NULL_HANDLE;
#ifdef HEP_VIEW_REPORT_INFO_DEBUG
    UBYTE byte_index = 0;
#endif

    switch (mdm_property)
    {
        case API_MDM_METADATA_IS_HEP_PURCHASED:
            view_report_data->is_hep = *((UBYTE *) (data_list[0].request_data_ptr.p_extended_content_data));
            break;

        case API_MDM_METADATA_REPORTED_VIEWED:
            handle = *((SYSTEMSTRING_Handle*)data_list[0].request_data_ptr.p_extended_content_data);
            /* The property is returned as a hex string which should be converted to byte array.
                        First extract the hex string from system string using ENGAPICmcUtilGetCByteArrayFromSystemString.*/
            if (OK == ENGAPICmcUtilGetCByteArrayFromSystemString(handle, view_report_buffer,
                    (2*(MAX_VIEW_REPORT_BUFFER_SIZE+1))))
            {
#ifdef HEP_VIEW_REPORT_INFO_DEBUG
                EPGE_DBG(("SetViewReportData: View Report Buffer -->"));
                for(byte_index = 0; byte_index <(2*(MAX_VIEW_REPORT_BUFFER_SIZE+1)); byte_index++)
                {
                    EPGE_DBG((" 0x%x", view_report_buffer[byte_index]));
                }
#endif /* HEP_VIEW_REPORT_INFO_DEBUG */

                /* Next, convert the hex string to a byte array. */
                CMC_UTIL_ConvertHexStringToByteArray(view_report_buffer, (2 * MAX_VIEW_REPORT_BUFFER_SIZE),
                                                (UBYTE*)&view_report_data->report, MAX_VIEW_REPORT_BUFFER_SIZE);

                EPGE_DBG(("SetViewReportData: offer_id = %d, prog_id = %d, report status = %d",
                    view_report_data->report.offer_id, view_report_data->report.prog_id,
                    view_report_data->report.report_status));
            }
            break;

        default:
            EPGE_DR_DBG((" This property [%d] is not yet handled.", mdm_property));
            break;
    }

}
#endif

static STATUS FillPropertiesToClientBuffer(_in_ API_MDM_METADATA_PROPERTIES mdm_property,
_in_ API_MDM_DATA *data_list, _in_ ULONG num_dataset, _in_ ULONG num_entries_per_dataset,
_in_ DR_REQ_TYPE request_type, _out_  DR_DATA *dr_data)
{

    STATUS status = MDM_STATUS_OK;

    switch (request_type)
    {

    case DR_REQ_TYPE_PLAYBACK_DATA:
        SetPlaybackData(mdm_property,data_list,num_dataset,num_entries_per_dataset,
                                                &dr_data->playback_data);
        break;
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    case DR_REQ_TYPE_TERTIARY_METADATA:
        SetTertiaryPropertiesData(mdm_property, data_list, num_dataset, num_entries_per_dataset,
                                        &dr_data->tertiary_data);
        break;
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
    case DR_REQ_TYPE_GROUP_INFO_DATA:
        SetGroupInfoPropertiesData(data_list[0].request_data_ptr.p_base_content_data,
                                        &dr_data->group_info);
        break;
#endif  /* FEATURE_GROUP_PROP_IN_HDD */

#ifdef FEATURE_HEP_BILL_ON_VIEW
    case DR_REQ_TYPE_VIEW_REPORT_DATA:
        SetViewReportData(mdm_property,data_list,num_dataset,num_entries_per_dataset,
                                                &dr_data->view_report_data);
        break;
#endif /* FEATURE_HEP_BILL_ON_VIEW */

    case DR_REQ_TYPE_SERIES_INFO_DATA:
        SetSeriesInfoPropertiesData(data_list[0].request_data_ptr.p_base_content_data,
                                    &dr_data->series_info);
        break;

    default:
        status = MDM_STATUS_NOT_OK;
        break;
    }

    EPGE_DBG(("FillPropertiesToClientBuffer: MDM property [%d], return status [%d]",mdm_property,status));
    return status;
}

static STATUS PopulateListProperty(_in_ API_MDM_Object_Handle object_handle,
                                        _in_ API_MDM_METADATA_PROPERTIES mdm_property,
                                        _in_ API_MDM_RETRIEVAL_TYPE retrieval_type,
                                        _in_ DR_REQ_TYPE request_type,
                                        _out_ DR_DATA *dr_data)
{
    STATUS status = MDM_STATUS_OK;
    API_MDM_DATA *data_list = NULL;
    API_MDM_Object_Handle *obj_handle_array = NULL;
    ULONG num_of_data_set = 0;
    ULONG num_of_entry_per_data_set = 0;
    BOOLEAN fetch_handle = FALSE;
    ULONG list_size = 0;

    status = ENGAPIMDMGetListSize(object_handle, mdm_property,
        retrieval_type, &list_size);

    if (list_size > 0)
    {
        ENGAPIMdmUtilGetListPropInfo(mdm_property,list_size,&num_of_data_set,
            &num_of_entry_per_data_set,&fetch_handle);

        /* Allocate memory for the data set. */
        data_list = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * num_of_data_set);

        if (data_list != NULL)
        {
            memset(data_list, 0, (sizeof(API_MDM_DATA) * num_of_data_set));
            status = ENGAPIMDMUtilGetResourceForListProp(mdm_property,num_of_data_set,
                num_of_entry_per_data_set,data_list);
        }
        else
        {
            EPGE_ERROR_DBG(("PopulateListProperty: Memory allocation failed."));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
        }

        if (status == MDM_STATUS_OK)
        {
            obj_handle_array =
                (API_MDM_Object_Handle *)
                    APIMalloc(sizeof(API_MDM_Object_Handle) * num_of_data_set);

            if (obj_handle_array != NULL)
            {
                memset(obj_handle_array, 0,
                    (sizeof(API_MDM_Object_Handle) * num_of_data_set));

                /* For the below property types MDM will return the list of SYSTEMSTRING's
                   Hence data set handles retrieval is not required for these property types,
                   for all other MDM returns structure instances, hence ENGAPIMDMGetDataSetHandles()
                   is required to get the structure handles. */
                if (fetch_handle == FALSE)
                {
                    obj_handle_array[0] = object_handle;
                    status = MDM_STATUS_OK;
                }
                else
                {
                    /* Get the dataset handles. */
                    status =
                        ENGAPIMDMGetDataSetHandles(object_handle,num_of_data_set,
                        mdm_property,retrieval_type,0,obj_handle_array);
                }
            }
            else
            {
                status = MDM_STATUS_MEMORY_UNAVAILABLE;
            }

            if (status == MDM_STATUS_OK)
            {
                /* Pass the data_list to MDM for it to get filled. */
                status = ENGAPIMDMRetrieveMetadata(obj_handle_array,
                    0/*start index*/, list_size, data_list);

                if (status == MDM_STATUS_OK)
                {
                    status = FillPropertiesToClientBuffer(mdm_property,data_list,
                        num_of_data_set,num_of_entry_per_data_set,request_type,dr_data);
                }
            }
            else
            {
                EPGE_ERROR_DBG(("PopulateListProperty: ENGAPIMDMGetDataSetHandles"
                    " failed."));
            }

            /* Free the memory allocated. */
            APIFree(obj_handle_array);
            obj_handle_array = NULL;
        }

        /* Free up the resources allocated. */
        ENGAPIMdmUtilFreeMetadataResource(data_list, num_of_data_set, num_of_entry_per_data_set,
            mdm_property);

        if (data_list != NULL)
        {
            APIFree(data_list);
            data_list = NULL;
        }

    }

    EPGE_DBG(("PopulateListProperty: returned status: [%d]", status));
    return status;
}

static STATUS PopulateProperty(_in_ API_MDM_Object_Handle object_handle,
                                    _in_ API_MDM_METADATA_PROPERTIES mdm_property,
                                    _in_ API_MDM_RETRIEVAL_TYPE retrieval_type,
                                    _in_ DR_REQ_TYPE request_type,
                                    _out_ DR_DATA *dr_data)
{
    STATUS status = MDM_STATUS_OK;
    API_MDM_DATA request_data = {0, };
    API_MDM_Object_Handle obj_handle = API_MDM_INVALID_HANDLE;

    status = ENGAPIMdmUtilAllocateMetadataResource(mdm_property, &request_data);

    /* Fetch the object handle, if property passed is Content DRM
       Flags or Offer DRM Flags. */
    if (status == MDM_STATUS_OK)
    {
        if ((mdm_property == API_MDM_METADATA_OFFER_DRM_FLAGS) ||
            (mdm_property == API_MDM_METADATA_DRM_FLAGS))
        {
            /* Fetch the object handle. */
            status = ENGAPIMDMGetDataSetHandles(object_handle,
                                                1 /* Size. */,
                                                mdm_property,
                                                retrieval_type,
                                                0/* start_index */,
                                                &obj_handle);

            EPGE_DBG(("PopulateProperty: obj_handle: [%x]",
                 obj_handle));
        }
        else
        {
            obj_handle = object_handle;
        }
    }

    if (status == MDM_STATUS_OK)
    {
        status = ENGAPIMDMRetrieveMetadata(&obj_handle,
            0 /* start_index */, 1 /* No of data. */, &request_data);

        /* Fill Client buffer. */
        if (status == MDM_STATUS_OK)
        {
            /*Since these properties are not list properties so num_dataset = 1 and num_entries_per_dataset =1 */
            status = FillPropertiesToClientBuffer(mdm_property,&request_data,1,1,
                                                            request_type,dr_data);
        }
    }
        /* Free the memory allocated. */
        ENGAPIMdmUtilFreeMetadataResource(&request_data, 1, 1, mdm_property);

    EPGE_DBG(("PopulateProperty: returned status: [%d]", status));
    return status;

}

static STATUS RetrieveProperties(_in_ DR_MDM_REQUEST_INFO *dr_req_info,
                                     _in_ API_MDM_Object_Handle obj_handle,
                                     _in_ DR_REQ_TYPE request_type,
                                     _out_ DR_DATA *dr_data)
{
    STATUS status = MDM_STATUS_NOT_OK;
    USHORT property_index = 0;
    API_MDM_METADATA_PROPERTIES mdm_property = API_MDM_METADATA_UNDEF;

    /*Retrieve all properties one by one and fill the client data based on property retrieved*/
    for ( ; property_index < dr_req_info->dataset_info->num_properties; property_index++)
    {
        mdm_property = dr_req_info->dataset_info->properties[property_index];

        EPGE_DBG(("RetrieveProperties: is_list_property [%d], property_type =%d",
            ENGAPIMdmUtilIsListProperty(mdm_property),mdm_property));

        if (ENGAPIMdmUtilIsListProperty(mdm_property) == TRUE)
        {
            status = PopulateListProperty(obj_handle,mdm_property,
                    dr_req_info->retrieval_type,request_type,dr_data);
        }
        else
        {
            status = PopulateProperty(obj_handle,mdm_property,
                        dr_req_info->retrieval_type,request_type,dr_data);
        }
        if (status != MDM_STATUS_OK)
        {
            EPGE_ERROR_DBG(("RetrieveProperties: mdm_property: [%x] ERROR!!", mdm_property));
            status = MDM_STATUS_OK;
        }
    }

    EPGE_DBG(("RetrieveProperties return status = %d",status));
    return status;
}

static STATUS SetPlaybackDeliveryParams(_in_ API_MDM_DATA *data_list, _in_ ULONG num_dataset,
                         _in_ LOCATOR *loc, _out_ DR_DATA_PLAYBACK *playback_data)
{
    STATUS status = MDM_STATUS_OK;
    API_MDM_CONTENT_DELIVERY_TYPE delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_UNDEF;
    UBYTE count = 0;
    BOOLEAN found = FALSE;
#ifdef FEATURE_DRM_ABR_VOD
    USHORT temp = 0;
#endif /* FEATURE_DRM_ABR_VOD */

    EPGE_DBG(("SetPlaybackDeliveryParams: Cached locator origin type [%d]",loc->origin_type));

    /* In case of multilple instances of delivery params are present, then fill client specific delivery
         params based on input locator set as filter param during the creation of DR request.*/
    for ( ; count < num_dataset; count++)
    {
        delivery_type = data_list[count].request_data_ptr.p_content_instance->deliverytype;

        EPGE_DBG(("SetPlaybackDeliveryParams: delivery type [%d]",delivery_type));

        if ((((delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_NDSABR) || (delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_HLSABR)) &&
            (loc->origin_type == ORIGIN_TYPE_REMOTE_NETWORK)) ||
            ((delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_HOME_NETWORK) &&
            (loc->origin_type == ORIGIN_TYPE_HOME_NETWORK))
#ifdef FEATURE_MS_SMOOTH_STREAMING
            ||((delivery_type == API_MDM_CONTENT_DELIVERY_TYPE_SMOOTHABR) &&
            (loc->origin_type == ORIGIN_TYPE_REMOTE_NETWORK))
#endif /* FEATURE_MS_SMOOTH_STREAMING */
            )
            {
                playback_data->delivery_detail[0].delivery_type = delivery_type;
                status = ENGAPICmcUtilGetCByteArrayFromSystemString(data_list[count].request_data_ptr.p_content_instance->uri,
                                playback_data->delivery_detail[0].pb_uri, MAX_EVENT_FILE_NAME);

                if (loc->origin_type == ORIGIN_TYPE_HOME_NETWORK)
                {
                    status = ENGAPICmcUtilGetCByteArrayFromSystemString(data_list[count].request_data_ptr.p_content_instance->physical_content_id,
                                    playback_data->delivery_detail[0].physical_content_id, MAX_PHYSICAL_CONTENT_ID_LEN);
                }

#ifdef FEATURE_DRM_ABR_VOD
                EPGE_DBG(("ENGAPICmcUtilGetCByteArrayFromSystemString URI conversion stat = 0X%x, drm_free = %d"
                                    ,status, data_list[count].request_data_ptr.p_content_instance->drm_free));

                if(!data_list[count].request_data_ptr.p_content_instance->drm_free)
                {
                        status = ENGAPICmcUtilGetCByteArrayFromSystemString(data_list[count].request_data_ptr.p_content_instance->drm_token,
                        playback_data->delivery_detail[0].drm_token, CASM_MAX_PURCHASE_BUNDLE_SIZE);

                        EPGE_DBG(("ENGAPICmcUtilGetCByteArrayFromSystemString FECM conversion stat = 0X%x",status));

                        status = ENGAPICmcUtilGetCByteArrayFromSystemString(data_list[count].request_data_ptr.p_content_instance->physical_content_id,
                        playback_data->delivery_detail[0].physical_content_id, MAX_PHYSICAL_CONTENT_ID_LEN);

                        EPGE_DBG(("ENGAPICmcUtilGetCByteArrayFromSystemString URI conversion stat = 0X%x",status));
#ifdef ABR_DRM_VOD_DEBUG
                        for(temp = 0; temp < MAX_PHYSICAL_CONTENT_ID_LEN; temp++)
                            EPGE_DBG(("HFECM [%d] = 0X%x\n",temp , playback_data->delivery_detail[0].physical_content_id[temp]));
                        for(temp = 0; temp < CASM_MAX_PURCHASE_BUNDLE_SIZE; temp++)
                            EPGE_DBG((" ASSET ID[%d] = 0X%x\n",temp , playback_data->delivery_detail[0].drm_token[temp]));
#endif /* ABR_DRM_VOD_DEBUG */
                }
#endif /* FEATURE_DRM_ABR_VOD */

                EPGE_DBG(("SetPlaybackDeliveryParams::URI [%s] delivery type [%d]",
                    playback_data->delivery_detail[0].pb_uri,playback_data->delivery_detail[0].delivery_type));

                found = TRUE;
                break;
            }
    }

    if (!found)
    {
        status = MDM_STATUS_NOT_OK;
        EPGE_ERROR_DBG(("SetPlaybackDeliveryParams::Delivery param not found!!!"));
    }

    EPGE_DBG(("SetPlaybackDeliveryParams: return status [%d]",status));
    return status;
}

static STATUS RetrieveDeliveryInstanceProperties(_in_ DR_MDM_REQUEST_INFO *dr_req_info,
    _in_ API_MDM_Object_Handle *obj_handle_array,_in_ USHORT list_size,
    _in_ LOCATOR *loc, _in_ DR_REQ_TYPE request_type, _out_ DR_DATA *dr_data)

{
    STATUS status = MDM_STATUS_OK;
    USHORT count = 0;
    API_MDM_DATA *data_list = NULL;

    /* Allocate memory for the data set. */
    data_list = (API_MDM_DATA *)APIMalloc(sizeof(API_MDM_DATA) * list_size);

    if (data_list != NULL)
    {
        memset(data_list, 0, (sizeof(API_MDM_DATA) * list_size));

        /* Allocate memory for corresponding data objects also. */
        for (count = 0; count < list_size; count++)
        {
            data_list[count].metadata_property_type = API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY;
            data_list[count].request_data_ptr.p_content_instance =
                (API_MDM_CONTENT_INSTANCE_DELIVERY *)APIMalloc(sizeof(API_MDM_CONTENT_INSTANCE_DELIVERY));

            if (data_list[count].request_data_ptr.p_content_instance != NULL)
            {
                memset(data_list[count].request_data_ptr.p_content_instance, 0,
                    sizeof(API_MDM_CONTENT_INSTANCE_DELIVERY));
            }
            else
            {
                status = MDM_STATUS_MEMORY_UNAVAILABLE;
                break;
            }
        }

        if (status == MDM_STATUS_OK)
        {
            /*Retrieve metadata list of delivery objects*/
            status = ENGAPIMDMRetrieveMetadata(obj_handle_array,
                0/*start index*/, list_size, data_list);
        }

        if (status == MDM_STATUS_OK)
        {
            if (request_type == DR_REQ_TYPE_PLAYBACK_DATA)
            {
                SetPlaybackDeliveryParams(data_list,list_size,loc,&dr_data->playback_data);
            }
            else
            {
                status = FillPropertiesToClientBuffer(API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY,data_list,
                list_size,1,request_type,dr_data);
            }
        }

        /* Free allocated memory*/
        ENGAPIMdmUtilFreeMetadataResource(data_list,list_size,1, API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY);
        APIFree(data_list);
        data_list = NULL;
     }
     else
     {

        status = MDM_STATUS_MEMORY_UNAVAILABLE;
     }

    EPGE_DBG(("RetrieveDeliveryInstanceProperties return status = %d",status));
    return status;
}

/* Retrieves all properties from MDM and fill caller specific data to dr_data buffer */
static STATUS RetrieveMetadataForAllResponses(_in_ DR_CLIENT_REQ_INFO *client_req_info,
                                                        _out_ DR_DATA *dr_data)
{
    STATUS status = MDM_STATUS_NOT_OK;
    UBYTE response_index = 0;
    ULONG list_size = 0;
    DR_MDM_REQUEST_INFO *dr_req_info = NULL;
    API_MDM_Object_Handle *obj_handle_array = NULL;
    API_MDM_Object_Handle obj_handle = API_MDM_INVALID_HANDLE;

    for (; response_index < client_req_info->num_responses; response_index++)
    {
        dr_req_info = &client_req_info->request_info[response_index];

#if (defined _DEBUG  || defined WIN32)
        PrintDRClientRequestInfo(dr_req_info);
#endif

        /*
            Get the list size metadata to be retrieved. List size  > 1 means , there are multiple instances
            present for given retreival type. i.e API_MDM_RETRIEVAL_TYPE_CONTENT_DELIVERY,
            API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER_LIST, API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY
            will have size more than 1.
            Note: Since API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER_LIST and
            API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY retrieval types are mostly relevant for
            application use cases so not handled here. Need to be add in future, if any use case arrives
            for internal module.
        */
        status = ENGAPIMDMGetListSize(dr_req_info->response_handle,
            ENGAPIMdmUtilGetBasePropertyType(dr_req_info->retrieval_type),dr_req_info->retrieval_type,&list_size);

        EPGE_DBG(("RetrieveMetadataForAllResponses : list size [%lu]",list_size));

        if ((status == MDM_STATUS_OK ) && (list_size > 0))
        {
            if (list_size == 1)
            {
                obj_handle_array = &obj_handle;
            }
            else
            {
                obj_handle_array = (API_MDM_Object_Handle *)APIMalloc(sizeof(API_MDM_Object_Handle) * list_size);
            }

            if (obj_handle_array != NULL)
            {
                memset(obj_handle_array, 0, (sizeof(API_MDM_Object_Handle) * list_size));
                status = ENGAPIMDMGetDataSetHandles(dr_req_info->response_handle,list_size,
                            ENGAPIMdmUtilGetBasePropertyType(dr_req_info->retrieval_type),dr_req_info->retrieval_type,
                            0/* start_index */, obj_handle_array);
                if (status == MDM_STATUS_OK)
                {
                    switch (dr_req_info->retrieval_type)
                    {
                    case API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL:
                    case API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER:
                    case API_MDM_RETRIEVAL_TYPE_CATALOGUE_ID:
                        status = RetrieveProperties(dr_req_info, *obj_handle_array,
                                client_req_info->request_type,dr_data);
                        break;

                    case API_MDM_RETRIEVAL_TYPE_CONTENT_DELIVERY:
                        status = RetrieveDeliveryInstanceProperties(dr_req_info,
                            obj_handle_array,list_size,&client_req_info->locator,
                            client_req_info->request_type,dr_data);
                        break;
                    default:
                        status = MDM_STATUS_NOT_OK;
                        break;
                    }
                }

                if (list_size != 1)
                {
                    /* Free the memory allocated. */
                    APIFree(obj_handle_array);
                    obj_handle_array = NULL;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("RetrieveMetadataForAllResponses: Malloc failed"));
                status = MDM_STATUS_MEMORY_UNAVAILABLE;
            }
        }
        if (status != MDM_STATUS_OK)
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
        MEM_FREE(&dataset_list[count]->properties);
        MEM_FREE(&dataset_list[count]);
    }
}

static STATUS SetPlaybackDatasetProperties(DR_REQUEST *request,_in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    UBYTE req_count = 0;
    UBYTE count = 0;
    API_MDM_METADATA_PROPERTIES content_detail_prop[] = PB_CONTENT_DETAILS;
    API_MDM_METADATA_PROPERTIES content_delivery_prop[] = PB_DELIVERY_DETAILS;
    DR_DATASET_INFO *dataset_info[MAX_DATASET_INFO_COUNT] = {0};

    /* Set common MDM requests*/
     status = PopulateDataSetInfo(content_delivery_prop,
        ARR_ELEMENTS(content_delivery_prop), &dataset_info[req_count]);

    if (status == MDM_STATUS_OK)
    {
        req_count++;

        /* Set additional property array based on DR_SUB_REQ_TYPE
                 DR_SUB_REQ_TYPE_MRDVR_PB_DATA : requires content details and delivery details both.
                 DR_SUB_REQ_TYPE_ABR_PB_DATA : requires delivery details only.*/
        switch (request->sub_req_type)
        {
        case DR_SUB_REQ_TYPE_MRDVR_PB_DATA:
            status = PopulateDataSetInfo(content_detail_prop,
                ARR_ELEMENTS(content_detail_prop), &dataset_info[req_count]);

            if (status == MDM_STATUS_OK)
            {
                req_count++;
            }
            break;
        case DR_SUB_REQ_TYPE_ABR_PB_DATA:
            /*As of now only delivery details are required for ABR VOD playback*/
            break;
        default:
            status = MDM_STATUS_NOT_OK;
            break;
        }
    }

    if (status == MDM_STATUS_OK)
    {
        dr_client_req_info->num_requests = req_count;
        dr_client_req_info->request_info = (DR_MDM_REQUEST_INFO *) APIMalloc (sizeof (DR_MDM_REQUEST_INFO)*req_count);
        if (dr_client_req_info->request_info != NULL)
        {
            memset(dr_client_req_info->request_info,0,sizeof (DR_MDM_REQUEST_INFO)*req_count);
            for (count = 0; count < req_count; count++)
            {
                dr_client_req_info->request_info[count].response_handle = API_MDM_INVALID_HANDLE;
                dr_client_req_info->request_info[count].request_handle = API_MDM_INVALID_HANDLE;
                dr_client_req_info->request_info[count].dataset_info = dataset_info[count];
            }
        }
        else
        {
            status = MDM_STATUS_NOT_OK;
            /*Free already allocated memory for dataset informations to avoid memory leak.*/
            FreeDataSetInfo(dataset_info,req_count);
            EPGE_ERROR_DBG(("SetPlaybackDatasetProperties: memory allocation failed!!"));
        }
    }
    else
    {
        FreeDataSetInfo(dataset_info,req_count);
    }

    return status;
}

#ifdef FEATURE_HEP_BILL_ON_VIEW
static STATUS SetBillingDatasetProperties(DR_REQUEST *request,
    _in_out_ DR_CLIENT_REQ_INFO * dr_client_req_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    API_MDM_METADATA_PROPERTIES content_billing_prop[] = PB_BILLING_DETAILS;
    DR_DATASET_INFO *dataset_info = NULL;

    /* Set common MDM requests*/
     status = PopulateDataSetInfo(content_billing_prop,
        ARR_ELEMENTS(content_billing_prop), &dataset_info);

    if (status == MDM_STATUS_OK)
    {
        dr_client_req_info->num_requests = 1;
        dr_client_req_info->request_info = (DR_MDM_REQUEST_INFO *) APIMalloc (sizeof (DR_MDM_REQUEST_INFO));

        if (dr_client_req_info->request_info != NULL)
        {
            memset(dr_client_req_info->request_info, 0, sizeof(DR_MDM_REQUEST_INFO));

            dr_client_req_info->request_info[0].response_handle = API_MDM_INVALID_HANDLE;
            dr_client_req_info->request_info[0].request_handle = API_MDM_INVALID_HANDLE;
            dr_client_req_info->request_info[0].dataset_info = dataset_info;

        }
        else
        {
            status = MDM_STATUS_NOT_OK;
            /*Free already allocated memory for dataset informations to avoid memory leak.*/
            FreeDataSetInfo(&dataset_info, dr_client_req_info->num_requests);
            EPGE_ERROR_DBG(("SetBillingDatasetProperties: memory allocation failed!!"));
        }
    }

    EPGE_DBG(("SetBillingDatasetProperties return status = %d",status));
    return status;
}
#endif /* FEATURE_HEP_BILL_ON_VIEW */

/*
Below functions intended to build dataset informations based on DR_REQ_TYPE.
1. It identifies how many dataset (DR_DATASET_INFO) to be created based on DR_REQ_TYPE.
2. Assign property array (MDM properties to be fetched) to repective DR_DATASET_INFO.
3. It also fills information that how many MDM requests to be made against client given DR_REQ_TYPE.

Note: Any newly added DR_REQ_TYPE, should be added here and addition of respective properties should be
        implemented correspondingly.
*/
static STATUS SetClientDatasetInfo(_in_ DR_REQUEST *request,
                                        _out_ DR_CLIENT_REQ_INFO * dr_client_req_info)
{
    STATUS status = MDM_STATUS_OK;

    EPGE_DBG(("DATARETRIEVER_RequestData: DR request Type %d",request->request_type));

    switch (request->request_type)
    {
    case DR_REQ_TYPE_PLAYBACK_DATA:
        status = SetPlaybackDatasetProperties(request,dr_client_req_info);
        break;
#ifdef  FEATURE_RICH_METADATA_STORAGE_IN_DISK
    case DR_REQ_TYPE_TERTIARY_METADATA:
        status = SetTertiaryEventProperties(request, dr_client_req_info);
        break;
#endif  /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
    case DR_REQ_TYPE_GROUP_INFO_DATA:
#endif  /* FEATURE_GROUP_PROP_IN_HDD */
    case DR_REQ_TYPE_SERIES_INFO_DATA:
        status = SetBaseContentProperties(request, dr_client_req_info);
        break;

#ifdef FEATURE_HEP_BILL_ON_VIEW
    case DR_REQ_TYPE_VIEW_REPORT_DATA:
        status = SetBillingDatasetProperties(request, dr_client_req_info);
        break;
#endif /* FEATURE_HEP_BILL_ON_VIEW */

    default:
        status = MDM_STATUS_NOT_OK;
        EPGE_ERROR_DBG(("SetClientDatasetInfo::Invalid DR request type!!!"));
        break;
    }

    if (status == MDM_STATUS_OK)
    {
        dr_client_req_info->request_type = request->request_type;
    }

    return status;
}

static STATUS CreateMetadataSetHandles(_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    UBYTE count = 0;
    DR_DATASET_INFO *dataset_info = NULL;

    for (;count < dr_client_req_info->num_requests; count++)
    {
        /*Fill MDM retrieval_type based on property set.First property of a set is being used to fetch
                retrieval type.*/
        dataset_info = dr_client_req_info->request_info[count].dataset_info;

        dr_client_req_info->request_info[count].retrieval_type =
        ENGAPIMdmUtilMapPropertyTypeToReqType(dataset_info->properties[0]);

        EPGE_DBG(("CreateMetadataSetHandles: retrieval type %d",
                        dr_client_req_info->request_info[count].retrieval_type));

        if ((dataset_info != NULL) && (dataset_info->handle == API_MDM_INVALID_HANDLE))
        {

#if (defined _DEBUG  || defined WIN32)
            PrintDatasetProperties(dataset_info->properties,dataset_info->num_properties);
#endif

            /* String array property set is not supported as of now.*/
            status = ENGAPIMDMCreateMetadataSet(dataset_info->properties,
                                    dataset_info->num_properties, NULL,0,&dataset_info->handle);

            if (status != MDM_STATUS_OK)
            {
                EPGE_ERROR_DBG(("CreateMetadataSetHandles: FAILED!!!"));
                break;
            }
        }
    }

    EPGE_DBG(("CreateMetadataSetHandles return status %d",status));
    return status;
}

static STATUS CreateAndConfigureMetadataRequests(_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    UBYTE count = 0;
    API_MDM_Request_Handle *request_handle = NULL;

    for (;count < dr_client_req_info->num_requests;count++)
    {
        /*1. Create all request handles, required for requested DR client*/
        request_handle = &dr_client_req_info->request_info[count].request_handle;

        status = ENGAPIMDMCreateRequest(request_handle);

        if (status == MDM_STATUS_OK)
        {
            /*2. Now configure the request handles*/
            status = ENGAPIMDMConfigureRequest(MDM_MODULE_TAG_DATARETRIEVER,*request_handle,
                dr_client_req_info->request_info[count].retrieval_type,
                dr_client_req_info->request_info[count].dataset_info->handle);

            if (status != MDM_STATUS_OK)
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

static STATUS SendRequests(_in_ DR_REQUEST *request,_in_out_ DR_CLIENT_REQ_INFO *dr_client_req_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    REQUEST_INFO request_info = {0};
    UBYTE filter_count = 0;
    UBYTE request_count = 0;
    UBYTE filter_param[MAX_REGION_ID_LEN] = {0};
    API_MDM_FILTER_TYPE mdm_filter_type = API_MDM_FILTER_TYPE_UNDEF;

    if (request->filter_array == NULL)
    {
        EPGE_ERROR_DBG(("SendRequests: Invalid DR request!!!"));
        return status;
    }

    /* Create memory for filter params.*/
    request_info.filter_params =
                (API_MDM_FILTER_CONFIG_PARAMS *)
                    APIMalloc(sizeof(API_MDM_FILTER_CONFIG_PARAMS) * request->num_filters);

    if (request_info.filter_params != NULL)
    {
        memset(request_info.filter_params, 0,
               (sizeof(API_MDM_FILTER_CONFIG_PARAMS) * request->num_filters));

        request_info.num_of_filters = request->num_filters;

        for (; filter_count < request_info.num_of_filters; filter_count++)
        {
            mdm_filter_type = GetMDMFilterType(request->filter_array[filter_count].filter_type);
            /* fill filter type to */
            request_info.filter_params[filter_count].filter_type = mdm_filter_type;
            /* In case of API_MDM_FILTER_TYPE_LOCATOR filter type, content identifier is used to se the filter
                        param.*/
            if (mdm_filter_type == API_MDM_FILTER_TYPE_LOCATOR)
            {
                /*caching Locator info for fetching the metadata properties*/
                memcpy(&dr_client_req_info->locator,
                  (LOCATOR *)request->filter_array[filter_count].filter_data,sizeof(LOCATOR));

                EPGE_DBG(("SendRequests:: locator origin type [%d]",
                                        dr_client_req_info->locator.origin_type));
                EPGE_DBG(("SendRequests:: locator content_identifier [%s]",
                                        dr_client_req_info->locator.content_identifier));

                request_info.filter_params[filter_count].filter_type = API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER;
                status = ENGAPIMdmUtilSetFilterData(dr_client_req_info->locator.content_identifier,
                                    &request_info.filter_params[filter_count]);
            }
            else if((mdm_filter_type == API_MDM_FILTER_TYPE_REGION_ID) || (mdm_filter_type == API_MDM_FILTER_TYPE_CATALOGUE_ID))
            {
                sprintf((char*)filter_param, "%d", (*(int *)request->filter_array[filter_count].filter_data));
                EPGE_DBG(("%s: %s", (((mdm_filter_type == API_MDM_FILTER_TYPE_REGION_ID) ? "Region ID" : "Catalog ID")), filter_param));
                status = ENGAPIMdmUtilSetFilterData((void *)filter_param,
                                    &request_info.filter_params[filter_count]);
            }
            else if (mdm_filter_type == API_MDM_FILTER_TYPE_LANGUAGE)
            {
                strncpy((char *)filter_param,(char*)request->filter_array[filter_count].filter_data,LANG_CODE_STR_LEN);
                filter_param[LANG_CODE_STR_LEN] ='\0';
                EPGE_DBG(("lang:%s\n",filter_param));
                status = ENGAPIMdmUtilSetFilterData((void *)filter_param,
                                    &request_info.filter_params[filter_count]);
            }
            else
            {
                status = ENGAPIMdmUtilSetFilterData(request->filter_array[filter_count].filter_data,
                                    &request_info.filter_params[filter_count]);
            }

            if (status != MDM_STATUS_OK)
            {
                break;
            }
        }

        if (status == MDM_STATUS_OK)
        {
            /* Perform request for all cached request handles with filter data*/
            for (; request_count < dr_client_req_info->num_requests; request_count++)
            {
                status = ENGAPIMDMPerformRequest(&request_info,
                dr_client_req_info->request_info[request_count].request_handle);

                if (status != MDM_STATUS_OK)
                {
                    break;
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("SendRequests: Adding DR information to list failed!!!"));
            status = MDM_STATUS_NOT_OK;
        }

        /* Release the memory allocated for the filters, once set with the
                   MDM/CMDC. */
        ENGAPIMdmUtilFreeFilterParams(&request_info);

        /* Release the memory allocated for Filter params. */
        APIFree(request_info.filter_params);
        request_info.filter_params = NULL;

    }
    else
    {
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
static STATUS AddToDRClientList(_in_ DR_CLIENT_REQ_INFO *dr_client_req_info)
{
    STATUS status = MDM_STATUS_OK;
    DR_CLIENT_REQ_INFO_NODE *client_list_entry = NULL;

    if (dr_client_req_info != NULL)
    {
        client_list_entry = (DR_CLIENT_REQ_INFO_NODE *)APIMalloc(sizeof(DR_CLIENT_REQ_INFO_NODE));

        if (client_list_entry != NULL)
        {
            memcpy(&client_list_entry->client_req_info,dr_client_req_info,sizeof(DR_CLIENT_REQ_INFO));

            client_list_entry->next = f_dr_client_list_head;
            f_dr_client_list_head = client_list_entry;
        }
        else
        {
            EPGE_ERROR_DBG(("AddToMdmClientList: Failed Memory allocation"));
            status = MDM_STATUS_MEMORY_UNAVAILABLE;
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

            APIFree(list_entry);
            list_entry = NULL;
            break;  /* from while */
        }

        prev_list_entry = list_entry;
        list_entry = list_entry->next;
    }

}

static BOOLEAN RetrieveClientRequestInfo(_in_ ULONG request_handle,
    _out_ DR_CLIENT_REQ_INFO **client_req_info,_out_ DR_MDM_REQUEST_INFO **mdm_req_info)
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
                *mdm_req_info = &list_entry->client_req_info.request_info[request_num_index];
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
    *dr_request_id = --f_dr_request_id;
}

 static API_MDM_FILTER_TYPE GetMDMFilterType(_in_ DR_FILTER_TYPE dr_filter_type)
{
    API_MDM_FILTER_TYPE mdm_filter_type = API_MDM_FILTER_TYPE_UNDEF;

    switch (dr_filter_type)
   {
    case DR_FILTER_TYPE_LOCATOR:
        mdm_filter_type = API_MDM_FILTER_TYPE_LOCATOR;
        break;

    case DR_FILTER_TYPE_OFFER_ID:
        mdm_filter_type = API_MDM_FILTER_TYPE_OFFER_ID;
        break;

    case DR_FILTER_TYPE_REGION_ID:
        mdm_filter_type = API_MDM_FILTER_TYPE_REGION_ID;
        break;
    case DR_FILTER_TYPE_CATALOG_ID:
        mdm_filter_type = API_MDM_FILTER_TYPE_CATALOGUE_ID;
        break;
    case DR_FILTER_TYPE_LANGUAGE:
       mdm_filter_type = API_MDM_FILTER_TYPE_LANGUAGE;
        break;
    default:
        break;
   }

    return mdm_filter_type;
}

static STATUS PopulateDataSetInfo(_in_ API_MDM_METADATA_PROPERTIES *props,
    _in_ UBYTE size, _out_ DR_DATASET_INFO **dr_dataset_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    DR_DATASET_INFO *dataset_info = NULL;
    API_MDM_METADATA_PROPERTIES *properties = NULL;

    dataset_info = (DR_DATASET_INFO *) APIMalloc(sizeof(DR_DATASET_INFO));

    if (dataset_info != NULL)
    {
        properties = (API_MDM_METADATA_PROPERTIES*) APIMalloc(sizeof(API_MDM_METADATA_PROPERTIES) * size);

        if (properties != NULL)
        {
            memcpy(properties, props, sizeof(API_MDM_METADATA_PROPERTIES) * size);
            dataset_info->handle = API_MDM_INVALID_HANDLE;
            dataset_info->properties = properties;
            dataset_info->num_properties = size;
            *dr_dataset_info = dataset_info;
            status = MDM_STATUS_OK;
        }
        else
        {
            APIFree(dataset_info);
        }
    }

    return status;
}

static STATUS DestroyDRAllocatedResources(_in_ DR_CLIENT_REQ_INFO *client_req_info)
{
    STATUS status = MDM_STATUS_NOT_OK;
    UBYTE request_count = 0;
    API_MDM_Request_Handle request_handle = API_MDM_INVALID_HANDLE;
    API_MDM_Response_Handle response_handle = API_MDM_INVALID_HANDLE;
    DR_DATASET_INFO *dataset_info = NULL;

    if (client_req_info->request_info != NULL)
    {
        for (;request_count < client_req_info->num_requests; request_count++)
        {
            /*Destroying all the responses associated with DR request Id */
            response_handle = client_req_info->request_info[request_count].response_handle;
            if (response_handle != API_MDM_INVALID_HANDLE)
            {
                status = ENGAPIMDMDestroyResponse(response_handle);
            }

            /*Destroying all the requests associated with DR request Id */
            request_handle = client_req_info->request_info[request_count].request_handle;
            if (request_handle != API_MDM_INVALID_HANDLE)
            {
                status = ENGAPIMDMDestroyRequest(request_handle);
            }

            /*Destroy dataset handles associated with DR request*/
            dataset_info = client_req_info->request_info[request_count].dataset_info;
            if (dataset_info != NULL)
            {
                if (dataset_info->handle != API_MDM_INVALID_HANDLE)
                {
                    status = ENGAPIMDMDestroyMetaDataSet(dataset_info->handle);
                }

                /* Free memory allocated for dataset properties and dataset_info */
                if (dataset_info->properties != NULL)
                {
                    APIFree(dataset_info->properties);
                    dataset_info->properties = NULL;
                }
                APIFree(dataset_info);
                dataset_info = NULL;
            }
        }

        /* Free memory allocated for request informations*/
        APIFree(client_req_info->request_info);
        client_req_info->request_info = NULL;
    }

    return status;
}

static STATUS SetSeriesInfoPropertiesData(_in_ API_MDM_BASE_CONTENT_DATA    *mdm_base_content_data,
                                          _out_ DR_SERIES_INFO              *series_info)
{
    series_info->series_id = mdm_base_content_data->series_id;
    series_info->signup_id = mdm_base_content_data->signup_id;

    EPGE_DBG(("SetSeriesInfoPropertiesData:: series_id[%d] signup_id[%d]",
                series_info->series_id, series_info->signup_id));
    return OK;
}

/*******************************DEBUG Functions*********************************/
#if (defined _DEBUG  || defined WIN32)
static void PrintDatasetProperties(_in_ API_MDM_METADATA_PROPERTIES *properties,
    _in_ USHORT num_properties)
{
    USHORT count = 0;

    for (;count < num_properties;count++)
    {
        EPGE_DBG(("Dataset Properties[%d]= %d",count,properties[count]));
    }
}

static void PrintDRClientRequestInfo(_in_ DR_MDM_REQUEST_INFO *dr_req_info)
{
    EPGE_DBG(("!!!DR Client Request Information!!!"));
    EPGE_DBG(("Request Handle [%x]",dr_req_info->request_handle));
    EPGE_DBG(("Request status %d",dr_req_info->response_status));
    EPGE_DBG(("Response handle [%x]",dr_req_info->response_handle));
    EPGE_DBG(("Retrieval Type [%d]",dr_req_info->retrieval_type));
}
#endif  /*(defined _DEBUG  || defined WIN32) */

#endif /*#FEATURE_DATA_RETRIEVER*/

