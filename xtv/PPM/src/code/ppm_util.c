/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : Utility interfaces Implementation
*  File Name           : ppm_util.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : Implementation of PPM Utility interfaces.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "type.h"
#include "device.h"

#include "ucos.h"

#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* cmcf includes */
#include "diag_log.h"
#include "system_common.h"
#include "systemutil_common.h"
#include "systemutil_thread.h"

/* API includes */
#include "apitype.h"
#include "content_util.h"
#include "apippm.h"
#include "locator.h"
#ifdef ENABLE_PPVR_SUPPORT
#include "dp_db_planner.h"
#endif
#ifdef ENABLE_NOTIFICATION_SERVICES_SUPPORT
#include "cdvr_notification_hdl_tb.h"
#endif /* ENABLE_NOTIFICATION_SERVICES_SUPPORT */

/* PPM Internal Includes */
#include "ppm_internal.h"
#include "ppm_mem.h"
#include "ppm_dp.h"
#include "ppm_util.h"
#include "ppm_param.h"
#include "ppm_local_agent.h"
#include "ppm_log.h"


/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

/* @breif : add anew node to PPM param list */
static PPM_INT_STATUS PPM_UTIL_PARAM_LIST_AddNode(
                                PPM_INT_PARAM_LIST            **head,
                                PPM_INT_PARAM_LIST            **node);

/* @breif : Identifies the target from content identifier and sets with PPM params */
static PPM_INT_STATUS SetTargetTypeFromContentID(PPM_INT_PARAMS *int_param);

/* @breif : Identifies target type any mapping and sets with PPM params */
static PPM_INT_STATUS SetResolvedTargetTypeForAny(PPM_INT_PARAMS *int_param);

#ifdef USE_OSAL_INTERFACE_API
static OSAL_MUTEX gs_pst_ppm_mutex = 0;
#else
static SYSTEMUTIL_THR_Mutex_t f_ppm_util_mutex = SYSTEMUTIL_THR_MUTEX_INITIALIZER;
#endif

/* Function Definitions */
/******************************************************************************
*
*  Function Name : PPM_UTIL_CreateMutex
*
******************************************************************************/
/*!
*  \brief         This is Registration of Client with PPM library. Before making
*                 any PPM request client must register. And the registered handle
*                 should be passed to all the PPM request.
*
*  \param[in]     client_name - Name of the client only used for debugging purposes
*  \param[out]    client_handle - The registered Client handle will be returned from
*                                 PPM as output parameter
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_UTIL_CreateMutex(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
#ifdef USE_OSAL_INTERFACE_API
     OSAL_STATUS osal_status = OSAL_STATUS_ERROR;

     osal_status = OSAL_CreateMutex(&gs_pst_ppm_mutex,NULL);
    if (osal_status == OSAL_STATUS_OK)
    {
        int_status = PPM_INT_STATUS_OK;
    }
#else
#ifndef CDI
    SYSTEM_STATUS sysutil_status = SYSTEMUTIL_STATUS_FAILED;

    sysutil_status = SYSTEMUTIL_THR_MutexInit(&f_ppm_util_mutex, NULL, NULL);

    if (SYSTEMUTIL_STATUS_OK == sysutil_status)
#endif /* CDI */
    {
        int_status = PPM_INT_STATUS_OK;
    }
#endif

    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_UTIL_LockMutex
