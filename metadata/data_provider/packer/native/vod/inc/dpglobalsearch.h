/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Engine interface for Global Search Module           *
*  File Name           :  dp_globalsearch.h                                   *
*  Author              :  Satish Ambati                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for Global Search Module.                *
*                      :                                                      *
******************************************************************************/
#ifndef _DP_GLOBAL_SEARCH_H_
#define _DP_GLOBAL_SEARCH_H_

#define INVALID_SESSION_INDEX           (0xFFFF)
#define INVALID_SESSION_HANDLE          (0xFFFFFFFFU)    /*!<  invalid handle */
#define GS_MAX_MULTI_SEARCH_SESSIONS    (2) /* Max number of Multi-sessions that can be active */
#define INVALID_MULTI_SESSION_INDEX     (0xFFFF)
#define MAX_SUPPORTED_MULTI_LEGACY_SESSIONS (1)

typedef struct _DP_GLOBAL_SEARCH_PAYLOAD
{
    GSA_OPERATION_HANDLE session_handle;
    SEARCH_TYPE search_type;
    SEARCH_STATUS status;
} DP_GLOBAL_SEARCH_PAYLOAD;

typedef enum GLOBAL_SEARCH_STATUS_
{
    GLOBAL_SEARCH_STATUS_UNDEF                  = 0,
    GLOBAL_SEARCH_STATUS_START_COMPLETED        = 1,    /* Search completed sucessfully */
    GLOBAL_SEARCH_STATUS_IN_RETRIVAL            = 2,    /* On Search retrieval Request */
    GLOBAL_SEARCH_STATUS_RETRIVAL_COMPLETED     = 3,    /* On Search retrieval completed */
    GLOBAL_SEARCH_STATUS_STOPPED                = 4,    /* Search stop completed sucessfully */
    GLOBAL_SEARCH_STATUS_DESTROYED              = 5,    /* Search destroy completed sucessfully */
    GLOBAL_SEARCH_STATUS_FAILED                 = 6,    /* Search request failed */
    GLOBAL_SEARCH_STATUS_LAST                   = 7
}GLOBAL_SEARCH_STATUS;

typedef struct DP_RETRIEVAL_BIND_INFO_
{
    ULONG   limit;  //page size
    ULONG   offset; //skip value
    ULONG   row_id; // row id of resultant record.
}DP_RETRIEVAL_BIND_INFO;

typedef struct GLOBAL_SEARCH_RETRIEVAL_INFO_
{
    GSA_RESULT_SYSTEM_DLIST     result_list;                    /* Pointer to the result list of last Successful retrieval */
    LONG                        skip_count;                     /* Start Index of current retrieval. */
    ULONG                       size;                           /* Requested count  of current retrieval. */
    ULONG                       direction;                      /* Requested direction NEXT/PREVIOUS/FIRST of current retrival */
    ULONG                       last_retrieved_start_index;     /* Start Index of last successful retrieval(page) */
    ULONG                       retrieved_count;                /* Retrieved count of last successful retrieval. */
    ULONG                       last_retrieved_end_index_rowid; /* (Start Index + retrieved_count) ROWID of last successful retrieval(page) */
}GLOBAL_SEARCH_RETRIEVAL_INFO;

typedef struct GLOBAL_SEARCH_SESSION_INFO_
{
    GLOBAL_SEARCH_FILTER                filter;                     /* Search filter */
    GSA_SORT_CRITERIA_LIST              sort_criteria;              /* Sort filter */
    ULONG                               session_handle;             /* Session Identifier */
    GLOBAL_SEARCH_STATUS                session_status;             /* Search Status */
    ULONG                               total_num_results;          /* Total Results if search is completed */
    BOOLEAN                             is_session_destroyed;       /* Search Session destroyed*/
    GLOBAL_SEARCH_RETRIEVAL_INFO        retrieval_info;             /* Search Response data for current retrival request */
}GLOBAL_SEARCH_SESSION_INFO;

typedef struct GLOBAL_SEARCH_SESSION_INFO_LIST_
{
    USHORT                              no_of_active_sessions;
    GLOBAL_SEARCH_SESSION_INFO          session_info[GSA_MAX_SEARCH_SESSIONS];
} GLOBAL_SEARCH_SESSION_INFO_LIST;

typedef struct GLOBAL_SEARCH_MULTI_SESSION_INFO_
{
    GLOBAL_SEARCH_FILTER_LIST           filter_list;                /* Multi session search filter */
    GSA_SORT_CRITERIA_LIST              sort_criteria;              /* Multi session sort filter */
    ULONG                               session_handle;             /* Multi session Session Identifier */
    GLOBAL_SEARCH_HANDLE_LIST           session_handle_list;        /* Session Identifier of resultant sessions */
    GLOBAL_SEARCH_STATUS                session_status;             /* Multi session Search Status */
}GLOBAL_SEARCH_MULTI_SESSION_INFO;

