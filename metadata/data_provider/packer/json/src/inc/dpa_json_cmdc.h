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
*  Task/Module Name    : DP
*  File Name           : dpa_json_cmdc.h
*  Author              : Raghu Gundurao Khatokar
*  Originated          : 13-Aug-2013
*
*  Description         : This file provides the interfaces required
*                        to the cmdc module
*
******************************************************************************/

#ifndef _DPA_JSON_CMDC_H
#define _DPA_JSON_CMDC_H

/*! @file dpa_json_cmdc.h
 *  @brief  header file for Data provider's CMDC module
 *
 *  It provides all the exposed data structures and interfaces from Data
 *  Provider to get CMDC related metadata.
 */

#define GENRE_SUPPORT_ENABLE

/*!
 *  @ingroup Service DB column names
 *  @{
 */
#define DB_FIELD_SERVICETRIPLET                 "s_ServiceTriplet"
#define DB_FIELD_TYPE                           "s_Type"
#define DB_FIELD_LCN                            "Service.s_LCN"
#define DB_FIELD_SERVICELCN                            "s_LCN"
#define DB_FIELD_DISPLAY_ORDER                  "s_DisplayOrder"
#define DB_FIELD_NAME                           "s_Name"
#define DB_FIELD_DELIVERY_TYPE                  "s_DeliveryType"
#define DB_FIELD_SYSTEM_FLAGS                   "s_SystemFlags"
#define DB_FIELD_GENRE                          "GROUP_CONCAT(s_Genre,',')"
#define DB_FIELD_BLOCKED                        "BLOCKED"
#define DB_FIELD_FAVORITE                       "FAVORITE"
#define DB_FIELD_PROFILE                        "PROFILE"
#define DB_FIELD_SERVICE_ID                     "s_ServiceID"
#define DB_FIELD_DESCRIPTION                    "s_Description"
#define DB_FIELD_PROVIDER                       "s_Provider"
#define DB_FIELD_DRM_ATTRIBUTES                 "s_DRMAttributes"
#define DB_FIELD_DELIVERY                       "s_Delivery"
#define DB_FIELD_MEDIA                          "s_Media"

/*! @} */

/*!
 *  @ingroup JSON response field names
 *  @{
 */
#define JSON_FIELD_ID                               "id"
#define JSON_FIELD_NAME                             "name"
#define JSON_FIELD_DESCRIPTION                      "description"
#define JSON_FIELD_PROVIDER                         "provider"
#define JSON_FIELD_LOGICALCHANNELNUMBER             "logicalChannelNumber"
#define JSON_FIELD_CHANNEL                          "channel"
#define JSON_FIELD_RUNNINGSTATUS                    "runningStatus"
#define JSON_FIELD_DRMPROTECTED                     "drmProtected"
#define JSON_FIELD_SCHEDULEAVAILABLE                "scheduleAvailable"
#define JSON_FIELD_NOWNEXTAVAILABLE                 "nowNextAvailable"
#define JSON_FIELD_HIDDEN                           "hidden"
#define JSON_FIELD_RECORDCONTROL                    "recordControl"
#define JSON_FIELD_REPLAYCONTROL                    "replayControl"
#define JSON_FIELD_TYPE                             "type"
#define JSON_FIELD_MEDIA                            "media"
#define JSON_FIELD_GENRES                           "genres"
#define JSON_FIELD_SERVICEDELIVERIES                "serviceDeliveries"
#define JSON_FIELD_CONTENTS                         "contents"
#define JSON_FIELD_LOCATOR                          "locator"
#define JSON_FIELD_SERVICENDSDRMATTRIBUTES          "serviceNdsDrmAttributes"
#define JSON_FIELD_RESTARTAVAILABLE                 "restartAvailable"
#define JSON_FIELD_CATCHUPAVAILABLE                 "catchupAvailable"
#define JSON_FIELD_CDVRAVAILABLE                    "cdvrAvailable"
#define JSON_FIELD_ADULT                            "adult"
#define JSON_FIELD_STOREAVAILABLE                   "storeAvailable"
#define JSON_FIELD_THIRD_PARTY_SERVICE             "thirdPartyServices"
#define JSON_FIELD_OFFERIDLIST                      "offerIdList"
#define JSON_FIELD_ISPLAYABLE                       "isPlayable"
#define JSON_FIELD_RELATEDRECOMMENDATIONSAVAILABLE  "relatedRecommendationsAvailable"
#define JSON_FIELD_TRIPLET_ONID                     "onid"
#define JSON_FIELD_TRIPLET_TSID                     "tsid"
#define JSON_FIELD_TRIPLET_SID                      "sid"
#define JSON_FIELD_TRIPLET                          "triplet"
#define JSON_FIELD_LIVE_URI                         "liveUri"
#define JSON_FIELD_TRANSCODE_TRANSCODE_PROFILE      "transcodeProfile"


/*! @} */

/*!
 *  @ingroup SELECT statement fields
 *  @{
 */

 /* Service query fields */
#define SELECT_FIELD_ID                                 DB_FIELD_SERVICE_ID AS JSON_FIELD_ID
#define SELECT_FIELD_NAME                               DB_FIELD_NAME AS JSON_FIELD_NAME
#define SELECT_FIELD_DESCRIPTION                        DB_FIELD_DESCRIPTION AS JSON_FIELD_DESCRIPTION
#define SELECT_FIELD_PROVIDER                           DB_FIELD_PROVIDER AS JSON_FIELD_PROVIDER
#define SELECT_FIELD_LOGICALCHANNELNUMBER               DB_FIELD_LCN AS JSON_FIELD_LOGICALCHANNELNUMBER
#define SELECT_FIELD_SERVICE_TRIPLET                    DB_FIELD_SERVICETRIPLET AS JSON_FIELD_TRIPLET
#define SELECT_FIELD_RUNNINGSTATUS                      "CASE WHEN(("DB_FIELD_SYSTEM_FLAGS">>2)&7) THEN \"1\" ELSE \"0\" END" AS JSON_FIELD_RUNNINGSTATUS
#define SELECT_FIELD_DRMPROTECTED                       "CASE WHEN(("DB_FIELD_SYSTEM_FLAGS">>12)&1) THEN \"1\" ELSE \"0\" END "AS JSON_FIELD_DRMPROTECTED
#define SELECT_FIELD_SCHEDULEAVAILABLE                  "CASE WHEN(("DB_FIELD_SYSTEM_FLAGS">>1)&1) THEN \"1\" ELSE \"0\" END "AS JSON_FIELD_SCHEDULEAVAILABLE
#define SELECT_FIELD_NOWNEXTAVAILABLE                   "CASE WHEN(("DB_FIELD_SYSTEM_FLAGS">>2)&1) THEN \"1\" ELSE \"0\" END "AS JSON_FIELD_NOWNEXTAVAILABLE
#define SELECT_FIELD_HIDDEN                             "CASE WHEN(("DB_FIELD_SYSTEM_FLAGS">>13)&1) THEN \"1\" ELSE \"0\" END "AS JSON_FIELD_HIDDEN
#define SELECT_FIELD_RECORDCONTROL                      "(("DB_FIELD_SYSTEM_FLAGS">>14)&3) "AS JSON_FIELD_RECORDCONTROL
#define SELECT_FIELD_REPLAYCONTROL                      "(("DB_FIELD_SYSTEM_FLAGS">>17)&3) "AS JSON_FIELD_REPLAYCONTROL
#define SELECT_FIELD_TYPE                               DB_FIELD_TYPE AS JSON_FIELD_TYPE
#define SELECT_FIELD_MEDIA                              DB_FIELD_MEDIA AS JSON_FIELD_MEDIA

