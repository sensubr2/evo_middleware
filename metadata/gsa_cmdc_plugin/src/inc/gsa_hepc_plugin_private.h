/*****************************************************************************
*  Copyright (c) 2014  : CISCO Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : GSA HEPC Plugin
*  Task/Module Name    : Internal prototypes and declaration
*  File Name           :
*  Author              : Karuppaiya.K
*  Originated          :
*
*  Description         :
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef _GSA_HEPC_PLUGIN_PRIVATE_H_
#define _GSA_HEPC_PLUGIN_PRIVATE_H_

#define GSA_HEPC_PLUGIN_STRING                    "GSA_HEPC_PLUGIN"

#define GSA_HEPC_PLUGIN_MAX_SEARCH_SESSIONS       (GSA_MAX_SEARCH_SESSIONS)

#ifndef GSA_PURCHASE_HISTORY_PAGE_SIZE
#define GSA_PURCHASE_HISTORY_PAGE_SIZE             (30)
#endif /* GSA_PURCHASE_HISTORY_PAGE_SIZE */

/* Plug in Functionality Related mapping */
#define GSA_HEPC_PLUGIN_GENERATE_SESSION_HANDLE()                GSA_CMDC_Plugin_GenerateSessionHandle()
#define GSA_HEPC_PLUGIN_GET_SESSION_CRITERIA(_X)                        GSA_CMDC_Plugin_GetSessionCriteria _X
#define GSA_HEPC_PLUGIN_DESTORY_DLIST(_X)                                      GSA_CMDC_Plugin_DestroyDList _X
#define GSA_HEPC_PLUGIN_RTRV_SEARCH_RESULT_NOTIFY(_X)             GSA_CMDC_Plugin_RtrvSearchResultsNotify _X

/* OS related resource mapping */
#define GSA_HEPC_PLUGIN_MALLOC(_X)                                              GSA_CMDC_Plugin_Malloc _X
#define GSA_HEPC_PLUGIN_FREE(_X)                                                  GSA_CMDC_Plugin_Free _X

#define GSA_HEPC_PLUGIN_MUTEX_LOCK()                                     GSA_CMDC_Plugin_MutexLock()
#define GSA_HEPC_PLUGIN_MUTEX_UNLOCK()                                 GSA_CMDC_Plugin_MutexUnlock()

#define GSA_HEPC_PLUGIN_SYNC_SEM_WAIT()                               GSA_CMDC_Plugin_SyncSemWait()
#define GSA_HEPC_PLUGIN_SYNC_SEM_POST()                                GSA_CMDC_Plugin_SyncSemPost()

#define GSA_HEPC_PLUGIN_TASK_POST_NEW_WORK(_X)                   GSA_CMDC_Plugin_TaskPostNewWork _X


#define    GSA_HEPC_PLUGIN_SEARCH_OPERATION                       GSA_CMDC_PLUGIN_SEARCH_OPERATION
#define    GSA_HEPC_FILTER_DIRECTION_FORWARD                     CMDC_API_PB_FILTER_DIRECTION_FORWARD

/* Search STATE related mapping */
#define    GSA_HEPC_PLUGIN_SEARCH_STATE_INVALID          (0)
#define    GSA_HEPC_PLUGIN_SEARCH_STATE_START_INIT       (1)
#define    GSA_HEPC_PLUGIN_SEARCH_STATE_STARTED          (2)
#define    GSA_HEPC_PLUGIN_SEARCH_STATE_COMPLETED        (3)
#define    GSA_HEPC_PLUGIN_SEARCH_STATE_STOPPED          (4)
#define    GSA_HEPC_PLUGIN_SEARCH_STATE_FAILED           (5)

/* Retrieve STATE related mapping */
#define    GSA_HEPC_PLUGIN_RETRIEVAL_STATE_INVALID          GSA_CMDC_PLUGIN_RETRIEVAL_STATE_INVALID
#define    GSA_HEPC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS      GSA_CMDC_PLUGIN_RETRIEVAL_STATE_IN_PROGRESS
#define    GSA_HEPC_PLUGIN_RETRIEVAL_STATE_TIMED_OUT        GSA_CMDC_PLUGIN_RETRIEVAL_STATE_TIMED_OUT
#define    GSA_HEPC_PLUGIN_RETRIEVAL_STATE_FAILED           GSA_CMDC_PLUGIN_RETRIEVAL_STATE_FAILED
#define    GSA_HEPC_PLUGIN_RETRIEVAL_STATE_SUCCESS          GSA_CMDC_PLUGIN_RETRIEVAL_STATE_SUCCESS