typedef struct GLOBAL_SEARCH_MULTI_SESSION_INFO_LIST_
{
    USHORT                              no_of_active_multi_sessions;
    GLOBAL_SEARCH_MULTI_SESSION_INFO    multi_search_session_info[GS_MAX_MULTI_SEARCH_SESSIONS];
}GLOBAL_SEARCH_MULTI_SESSION_INFO_LIST;


/*****************************************************************************
*
* Function Name :   DPGlobalSearch_Start
* Description   :   Function to start the Global Search operation.
* Parameters    :   GLOBAL_SEARCH_FILTER* filter - Filter criteria to search the
*                                                  results for.
*                   GSA_SORT_CRITERIA_LIST *sort_criteria - Sort criteria for sorting the results
*
* Returns       :   GS_STATUS - GS_STATUS_OK if search is started successfully.
*                               Any other GS_STATUS type if an error occured or search start
*                                   failed with DP.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_Start(_in_ GLOBAL_SEARCH_FILTER* filter, 
                               _in_ GSA_SORT_CRITERIA_LIST *sort_criteria, 
                               _in_ USHORT session_index);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_Stop
* Description   :   Function to stop the Global Search operation.
* Parameters    :   ULONG session_handle - Search Session handle.
*
* Returns       :   GS_STATUS GS_STATUS_OK if search is stopped successfully.
*                               Any other GS_STATUS type if an error occured or search stop
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_Stop(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_Destroy
* Description   :   Function to destroy the Global Search session.
* Parameters    :   ULONG session_handle - Search Session handle which needs to be destroyed.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if search is destroyed successfully.
*                               Any other GS_STATUS type if an error occured or search
*                                   search destroy failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_Destroy(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_RetrieveResults
* Description   :   Function to retrieve the search results. This function requests
*                   GSA component to retrieve one page of results, the page size is specified
*                   by application. Response from GSA is asynchronous.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG num_of_elements - Number of results required i.e. the page size.
*                   ULONG retrieval_flag - flag to indicate the retrieval direction i.e. First/Next/Previous page
*                   LONG skip_count - Count to identify those many results to be skipped.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result retrieval is successful.
*                               Any other GS_STATUS type if an error occured or retrieval
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_RetrieveResults(_in_ ULONG session_handle,
                                          _in_ ULONG num_of_elements, 
                                          _in_ ULONG retrieval_flag,
                                          _in_ LONG skip_count);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_ExpandResults
* Description   :   Function to expand a search result indicated by its collapsed information.
*                   This function requests GSA component to expand the collapsed result
*                   previously retrieved by DPGlobalSearch_RetrieveResults() API.
*                   Response from GSA is asynchronous.
*
* Parameters    :   ULONG search_language - ISO639 Search Language used to get system String.
*                   ULONG session_handle - Search Session handle.
*                   UBYTE *collapse_id - Unique collapsed result list identifier string.
*                   ULONG source - source for which the expansion should work for.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result expansion is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   expansion failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_ExpandResults( UBYTE *search_language,
                                        ULONG session_handle,
                                        UBYTE *collapse_id,
                                        ULONG source);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_GetResultCount
* Description   :   As search results are retrieved asynchronously and application
*                   is notified with the current page results which other page results
*                   retrieval is still in progress, the total result count will keep
*                   on updating untill the search is not completed or stopped. Using this
*                   function application can request for the total number of results
*                   available at any instant of time.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG* num_of_elements - pointer, where the result count will be returned.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result ount fetching is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_GetResultCount( ULONG session_handle,
                                         ULONG* num_of_elements);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_GetLastRetrievedStartIndex
* Description   :   Returns start index
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG* start_index - pointer, where the start index will be returned.
*
* Returns       :   GS_STATUS GS_STATUS_OK if result count fetching is successful.
*                          ERROR if input parameters are invalid or
*                                fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_GetLastRetrievedStartIndex( ULONG session_handle,
                                                     ULONG* start_index);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_GetSearchListSize
* Description   :   This function will return the number of results present
*                   in the returned search list. It may or may not be same as the
*                   page size requested.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   USHORT *list_size - pointer where the list count is returned.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list size fetching is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_GetSearchListSize( ULONG session_handle,
                                            USHORT *list_size);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_GetResultSourceTypeArray
* Description   :   This method returns the array of result source type and collapsed
*                   information.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG *source_types - array pointer where the type will be filled.
*                   BOOLEAN *collapsed_array - array pointer where the collapsed value will be filled.
*                   ULONG list_size - List size of the input pointers.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if information is fetched successfully.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_GetResultSourceTypeArray( ULONG session_handle,
                                                   CONTENT_SOURCE_TYPE *source_types,
                                                   BOOLEAN *collapsed_array,
                                                   ULONG *item_type,
                                                   ULONG list_size);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_GetSearchResultList
* Description   :   This method will return the search result list.
*                   Its upto application to manage the result list.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   SEARCH_RESULT_ELEM *result_array - pointer to array of search results.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list is fetched.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
#ifdef ENABLE_EMD_SUPPORT
GS_STATUS DPGlobalSearch_GetSearchResultList( ULONG session_handle,
                                             _in_out_ DP_SEARCH_RESULT_ELEM *result_array);
#else
GS_STATUS DPGlobalSearch_GetSearchResultList( ULONG session_handle,
                                             _in_out_ SEARCH_RESULT_ELEM *result_array);
#endif

/* ********************* API's for Multi Query Search ****************************** */

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_StartMultiSearch
* Description   :   Function to start the Global Search operation.
* Parameters    :   GLOBAL_SEARCH_FILTER_LIST* filter - Filter criteria to search the
*                                                  results for.
*                   GSA_SORT_CRITERIA_LIST *sort_criteria - Sort criteria for sorting the results
*                   ULONG* session_handle - Search Session handle.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if search is started successfully.
*                               Any other GS_STATUS type if an error occured or search start
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_StartMultiSearch( GLOBAL_SEARCH_FILTER_LIST* filter_list,
                                GSA_SORT_CRITERIA_LIST *sort_criteria,
                                ULONG* session_handle);


