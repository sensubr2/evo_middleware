/*
   Copyright (c) NDS Limited 2011

   P R O P R I E T A R Y & C O N F I D E N T I A L

   The copyright of this code and related documentation together with
   any other associated intellectual property rights are vested in
   NDS Limited and may not be used except in accordance with the terms
   of the licence that you have entered into with NDS Limited.
   Use of this material without an express licence from NDS Limited
   shall be an infringement of copyright and any other intellectual
   property rights that may be incorporated with this material.
*/

#include "cmdc_api_common.h"
#include "cmdc_api_pb.h"
#include "cmdc_internal.h"
#include "cmdc_parambag.h"
#include "cmdc_urlgeneratorconfig.h"
#include "cmdc_stringtoval.h"
#include "cmdc_v2optionalparaminfo.h"
#include "cmdc_property.h"

static CMDC_Request_Param_Config_t optionaParamInfo[CMDC_API_FILTER_LAST] =
{
    {
        (uint32_t)CMDC_API_FILTER_S_PROFILE_ID,
        (uint8_t *)"&clientId=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLNG_LANGUAGE,
        (uint8_t *)"&lang=",
        CMDC_FILTER_PARAM_TYPE_SYSLANG,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_CATALOGUE_ID,
        (uint8_t *)"&catalogueId=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_ADULT,
        (uint8_t *)"&filter=adult~",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_PARENTAL_RATING,
        (uint8_t *)"&parentalRating=",              /* CQ 1141811 */
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_DIRECTION,
        (uint8_t *)"&direction=",
        CMDC_FILTER_PARAM_TYPE_ENUM,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_SKIP_INDEX,
        (uint8_t *)"&skipIndex=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_COUNT,
        (uint8_t *)"&count=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_SOURCE,
        (uint8_t *)"&filter=source~",
        CMDC_FILTER_PARAM_TYPE_BITFIELD,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_COUNTRY,
        (uint8_t *)"&filter=productionLocation~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_COLLAPSING_LOCATOR,
        (uint8_t *)"&collapsingLocator=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        /* For content-media request alone this is &classification */
        (uint32_t)CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID,
        (uint8_t *)"&classificationId=",
        CMDC_FILTER_PARAM_TYPE_SYSLOC,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_EXPANDED,
        (uint8_t *)"&expanded=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_CLASSIFICATION_DISPLAYNAME,
        (uint8_t *)"",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_CLASSIFICATION_QUERYPARAMETER,
        (uint8_t *)"",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
        (uint8_t *)"/ContentId",
        CMDC_FILTER_PARAM_TYPE_SYSLOC,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,
        (uint8_t *)"~",
        CMDC_FILTER_PARAM_TYPE_SYSLOC,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_CONTENT_SIZE,
        (uint8_t *)"&contentSize=",
        CMDC_FILTER_PARAM_TYPE_ENUM,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_PRODUCT_RETRIEVAL_TYPE,
        (uint8_t *)"&product=",
        CMDC_FILTER_PARAM_TYPE_ENUM,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,
        (uint32_t)CMDC_API_FILTER_SYSLOC_DEFAULT_PRODUCT_CLASSIFICATION_ID,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID,
        (uint8_t *)"&parentGroupId=",
        CMDC_FILTER_PARAM_TYPE_SYSLOC,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_MEMBER_NUM,
        (uint8_t *)"/MemberNumber/",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLOC_CHANNEL,
        (uint8_t *)"&filter=channel~",
        CMDC_FILTER_PARAM_TYPE_CHANNEL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_BROADCASTER,
        (uint8_t *)"&filter=broadcaster~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_GENRE,
        (uint8_t *)"&genre=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_STAR_RATING,
        (uint8_t *)"&starRating=", /* CQ 1146832 */
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_VIDEO_FORMAT,
        (uint8_t *)"&filter=videoFormat~",
        CMDC_FILTER_PARAM_TYPE_ENUM,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
        (uint8_t *)"&broadcastDateTime=",/* CQ 01148986 */
        CMDC_FILTER_PARAM_TYPE_SYSTIME,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,
        (uint8_t *)"~",
        CMDC_FILTER_PARAM_TYPE_SYSTIME,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME,/*Need to be handled in special case so no use of this data*/
        (uint8_t *)"",
        CMDC_FILTER_PARAM_TYPE_SYSTIME,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_END_DATE_TIME,
        (uint8_t *)"",
        CMDC_FILTER_PARAM_TYPE_SYSTIME,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_DURATION,
        (uint8_t *)"&filter=duration~",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_YEAR_OF_RELEASE_START,
        (uint8_t *)"&filter=yearOfRelease~",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_I_YEAR_OF_RELEASE_END,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_YEAR_OF_RELEASE_END,
        (uint8_t *)"~",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_I_YEAR_OF_RELEASE_START,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_PRICE_TYPE_FILTER,
        (uint8_t *)"&tariff=",
        CMDC_FILTER_PARAM_TYPE_ENUM,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_FACET_TYPE,/*Need to be handled in special case so no use of this data*/
        (uint8_t *)"&facetType=",
        CMDC_FILTER_PARAM_TYPE_BITFIELD,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_COMMA
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLOC_DEFAULT_PRODUCT_CLASSIFICATION_ID,
        (uint8_t *)"~",
        CMDC_FILTER_PARAM_TYPE_SYSLOC,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_I_PRODUCT_RETRIEVAL_TYPE,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_SEARCH_STRING,
        (uint8_t *)"~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_I_SEARCH_FIELD_TYPE,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_SEARCH_FIELD_TYPE,
        (uint8_t *)"",
        CMDC_FILTER_PARAM_TYPE_BITFIELD,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,
        (uint32_t)CMDC_API_FILTER_S_SEARCH_STRING,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_COMMA
    },
    {
        (uint32_t)CMDC_API_FILTER_S_LOCATOR,
        (uint8_t *)"&locator=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_SEASON_NUMBER,
        (uint8_t *)"&filter=seasonNumber~",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_EPISODE_NUMBER,
        (uint8_t *)"&filter=episodeNumber~",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_KEYWORD,
        (uint8_t *)"&filter=keyword~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_AUDIO_TYPE,
        (uint8_t *)"&filter=audioType~",
        CMDC_FILTER_PARAM_TYPE_ENUM,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_ASPECT_RATIO,
        (uint8_t *)"&filter=aspectRatio~",
        CMDC_FILTER_PARAM_TYPE_ENUM,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_CATCH_UP,
        (uint8_t *)"&filter=catchUp~",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_RESTART,
        (uint8_t *)"&filter=restart~",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_CONTENT_USAGE_CLASSIFICATION_TYPE,
        (uint8_t *)"&filter=usage~",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_GROUP_TYPE,
        (uint8_t *)"&filter=groupType~",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_EXCLUDE_GROUP,
        (uint8_t *)"&excludeGroups=",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLNG_AUDIO_LANGUAGE,
        (uint8_t *)"&filter=audioLanguage~",
        CMDC_FILTER_PARAM_TYPE_SYSLANG,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLNG_SUBTITLE_LANGUAGE,
        (uint8_t *)"&filter=subtitleLanguage~",
        CMDC_FILTER_PARAM_TYPE_SYSLANG,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLOC_PRODUCT_ID,
        (uint8_t *)"/ProductId",
        CMDC_FILTER_PARAM_TYPE_SYSLOC,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_CLIENT_TYPE,
        (uint8_t *)"&clientType=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_COUPON_ID,
        (uint8_t *)"/CouponId/",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_COMMUNICATION_ID,
        (uint8_t *)"/CommunicationID/",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLOC_PRODUCT_PROPOSAL_ID,
        (uint8_t *)"/ProductId/",
        CMDC_FILTER_PARAM_TYPE_SYSLOC,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I64_PRODUCT_PRICE,
        (uint8_t *)"&price=",
        CMDC_FILTER_PARAM_TYPE_INT64,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {   /*
           According to current implementation, API_MDM_FILTER_TYPE_CLASSIFICATION_ID filter property 
           in MDM is mapped to CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID filter in CMDC, Refer
           MDM_MDA_MapMDMFilterPropToCMDCFilterProp() in mdm_mda_cmdc.c. As a result of this difference 
           in current implementation, when classificationID filter is set by EPG it will be mapped to
           parent-classificationID in CMDC for an MDM query with classificatioID as optional parameter
           even though there is an entry for CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID in optional 
           prameter info array here , Please refer CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID above.
           To overcome this we use the CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID entry here as
           classification ID entry by changing the prefix string to "&classificationId=". This change
           will not affect any other functionality in current implemenation as this below code is never
           used either by GSA or MDM query.The below change needs to be changed from top to bottom 
           especially the mapping in MDM as well as the usage of CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID
           in CMDC accordingly, if both classification ID and parent-classification ID are to be passed 
           together as optional parameters from MDM.
        */
        /*
           As per the latest spec from CMDC,ARCH-ICD-194-CMDCv2 Application API_ver2.source, section 8.3.1,
           changing the prefix string as "ancestralClassificationId"
        */
        (uint32_t)CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID,
        (uint8_t *)"&ancestralClassificationId=",
        CMDC_FILTER_PARAM_TYPE_SYSLOC,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_COLLAPSE,
        (uint8_t *)"&collapse=",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_OTHER_IDENTIFIER,
        (uint8_t *)"&otherIdentifier=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_JUMP,
        (uint8_t *)"&jump=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_WRAP,
        (uint8_t *)"&wrap=",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_SERVICE_TYPE,
        (uint8_t *)"&serviceType=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_NAME,
        (uint8_t *)"&filter=name~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_DESCRIPTION,
        (uint8_t *)"&filter=description~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_EVENT_COUNT,
        (uint8_t *)"&eventCount=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_OFFER_ID,
        (uint8_t *)"&offerId=",
        CMDC_FILTER_PARAM_TYPE_UINT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_CURRENCY,
        (uint8_t *)"&currency=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_CA_SYSTEM_ID,
        (uint8_t *)"&caSystemId=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_VERSION,
        (uint8_t *)"&version=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE,
        (uint8_t *)"",
        CMDC_FILTER_PARAM_TYPE_ENUM,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_I_SEARCH_FIELD_TYPE,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_IS_PURCHASABLE,
        (uint8_t *)"&isPurchasable",
        CMDC_FILTER_PARAM_TYPE_NO_VALUE, /*! <@brief - Only keyword string(flag) '&isPurchasable' is appended if CMDC_API_BOOLEAN_TRUE is set . If CMDC_API_BOOLEAN_FALSE is set filter is ignored */
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_IS_PLAYABLE,
        (uint8_t *)"&isPlayable",
        CMDC_FILTER_PARAM_TYPE_NO_VALUE, /*! <@brief - Only keyword string(flag) '&isPurchasable' is appended if CMDC_API_BOOLEAN_TRUE is set . If CMDC_API_BOOLEAN_FALSE is set filter is ignored */
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_PROVIDER_GROUP_ID,
        (uint8_t *)"&filter=providerGroupId~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_TITLE_SORT,
        (uint8_t *)"&filter=titleSort~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_DEVICE_TYPE,
        (uint8_t *)"/",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_CLIENT_ID,
        (uint8_t *)"&clientId=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_CLASSIFICATION_TYPE,
        (uint8_t *)"&filter=type~",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_REGION_ID,
        (uint8_t *)"&region=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_DELIVERY_TYPE,
        (uint8_t *)"&deliveryType=",
        CMDC_FILTER_PARAM_TYPE_ENUM,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_LOCATION_ID,
        (uint8_t *)"/",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_CLASSIFICATION_KEY,
        (uint8_t *)"&filter=classificationKeys~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_SERVICE_GENRE,
        (uint8_t *)"&filter=genre~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_PRODUCTION_YEAR_START, /* CQ 1149482, CQ 1148986 */
        (uint8_t *)"&productionYear=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_I_PRODUCTION_YEAR_END,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_PRODUCTION_YEAR_END, /* CQ 1149482, CQ 1148986 */
        (uint8_t *)"~",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_I_PRODUCTION_YEAR_START,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLOC_SERVICE_LIST,
        (uint8_t *)"&serviceList=",
        CMDC_FILTER_PARAM_TYPE_SYSLOC,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_COMMA
    },
    {
        (uint32_t)CMDC_API_FILTER_I_CHUNK_INDEX,
        (uint8_t *)"&chunkIndex=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_CAROUSEL,
        (uint8_t *)"&carousel=",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_MARKETING_TARGET,
        (uint8_t *)"&marketingTarget=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_SYSLNG_AUDIO_OR_SUBTITLE_LANGUAGE, /* This is a temporary fix to Logical OR */
        (uint8_t *)"&filter=audioLanguage~",                         /* filtering as this is now only aplicable */
        CMDC_FILTER_PARAM_TYPE_SYSLANG,                              /* to audio and subtitle language */
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_FACET_COUNT,
        (uint8_t *)"&facetCount=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_FACET_SORT,
        (uint8_t *)"&facetSort=",
        CMDC_FILTER_PARAM_TYPE_ENUM,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_FACET_TEXT,
        (uint8_t *)"",
        CMDC_FILTER_PARAM_TYPE_BITFIELD,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_TIME_REGION,
        (uint8_t *)"",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_NCID_MASK,
        (uint8_t *)"&ncid=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_PANEL,
        (uint8_t *)"&panel=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_SERIES_ID,
        (uint8_t *)"&filter=seriesId~",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    /** content-rating filter at present is part of requestURI filter. If it is
     * made as optional filter, following struct might undergo some change.
     */
    {
        (uint32_t)CMDC_API_FILTER_I_CONTENT_RATING,
        (uint8_t *)"&rating=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_OFFSET,
        (uint8_t *)"&offset=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },/** As per wp2664, isEntitled filter will be used for the content request for
    	* entitlement filtering.
    	*/
    {
        (uint32_t)CMDC_API_FILTER_B_IS_ENTITLED,
        (uint8_t *)"&isEntitled",
        CMDC_FILTER_PARAM_TYPE_NO_VALUE,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_FILTER_IS_ENTITLED,
        (uint8_t *)"&filter=entitled~",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_LOCALE,
        (uint8_t *)"&locale=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_CONTRIBUTOR_ID,
        (uint8_t *)"&filter=contributorId~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_CA_PARAMETER_NAME,
        (uint8_t *)"&caParameter=",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_SERVICE_DELIVERY_TYPE,
        (uint8_t *)"&serviceDeliveryType=",
        CMDC_FILTER_PARAM_TYPE_ENUM,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_CATCHUP_AVAILABALE,
        (uint8_t *)"&catchupAvailable=",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_LABEL_COUNT,
        (uint8_t *)"&labelCount=",
        CMDC_FILTER_PARAM_TYPE_INT,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_LIKE_OR_DISLIKE_CONTENT,
        (uint8_t *)"&like=",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_HAS_PARENT_GROUP,
        (uint8_t *)"&hasParentGroup=",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_S_CLASSIFICATION_SEARCH,
        (uint8_t *)"~",
        CMDC_FILTER_PARAM_TYPE_SYSSTR,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_PRE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_FIELD_TYPE,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_FIELD_TYPE,
        (uint8_t *)"",
        CMDC_FILTER_PARAM_TYPE_BITFIELD,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_SOFT,
        (uint32_t)CMDC_API_FILTER_S_CLASSIFICATION_SEARCH,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_COMMA
    },
    {
        (uint32_t)CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_PREFIX_MATCH_TYPE,
        (uint8_t *)"",
        CMDC_FILTER_PARAM_TYPE_BITFIELD,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_POST,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_HARD,
        (uint32_t)CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_FIELD_TYPE,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
    {
        (uint32_t)CMDC_API_FILTER_B_EMPTY_GROUPS,
        (uint8_t *)"&emptyGroups=",
        CMDC_FILTER_PARAM_TYPE_BOOL,
        CMDC_URLG_PARAM_DEPENDENCY_TYPE_NONE,
        CMDC_URLG_PARAM_DEPENDENCY_LEVEL_UNDEFINED,
        0U,
        0U,
        (uint32_t)CMDC_URL_LOGICAL_SEPERATOR_AND
    },
};


/*Sort direction is set to + by default*/
static CMDC_Request_Param_Config_t sortParamInfo[(int32_t)CMDC_API_PB_SORT_TYPE_LAST] = {
{(uint32_t)CMDC_API_PB_SORT_TYPE_UNDEF,                  (uint8_t *)"", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_ALPHA,                  (uint8_t *)"alpha", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME,      (uint8_t *)"broadcastDateTime", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_RELEVANCY,              (uint8_t *)"relevancy", CMDC_FILTER_PARAM_TYPE_SYSSTR},
{(uint32_t)CMDC_API_PB_SORT_TYPE_SEQ,                    (uint8_t *)"seq", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_SPECIAL_CHRONOLOGICAL,  (uint8_t *)"specialChronological", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_STAR_RATING,            (uint8_t *)"starRating", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_SEASON_NUMBER,          (uint8_t *)"seasonNumber", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_EPISODE_NUMBER,         (uint8_t *)"episodeNumber", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_COUNTRY_OF_ORIGIN,      (uint8_t *)"productionLocation", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_YEAR_OF_RELEASE,        (uint8_t *)"yearOfRelease", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_TITLE,                  (uint8_t *)"title", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_LAST_REFERRED_DATE_TIME,(uint8_t *)"lastRefDateTime", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_LOGICAL_CHANNEL_NUMBER, (uint8_t *)"logicalChannelNumber", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_SERVICE_ORDER,          (uint8_t *)"service", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_SERVICE_NAME,           (uint8_t *)"name", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_SERVICE_TYPE,           (uint8_t *)"type", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_SORT_TITLE,             (uint8_t *)"sortTitle", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_PROVIDER,               (uint8_t *)"provider", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_EXHIBITION_DATETIME,    (uint8_t *)"exhibitionDateTime", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_PRODUCTION_YEAR,        (uint8_t *)"productionYear", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_POPULARITY,             (uint8_t *)"popularity", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_PRICE,                  (uint8_t *)"price", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_PRIORITY,               (uint8_t *)"priority", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_EXPIRY_DATE_TIME,       (uint8_t *)"expiryDateTime", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_PURCHASE_DATE_TIME,     (uint8_t *)"purchaseDateTime", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_DATE_TIME_ADDED,        (uint8_t *)"dateTimeAdded", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_GROUP_ORDER,            (uint8_t *)"groupOrder", CMDC_FILTER_PARAM_TYPE_UNDEF},
{(uint32_t)CMDC_API_PB_SORT_TYPE_CONTENT_ORDER_NUMBER,   (uint8_t *)"classifOrder", CMDC_FILTER_PARAM_TYPE_UNDEF}
};


static CMDC_Param_Enum_Value_Mapping_t filterEnumValueMapping[CMDC_MAX_ENUMS] =
{
    {
        (uint32_t)CMDC_API_FILTER_I_SOURCE,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_I_SOURCE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_SOURCE",
        8U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_VOD,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_VOD",
                (uint8_t *)"vod"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_LTV,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_LTV",
                (uint8_t *)"ltv"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_WIDGET,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_WIDGET",
                (uint8_t *)"widget"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_PDL,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_PDL",
                (uint8_t *)"pdl"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_XPUSH,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_XPUSH",
                (uint8_t *)"xpush"
            },
            {
                CMDC_API_PB_CONTENT_SOURCE_PVR,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_PVR",
                (uint8_t *)"pvr"
            },
            {
                CMDC_API_PB_CONTENT_SOURCE_HN,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_HN",
                (uint8_t *)"hn"
            },
            {
                CMDC_API_PB_CONTENT_SOURCE_GROUP,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_GROUP",
                (uint8_t *)"group"
            },
            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_VIDEO_FORMAT,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT",
        7U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD",
                (uint8_t *)"sd"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD",
                (uint8_t *)"hd"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D",
                (uint8_t *)"3d"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_4K,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_4K",
                (uint8_t *)"4k"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10",
                (uint8_t *)"HDR10"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS",
                (uint8_t *)"HDR10+"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HLG,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HLG",
                (uint8_t *)"HLG"
            },
            {CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_PRICE_TYPE_FILTER,
        CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_PRICE_FACET_VALUE_I_PRICE_TYPE",
        2U,
        {
            {
                (uint32_t)CMDC_API_PB_PRICE_FILTER_FREE,
                (uint8_t *)"CMDC_API_PB_PRICE_FILTER_FREE",
                (uint8_t *)"free"
            },
            {
                (uint32_t)CMDC_API_PB_PRICE_FILTER_PAY,
                (uint8_t *)"CMDC_API_PB_PRICE_FILTER_PAY",
                (uint8_t *)"pay"
            },
            {CMDC_API_PB_PRICE_FILTER_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRICE_FILTER_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRICE_FILTER_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRICE_FILTER_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRICE_FILTER_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRICE_FILTER_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRICE_FILTER_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRICE_FILTER_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRICE_FILTER_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRICE_FILTER_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_CONTENT_SIZE,
        0U,
        (uint8_t *)"INVALID SECTION",
        3U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_SIZE_BASIC,
                (uint8_t *)"CMDC_API_PB_CONTENT_SIZE_BASIC",
                (uint8_t *)"basic"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_SIZE_STANDARD,
                (uint8_t *)"CMDC_API_PB_CONTENT_SIZE_STANDARD",
                (uint8_t *)"standard"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_SIZE_DETAILED,
                (uint8_t *)"CMDC_API_PB_CONTENT_SIZE_DETAILED",
                (uint8_t *)"detailed"
            },
            {CMDC_API_PB_CONTENT_SIZE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SIZE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SIZE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SIZE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SIZE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SIZE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SIZE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SIZE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SIZE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_PRODUCT_RETRIEVAL_TYPE,
        0U,
        (uint8_t *)"INVALID SECTION",
        2U,
        {
            {
                (uint32_t)CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_DEFAULT,
                (uint8_t *)"CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_DEFAULT",
                (uint8_t *)"default"
            },
            {
                (uint32_t)CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_ALL,
                (uint8_t *)"CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_ALL",
                (uint8_t *)"all"
            },
            {CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_AUDIO_TYPE,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE",
        8U,
        {
            {
                (uint32_t)CMDC_API_PB_AUDIO_TYPE_NO_SOUND,
                (uint8_t *)"CMDC_API_PB_AUDIO_TYPE_NO_SOUND",
                (uint8_t *)"no sound"
            },
            {
                (uint32_t)CMDC_API_PB_AUDIO_TYPE_MONO,
                (uint8_t *)"CMDC_API_PB_AUDIO_TYPE_MONO",
                (uint8_t *)"mono"
            },
            {
                (uint32_t)CMDC_API_PB_AUDIO_TYPE_STEREO,
                (uint8_t *)"CMDC_API_PB_AUDIO_TYPE_STEREO",
                (uint8_t *)"stereo"
            },
            {
                (uint32_t)CMDC_API_PB_AUDIO_TYPE_SURROUND,
                (uint8_t *)"CMDC_API_PB_AUDIO_TYPE_SURROUND",
                (uint8_t *)"surround"
            },
            {
                (uint32_t)CMDC_API_PB_AUDIO_TYPE_DOLBY_DIGITAL,
                (uint8_t *)"CMDC_API_PB_AUDIO_TYPE_DOLBY_DIGITAL",
                (uint8_t *)"dolby digital"
            },
            {
                (uint32_t)CMDC_API_PB_AUDIO_TYPE_DOLBY_PROLOGIC,
                (uint8_t *)"CMDC_API_PB_AUDIO_TYPE_DOLBY_PROLOGIC",
                (uint8_t *)"dolby prologic"
            },
            {
                (uint32_t)CMDC_API_PB_AUDIO_TYPE_MOVIE_THEATRE,
                (uint8_t *)"CMDC_API_PB_AUDIO_TYPE_MOVIE_THEATRE",
                (uint8_t *)"movie theatre"
            },
            {
                (uint32_t)CMDC_API_PB_AUDIO_TYPE_DOLBY_DIGITAL_PLUS,
                (uint8_t *)"CMDC_API_PB_AUDIO_TYPE_DOLBY_DIGITAL_PLUS",
                (uint8_t *)"dolby digital plus"
            },
            {CMDC_API_PB_AUDIO_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_AUDIO_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_AUDIO_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_AUDIO_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_ASPECT_RATIO,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO",
        2U,
        {
            {
                (uint32_t)CMDC_API_PB_ASPECT_RATIO_4_3,
                (uint8_t *)"CMDC_API_PB_ASPECT_RATIO_4_3",
                (uint8_t *)"4:3"
            },
            {
                (uint32_t)CMDC_API_PB_ASPECT_RATIO_16_9,
                (uint8_t *)"CMDC_API_PB_ASPECT_RATIO_16_9",
                (uint8_t *)"16:9"
            },
            {CMDC_API_PB_ASPECT_RATIO_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_ASPECT_RATIO_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_ASPECT_RATIO_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_ASPECT_RATIO_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_ASPECT_RATIO_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_ASPECT_RATIO_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_ASPECT_RATIO_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_ASPECT_RATIO_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_ASPECT_RATIO_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_ASPECT_RATIO_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },/* start of Response Property Strings to Enum Mappings */
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE",
        15U,
        {
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_POSTER,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_POSTER",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1" /*poster*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_TRAILER,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_TRAILER",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.1"/*trailer*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_BOX_COVER,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_BOX_COVER",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.2" /*box cover*/
            },
            {
                CMDC_API_PB_MEDIA_TYPE_THUMBNAIL,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_THUMBNAIL",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1.1"/*Thumbnail*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_BARKER_CHANNEL,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_BARKER_CHANNEL",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.3"  /*barker channel*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_HELP_VIDEO,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_HELP_VIDEO",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2"  /*Help Video*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_THEATRE,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_THEATRE",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1.3"  /*Theatre Poster*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_PROVIDER_LOGO,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_PROVIDER_LOGO",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.4.1"  /*Provider Logo*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_LOGO,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_LOGO",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.3.1"  /*Classification Logo*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_LOGO_HIGHLIGHTED,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_LOGO_HIGHLIGHTED",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.3.2"  /*Classification Logo 2*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_ARR,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_ARR",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:9.1"  /*ARR*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_SVOD,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_SVOD",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:3.8.6" /*SVOD Classification*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_TSTV,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_TSTV",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:3.8.7"  /*TSTV Logo */
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_BILL_BOARD,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_BILL_BOARD",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1.2" /*Bill Board Banner*/
            },
            {
                (uint32_t)CMDC_API_PB_MEDIA_TYPE_TITLE_POSTER,
                (uint8_t *)"CMDC_API_PB_MEDIA_TYPE_TITLE_POSTER",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:9.2.2" /*Title Poster*/
            }
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_I_RESTART_TYPE",
        2U,
        {
            {
                (uint32_t)CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_EVENT,
                (uint8_t *)"CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_EVENT",
                (uint8_t *)"event"
            },
            {
                (uint32_t)CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_WINDOW,
                (uint8_t *)"CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_WINDOW",
                (uint8_t *)"window"
            },
            {CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_RESTART_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE",
        11U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB",
                (uint8_t *)"dvb"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR",
                (uint8_t *)"ndsabr"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL",
                (uint8_t *)"pdl"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP",
                (uint8_t *)"vodrtsp"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR",
                (uint8_t *)"hlsabr"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR",
                (uint8_t *)"smoothabr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR",
                (uint8_t *)"mpegdashabr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS",
                (uint8_t *)"udpspts"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS",
                (uint8_t *)"rtpspts"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR",
                (uint8_t *)"pvr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_FILE,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_FILE",
                (uint8_t *)"file"
            },
            {CMDC_API_PB_CONTENT_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_I_RECORD_CONTROL",
        4U,
        {
            {
                (uint32_t)CMDC_API_PB_SERVICE_RECORD_CONTROL_AVONLY,
                (uint8_t *)"CMDC_API_PB_SERVICE_RECORD_CONTROL_AVONLY",
                (uint8_t *)"avOnly"
            },
            {
                (uint32_t)CMDC_API_PB_SERVICE_RECORD_CONTROL_BOOKINGONLY,
                (uint8_t *)"CMDC_API_PB_SERVICE_RECORD_CONTROL_BOOKINGONLY",
                (uint8_t *)"bookingOnly"
            },
            {
                (uint32_t)CMDC_API_PB_SERVICE_RECORD_CONTROL_ALL,
                (uint8_t *)"CMDC_API_PB_SERVICE_RECORD_CONTROL_ALL",
                (uint8_t *)"all"
            },
            {
                (uint32_t)CMDC_API_PB_SERVICE_RECORD_CONTROL_NORECORDING,
                (uint8_t *)"CMDC_API_PB_SERVICE_RECORD_CONTROL_NORECORDING",
                (uint8_t *)"noRecording"
            },
            {CMDC_API_PB_SERVICE_RECORD_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_RECORD_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_RECORD_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_RECORD_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_RECORD_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_RECORD_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_RECORD_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_RECORD_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_SERVICE_I_REPLAY_CONTROL,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_I_REPLAY_CONTROL",
        3U,
        {
            {
                (uint32_t)CMDC_API_PB_SERVICE_REPLAY_CONTROL_STARTBOTH,
                (uint8_t *)"CMDC_API_PB_SERVICE_REPLAY_CONTROL_STARTBOTH",
                (uint8_t *)"startBoth"
            },
            {
                (uint32_t)CMDC_API_PB_SERVICE_REPLAY_CONTROL_AVFIRST,
                (uint8_t *)"CMDC_API_PB_SERVICE_REPLAY_CONTROL_AVFIRST",
                (uint8_t *)"avFirst"
            },
            {
                (uint32_t)CMDC_API_PB_SERVICE_REPLAY_CONTROL_ITVFIRST,
                (uint8_t *)"CMDC_API_PB_SERVICE_REPLAY_CONTROL_ITVFIRST",
                (uint8_t *)"itvFirst"
            },
            {CMDC_API_PB_SERVICE_REPLAY_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_REPLAY_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_REPLAY_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_REPLAY_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_REPLAY_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_REPLAY_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_REPLAY_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_REPLAY_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_REPLAY_CONTROL_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_I_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_TYPE",
        3U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_TYPE_INSTANCE,
                (uint8_t *)"CMDC_API_PB_CONTENT_TYPE_INSTANCE",
                (uint8_t *)"instance"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_TYPE_GROUP,
                (uint8_t *)"CMDC_API_PB_CONTENT_TYPE_GROUP",
                (uint8_t *)"group"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_TYPE_COLLAPSED_INSTANCE,
                (uint8_t *)"CMDC_API_PB_CONTENT_TYPE_COLLAPSED_INSTANCE",
                (uint8_t *)"collapsedInstance"
            },
            {CMDC_API_PB_CONTENT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE",
        2U,
        {
            {
               (uint32_t)CMDC_API_PB_CONTENT_USAGE_TYPE_TRAILER ,
               (uint8_t *)"CMDC_API_PB_CONTENT_USAGE_TYPE_TRAILER ",
               (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.1" /*trailer*/
            },
            {
               (uint32_t)CMDC_API_PB_CONTENT_USAGE_TYPE_MAIN_FEATURE,
               (uint8_t *)"CMDC_API_PB_CONTENT_USAGE_TYPE_MAIN_FEATURE",
               (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2" /*main feature*/
            },
            {CMDC_API_PB_CONTENT_USAGE_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_USAGE_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_USAGE_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_USAGE_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_USAGE_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_USAGE_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_USAGE_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_USAGE_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_USAGE_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_USAGE_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE",
        4U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_GROUP_TYPE_SHOW,
                (uint8_t *)"CMDC_API_PB_CONTENT_GROUP_TYPE_SHOW",
                (uint8_t *)"show"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES,
                (uint8_t *)"CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES",
                (uint8_t *)"series"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_GROUP_TYPE_PRESENTATION,
                (uint8_t *)"CMDC_API_PB_CONTENT_GROUP_TYPE_PRESENTATION",
                (uint8_t *)"presentation"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_GROUP_TYPE_PUSH,
                (uint8_t *)"CMDC_API_PB_CONTENT_GROUP_TYPE_PUSH",
                (uint8_t *)"push"
            },
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION",
        4U,
        {
            {
                (uint32_t)CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_FREELY,
                (uint8_t *)"CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_FREELY",
                (uint8_t *)"copy freely"
            },
            {
                (uint32_t)CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_NOMORE,
                (uint8_t *)"CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_NOMORE",
                (uint8_t *)"copy no more"
            },
            {
                (uint32_t)CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_ONCE,
                (uint8_t *)"CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_ONCE",
                (uint8_t *)"copy once"
            },
            {
                (uint32_t)CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_NEVER,
                (uint8_t *)"CMDC_API_PB_COPY_PROTECTION_TYPE_COPY_NEVER",
                (uint8_t *)"copy never"
            },
            {CMDC_API_PB_COPY_PROTECTION_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_COPY_PROTECTION_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_COPY_PROTECTION_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_COPY_PROTECTION_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_COPY_PROTECTION_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_COPY_PROTECTION_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_COPY_PROTECTION_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_COPY_PROTECTION_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION,
        (uint8_t *)"CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION",
        11U,
        {
            {
                (uint32_t)CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_ACTOR,
                (uint8_t *)"CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_ACTOR",
                (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:ACTOR"
            },
            {
                (uint32_t)CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_DIRECTOR,
                (uint8_t *)"CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_DIRECTOR",
                (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:DIRECTOR"
            },
            {
                (uint32_t)CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_PRODUCER,
                (uint8_t *)"CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_PRODUCER",
                (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:PRODUCER"
            },
            {
                (uint32_t)CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_WRITER,
                (uint8_t *)"CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_WRITER",
                (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:V900"
            },
            {
                (uint32_t)CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_MUSIC_GROUP,
                (uint8_t *)"CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_MUSIC_GROUP",
                (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:V809"
            },
            {
                (uint32_t)CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_EDITOR_IN_CHIEF,
                (uint8_t *)"CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_EDITOR_IN_CHIEF",
                (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:V30"
            },
            {
                (uint32_t)CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_CINEMATOGRAPHY,
                (uint8_t *)"CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_CINEMATOGRAPHY",
                (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:V901"
            },
            {
                (uint32_t)CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_SCREENPLAY,
                (uint8_t *)"CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_SCREENPLAY",
                (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:V902"
            },
            {
                (uint32_t)CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_PRODUCTION_COMPANY,
                (uint8_t *)"CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_PRODUCTION_COMPANY",
                (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:V20"
            },
            {
                (uint32_t)CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_ASSISTANT_DIECTOR,
                (uint8_t *)"CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_ASSISTANT_DIECTOR",
                (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:V716"
            },
            {
                (uint32_t)CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_GUEST,
                (uint8_t *)"CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_GUEST",
                (uint8_t *)"urn:tva:metadata:cs:TVARoleCS:2005:V903"
            },
            {CMDC_API_PB_CREDIT_CLASSIFICATION_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME,
        (uint8_t *)"CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME",
        10U,
        {
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_DVB,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_DVB",
                (uint8_t *)"dvb"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_MPAA,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_MPAA",
                (uint8_t *)"mpaa"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_USTV,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_USTV",
                (uint8_t *)"ustv"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_OFRB,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_OFRB",
                (uint8_t *)"ofrb"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CSTV,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CSTV",
                (uint8_t *)"cstv"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_FCTV,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_FCTV",
                (uint8_t *)"fctv"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_RQC,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_RQC",
                (uint8_t *)"rqc"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CUSTOM,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CUSTOM",
                (uint8_t *)"custom"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_XSI,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_XSI",
                (uint8_t *)"xsi"
            },
            {
                (uint32_t)CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CCNR,
                (uint8_t *)"CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_CCNR",
                (uint8_t *)"ccnr"
            },
            {CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_EXTENDED_PARENTAL_RATING_SCHEME_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE",
        8U,
        {
            {
                CMDC_API_PB_MATERIAL_CLASSIFICATION_TRAILER,
                (uint8_t *)"CMDC_API_PB_MATERIAL_CLASSIFICATION_TRAILER",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.1"
            },
            {
                CMDC_API_PB_MATERIAL_CLASSIFICATION_LINKED_PVOD,
                (uint8_t *)"CMDC_API_PB_MATERIAL_CLASSIFICATION_LINKED_PVOD",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2.4"
            },
            {
                CMDC_API_PB_MATERIAL_CLASSIFICATION_ALTERNATE_PVOD,
                (uint8_t *)"CMDC_API_PB_MATERIAL_CLASSIFICATION_ALTERNATE_PVOD",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2.3"
            },
            {
                CMDC_API_PB_MATERIAL_CLASSIFICATION_HELP_VIDEO,
                (uint8_t *)"CMDC_API_PB_MATERIAL_CLASSIFICATION_HELP_VIDEO",
                (uint8_t *)"urn:nnds:metro:metadata:mediaTypeCS:2007:1.2"
            },
            {
                CMDC_API_PB_MATERIAL_CLASSIFICATION_MARKETING_VIDEO_VIAPLAY,
                (uint8_t *)"CMDC_API_PB_MATERIAL_CLASSIFICATION_MARKETING_VIDEO_VIAPLAY",
                (uint8_t *)"urn:nnds:metro:metadata:viasat:pdl3CS:viaplay:marketing"
            },
            {
                CMDC_API_PB_MATERIAL_CLASSIFICATION_MARKETING_VIDEO_VIASTORE,
                (uint8_t *)"CMDC_API_PB_MATERIAL_CLASSIFICATION_MARKETING_VIDEO_VIASTORE",
                (uint8_t *)"urn:nnds:metro:metadata:viasat:pdl3CS:videostore:marketing"
            },
            {
                CMDC_API_PB_MATERIAL_CLASSIFICATION_RESTART_TV,
                (uint8_t *)"CMDC_API_PB_MATERIAL_CLASSIFICATION_RESTART_TV",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2.6"
            },
            {
                CMDC_API_PB_MATERIAL_CLASSIFICATION_CATCHUP_TV,
                (uint8_t *)"CMDC_API_PB_MATERIAL_CLASSIFICATION_CATCHUP_TV",
                (uint8_t *)"urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2.5"
            },
            {CMDC_API_PB_MATERIAL_CLASSIFICATION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_CLASSIFICATION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_CLASSIFICATION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_CLASSIFICATION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_CLASSIFICATION_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        CMDC_API_PROPERTY_MATERIAL_I_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_MATERIAL_I_TYPE",
        2U,
        {
            {
                CMDC_API_PB_MATERIAL_TYPE_SELECTABLE,
                (uint8_t *)"CMDC_API_PB_MATERIAL_TYPE_SELECTABLE",
                (uint8_t *)"selectable"
            },
            {
                CMDC_API_PB_MATERIAL_TYPE_SUPPORTING,
                (uint8_t *)"CMDC_API_PB_MATERIAL_TYPE_SUPPORTING",
                (uint8_t *)"supporting"
            },
            {
                CMDC_API_PB_MATERIAL_TYPE_SERVICE,
                (uint8_t *)"CMDC_API_PB_MATERIAL_TYPE_SERVICE",
                (uint8_t *)"service"
            },
            {CMDC_API_PB_MATERIAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_MATERIAL_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE,
        0U,
        (uint8_t *)"INVALID SECTION",
        4U,
        {
            {
                CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_ANYWORD,
                (uint8_t *)"CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_ANYWORD",
                (uint8_t *)"&q="
            },
            {
                CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_START_OF_STRING,
                (uint8_t *)"CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_START_OF_STRING",
                (uint8_t *)"&qs="
            },
            {
                CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_WHOLE_STRING,
                (uint8_t *)"CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_WHOLE_STRING",
                (uint8_t *)"&searchCriterion="
            },
            {
                CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_SEARCH_BY_FIELD,
                (uint8_t *)"CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_SEARCH_BY_FIELD",
                (uint8_t *)"&searchField="
            },
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE,
        (uint8_t *)"CMDC_API_PROPERTY_SOURCE_FACET_VALUE_I_SOURCE",
        8U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_VOD,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_VOD",
                (uint8_t *)"vod"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_LTV,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_LTV",
                (uint8_t *)"ltv"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_WIDGET,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_WIDGET",
                (uint8_t *)"widget"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_PDL,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_PDL",
                (uint8_t *)"pdl"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_XPUSH,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_XPUSH",
                (uint8_t *)"xpush"
            },
            {
                CMDC_API_PB_CONTENT_SOURCE_PVR,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_PVR",
                (uint8_t *)"pvr"
            },
            {
                CMDC_API_PB_CONTENT_SOURCE_HN,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_HN",
                (uint8_t *)"hn"
            },
            {
                CMDC_API_PB_CONTENT_SOURCE_GROUP,
                (uint8_t *)"CMDC_API_PB_CONTENT_SOURCE_GROUP",
                (uint8_t *)"group"
            },
            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)0U,
        CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT,
        (uint8_t *)"CMDC_API_PROPERTY_VIDEO_FORMAT_FACET_VALUE_I_VIDEO_FORMAT",
        7U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_SD",
                (uint8_t *)"sd"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_HD",
                (uint8_t *)"hd"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_3D",
                (uint8_t *)"3d"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_4K,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_4K",
                (uint8_t *)"4k"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10",
                (uint8_t *)"HDR10"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS",
                (uint8_t *)"HDR10+"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HLG,
                (uint8_t *)"CMDC_API_PB_CONTENT_VIDEO_FORMAT_UHD_HLG",
                (uint8_t *)"HLG"
            },
            {CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_VIDEO_FORMAT_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_DIRECTION,
        CMDC_API_PROPERTY_CLASSIFICATION_I_SORT_DIRECTION,
        (uint8_t *)"CMDC_API_PROPERTY_CLASSIFICATION_I_SORT_DIRECTION",
        2U,
        {
            {
                (uint32_t)CMDC_API_PB_DIRECTION_FORWARD,
                (uint8_t *)"CMDC_API_PB_DIRECTION_FORWARD",
                (uint8_t *)"forward"
            },
            {
                (uint32_t)CMDC_API_PB_DIRECTION_BACKWARD,
                (uint8_t *)"CMDC_API_PB_DIRECTION_BACKWARD",
                (uint8_t *)"backward"
            },
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_DIRECTION_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_DELIVERY_TYPE,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_DELIVERY_TYPE",
        12U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB",
                (uint8_t *)"dvb"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR",
                (uint8_t *)"ndsabr"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL",
                (uint8_t *)"pdl"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP",
                (uint8_t *)"vodrtsp"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR",
                (uint8_t *)"hlsabr"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR",
                (uint8_t *)"smoothabr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR",
                (uint8_t *)"mpegdashabr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS",
                (uint8_t *)"udpspts"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS",
                (uint8_t *)"rtpspts"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR",
                (uint8_t *)"pvr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_FILE,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_FILE",
                (uint8_t *)"file"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_BROWSER,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_BROWSER",
                (uint8_t *)"browser"
            }
        }
    },
    {
        (uint32_t)0U,
        (uint32_t)CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE,
        (uint8_t *)"CMDC_API_PROPERTY_OOB_TUNNEL_I_USAGE",
        4U,
        {
            {
                (uint32_t)CMDC_API_PB_OOB_TUNNEL_I_USAGE_MHSI,
                (uint8_t *)"CMDC_API_PB_OOB_TUNNEL_I_USAGE_MHSI",
                (uint8_t *)"mhsi"
            },
            {
                (uint32_t)CMDC_API_PB_OOB_TUNNEL_I_USAGE_SI,
                (uint8_t *)"CMDC_API_PB_OOB_TUNNEL_I_USAGE_SI",
                (uint8_t *)"si"
            },
            {
                (uint32_t)CMDC_API_PB_OOB_TUNNEL_I_USAGE_SWDL,
                (uint8_t *)"CMDC_API_PB_OOB_TUNNEL_I_USAGE_SWDL",
                (uint8_t *)"swdl"
            },
            {
                (uint32_t)CMDC_API_PB_OOB_TUNNEL_I_USAGE_EMM,
                (uint8_t *)"CMDC_API_PB_OOB_TUNNEL_I_USAGE_EMM",
                (uint8_t *)"emm"
            },
            {CMDC_API_PB_OOB_TUNNEL_I_USAGE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_USAGE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_USAGE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_USAGE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_USAGE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_USAGE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_USAGE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_USAGE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)0U,
        (uint32_t)CMDC_API_PROPERTY_OOB_TUNNEL_I_MODE,
        (uint8_t *)"CMDC_API_PROPERTY_OOB_TUNNEL_I_MODE",
        2U,
        {
            {
                (uint32_t)CMDC_API_PB_OOB_TUNNEL_I_MODE_IP,
                (uint8_t *)"CMDC_API_PB_OOB_TUNNEL_I_MODE_IP",
                (uint8_t *)"ip"
            },
            {
                (uint32_t)CMDC_API_PB_OOB_TUNNEL_I_MODE_DSG,
                (uint8_t *)"CMDC_API_PB_OOB_TUNNEL_I_MODE_IP",
                (uint8_t *)"dsg"
            },
            {CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_OOB_TUNNEL_I_MODE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)0U,
        (uint32_t)CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE,
        (uint8_t *)"CMDC_API_PROPERTY_IPADDRESS_I_ADDRESSTYPE",
        3U,
        {
            {
                (uint32_t)CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_IPV4,
                (uint8_t *)"CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_IPV4",
                (uint8_t *)"ipv4"
            },
            {
                (uint32_t)CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_IPV6,
                (uint8_t *)"CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_IPV6",
                (uint8_t *)"ipv6"
            },
            {
                (uint32_t)CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_FQDN,
                (uint8_t *)"CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_FQDN",
                (uint8_t *)"fqdn"
            },
            {CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_IPADDRESS_I_ADDRESSTYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_FACET_SORT,
        0U,
        (uint8_t *)"INVALID SECTION",
        2U,
        {
            {
                (uint32_t)CMDC_API_PB_FACET_SORT_TYPE_ALPHA,
                (uint8_t *)"CMDC_API_PB_FACET_SORT_TYPE_ALPHA",
                (uint8_t *)"alpha"
            },
            {
                (uint32_t)CMDC_API_PB_FACET_SORT_TYPE_COUNT,
                (uint8_t *)"CMDC_API_PB_FACET_SORT_TYPE_COUNT",
                (uint8_t *)"count"
            },
            {CMDC_API_PB_FACET_SORT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_FACET_SORT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_FACET_SORT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_FACET_SORT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_FACET_SORT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_FACET_SORT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_FACET_SORT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_FACET_SORT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_FACET_SORT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_FACET_SORT_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)0U,
        (uint32_t)CMDC_API_PROPERTY_STATUS_I_CMDC,
        (uint8_t *)"CMDC_API_PROPERTY_STATUS_I_CMDC",
        2U,
        {
            {
                (uint32_t)CMDC_API_PB_STATUS_RUNNING,
                (uint8_t *)"CMDC_API_PB_STATUS_RUNNING",
                (uint8_t *)"running"
            },
            {
                (uint32_t)CMDC_API_PB_STATUS_ERROR,
                (uint8_t *)"CMDC_API_PB_STATUS_ERROR",
                (uint8_t *)"error"
            },
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)0U,
        (uint32_t)CMDC_API_PROPERTY_STATUS_I_TWC,
        (uint8_t *)"CMDC_API_PROPERTY_STATUS_I_TWC",
        2U,
        {
            {
                (uint32_t)CMDC_API_PB_STATUS_RUNNING,
                (uint8_t *)"CMDC_API_PB_STATUS_RUNNING",
                (uint8_t *)"running"
            },
            {
                (uint32_t)CMDC_API_PB_STATUS_ERROR,
                (uint8_t *)"CMDC_API_PB_STATUS_ERROR",
                (uint8_t *)"error"
            },
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_STATUS_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_I_MODE",
        10U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB",
                (uint8_t *)"dvb"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR",
                (uint8_t *)"ndsabr"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL",
                (uint8_t *)"pdl"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP",
                (uint8_t *)"vodrtsp"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR",
                (uint8_t *)"hlsabr"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR",
                (uint8_t *)"smoothabr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_MPEG_DASH_ABR",
                (uint8_t *)"mpegdashabr"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_UDP_SPTS",
                (uint8_t *)"udpspts"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_RTP_SPTS",
                (uint8_t *)"rtpspts"
            },
            {
                CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR,
                (uint8_t *)"CMDC_API_PB_CONTENT_DELIVERY_TYPE_PVR",
                (uint8_t *)"pvr"
            },
            {CMDC_API_PB_CONTENT_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_I_ADDR_TYPE",
        4U,
        {
            {
                (uint32_t)CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV4ASM,
                (uint8_t *)"CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV4ASM",
                (uint8_t *)"ipv4asm"
            },
            {
                (uint32_t)CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV4SSM,
                (uint8_t *)"CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV4SSM",
                (uint8_t *)"ipv4ssm"
            },
            {
                (uint32_t)CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV6ASM,
                (uint8_t *)"CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV6ASM",
                (uint8_t *)"ipv6asm"
            },
            {
                CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV6SSM,
                (uint8_t *)"CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_IPV6SSM",
                (uint8_t *)"ipv6ssm"
            },
            {CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_ADDR_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        (uint32_t)CMDC_API_FILTER_I_SERVICE_DELIVERY_TYPE,
        (uint32_t)CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_SERVICE_DELIVERY_I_TYPE",
        4U,
        {
            {
                (uint32_t)CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR,
                (uint8_t *)"CMDC_API_PB_SERVICE_DELIVERY_TYPE_ABR",
                (uint8_t *)"abr"
            },
            {
                (uint32_t)CMDC_API_PB_SERVICE_DELIVERY_TYPE_CABLE,
                (uint8_t *)"CMDC_API_PB_SERVICE_DELIVERY_TYPE_CABLE",
                (uint8_t *)"cable"
            },
            {
                (uint32_t)CMDC_API_PB_SERVICE_DELIVERY_TYPE_SATELLITE,
                (uint8_t *)"CMDC_API_PB_SERVICE_DELIVERY_TYPE_SATELLITE",
                (uint8_t *)"satellite"
            },
            {
                CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST,
                (uint8_t *)"CMDC_API_PB_SERVICE_DELIVERY_TYPE_MULTICAST",
                (uint8_t *)"multicast"
            },
            {CMDC_API_PB_SERVICE_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_SERVICE_DELIVERY_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_CONTENT_I_EMI,
        (uint8_t *)"CMDC_API_PROPERTY_CONTENT_I_EMI",
        4U,
        {
            {
                (uint32_t)CMDC_API_PB_EMI_TYPE_COPY_FREELY,
                (uint8_t *)"CMDC_API_PB_EMI_TYPE_COPY_FREELY",
                (uint8_t *)"copy freely"
            },
            {
                (uint32_t)CMDC_API_PB_EMI_TYPE_COPY_NO_MORE,
                (uint8_t *)"CMDC_API_PB_EMI_TYPE_COPY_NO_MORE",
                (uint8_t *)"copy no more"
            },
            {
                (uint32_t)CMDC_API_PB_EMI_TYPE_COPY_ONCE,
                (uint8_t *)"CMDC_API_PB_EMI_TYPE_COPY_ONCE",
                (uint8_t *)"copy once"
            },
            {
                CMDC_API_PB_EMI_TYPE_COPY_NEVER,
                (uint8_t *)"CMDC_API_PB_EMI_TYPE_COPY_NEVER",
                (uint8_t *)"copy never"
            },
            {CMDC_API_PB_EMI_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_EMI_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_EMI_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_EMI_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_EMI_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_EMI_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_EMI_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_EMI_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    },
    {
        0U,
        (uint32_t)CMDC_API_PROPERTY_GROUP_REFERENCE_I_GROUP_TYPE,
        (uint8_t *)"CMDC_API_PROPERTY_GROUP_REFERENCE_I_GROUP_TYPE",
        3U,
        {
            {
                (uint32_t)CMDC_API_PB_CONTENT_GROUP_TYPE_SHOW,
                (uint8_t *)"CMDC_API_PB_CONTENT_GROUP_TYPE_SHOW",
                (uint8_t *)"show"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES,
                (uint8_t *)"CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES",
                (uint8_t *)"series"
            },
            {
                (uint32_t)CMDC_API_PB_CONTENT_GROUP_TYPE_PRESENTATION,
                (uint8_t *)"CMDC_API_PB_CONTENT_GROUP_TYPE_PRESENTATION",
                (uint8_t *)"presentation"
            },
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""},
            {CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF, (uint8_t *)"", (uint8_t *)""}
        }
    }
};


static CMDC_Param_BitMap_Value_Mapping_t filterBitmapValueMapping[CMDC_URLG_MAX_BITFIELDS] = {
{(uint32_t)CMDC_API_FILTER_I_FACET_TYPE,
                                {
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_SOURCE,
                                        (uint8_t *)"source"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_CHANNEL,
                                        (uint8_t *)"channel"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_BROADCASTER,
                                        (uint8_t *)"broadcaster"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_GENRE,
                                        (uint8_t *)"genre"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_TARIFF,
                                        (uint8_t *)"tariff"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_VIDEO_FORMAT,
                                        (uint8_t *)"videoFormat"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_BROADCAST_DATETIME,
                                        (uint8_t *)"broadcastDateTime"
                                    },
                                    {
                                        (uint32_t)CMDC_API_PB_CONTENT_FACET_AUDIO_LANGUAGE,
                                        (uint8_t *)"audioLanguage"
                                    },
                                    {
                                        CMDC_API_PB_CONTENT_FACET_PROVIDER_GROUP,
                                        (uint8_t *)"providerGroup"
                                    },
                                    {
                                        CMDC_API_PB_CONTENT_FACET_TEXT,
                                        (uint8_t *)"text"
                                    },
                                    {
                                        CMDC_API_PB_CONTENT_FACET_SERVICE_ID,
                                        (uint8_t *)"serviceId"
                                    }
                               }
},
{(uint32_t)CMDC_API_FILTER_I_SEARCH_FIELD_TYPE,
                                        {
                                            {
                                                CMDC_API_PB_CONTENT_SEARCH_TITLE,
                                                (uint8_t *)"title"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SEARCH_CAST,
                                                (uint8_t *)"cast"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SEARCH_SYNOPSIS,
                                                (uint8_t *)"synopsis"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SEARCH_KEYWORD,
                                                (uint8_t *)"keyword"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SEARCH_SORTTITLE,
                                                (uint8_t *)"sortTitle"
                                            },
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SEARCH_UNDEF, NULL}
                                        }
},
{(uint32_t)CMDC_API_FILTER_I_SOURCE,
                                        {
                                            {
                                                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_VOD,
                                                (uint8_t *)"vod"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_LTV,
                                                (uint8_t *)"ltv"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_WIDGET,
                                                (uint8_t *)"widget"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_PDL,
                                                (uint8_t *)"pdl"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_CONTENT_SOURCE_XPUSH,
                                                (uint8_t *)"xpush"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SOURCE_PVR,
                                                (uint8_t *)"pvr"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SOURCE_HN,
                                                (uint8_t *)"hn"
                                            },
                                            {
                                                CMDC_API_PB_CONTENT_SOURCE_GROUP,
                                                (uint8_t *)"group"
                                            },
                                            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, NULL},
                                            {CMDC_API_PB_CONTENT_SOURCE_UNDEF, NULL}
                                        }
},
{(uint32_t)CMDC_API_FILTER_I_FACET_TEXT,
                                        {
                                            {
                                                (uint32_t)CMDC_API_PB_FACET_TEXT_TYPE_TITLE,
                                                (uint8_t *)"title"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_FACET_TEXT_TYPE_CAST,
                                                (uint8_t *)"cast"
                                            },
                                            {
                                                (uint32_t)CMDC_API_PB_FACET_TEXT_TYPE_KEYWORD,
                                                (uint8_t *)"keyword"
                                            },
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_FACET_TEXT_TYPE_UNDEF, NULL}
                                        }
},
{(uint32_t)CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_FIELD_TYPE,
                                        {
                                            {
                                                CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_NAME,
                                                (uint8_t *)"name"
                                            },
                                            {CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_UNDEF, NULL}
                                        }
},
{(uint32_t)CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_PREFIX_MATCH_TYPE,
                                        {
                                            {
                                                CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_ANYWORD,
                                                (uint8_t *)"&q="
                                            },
                                            {
                                                CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_START_OF_STRING,
                                                (uint8_t *)"&qs="
                                            },
                                            {
                                                CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_WHOLE_STRING,
                                                (uint8_t *)"&searchClassifCriterion="
                                            },
                                            {CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_UNDEF, NULL},
                                            {CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_UNDEF, NULL}
                                            }
}
};

static CMDC_Param_Sysloc_Propid_Mapping_t filterSyslocPropIdMapping[CMDC_URLG_MAX_SYSLOC_PROPS]={
    {(uint32_t)CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID, SYSTEMLOCATOR_PROPID_S_CRID_URI},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_DEFAULT_PRODUCT_CLASSIFICATION_ID, SYSTEMLOCATOR_PROPID_S_CRID_URI},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_ID, SYSTEMLOCATOR_PROPID_S_CRID_URI},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID, SYSTEMLOCATOR_PROPID_S_IMI_URI},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_PRODUCT_ID, SYSTEMLOCATOR_PROPID_S_PRODUCT_ID},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_PRODUCT_PROPOSAL_ID, SYSTEMLOCATOR_PROPID_S_PROPOSAL_ID},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID, SYSTEMLOCATOR_PROPID_S_CRID_URI},
    {(uint32_t)CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID, SYSTEMLOCATOR_PROPID_S_CONTENT_GROUP_ID},
#if defined (HEADEND_METADATA_CMDC_CMC) || defined (BSKYB_SUPPORT_HEP_WITH_OIG)
    {(uint32_t)CMDC_API_FILTER_SYSLOC_SERVICE_LIST, SYSTEMLOCATOR_PROPID_S_SERVICE_KEY}
#else
    {(uint32_t)CMDC_API_FILTER_SYSLOC_SERVICE_LIST, SYSTEMLOCATOR_PROPID_S_CMDC_SERVICE_ID}
#endif
    /*{CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID_LIST, SYSTEMLOCATOR_PROPID_S_IMI_URI}*/
};

/*this is array of requests which needs region Id*/
static CMDC_API_Retrieval_Type_t ReqNeedregionIdArray[] =
{
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MEDIA_LIST,
    CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST,
    CMDC_API_RETRIEVAL_TYPE_GRID_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY,
    /*CQ1558610- regionID needed for KV Recommendations*/
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION
};

/*this is array of requests which needs catalogue Id*/
static CMDC_API_Retrieval_Type_t ReqNeedCatalogueIdArray[] =
{
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MEDIA_LIST,
    CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST,
    /*CQ1558610- catalougeID needed for KV Recommendations*/
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_LABELED_MULTIWORD_SUGGESTION
};

/* This is array of requests which needs location Id */
static CMDC_API_Retrieval_Type_t ReqNeedLocationIdArray[] =
{
    CMDC_API_RETRIEVAL_TYPE_MARKETING_TARGET
};

/*this is array of requests which needs locale*/
static CMDC_API_Retrieval_Type_t ReqNeedLocaleArray[] =
{
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY,
    CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_NEXT_GROUP_MEMBER,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_SUGGESTION,
    CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST,
    CMDC_API_RETRIEVAL_TYPE_GRID_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MEDIA_LIST,
    CMDC_API_RETRIEVAL_TYPE_OFFER_CONTENT_LIST,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_PREFERENCE,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_CONTEXT,
    CMDC_API_RETRIEVAL_TYPE_RECOMMEND_KV_CONTENT_BY_RELATED_CONTENT,
    CMDC_API_RETRIEVAL_TYPE_OFFER_PROPERTIES,
    CMDC_API_RETRIEVAL_TYPE_SERVICE_OFFER_LIST,
    CMDC_API_RETRIEVAL_TYPE_PROVIDER_GROUP_LIST,
    CMDC_API_RETRIEVAL_TYPE_CONTENT_MULTIWORD_SUGGESTION
};



CMDC_Request_Param_Config_t* CMDC_Urlg_Get_OptionaParamInfo(void)
{
    return optionaParamInfo;
}

CMDC_Request_Param_Config_t* CMDC_Urlg_Get_SortParamInfo(void)
{
    return sortParamInfo;
}

CMDC_Param_Enum_Value_Mapping_t* CMDC_Urlg_Get_FilterEnumValueMapping(void)
{
    return filterEnumValueMapping;
}

CMDC_Param_BitMap_Value_Mapping_t* CMDC_Urlg_Get_FilterBitmapValueMapping(void)
{
    return filterBitmapValueMapping;
}

CMDC_Param_Sysloc_Propid_Mapping_t* CMDC_Urlg_Get_FilterSyslocPropIdMapping(void)
{
    return filterSyslocPropIdMapping;
}

CMDC_API_Retrieval_Type_t* CMDC_Urlg_Get_ReqNeedregionIdArray(void)
{
    return ReqNeedregionIdArray;
}

CMDC_API_Retrieval_Type_t* CMDC_Urlg_Get_ReqNeedCatalogueIdArray(void)
{
    return ReqNeedCatalogueIdArray;
}

CMDC_API_Retrieval_Type_t* CMDC_Urlg_Get_ReqNeedLocationIdArray(void)
{
    return ReqNeedLocationIdArray;
}

CMDC_API_Retrieval_Type_t* CMDC_Urlg_Get_ReqNeedLocaleArray(void)
{
    return ReqNeedLocaleArray;
}

uint32_t CMDC_Urlg_Get_ReqNeedregionIdArraySize(void)
{
    uint32_t uiTotal = 0U;

    uiTotal = sizeof(ReqNeedregionIdArray)/sizeof(CMDC_API_Retrieval_Type_t);
    return  uiTotal;
}
uint32_t CMDC_Urlg_Get_ReqNeedCatalogueIdArraySize(void)
{
    uint32_t uiTotal = 0U;

    uiTotal = sizeof(ReqNeedCatalogueIdArray)/sizeof(CMDC_API_Retrieval_Type_t);
    return  uiTotal;
}

uint32_t CMDC_Urlg_Get_ReqNeedLocationIdArraySize(void)
{
    uint32_t uiTotal = 0U;

    uiTotal = sizeof(ReqNeedLocationIdArray)/sizeof(CMDC_API_Retrieval_Type_t);
    return  uiTotal;
}

uint32_t CMDC_Urlg_Get_ReqNeedLocaleArraySize(void)
{
    uint32_t uiTotal = 0U;

    uiTotal = sizeof(ReqNeedLocaleArray)/sizeof(CMDC_API_Retrieval_Type_t);
    return  uiTotal;
}



