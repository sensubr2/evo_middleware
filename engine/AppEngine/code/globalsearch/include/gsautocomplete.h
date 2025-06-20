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
*  Task/Module Name    :  Global Search (internal)                            *
*  File Name           :  gsautocomplete.h                                    *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for "Autocomplete search"                *
*                      :                                                      *
******************************************************************************/
#ifndef _GS_AUTOCOMPLETE_H_
#define _GS_AUTOCOMPLETE_H_

#ifdef FEATURE_GLOBAL_SEARCH

/*****************************************************************************
*
* Function Name :   GSAUTOCOMPLETE_InitGlobals
* Description   :   Initialize all the global vairables of the Auto Complete
*                   search module.
*
* Parameters    :   void
*
* Returns       :   void
*
*****************************************************************************/
void GSAUTOCOMPLETE_InitGlobals(void);

/*****************************************************************************
*
* Function Name :   GSAUTOCOMPLETE_ShutDown
* Description   :   Function to destroy all the Auto Complete sessions on
*                   shut down.
*
* Parameters    :   void
*
* Returns       :   void
*
*****************************************************************************/
void GSAUTOCOMPLETE_ShutDown(void);

/*****************************************************************************
*
* Function Name :   GSAUTOCOMPLETE_Handler
* Description   :   Handler EPGE Self-posted notifications in Auto Complete
*                   search module.
*
* Parameters    :   ULONG event - Notification event to be handled
*                   void *payload - pointer for self-posted payload structure
*
* Returns       :   GS_STATUS - GS_STATUS_OK if GSA event is notified successfully to APP.
*                               Any other GS_STATUS type if an error occurred or
*                                   failure to notify APP.
*
*****************************************************************************/
GS_STATUS GSAUTOCOMPLETE_Handler(_in_ ULONG event, _in_ void *payload);

/*****************************************************************************
*
* Function Name :   GSAUTOCOMPLETE_SearchStart
* Description   :   Method to start the auto complete operation. This method
*                   will try to fetch the auto completed string for the user
*                   entered partial text.
*
* Parameters    :   ULONG *session_handle - session handle to the created session, if
*                                           session was not created previously.
*                   UBYTE *search_string - partial string that need to be auto completed.
*                   AUTOCOMPLETE_SEARCH_FILTER* filter - auto complete search criteria.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if session start is successful.
*                               Any other GS_STATUS type if an error occurred or
*                                   start failed with GSA.
*
*****************************************************************************/
GS_STATUS GSAUTOCOMPLETE_SearchStart(_in_ AUTOCOMPLETE_SEARCH_FILTER *filter,
    _in_ UBYTE *search_string, _in_out_ ULONG *session_handle);

/*****************************************************************************
*
* Function Name :   GSAUTOCOMPLETE_SearchStop
* Description   :   Method to stop the previously started auto complete operation.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if session stop is successful.
*                               Any other GS_STATUS type if an error occurred or
*                                   stop failed with GSA.
*
*****************************************************************************/
GS_STATUS GSAUTOCOMPLETE_SearchStop(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   GSAUTOCOMPLETE_GetResultListSize
* Description   :   Method to return the auto complete result list size.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*                   USHORT *list_size - pointer to the list size.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list size retrieval is successful.
*                               Any other GS_STATUS type if an error occurred or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS GSAUTOCOMPLETE_GetResultListSize(_in_ ULONG session_handle,_out_ USHORT * list_size);

/*****************************************************************************
*
* Function Name :   GSAUTOCOMPLETE_GetResultList
* Description   :   Method to return the auto completed result list.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*                   AUTOCOMPLETE_RESULT *result_array - pointer where the result needs to be filled.
*                   ULONG list_size - input array size.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list size retrieval is successful.
*                               Any other GS_STATUS type if an error occurred or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS GSAUTOCOMPLETE_GetResultList(_in_ ULONG session_handle,
    _in_out_ AUTOCOMPLETE_RESULT *result_array, _in_ ULONG list_size);

/*****************************************************************************
*
* Function Name :   GSAUTOCOMPLETE_DestroyResultListCache
* Description   :   Method to destroy the auto completed result list cache.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if result list size retrieval is successful.
*                               Any other GS_STATUS type if an error occurred or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS GSAUTOCOMPLETE_DestroyResultListCache(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   GSAUTOCOMPLETE_SearchDestroy
* Description   :   Method to destroy the auto complete search session.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if session destroy is successful.
*                               Any other GS_STATUS type if an error occurred or
*                                   destroy failed with GSA.
*
*****************************************************************************/
GS_STATUS GSAUTOCOMPLETE_SearchDestroy(_in_ ULONG session_handle);

/*****************************************************************************
*
* Function Name :   GSAUTOCOMPLETE_GetSuggestionLetters
* Description   :   Method to return the next suggestion letters string.
*
* Parameters    :   ULONG session_handle - session handle to the created session.
*                   SYSTEMSTRING_Handle *sys_string - pointer where the letters needs to be filled.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if fetching letters is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed.
*
*****************************************************************************/
GS_STATUS GSAUTOCOMPLETE_GetSuggestionLetters(_in_ ULONG session_handle,
    _out_ SYSTEMSTRING_Handle *sys_string);

#endif /*FEATURE_GLOBAL_SEARCH*/

#endif /* _GS_AUTOCOMPLETE_H_ */

