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
 *  Project Name             : AppEngine
 *  Task/Module Name     : Data Retriever
 *  File Name                  : dataretriever.h
 *  Author                      : Kartikay Singh
 *  Originated                 : 03-12-2012
 *
 *  Description                : AppEngine header file for Data Retriever module.
 *                                   Data Retriever module provides interfaces to internal
 *                                   modules of AppEngine to fetch metadata they require.
 **********************************************************************/

#ifndef _DATARETRIEVER_H_
#define _DATARETRIEVER_H_

#define INVALID_DR_REQUEST_ID (0xFFFF)
#define DR_MAX_DELIVERY_INSTANCE (1)

typedef USHORT DR_REQUEST_ID;

typedef ULONG DR_CLIENT_TAG;

/* Type of requests, which DR client can create
     to fetch the required metadata */
typedef enum _DR_REQ_TYPE
{
    DR_REQ_TYPE_PLAYBACK_DATA,
    DR_REQ_TYPE_TERTIARY_METADATA,
    DR_REQ_TYPE_VIEW_REPORT_DATA,
    DR_REQ_TYPE_GROUP_INFO_DATA,
    DR_REQ_TYPE_SERIES_INFO_DATA,
/*   All new dr_req_type should be added before nv_all_item */
    DR_REQ_TYPE_MAX_VALUE
} DR_REQ_TYPE;

/* Sub request type constants against DR_REQ_TYPE.
    Used while creating the dataset properties whch varies for different dr sub types */
typedef enum _DR_SUB_REQ_TYPE
{
    DR_SUB_REQ_TYPE_NONE,
    DR_SUB_REQ_TYPE_MRDVR_PB_DATA,
    DR_SUB_REQ_TYPE_ABR_PB_DATA,

/*   All new dr_req_type should be added before DR_SUB_REQ_TYPE_MAX_VALUE */
    DR_SUB_REQ_TYPE_MAX_VALUE
} DR_SUB_REQ_TYPE;

/*DR filter types */
typedef enum _DR_FILTER_TYPE
{
    DR_FILTER_TYPE_LOCATOR,
    DR_FILTER_TYPE_OFFER_ID,
    DR_FILTER_TYPE_REGION_ID,   /* integer type data */
    DR_FILTER_TYPE_CATALOG_ID,   /* integer type data */
    DR_FILTER_TYPE_LANGUAGE,
    /* New filter type should be added before DR_FILTER_TYPE_MAX_VALUE*/
    DR_FILTER_TYPE_MAX_VALUE
} DR_FILTER_TYPE;

/* Data retriever request status  Currently only SUCCESS and Failure
     status is being used in DR module. TIMEOUT and PATIAL status is treated as Failure.*/
typedef enum _DR_RESPONSE_STATUS
{
    DR_RESPONSE_STATUS_SUCCESS,
    /* Below all status are failure */
    DR_RESPONSE_STATUS_FAILED,
    DR_RESPONSE_STATUS_TIMEDOUT,
    DR_RESPONSE_STATUS_PARTIAL,
    DP_RESPONSE_STATUS_PPSC_INTERNAL_ERROR,
    DP_RESPONSE_STATUS_PPS_COMMUNICATION_ERROR,
    DP_RESPONSE_STATUS_PPS_INTERNAL_SERVER_ERROR,
    DP_RESPONSE_STATUS_PPS_SERVER_NOT_IMPLEMENTED,
    DP_RESPONSE_STATUS_PPS_SERVICE_UNAVAILABLE,
    DP_RESPONSE_STATUS_PPS_BAD_REQUEST,
    DP_RESPONSE_STATUS_PPS_NOT_AUTHORIZED,
    DP_RESPONSE_STATUS_PPS_RESOURCE_DOES_NOT_EXIST,
    DP_RESPONSE_STATUS_PPS_INVALID_ACCEPT_HEADER,
    DP_RESPONSE_STATUS_PPS_TRANSACTION_TIMEOUT,
    DP_RESPONSE_STATUS_PPS_MISSING_METADATA,
    DP_RESPONSE_STATUS_PPS_UNKNOWN_ERROR,
    DR_RESPONSE_STATUS_MAX_VALUE
} DR_RESPONSE_STATUS;

#ifdef FEATURE_HEP_BILL_ON_VIEW
typedef struct _DR_DATA_VIEW_REPORT
{
    XTV_EVENT_REPORTED_VIEWED_INFO report;
    UBYTE is_hep;
}DR_DATA_VIEW_REPORT;
#endif /* FEATURE_HEP_BILL_ON_VIEW */

typedef struct _DR_CONTENT_DATA
{
    SERVICE_REF service_ref;
#ifdef FEATURE_HEP_BILL_ON_VIEW
    DR_DATA_VIEW_REPORT view_report;
#endif
    ULONG recorded_time;
    ULONG duration;
    UBYTE main_genre;
    UBYTE sub_genre;
    UBYTE content_bits;
    UBYTE parental_rating;
    UBYTE content_type;
    ULONG booking_type;
    ULONG booking_base_type;
    ULONG booking_source;
    ULONG duration_real;
    USHORT channel_number;
}DR_CONTENT_DATA;

