/*****************************************************************************
*  Copyright (c) 2013  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : PPSC(Personal Planner Server - Client)
*  File Name         : ppsc_api.h
*  Author            : Amit Katyal
*  Originated        :
*
*  Description       : This file contains the declaration of the PPSC public
*                      interfaces and data structures
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef  __PPSC_API_H_
#define __PPSC_API_H_


/*!
 *  @brief PPS-C Client's API Status
 */
typedef uint32_t PPSC_API_STATUS;

/*!
 *  @brief PPS-C Request Handle
 */

typedef uint32_t PPSC_API_REQUEST_HANDLE;

typedef void* PPSC_TAG;


#define PPSC_COMP_ID                            (104)

#define PPSC_IF_ID_GENERAL                      (1)

#define PPSC_API_INVALID_REQUEST_HANDLE         (-1)
#define PPSC_API_INVALID_CLIENT_HANDLE          (-1)

#define PPSC_API_MAX_HTTP_ERROR_CODE_LEN        (64)    /* Maximum HTTP error code string length */

#define PPSC_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS)         \
      SYSTEM_MAKE_COMPONENT_STATUS(COMP_COMP_ID, COMP_IF_ID, SEVERITY, STATUS)


#define PPSC_API_STATUS_OK                                                         \
									  ( PPSC_MAKE_COMPONENT_STATUS(PPSC_COMP_ID,   \
										   PPSC_IF_ID_GENERAL,					   \
										   SEVERITY_NONE,  0x00000000) )


#define PPSC_API_STATUS_NOT_OK                           \
									  ( PPSC_MAKE_COMPONENT_STATUS(PPSC_COMP_ID,   \
										   PPSC_IF_ID_GENERAL,					   \
										   SEVERITY_SEVERE,  0x00000001) )

#define PPSC_API_STATUS_INVALID_PARAMETER                \
									  ( PPSC_MAKE_COMPONENT_STATUS(PPSC_COMP_ID,   \
										PPSC_IF_ID_GENERAL, 					   \
										SEVERITY_SEVERE, 0x00000003) )

#define PPSC_API_STATUS_FEATURE_NOT_SUPPORTED            \
									  ( PPSC_MAKE_COMPONENT_STATUS(PPSC_COMP_ID,   \
										PPSC_IF_ID_GENERAL, 					   \
										SEVERITY_FATAL, 0x00000004) )


#define PPSC_API_STATUS_INVALID_REQUEST_HANDLE           \
									  ( PPSC_MAKE_COMPONENT_STATUS(PPSC_COMP_ID,   \
										PPSC_IF_ID_GENERAL, 					   \
										SEVERITY_FATAL, 0x00000005) )



#define PPSC_API_STATUS_EXCEEDING_MAX_NUMBER_OF_CLIENTS  \
									  ( PPSC_MAKE_COMPONENT_STATUS(PPSC_COMP_ID,   \
										PPSC_IF_ID_GENERAL, 					   \
										SEVERITY_FATAL, 0x00000006) )


#define PPSC_API_STATUS_UNINTIALIZED                     \
									  ( PPSC_MAKE_COMPONENT_STATUS(PPSC_COMP_ID,   \
										PPSC_IF_ID_GENERAL, 					   \
										SEVERITY_FATAL, 0x00000007) )


#define PPSC_API_STATUS_REQUEST_FAILED                   \
									  ( PPSC_MAKE_COMPONENT_STATUS(PPSC_COMP_ID,   \
										PPSC_IF_ID_GENERAL, 					   \
										SEVERITY_FATAL, 0x00000008) )

#define PPSC_API_STATUS_BOOKING_CONFLICT                 \
									  ( PPSC_MAKE_COMPONENT_STATUS(PPSC_COMP_ID,   \
										PPSC_IF_ID_GENERAL, 					   \
										SEVERITY_FATAL, 0x00000009) )


#define PPSC_API_STATUS_REQUEST_TIMEOUT                  \
									  ( PPSC_MAKE_COMPONENT_STATUS(PPSC_COMP_ID,   \
										PPSC_IF_ID_GENERAL, 					   \
										SEVERITY_FATAL, 0x0000000A) )

/*!
 *  @brief Error status
 */
typedef enum _ppsc_api_error_status_
{
    PPSC_API_ERROR_STATUS_UNDEF,                        /*!< @brief Undefined error status. */
    PPSC_API_ERROR_STATUS_INTERNAL_ERROR,               /*!< @brief Error due to internal failure. */
    PPSC_API_ERROR_STATUS_COMMUNICATION_ERROR,          /*!< @brief Error due to HTTP communication failure. */
    PPSC_API_ERROR_STATUS_INTERNAL_SERVER_ERROR,        /*!< @brief Error due to internal server error. */
    PPSC_API_ERROR_STATUS_SERVER_NOT_IMPLEMENTED,       /*!< @brief Error due to implementation unavailability in server. */
    PPSC_API_ERROR_STATUS_SERVICE_UNAVAILABLE,          /*!< @brief Error due to service unavailability. */
    PPSC_API_ERROR_STATUS_BAD_REQUEST,                  /*!< @brief Error due to due to one or more parameters
                                                                    or headers used incorrectly. */
    PPSC_API_ERROR_STATUS_NOT_AUTHORIZED,               /*!< @brief Error due to unauthorization. */
    PPSC_API_ERROR_STATUS_BOOKING_NOT_AUTHORIZED,       /*!< @brief Error due to unauthorized booking. */
    PPSC_API_ERROR_STATUS_RECORDING_NOT_AUTHORIZED,     /*!< @brief Error due to unauthorized recording. */
    PPSC_API_ERROR_STATUS_CHANNEL_NOT_AUTHORIZED,       /*!< @brief Error due to unauthorized channel. */
    PPSC_API_ERROR_STATUS_DISK_SPACE_CONFLICT_DETECTED, /*!< @brief Error due to detection of disk space conflict. */
    PPSC_API_ERROR_STATUS_TUNER_CONFLICT_DETECTED,      /*!< @brief Error due to detection of tuner conflict. */
    PPSC_API_ERROR_STATUS_PVR_CONFLICTS,                /*!< @brief Error due to pvr conflicts. */
    PPSC_API_ERROR_STATUS_PRIVACY_CHECK_FAILED,         /*!< @brief Error due to failure of privacy check. */
    PPSC_API_ERROR_STATUS_FORBIDDEN,                    /*!< @brief Error due to resource forbidden. */
    PPSC_API_ERROR_STATUS_RESOURCE_ALREADY_EXISTS,      /*!< @brief Error due to existence of resource already. */
    PPSC_API_ERROR_STATUS_CDS_OBJECT_ID_DOES_NOT_EXIST, /*!< @brief Error due to non existence of CDS object id. */
    PPSC_API_ERROR_STATUS_RESOURCE_DOES_NOT_EXIST,      /*!< @brief Error due to non existence of resource. */
    PPSC_API_ERROR_STATUS_INVALID_ACCEPT_HEADER,        /*!< @brief Error due to invalid accept header. */
    PPSC_API_ERROR_STATUS_TRANSACTION_TIMEOUT,          /*!< @brief Error due to transaction timeout.
                                                                    Remote PVR could not be contacted via the network
                                                                    to execute the requested action. */
    PPSC_API_ERROR_STATUS_MISSING_METADATA,             /*!< @brief Error due to missing of metadata. Catalog subsystem 
                                                                    couldn't provide metadata information. */
    PPSC_API_ERROR_STATUS_LAST_VALUE = 0xFFFFFFFF       /*!< @brief Last value of error status. */
} PPSC_API_ERROR_STATUS;


