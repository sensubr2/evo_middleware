/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Compact Database
*  Task/Module Name    : CDB [MHSI]
*  File Name           : cdbmhsi.c
*  Author              : Sairam G
*  Creation Date       : 04 - 06 - 2010
*
*  Description         : This file contains cakllbacks needed by event serach.
*
******************************************************************************/
/* Standard lib includes */
#include <string.h>
#include <stdlib.h>

/* General includes */
#include "ucos.h"

/* Driver includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apievent.h"
#include "apicdb.h"
#include "apixdbg.h"
#include "api_cmm.h"

#include "system_common.h"
#include "stdbool.h"
#include "apimhsi.h"
#include "apimhsi_search.h"

/* Intramodule includes */
#include "cdbmhsi.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"

CDB_SEARCH_INFO  *headSearchNode;

/*******************************************************************************
 *  Function Name : CDB_EventSearchCallBack
 ******************************************************************************/
 /*!
 *  \brief          This function posts search result to application. This will
 *                  be called by Query Controller on serach complete.
 *
 *  \param[in]      Needs change (Lokesh babu to update)
 *  \param[out]     None
 *
 *  \return         None
 *
 *  \pre          : Application calls Core for searching events based on Genre,
 *                  event etc. Then Core calls Query Controller to get the
 *                  search result. Upon the request QC searches for the events
 *                  and then calls this function on completion.
 *
 *  \post         : Core will post an event to application saying whether search
 *                  is complete or not.
 *
 ******************************************************************************/
MHSI_API_STATUS CDB_EventSearchCallBack(MHSI_API_SEARCH_HANDLE search_handle,
                             MHSI_API_SEARCH_STATUS search_status)
{
    PL_ADVSEARCH_STATUS     adv_search_pl;
    int                     result_count = 0;
    MHSI_API_STATUS  api_status;
#ifdef ENABLE_LOCALSI_PLUGIN
    CDB_SEARCH_PARAMS_EX   *params = NULL;
#endif

    switch (search_status)
    {
        case MHSI_API_SEARCH_STATUS_INITIATED:
            break;

        case MHSI_API_SEARCH_STATUS_COMPLETE:
        case MHSI_API_SEARCH_STATUS_FAILED:
        {
            adv_search_pl.result_count = 0;

            if(search_status == MHSI_API_SEARCH_STATUS_COMPLETE)
            {
                api_status = MHSI_API_GetSearchResultsCount(
                                                    search_handle, &result_count);
                if (MHSI_API_STATUS_OK == api_status)
                {
                    adv_search_pl.result_count  = (USHORT)result_count;
                }
                adv_search_pl.search_handle = (TAG *)search_handle;
                adv_search_pl.status = OK;
            }
            else
            {
                adv_search_pl.status = NOT_OK;
            }
#ifdef  ENABLE_LOCALSI_PLUGIN
            api_status = CDB_FindSearchNode(search_handle, &params);
            if(api_status == MHSI_API_STATUS_OK)
            {
                if(params->search_callback)
                {
                    params->search_callback(adv_search_pl.search_handle,
                        (CDB_SEARCH_STATUS)CDB_SEARCH_STATUS_COMPLETED,
                        (USHORT)adv_search_pl.result_count, 
                        (void *)params->user_ctx);
                }
                CDB_DeleteSearchNode(search_handle);
            }
#else

            OSQEasyPost(&adv_search_pl,
                         sizeof(PL_ADVSEARCH_STATUS),
                         APP_EV_QUEUE,
                         APP_TASK,
                         APP_TASK,
                         EV_CDB_SEARCH_COMPLETE);
#endif
        }
        break;

    case MHSI_API_SEARCH_STATUS_STOPPED:
    /* Nothing to do as of now */
        break;
    default:
        EIT_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CDB_EventSearchCallBack",
                "Invalid callback from MHSI"));
        break;
    }

    return (MHSI_API_STATUS_OK);
}

MHSI_API_STATUS CDB_AppendSearchNode(MHSI_API_SEARCH_HANDLE search_handle,CDB_SEARCH_PARAMS_EX *params)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_OK;
    CDB_SEARCH_INFO  *currentNode = NULL;
    CDB_SEARCH_INFO  *searchNode = NULL;

    searchNode = (CDB_SEARCH_INFO *)APIMalloc(sizeof(CDB_SEARCH_INFO));
    if(searchNode)
    {
        searchNode->search_handle = search_handle;
        searchNode->params = (CDB_SEARCH_PARAMS_EX *)APIMalloc(sizeof(CDB_SEARCH_PARAMS_EX));
        memcpy(searchNode->params,params,sizeof(CDB_SEARCH_PARAMS_EX));
        searchNode->next = NULL;
        if(headSearchNode == NULL)
        {
            headSearchNode = searchNode;
        }
        else
        {
            currentNode = headSearchNode;
            while(currentNode->next != NULL)
            {
                currentNode = currentNode->next;
            }
            currentNode->next = searchNode;
        }
    }
    else
    {
        status = MHSI_API_STATUS_NOT_OK;
    }

    return status;
}

MHSI_API_STATUS CDB_FindSearchNode(MHSI_API_SEARCH_HANDLE search_handle,CDB_SEARCH_PARAMS_EX **params)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    CDB_SEARCH_INFO  *currentNode = headSearchNode;

    while(currentNode != NULL)
    {
        if(currentNode->search_handle == search_handle)
        {
            *params = currentNode->params;
            status = MHSI_API_STATUS_OK;
            break;
        }
        else
        {
            currentNode = currentNode->next;
        }
    }

    return status;
}

MHSI_API_STATUS CDB_DeleteSearchNode(MHSI_API_SEARCH_HANDLE search_handle)
{
    MHSI_API_STATUS status = MHSI_API_STATUS_NOT_OK;
    CDB_SEARCH_INFO  *currentNode = headSearchNode;
    CDB_SEARCH_INFO  *prevNode = NULL;

    while(currentNode != NULL)
    {
        if(currentNode->search_handle == search_handle)
        {
            if(prevNode != NULL)
            {
                prevNode->next = currentNode->next;
            }
            else
            {
                headSearchNode = headSearchNode->next;
            }
            APIFree(currentNode->params);
            currentNode->params = NULL;
            APIFree(currentNode);
            currentNode = NULL;
            status = MHSI_API_STATUS_OK;
            break;
        }
        else
        {
            prevNode = currentNode;
            currentNode = currentNode->next;
        }
    }

    return status;
}

