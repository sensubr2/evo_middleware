/******************************************************************************
*           Copyright (c) 2013       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  Unified Resource conflict manager                   *
*  Task/Module Name    :  Resource Conflict Manager                           *
*  File Name           :  appurcm.c                                           *
*  Author              :  ChinnuSamy                                          *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  This module provides unified interfaces for conflict*
*                         management                                          *
*                      :                                                      *
*******************************************************************************/
#include "stdio.h"
#include "string.h"
#include "type.h"
#include "xtvtypes.h"

#include "tv_core.h"
#include "device.h"

#include "apitype.h"
#include "api_cmm.h"
#include "apiinit.h"
#include "apisvm.h"
#include "locator.h"

#include "urcm.h"

#include "appevent.h"
#include "states.h"
#include "appbase.h"
#include "appcacheutil.h"
#include "appurcm.h"

#include "appenglog.h"              /* For logging */

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_APPURCM_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

static APP_CACHEUTIL_NODE *f_response_list_head = NULL;

static APPURCMConflictCb f_notifyRunTimeConflict = NULL;

static APPURCMActionResponseCb f_notifyURCMActionResponses = NULL;

static APPURCM_CONFLICT_EVENT_PL *f_runtime_conflict_event = NULL;

static URCM_RESOLVER_ID f_resolver_id = URCM_ILLEGAL_RESOLVER_ID;

static STATUS MapURCMStatus(URCM_STATUS urcm_status);

static void HandleAsyncResponsePayload(
    APP_ASYNC_RESPONSE_PL *async_respomse);

static void HandleConflictResolveResponsePayload(
    APPURCM_RESOLVE_RESPONSE_PL *resolve_response);

static void FreeResponsePayloadByActionType(
    APPURCM_ACTION_RESPONSE_PL *response_payload);

static URCM_STATUS URCMToAppEngineConflictCallback(
    URCM_CONFLICT_INITIATOR *initiator, ULONG conflict_mask,
    URCM_CONFLICT_NOTIFICATION conflict_notification);

static URCM_STATUS CheckConflictCallback(URCM_RESPONSE *response,
    URCM_TARGET_CONFLICT_STATUS *targets, USHORT no_of_targets);

static void FreeConflictCheckResponseCache(
    URCM_TARGET_CONFLICT_STATUS *payload, USHORT no_of_targets);

static URCM_STATUS GetConflictItemsCallback(URCM_RESPONSE *response,
    URCM_CONFLICTED_ITEM *conflict_items, USHORT no_of_items);

static ENG_URCM_STATUS AllocateCacheForConflictItems(
    URCM_CONFLICTED_ITEM **temp_conflict_items, URCM_CONFLICTED_ITEM *conflict_items,
    USHORT no_of_items);

static void FreeConflictItemsResponseCache(
    URCM_CONFLICTED_ITEM *app_conflict_items, USHORT no_of_items);

static ENG_URCM_STATUS AllocateCacheAndCopyURCMTarget(
    URCM_TARGET **temp_target, URCM_TARGET *target_data);

static void FreeURCMTargetInfoCache (URCM_TARGET *target);

static URCM_STATUS GetConflictSetsCallback(URCM_RESPONSE *response,
    URCM_CONFLICTED_SET *conflict_sets, USHORT no_of_sets);

static void FreeGetConflictSetsResponseCache(
    URCM_CONFLICTED_SET *payload_sets, USHORT no_of_sets);

static URCM_STATUS ResolveConflictCallback(URCM_RESPONSE *response,
    URCM_CONFLICT_STATUS conflict_status);

static void NotifySystemConflictEvents(
    APPURCM_CONFLICT_EVENT_PL *pl_conflict_event);

static ENG_URCM_STATUS GetConflictInitiatorParamTypes(
    URCM_CONFLICT_INITIATOR *conflict_initiator, ULONG conflict_type_mask,
    USHORT *param_types_array, USHORT *no_of_params);

static ENG_URCM_STATUS GetEngineStatusFromURCMStatus(
    URCM_STATUS urcm_status);

static void PrintConflictInitiatorInfo(URCM_CONFLICT_INITIATOR *initiator);

static URCM_STATUS ConflictItemsCallback(URCM_RESPONSE *urcm_response,
    URCM_CONFLICTED_ITEM *urcm_conflict_items, USHORT no_of_items);
/*============================================================================*/
/*                                                                            */
/*============================================================================*/
STATUS APPURCM_Init(void)
{
    URCM_STATUS status = URCM_STATUS_OK;
    status = URCM_Init();

    EPGE_DBG(("APPURCM_Init : URCM_Init returned status[%d]", status));
    if (((URCM_STATUS_OK == status) || (URCM_STATUS_ALREADY_INITIALIZED == status))
        && (URCM_ILLEGAL_RESOLVER_ID == f_resolver_id))
    {
        status = URCM_RegisterImmConflictListener(&f_resolver_id, URCM_CONFLICT_MASK_END,
            URCMToAppEngineConflictCallback);

        EPGE_DBG(("APPURCM_Init : URCM_RegisterImmConflictListener returned status[%d]"
            "f_resolver_id[%d]", status, f_resolver_id));
    }

    if (URCM_STATUS_OK != status)
    {
        EPGE_ERROR_DBG(("APPURCM_Init : Failed with status[%d]", status));
    }
    return MapURCMStatus(status);
}

/*This is to get all the run time conflicts*/
void ENGAPIURCMRegisterImmediateConflictListerner(
    _in_ APPURCMConflictCb callback)
{
    EPGE_ENTRY_DBG((" ENGAPIURCMRegisterImmediateConflictListerner "));
    EPGE_DBG((" ENGAPIURCMRegisterImmediateConflictListerner : callback[%lu]",
        callback));

    f_notifyRunTimeConflict = callback;
    EPGE_EXIT_DBG((" ENGAPIURCMRegisterImmediateConflictListerner "));
}

/*Since all the conflict action are async, This is to get the response of conflict
 * action done by application.
 */
void ENGAPIURCMRegisterActionResponseListerner(
    _in_ APPURCMActionResponseCb callback)
{
    EPGE_ENTRY_DBG((" ENGAPIURCMRegisterActionResponseListerner "));
    EPGE_DBG((" ENGAPIURCMRegisterActionResponseListerner : callback[%lu]",
        callback));
    f_notifyURCMActionResponses = callback;
    EPGE_EXIT_DBG((" ENGAPIURCMRegisterActionResponseListerner "));
}