/*****************************************************************************
*
* Function Name :   DPGlobalSearch_Stop
* Description   :   Function to stop the Global Search operation.
* Parameters    :   ULONG session_handle - Search Session handle.
*
* Returns       :   GS_STATUS GS_STATUS_OK if search is stopped successfully.
*                               Any other GS_STATUS type if an error occured or search stop
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_StopMultiSearch( ULONG session_handle);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_RetrieveResults
* Description   :   Function to retrieve the search results. This function requests
*                   DP component to retrieve one page of results, the page size is specified
*                   by application. Response from DP is asynchronous.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG num_of_elements - Number of results required i.e. the page size.
*                   ULONG retrieval_flag - flag to indicate the retrieval direction i.e. First/Next/Previous page
*                   LONG skip_count - Count to identify those many results to be skipped.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result retrieval is successful.
*                               Any other GS_STATUS type if an error occured or retrieval
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_RetrieveResults(_in_ ULONG session_handle,
                                         _in_ ULONG num_of_elements,
                                         _in_ ULONG retrieval_flag,
                                         _in_ LONG skip_count);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_GetResultSourceTypeArray
* Description   :   This method returns the array of result source type and collapsed
*                   information.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG *source_types - array pointer where the type will be filled.
*                   BOOLEAN *collapsed_array - array pointer where the collapsed value will be filled.
*                   ULONG list_size - List size of the input pointers.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if information is fetched successfully.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_GetResultSourceTypeArray(_in_ ULONG session_handle,
                                                  _out_ CONTENT_SOURCE_TYPE *source_types,
                                                  _out_ BOOLEAN *collapsed_array,
                                                  _out_ ULONG *item_type,
                                                  _in_ ULONG list_size);

/*****************************************************************************
*
* Function Name :   DPGlobalSearch_GetRetrievedSearchListSize
* Description   :   This function will return the number of GS session present
*                   in the Multi search request. 
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   USHORT *list_size - pointer where the list count is returned.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if GS sessions fetching is successful.
*                               Any other GS_STATUS type if an error occured 
*
*****************************************************************************/
GS_STATUS DPGlobalSearch_GetRetrievedSearchListSize(_in_ ULONG session_handle, 
                                                    _out_ USHORT *list_size);

/*****************************************************************************
*
* Function Name :   DPGLOBALSEARCH_Init
* Description   :   This function will initialize all the global variables
*
* Parameters    :   void
*
* Returns       :   SYSTEM_STATUS - DP_API_STATUS_OK if handler is registered
*                                   successfully. DP_API_STATUS_NOT_OK, otherwise.
*
*****************************************************************************/
SYSTEM_STATUS DPGLOBALSEARCH_Init(void);

#endif /* _DP_GLOBAL_SEARCH_H_ */