******************************************************************************/
/*!
*  \brief         This is Registration of Client with PPM library. Before making
*                 any PPM request client must register. And the registered handle
*                 should be passed to all the PPM request.
*
*  \param[in]     client_name - Name of the client only used for debugging purposes
*  \param[out]    client_handle - The registered Client handle will be returned from
*                                 PPM as output parameter
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_UTIL_LockMutex(void)
{
    PPM_API_STATUS int_status = PPM_API_STATUS_NOT_OK;
#ifndef USE_OSAL_INTERFACE_API
    SYSTEM_STATUS sysutil_status = SYSTEMUTIL_STATUS_FAILED;
#else
     OSAL_STATUS osal_status = OSAL_STATUS_ERROR;
#endif

#ifdef USE_OSAL_INTERFACE_API
        osal_status = OSAL_LOCK_MUTEX(gs_pst_ppm_mutex);
        if (OSAL_STATUS_OK == osal_status)
        {
            int_status = PPM_API_STATUS_OK;
        }
#else
    if ((OSGetTaskID() == f_ppm_util_mutex.task_id)
        && (f_ppm_util_mutex.locked_count!=0))
    {
        f_ppm_util_mutex.locked_count = f_ppm_util_mutex.locked_count + 1 ;
        sysutil_status = SYSTEMUTIL_STATUS_OK;
    }
    else
    {
        sysutil_status = SYSTEMUTIL_THR_MutexLock(&f_ppm_util_mutex);
        f_ppm_util_mutex.locked_count = 1;
        f_ppm_util_mutex.task_id = OSGetTaskID();
    }
    if (SYSTEMUTIL_STATUS_OK == sysutil_status)
    {
        int_status = PPM_API_STATUS_OK;
    }

#endif
    return(int_status);
}


/******************************************************************************
*
*  Function Name : PPM_UTIL_UnlockMutex
*
******************************************************************************/
/*!
*  \brief         This is Registration of Client with PPM library. Before making
*                 any PPM request client must register. And the registered handle
*                 should be passed to all the PPM request.
*
*  \param[in]     client_name - Name of the client only used for debugging purposes
*  \param[out]    client_handle - The registered Client handle will be returned from
*                                 PPM as output parameter
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_STATUS PPM_UTIL_UnlockMutex(void)
{
    PPM_API_STATUS int_status = PPM_API_STATUS_NOT_OK;
#ifndef USE_OSAL_INTERFACE_API
    SYSTEM_STATUS sysutil_status = SYSTEMUTIL_STATUS_FAILED;
    bool is_already_unlocked = false;
#else
    OSAL_STATUS osal_status = OSAL_STATUS_ERROR;
#endif

    PPM_DECLARE_FUNCTION(("PPM_UTIL_UnlockMutex"));
#ifdef USE_OSAL_INTERFACE_API

    osal_status = OSAL_UNLOCK_MUTEX(gs_pst_ppm_mutex);
    if (osal_status == OSAL_STATUS_OK)
    {
         int_status = PPM_API_STATUS_OK;
    }

#else
    if (OSGetTaskID() == f_ppm_util_mutex.task_id)
    {
        /* This is error handling case if PPM_UTIL_UnlockMutex, is called
           multiple times for single mutex lock */
        if (f_ppm_util_mutex.locked_count > 0)
        {
            f_ppm_util_mutex.locked_count = f_ppm_util_mutex.locked_count - 1;
            sysutil_status = SYSTEMUTIL_STATUS_OK;
        }
        else
        {
            /* Mutex is already unlocked */
            is_already_unlocked = true;
            PPM_LOG_ERROR(("Mutex is already unlocked from given task"));
        }
    }

    if ((0 == f_ppm_util_mutex.locked_count) && (!(is_already_unlocked)))
    {
        f_ppm_util_mutex.task_id = 0;
        sysutil_status = SYSTEMUTIL_THR_MutexUnlock(&f_ppm_util_mutex);
    }

    if (SYSTEMUTIL_STATUS_OK == sysutil_status)
    {
        int_status = PPM_API_STATUS_OK;
    }

#endif
    return(int_status);
}

/******************************************************************************
*
*  Function Name : PPM_UTIL_DestroyMutex
*
******************************************************************************/
/*!
*  \brief         This is Registration of Client with PPM library. Before making
*                 any PPM request client must register. And the registered handle
*                 should be passed to all the PPM request.
*
*  \param[in]     client_name - Name of the client only used for debugging purposes
*  \param[out]    client_handle - The registered Client handle will be returned from
*                                 PPM as output parameter
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_UTIL_DestroyMutex(void)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
#ifdef USE_OSAL_INTERFACE_API
    OSAL_STATUS osal_status = OSAL_STATUS_ERROR;

    osal_status = OSAL_DestroyMutex(gs_pst_ppm_mutex);
    if (osal_status == OSAL_STATUS_OK)
    {
         int_status = PPM_API_STATUS_OK;
    }
#else
#ifndef CDI
    SYSTEM_STATUS sysutil_status = SYSTEMUTIL_STATUS_FAILED;

    sysutil_status = SYSTEMUTIL_THR_MutexDestroy(&f_ppm_util_mutex);

    if (SYSTEMUTIL_STATUS_OK == sysutil_status)
#endif /* CDI */
    {
        int_status = PPM_INT_STATUS_OK;
    }