/* Retrieve result behavior related mapping */
#define    GSA_HEPC_PLUGIN_RETRIEVAL_BEHAVIOUR_UNDEF        GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_UNDEF
#define    GSA_HEPC_PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC        GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_ASYNC
#define    GSA_HEPC_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC         GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_SYNC
#define    GSA_HEPC_PLUGIN_RETRIEVAL_BEHAVIOUR_LAST_VALUE   GSA_CMDC_PLUGIN_RETRIEVAL_BEHAVIOUR_LAST_VALUE

/* Error Status Related mapping */
#define GSA_HEPC_PLUGIN_STATUS_OK                       GSA_CMDC_PLUGIN_STATUS_OK
#define GSA_HEPC_PLUGIN_STATUS_NOT_OK                   GSA_CMDC_PLUGIN_STATUS_NOT_OK
#define GSA_HEPC_PLUGIN_STATUS_INVALID_PARAM            GSA_CMDC_PLUGIN_STATUS_INVALID_PARAM
#define GSA_HEPC_PLUGIN_STATUS_ILLEGAL_OPERATION        GSA_CMDC_PLUGIN_STATUS_ILLEGAL_OPERATION
#define GSA_HEPC_PLUGIN_STATUS_OUT_OF_MEMORY            GSA_CMDC_PLUGIN_STATUS_OUT_OF_MEMORY
#define GSA_HEPC_PLUGIN_STATUS_FAILED                   GSA_CMDC_PLUGIN_STATUS_FAILED
#define GSA_HEPC_PLUGIN_STATUS_NOT_SUPPORTED            GSA_CMDC_PLUGIN_STATUS_NOT_SUPPORTED

/* The order/position in which the element to be added to the list */
#define    GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_UNDEF          (0U)
#define    GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_APPEND            (1U)
#define    GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_PREPEND            (2U)
#define    GSA_HEPC_PLUGIN_RETRIEVE_LIST_ELE_LAST            (3U)

/* Task payload related mapping */
typedef GSA_CMDC_PLUGIN_SEARCH_SESSION             GSA_HEPC_PLUGIN_SEARCH_SESSION;
typedef GSA_CMDC_PLUGIN_INT_STATUS                      GSA_HEPC_PLUGIN_INT_STATUS;
typedef GSA_CMDC_PLUGIN_SEARCH_STATE                      GSA_HEPC_PLUGIN_SEARCH_STATE;
typedef GSA_CMDC_PLUGIN_RETRIEVE_INFO                  GSA_HEPC_PLUGIN_RETRIEVE_INFO;
typedef GSA_CMDC_PLUGIN_OPERATION_CRITERIA          GSA_HEPC_PLUGIN_OPERATION_CRITERIA;

typedef GSA_CMDC_PLUGIN_START_SEARCH_PAYLOAD             GSA_HEPC_PLUGIN_START_SEARCH_PAYLOAD;
typedef GSA_CMDC_PLUGIN_STOP_SEARCH_PAYLOAD             GSA_HEPC_PLUGIN_STOP_SEARCH_PAYLOAD;
typedef GSA_CMDC_PLUGIN_CLOSE_SEARCH_PAYLOAD             GSA_HEPC_PLUGIN_CLOSE_SEARCH_PAYLOAD;
typedef GSA_CMDC_PLUGIN_SEARCH_STATUS_PAYLOAD             GSA_HEPC_PLUGIN_SEARCH_STATUS_PAYLOAD;
typedef GSA_CMDC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD             GSA_HEPC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD;
typedef GSA_CMDC_PLUGIN_DESTROY_RESPONSE_PAYLOAD             GSA_HEPC_PLUGIN_DESTROY_RESPONSE_PAYLOAD;
typedef GSA_CMDC_PLUGIN_DESTROY_SRCH_DLIST_PAYLOAD             GSA_HEPC_PLUGIN_DESTROY_SRCH_DLIST_PAYLOAD;


typedef struct gsa_hepc_plugin_history_filter_params_
{
    uint32_t start_date;
/* as of now, only start_date are being used, new members shall be added in future if need */
}GSA_HEPC_PLUGIN_HISTORY_FILTER_PARAMS;

typedef struct gsa_hepc_plugin_history_paging_params_
{
    uint32_t page_num;
    uint32_t page_size;
    uint8_t* last_record;
/* as of now, only above mentioned 3 fields are being used, new members shall be added in future if need */
}GSA_HEPC_PLUGIN_HISTORY_PAGING_PARAMS;

typedef struct gsa_hepc_plugin_history_display_params_
{
    CMDC_HEP_API_Sort_Type_t sort_by;
    CMDC_HEP_API_Sort_Direction_t sort_dir;
/* new members shall be added in future if need */
}GSA_HEPC_PLUGIN_HISTORY_DISPLAY_PARAMS;