ENG_URCM_STATUS ENGAPIURCMCheckConflict(
    _in_ URCM_CONFLICT_INITIATOR *initiator, _out_ ULONG *user_tag)
{
    URCM_STATUS status = URCM_STATUS_ERROR;

    if ((NULL == initiator) || (NULL == user_tag))
    {
        EPGE_ERROR_DBG(("ENGAPIURCMCheckConflict Invalid Params"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    EPGE_ENTRY_DBG((" ENGAPIURCMCheckConflict "));

    PrintConflictInitiatorInfo(initiator);
    EPGE_DBG((" ENGAPIURCMCheckConflict :user_tag[%ld] request_type[%d] ",
        *user_tag, initiator->request_type));

    *user_tag = CACHEUTIL_GenerateUserTag();

    if (INVALID_USER_TAG != *user_tag)
        {
        /* Request Node added in appeninge's urcm cache list with the user_tag,
         * once response received the payload cache pointer will be attached in this node
         *
         * Note: As URCM can have the task priority higher than 'apptask', URCM may complete
         * the request(for local conflicts) and response back through callback before
         * 'apptask' gets back chance to execute.
         *
         * So the async request Node added in the cache linked list before making URCM
         * request then the existence of node will be pre-checked in 'response callback'
         * irrespective of request made for which target type(Local/Home Network/PPS)
         * before notifying to application.
         */
        if(OK != CACHEUTIL_AddNodeInList(&f_response_list_head, *user_tag))
        {
            EPGE_ERROR_DBG((" ENGAPIURCMCheckConflict : Adding request node failed!!"));
                status = URCM_STATUS_REQUEST_FULL;
        }
        else if (URCM_STATUS_OK != (status = URCM_CheckConflict(initiator,
                                        CheckConflictCallback, (void *)*user_tag)))
        {
            /* If URCM Request failed then 'request node' in appengine's cache list
             * has to be removed
             */
            CACHEUTIL_RemoveNodeFromList(&f_response_list_head, *user_tag);
            EPGE_ERROR_DBG((" ENGAPIURCMCheckConflict : URCM_CheckConflict returned "
                "with status[%d]", status));
        }
    }
    EPGE_DBG((" ENGAPIURCMCheckConflict : status[%d] user_tag[%ld]",
        status, *user_tag));

    EPGE_EXIT_DBG((" ENGAPIURCMCheckConflict "));
    return GetEngineStatusFromURCMStatus(status);
}

ENG_URCM_STATUS ENGAPIURCMRetrieveConflictCheckStatus(
    _out_ URCM_TARGET_CONFLICT_STATUS **urcm_conf_status, _in_ ULONG user_tag,
    _out_ USHORT *no_Of_items)
{
    APPURCM_ACTION_RESPONSE_PL *response_payload = NULL;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    if ((NULL == urcm_conf_status) || (NULL == no_Of_items)|| (INVALID_USER_TAG == user_tag))
    {
        EPGE_ERROR_DBG(("ENGAPIURCMRetrieveConflictCheckStatus Invalid Params fun return"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    EPGE_ENTRY_DBG((" ENGAPIURCMRetrieveConflictCheckStatus "));

    EPGE_DBG((" ENGAPIURCMRetrieveConflictStatus : user_tag[%ld]", user_tag));
    if (OK != CACHEUTIL_GetPayloadHandle(f_response_list_head, user_tag,
        (void **)&response_payload))
    {
        EPGE_ERROR_DBG((" ENGAPIURCMRetrieveConflictCheckStatus : CACHEUTIL_GetPayloadHandle "
            "failed!!!!"));
    }
    else if (NULL != response_payload)
    {
        *urcm_conf_status = response_payload->urcm_response.status_on_targets;
        *no_Of_items = response_payload->no_of_response_items;
        status = ENG_URCM_STATUS_OK;
    }

    EPGE_DBG((" ENGAPIURCMRetrieveConflictCheckStatus : status[%d] *no_Of_items[%d]",
        status, *no_Of_items));

    EPGE_EXIT_DBG((" ENGAPIURCMRetrieveConflictCheckStatus "));
    return status;
}

ENG_URCM_STATUS ENGAPIURCMResolveConflict(
    _in_ URCM_CONFLICT_INITIATOR *initiator, _in_ URCM_CONFLICTED_SET *sel_conflict_set,
    _in_ ULONG conflict_type, _out_ ULONG *user_tag, _in_ BOOLEAN is_commit)
{
    URCM_STATUS status = URCM_STATUS_ERROR;

    if ((NULL == initiator) || (NULL == user_tag) || (NULL == sel_conflict_set))
    {
        EPGE_ERROR_DBG(("ENGAPIURCMResolveConflict Invalid Params"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    EPGE_ENTRY_DBG((" ENGAPIURCMResolveConflict "));
    PrintConflictInitiatorInfo(initiator);
    EPGE_DBG((" ENGAPIURCMResolveConflict : conflict_mask[0x%lx] is_commit[%u] ",
        conflict_type, is_commit));

    *user_tag = CACHEUTIL_GenerateUserTag();
    if (INVALID_USER_TAG != *user_tag)
    {
        /* Request Node added in appeninge's urcm cache list with the user_tag,
         * once response received the payload cache pointer will be attached in this node
         *
         * Note: As URCM can have the task priority higher than 'apptask', URCM may complete
         * the request(for local conflicts) and response back through callback before
         * 'apptask' gets back chance to execute.
         *
         * So the async request Node added in the cache linked list before making URCM
         * request then the existence of node will be pre-checked in 'response callback'
         * irrespective of request made for which target type(Local/Home Network/PPS)
         * before notifying to application.
         */
        if (OK != CACHEUTIL_AddNodeInList(&f_response_list_head, *user_tag))
        {
            EPGE_ERROR_DBG((" ENGAPIURCMResolveConflict : Adding request Node failed!!!"));
                status = URCM_STATUS_REQUEST_FULL;
        }
        else if (URCM_STATUS_OK != (status = URCM_ResolveConflict(initiator, conflict_type,
            sel_conflict_set, is_commit, ResolveConflictCallback, (void *)*user_tag)))
        {
            /* If URCM Request failed then 'request node' in appengine's cache list
             * has to be removed
             */
            CACHEUTIL_RemoveNodeFromList(&f_response_list_head, *user_tag);
            EPGE_ERROR_DBG((" ENGAPIURCMResolveConflict : URCM_ResolveConflict "
                "returned with status[%d] ", status));
        }
    }

    EPGE_DBG((" ENGAPIURCMResolveConflict: status[%d] user_tag[%ld]", status, *user_tag));
    EPGE_EXIT_DBG((" ENGAPIURCMResolveConflict "));
    return GetEngineStatusFromURCMStatus(status);
}

ENG_URCM_STATUS ENGAPIURCMGetConflictItemsList(
    _in_ URCM_CONFLICT_INITIATOR *initiator, _in_ ULONG conflict_mask,
    _out_ ULONG *user_tag)
{
    URCM_STATUS status = URCM_STATUS_ERROR;

    if ((NULL == initiator) || (NULL == user_tag))
    {
        EPGE_ERROR_DBG(("ENGAPIURCMGetConflictItemsList Invalid Params"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    EPGE_ENTRY_DBG((" ENGAPIURCMGetConflictItemsList "));

    PrintConflictInitiatorInfo(initiator);

    *user_tag = CACHEUTIL_GenerateUserTag ();

    if (INVALID_USER_TAG != *user_tag)
    {
        /* Request Node added in appeninge's urcm cache list with the user_tag,
         * once response received the payload cache pointer will be attached in this node
         *
         * Note: As URCM can have the task priority higher than 'apptask', URCM may complete
         * the request(for local conflicts) and response back through callback before
         * 'apptask' gets back chance to execute.
         *
         * So the async request Node added in the cache linked list before making URCM
         * request then the existence of node will be pre-checked in 'response callback'
         * irrespective of request made for which target type(Local/Home Network/PPS)
         * before notifying to application.
         */
        if (OK != CACHEUTIL_AddNodeInList(&f_response_list_head, *user_tag))
        {
            EPGE_ERROR_DBG((" ENGAPIURCMGetConflictItemsList : "
                    "Adding request Node failed!!!"));
                status = URCM_STATUS_REQUEST_FULL;
        }
        else if (URCM_STATUS_OK != (status = URCM_GetConflictItems(initiator,
                    conflict_mask, GetConflictItemsCallback, (void *)*user_tag)))
        {
            /* If URCM Request failed then 'request node' in appengine's cache list
             * has to be removed
             */
            CACHEUTIL_RemoveNodeFromList(&f_response_list_head, *user_tag);
            EPGE_ERROR_DBG(("ENGAPIURCMGetConflictItemsList : URCM_GetConflictItems "
                "returned with status[%d]", status));
        }
    }

    EPGE_DBG(("ENGAPIURCMGetConflictItemsList returned with status[%d] user_tag[%ld] "
        "conflict_mask[%ld]", status, *user_tag, conflict_mask));

    EPGE_EXIT_DBG((" ENGAPIURCMGetConflictItemsList "));
    return GetEngineStatusFromURCMStatus(status);
}

ENG_URCM_STATUS ENGAPIURCMGetConflictListFromCache(
    _out_ URCM_CONFLICTED_ITEM **conflict_items, _in_ ULONG user_tag,
    _in_ USHORT set_index, _out_ USHORT *no_of_items)
{
    APPURCM_ACTION_RESPONSE_PL *response_payload = NULL;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    if ((NULL == conflict_items) || (NULL == no_of_items)|| (INVALID_USER_TAG == user_tag))
    {
        EPGE_ERROR_DBG(("ENGAPIURCMGetConflictListFromCache Invalid Params"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    EPGE_ENTRY_DBG((" ENGAPIURCMGetConflictListFromCache "));

    if (OK != CACHEUTIL_GetPayloadHandle(f_response_list_head, user_tag,
                (void **)&response_payload))
    {
        EPGE_ERROR_DBG(("ENGAPIURCMGetConflictListFromCache : "
            "CACHEUTIL_GetPayloadHandle failed"));
    }
    else if (NULL != response_payload)
    {
        if (APPURCM_ACTION_GET_RESOLUTION_SET == response_payload->action_type)
        {
            *conflict_items =
                response_payload->urcm_response.conflict_sets[set_index].conflict_items;
            *no_of_items = response_payload->urcm_response.conflict_sets[set_index].no_of_items;
        }
        else
        {
            *conflict_items = response_payload->urcm_response.conflict_items;
            *no_of_items = response_payload->no_of_response_items;
        }

        status = ENG_URCM_STATUS_OK;
        EPGE_DBG(("ENGAPIURCMGetConflictListFromCache : action_type[%u] "
            "set_index[%u] no_of_items[%u]", response_payload->action_type,
            set_index, *no_of_items));
    }

    EPGE_EXIT_DBG((" ENGAPIURCMGetConflictListFromCache "));
    return status;
}


ENG_URCM_STATUS ENGAPIURCMGetConflictSets(_in_ URCM_CONFLICT_INITIATOR *initiator,
    _in_ ULONG conflict_mask, _in_ ULONG *user_tag)
{
    URCM_STATUS status = URCM_STATUS_ERROR;

    if ((NULL == initiator) || (NULL == user_tag))
    {
        EPGE_ERROR_DBG(("ENGAPIURCMGetConflictSets Invalid Params"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    EPGE_ENTRY_DBG((" ENGAPIURCMGetConflictSets "));

    *user_tag = CACHEUTIL_GenerateUserTag ();
    PrintConflictInitiatorInfo(initiator);

    if (INVALID_USER_TAG != *user_tag)
    {
        /* As URCM can have the task priority higher than 'apptask', URCM may complete
         * the request(for local conflicts) and response back through callback before
         * 'apptask' gets back chance to execute.
         *
         * So the async request Node added in the cache linked list before making URCM
         * request then the existence of node will be pre-checked in 'response callback'
         * irrespective of request made for which target type(Local/Home Network/PPS)
         * before notifying to application.
         */
        if (OK != CACHEUTIL_AddNodeInList(&f_response_list_head, *user_tag))
        {
            EPGE_ERROR_DBG((" ENGAPIURCMGetConflictSets : Adding request Node failed!!!"));
                status = URCM_STATUS_REQUEST_FULL;
        }
        else if (URCM_STATUS_OK != (status = URCM_GetConflictSets(initiator, conflict_mask,
                                        GetConflictSetsCallback,(void *)*user_tag)))
        {
            /* If URCM Request failed then 'request node' in appengine's cache list
             * has to be removed
             */
            CACHEUTIL_RemoveNodeFromList(&f_response_list_head, *user_tag);
            EPGE_ERROR_DBG(("ENGAPIURCMGetConflictSets : URCM_GetConflictSets "
                "returned with status[%d]", status));
        }
    }

    EPGE_DBG((" ENGAPIURCMGetConflictSets : returning with status[%d] user_tag[%ld]",
        status, *user_tag));

    EPGE_EXIT_DBG((" ENGAPIURCMGetConflictSets "));
    return GetEngineStatusFromURCMStatus(status);
}


//Conflict SETS has conflict items so memory is freed only during destroy call.
ENG_URCM_STATUS ENGAPIURCMRetrieveConflictSets(
    _out_ URCM_CONFLICTED_SET **conflict_sets, _in_ ULONG user_tag,
    _out_ USHORT *no_of_sets)
{
    APPURCM_ACTION_RESPONSE_PL *response_payload = NULL;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    if ((NULL == conflict_sets) || (NULL == no_of_sets)|| (INVALID_USER_TAG == user_tag))
    {
        EPGE_ERROR_DBG(("ENGAPIURCMRetrieveConflictSets Invalid Params"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    EPGE_ENTRY_DBG((" ENGAPIURCMRetrieveConflictSets "));

    if (OK != CACHEUTIL_GetPayloadHandle(f_response_list_head, user_tag,
                (void **)&response_payload))
    {
        EPGE_ERROR_DBG(("ENGAPIURCMRetrieveConflictSets : "
            "CACHEUTIL_GetPayloadHandle failed"));
    }
    else if (NULL != response_payload)
    {
        *conflict_sets = response_payload->urcm_response.conflict_sets;
        *no_of_sets = response_payload->no_of_response_items;
        status = ENG_URCM_STATUS_OK;
    }

    //Conflict SETS has conflict items so memory is freed only during destroy call.
    EPGE_DBG((" ENGAPIURCMRetrieveConflictSets : returning with status[%d]"
        "no_of_sets[%d]", status, *no_of_sets));
    EPGE_EXIT_DBG((" ENGAPIURCMRetrieveConflictSets "));
    return status;
}

void ENGAPIURCMFreeConflictResponseCache(_in_ ULONG user_tag)
{
    APPURCM_ACTION_RESPONSE_PL *response_payload = NULL;
    STATUS status = ERROR;

    EPGE_ENTRY_DBG((" ENGAPIURCMFreeConflictResponseCache "));

    status = CACHEUTIL_GetPayloadHandle(f_response_list_head, user_tag,
                (void **)&response_payload);

    EPGE_DBG((" ENGAPIURCMFreeConflictResponseCache: user_tag[%ld] "
        "CACHEUTIL_GetPayloadHandle return status[%d]", user_tag, status));

    if ((OK == status) && (NULL != response_payload))
    {
        FreeResponsePayloadByActionType(response_payload);
    }
    CACHEUTIL_RemoveNodeFromList(&f_response_list_head, user_tag);

    EPGE_EXIT_DBG((" ENGAPIURCMFreeConflictResponseCache "));
}

ENG_URCM_STATUS ENGAPIURCMGetConflictEventInitiator(
    _out_ URCM_CONFLICT_INITIATOR *conflict_initiator)
{
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    if (NULL == conflict_initiator)
    {
        EPGE_ERROR_DBG(("ENGAPIURCMGetConflictEventInitiator Invalid params"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    EPGE_ENTRY_DBG((" ENGAPIURCMGetConflictEventInitiator "));

    if (NULL != f_runtime_conflict_event)
    {
        *conflict_initiator = f_runtime_conflict_event->conflict_initiator;
        PrintConflictInitiatorInfo(conflict_initiator);

        status = ENG_URCM_STATUS_OK;
    }

    EPGE_EXIT_DBG((" ENGAPIURCMGetConflictEventInitiator "));
    return status;
}

ENG_URCM_STATUS ENGAPIURCMGetConflictInitiatorParamTypes(
    _in_ USHORT *param_array, _in_out_ USHORT *param_array_size)
{
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    if ((NULL == param_array) || (NULL == param_array_size))
    {
        EPGE_ERROR_DBG(("ENGAPIURCMGetConflictInitiatorParamTypes Invalid params"));
        return ENG_URCM_STATUS_INVALID_PARAM;
    }

    if (NULL != f_runtime_conflict_event)
    {
        status = GetConflictInitiatorParamTypes(&(f_runtime_conflict_event->conflict_initiator),
            f_runtime_conflict_event->conflict_mask, param_array, param_array_size);
    }

    EPGE_DBG((" ENGAPIURCMGetConflictInitiatorParamTypes: returning with status[%d]",
        status));

    return status;
}

ENG_URCM_STATUS ENGAPIURCMGetITVExitConflictEvent(_out_ ULONG *notification_type,
    _out_ ULONG *conflict_type_mask, _out_ LOCATOR_TYPE *loc_type)
{
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;

    if ((NULL == notification_type) || (NULL == conflict_type_mask) || (NULL == loc_type))
    {
        EPGE_ERROR_DBG(("ENGAPIURCMGetITVExitConflictEvent Invalid params"));
        return URCM_STATUS_INVALID_PARAMETER;
    }

    if ((NULL != f_runtime_conflict_event) &&
        (NULL != f_runtime_conflict_event->conflict_initiator.content_identifier))
    {
        *notification_type = f_runtime_conflict_event->notification;
        *conflict_type_mask = f_runtime_conflict_event->conflict_mask;
        if (OK == APPBASE_GetLocatorTypeFromCU(
                f_runtime_conflict_event->conflict_initiator.content_identifier,
                loc_type))
        {
            status = ENG_URCM_STATUS_OK;
        }
    }

    EPGE_DBG((" ENGAPIURCMGetITVExitConflictEvent: returning with status[%d]",
        status));

    return status;
}

void ENGAPIURCMFreeRunTimeEventCache(void)
{
    EPGE_ENTRY_DBG((" ENGAPIURCMFreeRunTimeEventCache "));

    if (NULL != f_runtime_conflict_event)
    {
        EPGE_DBG(("ENGAPIURCMFreeRunTimeEventCache being done"));

        if (NULL != f_runtime_conflict_event->conflict_initiator.content_identifier)
        {
            APIFree(f_runtime_conflict_event->conflict_initiator.content_identifier);
            f_runtime_conflict_event->conflict_initiator.content_identifier = NULL;
            EPGE_DBG(("ENGAPIURCMFreeRunTimeEventCache conten id mem freed"));
        }

        if (NULL != f_runtime_conflict_event->conflict_initiator.target->target_identifier)
        {
            APIFree(f_runtime_conflict_event->conflict_initiator.target->target_identifier);
            f_runtime_conflict_event->conflict_initiator.target->target_identifier = NULL;
            EPGE_DBG(("ENGAPIURCMFreeRunTimeEventCache target name mem freed"));
        }

        if (NULL != f_runtime_conflict_event->conflict_initiator.target)
        {
            APIFree(f_runtime_conflict_event->conflict_initiator.target);
            f_runtime_conflict_event->conflict_initiator.target = NULL;
            EPGE_DBG(("ENGAPIURCMFreeRunTimeEventCache target info mem freed"));
        }

        APIFree(f_runtime_conflict_event);
        f_runtime_conflict_event = NULL;
    }

    EPGE_EXIT_DBG((" ENGAPIURCMFreeRunTimeEventCache "));
}

STATUS ENGAPIURCMCheckAndNotifyTunerImmediateConflict(
    _in_ LOCATOR * locator, _out_ BOOLEAN *conflict_exists)
{
    URCM_CONFLICT_INITIATOR initiator = {0};
    URCM_TARGET_CONFLICT_STATUS conflict_status = {0};
    URCM_TARGET in_target = {0}; /* target info to be passed with initiator */
    URCM_TARGET out_target = {0}; /* target info to be filled by URCM in response */
    URCM_STATUS urcm_status = 0;
    USHORT num_of_status = 1;
    UBYTE content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    if ((NULL == locator) || (NULL == conflict_exists))
    {
        return ERROR;
    }

    EPGE_ENTRY_DBG(("ENGAPIURCMCheckAndNotifyTunerImmediateConflict "));

    if (OK == APPBASE_GetContentIdentifierFromLocator(locator, content_identifier))
    {
        initiator.content_identifier = content_identifier;
        /* content_identifier_len assigned to Max length as URCM always deal with Max length */
        initiator.content_identifier_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;

        initiator.request_type = URCM_REQUEST_TYPE_LIVE;
        in_target.target_type = URCM_TARGET_TYPE_LOCAL_PVR;
        initiator.target = &in_target;

        conflict_status.target = &out_target;

        EPGE_DBG(("ENGAPIURCMCheckAndNotifyTunerImmediateConflict content_identifier[%s] "
            "content_identifier_len[%ld] target_identifier_len[%ld]", content_identifier,
            initiator.content_identifier_len, in_target.target_identifier_len));

        // call URCM sync API for checking conflict
        urcm_status = URCM_CheckConflictSynch(&initiator, &conflict_status, &num_of_status);
    }
    else
    {
        EPGE_ERROR_DBG(("ENGAPIURCMCheckAndNotifyTunerImmediateConflict :: "
            " APPBASE_GetContentIdentifierFromLocator Got failed !!!"));
    }

    if ((URCM_STATUS_OK == urcm_status) &&
        (URCM_CONFLICT_MASK_START != conflict_status.conflict_mask))
    {
        *conflict_exists = TRUE;
        EPGE_DBG(("ENGAPIURCMCheckAndNotifyTunerImmediateConflict conflict exists "
            "post event to AppQueue"));

        urcm_status = URCMToAppEngineConflictCallback(&initiator,
            URCM_CONFLICT_MASK_TUNER_IMMEDIATE, URCM_CONFLICT_NOTIFICATION_OPENED);
    }

    EPGE_DBG(("ENGAPIURCMCheckAndNotifyTunerImmediateConflict returned with called "
        "urcm_status[%ld]", urcm_status));

    EPGE_EXIT_DBG((" ENGAPIURCMCheckAndNotifyTunerImmediateConflict "));
    return ((URCM_STATUS_OK == urcm_status)? OK : ERROR);
}

STATUS ENGAPIURCMGetConflictItems(
    _in_ URCM_CONFLICT_INITIATOR *initiator, _in_ URCM_CONFLICT_MASK conflict_mask,
                            _in_ APPURCMGetConflictItemsCb handler)
{
    STATUS status = ERROR;

    if (NULL != initiator && NULL != handler)
    {
        if (URCM_STATUS_OK == URCM_GetConflictItems(initiator,
                    conflict_mask, ConflictItemsCallback, (URCM_USER_TAG)handler))
        {
            status = OK;
        }
    }

    return status;
}

STATUS APPURCM_EventHandler(_in_ ULONG event, _in_ void *payload)
{
    if (NULL == payload)
    {
        EPGE_ERROR_DBG(("APPURCM_EventHandler : NULL Payload !!!!!!!"));
        return OK;
    }

    EPGE_ENTRY_DBG((" APPURCM_EventHandler "));

    EPGE_DBG(("APPURCM_EventHandler : event[0x%lX] received ", event));
    switch (event)
    {
        case APP_EV_RCM_CHECK_CONFLICT_RESPONSE:
        case APP_EV_RCM_GET_CONFLICT_ITEMS:
        case APP_EV_RCM_GET_CONFLICT_SETS:
        {
            HandleAsyncResponsePayload((APP_ASYNC_RESPONSE_PL*)payload);
        }
            break;

        case APP_EV_RCM_RESOLVE_CONFLICTS:
        {
            HandleConflictResolveResponsePayload((APPURCM_RESOLVE_RESPONSE_PL*)payload);
        }
            break;

        case APP_EV_RCM_NOTIFY_SYSTEM_CONFLICT:
        {

            EPGE_DBG(("APPURCM_EventHandler : APP_EV_RCM_NOTIFY_SYSTEM_CONFLICT "
                "conflict_payload[%lu]", (ULONG)payload));

            NotifySystemConflictEvents(*((APPURCM_CONFLICT_EVENT_PL **) (payload)));
        }
            break;

        default:
            break;
    }

    EPGE_EXIT_DBG((" APPURCM_EventHandler "));
    return OK;
}

static STATUS MapURCMStatus(URCM_STATUS urcm_status)
{
    STATUS status = ERROR;

    switch(urcm_status)
    {
        case URCM_STATUS_OK:
            status = OK;
            break;
        case URCM_STATUS_INVALID_PARAMETER:
            status = ILLEGAL_PARAMETER;
            break;
        default:
            break;
    }

    return status;
}

static void HandleAsyncResponsePayload(
    _in_ APP_ASYNC_RESPONSE_PL *async_respomse)
            {
    /* The actual urcm response payload which attached with the application's
     * async response list */
    APPURCM_ACTION_RESPONSE_PL *urcm_pl_response = NULL;
    APP_CACHEUTIL_NODE *node_from_cache_list = NULL;

    /* getting the node from appengine's urcm cache list by giving user_tag
     *
     * note: this node should have added when the request made and later application
     * might be removed the node before getting response
     */
    node_from_cache_list = CACHEUTIL_GetNodeByUserTag(&f_response_list_head,
                                async_respomse->user_tag);

    /* The actual response payload comes with event */
    urcm_pl_response = (APPURCM_ACTION_RESPONSE_PL *)async_respomse->payload_handle;

    /* Checking the request node present in the list */
    if (NULL != node_from_cache_list)
                {
        if ((NULL != f_notifyURCMActionResponses) && (NULL != urcm_pl_response))
        {
            /* Attaching actual payload in the appengine's urcm cache list, which will
             * be later used by application */
            node_from_cache_list->payload_handle = urcm_pl_response;

            EPGE_DBG(("HandleAsyncResponsePayload : user_tag[%u] payload_handle[%u]",
                async_respomse->user_tag, async_respomse->payload_handle));

            /* notifying to application */
            f_notifyURCMActionResponses((ULONG)async_respomse->user_tag,
                        urcm_pl_response->action_type, urcm_pl_response->response_status,
                        urcm_pl_response->no_of_response_items);

            EPGE_DBG(("HandleAsyncResponsePayload : action_type[%ld] response_status[%ld] "
                "response_items[%ld]", urcm_pl_response->action_type,
                urcm_pl_response->response_status, urcm_pl_response->no_of_response_items));
                }
        else
        {
            /* cached node and actual payload freed up if listener removed from application */
            ENGAPIURCMFreeConflictResponseCache(async_respomse->user_tag);
            urcm_pl_response = NULL;
            }
        }
    else if (NULL != urcm_pl_response)
    {
        EPGE_DBG(("HandleAsyncResponsePayload : request tag not in response list "));

        /* payload cache freed up as application already removed the node from appengine's
         * cache list
         */
        FreeResponsePayloadByActionType(urcm_pl_response);
        urcm_pl_response = NULL;
    }
    else
        {
        EPGE_ERROR_DBG(("HandleAsyncResponsePayload :: Unexpected NULL Response !!"));
    }

    return;
}

static void HandleConflictResolveResponsePayload(
    _in_ APPURCM_RESOLVE_RESPONSE_PL *resolve_response)
{
    EPGE_DBG(("HandleConflictResolveResponsePayload : APP_EV_RCM_RESOLVE_CONFLICTS "
        "resolve_response[%u]", resolve_response));

    if (NULL != f_notifyURCMActionResponses)
            {
        /* notifying to application */
        f_notifyURCMActionResponses((ULONG)resolve_response->user_tag,
            APPURCM_ACTION_RESOLVE_CONFLICT, resolve_response->response_status,
                    resolve_response->conflict_status);

        EPGE_DBG(("HandleConflictResolveResponsePayload : response_status[%u] "
            "conflict_status[%u]", resolve_response->response_status,
            resolve_response->conflict_status));
            }

    return;
        }

/* Freeing up the payload memory of the response cache which is no more interested
 * from application
 */
static void FreeResponsePayloadByActionType(_in_
    APPURCM_ACTION_RESPONSE_PL *response_payload)
{
    switch (response_payload->action_type)
        {
        case APPURCM_ACTION_CHECK_CONFLICT:
            FreeConflictCheckResponseCache(response_payload->urcm_response.status_on_targets,
                response_payload->no_of_response_items);
            break;

        case APPURCM_ACTION_GET_CONFLICT_ITEMLIST:
            FreeConflictItemsResponseCache(response_payload->urcm_response.conflict_items,
                response_payload->no_of_response_items);
            break;

        case APPURCM_ACTION_GET_RESOLUTION_SET:
            FreeGetConflictSetsResponseCache(response_payload->urcm_response.conflict_sets,
                response_payload->no_of_response_items);
            break;

        case APPURCM_ACTION_RESOLVE_CONFLICT:
        default:
            break;
    }

    APIFree(response_payload);
    response_payload = NULL;
}

/*This function is invoked from URCM to raise the system/run time conflicts,
 *which will cache the payload and do self-post to 'apptask'
 */
static URCM_STATUS URCMToAppEngineConflictCallback(
    URCM_CONFLICT_INITIATOR *initiator, ULONG conflict_mask,
    URCM_CONFLICT_NOTIFICATION conflict_notification)
{
    APPURCM_CONFLICT_EVENT_PL *pl_conflict = NULL;/*App Engine self post payload*/

    /* Run time conflict initiator should have the content id also */
    if ((NULL == initiator)|| (NULL == initiator->content_identifier)||
        (initiator->content_identifier_len == 0))
    {
        EPGE_ERROR_DBG(("URCMToAppEngineConflictCallback :Unexpected Payload!!! "));

        return URCM_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("URCMToAppEngineConflictCallback called "));

    /* Allocating memory and copying the data from URCM[XTV] cache to appengine */
    pl_conflict = (APPURCM_CONFLICT_EVENT_PL *)APIMalloc(sizeof (APPURCM_CONFLICT_EVENT_PL));

    if (NULL != pl_conflict)
    {
        memset(pl_conflict, 0x00, (sizeof (APPURCM_CONFLICT_EVENT_PL)));
        pl_conflict->conflict_mask = conflict_mask;
        pl_conflict->notification = conflict_notification;
        pl_conflict->conflict_initiator.request_type = initiator->request_type;
        pl_conflict->conflict_initiator.request_info.tbr_info =
            initiator->request_info.tbr_info;

        /* Allocating memory and copying the data from URCM[XTV] cache to appengine */
        pl_conflict->conflict_initiator.content_identifier = (UBYTE *)APIMalloc(
                                                initiator->content_identifier_len);

        if (NULL != pl_conflict->conflict_initiator.content_identifier)
            {
            memcpy(pl_conflict->conflict_initiator.content_identifier,
                initiator->content_identifier, initiator->content_identifier_len);
                pl_conflict->conflict_initiator.content_identifier_len =
                    initiator->content_identifier_len;
            }
        else
        {
            EPGE_ERROR_DBG(("URCMToAppEngineConflictCallback :API Malloc failed for "
                "initiator content_identifier not posting to Application "));
            /* Since no memory for content identifier so no point of posting this event to App.
               Free the allocated memory */
            APIFree (pl_conflict);
            pl_conflict = NULL;
            return URCM_STATUS_INVALID_PARAMETER;
        }

        /* Checking the target information of the initiator to cache that data also in appengine */
        if (NULL != initiator->target)
        {
            pl_conflict->conflict_initiator.target =
                    (URCM_TARGET *)APIMalloc(sizeof(URCM_TARGET));

            if (NULL != pl_conflict->conflict_initiator.target)
            {
                memset(pl_conflict->conflict_initiator.target, 0x00, sizeof(URCM_TARGET));
                pl_conflict->conflict_initiator.target->target_type =
                                                initiator->target->target_type;

                /*Target identifier is useful when conflict is raised from home network boxs*/
                if ((NULL != initiator->target->target_identifier) &&
                    (initiator->target->target_identifier_len > 0))
                {
                    pl_conflict->conflict_initiator.target->target_identifier =
                        (UBYTE *)APIMalloc(initiator->target->target_identifier_len);

                    if (NULL != pl_conflict->conflict_initiator.target->target_identifier)
                    {
                        memcpy(pl_conflict->conflict_initiator.target->target_identifier,
                            initiator->target->target_identifier,
                        initiator->target->target_identifier_len);

                        pl_conflict->conflict_initiator.target->target_identifier_len =
                            initiator->target->target_identifier_len;
                    }
                }
            }
        }
        /*Post the run time conflict event to app task Queue*/
        if (OK != APISendSelfEvent(APP_EV_RCM_NOTIFY_SYSTEM_CONFLICT, &pl_conflict,
                    sizeof(APPURCM_CONFLICT_EVENT_PL *)))
        {
            EPGE_ERROR_DBG(("URCMToAppEngineConflictCallback :: Conflict Event Posting "
                "Failed!!!!!!!!!"));
            /* Free all the allocated memory since self post fails.
               In happy scenarios, this memory is freed once app engine consume this event*/
            if (NULL != pl_conflict->conflict_initiator.content_identifier)
            {
                APIFree(pl_conflict->conflict_initiator.content_identifier);
                pl_conflict->conflict_initiator.content_identifier = NULL;
            }

            if (NULL != pl_conflict->conflict_initiator.target)
            {
                if (NULL != pl_conflict->conflict_initiator.target->target_identifier)
                {
                    APIFree (pl_conflict->conflict_initiator.target->target_identifier);
                    pl_conflict->conflict_initiator.target->target_identifier = NULL;
                }

                APIFree (pl_conflict->conflict_initiator.target);
                pl_conflict->conflict_initiator.target = NULL;
            }
            APIFree (pl_conflict);
            pl_conflict = NULL;
        }
    }

    return URCM_STATUS_OK;
}

/* Calllback from URCM[XTV] for CheckConflict request which will cache the payload
 * and do self-post to 'apptask'
 */
static URCM_STATUS CheckConflictCallback(URCM_RESPONSE *urcm_response,
    URCM_TARGET_CONFLICT_STATUS *urcm_status_on_targets, USHORT no_of_targets)
{
    APPURCM_ACTION_RESPONSE_PL action_res_pl = {0};/* application payload to notify urcm responses*/
    URCM_TARGET_CONFLICT_STATUS *temp_target_conflict_status = NULL;
    STATUS status = ERROR;
    USHORT target_index = 0;

    if (NULL == urcm_response)
    {
        EPGE_ERROR_DBG(("CheckConflictCallback urcm_response NULL !!!"));
        return URCM_STATUS_INVALID_PARAMETER;
    }

    /* Checking application still interest for this response by using user_tag */
    if (NULL != CACHEUTIL_GetNodeByUserTag(&f_response_list_head,
            (ULONG)urcm_response->user_tag))
    {
        action_res_pl.action_type = APPURCM_ACTION_CHECK_CONFLICT;
        action_res_pl.no_of_response_items = no_of_targets;
        action_res_pl.response_status = GetEngineStatusFromURCMStatus(urcm_response->req_status);

        EPGE_DBG(("CheckConflictCallback :: no_of_targets %d targets %ld "
            "response->req_status %ld\n", no_of_targets, urcm_status_on_targets,
            urcm_response->req_status));

        /* 1. Checking whether request processed by URCM[XTV] sucessfully or not
         * 2. Checking the conflict status on number of targets received &
         * actual status payload not null
         */
        if ((URCM_STATUS_OK == urcm_response->req_status) &&
            (0 < no_of_targets) && (NULL != urcm_status_on_targets))
        {
            /* Allocating memory to cache conflict status on each targets */
            temp_target_conflict_status = (URCM_TARGET_CONFLICT_STATUS *)APIMalloc (
            (sizeof (URCM_TARGET_CONFLICT_STATUS) * no_of_targets));

            if (NULL != temp_target_conflict_status)
            {
                memset(temp_target_conflict_status, 0x00,
                    (sizeof (URCM_TARGET_CONFLICT_STATUS) * no_of_targets));

                /* Copying the values of conflict status on each target from URCM */
                for (target_index = 0;target_index < no_of_targets; target_index++)
                {
                    temp_target_conflict_status[target_index].conflict_mask =
                        urcm_status_on_targets[target_index].conflict_mask;
                    temp_target_conflict_status[target_index].target_status =
                        urcm_status_on_targets[target_index].target_status;

                    if (NULL != urcm_status_on_targets[target_index].target)
                    {
                        /* Allocating memory and Copying target information */
                        if (ENG_URCM_STATUS_OK !=
                            (action_res_pl.response_status = AllocateCacheAndCopyURCMTarget(
                                &temp_target_conflict_status[target_index].target,
                                urcm_status_on_targets[target_index].target)
                        ))
                        {
                            EPGE_ERROR_DBG(("CheckConflictCallback : "
                                "AllocateCacheAndCopyURCMTarget returns ERROR !!!"));

                            break;
                        }
                    }
                }

                /* Checking the whole data from URCM[XTV] cache is copied or not */
                if (target_index == no_of_targets)
                {
                    /* Attaching the cache pointer to the payload going to be posted
                     * to 'apptask' */
                    action_res_pl.urcm_response.status_on_targets = temp_target_conflict_status;
                }
                else
                {
                    /* Freeing up the memory of the partial payload as memory not
                     * available for remaining */
                    FreeConflictCheckResponseCache(temp_target_conflict_status, no_of_targets);
                    action_res_pl.response_status = ENG_URCM_STATUS_OUT_OF_MEMORY;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("CheckConflictCallback : MemAlloc failed !!!!!!!!!"));
                action_res_pl.response_status = ENG_URCM_STATUS_OUT_OF_MEMORY;
            }
        }

        EPGE_DBG(("CheckConflictCallback :: calling CACHEUTIL_CopyAndSelfPostPayload "
            "for posing the payload to AppTask"));

        /* Doing self post to 'apptask' */
        status = CACHEUTIL_SelfPostResponsePayload(APP_EV_RCM_CHECK_CONFLICT_RESPONSE,
            (void *)&action_res_pl, (ULONG)urcm_response->user_tag, sizeof(action_res_pl));

        if (OK != status)
        {
                FreeConflictCheckResponseCache(temp_target_conflict_status, no_of_targets);
                EPGE_ERROR_DBG(("CheckConflictCallback :: Self Event posting failed "
                    "with status[%d]!!", status));
        }

        EPGE_DBG(("CheckConflictCallback :: returns with OK"));
    }
    else
    {
        EPGE_ERROR_DBG(("CheckConflictCallback :: Node is not there in the list !!"));
    }
    return URCM_STATUS_OK;
}

static void FreeConflictCheckResponseCache(
    URCM_TARGET_CONFLICT_STATUS *payload, USHORT no_of_targets)
{
    USHORT target_index = 0;

    if (NULL != payload)
    {
        for (target_index = 0; target_index < no_of_targets;target_index++)
        {
            FreeURCMTargetInfoCache(payload[target_index].target);
        }

        APIFree(payload);
        payload = NULL;
    }
}

/* Calllback from URCM[XTV] for GetConflitItems request which will cache the payload
 * and do self-post to 'apptask'
 */
static URCM_STATUS GetConflictItemsCallback(URCM_RESPONSE *urcm_response,
    URCM_CONFLICTED_ITEM *urcm_conflict_items, USHORT no_of_items)
{
    APPURCM_ACTION_RESPONSE_PL pl_response = {0};
    URCM_CONFLICTED_ITEM *app_conflict_items = NULL;
    STATUS status = ERROR;

    if (NULL == urcm_response)
    {
        EPGE_ERROR_DBG(("GetConflictItemsCallback urcm_response NULL !!!"));
        return URCM_STATUS_INVALID_PARAMETER;
    }

    /* Checking application still interest for this response by using user_tag */
    if (NULL != CACHEUTIL_GetNodeByUserTag(&f_response_list_head,
        (ULONG)urcm_response->user_tag))
    {
        pl_response.action_type = APPURCM_ACTION_GET_CONFLICT_ITEMLIST;
        pl_response.no_of_response_items = no_of_items;
        pl_response.response_status = GetEngineStatusFromURCMStatus(urcm_response->req_status);

        EPGE_DBG(("GetConflictItemsCallback user_tag[%ld] no_of_items [%d] req_status[%d]\n",
            urcm_response->user_tag, no_of_items, urcm_response->req_status));

        /* 1. Checking whether request processed by URCM[XTV] sucessfully or not
         * 2. Checking the number of urcm_conflict_items received
         */
        if ((0 < no_of_items) && (NULL != urcm_conflict_items) &&
            (URCM_STATUS_OK == urcm_response->req_status))
        {
            /* Allocating memory and Copying the conflict items from URCM[XTV] cache
             *
             * If allocatoin failed for any items internally all allocated memories
             * freed for other items */
            pl_response.response_status = AllocateCacheForConflictItems(&app_conflict_items,
                urcm_conflict_items, no_of_items);
            pl_response.urcm_response.conflict_items = app_conflict_items;
        }

        /* Doing self post to 'apptask' */
        status = CACHEUTIL_SelfPostResponsePayload(APP_EV_RCM_GET_CONFLICT_ITEMS,
            (void *)&pl_response, (ULONG)urcm_response->user_tag, sizeof(pl_response));

        if (OK != status)
        {
            FreeConflictItemsResponseCache(app_conflict_items, no_of_items);
                EPGE_ERROR_DBG(("GetConflictItemsCallback :: Self Event posting failed "
                    "with status[%d]!!", status));
        }
    }
    return URCM_STATUS_OK;
}

/* Caching conflict items comes from URCM[XTV] as a response for
 * the getConflictItems request
 * If allocatoin failed for any items internally all allocated memories freed
 * for other items
 */
static ENG_URCM_STATUS AllocateCacheForConflictItems(
    URCM_CONFLICTED_ITEM **temp_conflict_items, URCM_CONFLICTED_ITEM *conflict_items,
    USHORT no_of_items)
{
    URCM_CONFLICTED_ITEM *app_conflict_items = NULL;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_OUT_OF_MEMORY;
    USHORT item_index = 0;

    app_conflict_items = (URCM_CONFLICTED_ITEM *)APIMalloc(
                            sizeof(URCM_CONFLICTED_ITEM) * no_of_items);

    if (NULL != app_conflict_items)
    {
        memset(app_conflict_items, 0x0, (sizeof(URCM_CONFLICTED_ITEM)*no_of_items));

        for (item_index = 0; item_index < no_of_items; item_index++)
        {
            app_conflict_items[item_index].conflicting_type =
                conflict_items[item_index].conflicting_type;

            app_conflict_items[item_index].item_type =
                conflict_items[item_index].item_type;

            app_conflict_items[item_index].content_identifier_len =
                conflict_items[item_index].content_identifier_len;

            if (0 < conflict_items[item_index].content_identifier_len)
            {
                app_conflict_items[item_index].content_identifier = (UBYTE *)
                    APIMalloc(conflict_items[item_index].content_identifier_len);

                if (NULL != app_conflict_items[item_index].content_identifier)
                {
                    memcpy(app_conflict_items[item_index].content_identifier,
                        conflict_items[item_index].content_identifier,
                        app_conflict_items[item_index].content_identifier_len);
                }
                else
                {
                    EPGE_ERROR_DBG(("AllocateCacheForConflictItems : Memeory  "
                        "Allocation Failed for caching ontent identifier!!!!"));
                    break;
                }
            }
        }

        if (item_index == no_of_items)
        {
            status = ENG_URCM_STATUS_OK;
            *temp_conflict_items = app_conflict_items;
        }
        else
        {
            FreeConflictItemsResponseCache(app_conflict_items, no_of_items);
        }
    }
    else
    {
        EPGE_ERROR_DBG(("AllocateCacheForConflictItems : Memeory Allocation "
            "Failed !!!!!!!!!"));
    }

    return status;
}

static void FreeConflictItemsResponseCache(
    URCM_CONFLICTED_ITEM *app_conflict_items, USHORT no_of_items)
{
    USHORT item_index = 0;

    if (NULL != app_conflict_items)
    {
        for (item_index = 0; item_index < no_of_items;item_index++)
        {
            if (NULL != app_conflict_items[item_index].content_identifier)
            {
                APIFree(app_conflict_items[item_index].content_identifier);
                app_conflict_items[item_index].content_identifier = NULL;
            }
        }

        APIFree(app_conflict_items);
        app_conflict_items = NULL;
    }
}

/* Caching Target info comes from URCM[XTV] as a response for
 * the URCM requests
 */
static ENG_URCM_STATUS AllocateCacheAndCopyURCMTarget(
    URCM_TARGET **temp_target, URCM_TARGET *target_data)
{
    URCM_TARGET *app_target = NULL;
    ENG_URCM_STATUS status = ENG_URCM_STATUS_OUT_OF_MEMORY;

    app_target = (URCM_TARGET *)APIMalloc(sizeof(URCM_TARGET));

    if (NULL != app_target)
    {
        memset(app_target, 0x00, sizeof(URCM_TARGET));
        status = ENG_URCM_STATUS_OK;
        app_target->target_type = target_data->target_type;

        if ((0 < target_data->target_identifier_len) &&
            (NULL != target_data->target_identifier))
        {
            app_target->target_identifier_len = app_target->target_identifier_len;

            app_target->target_identifier = (UBYTE *)APIMalloc(
                                                app_target->target_identifier_len);

            if (NULL != app_target->target_identifier)
            {
                memcpy(app_target->target_identifier, target_data->target_identifier,
                    app_target->target_identifier_len);
            }
            else
            {
                status = ENG_URCM_STATUS_OUT_OF_MEMORY;
                EPGE_ERROR_DBG(("AllocateCacheAndCopyURCMTarget : Memeory Allocation "
                    "Failed for caching target identifier!!!!!!!!!"));
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("AllocateCacheAndCopyURCMTarget : Memeory Allocation "
            "Failed !!!!!!!!!"));
    }

    if (ENG_URCM_STATUS_OK == status)
    {
        *temp_target = app_target;
    }
    else
    {
        FreeURCMTargetInfoCache(app_target);
    }

    return status;
}

static void FreeURCMTargetInfoCache (URCM_TARGET *target)
{
    if (NULL != target)
    {
        if (NULL != target->target_identifier)
        {
            APIFree(target->target_identifier);
            target->target_identifier = NULL;
            EPGE_DBG(("FreeURCMTargetInfoCache target_identifier mem freed"));
        }

        APIFree(target);
        target = NULL;
        EPGE_DBG(("FreeURCMTargetInfoCache done"));
    }
}

/* Calllback from URCM[XTV] for GetConflitSets request which will cache the payload
 * and do self-post to 'apptask'
 */
static URCM_STATUS GetConflictSetsCallback(URCM_RESPONSE *urcm_response,
    URCM_CONFLICTED_SET *urcm_conflict_sets, USHORT no_of_sets)
{
    APPURCM_ACTION_RESPONSE_PL pl_response = {0};
    URCM_CONFLICTED_SET *app_conflict_sets = NULL;
    STATUS status = ERROR;
    USHORT set_index = 0;

    if (NULL == urcm_response)
    {
        EPGE_ERROR_DBG(("GetConflictSetsCallback urcm_response NULL !!!"));
        return URCM_STATUS_INVALID_PARAMETER;
    }

    EPGE_DBG(("GetConflictSetsCallback :: user_tag[%ld] no_of_sets [%d] req_status[%d]\n",
        urcm_response->user_tag, no_of_sets, urcm_response->req_status));

    /* Checking application still interest for this response by using user_tag */
    if (NULL != CACHEUTIL_GetNodeByUserTag(&f_response_list_head, (ULONG)urcm_response->user_tag))
    {
        pl_response.action_type = APPURCM_ACTION_GET_RESOLUTION_SET;
        pl_response.no_of_response_items = no_of_sets;
        pl_response.response_status = GetEngineStatusFromURCMStatus(urcm_response->req_status);

        /* 1. Checking whether request processed by URCM[XTV] sucessfully or not
         * 2. Checking the number of urcm_conflict_sets received
         */
        if ((0 < no_of_sets) && (NULL != urcm_conflict_sets) &&
            (URCM_STATUS_OK == urcm_response->req_status))
        {

            /* Allocating memory and Copying the conflict sets from URCM[XTV] cache */
            app_conflict_sets = (URCM_CONFLICTED_SET *)APIMalloc(
                sizeof(URCM_CONFLICTED_SET) * no_of_sets);

            if (NULL != app_conflict_sets)
            {
                memset(app_conflict_sets, 0x0, (sizeof(URCM_CONFLICTED_SET) * no_of_sets));

                /* Copying the suggestion sets */
                for (set_index = 0; set_index < no_of_sets; set_index++)
                {
                    if (NULL != urcm_conflict_sets[set_index].conflict_items)
                    {
                        app_conflict_sets[set_index].no_of_items =
                            urcm_conflict_sets[set_index].no_of_items;

                        /* Copying the conflict items on a suggestion set */
                        /* if memeory allocation failed internally then request status
                         * will be updated with OUT OF MEMORY and application will be
                         * notified
                         */
                        if (ENG_URCM_STATUS_OK != (pl_response.response_status =
                        AllocateCacheForConflictItems(
                            &app_conflict_sets[set_index].conflict_items,
                                urcm_conflict_sets[set_index].conflict_items,
                            app_conflict_sets[set_index].no_of_items)
                        ))
                        {
                            EPGE_ERROR_DBG(("GetConflictSetsCallback : Memeory "
                            "Allocation Failed for creaing item list for set!!!!"));

                            break;
                        }
                    }

                    /* Copying target info of a suggestion set [on which target
                     * this set can be applied]
                     */
                    if (NULL != urcm_conflict_sets[set_index].target)
                    {
                        /* if memeory allocation failed then request status will be
                         * updated with OUT OF MEMORY and application will be notified
                         */
                        if (ENG_URCM_STATUS_OK != (pl_response.response_status =
                            AllocateCacheAndCopyURCMTarget(
                            &app_conflict_sets[set_index].target,
                                urcm_conflict_sets[set_index].target)
                        ))
                        {
                            EPGE_ERROR_DBG(("GetConflictSetsCallback : Memeory "
                            "Allocation Failed for Target info for set!!!!!!"));

                            break;
                        }
                    }
                    app_conflict_sets[set_index].type = urcm_conflict_sets[set_index].type;
                }

                if (ENG_URCM_STATUS_OK == pl_response.response_status)
                {
                    pl_response.urcm_response.conflict_sets = app_conflict_sets;
                }
                else
                {
                    FreeGetConflictSetsResponseCache(app_conflict_sets, no_of_sets);
                }
            }
            else
            {
                pl_response.response_status = ENG_URCM_STATUS_OUT_OF_MEMORY;
                EPGE_ERROR_DBG(("GetConflictSetsCallback : Memeory Aollocation "
                "Failed for caching conflict sets!!!!!!!!!"));
            }
        }

        status = CACHEUTIL_SelfPostResponsePayload(APP_EV_RCM_GET_CONFLICT_SETS,
            (void *)&pl_response, (ULONG)urcm_response->user_tag, sizeof(pl_response));

        if (OK != status)
        {
                EPGE_ERROR_DBG(("GetConflictSetsCallback : "
                    "CACHEUTIL_CopyAndSelfPostPayload failed[%d]", status));

            FreeGetConflictSetsResponseCache(app_conflict_sets, no_of_sets);
        }
    }
    return URCM_STATUS_OK;
}

static void FreeGetConflictSetsResponseCache(
    URCM_CONFLICTED_SET *payload_sets, USHORT no_of_sets)
{
    USHORT set_index = 0;

    if (NULL != payload_sets)
    {
        for (set_index = 0; set_index < no_of_sets; set_index++)
        {
            if (NULL != payload_sets[set_index].conflict_items)
            {
                FreeConflictItemsResponseCache(payload_sets[set_index].conflict_items,
                    payload_sets[set_index].no_of_items);
            }

            if (NULL != payload_sets[set_index].target)
            {
                FreeURCMTargetInfoCache(payload_sets[set_index].target);
            }
        }

        APIFree(payload_sets);
        payload_sets = NULL;
        EPGE_DBG(("FreeGetConflictSetsResponseCache done"));
    }
}

/* Calllback from URCM[XTV] for ResolveConflit request, which will do self-post
 * to 'apptask'
 */
static URCM_STATUS ResolveConflictCallback(URCM_RESPONSE *urcm_response,
    URCM_CONFLICT_STATUS conflict_status)
{
    APPURCM_RESOLVE_RESPONSE_PL pl_resolve_response = {0};
    STATUS status = ERROR;

    if (NULL == urcm_response)
    {
        EPGE_ERROR_DBG(("ResolveConflictCallback urcm_response NULL !!!"));
        return URCM_STATUS_INVALID_PARAMETER;
    }

    /* Checking application still interest in the response for this request_tag */
    if (NULL != CACHEUTIL_GetNodeByUserTag(&f_response_list_head,
            (ULONG)urcm_response->user_tag))
    {
        pl_resolve_response.conflict_status = conflict_status;
        pl_resolve_response.user_tag = urcm_response->user_tag;
        pl_resolve_response.response_status =
            GetEngineStatusFromURCMStatus(urcm_response->req_status);

        EPGE_DBG(("ResolveConflictCallback : response tag[%ld], status[%ld] "
            "conflict_status[0x%x]", pl_resolve_response.user_tag,
            pl_resolve_response.response_status, pl_resolve_response.conflict_status));

        status = APISendSelfEvent (APP_EV_RCM_RESOLVE_CONFLICTS, &pl_resolve_response,
                sizeof(APPURCM_ACTION_RESPONSE_PL));

        if (OK != status)
        {
            EPGE_ERROR_DBG(("ResolveConflictCallback: APISendSelfEvent failed[%d]",
                status));
        }
    }

    return URCM_STATUS_OK;
}

static void NotifySystemConflictEvents(APPURCM_CONFLICT_EVENT_PL *pl_conflict_event)
{
    LOCATOR loc = {0};
    /*
        * run time conflict events should not be overriden but needs to check more
        * in case of  iTV exit scenario
        */
    if (NULL != f_runtime_conflict_event)
    {
        EPGE_ERROR_DBG(("NotifySystemConflictEvents :WARNING!!!!!! overrides Event "));
        ENGAPIURCMFreeRunTimeEventCache();
    }

    /* Caching the data pointer of run time conflict event */
    f_runtime_conflict_event = pl_conflict_event;

    if (A_ITV != ENGAPIStatesGetApplicationType())
    {
        if (NULL != f_notifyRunTimeConflict)
        {
            EPGE_DBG(("NotifySystemConflictEvents : notification[%ld], conflict_mask[0x%x] ",
                pl_conflict_event->notification, pl_conflict_event->conflict_mask));

            if (OK == APPBASE_GetLocatorFromCU(
                pl_conflict_event->conflict_initiator.content_identifier, &loc))
            {
                /* notifying to application */
                f_notifyRunTimeConflict(pl_conflict_event->notification,
                pl_conflict_event->conflict_mask, loc.loc_type);
            }
            else
            {
                ENGAPIURCMFreeRunTimeEventCache();
            }
        }
        else
        {
            /* In case application not listening */
            EPGE_ERROR_DBG(("NotifySystemConflictEvents : Native Callback not registered"
                "for notifying run time conflict events"));
            ENGAPIURCMFreeRunTimeEventCache();
        }
    }
    else
    {
        if (URCM_CONFLICT_NOTIFICATION_OPENED == pl_conflict_event->notification)
        {
            EPGE_DBG(("NotifySystemConflictEvents: Exiting the ITV App "));
            /* ITV is running, exit it and reload EPG */
            ENGAPIAppStateSetLastITVExitEvent(AP_EV_XCONFLICT_NOTIFY);
            ApplicationExitInteractive();
        }
    }
}

static ENG_URCM_STATUS GetConflictInitiatorParamTypes(
    URCM_CONFLICT_INITIATOR *conflict_initiator, ULONG conflict_type_mask,
    USHORT *param_types, USHORT *no_of_params)
{
    ENG_URCM_STATUS status = ENG_URCM_STATUS_ERROR;
    USHORT param_index = 0;

    /* By default initiator params are 3 as because the below params are
     * mandatory
     * 1. CONFLICT_INITIATOR_PARAM_TYPE_LOCATOR
     * 2. CONFLICT_INITIATOR_PARAM_TYPE_TARGET_TYPE
     * 3. CONFLICT_INITIATOR_PARAM_TYPE_CONFLICT_ITEM_TYPE
     */

    EPGE_DBG(("GetConflictInitiatorParamTypes : Array[%ld] size [%d]", param_types,
        *no_of_params));

    if (NO_OF_MANDATORY_CONFLICT_INITIATOR_PARAMS <= *no_of_params)
    {
        param_types[param_index++] = CONFLICT_INITIATOR_PARAM_TYPE_LOCATOR;
        param_types[param_index++] = CONFLICT_INITIATOR_PARAM_TYPE_TARGET_TYPE;
        param_types[param_index++] = CONFLICT_INITIATOR_PARAM_TYPE_CONFLICT_ITEM_TYPE;
        status = ENG_URCM_STATUS_OK;

        if ((URCM_CONFLICT_MASK_DISK_SAVE & conflict_type_mask) &&
            (param_index <= *no_of_params))
        {
            param_types[param_index++] = CONFLICT_INITIATOR_PARAM_TYPE_DISK_PARTITION_TYPE;
        }

        if ((NULL != conflict_initiator->target) &&
            (NULL != conflict_initiator->target->target_identifier) &&
            (param_index <= *no_of_params))
        {
            param_types[param_index++] = CONFLICT_INITIATOR_PARAM_TYPE_TARGET_NAME;
        }

        if ((URCM_REQUEST_TYPE_TBR == conflict_initiator->request_type) &&
            (param_index <= *no_of_params))
        {
            param_types[param_index++] = CONFLICT_INITIATOR_PARAM_TYPE_TBR_START_TIME;
            param_types[param_index++] = CONFLICT_INITIATOR_PARAM_TYPE_TBR_DURATION;
        }
    }

    *no_of_params = param_index;

    EPGE_DBG(("GetConflictInitiatorParamTypes : Array[%ld] size [%d]", param_types,
        *no_of_params));

    return status;
}

static ENG_URCM_STATUS GetEngineStatusFromURCMStatus(
    URCM_STATUS urcm_status)
{
    ENG_URCM_STATUS eng_rcm_status = ENG_URCM_STATUS_ERROR;

    switch (urcm_status)
    {
    case URCM_STATUS_OK:
        eng_rcm_status = ENG_URCM_STATUS_OK;
        break;
    case URCM_STATUS_INVALID_PARAMETER:
        eng_rcm_status = ENG_URCM_STATUS_INVALID_PARAM;
        break;
    case URCM_STATUS_REQUEST_FULL:
        eng_rcm_status = ENG_URCM_STATUS_REQUEST_FULL;
        break;
    case URCM_STATUS_RESOLVER_FULL:
        eng_rcm_status = ENG_URCM_STATUS_RESOLVER_FULL;
        break;
    case URCM_STATUS_NOT_INITIALIZED:
        eng_rcm_status = ENG_URCM_STATUS_MODULE_NOT_INITIALIZED;
        break;
    case URCM_STATUS_ERROR:
    default:
        eng_rcm_status = ENG_URCM_STATUS_ERROR;
        break;
    }

    EPGE_DBG(("GetEngineStatusFromURCMStatus : urcm_status = [%d], eng_rcm_status "
        "= [%d]", urcm_status, eng_rcm_status));

    return (eng_rcm_status);
}

static void PrintConflictInitiatorInfo(URCM_CONFLICT_INITIATOR *initiator)
{
#ifdef _DEBUG
    EPGE_DBG((" PrintConflictInitiatorInfo : request_type[%d]", initiator->request_type));

    EPGE_DBG((" content identifier address[%ld] len[%d] ---", initiator->content_identifier,
        initiator->content_identifier_len));

    if (NULL != initiator->content_identifier)
    {
        EPGE_DBG((" content identifier[%s] ---", initiator->content_identifier));
    }

    if (NULL != initiator->target)
    {
        EPGE_DBG((" target_type[%d] ", initiator->target->target_type));
        if (NULL != initiator->target->target_identifier)
        {
            EPGE_DBG((" target identifier[%s] len[%d] ----",
                initiator->target->target_identifier, initiator->target->target_identifier_len));
        }
    }
#endif /* _DEBUG */
}

static URCM_STATUS ConflictItemsCallback(URCM_RESPONSE *urcm_response,
    URCM_CONFLICTED_ITEM *urcm_conflict_items, USHORT no_of_items)
{
    if (NULL != urcm_response && NULL != urcm_response->user_tag)
    {
        EPGE_DBG(("URCM req status : %d, no of items : %d",
                        urcm_response->req_status, no_of_items));
        ((APPURCMGetConflictItemsCb)(urcm_response->user_tag))(urcm_conflict_items, no_of_items);
    }

    return URCM_STATUS_OK;
}

