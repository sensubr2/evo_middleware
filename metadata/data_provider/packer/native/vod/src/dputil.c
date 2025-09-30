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
*  File Name           :  dp_util.c                                           *
*  Author              :  Sunil Kumar R                                       *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Utility interfaces used across all search types     *
*                      :                                                      *
*                                                                             *
******************************************************************************/

/* Std includes */
#include "type.h"

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apicontext.h"
#include "apiprov.h"
#include "apiinit.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "locator.h"
#include "gsa_types.h"
#include "gsa_api.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifdef FEATURE_MEDIA_EXTENDER
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"
#endif /* #ifdef FEATURE_MEDIA_EXTENDER */

/* AppEngine specific headers */
#include "appbase.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "appevent.h"
#include "transportstream.h"
#include "istorage.h"
#include "purchase.h"
#include "xtvsim.h"
#include "globalsearch.h"
#include "gsutil.h"
#include "applog.h"
#include "cmc_util.h"
#include "parental.h"
#include "videoguard.h"
#include "dputil.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"

/* MDM Specific includes. */
#include "apimdm.h"

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_GLOBALSEARCH_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/********** Extern Global Variable Declarations *************/
extern SYSTEMUTIL_CTX_Context   g_dp_sysutil_context;

/*************************STATIC FUNCTION DECLARATIONS***************************************/
static SYSTEM_STATUS FreeSystemString(SYSTEMSTRING_Handle handle);

/*************************************DP External Functions Definitions**************************************/

