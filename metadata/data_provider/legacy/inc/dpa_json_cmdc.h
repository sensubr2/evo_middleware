/*****************************************************************************
*  Copyright (c) 2013       : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : DP CMDC
*  File Name           : dpa_json_cmdc.h
*  Author              : Lokesh B
*  Originated          : 05-May-2015
*
*  Description         : This file provides the common data structures and
*                        interfaces required to the internal module
*
******************************************************************************/

#ifndef _DPA_JSON_CMDC_H_
#define _DPA_JSON_CMDC_H_

#ifdef __cplusplus
extern  "C"
{
#endif

#define JSON_FIELD_ID                                           "id"
#define JSON_FIELD_NAME                                         "name"
#define JSON_FIELD_DESCRIPTION                                  "description"
#define JSON_FIELD_PROVIDER                                     "provider"
#define JSON_FIELD_LOGICALCHANNELNUMBER                         "logicalChannelNumber"
#define JSON_FIELD_CHANNEL                                      "channel"
#define JSON_FIELD_RUNNINGSTATUS                                "runningStatus"
#define JSON_FIELD_DRMPROTECTED                                 "drmProtected"
#define JSON_FIELD_SCHEDULEAVAILABLE                            "scheduleAvailable"
#define JSON_FIELD_NOWNEXTAVAILABLE                             "nowNextAvailable"
#define JSON_FIELD_HIDDEN                                       "hidden"
#define JSON_FIELD_RECORDCONTROL                                "recordControl"
#define JSON_FIELD_REPLAYCONTROL                                "replayControl"
#define JSON_FIELD_TYPE                                         "type"
#define JSON_FIELD_MEDIA                                        "media"
#define JSON_FIELD_GENRES                                       "genres"
#define JSON_FIELD_SERVICEDELIVERIES                            "serviceDeliveries"
#define JSON_FIELD_CONTENTS                                     "contents"
#define JSON_FIELD_LOCATOR                                      "locator"
#define JSON_FIELD_COUNTRYOFORIGIN                              "countryOfOrigin"
#define JSON_FIELD_OPERATORSPECIFICDATA                         "operatorSpecificData"
#define JSON_FIELD_SERVICENDSDRMATTRIBUTES                      "serviceNdsDrmAttributes"
#define JSON_FIELD_PARENTALRATING                               "parentalRating"
#define JSON_FIELD_RESTARTAVAILABLE                             "restartAvailable"
#define JSON_FIELD_CATCHUPAVAILABLE                             "catchupAvailable"
#define JSON_FIELD_CDVRAVAILABLE                                "cdvrAvailable"
#define JSON_FIELD_ADULT                                        "adult"
#define JSON_FIELD_STOREAVAILABLE                               "storeAvailable"
#define JSON_FIELD_THIRD_PARTY_SERVICE                          "thirdPartyServices"
#define JSON_FIELD_OFFERIDLIST                                  "offerIdList"
#define JSON_FIELD_ISPLAYABLE                                   "isPlayable"
#define JSON_FIELD_RELATEDRECOMMENDATIONSAVAILABLE              "relatedRecommendationsAvailable"
#define JSON_FIELD_TRIPLET_ONID                                 "onid"
#define JSON_FIELD_TRIPLET_TSID                                 "tsid"
#define JSON_FIELD_TRIPLET_SID                                  "sid"
#define JSON_FIELD_TRIPLET                                      "triplet"
/*! @} */

#define MAX_TEMP_STRING_LENGTH                                  (64)
#define MAX_ERROR_LENGTH                                        (128)
#define MAX_ERROR_CODE_LENGTH                                   (20)
#define MAX_ERROR_DESC_LENGTH                                   (256)
#define MAX_REGION_LENGTH                                       (10)
#define MAX_SERVICE_IDS_IN_SERVICELIST                          (15)
#define MAX_DEF_STRING_LENGTH                                   (32)
#define MAX_SERVICE_GENRE_INFO_ID_LIST                          (15u)
#define MAX_SERVICE_TYPE                                        (15u)
#define CLIENT_ID_LENGTH                                        (11u)
#define MAX_SERVICE_DELIVERY_TYPE                               (4u)
#define JSON_MAX_NUM_FILTER                                     (6u)
#define CMDC_MAX_SEARCH_TYPE_LENGTH                             (20u)
#define MAX_LOCATOR_STRING_LENGTH                               (64)
#define MAX_FACET_STRING_LENGTH                                 (64)
#define INVALID_VALUE                                           (0xFF)
#define MAX_REGION_VALUE                                        (0xFFFF)
#define MIN_REGION_VALUE                                        (0U)



/* CMDC Service Request Param */
#define PARAM_CLIENT_ID                                         "clientId"
#define PARAM_LANG                                              "lang"
#define PARAM_SERVICE_LIST                                      "serviceList"
#define PARAM_LOCATOR                                           "locator"
#define PARAM_SKIP_INDEX                                        "skipIndex"
#define PARAM_COUNT                                             "count"
#define PARAM_REGION                                            "region"
#define PARAM_IS_PURCHASABLE                                    "isPurchable"
#define PARAM_CATALOGUE_ID                                      "catalogueId"
#define PARAM_LOCALE                                            "locale"
#define PARAM_SERVICE_DELIVERY_TYPE                             "serviceDeliveryType"
#define PARAM_CURRENCY                                          "currency"
#define PARAM_GENRE                                             "genre"
#define PARAM_DATE_TIME                                         "broadcastDateTime"
#define PARAM_PARENTAL_RATING                                   "parentalRating"
#define PARAM_GROUP_ID                                          "parentGroupId"
#define PARAM_IS_PLAYABLE                                       "isPlayable"
#define PARAM_CAROUSEL                                          "carousel"
#define PARAM_DELIVERY_TYPE                                     "deliveryType"
#define PARAM_JUMP                                              "jump"

/*Param Search Related macros*/
#define PARAM_SEARCH_CRITERION                                  "searchCriterion"
#define PARAM_SEARCH_Q                                          "q"
#define PARAM_SEARCH_QS                                         "qs"
#define PARAM_SEARCH_BY_NAME_WITH_VALUE                         "name~"
#define PARAM_SEARCH_BY_NAME                                    "name"
#define PARAM_SEARCH_BY_DESCRIPTION_WITH_VALUE                  "description~"
#define PARAM_SEARCH_BY_DESCRIPTION                             "description"
#define PARAM_SEARCH_BY_EVENTTITLE_WITH_VALUE                   "title~"
#define PARAM_SEARCH_BY_EVENTTITLE                              "title"
#define PARAM_SEARCH_BY_SYNOPSIS_WITH_VALUE                     "synopsis~"
#define PARAM_SEARCH_BY_SYNOPSIS                                "synopsis"
#define PARAM_SEARCH_BY_DEFAULT_SERVICE                         "name"
#define PARAM_SEARCH_BY_DEFAULT_CONTENT                         "title"

/*Param Config File Related macros*/
#define PARAM_CONFIG_LANG                                       "lang"
#define PARAM_CONFIG_CLIENT_ID                                  "clientId"
#define PARAM_CONFIG_LOCALE                                     "locale"
#define PARAM_CONFIG_PSET                                       "pset"
#define PARAM_CONFIG_CATALOGUE_ID                               "catalogueId"
#define PARAM_CONFIG_CURRENCY                                   "currency"

/*Param Sort Related macros*/
#define PARAM_SORT                                              "sort"
#define PARAM_SORT_DIRECTION_ASC                                '+'
#define PARAM_SORT_DIRECTION_DESC                               '-'
#define PARAM_SORT_NAME                                         "name"
#define PARAM_SORT_ALPHA                                        "alpha"
#define PARAM_SORT_SERVICE                                      "service"
#define PARAM_SORT_LCN                                          "logicalChannelNumber"
#define PARAM_SORT_TYPE                                         "type"
#define PARAM_SORT_TITLE                                        "title"
#define PARAM_SORT_STARTTIME                                    "broadcastDateTime"
#define PARAM_SORT_GROUPORDER                                   "groupOrder"

/*Param Direction Related macros*/
#define PARAM_DIRECTION                                         "direction"
#define PARAM_DIRECTION_FORWARD                                 "forward"
#define PARAM_DIRECTION_BACKWARD                                "backward"

/*Param Filter Related macros*/
#define PARAM_FILTER                                            "filter"
#define PARAM_FILTER_BY_GENRE                                   "genre"
#define PARAM_FILTER_BY_GENRE_WITH_VALUE                        "genre~"
#define PARAM_FILTER_BY_TYPE                                    "type"
#define PARAM_FILTER_BY_TYPE_WITH_VALUE                         "type~"
#define PARAM_FILTER_BY_ADULT                                   "adult"
#define PARAM_FILTER_BY_ADULT_WITH_VALUE                        "adult~"
#define PARAM_FILTER_BY_ADULT_FLAG_TRUE                         "adult~true"
#define PARAM_FILTER_BY_ADULT_FLAG_FALSE                        "adult~false"
#define PARAM_FILTER_BY_FTA                                     "thirdPartyServices"
#define PARAM_FILTER_BY_THIRD_PARTY_WITH_VALUE                  "thirdPartyServices~"
#define PARAM_FILTER_BY_THIRD_PARTY_FLAG_TRUE                   "thirdPartyServices~true"
#define PARAM_FILTER_BY_THIRD_PARTY_FLAG_FALSE                  "thirdPartyServices~false"
#define PARAM_FILTER_BY_DURATION_WITH_VALUE                     "duration~"
#define PARAM_FILTER_BY_SERIESID_WITH_VALUE                     "seriesId~"
#define PARAM_FILTER_BY_GROUPTYPE_WITH_VALUE                    "groupType~"
#define PARAM_FILTER_BY_SOURCE_WITH_VALUE                       "source~"
#define PARAM_CONTENT_FILTER_SOURCE_AS_LTV                      "source~ltv"

/*JSON Rersponse Error Codes */
#define JSON_ERROR_CODE_DATA_UNAVAILABLE                        "EDataUnavailable"
#define JSON_ERROR_CODE_BAD_REQUEST                             "EBadRequest"
#define JSON_ERROR_CODE_GENERAL_ERROR                           "EGeneralError"
#define JSON_ERROR_CODE_MANDATORY_FIELD_MISSING                 "EMissingParameter"

/*JSON Rersponse Error Description */
#define JSON_ERROR_DESC_DATA_UNAVAILABLE                        "data unavailable"
#define JSON_ERROR_DESC_BAD_REQUEST                             "invalid parameter"
#define JSON_ERROR_DESC_GENERAL_ERROR                           "internal error"
#define JSON_ERROR_DESC_MANDATORY_FIELD_MISSING                 "mandatory parameter missing"

/*JSON Rersponse Error Description Codes*/
#define JSON_ERROR_DESC_CODE_E1000                              "E1000"
#define JSON_ERROR_DESC_CODE_E1001                              "E1001"
#define JSON_ERROR_DESC_CODE_E1005                              "E1005"
#define JSON_ERROR_DESC_CODE_E1010                              "E1010"

#define INTERNAL_ERROR_SOURCE                                   "CMDC"
#define INTERNAL_ERROR_SOURCE_LEN                               (4)

#define JSON_FIELD_ITEM_CMDC                                    "services"
#define JSON_FIELD_ITEM_SERVICE                                 "service"
#define JSON_FIELD_ITEM_CONTENT                                 "contents"
#define JSON_FIELD_ITEM_EVENT                                   "events"

#define MILLI_SECONDS_PER_SECOND                                (1000U)

#define IS_QUERY_PARAM_SET(param, value)                        (param & value)
#define SET_QUERY_PARAM(param, value)                           (param |= value)

/*****************************************************************************
 *                          CMDC Content Defines Section.
 *****************************************************************************/
#define JSON_RESULT_FIELD_CONTENT                               "contents"
#define JSON_RESULT_FIELD_EVENT_CONTENTID                       "id"
#define JSON_RESULT_FIELD_EVENT_LOCATOR                         "locator"
#define JSON_RESULT_FIELD_EVENT_TYPE                            "type"
#define JSON_RESULT_FIELD_EVENT_SOURCE                          "source"
#define JSON_RESULT_FIELD_EVENT_SOURCE_VALUE                    "ltv"
#define JSON_RESULT_FIELD_EVENT_ADULT                           "adult"
#define JSON_RESULT_FIELD_EVENT_INSTANCEID                      "instanceId"
#define JSON_RESULT_FIELD_EVENT_PARENTALRATING                  "parentalRating"
#define JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME           "scheme"
#define JSON_RESULT_FIELD_EVENT_PARENTALRATING_SCHEME_VALUE     "dvb"
#define JSON_RESULT_FIELD_EVENT_PARENTALRATING_RATING           "rating"
#define JSON_RESULT_FIELD_EVENT_PARENTALRATING_ADVISORIES       "advisories"
#define JSON_RESULT_FIELD_EVENT_EVENTID                         "eventId"
#define JSON_RESULT_FIELD_EVENT_TITLE                           "title"
#define JSON_RESULT_FIELD_EVENT_GENRE                           "genres"
#define JSON_RESULT_FIELD_EVENT_USERNIBBLES                     "userNibbles"
#define JSON_RESULT_FIELD_EVENT_SERVICEID                       "serviceId"
#define JSON_RESULT_FIELD_EVENT_DURATION                        "duration"
#define JSON_RESULT_FIELD_EVENT_BROADCAST_DATE_TIME             "broadcastDateTime"
#define JSON_RESULT_FIELD_NDSDRMATTRIBUTES                      "ndsDrmAttributes"
#define JSON_RESULT_FIELD_ATTR_IPPV                             "isIppv"
#define JSON_RESULT_FIELD_ATTR_OPPV                             "isOppv"
#define JSON_RESULT_FIELD_ATTR_SUBSCRIPTION                     "isSubscription"
#define JSON_RESULT_FIELD_ATTR_DRMFREE                          "isDrmFree"
#define JSON_RESULT_FIELD_EVENT_SYNOPSIS                        "synopsis"
#define JSON_RESULT_FIELD_EVENT_BROADCASTER                     "broadcaster"
#define JSON_RESULT_FIELD_EVENT_DELIVERYTYPE                    "deliveryTypes"
#define JSON_RESULT_FIELD_EVENT_CONTENT_GROUP                   "contentGroup"
#define JSON_RESULT_FIELD_EVENT_UNIQUE_PROGRAM_ID               "programId"
#define JSON_RESULT_FIELD_EVENT_UNIQUE_PROGRAM_EXPIRATION_DATE  "programExpirationDate"
#define JSON_RESULT_FIELD_GROUPID                               "groupId"
#define JSON_RESULT_FIELD_EVENT_G_ID                            "id"
#define JSON_RESULT_FIELD_EVENT_GROUP_EXPIRATION                "expiryDate"
#define JSON_RESULT_FIELD_EVENT_GROUP_TYPE                      "type"
#define JSON_RESULT_FIELD_EVENT_GROUP_TYPE_SERIES               "series"
#define JSON_RESULT_FIELD_EVENT_GROUP_TYPE_PUSH                 "push"
#define JSON_RESULT_FIELD_EVENT_GROUP_TYPE_PULL                 "pull"
#define JSON_RESULT_FIELD_EVENT_GROUP_TYPE_SPLITEVENT           "splitEvent"
#define JSON_RESULT_FIELD_EVENT_GROUP_TYPE_SHOW                 "show"

#define CMDC_QUERY_PARAM_REGION                                 "region"
#define CMDC_QUERY_PARAM_SERVICELIST                            "serviceList"
#define CMDC_QUERY_PARAM_BROADCAST_DATE_TIME                    "broadcastDateTime"
#define CMDC_QUERY_PARAM_LOCATOR                                "locator"
#define CMDC_QUERY_PARAM_SKIPINDEX                              "skipIndex"
#define CMDC_QUERY_PARAM_COUNT                                  "count"


/******************************************************************************
###############################################################################
#                               Enumerations Section.                         #
###############################################################################
******************************************************************************/
/*! \ingroup DPA_enums
 * @{
 */
/*!
 *  \brief  ADDHERE
 */

typedef enum _CMDC_REQUEST_FILTER_TYPE_
{
    CMDC_REQUEST_FILTER_TYPE_UNDEF         =  0, /**< Undefined value. */

    CMDC_REQUEST_FILTER_TIME_PERIOD        =  1, /**< Consider programme instances within this time period. */
    CMDC_REQUEST_FILTER_SERVICE_TYPE       =  2, /**< Filter by service type. */
    CMDC_REQUEST_FILTER_SERVICE_NAME       =  3, /**< Filter by service name. */
    CMDC_REQUEST_FILTER_SERVICE_DESCRIPTION=  4, /**< Filter by service description. */
    CMDC_REQUEST_FILTER_SERVICE_GENRE      =  5, /**< Filter by service genre. */
    CMDC_REQUEST_FILTER_SERVICE_LIST       =  6, /**< Filter by service list. */
    CMDC_REQUEST_FILTER_ADULT_FLAG =  7, /**< Filter by adult flag. used for both service and content */

    CMDC_REQUEST_FILTER_CONTENT_DURATION = 8, /**< Filter by content durationt. */
    CMDC_REQUEST_FILTER_CONTENT_GROUPTYPE = 9, /**< Filter by content group type. */
    CMDC_REQUEST_FILTER_CONTENT_SERIESID = 10, /**< Filter by content series id. */
    CMDC_REQUEST_FILTER_CONTENT_SOURCE = 11, /**< Filter by content source. */

    CMDC_REQUEST_FILTER_THIRD_PARTY_SERVICE_FLAG = 12, /**< Filter by 3rd party flag. used for both service */

    CMDC_REQUEST_FILTER_TYPE_LAST_VALUE        /**< Last value. */

} CMDC_REQUEST_FILTER_TYPE;

/** Sort directions.
 *
 * Sort direction is only specified in the C locale (LC_ALL=C).
 * Locale specific behaviour for the sort direction is undefined.
 */
typedef enum _CMDC_SORT_DIRECTION_
{
    CMDC_SORT_DIR_UNDEF, /**< No sort direction is defined */

    CMDC_SORT_DIR_ASC,   /**< Sort in ascending order (A, B, C) */
    CMDC_SORT_DIR_DEC,   /**< Sort in descending order (C, B, A) */

    CMDC_SORT_DIR_LASTVALUE
}CMDC_SORT_DIRECTION;

/** Valid JSON sort types.
 *
 * UPnP allows sorting to be done by any defined property. JSON is
 * restricted by the source components on the sorts it can support,
 * which are listed here.
 *
 * In the sort namings, the highest priority sort is named
 * first. (i.e. in the sort implementation, the first named sort is
 * done last)
 */
typedef enum _CMDC_SORT_TYPE_
{
    CMDC_SORT_UNDEF = 0,

    CMDC_SORT_NONE = 1,                 /**< Default sort order */
    CMDC_SORT_SERVICE_TYPE = 2,
    CMDC_SORT_SERVICE_ORDER = 3,
    CMDC_SORT_BY_NAME = 4,           /**< Sort by  name for both service and content */
    CMDC_SORT_BY_CH_NUM = 5,            /**< Sort by logical channel number */
    CMDC_SORT_BY_CONTENT_BDT = 6,     /**< Sort by content broadcastDateTime */
    CMDC_SORT_BY_CONTENT_GROUPORDER = 7,  /**< Sort by content grouporder */

    CMDC_SORT_LASTVALUE
}CMDC_SORT_TYPE;

typedef struct _CMDC_SORT_ORDER_
{
    CMDC_SORT_TYPE sort_type;
    CMDC_SORT_DIRECTION sort_dir;
} CMDC_SORT_ORDER;

/*****************************************************************************
 *                      CMDC Content Enumeration Section.
 *****************************************************************************/
enum _cmdc_rest_query_params
{
    CMDC_REST_QUERY_PARAM_UNDEF                 = 0x00000000,
    CMDC_REST_QUERY_PARAM_REGION                = 0x00000001,
    CMDC_REST_QUERY_PARAM_SERVICE_LIST          = 0x00000002,
    CMDC_REST_QUERY_PARAM_BROADCAST_DATETIME    = 0x00000004,
    CMDC_REST_QUERY_PARAM_LOCATOR               = 0x00000008,
    CMDC_REST_QUERY_PARAM_SKIPINDEX             = 0x00000010,
    CMDC_REST_QUERY_PARAM_COUNT                 = 0x00000020,
    CMDC_REST_QUERY_PARAM_SEARCH_CRITERION      = 0x00000040,
    CMDC_REST_QUERY_PARAM_FILTER                = 0x00000080,
    CMDC_REST_QUERY_PARAM_DIRECTION             = 0x00000100,
    CMDC_REST_QUERY_PARAM_SORT                  = 0x00000200,
    CMDC_REST_QUERY_PARAM_LASTVALUE             = 0xFFFFFFFF
};
typedef uint32_t CMDC_REST_QUERY_PARAM_TYPE;

/*! @} */
/******************************************************************************
###############################################################################
#                               Structure Section.                            #
###############################################################################
******************************************************************************/

/** VWS JSON callback Parameters */
typedef struct _JSON_RESPONSE_CB_
{
    VWS_JSON_Context_t* json_response;
    USHORT count;
} JSON_RESPONSE_CB;

typedef struct _CMDC_SERVICE_TYPE_INFO_LIST_
{
    USHORT service_type[MAX_SERVICE_TYPE];
    USHORT service_type_count;
} CMDC_SERVICE_TYPE_INFO_LIST;


typedef struct _CMDC_SERVICE_GENRE_INFO_ID_LIST_
{
    /* filter based on multiple service genre */
    USHORT genre_list[MAX_SERVICE_GENRE_INFO_ID_LIST];
    USHORT genre_type_count;
} CMDC_SERVICE_GENRE_INFO_ID_LIST;

typedef struct _CMDC_REQUEST_FILTER_
{
    CMDC_REQUEST_FILTER_TYPE tag; /**< Tags the filter union. */
    union
    {
    CMDC_SERVICE_TYPE_INFO_LIST service_type_info;    /**< Service type to match. */
    CMDC_SERVICE_GENRE_INFO_ID_LIST genre_list_type;
    } filter;
    bool exclude; /**< If true, exclude objects that match the filter. */
} CMDC_REQUEST_FILTER;


typedef struct _CMDC_SEARCH_CRITERIA_
{
    UBYTE search_type[CMDC_MAX_SEARCH_TYPE_LENGTH];
    UBYTE *parameter_name;
    UBYTE *parameter_value;
} CMDC_SEARCH_CRITERIA;


/*!
 *  \brief  CMDC_SERVICE_PARAMS : service and schedule list params
 */
typedef struct _CMDC_REQUEST_
{
    CMDC_REQUEST_FILTER filters[JSON_MAX_NUM_FILTER];       /**< array of filters */
    CMDC_SEARCH_CRITERIA search_criteria;
    CMDC_SORT_ORDER sort_order;
    CMDC_SORT_DIRECTION direction;
    UBYTE service_ids[MAX_SERVICE_IDS_IN_SERVICELIST][MAX_DEF_STRING_LENGTH];                            /**< array to service Id */
    USHORT service_id_count;
    UBYTE locator[MAX_DEF_STRING_LENGTH];                                        /**< locator */
    BOOLEAN is_locator;
    USHORT filter_count;                                  /**< No of filters received from URI*/
    USHORT count;                                         /**< requested number of entries */
    USHORT offset;                                        /**< offset to begin (skipIndex)*/
    UBYTE *service_id_list;
    UBYTE *serv_ref_triplet;
    UBYTE *region;
    BOOLEAN is_genre;
} CMDC_REQUEST;

/* CMDC Json Error Parameters*/
typedef struct _CMDC_JSON_ERROR_PARAMS_
{
    USHORT http_code;
    UBYTE error_code[MAX_ERROR_CODE_LENGTH];
    UBYTE error_source[MAX_ERROR_LENGTH];
    UBYTE error_desc[MAX_ERROR_DESC_LENGTH];
} CMDC_JSON_ERROR_PARAMS;

/*****************************************************************************
 *                        CMDC Content Structure Section.
 *****************************************************************************/
typedef struct _service_id_list
{
    uint32_t                    serv_count;
    SERVICE_REF                 serv_list[DP_MAX_SERVICELIST_PARAM_IN_QUERY];
} CMDC_SERVICE_ID_LIST;

typedef struct _cmdc_content_id
{
    uint8_t                     content_id[DP_MAX_CONTENT_ID_LENGTH];
    uint8_t                     content_instance_id[DP_MAX_CONTENT_INSTANCE_ID_LENGTH];
} CMDC_CONTENT_ID;

typedef struct _cmdc_content_id_list
{
    uint32_t                    content_id_count;
    CMDC_CONTENT_ID             content_ids[DP_MAX_CONTENT_IDS_SUPPORTED];
} CMDC_CONTENT_ID_LIST;

typedef struct _cmdc_content_err_ctx
{
    char                        error_param[MAX_ERROR_LENGTH];
    uint16_t                    error_param_len;
} CMDC_CONTENT_ERROR_CTX;

typedef struct _cmdc_content_param_list
{
    uint32_t                    region;
    CMDC_SERVICE_ID_LIST        serv_ids;
    uint32_t                    start_time;
    uint32_t                    end_time;
    char                        locator[MAX_LOCATOR_STRING_LENGTH];
    uint16_t                    skip_index;
    uint8_t                     count;
    CMDC_CONTENT_ID_LIST        content_id_list;
} CMDC_CONTENT_PARAM_LIST;

typedef struct _cmdc_content_req_params
{
    CMDC_REST_QUERY_PARAM_TYPE  param_type;
    CMDC_CONTENT_PARAM_LIST     param_list;
} CMDC_CONTENT_REQ_PARAMS;

typedef struct _cmdc_content_out_params
{
    uint32_t                    result_count;
} CMDC_CONTENT_OUT_PARAMS;

/*! @} */

/******************************************************************************
###############################################################################
#                               Function prototypes.                          #
###############################################################################
******************************************************************************/

/*! \ingroup DPA_functions
 * @{
 */
/******************************************************************************
 *  Function Name : DPA_JSON_GetServiceList
 *****************************************************************************/
 /*!
 *  \brief          An interface to get service and schedule list
*                    from Database.
 *
 *  \param[IN]      request_params - the data provider request strucutre
 *                      DPA_REQUEST_PARAMS
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetServiceList(DPA_JSON_REQUEST_PARAMS *request_params);

 /*!***************************************************************************
 *  @brief          This function will frame JSON response from Input params
 *
 *  @param[IN]      request_params : Which has filter values to get
 *                                   appropriate JSON response
 *
 *  @return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  @pre            DP should be initialized.
 *
 *  @post           The list is available as a JSON response
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetContentList(DPA_JSON_REQUEST_PARAMS *request_params);

/******************************************************************************
*  Function Name : DPA_JSON_GetServiceIdFromQuery
*****************************************************************************/
/*!
*  \brief          An interface to get service ID individually from list of service ID passed in Query.
*
*  \param[IN]      CMDC_REQUEST *cmdc_req
*
*  \param[OUT]
*
*
*  \return         DPA_STATUS_OK - Upon success.
*                  DPA_STATUS_NOT_OK - Otherwise.
*
*  \pre            DP should be initialized.
*
*  \post           Get list of service ID present in the Query.
*
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetServiceIdFromQuery(CMDC_REQUEST *cmdc_req);

#ifdef __cplusplus
}
#endif

#endif /* _DPA_JSON_CMDC_H_ */

