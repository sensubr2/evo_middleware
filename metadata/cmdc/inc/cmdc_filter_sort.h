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

#ifndef _CMDC_FILTER_SORT_H
#define _CMDC_FILTER_SORT_H

#include <stdint.h>
#include <stdbool.h>
#include <nds/xstd.h>

#include "system_common.h"
#include "systemstring.h"
#include "systemlang.h"
#include "systemtime.h"
#include "systemlocator.h"

#include "cmdc_api_common.h"

 /* Add C Linkage if compiling with a C++ compiler */
 #ifdef __cplusplus
 extern "C" {
 #endif

/**
  *@addtogroup  CMDC_Filter_Sort
  *
  @par Overview
    A library to handle Filter and sorting related info
  *@{
*/

/** @brief - Info Fetching Direction using Filters
*/
/*! @brief Macro to generate error status. */
#define CMDC_API_PB_FILTER_DIRECTION_UNDEF           (0U)   /*! <@brief - Undefined value */
/*! @brief Macro to generate error status. */
#define CMDC_API_PB_FILTER_DIRECTION_FORWARD         (1U)   /*! <@brief - Indicates the filter direction is forward. */
/*! @brief Macro to generate error status. */
#define CMDC_API_PB_FILTER_DIRECTION_BACKWARD        (2U)   /*! <@brief - Indicates the filter direction is backward. */
/*! @brief Macro to generate error status. */
#define CMDC_API_PB_FILTER_DIRECTION_LAST            (3U)   /*! <@brief - Last value */


/**  @brief Content Sort Types
*/
typedef enum
{
    CMDC_API_PB_SORT_TYPE_UNDEF = 0,                           /*!< @brief Undefined value */
    CMDC_API_PB_SORT_TYPE_ALPHA,                                /*!< @brief Sort based on alphabetic chars */
    CMDC_API_PB_SORT_TYPE_BROADCASTDATETIME,                    /*!< @brief Sort based on broadcast time */
    CMDC_API_PB_SORT_TYPE_RELEVANCY,                            /*!< @brief - STRING - Sort based on relevancy. Relevancy rule to be constructed as a STRING by the caller. */
    CMDC_API_PB_SORT_TYPE_SEQ,                                  /*!< @brief Sort based on sequence */
    CMDC_API_PB_SORT_TYPE_SPECIAL_CHRONOLOGICAL,                /*!< @brief Sort based on Special Chronological */
    CMDC_API_PB_SORT_TYPE_STAR_RATING,                          /*!< @brief Sort based on Star Rating */
    CMDC_API_PB_SORT_TYPE_SEASON_NUMBER,                        /*!< @brief Sort based on Season number */
    CMDC_API_PB_SORT_TYPE_EPISODE_NUMBER,                       /*!< @brief Sort based on Episode number */
    CMDC_API_PB_SORT_TYPE_COUNTRY_OF_ORIGIN,                    /*!< @brief Sort based on Country of Origin */
    CMDC_API_PB_SORT_TYPE_YEAR_OF_RELEASE,                      /*!< @brief Sort based on Year of release */ /*Deprecated*/
    CMDC_API_PB_SORT_TYPE_TITLE,                                /*!< @brief Sort based on Title */
    CMDC_API_PB_SORT_TYPE_LAST_REFERRED_DATE_TIME,              /*!< @brief Sort based on Last referred date, time */
    CMDC_API_PB_SORT_TYPE_LOGICAL_CHANNEL_NUMBER,               /*!< @brief Sort based on Logical channel number */
    CMDC_API_PB_SORT_TYPE_SERVICE_ORDER,                        /*!< @brief Sort based on Service order */
    CMDC_API_PB_SORT_TYPE_SERVICE_NAME,                         /*!< @brief Sort based on Service name */
    CMDC_API_PB_SORT_TYPE_SERVICE_TYPE,                         /*!< @brief Sort based on Service type */
    CMDC_API_PB_SORT_TYPE_SORT_TITLE,                           /*!< @brief Sort based on Sort Title*/
    CMDC_API_PB_SORT_TYPE_PROVIDER,                             /*!< @brief Sort based on Provider */
    CMDC_API_PB_SORT_TYPE_EXHIBITION_DATETIME,                  /*!< @brief Sort based on exhibitionDateTime */
    CMDC_API_PB_SORT_TYPE_PRODUCTION_YEAR,                      /*!< @brief Sort based on Production Year */ /* CQ 1149482, CQ 1148986 */
    CMDC_API_PB_SORT_TYPE_POPULARITY,                           /*!< @brief Sort based on popularity */
    CMDC_API_PB_SORT_TYPE_PRICE,                                /*!< @brief Sort based on price */
    CMDC_API_PB_SORT_TYPE_PRIORITY,                             /*!< @brief Sort based on priority */
    CMDC_API_PB_SORT_TYPE_EXPIRY_DATE_TIME,                     /*!< @brief Sort based on expiryDateTime */
    CMDC_API_PB_SORT_TYPE_PURCHASE_DATE_TIME,                   /*!< @brief Sort based on purchaseDateTime */
    CMDC_API_PB_SORT_TYPE_DATE_TIME_ADDED,                      /*!< @brief Sort based on date and time asset added to system */
    CMDC_API_PB_SORT_TYPE_GROUP_ORDER,                          /*!< @brief Sort based on groupOrder */ /* ULive01756229 */
    CMDC_API_PB_SORT_TYPE_CONTENT_ORDER_NUMBER,                 /*!< @brief Sort based on content order number */
    CMDC_API_PB_SORT_TYPE_LAST                                  /*!< @brief Last value */
}CMDC_API_PB_Sort_Type_t;


/** @brief - Content sort Direction
*/
#define CMDC_API_PB_DIRECTION_UNDEF                (0U) /*!< @brief Indicates the sort direction is not required. This is required for CMDC v1 clients. */
#define CMDC_API_PB_DIRECTION_FORWARD              (1U) /*!< @brief Indicates the sort direction is forward. */
#define CMDC_API_PB_DIRECTION_BACKWARD             (2U) /*!< @brief Indicates the sort direction is backward. */
#define CMDC_API_PB_DIRECTION_LAST                 (3U) /*!< @brief Last value. */

typedef uint32_t CMDC_API_PB_Direction_t; /*!< Content sort direction. */

/** @brief - Content Size
*/

#define CMDC_API_PB_CONTENT_SIZE_UNDEF                 (0U)     /*!< @brief Undefined value*/
#define CMDC_API_PB_CONTENT_SIZE_BASIC                 (1U)     /*!< @brief Indicates requesting for basic content or response contains basic content*/
#define CMDC_API_PB_CONTENT_SIZE_STANDARD              (2U)     /*!< @brief Indicates requesting for content or response contains content*/
#define CMDC_API_PB_CONTENT_SIZE_DETAILED              (3U)     /*!< @brief Indicates requesting for detailed content or response contains detailed content*/
#define CMDC_API_PB_CONTENT_SIZE_LAST                  (4U)     /*!< @brief Last value */

typedef uint32_t CMDC_API_PB_Content_Size_t; /*!< Content Size. */

/** @brief - Products retrieval type
*/
#define CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF     (0U)     /*!< @brief Undefined value*/
#define CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_DEFAULT   (1U)     /*!< @brief Indicates requesting for only default product */
#define CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_ALL       (2U)     /*!< @brief Indicates requesting for all detailed products */
#define CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_LAST      (3U)     /*!< @brief Last value */

typedef uint32_t CMDC_API_PB_Product_Retrieval_Type_t; /*!< Products retrieval type #CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_UNDEF to #CMDC_API_PB_PRODUCT_RETRIEVAL_TYPE_LAST. */

/** @brief - Different Content search field types
*/
#define CMDC_API_PB_CONTENT_SEARCH_UNDEF       (0x0U)     /*!< @brief Undefined value */
#define CMDC_API_PB_CONTENT_SEARCH_TITLE       (0x1U)     /*!< @brief Indicates search will also be on Title */
#define CMDC_API_PB_CONTENT_SEARCH_CAST        (0x2U)     /*!< @brief Indicates search will also be on Cast */
#define CMDC_API_PB_CONTENT_SEARCH_SYNOPSIS    (0x4U)     /*!< @brief Indicates search will also be on Synopsis */
#define CMDC_API_PB_CONTENT_SEARCH_KEYWORD     (0x8U)     /*!< @brief Indicates search will also be on Keyword */
#define CMDC_API_PB_CONTENT_SEARCH_SORTTITLE   (0x10U)    /*!< @brief Indicates search will also be on SortTitle */
#define CMDC_API_PB_CONTENT_SEARCH_ALL         (0x1FU)    /*!< @brief Indicates Combination of all search fields */

/** @brief - Search prefix match type
*/
#define CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_UNDEF                  (0U)     /*!< @brief - Undefined value*/
#define CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_ANYWORD                (1U)     /*!< @brief - Indicates the prefix partial match is applied to any word with the string. */
#define CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_START_OF_STRING        (2U)     /*!< @brief - Indicates the prefix partial match is applied from the start of the string. */
#define CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_WHOLE_STRING           (3U)     /*!< @brief - Indicates the prefix partial match is applied for the whole string. */
#define CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_SEARCH_BY_FIELD        (4U)     /*!< @brief - Indicates the prefix partial match is applied for the Search Field string. */
#define CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_LAST                   (5U)     /*!< @brief - Last value */

/** @brief - Different classification Content search field types
*/
#define CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_UNDEF       (0x0U)     /*!< @brief Undefined value */
#define CMDC_API_PB_CLASSIF_CONTENT_SEARCH_TYPE_NAME       (0x1U)     /*!< @brief Indicates search will also be on Title */

/** @brief - Search classification prefix match type
*/
#define CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_UNDEF                  (0U)     /*!< @brief - Undefined value*/
#define CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_ANYWORD                (1U)     /*!< @brief - Indicates the prefix partial match is applied to any word with the string. */
#define CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_START_OF_STRING        (2U)     /*!< @brief - Indicates the prefix partial match is applied from the start of the string. */
#define CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_WHOLE_STRING           (3U)     /*!< @brief - Indicates the prefix partial match is applied for the whole string. */
#define CMDC_API_PB_CLASSIF_SEARCH_PREFIX_MATCH_TYPE_LAST                   (4U)     /*!< @brief - Last value */

/** @brief - facet sort values
*/
#define CMDC_API_PB_FACET_SORT_TYPE_UNDEF                  (0U)     /*!< @brief - Undefined value*/
#define CMDC_API_PB_FACET_SORT_TYPE_ALPHA                  (1U)     /*!< @brief - Indicates facet sort type is alpha. */
#define CMDC_API_PB_FACET_SORT_TYPE_COUNT                  (2U)     /*!< @brief - Indicates facet sort type is count. */
#define CMDC_API_PB_FACET_SORT_TYPE_LAST                   (3U)     /*!< @brief - Last value */

/** @brief - facet text values
*/
#define CMDC_API_PB_FACET_TEXT_TYPE_UNDEF                  (0x0U)     /*!< @brief Undefined value*/
#define CMDC_API_PB_FACET_TEXT_TYPE_TITLE                  (0x1U)     /*!< @brief Indicates facet text type is title. */
#define CMDC_API_PB_FACET_TEXT_TYPE_CAST                   (0x2U)     /*!< @brief Indicates facet text type is cast. */
#define CMDC_API_PB_FACET_TEXT_TYPE_KEYWORD                (0x4U)     /*!< @brief Indicates facet text type is keyword. */
#define CMDC_API_PB_FACET_TEXT_TYPE_ALL                    (0x7U)     /*!< @brief Last value */


/** @brief - ******* FILTER CONFIGURATION *********** */


/*!
 * @brief
 * Filter Parameters for all kinds of CMDC request
 */
typedef enum
{
    CMDC_API_FILTER_S_PROFILE_ID,                               /*! <@brief - Profile Id */
    CMDC_API_FILTER_SYSLNG_LANGUAGE,                            /*! <@brief - ISO639 Language code 3 letters lang code optional field */
    CMDC_API_FILTER_S_CATALOGUE_ID,                             /*! <@brief - Catalogue id filter */
    CMDC_API_FILTER_B_ADULT,                                    /*! <@brief - Filter content based on their Adult flag */
    CMDC_API_FILTER_I_PARENTAL_RATING,                          /*! <@brief - Filter classification based on their parental rating. All classifications whose parental rating is greater than the specified parental rating will be filtered out.*/
    CMDC_API_FILTER_I_DIRECTION,                                /*! <@brief - Determine the direction in which the contents are walked. Refer CMDC_API_FILTER_DIRECTION_ */
    CMDC_API_FILTER_I_SKIP_INDEX,                               /*! <@brief - Number of contents to skip before returning the first content */
    CMDC_API_FILTER_I_COUNT,                                    /*! <@brief - For Content List. Number of contents to return(0 to 255) */
    CMDC_API_FILTER_I_SOURCE,                                   /*! <@brief - Filter contents based on their source. Refer CMDC_API_PB_CONTENT_SOURCE_ */
    CMDC_API_FILTER_S_COUNTRY,                                  /*! <@brief - 3 letter Country code */

    CMDC_API_FILTER_S_COLLAPSING_LOCATOR,                       /*! <@brief - Returns instances of the collapsed instances content identified by this specific locator. */
    CMDC_API_FILTER_SYSLOC_CLASSIFICATION_ID,                   /*! <@brief - Classification id to filter on demand contents.  */
    CMDC_API_FILTER_I_EXPANDED,                                 /*! <@brief - Expanded level [0 - 255] */
    CMDC_API_FILTER_S_CLASSIFICATION_DISPLAYNAME,               /*! <@brief - Filter classification by display name */
    CMDC_API_FILTER_S_CLASSIFICATION_QUERYPARAMETER,            /*! <@brief - Filter classification by query parameter */

    CMDC_API_FILTER_SYSLOC_CONTENT_ID,                          /*! <@brief - Content Identifier */
    CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID,                 /*! <@brief - Content Instance Identifier */
    CMDC_API_FILTER_I_CONTENT_SIZE,                             /*! <@brief - Indicates whether content or a detailed content to be returned. Default is #CMDC_API_PB_CONTENT_SIZE_DETAILED */
    CMDC_API_FILTER_I_PRODUCT_RETRIEVAL_TYPE,                   /*! <@brief - Indicates whether default product or all products within each content to be returned. */
    CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID,                    /*! <@brief - Content Group Id */
    CMDC_API_FILTER_I_MEMBER_NUM,                               /*! <@brief - Represents the member number of the content */

    CMDC_API_FILTER_SYSLOC_CHANNEL,                             /*! <@brief - Filter on channel.Channel is represented as a dvb triplet: dvb://onid.tsid.sid.*/
    CMDC_API_FILTER_S_BROADCASTER,                              /*! <@brief - Filter on broadcaster. */
    CMDC_API_FILTER_S_GENRE,                                    /*! <@brief - Filter on genre and subgenre, Array of genres can be set, format should be genre~subgenre */
    CMDC_API_FILTER_I_STAR_RATING,                              /*! <@brief - Filter content on their star rating. */
    CMDC_API_FILTER_I_VIDEO_FORMAT,                             /*! <@brief - Contents based on their video format. Refer CMDC_API_PB_CONTENT_VIDEO_FORMAT_. */
    CMDC_API_FILTER_SYSTIME_BROADCAST_START_DATE_TIME,          /*! <@brief - broadcast/content start time. It is the number of seconds since Epoch */
    CMDC_API_FILTER_SYSTIME_BROADCAST_END_DATE_TIME,            /*! <@brief - broadcast/content end time. It is the number of seconds since Epoch */
    CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_START_DATE_TIME,    /*! <@brief - broadcast/content start time to be set facet. It is the number of seconds since Epoch */
    CMDC_API_FILTER_SYSTIME_FACET_BROADCAST_END_DATE_TIME,      /*! <@brief - broadcast/content end time to be set facet. It is the number of seconds since Epoch */
    CMDC_API_FILTER_I_DURATION,                                 /*! <@brief - content/event duration. It is the number of seconds since Epoch */
    CMDC_API_FILTER_I_YEAR_OF_RELEASE_START,                    /*! <@brief - Year of release - Start Year. It is the number of seconds since Epoch */ /*Deprecated*/
    CMDC_API_FILTER_I_YEAR_OF_RELEASE_END,                      /*! <@brief - Year of release - End Year. It is the number of seconds since Epoch */ /*Deprecated*/
    CMDC_API_FILTER_I_PRICE_TYPE_FILTER,                        /*! <@brief - Filters content based on their list price. */
    CMDC_API_FILTER_I_FACET_TYPE,                               /*! <@brief - Combination of bitmasks #CMDC_API_PB_CONTENT_FACET_SOURCE, #CMDC_API_PB_CONTENT_FACET_CHANNEL, #CMDC_API_PB_CONTENT_FACET_BROADCASTER, #CMDC_API_PB_CONTENT_FACET_GENRE, #CMDC_API_PB_CONTENT_FACET_TARIFF, #CMDC_API_PB_CONTENT_FACET_VIDEO_FORMAT, #CMDC_API_PB_CONTENT_FACET_BROADCAST_DATETIME, #CMDC_API_PB_CONTENT_FACET_AUDIO_LANGUAGE can be used. It Returns the number of facet types and the number of contents associated to each in the response.  */

    CMDC_API_FILTER_SYSLOC_DEFAULT_PRODUCT_CLASSIFICATION_ID,   /*! <@brief - Classification id to feed as input to the default product algorithm.  */
    CMDC_API_FILTER_S_SEARCH_STRING,                            /*! <@brief - The string to be searched */
    CMDC_API_FILTER_I_SEARCH_FIELD_TYPE,                        /*! <@brief - This indicates search should on title, cast, synopsis or combination of these. Refer CMDC_API_PB_CONTENT_SEARCH_BY_ */
    CMDC_API_FILTER_S_LOCATOR,                                  /*! <@brief - Returns contents from this content locator.  */
    CMDC_API_FILTER_I_SEASON_NUMBER,                            /*! <@brief - Filter based on the Season number of the series */
    CMDC_API_FILTER_I_EPISODE_NUMBER,                           /*! <@brief - Filter based on the Episode number of the season */
    CMDC_API_FILTER_S_KEYWORD,                                  /*! <@brief - Filter based on the List of keywords provided */
    CMDC_API_FILTER_I_AUDIO_TYPE,                               /*! <@brief - Filter based on the audio type provided. Refer CMDC_API_PB_AUDIO_TYPE_ */
    CMDC_API_FILTER_I_ASPECT_RATIO,                             /*! <@brief - Filter based on the aspect ration provided. Refer CMDC_API_PB_ASPECT_RATIO_ */
    CMDC_API_FILTER_B_CATCH_UP,                                 /*! <@brief - Filter the catch up enabled events. */
    CMDC_API_FILTER_B_RESTART,                                  /*! <@brief - Filter the restart enabled events. */
    CMDC_API_FILTER_I_CONTENT_USAGE_CLASSIFICATION_TYPE,        /*! <@brief - Filter based on the content usage classification type. Refer CMDC_API_CONTENT_USAGE_CLASSIFICATION_TYPE_ */
    CMDC_API_FILTER_I_GROUP_TYPE,                               /*! <@brief - Filter based on the content group type. Refer CMDC_API_PB_CONTENT_GROUP_TYPE */
    CMDC_API_FILTER_B_EXCLUDE_GROUP,                            /*! <@brief - If set to true then Filters out (exclude) group content from results if set true. Else include group content in results. */
    CMDC_API_FILTER_SYSLNG_AUDIO_LANGUAGE,                      /*! <@brief - Filter based on Audio Language. 3 letters language code. */
    CMDC_API_FILTER_SYSLNG_SUBTITLE_LANGUAGE,                   /*! <@brief - Filter based on subtitle language. 3 letters language code. */

    CMDC_API_FILTER_SYSLOC_PRODUCT_ID,                          /*! <@brief - Content Instance Identifier */
    CMDC_API_FILTER_I_CLIENT_TYPE,                              /*! <@brief - Client type indicating the context of the CPE for the recommendations. */
    CMDC_API_FILTER_S_COUPON_ID,                                /*!< @brief - Coupon id to return. */
    CMDC_API_FILTER_I_COMMUNICATION_ID,                         /*!< @brief - Message that has been clicked in the format offerId,communicationId. */
    CMDC_API_FILTER_SYSLOC_PRODUCT_PROPOSAL_ID,                 /*!< @brief - Product that is being purchased/reserved and optional proposal id to be set. */
    CMDC_API_FILTER_I64_PRODUCT_PRICE,                          /*!< @brief - Product Price at which product to be reserved/purchased. */
    CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID,            /*! <@brief - Parental Classification id */
    CMDC_API_FILTER_B_COLLAPSE,                                 /*! <@brief - Controls whether collapsing is applied to results.True means collapsing applied Default: True */
    CMDC_API_FILTER_S_OTHER_IDENTIFIER,                         /*! <@brief - Other identifier to retrieve content for. This field is formatted to identify the type of other identifier  */
    CMDC_API_FILTER_S_JUMP,                                     /*! <@brief - Used to jump to a location in the content list where the start of the content title matches the characters specified by the jump parameter.  The returned content list is from the location identified by the jump. Jump only applies with sort is of type alpha */
    CMDC_API_FILTER_B_WRAP,                                     /*! <@brief - If set to #CMDC_API_BOOLEAN_TRUE, when the end of list is reached, the list will wrap around. */

  /*CMDC_API_FILTER_I_SERVICE_ID,                               ! <@brief - Filter based on the List of Service id */
    CMDC_API_FILTER_S_SERVICE_TYPE,                             /*! <@brief - Filter based on the service type */
    CMDC_API_FILTER_S_NAME,                                     /*! <@brief - Filter based on the Service title */
    CMDC_API_FILTER_S_DESCRIPTION,                              /*! <@brief - Filter based on the Service description */
    CMDC_API_FILTER_I_EVENT_COUNT,                              /*! <@brief - The number of events to return for a service within the specified window [1..65535]*/

    CMDC_API_FILTER_I_OFFER_ID,                                 /*! <@brief - Offer id to request properties for */
    CMDC_API_FILTER_S_CURRENCY,                                 /*! <@brief - The currency for which to return the price */
    CMDC_API_FILTER_I_CA_SYSTEM_ID,                             /*! <@brief - Identifies the CA system */

    CMDC_API_FILTER_S_VERSION,                                  /*! <@brief - STB's software version */
    CMDC_API_FILTER_I_SEARCH_PREFIX_MATCH_TYPE,                 /*! <@brief - defines the search type, defines whether the prefix partial match is applied to any word or from start of the string. Refer CMDC_API_PB_SEARCH_PREFIX_MATCH_TYPE_*/
    CMDC_API_FILTER_B_IS_PURCHASABLE,                           /*! <@brief - Only keyword string(flag) '&isPurchasable' is appended if CMDC_API_BOOLEAN_TRUE is set . If CMDC_API_BOOLEAN_FALSE is set filter is ignored */
    CMDC_API_FILTER_B_IS_PLAYABLE,                              /*! <@brief - Only keyword string(flag) '&isPlayable' is appended if CMDC_API_BOOLEAN_TRUE is set . If CMDC_API_BOOLEAN_FALSE is set filter is ignored */
    CMDC_API_FILTER_S_PROVIDER_GROUP_ID,                        /*! <@brief - The set of provider groups about which to return information. */
    CMDC_API_FILTER_S_TITLE_SORT,                               /*! <@brief - Deprecated Title Sort */
    CMDC_API_FILTER_S_DEVICE_TYPE,                              /*! <@brief - The client device type id string, used when multiple device type are allocated to the same regions id, but have distinct catalogues */

    CMDC_API_FILTER_S_CLIENT_ID,                                /*! <@brief - Client ID allowing identifying the CPE making the request */
    CMDC_API_FILTER_I_CLASSIFICATION_TYPE,                      /*! <@brief - Classification type */
    CMDC_API_FILTER_S_REGION_ID,                                /*! <@brief - Region Id filter */
    CMDC_API_FILTER_I_DELIVERY_TYPE,                            /*! <@brief - DeliveryType filter Refer CMDC_API_PB_CONTENT_DELIVERY_TYPE_ */
    CMDC_API_FILTER_S_LOCATION_ID,                              /*! <@brief - Location Id Filter */
    CMDC_API_FILTER_S_CLASSIFICATION_KEY,                       /*! <@brief - List of classification keys to retrieve the detail for. used in classification detail api */
    CMDC_API_FILTER_S_SERVICE_GENRE,                            /*! <@brief - Service genre filter for grid api and service api */
    CMDC_API_FILTER_I_PRODUCTION_YEAR_START,                    /*! <@brief - Production Year - Start year is an integer identifying the year */ /* CQ 1149482, CQ 1148986 */
    CMDC_API_FILTER_I_PRODUCTION_YEAR_END,                      /*! <@brief - Production Year - End year is an integer identifying the year */ /* CQ 1149482, CQ 1148986 */
    CMDC_API_FILTER_SYSLOC_SERVICE_LIST,                             /*! <@brief - Comma separated list of CMDC service ID */
    CMDC_API_FILTER_I_CHUNK_INDEX,                              /*! <@brief - The chunk number of the first chunk to return in the contentmedia response */
    CMDC_API_FILTER_B_CAROUSEL,                                 /*! <@brief - If set to #CMDC_API_BOOLEAN_TRUE, when the end of list is reached, results are returned from the beginning like a continuous loop. */
    CMDC_API_FILTER_S_MARKETING_TARGET,                         /*! <@brief - Identifies the marketing target area to obtain the offers for */
    CMDC_API_FILTER_SYSLNG_AUDIO_OR_SUBTITLE_LANGUAGE,          /*! <@brief - Will filter for either audioLanguage or subtitleLanguage matching the filter value */
    CMDC_API_FILTER_I_FACET_COUNT,                              /*! <@brief - Limit number of facet values returned per facet field */
    CMDC_API_FILTER_I_FACET_SORT,                               /*! <@brief - Sort facet values within each facet field . Refer CMDC_API_PB_FACET_SORT_TYPE_ .*/
    CMDC_API_FILTER_I_FACET_TEXT,                               /*! <@brief - The textList parameter is a comma separated list of one or more text .*/
    CMDC_API_FILTER_I_TIME_REGION,                              /*! <@brief - Identifies the region with the specified country to return the time offset for.*/
    CMDC_API_FILTER_S_NCID_MASK,                                /*! <@brief - The NCID mask used to filter content based on entitlements.*/
    CMDC_API_FILTER_I_PANEL,                                    /*! <@brief - The Panel indicating the context of the CPE for the recommendations.*/
    CMDC_API_FILTER_I_SERIES_ID,                                /*! <@brief - Series Id filter */
    CMDC_API_FILTER_I_CONTENT_RATING,                           /*! <@brief - Rating given to the content by user */
    CMDC_API_FILTER_I_OFFSET,                                   /*! <@brief - Numerical value used as an offset from the first suggestion, used for paging, zero based.*/
    CMDC_API_FILTER_B_IS_ENTITLED,                              /*! <@brief - Only keyword string(flag) '&isEntitled' is appended if CMDC_API_BOOLEAN_TRUE is set . If CMDC_API_BOOLEAN_FALSE is set filter is ignored */
    CMDC_API_FILTER_B_FILTER_IS_ENTITLED,                       /*! <@brief - Filter parameter is appended to entitled filter for eg [&filter=entitled~true] is appended if CMDC_API_BOOLEAN_TRUE is set . If CMDC_API_BOOLEAN_FALSE is set ,filter is  configured with  false  eg [&filter=entitled~false]  */
    CMDC_API_FILTER_S_LOCALE,                                   /*! <@brief - 3 letter Country code */
    CMDC_API_FILTER_S_CONTRIBUTOR_ID,                           /*! <@brief - Used for 6 degrees, can be used to request extra metadata related to the credit, or find additional content to which the contributor is associated */
    CMDC_API_FILTER_S_CA_PARAMETER_NAME,                        /*! <@brief - Allow only content that contains this caPArameter name. Applies only to LTV content */
    CMDC_API_FILTER_I_SERVICE_DELIVERY_TYPE,                    /*! <@brief - refer #CMDC_API_PB_SERVICE_DELIVERY_TYPE */
    CMDC_API_FILTER_B_CATCHUP_AVAILABALE,                       /*! <@brief - filter catchUpAvailable=true returns LTV contents which has corresponding VOD instance for catchup */
    CMDC_API_FILTER_I_LABEL_COUNT,                              /*! <@brief - Filter for labelled multi word suggestion API. Number of contents per field to return(0 to 255) */
    CMDC_API_FILTER_B_LIKE_OR_DISLIKE_CONTENT,                  /*! <@brief - filter like=true which is used for like/dislike the content as part of CONTENT_RATING_POST */
    CMDC_API_FILTER_B_HAS_PARENT_GROUP,                         /*! <@brief - Filter for has parent group */
    CMDC_API_FILTER_S_CLASSIFICATION_SEARCH,                    /*! <@brief - Filter for the classification string to be searched */
    CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_FIELD_TYPE,         /*! <@brief - Filter which indicates classification search should on what field type*/
    CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_PREFIX_MATCH_TYPE,  /*! <@brief - Filter which defines the classification search type, defines whether the prefix partial match is applied to any word or from start of the string. Refer CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_PREFIX_MATCH_TYPE */
    CMDC_API_FILTER_B_EMPTY_GROUPS,                             /*! <@brief - Filter which sets the Empty Groups, whether to filter the groups without episodes. */
    CMDC_API_FILTER_LAST                                        /*!< @brief - Last Filter type */
}CMDC_API_Filter_Params_t;

/*!
 * @brief
 * Union containing array of each datatype, for configuring the filter parameters for the request.
 */

typedef union
{
    CMDC_API_Boolean_Type_t *bool_value;        /*!< @brief Array of Boolean values */
    uint32_t                *int_value;         /*!< @brief Array of Integer[<=32] values */
    SYSTEMSTRING_Handle     *str_handle;        /*!< @brief Array of string values */
    SYSTEMLOCATOR_Handle    *sysloc_handle;     /*!< @brief Array of System locator values */
    SYSTEMLANG_ISO639       *syslang_handle;    /*!< @brief Array of System lang values */
    SYSTEMTIME_TIMEDATE     *time_value;        /*!< @brief Array of System Time values */
    xint64_t                *int64_value;       /*!< @brief Array of Integer[64] values */
}CMDC_API_Filter_Sort_Value_t;

/*!
 * @brief
 * Filter Info to configure the filter parameters for the request.
 */

typedef struct
{
   CMDC_API_Filter_Params_t  filter_param_id;    /*!< @brief Filter parameters. This Filter ID (name) also represents the data type of its own. */

   uint32_t                  num_of_values;      /*!< @brief Number of filter values associated to the union of 'value' */
   CMDC_API_Filter_Sort_Value_t value;           /*!< @brief List of Filter values */
}CMDC_API_Filter_Info_t;


/** @brief ******* SORT CONFIGURATION  *********** */


/*!
 * @brief
 * Sort Info to configure the sort parameters for the request.
 */

typedef struct
{
   CMDC_API_PB_Sort_Type_t sort_criteria;      /*!< @brief Sort parameters. This Sort ID (name) also represents the data type of its own. */
   CMDC_API_PB_Direction_t sort_direction;     /*!< @brief Sort based on Direction. Will be either FORWARD or BACKWARD. Refer CMDC_API_DIRECTION_ */
   uint32_t num_of_values;                     /*!< @brief Number of sort values associated to the union of 'value' */
   CMDC_API_Filter_Sort_Value_t value;         /*!< @brief List of Sort values */
}CMDC_API_Sort_Info_t;

/**
 *@}
 * End of group
*/

#ifdef __cplusplus
}
#endif
/* @} */


/** For the compatiability issue
*/
#define CMDC_API_FILTER_I_CURRENCY          CMDC_API_FILTER_LAST


#endif/* _CMDC_FILTER_SORT_H */

