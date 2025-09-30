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
*  Task/Module Name    :  Global Search internal - gs interfaces              *
*  File Name           :  gssearch.h                                          *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for global search feature                *
*                      :                                                      *
******************************************************************************/
#ifndef _GS_SEARCH_H_
#define _GS_SEARCH_H_

#ifdef FEATURE_GLOBAL_SEARCH

typedef struct _SEARCH_SESSION_INFO
{
    GSA_OPERATION_HANDLE session_handle;
    GSA_PARAMETER_BAG param_bag_handle;
    BOOLEAN is_retrieval_in_progress;
    BOOLEAN is_session_destroyed;

    SEARCH_FAILURE_RESPONSE search_failure_response;

    /* Pointer to the result list obtained as part of search callback. */
    GSA_RESULT_SYSTEM_DLIST result_list;
    /* Number of results obtained. Is valid only if search callback was received. */
    ULONG num_result_elems;
    /* Start Index of last successful retrieval. */
    ULONG start_index;
    GLOBAL_SEARCH_FILTER global_search_filter;
    GSA_SORT_CRITERIA_LIST sort_criteria;
    BOOLEAN is_session_stopped;
} SEARCH_SESSION_INFO;

typedef struct _SEARCH_SESSION_INFO_LIST
{
    USHORT no_of_active_sessions;
    SEARCH_SESSION_INFO session_info[GSA_MAX_SEARCH_SESSIONS];
} SEARCH_SESSION_INFO_LIST;

/*****************************************************************************
*
* Function Name :   GSSEARCH_InitGlobals
* Description   :   Global search module init
* Parameters    :   void
*
* Returns       :   void
*
*****************************************************************************/
void GSSEARCH_InitGlobals(void);

/*****************************************************************************
*
* Function Name :   GSSEARCH_ShutDown
* Description   :   Global search module shut down
* Parameters    :   void
*
* Returns       :   void
*
*****************************************************************************/
void GSSEARCH_ShutDown(void);


/*****************************************************************************
*
* Function Name :   GLOBALSEARCH_Handler
* Description   :   Handler EPGE Self-posted notifications in Global Search module.
*
* Parameters    :   ULONG event - Notification event to be handled
*                   void *payload - pointer for self-posted payload structure
*
* Returns       :   GS_STATUS - GS_STATUS_OK if GSA event is notified successfully to APP.
*                               Any other GS_STATUS type if an error occurred or
*                                   failure to notify APP.
*
*****************************************************************************/
GS_STATUS GSSEARCH_Handler(_in_ ULONG event, _in_ void *payload);

/*****************************************************************************
*
* Function Name :   GSSEARCH_SearchStart
* Description   :   Function to start the Global Search operation.
* Parameters    :   GLOBAL_SEARCH_FILTER* filter - Filter criteria to search the
*                                                  results for.
*                   GSA_SORT_CRITERIA_LIST *sort_criteria - Sort criteria for sorting the results
*                   ULONG* session_handle - Search Session handle.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if search is started successfully.
*                               Any other GS_STATUS type if an error occurred or search start
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS GSSEARCH_SearchStart(_in_ GLOBAL_SEARCH_FILTER *filter,
    _in_ GSA_SORT_CRITERIA_LIST *sort_criteria, _out_ ULONG *search_handle);

/*****************************************************************************
*
* Function Name :   GSSEARCH_SearchStop
* Description   :   Function to stop the Global Search operation.
* Parameters    :   ULONG session_handle - Search Session handle.
*
* Returns       :   GS_STATUS GS_STATUS_OK if search is stopped successfully.
*                               Any other GS_STATUS type if an error occurred or search stop
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS GSSEARCH_SearchStop(_in_ ULONG search_handle);

/*****************************************************************************
*
* Function Name :   GSSEARCH_GetResultCount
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
*                               Any other GS_STATUS type if an error occurred or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS GSSEARCH_GetResultCount(_in_ ULONG search_handle, _out_ ULONG *num_of_elements);

/*****************************************************************************
*
* Function Name :   GSSEARCH_RetrieveResults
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
*                               Any other GS_STATUS type if an error occurred or retrieval
*                                   failed with GSA.
*
*****************************************************************************/
GS_STATUS GSSEARCH_RetrieveResults(_in_ ULONG session_handle, _in_ ULONG num_of_elements,
    _in_ ULONG retrieval_flag, _in_ LONG skip_count);