#ifdef GENRE_SUPPORT_ENABLE
#define SELECT_FIELD_GENRES                             DB_FIELD_GENRE AS JSON_FIELD_GENRES
#else
#define SELECT_FIELD_GENRES                             "NULL" AS JSON_FIELD_GENRES
#endif

#define SELECT_FIELD_GENRES_ID                          "id"
#define SELECT_FIELD_CONTENTS                           "NULL "AS JSON_FIELD_CONTENTS
#define SELECT_FIELD_LOCATOR                            "100 "AS JSON_FIELD_LOCATOR
#define SELECT_FIELD_SERVICENDSDRMATTRIBUTES            DB_FIELD_DRM_ATTRIBUTES AS JSON_FIELD_SERVICENDSDRMATTRIBUTES
#define SELECT_FIELD_RESTARTAVAILABLE                   "(("DB_FIELD_SYSTEM_FLAGS">>19)&1) "AS JSON_FIELD_RESTARTAVAILABLE
#define SELECT_FIELD_CATCHUPAVAILABLE                   "(("DB_FIELD_SYSTEM_FLAGS">>20)&1) "AS JSON_FIELD_CATCHUPAVAILABLE
#define SELECT_FIELD_CDVRAVAILABLE                      "(("DB_FIELD_SYSTEM_FLAGS">>21)&1) "AS JSON_FIELD_CDVRAVAILABLE
#define SELECT_FIELD_ADULT                              "(("DB_FIELD_SYSTEM_FLAGS">>22)&1) "AS JSON_FIELD_ADULT
#define SELECT_FIELD_STOREAVAILABLE                     "(("DB_FIELD_SYSTEM_FLAGS">>23)&1) "AS JSON_FIELD_STOREAVAILABLE
#define SELECT_FIELD_THIRD_PARTY_SERVICE               "(("DB_FIELD_SYSTEM_FLAGS">>10)&1) "AS JSON_FIELD_THIRD_PARTY_SERVICE
#define SELECT_FIELD_ISPLAYABLE                         "(("DB_FIELD_SYSTEM_FLAGS">>24)&1) "AS JSON_FIELD_ISPLAYABLE
#define SELECT_FIELD_RELATEDRECOMMENDATIONSAVAILABLE    "(("DB_FIELD_SYSTEM_FLAGS">>25)&1) "AS JSON_FIELD_RELATEDRECOMMENDATIONSAVAILABLE
#define SELECT_FIELD_ONID                               "("DB_FIELD_SERVICETRIPLET"&65535)" AS JSON_FIELD_TRIPLET_ONID
#define SELECT_FIELD_TSID                               "(("DB_FIELD_SERVICETRIPLET">>16)&65535)" AS JSON_FIELD_TRIPLET_TSID
#define SELECT_FIELD_SID                                "(("DB_FIELD_SERVICETRIPLET">>32)&65535)" AS JSON_FIELD_TRIPLET_SID


/* SERVICE QUERY FIELDS */
#define SERVICE_FIELDS  SELECT_FIELD_ID COMMA                       \
                        SELECT_FIELD_LOGICALCHANNELNUMBER COMMA      \
                        SELECT_FIELD_NAME COMMA                     \
                        SELECT_FIELD_DESCRIPTION COMMA              \
                        SELECT_FIELD_PROVIDER COMMA                 \
                        SELECT_FIELD_SERVICE_TRIPLET COMMA          \
                        SELECT_FIELD_RUNNINGSTATUS COMMA            \
                        SELECT_FIELD_DRMPROTECTED COMMA             \
                        SELECT_FIELD_SCHEDULEAVAILABLE COMMA        \
                        SELECT_FIELD_NOWNEXTAVAILABLE COMMA         \
                        SELECT_FIELD_HIDDEN COMMA                   \
                        SELECT_FIELD_RECORDCONTROL COMMA            \
                        SELECT_FIELD_REPLAYCONTROL COMMA            \
                        SELECT_FIELD_TYPE COMMA                     \
                        SELECT_FIELD_MEDIA COMMA                    \
                        SELECT_FIELD_GENRES COMMA                   \
                        SELECT_FIELD_SERVICENDSDRMATTRIBUTES COMMA  \
                        SELECT_FIELD_RESTARTAVAILABLE COMMA         \
                        SELECT_FIELD_CATCHUPAVAILABLE COMMA         \
                        SELECT_FIELD_CDVRAVAILABLE COMMA            \
                        SELECT_FIELD_ADULT COMMA                    \
                        SELECT_FIELD_STOREAVAILABLE COMMA           \
                        SELECT_FIELD_THIRD_PARTY_SERVICE COMMA      \
                        SELECT_FIELD_ISPLAYABLE COMMA               \
                        SELECT_FIELD_RELATEDRECOMMENDATIONSAVAILABLE


/*! @} */
#define SELECT_COUNT "COUNT(*)"