/*!
 *  @brief Config Info Param Type
 */
typedef enum _ppsc_api_config_info_param_type
{
    PPSC_API_CONFIG_INFO_PARAM_TYPE_START,
    PPSC_API_CONFIG_INFO_PARAM_TYPE_S_PPS_SERVER_LOC,
    PPSC_API_CONFIG_INFO_PARAM_TYPE_I_NO_OF_RETRY,
    PPSC_API_CONFIG_INFO_PARAM_TYPE_I_TIME_OUT,
    PPSC_API_CONFIG_INFO_PARAM_TYPE_S_HH_ID,
    PPSC_API_CONFIG_INFO_PARAM_TYPE_S_DEVICE_ID,
    PPSC_API_CONFIG_INFO_PARAM_TYPE_S_PPS_SERVER_LOC_ADDI_PARAM,
    PPSC_API_CONFIG_INFO_PARAM_TYPE_END
} PPSC_API_CONFIG_INFO_PARAM_TYPE;

/*!
 *  @brief Request Type
 */

typedef enum _ppsc_api_request_type
{
    PPSC_API_REQUEST_TYPE_START,                        /*!< @brief Start of PPSC request types */
    PPSC_API_REQUEST_TYPE_ADD_BOOKING,                  /*!< @brief PPSC request type for Add Booking */
    PPSC_API_REQUEST_TYPE_UPDATE_PLANNER_ITEM,          /*!< @brief PPSC request type for Update planner item(s) */
    PPSC_API_REQUEST_TYPE_DELETE_PLANNER_ITEM,          /*!< @brief PPSC request type for Delete planner item(s) */
    PPSC_API_REQUEST_TYPE_GET_CONFLICTED_ITEMS,         /*!< @brief PPSC request type for Get conflicted item(s) */
    PPSC_API_REQUEST_TYPE_QUERY_PLANNER_ITEMS,          /*!< @brief PPSC request type for Query planner items */
    PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM,    /*!< @brief PPSC request type for personal catalog item*/
    PPSC_API_REQUEST_TYPE_GET_PVRS,                     /*!< @brief PPSC request type for PVRS*/
    PPSC_API_REQUEST_TYPE_END                           /*!< @brief End of PPSC request types */
} PPSC_API_REQUEST_TYPE;


/*!
 * @brief booking type
 */

typedef enum _ppsc_api_booking_type
{
    PPSC_API_BOOKING_TYPE_START,
    PPSC_API_BOOKING_TYPE_RECORDING,
    PPSC_API_BOOKING_TYPE_REMINDER,
    PPSC_API_BOOKING_TYPE_DOWNLOAD,
    PPSC_API_BOOKING_TYPE_END
} PPSC_API_BOOKING_TYPE;

/*!
 * @brief Catalog item state
 */

typedef enum _ppsc_api_catalog_item_state
{
    PPSC_API_CATALOG_ITEM_STATE_START        = 0x00U,              /*!< @brief Start of Catalog Item state */
    PPSC_API_CATALOG_ITEM_STATE_BOOKED       = 0x01U,              /*!< @brief Catalog Item state for booked item */
    PPSC_API_CATALOG_ITEM_STATE_RECORDING    = 0x02U,              /*!< @brief Catalog Item state for curently recording item */
    PPSC_API_CATALOG_ITEM_STATE_RECORDED     = 0x04U,              /*!< @brief Catalog Item state for recorded item */
    PPSC_API_CATALOG_ITEM_STATE_DOWNLOADING  = 0x08U,              /*!< @brief Catalog Item state for currently downloading item */
    PPSC_API_CATALOG_ITEM_STATE_DOWNLOADED   = 0x10U,              /*!< @brief Catalog Item state for downloaded item */
    PPSC_API_CATALOG_ITEM_STATE_FAILED       = 0x20U,              /*!< @brief Catalog Item state for failed item */
    PPSC_API_CATALOG_ITEM_STATE_DELETED      = 0x40U,              /*!< @brief Catalog Item state for deleted item */
    PPSC_API_CATALOG_ITEM_STATE_EXPIRED      = 0x80U,              /*!< @brief Catalog Item state for expired item */
    PPSC_API_CATALOG_ITEM_STATE_ACTIVE       = 0x100U,              /*!< @brief Catalog Item state for active item */
    PPSC_API_CATALOG_ITEM_STATE_END          = 0xFFFFFFFFU         /*!< @brief End of Catalog Item state */
} PPSC_API_CATALOG_ITEM_STATE;

