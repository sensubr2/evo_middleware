/******************************************************************************
*           Copyright (c) 2012       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  Head-End Purchase History module                    *
*  File Name           :  hephistory.c                                        *
*  Author              :  Rakesh Pujari                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with HEP History                  *
*                      :                                                      *
*                                                                             *
******************************************************************************/

#include <time.h>
#include "string.h"
#include "type.h"
#include "device.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "api_cmm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apicontext.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtvsim.h"
#include "xtveim.h"
#include "hephistory.h"
#include "hephistoryparser.h"

/* For Logger */
#include "applog.h"

/* generalizing the debug macro for this file specific debug macro*/
#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params)  EPGE_HEPHISTORY_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define INVALID_HANDLE              (0xFFFF)
#define HISTORY_LIST_CACHE_SIZE     (1)

static PurchaseHistoryEventHandler f_notify_purchase_history_event_Handler = NULL;

static PURCHASE_HISTORY_INFO f_history_list_cache[HISTORY_LIST_CACHE_SIZE] = {{INVALID_HANDLE, NULL}};

static STATUS GetFreeHistoryInfoSlot(_out_ PURCHASE_HISTORY_INFO **history);

static STATUS GetHistoryList(_in_ ULONG handle, _out_ PURCHASE_HISTORY_LIST ***list);

STATUS ENGAPIHepHistoryRequestPurchaseHistory(_in_ HEP_HISTORY_INFO_FILTER *hep_history_info_filter, _out_ ULONG *handle)
{
    STATUS status = ERROR;
    GCA_STATUS gca_status = GCA_ACTION_FAILED;
    PURCHASE_HISTORY_REQUEST history_request = {0};
    PURCHASE_HISTORY_INFO *history = NULL;

    EPGE_ENTRY_DBG(("ENGAPIHepHistoryRequestPurchaseHistory()"));

    if ((NULL == hep_history_info_filter) && (NULL == handle))
    {
        EPGE_ERROR_DBG(("ENGAPIHepHistoryRequestPurchaseHistory(): Invalid input parameters"));
        EPGE_EXIT_DBG(("ENGAPIHepHistoryRequestPurchaseHistory"));
        return status;
    }

    status = GetFreeHistoryInfoSlot(&history);
    if ((OK == status) && (NULL != history))
    {
        history_request.filter = hep_history_info_filter->uri;
        history_request.filter_length = HISTORY_QUERY_URI_LEN;
        history_request.purchaseType = hep_history_info_filter->history_type; /* domain or device */
        history_request.tag = HEADEND_PURCHASE_TAG; /* supported only for HEP */

        gca_status = APICaGetPurchaseHistory(&history_request, handle);
        EPGE_DBG(("ENGAPIHepHistoryRequestPurchaseHistory() <status of APICaGetPurchaseHistory> status = %d", status));
        if (GCA_OK == gca_status)
        {
            history->handle = *handle; /* update the handle in history info */
            EPGE_DBG(("ENGAPIHepHistoryRequestPurchaseHistory()  handle= %d", *handle));
        }
        else
        {
            status = ERROR;
        }
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIHepHistoryRequestPurchaseHistory() <List is full. Destroy the list before request> "));
    }

    EPGE_DBG(("ENGAPIHepHistoryRequestPurchaseHistory() status = %d", status));
    EPGE_EXIT_DBG(("ENGAPIHepHistoryRequestPurchaseHistory()"));
    return status;
}

void ENGAPIHepHistoryRegisterPurchaseHistoryCallback(_in_ PurchaseHistoryEventHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIHepHistoryRegisterPurchaseHistoryCallback()"));

    EPGE_DBG(("ENGAPIHepHistoryRegisterPurchaseHistoryCallback() <handler = 0x%x>", handler));
    f_notify_purchase_history_event_Handler = handler;
    EPGE_EXIT_DBG(("ENGAPIHepHistoryRegisterPurchaseHistoryCallback()"));
}