enum JSON_SERVICE_FIELD_INDEX
{
    JSON_SERVICE_FIELD_INDEX_ID = 0,
    JSON_SERVICE_FIELD_INDEX_LOGICALCHANNELNUMBER = 1,
    JSON_SERVICE_FIELD_INDEX_NAME = 2,
    JSON_SERVICE_FIELD_INDEX_DESCRIPTION = 3,
    JSON_SERVICE_FIELD_INDEX_PROVIDER,
    JSON_SERVICE_FIELD_INDEX_SERVICE_TRIPLET,
    JSON_SERVICE_FIELD_INDEX_RUNNINGSTATUS,
    JSON_SERVICE_FIELD_INDEX_DRMPROTECTED,
    JSON_SERVICE_FIELD_INDEX_SCHEDULEAVAILABLE,
    JSON_SERVICE_FIELD_INDEX_NOWNEXTAVAILABLE,
    JSON_SERVICE_FIELD_INDEX_HIDDEN,
    JSON_SERVICE_FIELD_INDEX_RECORDCONTROL,
    JSON_SERVICE_FIELD_INDEX_REPLAYCONTROL,
    JSON_SERVICE_FIELD_INDEX_TYPE,
    JSON_SERVICE_FIELD_INDEX_MEDIA,
    JSON_SERVICE_FIELD_INDEX_GENRES,
    JSON_SERVICE_FIELD_INDEX_SERVICENDSDRMATTRIBUTES,
    JSON_SERVICE_FIELD_INDEX_RESTARTAVAILABLE,
    JSON_SERVICE_FIELD_INDEX_CATCHUPAVAILABLE,
    JSON_SERVICE_FIELD_INDEX_CDVRAVAILABLE,
    JSON_SERVICE_FIELD_INDEX_ADULT,
    JSON_SERVICE_FIELD_INDEX_STOREAVAILABLE,
    JSON_SERVICE_FIELD_INDEX_THIRD_PARTY_SERVICE,
    JSON_SERVICE_FIELD_INDEX_ISPLAYABLE,
    JSON_SERVICE_FIELD_INDEX_RELATEDRECOMMENDATIONSAVAILABLE,

/* Add new json index above this line */
    JSON_SERVICE_FIELD_INDEX_LAST
};

/*DATABASE EVENT COLUMN NAMES*/
#define DB_FIELD_EVENT_ID               "e_Event_ID"
#define DB_FIELD_EVENT_NAME             "e_name"
#define DB_FIELD_EVENT_GENRE             "e_genre"
#define DB_FIELD_EVENT_SDAY             "e_startday"
#define DB_FIELD_EVENT_DURATION         "e_duration"
#define DB_FIELD_EVENT_SYNP             "e_synopsis"
#define DB_FIELD_EVENT_OPPV             "e_oppv"
#define DB_FIELD_EVENT_TYPEDATA         "e_typedata"
#define DB_FIELD_EVENT_SUBGENRE         "e_subgenre"
#define DB_FIELD_EVENT_FLAGS            "e_flags"
#define DB_FIELD_EVENT_PARENTAL_RATING  "e_parentalrating"
#define DB_FIELD_EVENT_CONTENT_ID       "e_contentid"
#define DB_FIELD_EVENT_INSTANCE_ID      "e_instanceid"
#define DB_FIELD_EVENT_MEDIA            "e_media"
#define DB_FIELD_EVENT_UCRID            "e_ucrid"
#define DB_FIELD_EVENT_GROUP_ID         "e_group_id"
#define DB_FIELD_EVENT_GROUP_TYPE       "e_group_type"
#define DB_FIELD_EVENT_GROUP_EXPIRY     "e_group_expiry_date"
#define DB_FIELD_EVENT_TYPE              "e_type"

#define TRIPLET_VALUE                         "TRIPLET_FROM_ROWID"
/*JSON EVENT FIELD NAMES */
#define JSON_FIELD_EVENT_CONTENTID            "id"
#define JSON_FIELD_EVENT_ADULT                "adult"
#define JSON_FIELD_EVENT_INSTANCEID           "instanceId"
#define JSON_FIELD_EVENT_PARENTALRATING       "parentalRating"
#define JSON_FIELD_EVENT_MEDIA                "media"
#define JSON_FIELD_EVENT_EVENTID              "eventId"
#define JSON_FIELD_EVENT_IDEXPIRY             "idExpiry"
#define JSON_FIELD_EVENT_USAGE                "usage"
#define JSON_FIELD_EVENT_TITLE                "title"
#define JSON_FIELD_EVENT_GENRE                "genres"
#define JSON_FIELD_EVENT_SERVICE_ID             "serviceId"
#define JSON_FIELD_EVENT_DURATION                "duration"
#define JSON_FIELD_EVENT_SYNOPSIS                "synopsis"
#define JSON_FIELD_EVENT_BROADCAST_DATE_TIME   "broadcastDateTime"
#define JSON_FIELD_EVENT_SERIES_ID               "seriesId"
#define JSON_FIELD_EVENT_GROUP_TYPE             "groupType"
#define JSON_FIELD_EVENT_SERIES_ID_EXPIRY       "seriesIdExpiry"
#define JSON_FIELD_EVENT_PUSH_ID               "pushId"
#define JSON_FIELD_EVENT_PUSH_ID_EXPIRY       "pushIdExpiry"
#define JSON_FIELD_EVENT_SOURCE                  "source"
#define JSON_FIELD_EVENT_TYPE                     "type"

#define JSON_FIELD_EVENT_PARENTALRATING_SCHEMA                "schema"
#define JSON_FIELD_EVENT_PARENTALRATING_SCHEMA_VALUE                  "DVB"

#define JSON_FIELD_EVENT_PARENTALRATING_RATING                 "rating"
#define JSON_FIELD_EVENT_PARENTALRATING_ADVISORIES             "advisories"
#define JSON_FIELD_NDSDRMATTRIBUTES                     "ndsDrmAttributes"

#define JSON_EVENT_PARENTALRATING_ADVISORIES_DUMMY_VALUE             0


#define JSON_FEILD_EVENT_SERVICEID                          "serviceId"
#define JSON_FEILD_EVENT_BROADCASTER                    "broadcaster"
#define JSON_FEILD_EVENT_DELIVERYTYPE                   "deliveryTypes"
#define JSON_FEILD_EVENT_PARENTGROUPID                  "parentGroupId"
#define JSON_FEILD_EVENT_SHORTSYNOPSIS                  "shortSynopsis"

/*Content Listing: additional JSON fileds from service DB*/
#define SELECT_FIELD_SERVICE_ID                           DB_FIELD_SERVICE_ID AS JSON_FEILD_EVENT_SERVICEID
#define SELECT_FIELD_DELIVERYTYPE                    DB_FIELD_DELIVERY_TYPE AS JSON_FEILD_EVENT_DELIVERYTYPE
#define SELECT_FIELD_NDSDRMATTRIBUTES            DB_FIELD_DRM_ATTRIBUTES AS JSON_FIELD_NDSDRMATTRIBUTES


