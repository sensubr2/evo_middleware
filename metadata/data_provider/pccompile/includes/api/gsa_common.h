/******************************************************************************
*           Copyright (c) 2010       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Data Provider                                       *
*  Task/Module Name    :  Global Search Module								  *
*  File Name           :  gsa_common.h	                                      *
*  Author              :  Satish Kumar Reddy                                  *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for Global Search Module.                *
*                      :  Common gsa.h Defines are included                   *
******************************************************************************/
#ifndef _GSA_COMMON_H_
#define _GSA_COMMON_H_

#define GSA_MAX_SORT_CRITERIA		(10U)   /*!< @brief Maximum Sort criteria supported. */


/* This is required for the storing the content id and instance id url in the
   locator, returned as part of CMDC or MRDVR or nPVR response from the server.
sdbm_util.h*/
#define GSA_MAX_LOCATOR_URI_LENGTH   (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)     /*!< @brief Maximum length of Content identifier */


#ifdef MW_SERVICES_GSA_MAX_NUM_OF_PLUGINS
#define GSA_MAX_NUM_OF_PLUGINS  (MW_SERVICES_GSA_MAX_NUM_OF_PLUGINS)
#else
#define GSA_MAX_NUM_OF_PLUGINS  (2U)
#endif /* MW_SERVICES_GSA_MAX_NUM_OF_PLUGINS */


#ifdef MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN
#define GSA_MAX_CONTENT_IDENTIFIER_LEN  (MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN)
#endif

/*! @brief Enuemration listing the Search Results Sort Orders exposed by GSA. */
typedef enum GSA_SORT_ORDER_
{
    GSA_SORT_ORDER_UNDEF,        /*!< @brief Undefined Result Sort Order. */
    GSA_SORT_ORDER_ASCENDING,    /*!< @brief Results sorted in Ascending Order. */
    GSA_SORT_ORDER_DESCENDING,   /*!< @brief Results sorted in Descending Order. */
    GSA_SORT_ORDER_LAST_VALUE    /*!< @brief Last Value of Result Sort Order. */
}GSA_SORT_ORDER;