#endif
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_UTIL_GenerateUniqueHandle
******************************************************************************/
/*!
*  \brief         This is Registration of Client with PPM library. Before making
*                 any PPM request client must register. And the registered handle
*                 should be passed to all the PPM request.
*
*  \param[in]     client_name - Name of the client only used for debugging purposes
*  \param[out]    client_handle - The registered Client handle will be returned from
*                                 PPM as output parameter
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_API_CLIENT_HANDLE PPM_UTIL_GenerateUniqueHandle(void)
{
    /* static to make sure that a unique handle is created every time */
    static uint32_t f_ppm_handle_counter = 0U;

    PPM_DECLARE_FUNCTION(("PPM_UTIL_GenerateUniqueHandle"));
    PPM_LOG_FN_ENTRY();

    ++f_ppm_handle_counter;

    if (0 == f_ppm_handle_counter)
    {
        ++f_ppm_handle_counter;
    }
    else if (0xFFFFFFFFU == f_ppm_handle_counter)
    {
        f_ppm_handle_counter += 2;
    }

    PPM_LOG_RETURN(("unique_handle = %x", f_ppm_handle_counter));
    return (f_ppm_handle_counter);
}

/******************************************************************************
*  Function Name : Map2PPM_TargetType
******************************************************************************/
/*!
*  \brief         Map Content origin / source to PPM target type. In case if target
*                 type is not set in request params, it is read from the content
*                 identifier itself.
*
*  \param[in]     origin_type - Content identifier origin type, read by
*                               content UTIL.
*  \param[out]    target_type - PPM target type, corresponding to origin type.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS Map2PPM_TargetType(
                                CU_CONTENT_SOURCE               origin_type,
                                PPM_API_TARGET_TYPE            *target_type)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("Map2PPM_TargetType"));
    PPM_LOG_FN_ENTRY();

    switch (origin_type)
    {
     case CU_CONTENT_SOURCE_INVALID:
     case CU_CONTENT_SOURCE_MAX:
     case CU_CONTENT_SOURCE_LOCAL:
     case CU_CONTENT_SOURCE_DEVICE:
        *target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
        break;

    case CU_CONTENT_SOURCE_MRDVR:
        *target_type = PPM_API_TARGET_TYPE_HOMENETWORK_PVR;
        break;

    case CU_CONTENT_SOURCE_CMDC:
    case CU_CONTENT_SOURCE_PPS:
        *target_type = PPM_API_TARGET_TYPE_NPVR;
        break;

    /* CU_CONTENT_SOURCE_HN is non NDS devices, so can't be mapped to any target type*/
    case CU_CONTENT_SOURCE_HN:
    default:
        int_status = PPM_INT_STATUS_NOT_OK;
        PPM_LOG_ERROR(("INVALID target type"));
        break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_UTIL_RunExecPrerequisits