typedef struct gsa_hepc_plugin_history_request_params_
{
    GSA_HEPC_PLUGIN_HISTORY_FILTER_PARAMS filter;
    GSA_HEPC_PLUGIN_HISTORY_PAGING_PARAMS paging;
    GSA_HEPC_PLUGIN_HISTORY_DISPLAY_PARAMS display;
}GSA_HEPC_PLUGIN_HISTORY_REQUEST_PARAMS;

typedef struct gsa_hepc_plugin_retrieval_info_
{
    uint32_t request_start_index;
    uint32_t request_num_of_elem;
    uint32_t copy_start_index;
    uint32_t copy_num_of_elem;
    uint32_t retr_direction;
    bool request_required;
    bool copy_required;
}GSA_HEPC_PLUGIN_RETRIEVAL_INFO;

/* Function prototypes */

void GSA_HEPC_Plugin_GetFreeSearchSession(GSA_HEPC_PLUGIN_SEARCH_SESSION **p_search_session);
GSA_HEPC_PLUGIN_SEARCH_SESSION *GSA_HEPC_Plugin_GetSearchSessionDetails(GSA_PLUGIN_SEARCH_HANDLE search_handle);
GSA_HEPC_PLUGIN_SEARCH_SESSION *GSA_HEPC_Plugin_GetSearchSessDetailsByReqHandle(CMDC_API_Request_Handle request_handle);

void GSA_HEPC_Plugin_UpdateResponseIndices(uint32_t num_results,
                                           uint32_t total_results_available,
                                           CMDC_API_Object_Handle resp_hndl,
                                           GSA_HEPC_PLUGIN_RETRIEVE_INFO *retrieve_info,
                                           GSA_CMDC_PLUGIN_CMDC_RESPONSE_INFO *resp_info);

CMDC_HEP_API_ClientHandle_t GSA_HEPC_Plugin_GetClienthandle(void);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_CreateSystemString(const UBYTE *string,
                                  UBYTE string_len, SYSTEMSTRING_Handle *handle);

void GSA_HEPC_Plugin_NotifySearchStatus(CMDC_HEP_API_NotifyResponse_t *response);

void GSA_HEPC_Plugin_InitializeSearchSession(GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session,
                                                        GSA_HEPC_PLUGIN_START_SEARCH_PAYLOAD *start_search_payload,
                                                         GSA_HEPC_PLUGIN_RETRIEVE_INFO *retrieve_info);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_SetDeviceInfo(GSA_DEVICE_ADDR* device_prop_ptr);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_SetFilters( CMDC_HEP_API_RequestHandle_t hepc_req_handle,
                                                                GSA_HEPC_PLUGIN_HISTORY_REQUEST_PARAMS* req_params);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ReSetFilters( CMDC_HEP_API_RequestHandle_t hepc_req_handle,
                    GSA_HEPC_PLUGIN_RETRIEVAL_INFO *calc_rtrv_info, uint32_t result_w_size);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_CalculateCopyAndRequestIndex(GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session,
                                                        GSA_HEPC_PLUGIN_RTRV_SEARCH_RESULTS_PAYLOAD *rtrv_request_info,
                                                        GSA_HEPC_PLUGIN_RETRIEVAL_INFO *calc_rtrv_info);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_RequestSearchContents(GSA_HEPC_PLUGIN_SEARCH_SESSION *search_session,
                                                        GSA_HEPC_PLUGIN_RETRIEVAL_INFO *calc_rtrv_info);

void GSA_HEPC_Plugin_RetrieveSearchResults_Cb(CMDC_HEP_API_NotifyResponse_t *response);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_RecordContentToDList(
                                            GSA_CMDC_PLUGIN_SEARCH_SESSION *search_session,
                                            GSA_RESULT_ELEM *search_result_elem, uint32_t direction);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ExtractHistoryRecordContent(CMDC_HEP_API_ObjectHandle_t object_handle,
                                                                             GSA_RESULT_ELEMENT_PURCHASE_HISTORY*record_content);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ExtractListElementsInForwardOrder(
                                                                            GSA_HEPC_PLUGIN_SEARCH_SESSION* search_session,
                                                                            uint32_t start_index,
                                                                            uint32_t* num_elem_extracted);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ExtractListElementsInBackwardOrder(
                                                                            GSA_HEPC_PLUGIN_SEARCH_SESSION* search_session,
                                                                            uint32_t start_index,
                                                                            uint32_t* num_elem_extracted);

GSA_PLUGIN_STATUS GSA_HEPC_Plugin_ExtractHistorySearchResults(
                                                                            GSA_HEPC_PLUGIN_SEARCH_SESSION* search_session,
                                                                            uint32_t start_index,
                                                                            uint32_t* num_of_elem_need,
                                                                            uint32_t direction);

#endif /* _GSA_HEPC_PLUGIN_PRIVATE_H_ */