#ifndef MAX_PHYSICAL_CONTENT_ID_LEN
#ifdef FEATURE_ENABLE_HEP_SUPPORT
/* Increased to 255, because in case of direct HE purchase the asset id received from HE is 255 bytes*/
#define MAX_PHYSICAL_CONTENT_ID_LEN (255)
#else
#define MAX_PHYSICAL_CONTENT_ID_LEN (50)
#endif /* FEATURE_ENABLE_HEP_SUPPORT */
#endif /*!MAX_PHYSICAL_CONTENT_ID_LEN */

typedef struct _DR_DELIVERY_DATA
{
    UBYTE pb_uri[MAX_URI_LEN];
    UBYTE drm_token[CASM_MAX_PURCHASE_BUNDLE_SIZE ];
    UBYTE physical_content_id[MAX_PHYSICAL_CONTENT_ID_LEN];
    USHORT delivery_type;
}DR_DELIVERY_DATA;

typedef struct _DR_FILTER
{

  DR_FILTER_TYPE filter_type;
  void *filter_data;                  /* filter_data to be filled according to filter type.
                                                                  Reference : API_MDM_CONFIG_INFO structure*/
} DR_FILTER;

/*Data retriever request information.
   Filled by DR client to initate metadata queries*/
typedef struct _DR_REQUEST
{

    DR_REQ_TYPE request_type;
    DR_SUB_REQ_TYPE sub_req_type;
    USHORT      num_filters;
    DR_FILTER   *filter_array;
} DR_REQUEST;

/* Data retriever response information.
    Used to notify DR client about status of
    requested metadata.*/
typedef struct _DR_RESPONSE
{
    DR_CLIENT_TAG client_tag;
    DR_REQUEST_ID request_id;

    DR_REQ_TYPE request_type;
    DR_RESPONSE_STATUS response_status;
} DR_RESPONSE;

/* Playback metdata information.*/
typedef struct _DR_DATA_PLAYBACK
{
    DR_CONTENT_DATA content_detail;     /* content detail info required for playback*/
    DR_DELIVERY_DATA delivery_detail[DR_MAX_DELIVERY_INSTANCE];  /*In case of multiple
                                                                                     instances of delivery details are supported then
                                                                                     DR_MAX_DELIVERY_INSTANCE should be
                                                                                     updated.*/
} DR_DATA_PLAYBACK;

#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK

/* Important!!! This is duplicated in lps(LPS_MAX_MEDIA_LIST_SIZE) also so please
 * take care size change should be done in LPS also.
 *
 * This duplications will be removed once this data retriever module moves to MW service
 */
#ifndef EPGE_MAX_MEDIA_LIST_SIZE
#define EPGE_MAX_MEDIA_LIST_SIZE         (4)
#endif /*!EPGE_MAX_MEDIA_LIST_SIZE */

/* Important!!! The below structure duplicated in lps(LPS_DR_MEDIA_INFO_LIST), so
 * structure chnages needs to be updated in LPS also
 *
 * This duplications will be removed once this data retriever module moves to MW service
 */
typedef struct DR_MEDIA_INFO_LIST
{
    UBYTE num_medias;
    PCDB_RMD_MEDIA_DATA media_info[EPGE_MAX_MEDIA_LIST_SIZE];
} DR_MEDIA_INFO_LIST;

/* Important!!! The below structure duplicated in lps(LPS_DR_TERTIARY_METADATA), so
 * structure changes needs to be updated in LPS also
 *
 * This duplications will be removed once this data retriever module moves to MW service
 */
/*PCDB structures and EVODB structures will be removed from DR_TERTIARY_METADATA 
 *and will be made as members of different  structures.
 *Void pointer to be added as a new member to DR_TERTIARY_METADATA and the same pointer 
 *will act as reference to members of newly defined structures.
 *
 *This task will be taken up by OSN team in upcoming sprints */
typedef struct _DR_TERTIARY_METADATA
{
    ULONG episode_number;
    ULONG season_number;
    ULONG audio_format;
    ULONG aspect_ratio;
    ULONG year_of_release;
    USHORT star_rating;
    UBYTE country_of_release[PCDB_RMD_COUNTRY_RELEASE_LEN];
    UBYTE marketing_message[PCDB_RMD_MARKET_MSG_MAX_LEN];
    DR_MEDIA_INFO_LIST media_list;
    PCDB_RMD_AUDIO_LANGUAGE_LIST audio_lang_list;
    PCDB_RMD_SUBTITLE_LANGUAGE_LIST subtitle_lang_list;
    PCDB_RMD_EVENT_CRITIC_LIST critics_list;
    PCDB_RMD_AWARD_LIST award_info_list;
    PCDB_RMD_KEYWORD_TAG keyword_tag_list;
    PCDB_RMD_CREDIT credit_list;
#ifdef ENABLE_EMD_SUPPORT
    UBYTE dp_marketing_message[DP_RMD_MARKET_MSG_MAX_LEN];
    DP_RMD_MEDIA_LIST dp_media_list;
    DP_RMD_AUDIO_LANG_LIST dp_audio_lang_list;  
    DP_RMD_SUBTITLE_LANG_LIST dp_subtitle_lang_list;
    DP_RMD_CRITIC_REVIEWS dp_critics_list;
    DP_RMD_CREDIT_LIST dp_credit_list;
#endif /*ENABLE_EMD_SUPPORT*/
} DR_TERTIARY_METADATA;
#endif /* FEATURE_RICH_METADATA_STORAGE_IN_DISK */