******************************************************************************/
/*!
*  \brief         Checks that are carried out on PPM params before executing
*                 PPM request.
*
*  \param[in_out] int_params_list - PPM param list.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_UTIL_RunExecPrerequisits(
                                PPM_INT_PARAM_LIST             *int_params_list)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_INT_PARAM_LIST *temp_param_list = int_params_list;
    PPM_INT_PARAMS *temp_int_param = NULL;

    PPM_DECLARE_FUNCTION(("PPM_UTIL_RunExecPrerequisits"));
    PPM_LOG_FN_ENTRY();

    if (NULL == int_params_list)
    {
        /* None of the request params are set */
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }

    while (temp_param_list != NULL)
    {
        temp_int_param = temp_param_list->int_params;

        /* If target type is not set, read from content identifier */
        if (!PPM_PMASK_CHECK(temp_int_param->pmask,
                             PPM_API_PARAMETER_TYPE_TARGET_TYPE))
        {
            int_status = SetTargetTypeFromContentID(temp_int_param);
        }
        else if (PPM_API_TARGET_TYPE_ANY == temp_int_param->target_type)
        {
            int_status = SetResolvedTargetTypeForAny(temp_int_param);
        }
        else
        {
            /* Do nothing */
        }
        temp_param_list = temp_param_list->next;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_UTIL_GetRequest_CountByTarget
******************************************************************************/
/*!
*  \brief         Get request count for given traget type.
*
*  \param[in]     int_param_list - PPM param list.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
uint32_t PPM_UTIL_GetRequest_CountByTarget(
                                PPM_INT_PARAM_LIST             *int_param_list,
                                PPM_API_TARGET_TYPE             target_type)
{
    uint32_t count = 0;
    PPM_INT_PARAM_LIST *temp_param_list = int_param_list;

    PPM_DECLARE_FUNCTION(("PPM_UTIL_GetRequest_CountByTarget"));
    PPM_LOG_FN_ENTRY();

    while (NULL != temp_param_list)
    {
        if ((NULL != temp_param_list->int_params)
            && (temp_param_list->int_params->target_type == target_type))
        {
            count++;
        }
        temp_param_list = temp_param_list->next;
    }

    PPM_LOG_RETURN(("count = [%d]", count));
    return count;
}

/******************************************************************************
*  Function Name : PPM_UTIL_GetRequest_ParamsByTarget
******************************************************************************/
/*!
*  \brief         Get request params for given target, as double pointer array.
*
*  \param[in]     int_param_list - PPM param list.
*  \param[in]     target_type    - Target type for request.
*  \param[out]    int_params     - PPM param array (as double pointer array).
*  \param[in]     count_in       - Length / size of array.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_UTIL_GetRequest_ParamsByTarget(
                                PPM_INT_PARAM_LIST             *int_param_list,
                                PPM_API_TARGET_TYPE             target_type,
                                PPM_INT_PARAMS_ARR              int_params[],
                                uint32_t                        count_in)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t count = 0;
    PPM_INT_PARAM_LIST
        *temp_param_list = int_param_list;

    PPM_DECLARE_FUNCTION(("PPM_UTIL_GetRequest_ParamsByTarget"));
    PPM_LOG_FN_ENTRY();

    while (NULL != temp_param_list)
    {
        if ((NULL != temp_param_list->int_params)
            && (temp_param_list->int_params->target_type == target_type))
        {
            int_params[count++] = temp_param_list->int_params;
        }
        temp_param_list = temp_param_list->next;
    }

    if (count == count_in)
    {
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_UTIL_StringCopy
******************************************************************************/
/*!
*  \brief         Create and copy string (strdup).
*
*  \param[in]     src_string - source string.
*  \param[out]    p_dest_string - destination string.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_UTIL_StringCopy(uint8_t *src_string, uint8_t **p_dest_string)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint16_t str_len = 0U;
    uint8_t *temp_str = NULL;

    PPM_DECLARE_FUNCTION(("PPM_CreateClientInstance"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != src_string) &&
        (NULL != p_dest_string))
    {
        str_len = strlen((char *)src_string);
        temp_str = PPM_Malloc(str_len+1U);

        if (NULL != temp_str)
        {
            memcpy(temp_str, src_string, str_len);
            temp_str[str_len] = '\0';
            int_status = PPM_INT_STATUS_OK;
            *p_dest_string = temp_str;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_UTIL_GetUpdateMask
******************************************************************************/
/*!
*  \brief         For a update request, get update operations as mask.
*
*  \param[in]     int_params   - PPM params.
*  \param[out]    update_mask  - update operation type as mask.
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_UTIL_GetUpdateMask(
                                PPM_INT_PARAMS                 *int_params,
                                uint32_t                       *update_mask)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_UTIL_GetUpdateMask"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == update_mask))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }

    if (PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE))
    {
        *update_mask |= PPM_UPDATE_MASK_BOOKING;
    }

    if (NULL != int_params->common_params)
    {
        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_LOCK_OPTION))
        {
            *update_mask |= PPM_UPDATE_MASK_LOCK_FLAG;
        }

        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_KEEP_OPTION))
        {
            *update_mask |= PPM_UPDATE_MASK_KEEP_FLAG;
        }

        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_VIEWED_STATUS))
        {
            *update_mask |= PPM_UPDATE_MASK_VIEW_STATUS;
        }

        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION))
        {
            *update_mask |= PPM_UPDATE_MASK_AUTOTUNE_OPTION;
        }

        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION))
        {
            *update_mask |= PPM_UPDATE_MASK_LAST_VIEW_POS;
        }

        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_COLLECTION_TITLE))
        {
            *update_mask |= PPM_UPDATE_MASK_COLLECTION_TITLE;
        }

        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_COLLECTION_MAX_EVENTS))
        {
            *update_mask |= PPM_UPDATE_MASK_MAX_EVENTS;
        }

        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_PURCHASE_INFO))
        {
            *update_mask |= PPM_UPDATE_MASK_PURCHASE_INFO;
        }

        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA))
        {
            *update_mask |= PPM_UPDATE_MASK_PURCHASE_AUX_DATA;
        }
    }

    if (PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_BOOKMARK_INFO))
    {
        *update_mask |= PPM_UPDATE_MASK_BOOKMARK_INFO;
    }

    if (PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED))
    {
        *update_mask |= PPM_UPDATE_MASK_REMINDER_ACCEPTED;
    }

    if (PPM_PMASK_CHECK(int_params->pmask,
                        PPM_API_PARAMETER_TYPE_QUEUE_POS_CHANGE))
    {
        *update_mask |= PPM_UPDATE_QUEUE_POS_VALUE;
    }

    PPM_LOG_RETURN(("update_mask = [0x%X] status = [%d]", *update_mask,
                    int_status));

    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_UTIL_PARAM_LIST_GetNodeByItemID
******************************************************************************/
/*!
*  \brief         Retrieve the param node in list given the item_id.
*
*  \param[in]     int_params   - PPM params.
*  \param[out]    update_mask  - update operation type as mask.
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_UTIL_PARAM_LIST_GetNodeByItemID(
                                uint32_t                        item_id,
                                PPM_INT_PARAM_LIST            **head,
                                PPM_INT_PARAM_LIST            **node)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    bool found = false;
    PPM_INT_PARAM_LIST *temp_node = NULL;

    PPM_DECLARE_FUNCTION(("PPM_UTIL_PARAM_LIST_GetNodeByItemID"));
    PPM_LOG_FN_ENTRY();

    temp_node = *head;
    /* check if node already exists for given item_id */
    if (NULL != temp_node)
    {
        do {
            if (temp_node->item_id == item_id)
            {
                PPM_LOG_INFO(("Found node with item_id = %d", item_id));
                found = true;
                int_status = PPM_INT_STATUS_OK;
                *node = temp_node;
                break;
            }
            temp_node = temp_node->next;
        } while (NULL != temp_node);
    }

    /* if node does not exists, create a new node */
    if (found == false)
    {
        int_status = PPM_UTIL_PARAM_LIST_AddNode(head, node);
        /* assign item_id to node */
        (*node)->item_id = item_id;
    }

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/* @breif : add anew node to PPM param list */
static PPM_INT_STATUS PPM_UTIL_PARAM_LIST_AddNode(
                                PPM_INT_PARAM_LIST            **head,
                                PPM_INT_PARAM_LIST            **node)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_INT_PARAM_LIST *new_node = NULL;
    PPM_INT_PARAM_LIST *temp_node = NULL;

    PPM_DECLARE_FUNCTION(("PPM_UTIL_PARAM_LIST_AddNode"));
    PPM_LOG_FN_ENTRY();

    new_node = PPM_Malloc(sizeof(PPM_INT_PARAM_LIST));
    new_node->next = NULL;

    if (NULL != new_node)
    {
        if (NULL == *head)
        {
            /* This is the first node */
            *head = new_node;
            int_status = PPM_INT_STATUS_OK;
        }
        else
        {
            temp_node = *head;
            while (NULL != temp_node->next)
            {
                temp_node = temp_node->next;
            }
            temp_node->next = new_node;
        }
        int_status = PPM_INT_STATUS_OK;
    }

    if (PPM_INT_STATUS_OK == int_status)
    {
        *node = new_node;
    }

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

static PPM_INT_STATUS SetTargetTypeFromContentID(PPM_INT_PARAMS *int_param)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    CU_CONTENT_SOURCE origin_type = CU_CONTENT_SOURCE_LOCAL;

    PPM_DECLARE_FUNCTION(("PPM_UTIL_PARAM_LIST_AddNode"));
    PPM_LOG_FN_ENTRY();

    do
    {
        /* 1. Check if content identifier is set */
        if (!PPM_PMASK_CHECK(int_param->pmask,
                             PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER))
        {
            /* 1.1 Content identifier, and target not set invalid request
                    param */
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Content identifier not set"));
            break;
        }
        /* 2. Get origin type from content identifier */
        else if (OK !=
                 CU_GetContentSource(int_param->content_identifier,
                                     &origin_type))
        {
            PPM_LOG_ERROR(("Unable to read origin for content"));
            int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }
        /* 3. Map origin type to PPM target type */
        else if (PPM_INT_STATUS_OK !=
                 Map2PPM_TargetType(origin_type, &(int_param->target_type)))
        {
            PPM_LOG_ERROR(("Unable to map origin to PPM Target type"));
            int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }
        else
        {
            int_status = PPM_INT_STATUS_OK;
            /* do nothing */
        }
    } while (0);

    PPM_LOG_FN_EXIT((int_status));
    return int_status;
}