/* EVENT QUERY FIELDS */
#define EVENT_FIELDS    "(MY_ROWID >> 16)" AS TRIPLET_VALUE COMMA \
                        DB_FIELD_EVENT_ID AS JSON_FIELD_EVENT_EVENTID COMMA \
                        DB_FIELD_EVENT_CONTENT_ID AS JSON_FIELD_EVENT_CONTENTID COMMA \
                        "0" AS JSON_FIELD_EVENT_IDEXPIRY COMMA \
                        "(("DB_FIELD_EVENT_FLAGS">>1)&1)" AS JSON_FIELD_EVENT_ADULT COMMA \
                        DB_FIELD_EVENT_INSTANCE_ID AS JSON_FIELD_EVENT_INSTANCEID COMMA \
                        DB_FIELD_EVENT_PARENTAL_RATING AS JSON_FIELD_EVENT_PARENTALRATING COMMA \
                        DB_FIELD_EVENT_MEDIA AS JSON_FIELD_EVENT_MEDIA COMMA \
                        "NULL" AS JSON_FIELD_EVENT_USAGE COMMA \
                        DB_FIELD_EVENT_NAME AS JSON_FIELD_EVENT_TITLE COMMA \
                        "("DB_FIELD_EVENT_GENRE" || '~' || "DB_FIELD_EVENT_SUBGENRE")" AS JSON_FIELD_EVENT_GENRE COMMA \
                        "0" AS JSON_FIELD_EVENT_SERVICE_ID COMMA \
                        DB_FIELD_EVENT_DURATION AS JSON_FIELD_EVENT_DURATION COMMA \
                        DB_FIELD_EVENT_GROUP_TYPE AS JSON_FIELD_EVENT_GROUP_TYPE COMMA \
                        DB_FIELD_EVENT_GROUP_ID AS JSON_FEILD_EVENT_PARENTGROUPID COMMA \
                        "NULL" AS JSON_FIELD_NDSDRMATTRIBUTES COMMA \
                        DB_FIELD_EVENT_SYNP AS JSON_FIELD_EVENT_SYNOPSIS COMMA \
                        DB_FIELD_EVENT_SYNP AS JSON_FEILD_EVENT_SHORTSYNOPSIS COMMA \
                        "0" AS JSON_FEILD_EVENT_DELIVERYTYPE COMMA \
                        "0" AS JSON_FIELD_RESTARTAVAILABLE COMMA \
                        "0" AS JSON_FIELD_CATCHUPAVAILABLE COMMA \
                        "NULL" AS JSON_FIELD_OFFERIDLIST COMMA \
                        "0" AS JSON_FIELD_ISPLAYABLE COMMA \
                        DB_FIELD_EVENT_GROUP_ID AS JSON_FIELD_EVENT_SERIES_ID COMMA \
                        DB_FIELD_EVENT_GROUP_EXPIRY AS JSON_FIELD_EVENT_SERIES_ID_EXPIRY COMMA \
                        DB_FIELD_EVENT_GROUP_ID AS JSON_FIELD_EVENT_PUSH_ID COMMA \
                        DB_FIELD_EVENT_GROUP_EXPIRY AS JSON_FIELD_EVENT_PUSH_ID_EXPIRY COMMA \
                        "0" AS JSON_FIELD_EVENT_SOURCE COMMA \
                        "0" AS JSON_FIELD_EVENT_TYPE

enum JSON_EVENT_FIELD_INDEX
{
    JSON_FIELD_EVENT_INDEX_TRIPLET ,
    JSON_FIELD_EVENT_INDEX_EVENTID ,
    JSON_FIELD_EVENT_INDEX_CONTENTID ,
    JSON_FIELD_EVENT_INDEX_IDEXPIRY  ,
    JSON_FIELD_EVENT_INDEX_ADULT  ,
    JSON_FIELD_EVENT_INDEX_INSTANCEID ,
    JSON_FIELD_EVENT_INDEX_PARENTALRATING,
    JSON_FIELD_EVENT_INDEX_MEDIA,
    JSON_FIELD_EVENT_INDEX_USAGE,
    JSON_FIELD_EVENT_INDEX_TITLE,
    JSON_FIELD_EVENT_INDEX_GENRE,
    JSON_FIELD_EVENT_INDEX_SERVICE_ID,
    JSON_FIELD_EVENT_INDEX_DURATION,
    JSON_FIELD_EVENT_INDEX_GROUP_TYPE,
    JSON_FIELD_EVENT_INDEX_PARENT_GROUP_ID,
    JSON_FIELD_EVENT_INDEX_NDSDRMATTRIBUTES,
    JSON_FIELD_EVENT_INDEX_SYNOPSIS,
    JSON_FIELD_EVENT_INDEX_SHORT_SYNOPSIS,
    JSON_FIELD_EVENT_INDEX_DELIVERY_TYPE,
    JSON_FIELD_EVENT_INDEX_RESTART_AVAILABLE,
    JSON_FIELD_EVENT_INDEX_CATCHUP_AVAILABLE,
    JSON_FIELD_EVENT_INDEX_OFFERID_LIST,
    JSON_FIELD_EVENT_INDEX_IS_PLAYABLE,
    JSON_FIELD_EVENT_INDEX_SERIES_ID,
    JSON_FIELD_EVENT_INDEX_SERIES_ID_EXPIRY,
    JSON_FIELD_EVENT_INDEX_PUSH_ID,
    JSON_FIELD_EVENT_INDEX_PUSH_ID_EXPIRY,
    JSON_FIELD_EVENT_INDEX_SOURCE,
    JSON_FIELD_EVENT_INDEX_TYPE,

    /* Add new json index above this line */
    JSON_FIELD_EVENT_INDEX_BROADCAST_DATE_TIME,
    JSON_FIELD_EVENT_INDEX_LAST
};

/* Table name */
#define GENRE_TABLE_NAME       " GENRE "
#define INNER_JOIN              " INNER JOIN "
#define LEFT_JOIN              " LEFT JOIN "
#define GROUP_BY                " GROUP BY "
#define ASC_ORDER            "ASC"
#define DESC_ORDER           "DESC"
#define SORT_ORDER           "SORT_ORDER"

#define MAX_ERROR_LENGTH                    (128)
#define MAX_REGION_LENGTH                   (10)

#define MAX_SERVICE_ID_SUPPORTED           20
#define MAX_DEF_STRING_LENGTH               32

/* Change below values when ther is any change in serviceID static query bindings*/
#define SERVICE_ID_BIND_INDEX             (1)
#define SERVICE_TRIP_BIND_INDEX           (21)

#define MAX_SERVICE_GENRE_INFO_ID_LIST    (15u)
#define MAX_SERVICE_TYPE                    (35u)
#define CLIENT_ID_LENGTH                    (11u)
#define MAX_SERVICE_DELIVERY_TYPE          (4u)
#define MAX_GROUP_TYPE          (5u)
#define MAX_SOURCE_TYPE          (4u)

#define JSON_MAX_NUM_FILTER                 (6u)
#define CMDC_MAX_SEARCH_TYPE_LENGTH        (20u)

#define MAX_LOCATOR_STRING_LENGTH         (64)
#define MAX_FACET_STRING_LENGTH           (64)
#define INVALID_VALUE               (0xFF)


/* CMDC Service Request Param */
#define PARAM_CLIENT_ID                         "clientId"
#define PARAM_LANG                              "lang"
#define PARAM_SERVICE_LIST                      "serviceList"
#define PARAM_LOCATOR                           "locator"
#define PARAM_SKIP_INDEX                        "skipIndex"
#define PARAM_COUNT                             "count"
#define PARAM_REGION                            "region"
#define PARAM_IS_PURCHASABLE                    "isPurchable"
#define PARAM_CATALOGUE_ID                      "catalogueId"
#define PARAM_LOCALE                            "locale"
#define PARAM_SERVICE_DELIVERY_TYPE             "serviceDeliveryType"
#define PARAM_CURRENCY                          "currency"