/*! @brief Enumeration listing the result fields on which sorting is supported. */
typedef enum GSA_SORT_FIELD_
{
    GSA_RESULT_SORT_FIELD_UNDEF,    /*!< @brief Undefined Field. */
    GSA_RESULT_SORT_FIELD_RESULT_NAME,   /*!< @brief Sort on Result Name. */
    GSA_RESULT_SORT_FIELD_START_TIME,    /*!< @brief Sort on Scheduled Start Time of result. */
    GSA_RESULT_SORT_FIELD_RESULT_SOURCE, /*!< @brief Sort based on Result Source. */
    GSA_RESULT_SORT_FIELD_ARTIST_NAME,   /*!< @brief Sort based on Artist name. */
    GSA_RESULT_SORT_FIELD_ALBUM_NAME,    /*!< @brief Sort based on Album name. */
    GSA_RESULT_SORT_FIELD_RELEVANCY,     /*!< @brief Sort based on Relevancy. */
    GSA_RESULT_SORT_FIELD_ADDED_TIME,    /*!< @brief Sort based on Added Time. */
    GSA_RESULT_SORT_FIELD_VIEWED_TIME,      /*!< @brief Sort based on viewed Time. */
    GSA_RESULT_SORT_FIELD_EXPIRATION_TIME,  /*!< @brief Sort based on time to expire. */
    GSA_RESULT_SORT_FIELD_DATE,             /*!< @brief Sort based on date. */
    GSA_RESULT_SORT_SONG_TITLE,             /*!< @brief Sort based on song title. */
    GSA_RESULT_SORT_FIELD_SORT_NAME,        /*!< @brief Sort on Sort Name(Not the actaual name). */
    GSA_RESULT_SORT_FIELD_STAR_RATING,       /*!< @brief Sort based on Star Rating. */
    GSA_RESULT_SORT_FIELD_YEAR_OF_RELEASE,   /*!< @brief Sort based on Year of Release. */
    GSA_RESULT_SORT_FIELD_GENRE,             /*!< @brief Sort based on Genre. */
    GSA_RESULT_SORT_FIELD_VIDEO_TYPE,        /*!< @brief Sort based on Video Type - 3D, HD, SD. (The
                                                  sort order for this field is #GSA_SORT_ORDER_UNDEF.) */
    GSA_RESULT_SORT_FIELD_SPECIAL_CHRONOLOGICAL, /*!< @brief Results to be ordered as: Current Broadcast events,
                                                      Video-on-Demand Assets, DVR Events,
                                                      Broadcast future events. (The corresponding
                                                      sort order for the field is #GSA_SORT_ORDER_UNDEF.) */
    GSA_RESULT_SORT_FIELD_SEQUENCE,       /*!< @brief Sort based on Sequence.
                                                 Applicable only for Remote SI, VOD and Group contents. */
    GSA_RESULT_SORT_FIELD_VIEWED_STATUS,     /*!< @brief Sort based on viewed status of content, applicable
                                                  for DVR source only. The Ascending sort order implies
                                                  unviewed contents listed first & then viewed contents
                                                  and viceversa for descending sort order. */
    GSA_RESULT_SORT_FIELD_SERIES_NAME,       /*!< @brief Sort based on series name of content, currently
                                                  applicable for DVR source only. */
    GSA_RESULT_SORT_FIELD_DEFAULT,       /*!< @brief
                                               Sort field if chosen by the client,plugin is at freedom
                                               to choose its default sort order.
                                               GSA by no way shall gurantee any sorted set of results in
                                               multiple plugins are chosen for given search criteria */
    GSA_RESULT_SORT_FIELD_SEASON_NUMBER,          /*!< @brief Sort on season number:
                                                        This sort filed is going to use sources SI,DVR and VOD */
    GSA_RESULT_SORT_FIELD_EPISODE_NUMBER,         /*!< @brief Sort on episode number:
                                                        This sort filed is going to use sources SI,DVR and VOD */
    GSA_RESULT_SORT_FIELD_LOGICAL_CHANNEL_NUMBER, /*!< @brief Sort on Logical Channel Number */
    GSA_RESULT_SORT_FIELD_POPULARITY_RATING,           /*!< @brief Sort on popularity number: This sort filed is going to use sources SI,DVR and VOD */
    GSA_RESULT_SORT_FIELD_EXHIBITION_TIME,      /*!< @brief sort on Exhibition time: This sort field is going to use sources SI,DVR and VOD */
    GSA_RESULT_SORT_FIELD_DOWNLOAD_END_TIME,    /*!< @brief sort on download end time of downloaded PDL contents(DVR & Group contents) */
    GSA_RESULT_SORT_FIELD_RECORDED_DURATION,    /*!< @brief sort on recorded duration */
    GSA_RESULT_SORT_FIELD_SERIES_FIRST,         /*!< @brief Sort Series items first */
    GSA_RESULT_SORT_FIELD_LAST_VALUE     /*!< @brief Last Value of Sort Field type. */
}GSA_SORT_FIELD;

/*! @brief Structure used to set the Sort Criterion for a Search or Autocomplete Session. */
typedef struct GSA_SORT_CRITERION_
{
    GSA_SORT_FIELD field_type;   /*!< @brief Field on which to sort the search results. */
    GSA_SORT_ORDER order_type;   /*!< @brief Order of the search results. */
}GSA_SORT_CRITERION;


/*! @brief Structure used to set Multi-level Sort options for a Search or Autocomplete Session. */
typedef struct GSA_SORT_CRITERIA_LIST_
{
    GSA_SORT_CRITERION criteria[GSA_MAX_SORT_CRITERIA];  /*!< @brief Sort Criteria to be applied */
    uint32_t num_sort_criterion;                         /*!< @brief Number of Sort criteria Set */
}GSA_SORT_CRITERIA_LIST;

#endif /* _GSA_COMMON_H_ */