STATUS ENGAPIHepHistoryDestroyHistoryResponse(_in_ ULONG handle)
{
    STATUS status = ERROR;
    UBYTE idx = 0;

    EPGE_ENTRY_DBG(("ENGAPIHepHistoryDestroyHistoryResponse()"));

    EPGE_DBG(("ENGAPIHepHistoryDestroyHistoryResponse() <input param handle = %d>", handle));

    for (idx = 0; idx < HISTORY_LIST_CACHE_SIZE; idx++)
    {
        if (handle == f_history_list_cache[idx].handle)
        {
            EPGE_DBG(("ENGAPIHepHistoryDestroyHistoryResponse() <list is Found>"));
            f_history_list_cache[idx].handle = INVALID_HANDLE; /* mark it to invalid handle */
            if (f_history_list_cache[idx].list)
            {
#ifdef FEATURE_XMLDOM_PARSER
                HEPHistoryList_FreeList(f_history_list_cache[idx].list);
#endif /* FEATURE_XMLDOM_PARSER */
                f_history_list_cache[idx].list = NULL;
            }
            status = OK;
            break;
        }
    }
    EPGE_DBG(("ENGAPIHepHistoryDestroyHistoryResponse() <status =%d>", status));
    EPGE_EXIT_DBG(("ENGAPIHepHistoryDestroyHistoryResponse()"));
    return status;
}

STATUS ENGAPIHepHistoryGetHepHistoryInfoList(_in_ ULONG handle, _in_ ULONG num_of_elements, _out_ HEP_HISTORY_INFO *history_list)
{
    STATUS status = ERROR;
#ifdef FEATURE_XMLDOM_PARSER
    PURCHASE_HISTORY_LIST **list = NULL;

    EPGE_ENTRY_DBG(("ENGAPIHepHistoryGetHepHistoryInfoList()"));

    if (NULL == history_list)
    {
        EPGE_ERROR_DBG(("ENGAPIHepHistoryGetHepHistoryInfoList(): Invalid input parameter"));
        EPGE_EXIT_DBG(("ENGAPIHepHistoryGetHepHistoryInfoList"));
        return status;
    }

    status = GetHistoryList(handle, &list);
    EPGE_DBG(("ENGAPIHepHistoryGetHepHistoryInfoList() <GetHistoryList status =%d>", status));
    if ((OK == status) && (NULL != list))
    {
        status = HEPHISTORYPARSER_GetHistoryList(*list, num_of_elements, history_list);
        EPGE_DBG(("ENGAPIHepHistoryGetHepHistoryInfoList() <HEPHISTORYPARSER_GetHistoryList status =%d>", status));
    }
    EPGE_EXIT_DBG(("ENGAPIHepHistoryGetHepHistoryInfoList()"));
#endif /* FEATURE_XMLDOM_PARSER */

    return status;
}