/*!
 *  @brief  This enumerates the various catalog item types
 *          provided by PPSC
 */

typedef enum _ppsc_api_catalog_item_type
{
    PPSC_API_CATALOG_ITEM_TYPE_START                 = 0x00U,                                /*!< @brief Start of Catalog item types */
    PPSC_API_CATALOG_ITEM_TYPE_LINEAR_RECORDING      = 0x01U,                                /*!< @brief Catalog item type for recording items */
    PPSC_API_CATALOG_ITEM_TYPE_REMINDER              = 0x02U,                                /*!< @brief Catalog item type for reminder items */
    PPSC_API_CATALOG_ITEM_TYPE_VOD_ASSET             = 0x04U,                                /*!< @brief Catalog item type for Vod Catalog items */
    PPSC_API_CATALOG_ITEM_TYPE_RECOMMENDATION        = 0x08U,                                /*!< @brief Catalog item type for Recommendation items */
    PPSC_API_CATALOG_ITEM_TYPE_PDL                   = 0x10U,                                /*!< @brief Catalog item type for PDL catalog items */
    PPSC_API_CATALOG_ITEM_TYPE_RECURRENCE            = 0x20U,                                /*!< @brief Catalog item type for Recurrence catalog items */
    PPSC_API_CATALOG_ITEM_TYPE_COLLAPSED_INSTANCE    = 0x40U,                                /*!< @brief Catalog item type for Collapsed Instance catalog items */
    PPSC_API_CATALOG_ITEM_TYPE_LIST_ITEM             = 0x80U,                                /*!< @brief Catalog item type for List item catalog items */
    PPSC_API_CATALOG_ITEM_TYPE_END                   = 0xFFFFFFFFU                           /*!< @brief End of Catalog item types */
}PPSC_API_CATALOG_ITEM_TYPE;

/*!
 * @brief booking strategy
 */

typedef enum _ppsc_api_booking_stratergy
{
    PPSC_API_BOOKING_STRATEGY_TYPE_START,
    PPSC_API_BOOKING_STRATEGY_TYPE_EVENT,
    PPSC_API_BOOKING_STRATEGY_TYPE_TIME_BASED,
    PPSC_API_BOOKING_STRATEGY_TYPE_END
} PPSC_API_BOOKING_STRATEGY;

/*!
 * @brief booking recurrence type
 */

typedef enum _ppsc_api_booking_recurrence_type
{
    PPSC_API_BOOKING_RECURRENCE_TYPE_START,
    PPSC_API_BOOKING_RECURRENCE_TYPE_ONCE,
    PPSC_API_BOOKING_RECURRENCE_TYPE_SERIES,
    PPSC_API_BOOKING_RECURRENCE_TYPE_SHOW,
    PPSC_API_BOOKING_RECURRENCE_TYPE_DAILY,
    PPSC_API_BOOKING_RECURRENCE_TYPE_WEEKLY,
    PPSC_API_BOOKING_RECURRENCE_TYPE_WEEKDAY,
    PPSC_API_BOOKING_RECURRENCE_TYPE_WEEKEND,
    PPSC_API_BOOKING_RECURRENCE_TYPE_END
} PPSC_API_BOOKING_RECURRENCE_TYPE;

/*!
 * @brief Request param type enum
 */