/*****************************************************************************
*
* Function Name :   GSSEARCH_GetSearchListSize
* Description   :   This function will return the number of results present
*                   in the returned search list. It may or may not be same as the
*                   page size requested.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   USHORT *list_size - pointer where the list count is returned.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list size fetching is successful.
*                               Any other GS_STATUS type if an error occurred or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS GSSEARCH_GetSearchListSize(_in_ ULONG session_handle, _out_ USHORT *list_size);

/*****************************************************************************
*
* Function Name :   GSSEARCH_GetSearchResultList
* Description   :   This method will return the search result list.
*                   Its upto application to manage the result list.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   SEARCH_RESULT_ELEM *result_array - pointer to array of search results.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list is fetched.
*                               Any other GS_STATUS type if an error occurred or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS GSSEARCH_GetSearchResultList(_in_ ULONG session_handle,
    _in_out_ SEARCH_RESULT_ELEM *result_array);

/*****************************************************************************
*
* Function Name :   GSSEARCH_GetResultSourceTypeArray
* Description   :   This method returns the array of result source type and collapsed
*                   information.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG *source_types - array pointer where the type will be filled.
*                   BOOLEAN *collapsed_array - array pointer where the collapsed value will be filled.
*                   ULONG list_size - List size of the input pointers.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if information is fetched successfully.
*                               Any other GS_STATUS type if an error occurred or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS GSSEARCH_GetResultSourceTypeArray(_in_ ULONG session_handle,
    _out_ CONTENT_SOURCE_TYPE *source_types, _out_ BOOLEAN *collapsed_array,
    _out_ ULONG *item_type, _in_ ULONG list_size);

/*****************************************************************************
*
* Function Name :   GSSEARCH_ExpandResults
* Description   :   Function to expand a search result indicated by its collapsed information.
*                   This function requests GSA component to expand the collapsed result
*                   previously retrieved by ENGAPIGlobalSearchRetrieveResults() API.
*                   Response from GSA is asynchronous.
*
* Parameters    :   ULONG search_language - ISO639 Search Language used to get system String.
*                   ULONG session_handle - Search Session handle.
*                   UBYTE *collapse_id - Unique collapsed result list identifier string.
*                   ULONG source - source for which the expansion should work for.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result expansion is successful.
*                               Any other GS_STATUS type if an error occurred or
*                                   expansion failed with GSA.
*
*****************************************************************************/
GS_STATUS GSSEARCH_ExpandResults(_in_ UBYTE *search_language, _in_ ULONG session_handle,
    _in_ UBYTE *collapse_id, _in_ ULONG source);

/*****************************************************************************
*
* Function Name :   GSSEARCH_DestroySearchResultListCache
* Description   :   This method will destroy the search result list
*
* Parameters    :   ULONG session_handle - Search Session handle.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list destroy is done.
*                               Any other GS_STATUS type if an error occurred or
*                                   destroying failed with GSA.
*
*****************************************************************************/
GS_STATUS GSSEARCH_DestroySearchResultListCache(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   GSSEARCH_Destroy
* Description   :   Function to destroy the Global Search session.
* Parameters    :   ULONG session_handle - Search Session handle which needs to be destroyed.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if search is destroyed successfully.
*                               Any other GS_STATUS type if an error occurred or search
*                                   search destroy failed with GSA.
*
*****************************************************************************/
GS_STATUS GSSEARCH_Destroy(_in_ ULONG search_handle);

/*****************************************************************************
*
* Function Name :   GSSEARCH_GetLastRetrievedStartIndex
* Description   :   Returns start index of the last retrieval.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   ULONG* start_index - pointer, where the start index will be returned.
*
* Returns       :   GS_STATUS GS_STATUS_OK if fetching the last retrieved start index
*                             is successful.
*                             Any other GS_STATUS type if an error occurred
*
*****************************************************************************/
GS_STATUS GSSEARCH_GetLastRetrievedStartIndex(_in_ ULONG session_handle, _out_ ULONG* start_index);

/*****************************************************************************
*
* Function Name :   GSASEARCH_GetFailureResponse
* Description   :   Returns search failure reason for the session requested.
*
* Parameters    :   ULONG session_handle - Search Session handle.
*                   SEARCH_FAILURE_RESPONSE *search_failure_response - pointer, where the search failure reason will be returned.
*
* Returns       :   GS_STATUS GS_STATUS_OK if failure reason retreival is successful.
*                             Any other GS_STATUS type if an error occurred
*
*****************************************************************************/
GS_STATUS GSASEARCH_GetFailureResponse(_in_ ULONG session_handle, _out_ SEARCH_FAILURE_RESPONSE *search_failure_response);

#endif /*FEATURE_GLOBAL_SEARCH*/

#endif /* _GS_SEARCH_H_ */
