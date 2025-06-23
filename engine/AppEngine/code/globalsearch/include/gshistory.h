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
*  File Name           :  gshistory.h                                         *
*  Author              :  Abhoy Goyal                                         *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for "History search"                     *
*                      :                                                      *
******************************************************************************/
#ifndef _GS_HISTORY_H_
#define _GS_HISTORY_H_

#ifdef FEATURE_GLOBAL_SEARCH
/*****************************************************************************
*
* Function Name :   GSHISTORY_InitGlobals
* Description   :   Initialize all the global variables related to
*                   history search module.
*
* Parameters    :   void
* Returns       :   void
*
*****************************************************************************/
void GSHISTORY_InitGlobals(void);

/*****************************************************************************
*
* Function Name :   GSHISTORY_ClearSearchHistory
* Description   :   Clear the search history explicitly based on the user
*                   user request.
*
* Parameters    :   void
* Returns       :   GS_STATUS - GS_STATUS_OK if clearing is successful.
*                               Any other GS_STATUS type if an error occurred or
*                                   clearing is failed.
*
*****************************************************************************/
GS_STATUS GSHISTORY_ClearSearchHistory(void);

/*****************************************************************************
*
* Function Name :   GSHISTORY_GetSearchHistory
* Description   :   Get the search history list.
*
* Parameters    :   SEARCH_HISTORY_INFO *search_history - output buffer where the
*                                                         list will be populated.
*                   USHORT list_size - List size.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if list is copied successfully.
*                               Any other GS_STATUS type if an error occurred or
*                                   list not copied successfully.
*
*****************************************************************************/
GS_STATUS GSHISTORY_GetSearchHistory(_in_out_ SEARCH_HISTORY_INFO *search_history,
    _in_ USHORT list_size);

/*****************************************************************************
*
* Function Name :   GSHISTORY_GetHistoryListSize
* Description   :   This method will return the search history list size.
*
* Parameters    :   void
* Returns       :   USHORT listSize - List Size.
*
*****************************************************************************/
USHORT GSHISTORY_GetHistoryListSize(void);

/*****************************************************************************
*
* Function Name :   GSHISTORY_SaveRecentSearchQuery
* Description   :   This method will save the search parameters like searched string, content type,
*                   sources on which search was executed etc into the persistent storage.
*                   Depending upon the client macro, the storage media will be used.
*                   Thus if CLIENT_SEARCH_HISTORY_IN_NVRAM is TRUE, the searched parameters will
*                   be stored in NVRAM or else in SDRAM only.
*
* Parameters    :   GLOBAL_SEARCH_FILTER *filter - pointer to the search filter.
*                   GSA_SORT_CRITERIA_LIST *sort_criteria - pointer to the sort criteria.
* Returns       :   GS_STATUS - GS_STATUS_OK if saving history is successful.
*                               Any other GS_STATUS type if an error occured or
*                                   saving history is unsuccessful.
*
*****************************************************************************/
GS_STATUS GSHISTORY_SaveRecentSearchQuery(_in_ GLOBAL_SEARCH_FILTER *filter,
    _in_ GSA_SORT_CRITERIA_LIST *sort_criteria);

#endif /* FEATURE_GLOBAL_SEARCH */

#endif /* _GS_HISTORY_H_ */