typedef enum _ppsc_api_request_param_type
{
    PPSC_API_REQUEST_PARAM_TYPE_START = 0,                      /*!< @brief Start of Request Param types */
    PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_TIME,            /*!< @brief Request Param type for time based start time represented as SYSTEMTIME.*/
    PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_TIME,              /*!< @brief Request Param type for time based end time represented as SYSTEMTIME.*/
    PPSC_API_REQUEST_PARAM_TYPE_S_TITLE,                        /*!< @brief Request Param type for title represented as SYSTEMSTRING.*/
    PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID,              /*!< @brief Request Param type for content id represented as SYSTEMLOCATOR.*/
    PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE,                   /*!< @brief Request Param type for PVR source represented as SYSTEMSTRING.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_IGNORE_CONFLICTS,             /*!< @brief Request Param type for ignore conflicts represented as Boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_KEEP,                         /*!< @brief Request Param type for keep flag represented as Boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_LOCK,                         /*!< @brief Request Param type for lock flag represented as Boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_I_RECURRENCE,                   /*!< @brief Request Param type for recurrence type represented with 
                                                                            PPSC_API_BOOKING_RECURRENCE_TYPE.*/
    PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_START_GUARD_TIME,      /*!< @brief Request Param type for start guard time represented as SYSTEMTIME.*/
    PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_END_GUARD_TIME,        /*!< @brief Request Param type for end guard time represented as SYSTEMTIME.*/
    PPSC_API_REQUEST_PARAM_TYPE_I_AUTO_DELETE_DAYS,             /*!< @brief Request Param type for auto delete days represented as integer.*/
    PPSC_API_REQUEST_PARAM_TYPE_I_NUM_RECORDINGS_TO_KEEP,       /*!< @brief Request Param type for number of recordings to keep
                                                                            represented as integer.*/
    PPSC_API_REQUEST_PARAM_TYPE_I_LINK_EPISODE_TYPE,            /*!< @brief Request Param type for link episode type represented with
                                                                            PPSC_API_LINK_EPISODE_TYPE.*/
    PPSC_API_REQUEST_PARAM_TYPE_I_LINK_CHANNEL_TYPE,            /*!< @brief Request Param type for link channel type represented with
                                                                            PPSC_API_LINK_CHANNEL_TYPE.*/
    PPSC_API_REQUEST_PARAM_TYPE_S_USER_PROFILE_ID,              /*!< @brief Request Param type for user profile id represented as SYSTEMSTRING. */
    PPSC_API_REQUEST_PARAM_TYPE_I_PRIORITY,                     /*!< @brief Request Param type for booking priority represented as integer. */
    PPSC_API_REQUEST_PARAM_TYPE_SYSDTIME_EVENT_START_TIME,      /*!< @brief Request Param type for event start time represented as SYSTEMTIME.*/
    PPSC_API_REQUEST_PARAM_TYPE_S_EVENTCHANNEL,                 /*!< @brief Request Param type for event channel represented as SYSTEMSTRING. */
    PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL,                      /*!< @brief Request Param type for channel represented as SYSTEMSTRING. */
    PPSC_API_REQUEST_PARAM_TYPE_I_LAST_VIEWED_POSITION,         /*!< @brief Request Param type for last viewed position represented as integer.*/
    PPSC_API_REQUEST_PARAM_TYPE_SYSLANG_LANGUAGE,               /*!< @brief Request Param type for language represented as SYSTEMLANG.*/
    PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_LIMIT,             /*!< @brief Request Param type for Query Items limit represented as integer.*/
    PPSC_API_REQUEST_PARAM_TYPE_I_QUERY_ITEM_OFFSET,            /*!< @brief Request Param type for Query Items offset represented as integer.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_QUERY_ITEM_TOTAL,             /*!< @brief Request Param type for Query Items total represented as boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_TYPE,            /*!< @brief Request Param type for catalog item type represented with
                                                                        PPSC_API_CATALOG_ITEM_TYPE.*/
    PPSC_API_REQUEST_PARAM_TYPE_I_CATALOG_ITEM_STATE,           /*!< @brief Request Param type for catalog item state represented with
                                                                        PPSC_API_CATALOG_ITEM_STATE.*/
    PPSC_API_REQUEST_PARAM_TYPE_I_ITEM_METADATA_PSET_GROUP,     /*!< @brief Request Param type for item metadata pset group represented with
                                                                        PPSC_API_ITEM_METADATA_PSET_GROUP.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_COLLAPSE,                     /*!< @brief Request Param type for collapse represented as boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_IS_PLAYED,                    /*!< @brief Request Param type for is played flag represented as boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_BOOKING_PENDING,              /*!< @brief Request Param type for booking pending flag represented as boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_ADULT,                        /*!< @brief Request Param type for adult flag represented as boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_METADATA,             /*!< @brief Request Param type for include metadata flag represented as boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_FRAGMENTS,            /*!< @brief Request Param type for include fragments flag represented as boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_PRIVATE_DATA,         /*!< @brief Request Param type for include private data flag represented as boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_LIST_ONLY_CONFLICTED_ITEMS,   /*!< @brief Request Param type for list only conflicted items flag
                                                                        represented as boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_CONFLICTED_ITEMS,     /*!< @brief Request Param type for also including conflicted items flag
                                                                        represented as boolean.*/
    PPSC_API_REQUEST_PARAM_TYPE_I_PARENTAL_RATING,              /*!< @brief Request Param type for parental rating represented as integer.*/
    PPSC_API_REQUEST_PARAM_TYPE_S_SERIES_ID,                    /*!< @brief Request Param type for seried id represented as SYSTEMSTRING.*/
    PPSC_API_REQUEST_PARAM_TYPE_S_QUERY_ITEM_PAGE_URL,          /*!< @brief Request Param type for query item page url represented as SYSTEMSTRING.*/
    PPSC_API_REQUEST_PARAM_TYPE_S_NOTIFICATION_HANDLE,          /*!< @brief Request Param type for Notification handle identifying changed catalog
                                                                            item(s) represented as SYSTEMSTRING.*/
    PPSC_API_REQUEST_PARAM_TYPE_S_CMDC_PSET_GROUP,              /*!< @brief Request Param type for item metadata pset group represented as 
                                                                        SYSTEMSTRING.*/
    PPSC_API_REQUEST_PARAM_TYPE_S_CHANNEL_PSET_GROUP,           /*!< @brief Request Param type for channel group metadata pset group represented as 
                                                                        SYSTEMSTRING.*/

    PPSC_API_REQUEST_PARAM_TYPE_END                             /*!< @brief End of Request Param types */
} PPSC_API_REQUEST_PARAM_TYPE;

/*!
 * @brief Content identifier type
 */

typedef enum _ppsc_api_content_identifier_type
{
    PPSC_API_CONTENT_IDENTIFIER_TYPE_START,
    PPSC_API_CONTENT_IDENTIFIER_TYPE_S_URI,
    PPSC_API_CONTENT_IDENTIFIER_TYPE_S_EVENT_REF,
    PPSC_API_CONTENT_IDENTIFIER_TYPE_S_SERVICE_REF,
    PPSC_API_CONTENT_IDENTIFIER_TYPE_S_CONTENT_ID,
    PPSC_API_CONTENT_IDENTIFIER_TYPE_S_INSTANCE_ID,
    PPSC_API_CONTENT_IDENTIFIER_TYPE_END
} PPSC_API_CONTENT_IDENTIFIER_TYPE;


/*!
 * @brief link episode type
 * When searching for new episodes of this series to record, select any episode of the series, 
 * or only those which have been marked as "new" episodes.  
 *
 * This field may be supplied only if recurrence is not NONE. 
 */

typedef enum _ppsc_api_link_episode_type
{
    PPSC_API_LINK_EPISODE_TYPE_START,
    PPSC_API_LINK_EPISODE_TYPE_ANY,
    PPSC_API_LINK_EPISODE_TYPE_NEW_EPISODES_ONLY,
    PPSC_API_LINK_EPISODE_TYPE_END
} PPSC_API_LINK_EPISODE_TYPE;

/*!
 * @brief link channel type
 * When searching for new episodes of this series to record, select episodes of the series which are found 
 * on all channels, or only episodes which are found on the channel of the original linked episode.
 * Applies only to RECURRENCE of type SERIES or SHOW.
 *
 * This field may supplied only if recurrence is not NONE.
 */