#define PARAM_GENRE                             "genre"
#define PARAM_DATE_TIME                         "broadcastDateTime"
#define PARAM_PARENTAL_RATING                   "parentalRating"
#define PARAM_GROUP_ID                          "parentGroupId"
#define PARAM_IS_PLAYABLE                       "isPlayable"

#define COUNT_FOR_ALL_RECORDS_IN_DB             (-1)

#define PARAM_CAROUSEL                          "carousel"

#define PARAM_DELIVERY_TYPE                     "deliveryType"
#define PARAM_JUMP                              "jump"

/*Param Search Related macros*/
#define PARAM_SEARCH_CRITERION                  "searchCriterion"
#define PARAM_SEARCH_Q                          "q"
#define PARAM_SEARCH_QS                         "qs"


#define PARAM_SEARCH_BY_NAME_WITH_VALUE         "name~"
#define PARAM_SEARCH_BY_NAME                    "name"

#define PARAM_SEARCH_BY_DESCRIPTION_WITH_VALUE      "description~"
#define PARAM_SEARCH_BY_DESCRIPTION                 "description"

#define PARAM_SEARCH_BY_EVENTTITLE_WITH_VALUE       "title~"
#define PARAM_SEARCH_BY_EVENTTITLE                  "title"

#define PARAM_SEARCH_BY_SYNOPSIS_WITH_VALUE         "synopsis~"
#define PARAM_SEARCH_BY_SYNOPSIS                    "synopsis"

#define PARAM_SEARCH_BY_DEFAULT_SERVICE             "name"
#define PARAM_SEARCH_BY_DEFAULT_CONTENT             "title"

/*Param Config File Related macros*/
#define PARAM_CONFIG_LANG                   "lang"
#define PARAM_CONFIG_CLIENT_ID              "clientId"
#define PARAM_CONFIG_LOCALE                 "locale"
#define PARAM_CONFIG_PSET                   "pset"
#define PARAM_CONFIG_CATALOGUE_ID           "catalogueId"
#define PARAM_CONFIG_CURRENCY               "currency"

/*Param Sort Related macros*/
#define PARAM_SORT                          "sort"

#define PARAM_SORT_DIRECTION_ASC            '+'
#define PARAM_SORT_DIRECTION_DESC           '-'

#define PARAM_SORT_NAME                     "name"
#define PARAM_SORT_ALPHA                    "alpha"
#define PARAM_SORT_SERVICE                  "service"
#define PARAM_SORT_LCN                      "logicalChannelNumber"
#define PARAM_SORT_TYPE                     "type"
#define PARAM_SORT_TITLE                    "title"
#define PARAM_SORT_STARTTIME                "broadcastDateTime"
#define PARAM_SORT_GROUPORDER               "groupOrder"

/*Param Direction Related macros*/
#define PARAM_DIRECTION                     "direction"

#define PARAM_DIRECTION_FORWARD             "forward"
#define PARAM_DIRECTION_BACKWARD            "backward"

/*Param Filter Related macros*/
#define PARAM_FILTER                                "filter"

#define PARAM_FILTER_BY_GENRE                       "genre"
#define PARAM_FILTER_BY_GENRE_WITH_VALUE            "genre~"

#define PARAM_FILTER_BY_TYPE                        "type"
#define PARAM_FILTER_BY_TYPE_WITH_VALUE             "type~"

#define PARAM_FILTER_BY_ADULT                       "adult"
#define PARAM_FILTER_BY_ADULT_WITH_VALUE            "adult~"

#define PARAM_FILTER_BY_ADULT_FLAG_TRUE             "adult~true"
#define PARAM_FILTER_BY_ADULT_FLAG_FALSE            "adult~false"

#define PARAM_FILTER_BY_FTA                             "thirdPartyServices"
#define PARAM_FILTER_BY_THIRD_PARTY_WITH_VALUE        "thirdPartyServices~"

#define PARAM_FILTER_BY_THIRD_PARTY_FLAG_TRUE             "thirdPartyServices~true"
#define PARAM_FILTER_BY_THIRD_PARTY_FLAG_FALSE            "thirdPartyServices~false"

#define PARAM_FILTER_BY_DURATION_WITH_VALUE         "duration~"
#define PARAM_FILTER_BY_SERIESID_WITH_VALUE         "seriesId~"
#define PARAM_FILTER_BY_GROUPTYPE_WITH_VALUE        "groupType~"
#define PARAM_FILTER_BY_SOURCE_WITH_VALUE           "source~"

#define PARAM_CONTENT_FILTER_SOURCE_AS_LTV           "source~ltv"

/*JSON Rersponse Error Codes */
#define JSON_ERROR_CODE_DATA_UNAVAILABLE            "EDataUnavailable"
#define JSON_ERROR_CODE_BAD_REQUEST                 "EBadRequest"
#define JSON_ERROR_CODE_GENERAL_ERROR               "EGeneralError"
#define JSON_ERROR_CODE_MANDATORY_FIELD_MISSING     "EMissingParameter"

/*JSON Rersponse Error Description */
#define JSON_ERROR_DESC_DATA_UNAVAILABLE            "data unavailable"
#define JSON_ERROR_DESC_BAD_REQUEST                 " invalid parameter : "
#define JSON_ERROR_DESC_GENERAL_ERROR               " internal error "
#define JSON_ERROR_DESC_MANDATORY_FIELD_MISSING    " mandatory parameter missing "

/*JSON Rersponse Error Description Codes*/
#define JSON_ERROR_DESC_CODE_E1000            "E1000"
#define JSON_ERROR_DESC_CODE_E1001            "E1001"
#define JSON_ERROR_DESC_CODE_E1005            "E1005"
#define JSON_ERROR_DESC_CODE_E1010            "E1010"

#define INTERNAL_ERROR_SOURCE           "CMDC"
#define INTERNAL_ERROR_SOURCE_LEN       (4)

#define JSON_FIELD_ITEM_CMDC        "services"
#define JSON_FIELD_ITEM_SERVICE     "service"
#define JSON_FIELD_ITEM_CONTENT     "contents"
#define JSON_FIELD_ITEM_EVENT     "events"

#define SERIES_MASK             (0x02)
#define SERIES_SHIFT            1
#define PUSH_MASK           (0x04)
#define PUSH_SHIFT          2

#define GRPUP_TYPE_SHOW         "show"
#define GRPUP_TYPE_SERIES       "series"
#define GRPUP_TYPE_PRESENTATION "presentation"
#define GRPUP_TYPE_PUSH         "push"
#define GRPUP_TYPE_SPLITEVENT   "splitEvent"

