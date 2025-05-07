/*******************************************************************************
*  Copyright (c) NDS Limited 2009-2011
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
********************************************************************************
*
*  Project Name         : MHSI
*  Task/Module Name     : Application Programming Interface (API)
*  File Name            : apimhsi_search.h
*  Author               : Pooja S
*  Originated           : 19/04/10
*
*  Description          : API header file for MHSI component. It exposes
*                         the data structures and API functions with respect to
*                         search functionality of MHSI.
*
*******************************************************************************/
#ifndef __INC_API_MHSI_SEARCH__
#define __INC_API_MHSI_SEARCH__

#include "apimhsi_event_ext.h"

/*! @file apimhsi.h
 *  @brief  API header file for MHSI component.
 *
 *  It provides all the exposed data structures and interfaces from MHSI.
 */

#ifdef __cplusplus
extern "C" {
#endif


/*============================================================================*/
/*  MHSI_API_CreateSearchSession() Definitions and Types                      */
/*============================================================================*/

/*!
 *  @addtogroup mhsi_search_functionality
 *
 *  @{
 */

/*! @brief MHSI Search Handle
 *
 * Search Handle to determine valid active search session or not
 */
#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t MHSI_API_SEARCH_HANDLE;
#else
typedef uint32_t MHSI_API_SEARCH_HANDLE;
#endif /* ENABLE_LP64_SUPPORT */

/*! @brief MHSI Search Status
 *
 * Search Status values representing states of Active Search
 */
typedef enum MHSI_API_SEARCH_STATUS_TAG
{
    MHSI_API_SEARCH_STATUS_UNDEF,
            /*!< Validate user input */
    MHSI_API_SEARCH_STATUS_INITIATED,
            /*!< When Search starts, client is given with intiated status */
    MHSI_API_SEARCH_STATUS_PARTIAL,
            /*!< Portion of the search is completed, partial results ready shall
                 be given to client */
    MHSI_API_SEARCH_STATUS_COMPLETE,
            /*!< search is fully completed and complete status shall be given */
    MHSI_API_SEARCH_STATUS_STOPPED,
            /*!< Indicate client Search stopped status */
    MHSI_API_SEARCH_STATUS_INTERRUPTED,
            /*!< Indicate client search interrupted status */
    MHSI_API_SEARCH_STATUS_FAILED,
            /*!< Indicate client with search failed status */
    MHSI_API_SEARCH_STATUS_INFO_NOT_FOUND,
            /*!< Indicate client with information not found status */
    MHSI_API_SEARCH_STATUS_LASTVALUE
            /*!< Validate user input */
}MHSI_API_SEARCH_STATUS;

/*! @brief Search Callback Function
 *
 * Output function notifying the active search session state.
 */
typedef MHSI_API_STATUS (*MHSI_API_SEARCH_CALLBACK)(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        MHSI_API_SEARCH_STATUS search_status);

/*!
 *  @} @skip mhsi_search_functionality
 */


/*============================================================================*/
/*  MHSI_API_StartSearch() Definitions and Types                              */
/*============================================================================*/

/* -------------------------------------------------------------------------- */
/* Basic Event Search Definitions and Types                                   */
/* -------------------------------------------------------------------------- */

/*!
 *  @addtogroup mhsi_search_functionality
 *
 *  @{
 */

/*! @brief Time Criteria
 *
 * Input time criteria to search for events
 */
typedef union MHSI_API_SEARCH_IN_TIME_TAG
{
    /*! @brief Search at given date & time
     *
     * Search for all events starting at specific date time.
     * Example: Monday, 12:00PM
     */
    struct
    {
        uint32_t event_date_time;
            /*!< epoch time, to search events at specific date & time */
    }events_at_time;

    /*! @brief Search for all events between times
     *
     * Example: Between Monday & Wednesday
     */
    struct
    {
        uint32_t event_start_date_time;
            /*!< epoch time, to search events at on or after start date & time */
        uint32_t event_end_date_time;
            /*!< epoch time, to search events not greater than end date & time */
    }events_between_time;
}MHSI_API_SEARCH_IN_TIME;

/*!
 * @brief search combination definition
 */
typedef uint32_t MHSI_API_SEARCH_COMBINATION;

#define MHSI_API_SEARCH_ON_EVENT_NAME           (0x0001U)
                                    /*!< Search on Event Name */
#define MHSI_API_SEARCH_ON_EVENT_SYNOPSIS       (0x0002U)
                                    /*!< Search on Event Synopsis */
#define MHSI_API_SEARCH_ON_EVENT_GENRE          (0x0004U)
                                    /*!< Search on Event Genre*/
#define MHSI_API_SEARCH_ON_EVENT_CONTENT        (0x0008U)
                                    /*!< Search on Event Content*/
#define MHSI_API_SEARCH_ON_EVENT_RATING         (0x0010U)
                                    /*!< Search on Event Rating */
#define MHSI_API_SEARCH_ON_EVENT_AT_TIME        (0x0020U)
                                    /*!< Search on Event at given time*/
#define MHSI_API_SEARCH_ON_EVENT_BETWEEN_TIME   (0x0040U)
                                    /*!< Search on Event between two times */
#define MHSI_API_SEARCH_ON_EVENT_EXT_SYNOPSIS   (0x0080U)
                                    /*!< Search on Event Extended synopsis */

/*! @brief Sort Fields
 *
 * Search fields that are marked for Sorting
 */
typedef enum MHSI_API_SEARCH_SORT_FIELD_TAG
{
    MHSI_API_SORT_ON_UNDEF,
        /*!< Validate user input */
    MHSI_API_SORT_ON_EVENT_NAME,
        /*!< Sort on Event Name */
    MHSI_API_SORT_ON_EVENT_SYNOPSIS,
        /*!< Sort on Event Synopsis */
    MHSI_API_SORT_ON_EVENT_GENRE,
        /*!< Sort on Event Genre */
    MHSI_API_SORT_ON_EVENT_CONTENT,
        /*!< Sort on Event Content */
    MHSI_API_SORT_ON_EVENT_RATING,
        /*!< Sort on Event Rating */
    MHSI_API_SORT_ON_EVENT_EXT_SYNOPSIS,
        /*!< Sort on Event Extended Synopsis */
    MHSI_API_SORT_ON_EVENT_START_TIME,
        /*!< Sort on Event start time */
    MHSI_API_SORT_ON_LASTVALUE
        /*!< Validate user input */
}MHSI_API_SEARCH_SORT_FIELD;

/*! @brief Search Type
 *
 * Type of Search to performed.
 */
typedef enum MHSI_API_SEARCH_TYPE_TAG
{
    MHSI_API_SEARCH_TYPE_START,
        /*!< Validate user input */
    MHSI_API_SEARCH_TYPE_WILD_CARD,
        /*!< Wild Card Search */
    MHSI_API_SEARCH_TYPE_WORD,
        /*!< Word Search */
    MHSI_API_SEARCH_TYPE_START_WITH,
        /*!< Word Search variant including starting word*/
    MHSI_API_SEARCH_TYPE_END
        /*!< Validate user input */
}MHSI_API_SEARCH_TYPE;

/*! @brief Search on Basic Event Properties
 *
 * Various input criteria for doing search operation on basic event properties.
 */
typedef struct MHSI_QC_SEARCH_ELEM_BASIC_EVENT_TAG
{
    char input_text[MHSI_MAX_EVT_NAME_LEN];
        /*!< text entered by user, could be Unicode also. */
    uint8_t input_text_length;
        /*!< length of the inputted text */
    uint8_t content_nibbles;
        /*!< search match based on event genre */
    uint8_t user_nibbles;
        /*!< search match based on event content */
    uint8_t event_rating;
        /*!< search match based on parental rating */
    uint8_t max_results_req; /* max results required*/
    MHSI_API_SEARCH_IN_TIME input_time;
        /*!< search based on time.
         * @note by default search will look for events greater than
         * or equal to current time, thereby avoiding past events. */
    MHSI_API_SEARCH_COMBINATION search_combo;
        /*!< Combination of input fields to make search */
    MHSI_API_SEARCH_SORT_FIELD sort_field;
        /*!< to get results in sorted order
         * @note Currently sort is not supported on multiple fields. */
    MHSI_API_SEARCH_TYPE search_type;
        /*!< the type of search to apply */
}MHSI_QC_SEARCH_ELEM_BASIC_EVENT;

/*!
 *  @} @skip mhsi_search_functionality
 */

/* -------------------------------------------------------------------------- */
/* Relative Search Definitions and Types                                      */
/* -------------------------------------------------------------------------- */

/*!
 *  @addtogroup mhsi_search_functionality
 *
 *  @{
 */

/*!
 *  @brief Sort orders for relative searches.
 */
typedef enum MHSI_API_EVENT_SORT_BY_TAG
{
    MHSI_API_EVENT_SORT_BY_UNDEF,
        /*!< Validate user input */
    MHSI_API_EVENT_SORT_BY_TIME,
        /*!< Sort results by start time */
    MHSI_API_EVENT_SORT_BY_LCN,
        /*!< Sort results by logical channel number */
    MHSI_API_EVENT_SORT_BY_TIME_AND_LCN,
        /*!< Sort results by start time and logical channel number */
    MHSI_API_EVENT_SORT_BY_AZ_ORDER,
        /*!< Sort results event title */
    MHSI_API_EVENT_SORT_BY_LASTVALUE
        /*!< Validate user input */
}MHSI_API_EVENT_SORT_BY;

/*!
 *  @brief All relative search filter details.
 */
typedef struct MHSI_API_SEARCH_RELATIVE_TAG
{
    MHSI_API_IN_PARAM_BAG_PARAMETER *in_param_bag;
                                /*!< parameter in_param_bag containing list of input
                                     criteria values */
    uint8_t num_of_params;
                                /*!< number of parameters inputted */
    MHSI_API_EVENT_SORT_BY order;
                                /*!< Required sort order of search results */
}MHSI_API_SEARCH_RELATIVE;

/*!
 *  @brief Determines how to move position in a relative search.
 */
typedef enum MHSI_API_RELATIVE_MOVE_TYPE_TAG
{
    MHSI_API_RELATIVE_MOVE_TYPE_UNDEF,
        /*!< Validate user input */
    MHSI_API_RELATIVE_MOVE_TYPE_POSITION,
        /*!< Move to a position relative to start, current or end */
    MHSI_API_RELATIVE_MOVE_TYPE_EVENT_DVB,
        /*!< Move to a specific event, identified using DVB IDs */
    MHSI_API_RELATIVE_MOVE_TYPE_EVENT_TVA,
        /*!< Move to a specific event, identified using TVA IDs */
    MHSI_API_RELATIVE_MOVE_TYPE_EVENT_XSI,
        /*!< Move to a specific event, identified using XSI IDs */
    MHSI_API_RELATIVE_MOVE_TYPE_START_TIME,
        /*!< Move to events that start at a specific time */
    MHSI_API_RELATIVE_MOVE_TYPE_LASTVALUE
        /*!< Validate user input */
}MHSI_API_RELATIVE_MOVE_TYPE;

/*!
 *  @brief Provides an origin to aid moving in relative searches.
 */
typedef enum MHSI_API_ORIGIN_TAG
{
    MHSI_API_ORIGIN_UNDEF,
        /*!< Validate user input */
    MHSI_API_ORIGIN_BEGINNING,
        /*!< Move is relative to the beginning */
    MHSI_API_ORIGIN_CURRENT,
        /*!< Move is relative to the current position */
    MHSI_API_ORIGIN_END,
        /*!< Move is relative to the end */
    MHSI_API_ORIGIN_LASTVALUE
        /*!< Validate user input */
}MHSI_API_ORIGIN;

/*!
 *  @brief "Move to position" information for a relative search.
 */
typedef struct MHSI_API_RELATIVE_MOVE_POSITION_TAG
{
    MHSI_API_ORIGIN origin;
        /*!< The origin of the move */
    int32_t offset;
        /*!< The offset from the origin. Must be 0 if origin is BEGINNING or END */
}MHSI_API_RELATIVE_MOVE_POSITION;

/*!
 *  @brief "Move to Event" using DVB ID information for a relative search.
 */
typedef struct MHSI_API_RELATIVE_MOVE_EVENT_DVB_TAG
{
    MHSI_API_SERVICE_REF serv_ref;
        /*!< Service reference */
    uint16_t event_id;
        /*!< DVB event ID */
}MHSI_API_RELATIVE_MOVE_EVENT_DVB;

/*!
 *  @brief "Move to Event" using XSI key information for a relative search.
 */
typedef struct MHSI_API_RELATIVE_MOVE_EVENT_XSI_TAG
{
    uint16_t svc_key;
        /*!< Service key */
    uint16_t event_id;
        /*!< DVB event ID */
}MHSI_API_RELATIVE_MOVE_EVENT_XSI;

/*!
 *  @brief "Move to Event" using TVA ID information for a relative search.
 */
typedef struct MHSI_API_RELATIVE_MOVE_EVENT_TVA_TAG
{
    uint8_t content[MHSI_API_MAX_CONT_BLOB_LENGTH];
        /*!< CONTENT_REF string */
    uint8_t event[MHSI_API_MAX_CONT_BLOB_LENGTH];
        /*!< EVENT_REF string */
}MHSI_API_RELATIVE_MOVE_EVENT_TVA;

/*!
 *  @brief Provides information to move within relative search results.
 */
typedef struct MHSI_API_RELATIVE_MOVE_TAG
{
    MHSI_API_RELATIVE_MOVE_TYPE type;
        /*!< The type of move being performed */
    union
    {
        MHSI_API_RELATIVE_MOVE_POSITION position;
            /*!< Move to a position */
        MHSI_API_RELATIVE_MOVE_EVENT_DVB dvb_event;
            /*!< Move to a DVB referenced event */
        MHSI_API_RELATIVE_MOVE_EVENT_TVA tva_event;
            /*!< Move to a TVA referenced event */
        MHSI_API_RELATIVE_MOVE_EVENT_XSI xsi_event;
            /*!< Move to a XSI referenced event */
        uint32_t start_time;
            /*!< Move to events starting from a specific time */
    } property;
        /*!< Property data */
}MHSI_API_RELATIVE_MOVE;

/*!
 *  @} @skip mhsi_search_functionality
 */

/* -------------------------------------------------------------------------- */
/* Search Criteria Definitions and Types                                      */
/* -------------------------------------------------------------------------- */

/*!
 *  @addtogroup mhsi_search_functionality
 *
 *  @{
 */

/*!
 * @brief Different types of search criteria
 */
/* @{ */
typedef uint32_t MHSI_API_SEARCH_CRITERIA_TYPE;

#define MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_PROPERTIES          (0x00000001U)
                /*!< Search on Basic Event Properties, like name, genre, etc */
#define MHSI_API_SEARCH_CRITERIA_TYPE_EVENT_BINXML_TAGS         (0x00000002U)
                /*!< Search on Various BinXML Tags */
#define MHSI_API_SEARCH_CRITERIA_TYPE_RELATIVE                  (0x00000003U)
                /*!< Search based on relative iterators */
/* @} */

/*! @brief Search Criteria
 *
 * Various input criteria for doing search operation.
 */
typedef struct MHSI_API_SEARCH_CRITERIA_TAG
{
    MHSI_API_SEARCH_CRITERIA_TYPE criteria_type;
        /*!< input search criteria type */
    uint32_t reserved;
        /*!< reserved for future use */
    union
    {
        MHSI_QC_SEARCH_ELEM_BASIC_EVENT *basic_event;
            /*!< Search on Basic Event Properties */
        MHSI_API_SEARCH_RELATIVE *relative;
            /*!< Search based on relative iterators */
    }search_element;
        /*!< List of different Search Elements */
}MHSI_API_SEARCH_CRITERIA;

/*!
 *  @} @skip mhsi_search_functionality
 */


/*============================================================================*/
/*  MHSI_API_GetSearchResults() Definitions and Types                         */
/*============================================================================*/

/* -------------------------------------------------------------------------- */
/* Get Result Criteria Definitions and Types                                  */
/* -------------------------------------------------------------------------- */

/*!
 *  @addtogroup mhsi_search_functionality
 *
 *  @{
 */

/*!
 * @brief Different types of search result type
 */
/* @{ */
typedef uint32_t MHSI_API_SEARCH_RESULT_TYPE;

#define MHSI_API_SEARCH_RESULT_TYPE_BASIC_EVENT                 (0x00000001U)
            /*!< Result type of basic event */
#define MHSI_API_SEARCH_RESULT_TYPE_BINXML_TAGS                 (0x00000002U)
            /*!< Result type of BinXML tags */
#define MHSI_API_SEARCH_RESULT_TYPE_FULL_EVENT                  (0x00000003U)
            /*!< Result type for fetching complete event information */
/* @} */

/*!
 * @brief Different types of search result type
 */
/* @{ */
typedef uint32_t MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE;

#define MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_INDEX       (0x00000001U)
            /*!< get results by index, caller needs to maintain */
#define MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_PAGE        (0x00000002U)
            /*!< get results by page wise, internally maintained - TBD */
#define MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE    (0x00000003U)
            /*!< get results by relative */
/* @} */

/*! @brief Get search results by index
 *
 * input criteria for getting search results.
 */
typedef struct MHSI_API_SEARCH_GET_RESULT_BY_INDEX_TAG
{
    uint32_t index;
        /*!< index of the result list, caller should
         * keep track of result index */
    uint32_t get_n_items;
        /*!< number of items to retrieve, if unsuccessful it will be
         * updated with obtained value */
}MHSI_API_SEARCH_GET_RESULT_BY_INDEX;

/*!
 * @brief Get relative search results.
 *
 * Input criteria for getting search results.
 */
typedef struct MHSI_API_SEARCH_GET_RESULT_BY_RELATIVE_TAG
{
    uint32_t no_of_elements;
        /*!< Number of elements to get */
    MHSI_API_EVENT_REQUEST_FIELDS request_fields;
        /*!< desired event related information */
    void *memory_chunk;
        /*!< pointer to memory area where actual results
             shall be stored and corresponding param_bag shall
             be updated/pointed to the result element by MHSI */
    uint32_t memory_size;
        /*!< memory size that is been allocated, given as input
             to make sure MHSI shall not overflow beyond this
             value */
}MHSI_API_SEARCH_GET_RESULT_BY_RELATIVE;

/*! @brief Input Result Criteria
 *
 * Structure holding the input result criteria to retreive the request number
 * of results
 */
typedef struct MHSI_API_SEARCH_GET_RESULT_CRITERIA_TAG
{
    MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE get_type;
        /*!< type of retrieval to be made */
    union
    {
        MHSI_API_SEARCH_GET_RESULT_BY_INDEX index_retrieve;
            /*!< index type retrieval */
        MHSI_API_SEARCH_GET_RESULT_BY_RELATIVE by_relative;
            /*!< retrieve results based on relative iterators */
    }criteria_element;
        /*!< retrieval element */
}MHSI_API_SEARCH_GET_RESULT_CRITERIA;

/*!
 *  @} @skip mhsi_search_functionality
 */

/* -------------------------------------------------------------------------- */
/* Search Result Definitions and Types                                        */
/* -------------------------------------------------------------------------- */

/*!
 *  @addtogroup mhsi_search_functionality
 *
 *  @{
 */

/*!
 *  @brief  Event Info structure for Search Event extraction.
 */
typedef struct MHSI_API_SEARCH_EVENT_INFO_TAG
{
    MHSI_API_SERVICE_REF sref;          /*!< Service triplets.*/
    uint32_t start_date_time;           /*!< Epoch Start time of sought event.*/
    uint32_t duration;                  /*!< duration of the event.*/
    uint16_t event_id;                  /*!< event identifier.*/
    uint8_t user_nibbles;               /*!< Byte to hold user nibbles.*/
    uint8_t content_nibbles;            /*!< Byte to hold content nibbles. viz. event_genre */
    uint8_t event_rating;               /*!< Byte to hold parental rating. viz. event_content */
    char event_name[MHSI_MAX_EVT_NAME_LEN];
                                        /*!< Byte pointer to copy the event name. */
    uint16_t event_name_length;         /*!< Length of the event name. */
    uint32_t group_id;                  /*!< Group id. */
}MHSI_API_SEARCH_EVENT_INFO;

/*! @brief Search Result Structure
 *
 * Structure to hold the individual event information
 */
typedef struct MHSI_API_SEARCH_RESULT_TAG
{
    MHSI_API_SEARCH_RESULT_TYPE result_type;
        /*!< result type should be in-sync with
         * input criteria type, i.e., @see MHSI_API_SEARCH_CRITERIA_TYPE. */
    uint32_t reserved;
        /*!< reserved for future use */
    union
    {
        MHSI_API_EVENT_INFO *event_info;
            /*!< structure holding basic event info */
        MHSI_API_SEARCH_EVENT_INFO *search_event_info;
            /*!< structure holding basic event info with SREF */
        MHSI_API_OUTPUT_EVENT_EX *relative_event_info;
            /*!< structure holding events requested from a relative iterator */
    }result_element;
        /*!< Different Result elements based on input type */
}MHSI_API_SEARCH_RESULT;

/*!
 *  @} @skip mhsi_search_functionality
 */

/*!
 *  @addtogroup mhsi_search_functionality
 *
 *  @{
 */

/******************************************************************************
 * Function Name : MHSI_API_CreateSearchSession
 *****************************************************************************/
 /*!
 *  @brief              This interface will be used to create the search
 *                      session before initiating search operation.
 *
 *  @param[in]          search_callback - registered function that will be called
 *                                        to notify the status of active search
 *                                        session.
 *
 *  @param[out]         search_handle - output holding the active search session
 *                                      handle.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_CreateSearchSession(
                        MHSI_API_SEARCH_CALLBACK search_callback,
                        MHSI_API_SEARCH_HANDLE* search_handle);

/******************************************************************************
 * Function Name : MHSI_API_StartSearch
 *****************************************************************************/
 /*!
 *  @brief              This interface will start the search on database for
 *                      the given matching criteria.
 *
 *  @param[in]          search_criteria - various input conditions to
 *                                        search upon.
 *
 *  @param[out]         search_handle - output holding the active search session
 *                                      handle.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_StartSearch(
                        const MHSI_API_SEARCH_CRITERIA* search_criteria,
                        MHSI_API_SEARCH_HANDLE search_handle);


/******************************************************************************
 * Function Name : MHSI_API_StopSearch
 *****************************************************************************/
 /*!
 *  @brief              This interface will stop the ongoing search operation.
 *
 *  @param[in]          search_handle - active search session handle
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_StopSearch(
                        MHSI_API_SEARCH_HANDLE search_handle);


/******************************************************************************
 * Function Name : MHSI_API_GetSearchResults
 *****************************************************************************/
 /*!
 *  @brief              This interface retrieve the search results.
 *
 *  @param[in]          search_handle - active search session handle.
 *
 *  @param[in,out]      get_criteria - result retreival criteria.
 *
 *  @param[out]         search_results - output result structure that is given
 *                      by client will be filled.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetSearchResults(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        MHSI_API_SEARCH_GET_RESULT_CRITERIA *get_criteria,
                        const MHSI_API_SEARCH_RESULT *search_results);

/******************************************************************************
 * Function Name : MHSI_API_GetSearchResultsCount
 *****************************************************************************/
 /*!
 *  @brief              This interface retrieve the obtained search
                        results count.
 *
 *  @param[in]          search_handle - active search session handle.
 *
 *  @param[out]         result_count - result count for the given search
 *                      session will be returned.
 *
 *  @return             Returns the status of the request as MHSI_API_STATUS.
 *                          possible values are
 *                          MHSI_API_STATUS_OK - Request executed successfully.
 *                          MHSI_API_STATUS_NOT_OK - Unknown error occurred.
 *
 *  @pre                MHSI was initialized and ready.
 *
 *  @post               MHSI interface start the MHSI activity.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_GetSearchResultsCount(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        int32_t *result_count);

/******************************************************************************
 * Function Name : MHSI_API_MoveSearchRelative
 *****************************************************************************/
/*!
 * @brief               This interface will move the current position within a
 *                      relative search, such that subsequent results will be
 *                      relative to the new position.
 *
 * @param[in]           search_handle - active search session handle.
 *
 * @param[in]           move - position in the search results to move to.
 *
 * @return              Returns the status of the request as MHSI_API_STATUS.
 *                      Possible values are:
 *                          MHSI_API_STATUS_OK - Position in the list moved ok.
 *                          MHSI_API_STATUS_INFO_NOT_FOUND - An invalid position
 *                              was provided.
 *                          MHSI_API_STATUS_NOT_OK - Error occurred.
 *
 * @pre                 MHSI was initialized and ready, and the search handle
 *                      was created using
 *                      MHSI_API_SEARCH_GET_RESULT_CRITERIA_TYPE_BY_RELATIVE.
 *
 * @post                Results obtained from the search will be relative to the
 *                      new position.
 *
 *****************************************************************************/
MHSI_API_STATUS MHSI_API_MoveSearchRelative(
                        MHSI_API_SEARCH_HANDLE search_handle,
                        const MHSI_API_RELATIVE_MOVE *move);



/*!
 *  @} @skip mhsi_search_functionality
 */


#ifdef __cplusplus
}
#endif

#endif /* __INC_API_MHSI_SEARCH__ */