typedef enum _ppsc_api_link_channel_type
{
    PPSC_API_LINK_CHANNEL_TYPE_START,
    PPSC_API_LINK_CHANNEL_TYPE_ALL,
    PPSC_API_LINK_CHANNEL_TYPE_ORIGINAL,
    PPSC_API_LINK_CHANNEL_TYPE_END
} PPSC_API_LINK_CHANNEL_TYPE;

/*!
 * @brief Listing Sort types
 */

typedef enum _ppsc_api_list_sort_type
{
    PPSC_API_LIST_SORT_TYPE_START,                      /*!< @brief Start of List sort types */
    PPSC_API_LIST_SORT_TYPE_TITLE,                      /*!< @brief List sort type for Title based sorting */
    PPSC_API_LIST_SORT_TYPE_GENRE,                      /*!< @brief List sort type for Genre based sorting */
    PPSC_API_LIST_SORT_TYPE_START_TIME,                 /*!< @brief List sort type for Event Start time based sorting */
    PPSC_API_LIST_SORT_TYPE_CREATED_TIME,               /*!< @brief List sort type for created time based sorting */
    PPSC_API_LIST_SORT_TYPE_END_AVAILABILITY_TIME,      /*!< @brief List sort type for End Availability time based sorting */
    PPSC_API_LIST_SORT_TYPE_EXPIRATION_TIME,            /*!< @brief List sort type for Expiration time based sorting */
    PPSC_API_LIST_SORT_TYPE_LAST_PLAYED_TIME,           /*!< @brief List sort type for Last Played time based sorting */
    PPSC_API_LIST_SORT_TYPE_LOGICAL_CHANNEL_NUMBER,     /*!< @brief List sort type for logical channel number */
    PPSC_API_LIST_SORT_TYPE_END                         /*!< @brief End of List sort types */
 }PPSC_API_LIST_SORT_TYPE;

/*!
 * @brief Listing Sort order types
 */

typedef enum _ppsc_api_list_sort_order
{
    PPSC_API_LIST_SORT_ORDER_START,                      /*!< @brief Start of List order types */
    PPSC_API_LIST_SORT_ORDER_ASCENDING,                  /*!< @brief List order type for Ascending order */
    PPSC_API_LIST_SORT_ORDER_DESCENDING,                 /*!< @brief List order type for Descending order */
    PPSC_API_LIST_SORT_ORDER_END                         /*!< @brief End of List order types */
}PPSC_API_LIST_SORT_ORDER;

/*!
 * @brief PPSC Item Metadata PSET group types
 * These group types will be applicable only if query planner request has metadata inclusion flag set.
 */

typedef enum _ppsc_api_item_metadata_pset_group
{
    PPSC_API_ITEM_METADATA_PSET_GROUP_START,                      /*!< @brief Start of Item Metadata Pset group types */
    PPSC_API_ITEM_METADATA_PSET_GROUP_GROUP0,                     /*!< @brief Item Metadata Pset group type for Group 0 */
    PPSC_API_ITEM_METADATA_PSET_GROUP_GROUP1,                     /*!< @brief Item Metadata Pset group type for Group 1 */
    PPSC_API_ITEM_METADATA_PSET_GROUP_GROUP2,                     /*!< @brief Item Metadata Pset group type for Group 2 */
    PPSC_API_ITEM_METADATA_PSET_GROUP_GROUP3,                     /*!< @brief Item Metadata Pset group type for Group 3 */
    PPSC_API_ITEM_METADATA_PSET_GROUP_END                         /*!< @brief End of Item Metadata Pset group types */
}PPSC_API_ITEM_METADATA_PSET_GROUP;


/*!
 *  @brief Config Info Param
 */

typedef struct _ppsc_api_config_info_params
{
    PPSC_API_CONFIG_INFO_PARAM_TYPE param_type;
    union
    {
        SYSTEMSTRING_Handle   ppsc_server_loc;
        SYSTEMSTRING_Handle   ppsc_server_loc_addi_param;
        SYSTEMSTRING_Handle   household_id;
        uint32_t              no_of_retry;
        uint32_t              time_out;
        uint32_t              device_id;
    } param;
} PPSC_API_CONFIG_INFO_PARAMS;

/*!
 *  @brief Config Info
 */

typedef struct _ppsc_api_config_info
{
    uint32_t no_of_params;
    PPSC_API_CONFIG_INFO_PARAMS *config_info_params;
} PPSC_API_CONFIG_INFO;

/*!
 * @brief Content identifier
 */

typedef struct _ppsc_api_content_identifier
{
    PPSC_API_CONTENT_IDENTIFIER_TYPE identifier_type;
    union
    {
        SYSTEMLOCATOR_Handle  locator;
    }identifier;
} PPSC_API_CONTENT_IDENTIFIER;

/*!
 * @brief Content identifier list
 */

typedef struct _ppsc_api_content_identifier_list
{
    uint32_t num_identifiers;
    PPSC_API_CONTENT_IDENTIFIER *identifier_list;
} PPSC_API_CONTENT_IDENTIFIER_LIST;

/*!
 * @brief booking info structure
 */

typedef struct _ppsc_api_booking_info
{
    PPSC_API_BOOKING_TYPE            booking_type;
    PPSC_API_BOOKING_STRATEGY        booking_strategy;
} PPSC_API_BOOKING_INFO;

/*!
 * @brief Error info structure
 */

typedef struct _ppsc_api_error_info
{
    PPSC_API_ERROR_STATUS    error_status;
} PPSC_API_ERROR_INFO;

/*!
 *  @brief PPS-C JSON Response
 */

typedef struct _ppsc_api_json_response
{
    void        *json_body;
    uint32_t    json_length;
} PPSC_API_JSON_RESPONSE;

/*!
 * @brief Response
 */

typedef struct _ppsc_api_response
{
    PPSC_API_REQUEST_HANDLE  request_handle;
    PPSC_API_STATUS          status;
    PPSC_TAG                 user_data;
    PPSC_API_REQUEST_TYPE    request_type;
    union response_info
    {
        PPSC_API_CONTENT_IDENTIFIER *locator;
        PPSC_API_ERROR_INFO         *error_info;
        PPSC_API_JSON_RESPONSE      *json_resp;
        /* Currently this is valid for Booking */
    } response_info;
} PPSC_API_RESPONSE;

