/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  mhc_sdlm_client
*  Task/Module Name    :  Application Info
*  File Name           :  sdlm_appinfo.c
*  Author              :  Keerthana Rupanagudi
*  Originated          :  24/10/2016
*
*  Description         :  Application Info
*
******************************************************************************/

/* Ansi Includes */
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* API Includes */
#include "type.h"
#include "apitype.h"
#include "string.h"
#include "apimhc.h"
#include "api_cmm.h"

/* CMCF Inc */
#include "ctype.h"
#include "apigui.h"
#include "memman.h"
#include "memman_api.h"
#include "system_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemconfig.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "diag_log.h"
#include "systemstring.h"
#include "system_common.h"
#include "diag_log.h"
#include "systemalarm.h"
#include "systemutil_xml.h"

/* Intermodule Includes */
#include "sdlm_internal.h"
#include "sdlm_cc_internal.h"
#include "sdlm_cfg.h"
#include "sdlm_mhch_if.h"
#include "sdlm_mhch_int.h"
#include "sdlm_appinfo.h"
#include "sdlm_parsepait.h"

/* Intramodule Includes */
#include "sdlm_memman.h"
#include "sdlm_log.h"
#include "sdlm_module_handler.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"

/* @brief to describe the maximum length of the application name */
#define MAX_APPNAME_LEN 255
#define MAX_DOWNLOADTYPE_LEN 32

/*Function used to allocate memory and copy the application information strings*/
void SDLM_CloneString(char** dst,char* src)
{
    SDLM_DECLARE_FUNCTION("SDLM_CloneString");
    if ( src == NULL )
    {
        *dst = NULL;
        SDLM_LOG_ERROR(("Source string is empty"));
        return;
    }

    *dst = SDLM_MallocCallback(strlen(src) + 1);

    if ( !(*dst) )
    {
       SDLM_LOG_ERROR(("Failed to allocate memory for destination string"));
       return;
    }

    strcpy(*dst,src);
}

/*elemets are added to the application list */
LIST_STATUS SDLM_AppInfoList_AddElement(APP_INFO_LIST* list,APPLICATION_INFO* appInfo)
{
    APP_INFO_NODE* node;
    APP_INFO_NODE* newnode;

    SDLM_DECLARE_FUNCTION("SDLM_AppInfoList_AddElement");

    if ( appInfo == NULL )
    {
        SDLM_LOG_ERROR(("Empty appinfo, cannot add element to list"));
        return LIST_STATUS_ERROR;
    }

    if ( !list )
    {
        SDLM_LOG_ERROR(("Empty List, cannot add element to list"));
        return LIST_STATUS_ERROR;
    }

    node = list->head;
    newnode = SDLM_MallocCallback(sizeof(APP_INFO_NODE));

    if ( !newnode )
    {
        SDLM_LOG_ERROR(("Failed to allocate memory for newnode"));
        return LIST_STATUS_ERROR;
    }

    newnode->appInfo = appInfo;

    if ( list->head == NULL ) /* Empty List */
    {
        newnode->next = NULL;
        newnode->prev = NULL;
        list->head = newnode;
        list->tail = newnode;
        list->current = newnode;
        list->listSize++;
        return LIST_STATUS_OK;
    }

    while ( node )
    {
        if (appInfo->providerID > node->appInfo->providerID)
        {
            node = node->next;
        }
        else if (appInfo->providerID == node->appInfo->providerID)
        {
            if (appInfo->appID > node->appInfo->appID)
            {
                node = node->next;
            }
            else
            {
                break;
            }
        }
        else
        {
            break;
        }
    }

    if (node == list->head)          /* Insert at top */
    {
        newnode->prev = NULL;
        newnode->next = list->head;
        list->head->prev = newnode;
        list->head = newnode;
    }
    else if (node == NULL)               /* Insert at end */
    {
        newnode->next = NULL;
        newnode->prev = list->tail;
        list->tail->next = newnode;
        list->tail = newnode;
    }
    else                                /* Insert in middle */
    {
        newnode->next = node;
        newnode->prev = node->prev;
        node->prev->next = newnode;
        node->prev = newnode;
    }

    list->listSize ++;
    return LIST_STATUS_OK;
}

/*Delete current element from the application list */
LIST_STATUS SDLM_AppInfoList_DeleteCurrentElement(APP_INFO_LIST* list)
{
    APP_INFO_NODE* node = NULL;
    SDLM_DECLARE_FUNCTION("SDLM_AppInfoList_DeleteCurrentElement");

    if(!list || !list->head || !list->current)
    {
        SDLM_LOG_ERROR(("Empty appinfo, cannot delete element from list"));
        return LIST_STATUS_ERROR;
    }

    if(list->current == list->head)
    {
        list->head = list->head->next;
        if(list->head != NULL)
        {
            list->head->prev = NULL;
        }
        SDLM_AppInfo_Destroy(list->current->appInfo);
        SDLM_FreeCallback(list->current);
        list->current = list->head;
    }
    else if(list->current == list->tail)
    {
        list->tail = list->tail->prev;
        list->tail->next = NULL;
        SDLM_AppInfo_Destroy(list->current->appInfo);
        SDLM_FreeCallback(list->current);
        list->current = list->tail;
    }
    else
    {
        node = list->current->next;
        list->current->prev->next = list->current->next;
        list->current->next->prev = list->current->prev;
        SDLM_AppInfo_Destroy(list->current->appInfo);
        SDLM_FreeCallback(list->current);
        list->current = node;
    }
    list->listSize--;

    return LIST_STATUS_OK;
}