#ifdef FEATURE_GROUP_PROP_IN_HDD
/* Important!!! This is duplicated in lps(LPS_MAX_EVENT_NAME_SIZE) also so please
 * take care size change should be done in LPS also.
 *
 * This duplications will be removed once this data retriever module moves to MW service
 */
#define EPGE_MAX_EVENT_NAME_SIZE         (61)

#define UTF8_PREFIX    0x15

typedef struct _DR_GROUP_INFO
{
    ULONG   group_type;
    ULONG   series_id;
    UBYTE   group_id[EPGE_MAX_LOCATOR_URI_LENGTH];
    UBYTE    group_title[EPGE_MAX_EVENT_NAME_SIZE];
    UBYTE   parent_group_id[EPGE_MAX_LOCATOR_URI_LENGTH];
}DR_GROUP_INFO;

#endif /*FEATURE_GROUP_PROP_IN_HDD*/

typedef struct _DR_SERIES_INFO
{
    ULONG   series_id;
    ULONG   signup_id;
}DR_SERIES_INFO;

typedef union _DR_DATA
{
    DR_DATA_PLAYBACK playback_data;
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
    DR_TERTIARY_METADATA tertiary_data;
#endif
#ifdef FEATURE_GROUP_PROP_IN_HDD
    DR_GROUP_INFO group_info;
#endif
#ifdef FEATURE_HEP_BILL_ON_VIEW
    DR_DATA_VIEW_REPORT view_report_data;
#endif
    DR_SERIES_INFO  series_info;
}DR_DATA;

/* DataRetriever response handler callback. Used by DR client to register their response handler
    for reqiested data.*/
typedef void (*DATARETRIEVER_ResponseCallbackHandler)(_in_ DR_RESPONSE *response) ;

/***********************************************************************
* Function Name : DATARETRIEVER_Init
* Description      : Function to initialize the dataretriever module static data and variables.
* Parameters      : void
***********************************************************************/
void DATARETRIEVER_Init(void);

/***********************************************************************
*
* Function Name     : DATARETRIEVER_RequestData
* Description          : Function to create dataretriever client request.
* Parameters          : _IN_ request - pointer to DR_REQUEST
*                          : _IN_ DATARETRIEVER_ResponseCallbackHandler handler - response handler callback function
*                          : _OUT_ request_id - pointer to DR_REQUEST_ID , which will be filled by DR
                                                         on successfull request creation.
* Returns               : STATUS -
                              OK if request creation is successful.
*                            ERROR if input parameters are invalid or creation of DR request gets failed.
*
*****************************************************************************/
STATUS DATARETRIEVER_RequestData(_in_ DR_REQUEST *request, _in_ DR_CLIENT_TAG client_tag,
    _in_ DATARETRIEVER_ResponseCallbackHandler handler, _out_ DR_REQUEST_ID *request_id);

/*****************************************************************************
*
* Function Name : DATARETRIEVER_FetchData
* Description      : Function to fetch requested client data. DR Client calls below method to retrieve data
                          after getting the response via DATARETRIEVER_ResponseCallbackHandler call back handler.
*
* Parameters      : _IN_  DR_REQUEST_ID - DR request Id which was given by DR module on successful request creation.
*                      : _IN_OUT_  client_data - Client buffer pointer to be filled in DR module.
*
* Returns          : STATUS -
                         OK if fetching client data request is success.
*                       ERROR if input parameters are invalid or fetch request gets failed.
*
*****************************************************************************/
STATUS DATARETRIEVER_FetchData(_in_ DR_REQUEST_ID request_id,
                                            _in_out_ DR_DATA *client_data);

/*****************************************************************************
*
* Function Name :   DATARETRIEVER_DestroyRequest
* Description      :   Function to destroy the request initiated by DR client.It destroys all request
                            handles and associated responses (if any) for the provided request_id.
* Parameters      :   _IN_ request_id - dataretriever request Id.
*
* Returns       :   STATUS -
                        OK if dataset handle destroy request is successful.
*                      ERROR if input parameters is invalid or destroying
*                                  the dataretriever request DR module failed.
*
*****************************************************************************/
STATUS DATARETRIEVER_DestroyRequest(_in_ DR_REQUEST_ID request_id);

/*This functionality should be handled as part of DATARETRIEVER_DestroyRequest itself.
 *Code optimization activity will be taken up by OSn team in upcoming sprints.*/
#ifdef ENABLE_EMD_SUPPORT
#ifdef FEATURE_RICH_METADATA_STORAGE_IN_DISK
void DATARETRIEVER_DestroyTertiaryResource(_in_ DR_TERTIARY_METADATA *tertiary_data);
#endif
#endif
#endif /* _DATARETRIEVER_H_ */