/*!
 * @brief booking params
 */

typedef struct _ppsc_api_request_param
{
    PPSC_API_REQUEST_PARAM_TYPE param_type;                             /*!< @brief Request Param type */
    union
    {
        PPSC_API_CONTENT_IDENTIFIER_LIST    *content_id_list;                  /*!< @brief Request param value for list of PPSC Content Identifiers */
        SYSTEMSTRING_Handle                 title;                             /*!< @brief Request param value for Title */
        SYSTEMSTRING_Handle                 pvr_source;                        /*!< @brief Request param value for PVR source */
        SYSTEMSTRING_Handle                 user_id;                           /*!< @brief Request param value for User Profile ID */
        SYSTEMSTRING_Handle                 event_channel;                     /*!< @brief Request param value for Event Channel */
        SYSTEMSTRING_Handle                 channel;                           /*!< @brief Request param value for Channel */
        SYSTEMSTRING_Handle                 series_id;                         /*!< @brief Request param value for Seried ID */
        SYSTEMSTRING_Handle                 query_item_page_url;               /*!< @brief Request param value for Query item Page URL */
        SYSTEMSTRING_Handle                 notification_handle;               /*!< @brief Request param value for Notification Handle identifying changed catalog item(s) */
        SYSTEMSTRING_Handle                 pset_string;                       /*!< @brief Request param value for pset */

        SYSTEMSTRING_Handle                 pset_channel_string;                       /*!< @brief Request param value for pset */


        SYSTEMTIME_TIMEDATE                 start_time;                        /*!< @brief Request param value for Time based Start time */
        SYSTEMTIME_TIMEDATE                 end_time;                          /*!< @brief Request param value for Time based End time */
        SYSTEMTIME_TIMEDATE                 start_guard_time;                  /*!< @brief Request param value for start guard time */
        SYSTEMTIME_TIMEDATE                 end_guard_time;                    /*!< @brief Request param value for end guard time */
        SYSTEMTIME_TIMEDATE                 event_start_time;                  /*!< @brief Request param value for event start time */
        SYSTEMLANG_ISO639                   request_lang;                      /*!< @brief Request param value for query list language */
        PPSC_API_BOOKING_RECURRENCE_TYPE    recurrence_type;                   /*!< @brief Request param value for recurrence type */
        PPSC_API_LINK_EPISODE_TYPE          link_episode_type;                 /*!< @brief Request param value for link episode type */
        PPSC_API_LINK_CHANNEL_TYPE          link_channel_type;                 /*!< @brief Request param value for link channel type */
        PPSC_API_CATALOG_ITEM_TYPE          catalog_item_type;                 /*!< @brief Request param value for Catalog item type */
        PPSC_API_CATALOG_ITEM_STATE         catalog_item_state;                /*!< @brief Request param value for Catalog item state */
        PPSC_API_ITEM_METADATA_PSET_GROUP   metadata_pset_group;               /*!< @brief Request param value for Metadata Pset group */
        uint32_t                            auto_delete_days;                  /*!< @brief Request param value for number of auto delete days */
        uint32_t                            recordings_to_keep;                /*!< @brief Request param value for number of recordings to keep in case of series */
        uint32_t                            last_viewed_position;              /*!< @brief Request param value for last viewed position */
        uint32_t                            booking_priority;                  /*!< @brief Request param value for booking priority */
        uint32_t                            query_item_limit;                  /*!< @brief Request param value for query items limit */
        uint32_t                            query_item_offset;                 /*!< @brief Request param value for query items offset */
        uint32_t                            parental_rating;                   /*!< @brief Request param value for parental rating */
        bool                                ignore_conflicts;                  /*!< @brief Request param value for ignore conflicts flag */
        bool                                keep;                              /*!< @brief Request param value for keep flag */
        bool                                lock;                              /*!< @brief Request param value for lock flag */
        bool                                collapse;                          /*!< @brief Request param value for collapse flag */
        bool                                is_played;                         /*!< @brief Request param value for is played flag */
        bool                                query_item_total;                  /*!< @brief Request param value for flag to include query item total */
        bool                                booking_pending;                   /*!< @brief Request param value for booking pending flag */
        bool                                adult;                             /*!< @brief Request param value for adult flag */
        bool                                include_metadata;                  /*!< @brief Request param value for metadata inclusion flag */
        bool                                include_fragments;                 /*!< @brief Request param value for fragments inclusion flag */
        bool                                include_private_data;              /*!< @brief Request param value for private data inclusion flag */
        bool                                include_conflicted_items;          /*!< @brief Request param value for conflicted items inclusion flag */
        bool                                list_only_conflicted_items;        /*!< @brief Request param value for conflicted items only flag */
    } param;
} PPSC_API_REQUEST_PARAM;

/*!
 * @brief Sort Criteria
 */

typedef struct _ppsc_api_list_sort_criteria
{
    PPSC_API_LIST_SORT_TYPE     sort_type;          /*!< @brief List Sort type */
    PPSC_API_LIST_SORT_ORDER    sort_order;         /*!< @brief List order type */
} PPSC_API_LIST_SORT_CRITERIA;

/*!
 * @brief Sort Parameter
 */

typedef struct _ppsc_api_list_sort_param
{
    uint32_t                      num_sort_criterias;           /*!< @brief Number of sort criterias */
    PPSC_API_LIST_SORT_CRITERIA   *sort_criterias;              /*!< @brief List of sort criterias */
} PPSC_API_LIST_SORT_PARAM;

/*!
 * @brief booking request
 */

typedef struct _ppsc_api_booking_request
{
    uint32_t no_of_params;
    PPSC_API_BOOKING_INFO    booking_info;
    PPSC_API_REQUEST_PARAM   *booking_params;
} PPSC_API_BOOKING_REQUEST;

/*!
 *  @brief  This enumerates the various updation types
 *          provided by PPSC
 */

