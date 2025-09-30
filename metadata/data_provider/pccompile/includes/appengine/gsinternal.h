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
*  Task/Module Name    :  Global Search internal - gs private interfaces      *
*  File Name           :  gsinternal.h                                        *
*  Author              :  Shrinivas Kamath                                    *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Headerfile for global search module private         *
*                         functions                                           *
*                      :                                                      *
******************************************************************************/
#ifndef _GS_INTERNAL_H_
#define _GS_INTERNAL_H_

#ifdef FEATURE_GLOBAL_SEARCH

/*Macro to find the Mask value of Global Search filter. */
#define  FILTER_MASK(hi,lo) \
    ((((unsigned long long int)hi) << 32) | lo)

/* Payload structures. */
/* Payload structure for auto complete create response self notification. */
typedef struct _AP_PL_AUTOCOMPLETE_CREATE_EVENT
{
    GSA_OPERATION_HANDLE session_handle;
    GSA_AUTOCOMPLETE_CREATE_STATUS status;
} AP_PL_AUTOCOMPLETE_CREATE_EVENT;

/* Payload for auto complete start response self notification. */
typedef struct _AP_PL_AUTOCOMPLETE_START_EVENT
{
    GSA_OPERATION_HANDLE session_handle;
    GSA_RESULT_SYSTEM_DLIST result_list;
    ULONG num_result_elems;
    GSA_SYSTEM_STRING next_char_set;
    ULONG max_available_results;
    GSA_AUTOCOMPLETE_START_STATUS status;
} AP_PL_AUTOCOMPLETE_START_EVENT;

/* Payload for auto complete stop response self notification. */
typedef struct _AP_PL_AUTOCOMPLETE_STOP_EVENT
{
    GSA_OPERATION_HANDLE session_handle;
    GSA_AUTOCOMPLETE_STOP_STATUS status;
} AP_PL_AUTOCOMPLETE_STOP_EVENT;

/* Payload for auto complete destroy response self notification. */
typedef struct _AP_PL_AUTOCOMPLETE_DESTROY_EVENT
{
    GSA_OPERATION_HANDLE session_handle;
    GSA_AUTOCOMPLETE_DESTROY_STATUS status;
} AP_PL_AUTOCOMPLETE_DESTROY_EVENT;

/* Payload for search start response self notification. */
typedef struct _AP_PL_SEARCH_STATUS_EVENT
{
    GSA_OPERATION_HANDLE session_handle;
    GSA_SEARCH_RESPONSE response;
    GSA_PARAMETER_BAG param_bag;
} AP_PL_SEARCH_STATUS_EVENT;

/* Payload for search retrieve response self notification. */
typedef struct _AP_PL_SEARCH_RETRIEVE_EVENT
{
    GSA_OPERATION_HANDLE session_handle;
    GSA_RESULT_SYSTEM_DLIST result_list;
    GSA_SEARCH_RESULT_RETRIEVAL_STATUS status;
    uint32_t start_index;
    uint32_t nb_elem;
    GSA_PARAMETER_BAG param_bag;
} AP_PL_SEARCH_RETRIEVE_EVENT;

/* Payload for search expand response self notification. */
typedef struct _AP_PL_SEARCH_EXPAND_EVENT
{
    GSA_OPERATION_HANDLE session_handle;
    GSA_RESULT_SYSTEM_DLIST expanded_list;
    GSA_SEARCH_RESULT_EXPAND_STATUS status;
    uint32_t nb_elem;
} AP_PL_SEARCH_EXPAND_EVENT;

/* Paylaod for search stop response self notification. */
typedef struct _AP_PL_SEARCH_STOP_EVENT
{
    GSA_OPERATION_HANDLE session_handle;
    GSA_SEARCH_STOP_STATUS status;
} AP_PL_SEARCH_STOP_EVENT;

/* Payload for search close response self notification. */
typedef struct _AP_PL_SEARCH_CLOSE_EVENT
{
    GSA_OPERATION_HANDLE session_handle;
    GSA_SEARCH_CLOSE_STATUS status;
} AP_PL_SEARCH_CLOSE_EVENT;

/* Payload for Global Search module self posted notifications. */
typedef struct _AP_PL_GLOBALSEARCH_EVENT
{
    GS_SEARCH_OPERATION    search_operation;
    union
    {
        AP_PL_AUTOCOMPLETE_CREATE_EVENT pl_autocomplete_create;
        AP_PL_AUTOCOMPLETE_START_EVENT pl_autocomplete_start;
        AP_PL_AUTOCOMPLETE_STOP_EVENT pl_autocomplete_stop;
        AP_PL_AUTOCOMPLETE_DESTROY_EVENT pl_autocomplete_destroy;
        AP_PL_SEARCH_STATUS_EVENT pl_search_status;
        AP_PL_SEARCH_RETRIEVE_EVENT pl_search_retrieve;
        AP_PL_SEARCH_EXPAND_EVENT pl_search_expand;
        AP_PL_SEARCH_STOP_EVENT pl_search_stop;
        AP_PL_SEARCH_CLOSE_EVENT pl_search_close;
    } data;
} AP_PL_GLOBALSEARCH_EVENT;

/*****************************************************************************
*
* Function Name :   GLOBALSEARCH_GetNotificationHandler
* Description   :   Method to get the notification handler for global search.
*
* Parameters    :   NotifySearchStatusHandler * gs_handler
*                             - pointer to notification handler
*
* Returns       :   GS_STATUS - GS_STATUS_OK if valid notification handler.
*                               Any other GS_STATUS type if an error occured or
*                                   fetching failed with GSA.
*
*****************************************************************************/
GS_STATUS GLOBALSEARCH_GetNotificationHandler(_in_out_ NotifySearchStatusHandler * gs_handler);

#endif /* FEATURE_GLOBAL_SEARCH */

#endif /* _GS_INTERNAL_H_ */