/* @breif : Finds the target for target type ANY and sets with PPM params */
static PPM_INT_STATUS SetResolvedTargetTypeForAny(PPM_INT_PARAMS *int_param)
{
#ifdef ENABLE_NPVR_SUPPORT
#ifdef ENABLE_PPVR_SUPPORT
    DBP_CONTENT_ELEMENT result = INITIALIZE_DBP_CONTENT_ELEMENT;
    DBP_CONTENT_PROPERTY ppvr_res_content[] = {{EMD_PLANNER_PROP_CONTENT_ORIGIN_TYPE}};
    ULONG source = CU_CONTENT_SOURCE_INVALID;
    uint32_t prog_id = DBP_INVALID_PROGRAM_ID;
    CU_CONTENT_TYPE  type = CU_CONTENT_TYPE_INVALID;
#endif
#endif

    PPM_DECLARE_FUNCTION(("SetResolvedTargetTypeForAny"));
    PPM_LOG_FN_ENTRY();

#ifdef ENABLE_NPVR_SUPPORT
    switch (int_param->request_type)
    {
        case PPM_API_REQUEST_OPERATION_TYPE_ADD:
            if ((NULL != int_param->req_params.add) &&
                (PPM_API_BOOKING_TYPE_REMIND != int_param->req_params.add->booking_type))
            {
                int_param->target_type = PPM_API_TARGET_TYPE_NPVR;
            }
            else
            {
                int_param->target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
            }
            break;

        case PPM_API_REQUEST_OPERATION_TYPE_CANCEL:
        case PPM_API_REQUEST_OPERATION_TYPE_UPDATE:
#ifdef ENABLE_PPVR_SUPPORT
            CU_GetContentType(int_param->content_identifier, &type);

            /*
             * content identifier which will be geting from application could
             * be DVB locator (from PF banner, Event list screen)/XTV event locator(from Planner).
             * If it is XTV then content identifier itself have the XTV content source,
             * else getting XTV content source type from Planner DB.
             */
            if (CU_CONTENT_TYPE_PVR == type)
            {
                CU_GetContentSource(int_param->content_identifier, (CU_CONTENT_SOURCE *)&source);
            }
            else
            {
                PPM_DP_GetProgIDFromReqParams(int_param, &prog_id);
                if (DBP_INVALID_PROGRAM_ID != prog_id)
                {
                    result.num_of_properties = sizeof(ppvr_res_content)/sizeof(DBP_CONTENT_PROPERTY);
                    result.content_property =  &ppvr_res_content[0];
                    DBP_GetContentProperties(prog_id, &result);
                    source = ppvr_res_content[0].property_value.integer_value;
                }
            }

            if (CU_CONTENT_SOURCE_PPS == source)
            {
                int_param->target_type = PPM_API_TARGET_TYPE_NPVR;
            }
            else if (CU_CONTENT_SOURCE_LOCAL == source)
            {
                int_param->target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
            }
#else
            int_param->target_type = PPM_API_TARGET_TYPE_NPVR;
#endif
            break;
/*Fetch is supported only for PPS as of now and this needs to be re-looked for local PVR*/
        case PPM_API_REQUEST_OPERATION_TYPE_FETCH:
            {
                int_param->target_type = PPM_API_TARGET_TYPE_NPVR;
            }
            break;
        default:
            break;
    }
#else
    int_param->target_type = PPM_API_TARGET_TYPE_LOCAL_PVR;
#endif /* ENABLE_NPVR_SUPPORT */

    PPM_LOG_FN_EXIT((PPM_INT_STATUS_OK));

    return PPM_INT_STATUS_OK;
}