#define MILLI_SECONDS_PER_SECOND (1000)
#define DEFAULT_COUNT (10)
#define CURRENT_DB_START_INDEX (0)
/* facet macros */

#define FACET_NAME_LENGTH                           64
#define FACET_VALUE_LENGTH                          64

#define PARAM_FACET                                 "facet"
#define PARAM_FACET_BROADCASTDATETIME               "broadcastDateTime~"

#define JSON_FACET_BROADCASTDATETIME                "broadcastDateTime"
#define JSON_FIELD_FACETS                           "facets"

#define DB_VALUE_BROADCASTDATETIME_STARTARRAY       "broadcastDateTime~startArray"
#define DB_VALUE_BROADCASTDATETIME_ENDARRAY         "broadcastDateTime~endArray"
#define DB_VALUE_BROADCASTDATETIME_START_END_ARRAY  "broadcastDateTime~start_end_Array"

#define DB_FIELD_FACET_NAME                         "facet_name"
#define DB_FIELD_FACET_VALUE                        "facet_value"
#define DB_FIELD_FACET_COUNT                        "facet_count"

static UBYTE *db_facet_fields[] = {
    DB_FIELD_FACET_NAME,
    DB_FIELD_FACET_VALUE,
    DB_FIELD_FACET_COUNT
};

enum DB_FACET_FIELD_INDEX
{
    DB_FIELD_FACET_INDEX_NAME,
    DB_FIELD_FACET_INDEX_VALUE,
    DB_FIELD_FACET_INDEX_COUNT
};

/*! @} */

typedef USHORT SQLITE_STATUS;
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
typedef enum CMDC_REQUEST_TYPE
{
    CMDC_REQ_TYPE_UNDEF,                 /**< Undefined request type */

    CMDC_REQ_TYPE_SERVICE,               /**< GET /cmdc/services */
    CMDC_REQ_TYPE_SERVICE_SCHEDULE,      /**< GET /cmdc/services/schedule/windowstart~end */
    CMDC_REQ_TYPE_CONTENT,               /**< GET /cmdc/content */
    CMDC_REQ_TYPE_SERVICE_RECOMMEND,     /**< GET /cmdc/recommend/{panel}/service/preference/recommend */

    CMDC_REQ_TYPE_LASTVALUE              /**< Last value in the enum */

} CMDC_REQUEST_TYPE;

typedef enum _CMDC_CONTENT_QUERY_TYPES_
{
    CMDC_CONTENT_QUERY_UNDEF                       =       0x0,
    CMDC_CONTENT_QUERY_STATIC_SINGLE_SID            =       0x00001,
    CMDC_CONTENT_QUERY_STATIC_MULTI_SID             =       0x00002,
    CMDC_CONTENT_QUERY_STATIC_MULTI_SID_BDT         =       0x00004,
    CMDC_CONTENT_QUERY_DYNAMIC                      =       0x01000,
    CMDC_CONTENT_QUERY_LAST
} CMDC_CONTENT_QUERY_TYPES;

typedef enum _CMDC_SERVICE_DELIVERY_VALUE_TYPE_
{
    CMDC_SERVICE_DELIVERY_TYPE_INVALID,

    CMDC_SERVICE_DELIVERY_TYPE_SATELITE,
    CMDC_SERVICE_DELIVERY_TYPE_MULTICAST,
    CMDC_SERVICE_DELIVERY_TYPE_CABLE,
    CMDC_SERVICE_DELIVERY_TYPE_ABR,

    CMDC_SERVICE_DELIVERY_TYPE_LASTVALUE              /**< Last value in the enum */

}CMDC_SERVICE_DELIVERY_VALUE_TYPE;

typedef enum _CMDC_CONTENT_GROUP_TYPE_
{
    CMDC_CONTENT_GROUP_TYPE_INVALID,

    CMDC_CONTENT_GROUP_TYPE_SHOW,
    CMDC_CONTENT_GROUP_TYPE_SERIES,
    CMDC_CONTENT_GROUP_TYPE_PRESENTATION,
    CMDC_CONTENT_GROUP_TYPE_PUSH,
    CMDC_CONTENT_GROUP_TYPE_SPLITEVENT,

    CMDC_SERVICE_GROUP_TYPE_LASTVALUE              /**< Last value in the enum */

}CMDC_CONTENT_GROUP_TYPE;

typedef enum _CMDC_CONTENT_SOURCE_TYPE_
{
    CMDC_CONTENT_SOURCE_TYPE_INVALID,

    CMDC_CONTENT_SOURCE_TYPE_VOD,
    CMDC_CONTENT_SOURCE_TYPE_LTV,
    CMDC_CONTENT_SOURCE_TYPE_WIDGET,
    CMDC_CONTENT_SOURCE_TYPE_GROUP,

    CMDC_SERVICE_SOURCE_TYPE_LASTVALUE              /**< Last value in the enum */

}CMDC_CONTENT_SOURCE_TYPE;

typedef enum _JSON_STRING_MATCH_TYPE_
{
    CMDC_STRING_MATCH_NOT_STRING   = 0,    /**< parameter is not a string */

    CMDC_STRING_MATCH_EXACT        = 1,    /**< match string exactly */
    CMDC_STRING_MATCH_PREFIX       = 2,    /**< match prefix */
    CMDC_STRING_MATCH_ANY          = 3,    /**< match anywhere in the string */

    CMDC_STRING_MATCH_LAST_VALUE   = 4

} CMDC_STRING_MATCH_TYPE;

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

/*Order/position of columns in static content query*/
enum SQL_EVENT_QUERY_FIELD_INDEX
{
    DB_FIELD_E_MY_ROW_ID,
    DB_FIELD_E_EVENT_ID,
    DB_FIELD_E_NAME,
    DB_FIELD_E_EVENT_GENRES,
    DB_FIELD_E_DURATION,
    DB_FIELD_E_SYNOPSIS,
    DB_FIELD_E_FLAGS,
    DB_FIELD_E_PARENTALRATING,
    DB_FIELD_E_CONTENTID,
    DB_FIELD_E_INSTANCEID,
    DB_FIELD_E_MEDIA,
    DB_FIELD_E_GROUP_TYPE,
    DB_FIELD_E_GROUP_ID,
    DB_FIELD_E_GROUP_EXPIRY_DATE,

    DB_FIELD_E_LAST_ITEM,
};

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

typedef struct _QUERY_OFFSETS_
{
    SHORT offset_1;
    SHORT count_1;
    SHORT offset_2;
    SHORT count_2;
} QUERY_OFFSETS;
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


/*! \ingroup DPA_structs
 * @{
 */