typedef enum _ppsc_api_updation_type
{
    PPSC_API_UPDATION_TYPE_START,
    PPSC_API_UPDATION_TYPE_UPGRADE,
    PPSC_API_UPDATION_TYPE_UPDATE_PROPERTY,
    PPSC_API_UPDATION_TYPE_END
}PPSC_API_UPDATION_TYPE;

/*!
 * @brief Update property
 */

typedef struct _ppsc_api_update_property
{
    uint32_t num_params;
    PPSC_API_REQUEST_PARAM  *update_param;
} PPSC_API_UPDATE_PROPERTY;

/*!
 * @brief Update request
 */

typedef struct _ppsc_api_update_request
{
    PPSC_API_UPDATION_TYPE   update_type;
    union
    {
        PPSC_API_UPDATE_PROPERTY  *update_prop;
    }update;
} PPSC_API_UPDATE_REQUEST;

/*!
 *  @brief  This enumerates the various Deletion types
 *          provided by PPSC
 */

typedef enum _ppsc_api_deletion_type
{
    PPSC_API_DELETION_TYPE_START,
    PPSC_API_DELETION_TYPE_ITEM,
    PPSC_API_DELETION_TYPE_RECURRENCE,
    PPSC_API_DELETION_TYPE_RECURRENCE_SERIES_EPISODES,
    PPSC_API_DELETION_TYPE_RECURRENCE_SERIES_RECORDINGS,
    PPSC_API_DELETION_TYPE_RECURRENCE_SERIES_BOOKINGS,
    PPSC_API_DELETION_TYPE_END
}PPSC_API_DELETION_TYPE;

/*!
 *  @brief  This enumerates the various query planner modes
 *          provided by PPSC
 */

typedef enum _ppsc_api_query_planner_mode
{
    PPSC_API_QUERY_PLANNER_MODE_START,          /*!< @brief Start of Query planner modes */
    PPSC_API_QUERY_PLANNER_MODE_INITIAL,        /*!< @brief Query planner mode for initial request. This mode should be used only 
                                                        once after creating Planner query request. */
    PPSC_API_QUERY_PLANNER_MODE_PAGED,          /*!< @brief Query planner mode for paged request. This mode should be used only 
                                                        after initial planner mode is applied. */
    PPSC_API_QUERY_PLANNER_MODE_END             /*!< @brief End of Query planner modes */
}PPSC_API_QUERY_PLANNER_MODE;

/*!
 * @brief Delete request
 */

typedef struct _ppsc_api_delete_request
{
    uint32_t num_params;
    PPSC_API_REQUEST_PARAM *delete_params;
    PPSC_API_DELETION_TYPE deletion_type;
} PPSC_API_DELETE_REQUEST;

/*!
 * @brief Query Planner Initial request
 */

typedef struct _ppsc_api_query_planner_initial_request
{
    uint32_t                     num_query_params;                            /*!< @brief Number of query planner request params */
    PPSC_API_REQUEST_PARAM       *query_params;                               /*!< @brief List of query planner request params */
    PPSC_API_LIST_SORT_PARAM     sort_param;                                  /*!< @brief Sort parameter for query planner item */
} PPSC_API_QUERY_PLANNER_INITIAL_REQUEST;

/*!
 * @brief Query Planner Paged request
 */

typedef struct _ppsc_api_listing_paged_request
{
    uint32_t                    num_query_params;                            /*!< @brief Number of query planner request params */
    PPSC_API_REQUEST_PARAM      *query_params;                               /*!< @brief List of query planner request params */
} PPSC_API_QUERY_PLANNER_PAGED_REQUEST;

/*!
 * @brief Query Planner request
 */

typedef struct _ppsc_api_query_planner_request
{
    PPSC_API_QUERY_PLANNER_MODE       query_mode;                            /*!< @brief Catalog item listing type */
    union
    {
        PPSC_API_QUERY_PLANNER_INITIAL_REQUEST    initial;                   /*!< @brief Query planner initial request information */
        PPSC_API_QUERY_PLANNER_PAGED_REQUEST      paged;                     /*!< @brief Query planner paged request information */
    }query;
} PPSC_API_QUERY_PLANNER_REQUEST;

/*!
 * @brief personal catalog item request
 */

typedef struct _ppsc_api_personal_catalog_item_request
{
    uint32_t                    num_item_params;            /*!< @brief Number of request params */
    PPSC_API_REQUEST_PARAM      *catalog_item_params;       /*!< @brief List of request params */
} PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST;

/*!
 * @brief get PVR request
 * Request params structure for PPSC_API_REQUEST_TYPE_GET_PVRS i.e. PVRS request.
 * Use PPSC_API_REQUEST_PARAM_TYPE_S_PVR_SOURCE for setting PVR source.
 */

typedef struct _ppsc_api_get_pvr_request
{
    uint32_t                    num_get_pvr_params;         /*!< @brief Number of request params */
    PPSC_API_REQUEST_PARAM      *get_pvr_params;            /*!< @brief List of request params */
} PPSC_API_GET_PVR_REQUEST;

/*!
 * @brief This struture will be used to configure the request
 * parameters.
 */

typedef struct _ppsc_api_request_parameters
{
    PPSC_API_REQUEST_TYPE  request_type;                                    /*!< @brief Request Type */
    union
    {
        PPSC_API_BOOKING_REQUEST                *booking_request;                   /*!< @brief Booking request information */
        PPSC_API_UPDATE_REQUEST                 *update_request;                    /*!< @brief Update item(s) request information */
        PPSC_API_DELETE_REQUEST                 *delete_request;                    /*!< @brief Delete item(s) request information */
        PPSC_API_QUERY_PLANNER_REQUEST          *query_planner_request;             /*!< @brief Query planner items request information */
        PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST  *personal_catalog_item_request;     /*!< @brief personal catalog item request information */
        PPSC_API_GET_PVR_REQUEST                *get_pvr_request;                   /*!< @brief get PVR request information */
    } request;
} PPSC_API_REQUEST_PARAMETERS;


