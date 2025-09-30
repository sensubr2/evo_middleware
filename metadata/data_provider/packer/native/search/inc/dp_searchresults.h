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
#ifndef _DP_SEARCHRESULTS_H_
#define _DP_SEARCHRESULTS_H_


/******************************************************************************
*
*  Function Name : GS_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN
*
******************************************************************************/
/*!
  \brief Type of Client Search-Retrieve-Results Call-back function (ASYNC).

         This function is used to return search the results requested by the client
         using the Search-Retrieve-Results API.


  \param[in] search_handle,  Handle to the session created.
  \param[in] result_list, Handle to the result elements.
  \param[in] status Status of retrieval-Success for Failed.
  \param[in] start_index GSA Result Index of the first result element in the array.
  \param[in] nb_elem  Number of Result elements returned.

  \return #OK on successful execution.
  \return #ERROR if an error occured.
*/

typedef STATUS (*GS_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN) (GSA_OPERATION_HANDLE search_handle,
                                                          void *result_list,
                                                          SEARCH_STATUS status,
                                                          ULONG nb_elem,
                                                          ULONG start_index);

/* Retrieve payload */
typedef struct _SEARCH_RETRIEVE_RESULTS_PARAM
{
    GS_SEARCH_RETRIEVE_RESULTS_CALLBACK_FN  retieveCB;
    void                                    *result_list;
    ULONG                                   start_index;
    ULONG                                   nbElem;
}SEARCH_RETRIEVE_RESULTS_PARAM;

typedef struct _DP_SEARCH_PAYLOAD_
{
    GSA_OPERATION_HANDLE session_handle;
    SEARCH_TYPE search_type;
    SEARCH_STATUS status;
    union
    {
        SEARCH_RETRIEVE_RESULTS_PARAM result;
    }data;
} DP_SEARCH_PAYLOAD;

typedef struct _DP_SEARCH_RETRIEVE_PAYLOAD_
{
    GSA_OPERATION_HANDLE session_handle;
    SEARCH_TYPE search_type;
    ULONG num_of_elements;
    ULONG retrieval_flag;
    LONG skip_count;
} DP_SEARCH_RETRIEVE_PAYLOAD;

/*****************************************************************************
* Function Name :   SearchResult_GetGridItemContentList
* Description   :   API to get grid item contenet list and list size for input service.
*
* Parameters    :       _in_ GS_SEARCH_SESSION_INFO     *session_info,
*                       _in_ LOCATOR *serv_loc,
*                       _in_out_ DP_SEARCH_RESULT_ELEM *result_array,
*                       _out_ USHORT *list_size)
*
* Returns       :   GS_STATUS - GS_STATUS_OK successful else error.
*****************************************************************************/
GS_STATUS SearchResult_GetGridItemContentList(
                                _in_ GS_SEARCH_SESSION_INFO     *session_info,
                                _in_ LOCATOR                    *serv_loc,
                                _in_out_ DP_SEARCH_RESULT_ELEM  *result_array,
                                _out_ USHORT                    *list_size);

/*****************************************************************************
* Function Name :   SearchResult_GetGlobalSearchContentList
* Description   :   API to get search result list based on the content type.
*
* Parameters    :   _in_ GS_SEARCH_SESSION_INFO *p_session_info,
*                   _in_out_ DP_SEARCH_RESULT_ELEM *result_array,
*
* Returns       :   GS_STATUS - GS_STATUS_OK successful else error.
*****************************************************************************/
GS_STATUS SearchResult_GetGlobalSearchContentList(_in_ GS_SEARCH_SESSION_INFO *p_session_info,
                                                  _in_out_ DP_SEARCH_RESULT_ELEM *result_array);

/*****************************************************************************
* Function Name :   SearchResult_GetGridItemContentList
* Description   :   API to get array of result source type.
*
* Parameters    :   _in_ GS_SEARCH_SESSION_INFO *p_session_info.
*                   _out_ CONTENT_SOURCE_TYPE *source_types - array pointer where the type will be filled.
*                   _out_ BOOLEAN *collapsed_array - array pointer where the collapsed value will be filled.
*                   _out_ ULONG *item_type
*                   _in_ ULONG list_size - List size of the input pointers.
*
* Returns       :   GS_STATUS - GS_STATUS_OK successful else error.
*****************************************************************************/
GS_STATUS SearchResult_GetResultSourceTypeArray(_in_ GS_SEARCH_SESSION_INFO *p_session_info,
                                                _out_ CONTENT_SOURCE_TYPE *source_types,
                                                _out_ BOOLEAN *collapsed_array,
                                                _out_ ULONG *item_type,
                                                _in_  ULONG list_size);

GS_STATUS SearchResult_PopulateGridWindowEventsFromDB(
                                    GS_SEARCH_SESSION_INFO* session_info,
                                    GRID_WINDOW_RESP*       grid_resp);
#endif /* _DP_SEARCHRESULTS_H_ */

