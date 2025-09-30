/*****************************************************************************
*  Copyright(c) 2021  : Synamedia Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in Synamedia Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Data Provider
*  Task/Module Name    : middleware-channels
*  File Name           : dpa_json_mw_channels.h
*  Author              : vnagamai
*  Originated          : 22-Feb-2021
*
*  Description         : getting channels info from db_service.db
*
******************************************************************************/

#ifndef _DPA_JSON_MW_CHANNELS_H_
#define _DPA_JSON_MW_CHANNELS_H_

#define JSON_STRING_LCN                     "lcn"
#define JSON_STRING_SURROUNDING_COUNT       "surroundingCount"
#define JSON_STRING_CAROUSEL                "carousel"
#define JSON_STRING_DIRECTION               "direction"
#define JSON_STRING_SERVICE_TYPE            "serviceTypes"
#define JSON_STRING_GENREID                 "genreId"
#define JSON_STRING_CLOSE_MATCH             "closeMatch"
#define JSON_STRING_OFFSET_FROM_LCN         "offsetFromLcn"
#define JSON_STRING_EVENTS_LIMIT            "eventsLimit"
#define JSON_STRING_START_TIME              "startTime"
#define JSON_STRING_APP_URI                 "uri"
#define JSON_STRING_SERVICE_IN_ACTIVE_PROFILE "serviceInActiveProfile"

#define CHANNELS_FILTER_STR_TRUE            "true"
#define CHANNELS_FILTER_STR_TRUE_LENGTH     4

#define CHANNELS_DEFAULT_SURROUNDING_COUNT  1
#define CHANNELS_DEFAULT_OFFSET_FROM_LCN    1
#define CHANNELS_DEFAULT_DIRECTION          "both"
#define CHANNELS_DEFAULT_IS_CAROUSEL        true
#define CHANNELS_DEFAULT_CLOSE_MATCH        true
#define CHANNELS_DEFAULT_LCN                0
#define CHANNELS_DEFAULT_SERVICE_IN_ACTIVE_PROFILE  false

#define JSON_FLD_ITEMS                      "items"
#define JSON_FLD_CHANNEL_LOGO               "channelLogo"
#define JSON_FLD_ID                         "id"
#define JSON_FLD_CHANNEL_NAME               "name"
#define JSON_FLD_CHANNEL_NUMBER             "logicalChannelNumber"
#define JSON_FLD_CHANNEL_TYPE               "channelType"
#define JSON_FLD_TITLE                      "title"
#define JSON_FLD_START_TIME                 "stTim"
#define JSON_FLD_DURATION                   "dur"
#define JSON_FLD_PARENTAL_RATING            "parRat"
#define JSON_FLD_IS_HD                      "HD"
#define JSON_FLD_IS_4K                      "4K"
#define JSON_FLD_IS_APP                     "isApp"
#define JSON_FLD_APP_ID                     "appId"


typedef struct _QUERY_LOCATOR_FLAGS_
{
    unsigned int is_carousel : 1;
    unsigned int close_match : 1;
    unsigned int is_count_query : 1;
    unsigned int is_lcn_index_query : 1;
    unsigned int service_in_active_profile : 1;
} QUERY_LOCATOR_FLAGS;

typedef struct _QUERY_LOCATOR_INFO_
{
    USHORT total_items;
    USHORT lcn_index;
    USHORT limit;
    USHORT offset;
    USHORT surrounding_count;
    USHORT offset_from_lcn;
    UBYTE direction[DPA_TEMP_STRING_LENGTH_8B];
    QUERY_LOCATOR_FLAGS query_flags;
    USHORT events_limit;
} QUERY_LOCATOR_INFO;

typedef struct _MW_REQ_CHANNELS_REQUEST_PARAMS_
{
    QUERY_LOCATOR_INFO query_locator_info;
    DPA_JSON_REQUEST_PARAMS* url_query_params;
    UBYTE service_type[DPA_TEMP_STRING_LENGTH_256B];
    USHORT lcn;
    USHORT filter_lcn_range;
} MW_REQ_CHANNELS_REQUEST_PARAMS;

typedef struct _MW_CONTENT_INSTANCE_REQ_INFO_
{
    REF_CONTENT_INSTANCE_REQ_PARAMS *params;
    DVB_EVENT_REF event_ref;
    ULONG series_id;
    BOOLEAN is_hd;
    BOOLEAN is_4K;
} MW_CONTENT_INSTANCE_REQ_INFO;

SYSTEM_STATUS DPA_JSON_MiddlewareApi_GetChannelsList(
                        DPA_JSON_REQUEST_PARAMS *request_params);

SYSTEM_STATUS DPA_JSON_MiddlewareApi_GetEvents(
                        DPA_JSON_REQUEST_PARAMS *request_params);

#endif /* _DPA_JSON_MW_CHANNELS_H_ */