/******************************************************************************
*  Function Name : PPM_UTIL_DeleteDVRContent
******************************************************************************/
/*!
*  \brief         Delete by program ID only in SQLDB
*
*  \param[in]     program_id
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_UTIL_DeleteDVRContent(ULONG program_id)
{
    DBP_CONTENT_PROPERTY content_property = INITIALIZE_DBP_CONTENT_PROPERTY;
    DBP_CONTENT_ELEMENT content_element = INITIALIZE_DBP_CONTENT_ELEMENT;
    SYSTEM_STATUS sstatus = SYSTEM_STATUS_NOT_OK;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_UTIL_DeleteDVRContent"));
    PPM_LOG_FN_ENTRY();

    content_element.content_property = &content_property;

    DBP_UPDATE_INT_CONTENT_PROP(content_element.content_property,
                                EMD_PLANNER_PROP_PROGRAMID,
                                program_id,
                                content_element.num_of_properties);

    sstatus = DBP_DeleteDVRContent(&content_element, NULL);

    int_status = SYSTEM_STATUS_TO_PPM_INT_STATUS(sstatus);

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_DP_UTIL_CreatePPS_PVRCI
******************************************************************************/
/*!
*  \brief         Create PVR content identifier given program id and PPS uri.
*
*  \param[in]     uri - uri received from PPS catalog item.
*  \param[in]     prog_id - program id of the event.
*  \param[out]    content_identifier - content identifier that is created by
*                                      using program id and content_identifier.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure.
*
******************************************************************************/
PPM_INT_STATUS PPM_DP_UTIL_CreatePPS_PVRCI(
                                uint8_t                        *uri,
                                uint32_t                        prog_id,
                                uint8_t                        *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    CU_PPS_CONTENT_REF pps_content = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_DP_UTIL_CreatePPS_PVRCI"));
    PPM_LOG_FN_ENTRY();

    pps_content.prog_id_ref = (unsigned long *)&prog_id;
    pps_content.uri = uri;

    if (OK !=
        CU_CreateContentIdentifier(CU_CONTENT_SOURCE_PPS, CU_CONTENT_TYPE_PVR,
                                   &pps_content, content_identifier,
                                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN))
    {
        int_status = PPM_INT_STATUS_NOT_OK;
        PPM_LOG_ERROR(("Failed to create CI for PPS content uri = [%s]", uri));
    }

    PPM_LOG_FN_EXIT((int_status));
    return (int_status);
}