SYSTEMUTIL_DLIST_ListNode_t DPUtil_GetNextListNode(_in_ SYSTEMUTIL_DLIST_List_t list,
    _in_ SYSTEMUTIL_DLIST_ListNode_t ref_node)
{
    SYSTEMUTIL_DLIST_ListNode_t temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;

    EPGE_ENTRY_DBG(("DPUtil_GetNextListNode"));

    if (list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        return temp_node;
    }

    if (ref_node == SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
    {
        /* Get the first node*/
        temp_node = SYSTEMUTIL_DLIST_First(list);
    }
    else
    {
        temp_node = SYSTEMUTIL_DLIST_Next(list, ref_node);
    }

    EPGE_EXIT_DBG(("DPUtil_GetNextListNode"));

    return temp_node;
}

GS_STATUS DPUtil_DestroySearchResultList(_in_ GSA_RESULT_SYSTEM_DLIST *result_list,
    _in_ ULONG *num_of_results)
{
    SYSTEMUTIL_DLIST_ListNode_t temp_node = SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE;
    USHORT count = 0;
    void *result_elem = NULL;
    GS_STATUS status = GS_STATUS_NOT_OK;

    if ((result_list == NULL) || (num_of_results == NULL) ||
        (*result_list == SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE))
    {
        EPGE_ERROR_DBG(("DPUtil_DestroySearchResultList: GS_STATUS_INVALID_PARAM"));
        return GS_STATUS_INVALID_PARAM;
    }

    EPGE_DBG(("DPUtil_DestroySearchResultList: num_result_elems: [%d] result_list: [%x]",
        *num_of_results, *result_list));

    if (*result_list != SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE)
    {
        for (count = 0; count < *num_of_results; count++)
        {
            temp_node = DPUtil_GetNextListNode((SYSTEMUTIL_DLIST_List_t)*result_list, temp_node);

            if (temp_node != SYSTEMUTIL_DLIST_NODE_ILLEGAL_VALUE)
            {
                result_elem = SYSTEMUTIL_DLIST_NodeGet(temp_node);
                status = DPUtil_DestroyResultElement(result_elem);
                g_dp_sysutil_context->freeFn((void*)result_elem);
            }
            else
            {
                EPGE_DBG(("DPUtil_DestroySearchResultList: GSUTIL_GetNextListNode() returned NULL."));
                break;
            }
        }

        SYSTEMUTIL_DLIST_DestroyNodes((SYSTEMUTIL_DLIST_List_t)*result_list);
        SYSTEMUTIL_DLIST_Destroy((SYSTEMUTIL_DLIST_List_t)*result_list);

        *num_of_results = 0;
        *result_list = SYSTEMUTIL_DLIST_LIST_ILLEGAL_VALUE;
    }
    return status;
}


#ifdef ENABLE_EMD_SUPPORT
GS_STATUS DPUtil_DestroyResultElement (_in_ DP_SEARCH_RESULT_ELEM *result)
#else
GS_STATUS DPUtil_DestroyResultElement (_in_ SEARCH_RESULT_ELEM *result)
#endif
{
    SYSTEM_STATUS sys_status = 0U;
    GS_STATUS status = GS_STATUS_NOT_OK;
    EPGE_ENTRY_DBG(("DPUtil_DestroyResultElement"));

    switch(result->result_source_type)
    {
        /* Inside each case destroy anything that is particular to that result element */
        case CONTENT_SOURCE_TYPE_VOD_ASSET:
        {
            EPGE_DBG(("Deleting GSA_RESULT_ELEM_TYPE_VOD_ASSET"));
            sys_status = FreeSystemString(result->result_elem.on_demand_result_info.title);
            sys_status = FreeSystemString(result->result_elem.on_demand_result_info.thumbnail_url);
#ifndef ENABLE_EMD_SUPPORT			
            sys_status = FreeSystemString(result->result_elem.on_demand_result_info.currency_symbol);
#endif
            status = GS_STATUS_OK;
            break;
        }
        case CONTENT_SOURCE_TYPE_GROUP_ASSET:
        {
            EPGE_DBG(("Deleting GSA_RESULT_ELEM_TYPE_GROUP_CONTENT"));
            sys_status = FreeSystemString(result->result_elem.group_content_result_info.title);
            sys_status = FreeSystemString(result->result_elem.group_content_result_info.thumbnail_url);
#ifndef ENABLE_EMD_SUPPORT			
            sys_status = FreeSystemString(result->result_elem.group_content_result_info.currency_symbol);
#endif
            status = GS_STATUS_OK;
            break;
        }
        default:
            EPGE_DBG(("DPUtil_DestroyResultElement: Default case."));
            break;
    }
    return status;
}

BOOLEAN DPUtil_IsSameStringIgnoringCase(char *str1, char *str2)
{
    USHORT idx = 0;
    USHORT length1 = 0;
    USHORT length2 = 0;
    BOOLEAN is_equal = FALSE;

    if ((NULL != str1) && (NULL != str2))
    {
        length1 = strlen(str1);
        length2 = strlen(str2);

        EPGE_DBG(("DPUtil_IsSameStringIgnoringCase: str1[%s] str2[%s] length1[%d] length2[%d]\n",
            str1 str2, length1, length2));

        if ((length1 == length2) && (length1 > 0))
        {
            is_equal = TRUE;

            for(idx = 0; idx < length1; idx++)
            {
                if(toupper(str1[idx]) != toupper(str2[idx]))
                {
                    is_equal = FALSE;
                    break;
                }
            }
        }
    }

    EPGE_DBG(("DPUtil_IsSameStringIgnoringCase: is_equal[%d]", is_equal));
    return is_equal;
}

/*************************************Static Functions Definitions**************************************/

static SYSTEM_STATUS FreeSystemString(SYSTEMSTRING_Handle handle)
{
    SYSTEM_STATUS sys_status = 0U;
    GS_STATUS status = GS_STATUS_OK;

    if(SYSTEMSTRING_NULL_HANDLE != handle)
    {
        sys_status = SYSTEMSTRING_Destroy((SYSTEMSTRING_Handle)handle);
        if(SYSTEMSTRING_STATUS_OK != sys_status)
        {
            EPGE_ERROR_DBG(("SYSTEMSTRING_Destroyfailed for string:%d",sys_status));
        }
        else
        {
            handle = SYSTEMSTRING_NULL_HANDLE;
            status = GSA_STATUS_OK;
        }
    }
    EPGE_DBG(("FreeSystemString: sys_status[0x%x]",sys_status));
    return sys_status;
}