typedef struct _CMDC_EVENT_TIME_PERIOD_
{
    ULONG window_start_time;   /**< Earliest time in the period, ms since EPOCH. */
    ULONG window_end_time;     /**< Latest time in the period, ms since EPOCH. */
}CMDC_EVENT_TIME_PERIOD;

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

typedef struct _CMDC_CONTENT_FILTER_
{
    USHORT group_type;
    ULONG duration;
    USHORT series_id;
    USHORT source;
} CMDC_CONTENT_FILTER;  /** content specific filter params*/

typedef struct _CMDC_REQUEST_FILTER_
{
    CMDC_REQUEST_FILTER_TYPE tag; /**< Tags the filter union. */
    CMDC_STRING_MATCH_TYPE match_type; /**< string match type */
    union
    {
    CMDC_SERVICE_TYPE_INFO_LIST service_type_info;    /**< Service type to match. */
    CMDC_SERVICE_GENRE_INFO_ID_LIST genre_list_type;
    CMDC_CONTENT_FILTER content_filter;
        bool adult_filter;                              /* Adult_filter either true or false */
        bool third_party_service_filter;              /* 3rd Party Service either true or false */
        bool val_bool;                                  /**< any bool value for match */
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
 *  \brief  CMDC_CONTENT_REQUEST : request params specific to content listing
 */
typedef struct _CMDC_CONTENT_REQUEST_
{
    USHORT parental_rating;
    USHORT group_id;
    ULONG start_time;
    ULONG end_time;
    USHORT genre;
    USHORT sub_genre;
    UBYTE *jump_str;
} CMDC_CONTENT_REQUEST;

/*!
 *  \brief  FACET_REQUEST : Event BroadcastDateTime
 */
typedef struct _FACET_BROADCAST_DATETIME_
{
    unsigned long long start_time;
    unsigned long long end_time;
} FACET_BROADCAST_DATETIME;
/*!
 *  \brief  FACET_REQUEST : facet list param
 */
typedef struct _FACET_REQUEST_
{
    FACET_BROADCAST_DATETIME *date_time;
    USHORT broadcastDateTime_count;
    BOOLEAN facet_flag;
} FACET_REQUEST;

typedef struct _CMDC_LOCATOR_INTR_
{
    SHORT start_idx;
    SHORT lcn;
    SHORT total_count;
    unsigned long long service_triplet;
} CMDC_LOCATOR_INTR;


typedef struct _SERVICE_ID_AND_TRIPLET_INFO_
{
    unsigned long long service_triplet[MAX_SERVICE_ID_SUPPORTED];
    UBYTE service_id_list[MAX_SERVICE_ID_SUPPORTED][MAX_DEF_STRING_LENGTH];
    USHORT service_id_count;
} SERVICE_ID_AND_TRIPLET_INFO ;


/*!
 *  \brief  CMDC_SERVICE_PARAMS : service and schedule list params
 */
typedef struct _CMDC_REQUEST_
{
    CMDC_REQUEST_FILTER filters[JSON_MAX_NUM_FILTER];       /**< array of filters */
    CMDC_SEARCH_CRITERIA search_criteria;
    CMDC_SORT_ORDER sort_order;
    CMDC_SORT_DIRECTION direction;
    CMDC_SERVICE_DELIVERY_VALUE_TYPE service_delivery_type;
    SERVICE_ID_AND_TRIPLET_INFO triplet_srv_id_info;
    CMDC_LOCATOR_INTR   loc;
    UBYTE service_ids[MAX_SERVICE_ID_SUPPORTED][MAX_DEF_STRING_LENGTH];                            /**< array to service Id */
    ULONG locator_uri;                                      /**< locator global uri */
    USHORT filter_count;                                  /**< No of filters received from URI*/
    USHORT count;                                         /**< requested number of entries */
    USHORT offset;                                        /**< offset to begin (skipIndex)*/
    UBYTE *service_id_list;
    UBYTE *serv_ref_triplet;
    UBYTE *lang;
    UBYTE *region;
    UBYTE *locale;
    UBYTE *catalogue_id;
    UBYTE *currency;
    UBYTE *client_id;
    void *pset;                                             /* To be verified */
    BOOLEAN is_playable;
    BOOLEAN is_genre;
    BOOLEAN is_carousel;
    CMDC_CONTENT_REQUEST content_list;/** for content listing*/
    FACET_REQUEST facet_list;
} CMDC_REQUEST;

/** VWS JSON callback Parameters */
typedef struct _CMDC_JSON_RESPONSE_CBK_
{
    JSON_RESPONSE_CB json_resp_cbk;
    CMDC_EVENT_TIME_PERIOD event_time;
    CMDC_SORT_DIRECTION direction;
    SYSTEM_STATUS cb_status;
    unsigned long long service_triplet;
    ULONG event_id;
    SHORT skip_index;
    SHORT locator_index;
    UBYTE service_id[MAX_DEF_STRING_LENGTH];
    SERVICE_ID_AND_TRIPLET_INFO *triplet_srv_id_ptr;
    CMDC_REQUEST_TYPE req_type;
    BOOLEAN facet_flag;
    BOOLEAN execute_cmdc_request;
} CMDC_JSON_RESPONSE_CBK;

/* CMDC Json Error Parameters*/
typedef struct _CMDC_JSON_ERROR_PARAMS_
{
    USHORT http_code;
    UBYTE error_code[20];
    UBYTE error_source[128];
    UBYTE error_desc[256];
} CMDC_JSON_ERROR_PARAMS;

/* Validate Locator params*/
typedef struct _CMDC_PARAMS_
{
    UBYTE *sql_stmt;
    UBYTE *sql_cond_stmt;
    CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk;
    CMDC_REQUEST *cmdc_req_params;
    CMDC_REQUEST_TYPE req_type;
    UBYTE *error_param;
} CMDC_PARAMS;

typedef struct event_system_flag_t
{
    UBYTE free_CA_mode_enabled                   :1;
    UBYTE adult_available                        :1;
    UBYTE reserve                                :6;
} EVENT_SYSTEM_FLAG;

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
*  Function Name : DPA_JSON_GetServIDFromServTriplet
*****************************************************************************/
/*!
*  \brief          An interface to get the serviceID from service triplet from service DB.
*
*  \param[IN]    unsigned long long serv_triplet
*                       UBYTE *service_id
*
*  \param[OUT]
*
*
*  \return          DPA_STATUS_OK - Upon success.
*                       DP_API_STATUS_INVALID_PARAMETER - On invalid parameter
*                       DPA_STATUS_NOT_OK - Otherwise.
*
*  \pre            DP should be initialized.
*
*  \post            Service ID for triplet is fetched from DB
*
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetServIDFromServTriplet(unsigned long long serv_triplet,
                                                        UBYTE *service_id);

/******************************************************************************
*  Function Name : DPA_JSON_GetContentWithStaticQuery
*****************************************************************************/
/*!
*  \brief          An interface to get the content information for queries based on query Parameters with static SQL queries.
*
*  \param[IN]      CMDC_JSON_RESPONSE_CBK *
*  \param[IN]      CMDC_REQUEST *
*  \param[IN]      CMDC_CONTENT_QUERY_TYPES
*
*  \param[OUT]
*
*
*  \return           DPA_STATUS_OK - Upon success.
*                       DP_API_STATUS_INVALID_PARAMETER - On invalid parameter
*                       DPA_STATUS_NOT_OK - Otherwise.
*
*  \pre            DP should be initialized.
*
*  \post           Content List is fetched from DB.
*
*****************************************************************************/

SYSTEM_STATUS DPA_JSON_GetContentWithStaticQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                    CMDC_REQUEST *cmdc_req_params,CMDC_CONTENT_QUERY_TYPES content_req_type);

/******************************************************************************
*  Function Name : DPA_JSON_GetContentRespForSchedQuery
*****************************************************************************/
/*!
*  \brief          An interface to get the schedule information for queries for given list of services
*
*  \param[IN]      CMDC_JSON_RESPONSE_CBK *
*
*
*  \param[OUT]
*
*
*  \return         DPA_STATUS_OK - Upon success.
*                  DPA_STATUS_NOT_OK - Otherwise.
*
*  \pre            DP should be initialized.
*
*  \post           Query Event DB to get schedule details
*
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetContentRespForSchedQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk);

/******************************************************************************
 *  Function Name : DPA_JSON_GetServiceTriplets
 *****************************************************************************/
 /*!
 *  \brief          An interface to get service triplet from service ID given.
 *
 *  \param[IN]      cmdc_req_params - the data provider request strucutre
 *
 *  \param[OUT]
 *
 *
 *  \return         DPA_STATUS_OK - Upon success.
 *                  DPA_STATUS_NOT_OK - Otherwise.
 *
 *  \pre            DP should be initialized.
 *
 *  \post          List of service Triplet available for the given service ID.
 *
 *****************************************************************************/

SYSTEM_STATUS DPA_JSON_GetServiceTriplets(CMDC_REQUEST *cmdc_req_params);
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

SYSTEM_STATUS DPA_JSON_GetCMDCServiceList(DPA_JSON_REQUEST_PARAMS *request_params);

/*****************************************************************************
 *  Function Name : DPA_JSON_ExecuteServiceSQLQuery
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExecuteServiceSQLQuery(const UBYTE* service_query,
                    CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk,
                    UBYTE *error_param);

/*****************************************************************************
 *  Function Name : DPA_JSON_GetScheduleList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetScheduleList(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk);

/*****************************************************************************
 *  Function Name : DPA_JSON_PrepareStaticServiceQueryForContent
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_PrepareStaticServiceQueryForContent(void);

/*****************************************************************************
 *  Function Name : DPA_JSON_GetContentList
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetContentList(DPA_JSON_REQUEST_PARAMS *request_params);

/*****************************************************************************
 *  Function Name : DPA_JSON_ExecuteEventSQLQuery
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExecuteEventSQLQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                    UBYTE *event_query);

 SYSTEM_STATUS DPA_JSON_ExecuteFacetQuery(const UBYTE* facet_query,
                                         CMDC_JSON_RESPONSE_CBK* cmdc_json_cbk,
                                         UBYTE *error_param);

/*****************************************************************************
 *  Function Name : DPA_JSON_CMDC_ComposeJsonError
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_CMDC_ComposeJsonError(VWS_JSON_Context_t *json_resp,
                                            SYSTEM_STATUS cmdc_err_status,
                                            UBYTE *error_source);

/*****************************************************************************
 *  Function Name : DPA_JSON_ExecuteContentSQLQuery
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
 SYSTEM_STATUS DPA_JSON_ExecuteContentSQLQuery(CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                                                                     UBYTE *event_query,
                                                                     UBYTE *error_param);

/*****************************************************************************
 *  Function Name : DPA_JSON_ExecuteValidatorQuery
 *****************************************************************************/
 /*!
 *  \brief
 *
 *  \param[IN]
 *
 *  \param[IN]
 *
 *  \param[OUT]
 *
 *
 *  \return
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_ExecuteValidatorQuery(UBYTE *locator_query,
                                             USHORT *loc_cnt,
                                             UBYTE *error_param,
                                             CMDC_REQUEST_TYPE req_type);
/******************************************************************************
*  Function Name : DPA_JSON_PreparePreDefineCMDCContentQuery
*****************************************************************************/
/*!
*  \brief          An interface to prepare the content SQL Queries.
*
*  \param[IN]
*
*  \param[OUT]
*
*
*  \return         DPA_STATUS_OK - Upon success.
*                  DPA_STATUS_NOT_OK - Otherwise.
*
*  \pre            DP should be initialized.
*
*  \post           Content queries are prepared
*
*****************************************************************************/

SYSTEM_STATUS GetScheduleParametersForEventRequest(DPA_JSON_REQUEST_PARAMS *request_params,
                                            CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                                            UBYTE *error_param);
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

/******************************************************************************
*  Function Name : DPA_JSON_FrameContentResp
*****************************************************************************/
/*!
*  \brief
*  \param[IN]
*
*  \param[OUT]
*
*
*  \return         DPA_STATUS_OK - Upon success.
*                  DPA_STATUS_NOT_OK - Otherwise.
*
*  \pre            DP should be initialized.
*
*  \post
*
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_FrameContentResp( sqlite3_stmt *prepared_stmt,
                        CMDC_JSON_RESPONSE_CBK *cmdc_json_cbk,
                        unsigned long long start_day_in_epouch);


/******************************************************************************
*  Function Name : DPA_JSON_GetDeliveryParamsForService
*****************************************************************************/
/*!
*  \brief
*  \param[IN]       VWS_JSON_Context_t *json - VWS JSON Serialising context
*  \param[IN]       unsigned long long service_triplet - Triplet of the service to fecth the delivery params
*
*  \param[OUT]
*
*
*  \return         DPA_STATUS_OK - Upon success.
*                  DPA_STATUS_NOT_OK - Otherwise.
*
*  \pre            DP should be initialized.
*
*  \post
*
*****************************************************************************/
SYSTEM_STATUS DPA_JSON_GetDeliveryParamsForService( VWS_JSON_Context_t *json, unsigned long long service_triplet);

/******************************************************************************
 *  Function Name : DPA_JSON_GetRecommendList
 *****************************************************************************/
 /*!
 *  \brief          An interface to get service recommedation list
*                    from Database.
 *
 *  \param[IN]      request_params - the data provider request structure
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
SYSTEM_STATUS DPA_JSON_GetRecommendList(DPA_JSON_REQUEST_PARAMS *request_params);

#endif /* _DPA_JSON_CMDC_H */