/* @brief : Get program id for given IP locator */
PPM_INT_STATUS PPM_DP_UTIL_GetProgIDFromIpProgID(_in_ ULONG ip_prog_id,
                                                _out_ ULONG *program_id)
{
    PPM_INT_STATUS              int_status      = PPM_INT_STATUS_NOT_OK;
#ifdef ENABLE_PPVR_SUPPORT
    DBP_CONTENT_REQUEST         content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    DBP_CONTENT_RESULT          content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    EMD_PLANNER_PROP            pvr_prop_id     = EMD_PLANNER_PROP_PROGRAMID;
    DBP_CONTENT_PROPERTY        ppvr_property[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_RES_PROP_VALUE  ppvr_result_prop = INITIALIZE_DBP_CONTENT_RES_PROP_VALUE;
    DBP_CONTENT_ELEMENT         filter_content_element = INITIALIZE_DBP_CONTENT_ELEMENT;

    PPM_DECLARE_FUNCTION(("PPM_DP_UTIL_GetProgIDFromIpLocator"));
    PPM_LOG_FN_ENTRY();

    if (NULL != program_id)
    {
        *program_id = DBP_INVALID_PROGRAM_ID;

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = sizeof(pvr_prop_id)/sizeof(EMD_PLANNER_PROP);
        content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id;

        /* Initialize the filter properties */
        filter_content_element.content_property = &ppvr_property[0];
        DBP_UPDATE_INT_CONTENT_PROP(filter_content_element.content_property,
            EMD_PLANNER_PROP_IP_PROGRAM_ID, ip_prog_id, filter_content_element.num_of_properties);

        content_request.filter_content = filter_content_element;

        /* Sort as NONE and Index to begin with as Zero. */
        content_request.num_of_req_results = 1;

        /* Initialize the result properties */
        ppvr_result_prop.integer_value = program_id;
        content_result.content_res_props = &ppvr_result_prop;

        if (SYSTEM_STATUS_IS_OK(DBP_GetContent(&content_request, &content_result)))
        {
            int_status = PPM_INT_STATUS_OK;
            PPM_LOG_INFO(("program_id[%lu]", *program_id));
        }
    }

    PPM_LOG_FN_EXIT((int_status));
#endif
    return (int_status);
}