/*! \brief Initialize the PPS client library
 *  called by PPSC-C.
 *  PPS-C initialize all the client resources in caller task context.
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 */
PPSC_API_STATUS PPSC_API_Init( void );

/*! \brief Terminate the PPS client
 *   called by PPSC-C.
 *   PPS-C frees all the client resources in caller task context.
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 *   PPSC_API_STATUS_UNINITALIZED if not initialized
 */
PPSC_API_STATUS PPSC_API_Terminate ( void );

/*! \brief Set PPS Server location
 *  called by Application and PPSC-C.
 *  Application shall get the PPS server location from client
 *  configuration, UPM or OCT and set with PPS-C.
 *  PPS-C caches its server location in caller task context.
 *  PPSC-C register the callback with UPM for household ID. On getting
 *  the HH id from UPM, PPSC-C will set the same with PPS-C.
 *  \param client_info: PPS server location, HH_ID and  Device_ID
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 *   PPSC_API_STATUS_UNINITALIZED if not initialized
 *   PPSC_API_STATUS_INVALID_PARAMETER if input parameter is not valid
 */
PPSC_API_STATUS PPSC_API_SetConfigInfo(
                  PPSC_API_CONFIG_INFO *config_info );


/*! \brief Create Request Handle
 *  called by PPSC-C.
 *  PPS-C creates the request handle in the caller context
 *  \param request type  : request type
 *  \param request handle: request handle
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 *   PPSC_API_STATUS_UNINITALIZED if not initialized
 *   PPSC_API_STATUS_INVALID_PARAMETER if input parameter is not valid
 */
PPSC_API_STATUS PPSC_API_CreateRequest (
                  PPSC_API_REQUEST_TYPE    request_type,
                  PPSC_API_REQUEST_HANDLE *request_handle );

/*! \brief Configure Request Parameters
 *  called by PPSC-C.
 *  PPS-C configure the requested parameters in the caller context
 *  \param request handle : request handle
 *  \param request params : request params
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 *   PPSC_API_STATUS_UNINITALIZED if not initialized
 *   PPSC_API_STATUS_INVALID_REQUEST_HANDLE if specified handle is not
 *   valid.
 *   PPSC_API_STATUS_INVALID_PARAMETER if input parameter is not valid
 */

PPSC_API_STATUS PPSC_API_SetRequestParameters (
                  PPSC_API_REQUEST_HANDLE     request_handle,
                  PPSC_API_REQUEST_PARAMETERS *request_params );

/*! \brief Response Callback
 *  called by PPS-C.
 *  PPS-C calls the client response callback in its task context.
 *  Client shall not block PPS-C task. It shall copy the response and
 *  shall process it in its task context.
 *  \param PPSC_API_RESPONSE *: response
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 */

typedef PPSC_API_STATUS (*PPSC_API_RESPONSE_LISTENER) (
                          PPSC_API_RESPONSE *response );

/*! \brief Perform Request
 *  called by PPSC-C.
 *  PPS-C perform the request in its own task context
 *  \param request handle : request handle
 *  \param user data      : client data to be returned in the
 *                            response callback
 *  \param listener       : response callback
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 *   PPSC_API_STATUS_UNINITALIZED if not initialized
 *   PPSC_API_STATUS_INVALID_REQUEST_HANDLE if specified handle is not
 *   valid.
 *   PPSC_API_STATUS_INVALID_PARAMETER if input parameter is not valid
 */

PPSC_API_STATUS PPSC_API_PerformRequest (
                  PPSC_API_REQUEST_HANDLE request_handle,
                  PPSC_TAG user_tag,
                  PPSC_API_RESPONSE_LISTENER listener );


/*! \brief Cancel Request
 *  called by PPSC-C.
 *  PPS-C cancel the request its own task context.
 *  If PPS-C has already received the response from the server then
 *  the request can't be canceled. In this case, Client has to ignore
 *  response callback.
 *  \param request handle : request handle
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 *   PPSC_API_STATUS_UNINITALIZED if not initialized
 *   PPSC_API_STATUS_INVALID_REQUEST_HANDLE if specified handle is not
 *   valid.
 */
PPSC_API_STATUS PPSC_API_CancelRequest (
                  PPSC_API_REQUEST_HANDLE request_handle );

/*! \brief Destroy Request
 *  called by PPSC-C.
 *  PPS-C cancel request and perform the destroy operation in its task context.
 *  If PPS-C has already received the response from the server then
 *  the request can't be canceled. In this case, Client has to ignore
 *  response callback. This API should n't be called for already 
 *  destroyed request.
 *  NOTE: If destroy requests fails then it is client responsibility
 *        to free all the resources associated with request by posting
 *        an self event in the response callback. In event handler
 *        client shall destroy the request.
 *  \param request handle : request handle
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 *   PPSC_API_STATUS_UNINITALIZED if not initialized
 *   PPSC_API_STATUS_INVALID_REQUEST_HANDLE if specified handle is not
 *   valid.
 */

PPSC_API_STATUS PPSC_API_DestroyRequest (
                  PPSC_API_REQUEST_HANDLE request_handle );

/*! \brief Destroys JSON Response
 *  called by PPSC-C.
 *  Destroys JSON response stored
 *  \param json_resp: JSON Response to destroy
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 */
PPSC_API_STATUS PPSC_API_DestroyJSONResponse(
                  void *json_resp
                  );

/*! \brief Updates PPSC error status
 *  called by PPSC-C.
 *  Converts HTTP error code string to PPSC error status
 *  \param code_str : HTTP error code string
 *  \param error_status : PPSC error status
 *  \retval PPSC_API_STATUS_OK if success else PPSC_API_STATUS_NOT_OK
 *   PPSC_API_STATUS_INVALID_PARAMETER if input parameter is not valid
 */
PPSC_API_STATUS PPSC_API_ConvertHttpErrorCodeToPPSCErrorStatus(
                  uint8_t                  *code_str,
                  PPSC_API_ERROR_STATUS    *error_status);

#endif /* __PPSC_API_H_ */