LIST_STATUS SDLM_AppInfoList_Destroy(APP_INFO_LIST** list)
{
    APP_INFO_NODE *node;
    APP_INFO_NODE *nextNode;

    SDLM_DECLARE_FUNCTION("SDLM_AppInfoList_Destroy");

    if ( !*list )
    {
        SDLM_LOG_ERROR(("List is empty"));
        return LIST_STATUS_EMPTY;
    }
    node = (*list)->head;

    while ( node )
    {
        SDLM_AppInfo_Destroy(node->appInfo);
        nextNode = node->next;
        SDLM_FreeCallback(node);
        node = nextNode;
    }

    SDLM_FreeCallback(*list);
    *list = NULL;

    return LIST_STATUS_OK;
}

/*This funtion is used to destroy the application information*/
STATUS SDLM_AppInfo_Destroy(APPLICATION_INFO* appInfo)
{
    ULONG             var;

    SDLM_DECLARE_FUNCTION("SDLM_AppInfo_Destroy");
    SDLM_LOG_APP(("Destroying AppInfo = %p", appInfo));

    if ( appInfo == NULL )
    {
        SDLM_LOG_ERROR(("NULL appInfo param"));
        return ERROR;
    }

    SDLM_FreeCallback(appInfo->appID);
    SDLM_FreeCallback(appInfo->version);
    SDLM_FreeCallback(appInfo->softwareType);
    SDLM_FreeCallback(appInfo->genre);
    SDLM_FreeCallback(appInfo->downloadType);

    for ( var = 0; var < appInfo->editorialData.numNameInfos; var++ )
    {
        SDLM_FreeCallback(appInfo->editorialData.names->name);
        SDLM_FreeCallback(appInfo->editorialData.names->langCode);
    }

    for ( var = 0; var < appInfo->editorialData.numDescInfos; var++ )
    {
        SDLM_FreeCallback(appInfo->editorialData.descriptions->desc);
        SDLM_FreeCallback(appInfo->editorialData.descriptions->langCode);
    }

    for ( var = 0; var < appInfo->editorialData.numIconInfos; var++ )
    {
        SDLM_FreeCallback(appInfo->editorialData.IconInfos->location);
    }

    SDLM_FreeCallback(appInfo->editorialData.names);
    SDLM_FreeCallback(appInfo->editorialData.descriptions);
    SDLM_FreeCallback(appInfo->editorialData.IconInfos);

    SDLM_FreeCallback(appInfo->dependsData.platformVariant);
    SDLM_FreeCallback(appInfo->dependsData.apiVersion);
    SDLM_FreeCallback(appInfo->dependsData.platformVersion);

    SDLM_FreeCallback(appInfo->signallingData.transportData.URI);
    SDLM_FreeCallback(appInfo->signallingData.transportData.startObject);
    SDLM_FreeCallback(appInfo->signallingData.transportData.rootDir);
    SDLM_FreeCallback(appInfo->storageData.expiryDate);
    SDLM_FreeCallback(appInfo);

    return OK;
}

/*memory is allocated to create an application list*/
LIST_STATUS SDLM_AppInfoList_Create(APP_INFO_LIST** list)
{
    APP_INFO_LIST* applist;

    SDLM_DECLARE_FUNCTION("SDLM_AppInfoList_Create");

    applist = SDLM_MallocCallback(sizeof(APP_INFO_LIST));

    if ( applist == NULL )
    {
        SDLM_LOG_ERROR(("Failed to allocate memory for list"));
        *list = NULL;
        return LIST_STATUS_NULL;
    }

    applist->head = NULL;
    applist->tail = NULL;
    applist->current = NULL;
    applist->listSize = 0;

    *list = applist;

    return LIST_STATUS_OK;
}


LIST_STATUS SDLM_SortAppInfoList_CriticalFirst(APP_INFO_LIST** list)
{
    APP_INFO_NODE* node,*newnode=NULL;
    SDLM_DECLARE_FUNCTION("SDLM_SortAppInfoList_CriticalFirst");
    int str_operation_ret_status = EOK;
    if (!(*list) || !(*list)->head || !(*list)->current)
    {
        SDLM_LOG_ERROR(("Empty list"));
        return LIST_STATUS_ERROR;
    }
    node = (*list)->head;
    while (node)
    {
        if (ERR_IS_OK(strcmp_s((const UBYTE*)node->appInfo->downloadType, MAX_DOWNLOADTYPE_LEN, (const UBYTE*)"immediate", &str_operation_ret_status)) && (!str_operation_ret_status))
        {
            if ( node == (*list)->head )
                goto traverse;
            if ( node->next != NULL )
            {
                newnode = node->next;
                (*list)->head->prev = node;
                node->prev->next = node->next;
                node->next->prev = node->prev;

                node->next = (*list)->head;
                (*list)->head = node;
                node = newnode->prev;
            }
            else
            {
                (*list)->head->prev = node;
                node->prev->next = NULL;
                node->next = (*list)->head;
                (*list)->head = node;
            }
        }
        traverse:
        node = node->next;
    }
    return LIST_STATUS_OK;
}