STATUS HEPHISTORY_HandlePurchaseHistory(_in_ PL_CA_GET_PURCHASE_HISTORY_COMPLETED *payload)
{
    STATUS status = ERROR;
    PURCHASE_HISTORY_PAGE_INFO history_page_info = {0};
    UBYTE *xml_data = NULL;
    PURCHASE_HISTORY_LIST **list = NULL;
    GCA_STATUS gca_status = GCA_ACTION_FAILED;

    EPGE_ENTRY_DBG(("HEPHISTORY_HandlePurchaseHistory()"));
    if (NULL != payload)
    {
        if ((payload->history_status == PURCHASE_SUCCESS)
            && (payload->history_status_reason == REASON_PURCHASE_SUCCESS)
            && (0 < payload->actual_buffer_size))
        {
            xml_data = (UBYTE*) APIMalloc(payload->actual_buffer_size + NULL_TER_LEN);
            if (NULL != xml_data)
            {
                memset(xml_data, 0, payload->actual_buffer_size + NULL_TER_LEN);
                gca_status = APICaGetPurchaseHistoryData(payload->history_handle, xml_data, &(payload->actual_buffer_size));
                EPGE_DBG(("HEPHISTORY_HandlePurchaseHistory() <status of APICaGetPurchaseHistoryData> status = %d", status));
                if (GCA_OK == gca_status)
                {
                    status = GetHistoryList(payload->history_handle, &list);
                    if ((OK == status) && (NULL != list))
                    {
#ifdef FEATURE_XMLDOM_PARSER
                        status = HEPHISTORYPARSER_ProcessXMLData(list, xml_data,
                                payload->actual_buffer_size + NULL_TER_LEN,
                                &history_page_info);
                        EPGE_DBG(("HEPHISTORY_HandlePurchaseHistory() <HEPHISTORYPARSER_ProcessXMLData status = %d>", status));
#else
                        /* xml parser is not enabled. send error message to EPG */
                        EPGE_ERROR_DBG(("HEPHISTORY_HandlePurchaseHistory() <xml parser is not enabled>"));
                        /* cleart the cache */
                        status = ERROR;
#endif /* FEATURE_XMLDOM_PARSER */
                        if (OK != status)
                        {
                            ENGAPIHepHistoryDestroyHistoryResponse(payload->history_handle);
                            EPGE_DBG(("HEPHISTORY_HandlePurchaseHistory() <process xml failed, clear the list>"));
                        }
                    }
                }
                APIFree(xml_data);
                xml_data = NULL;
            }
            else
            {
                EPGE_ERROR_DBG(("HEPHISTORY_HandlePurchaseHistory() <Malloc failed> size = %d",
                    payload->actual_buffer_size + NULL_TER_LEN));
            }
            if (OK != status)
            {
                payload->history_status = PURCHASE_FAILURE;
                payload->history_status_reason = REASON_PURCHASE_FAILURE_UNKNOWN;
            }
        }
        if (f_notify_purchase_history_event_Handler != NULL)
        {
            f_notify_purchase_history_event_Handler(payload->history_handle,
                payload->history_status, payload->history_status_reason,
                history_page_info.num_records, history_page_info.total_records,
                history_page_info.is_first_page, history_page_info.is_last_page);
            EPGE_DBG(("HEPHISTORY_HandlePurchaseHistory() <Notified the History Event to EPG> "));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("HEPHISTORY_HandlePurchaseHistory() payload is NULL"));
    }
    EPGE_EXIT_DBG(("HEPHISTORY_HandlePurchaseHistory()"));
    return status;
}

static STATUS GetFreeHistoryInfoSlot(_out_ PURCHASE_HISTORY_INFO **history)
{
    UBYTE idx = 0;
    STATUS status = ERROR;

    for (idx = 0; idx < HISTORY_LIST_CACHE_SIZE; idx++)
    {
        if (INVALID_HANDLE == f_history_list_cache[idx].handle)
        {
            EPGE_DBG(("GetFreeHistoryInfoSlot() <Found the free History info>"));
            *history = &f_history_list_cache[idx];
            status = OK;
            break;
        }
    }
    EPGE_DBG(("GetFreeHistoryInfoSlot() <status = %d>", status));
    return status;
}

static STATUS GetHistoryList(_in_ ULONG handle, _out_ PURCHASE_HISTORY_LIST ***list)
{
    UBYTE idx = 0;
    STATUS status = ERROR;

    for (idx = 0; idx < HISTORY_LIST_CACHE_SIZE; idx++)
    {
        if (f_history_list_cache[idx].handle == handle)
        {
            EPGE_DBG(("GetHistoryList() <Found the History info for the given handl>"));
            *list = &(f_history_list_cache[idx].list);
            status = OK;
            break;
        }
    }
    EPGE_DBG(("GetHistoryList() <status = %d>", status));
    return status;
}

