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
*  File Name           :  dputil.h                                            *
*  Author              :  Sunil Kumar R                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for "DP Utility functions"               *
*                      :                                                      *
******************************************************************************/
#ifndef _DP_UTIL_H
#define _DP_UTIL_H_

/*****************************************************************************
*
* Function Name :   DPUtil_GetNextListNode
* Description   :   Retrieve a node's successor in given list
*
* Parameters    :   SYSTEMUTIL_DLIST_List_t list - pointer to the list
*                   SYSTEMUTIL_DLIST_ListNode_t ref_node - pointer to the node
*
* Returns       :   SYSTEMUTIL_DLIST_ListNode_t - pointer to node's successor
*
*****************************************************************************/
SYSTEMUTIL_DLIST_ListNode_t DPUtil_GetNextListNode(_in_ SYSTEMUTIL_DLIST_List_t list,
                                                   _in_ SYSTEMUTIL_DLIST_ListNode_t ref_node);

/*****************************************************************************
*
* Function Name :   DPUtil_DestroyResultElement
* Description   :   Method to free the memmory which is allocated for 
*                   result element.
*
* Parameters    :   SEARCH_RESULT_ELEM result_elem - The result element to free.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if destroying search result list 
*                   is success, GS_STATUS_NOT_OK, otherwise.
*
*****************************************************************************/
#ifdef ENABLE_EMD_SUPPORT
GS_STATUS DPUtil_DestroyResultElement (_in_ DP_SEARCH_RESULT_ELEM *result);
#else
GS_STATUS DPUtil_DestroyResultElement (_in_ SEARCH_RESULT_ELEM *result);
#endif

/*****************************************************************************
*
* Function Name :   DPUtil_DestroySearchResultList
* Description   :   Method to free the result element dlist memmory which 
*                   is allocated for result element.
*
* Parameters    :   GSA_RESULT_SYSTEM_DLIST result_list - The dlist pointer.
*                   ULONG *num_of_results - numner of results
*
* Returns       :   GS_STATUS - GS_STATUS_OK if destroying search result list 
*                   is success, GS_STATUS_NOT_OK, otherwise.
*
*****************************************************************************/

GS_STATUS DPUtil_DestroySearchResultList(_in_ GSA_RESULT_SYSTEM_DLIST *result_list,
                                         _in_ ULONG *num_of_results);

/*****************************************************************************
*
* Function Name :   DPUtil_IsSameStringIgnoringCase
* Description   :   Method to compare the strings by ignoring the case 
*                   i.e. on comparing test and TEST, returns TRUE.
*
* Parameters    :   char * str1    String1.
*                   char * str2    String2.
*
* Returns       :   GS_STATUS - GS_STATUS_OK if destroying search result list 
*                   is success, GS_STATUS_NOT_OK, otherwise.
*
*****************************************************************************/
BOOLEAN DPUtil_IsSameStringIgnoringCase(char *str1, char *str2);

#endif /* _DP_UTIL_H_ */
