/*
    Copyright (c) NDS Limited 2005

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

#include <string.h>

#include "captrans_common.h"
#include "captrans_private_common.h"
#include "captrans_config.h"
#include "captrans_control.h"
#include "captrans_input.h"
#include "captrans_monitor.h"
#include "captrans_itc.h"
#include "captrans_input_if.h"
#include "diag_log.h"
#include "ipc_common.h"
#include "svm_captrans_esdecode.h"
#include "systemitc_api.h"
#include "captrans_output.h"
#include "captrans_output_private.h"

PRIVATE SYSTEM_STATUS OUTPUT_AddDataInList(SYSTEMUTIL_DLIST_List_t list, void *p_object_data);
PRIVATE int32_t UTILS_matchHandleInOutput(const void *data, const void *key);

PRIVATE SYSTEM_STATUS OUTPUT_MakeHandle(void *data, uint32_t *handle);
PRIVATE SYSTEM_STATUS OUTPUT_DeleteHandle(uint32_t handle);
PRIVATE SYSTEM_STATUS OUTPUT_GetObject(uint32_t handle, void **object_data);
PRIVATE SYSTEM_STATUS OUTPUT_SetObject(uint32_t handle, void *object_data);
PRIVATE SYSTEM_STATUS OUTPUT_GetRefCount(uint32_t handle, uint32_t *ref_count);

PRIVATE SYSTEM_STATUS OUTPUT_UpdateRef_Drop(uint32_t handle);
PRIVATE SYSTEM_STATUS OUTPUT_UpdateRef_Add(uint32_t handle);

PRIVATE void OUTPUT_destroyObjectNode(SYSTEMUTIL_DLIST_List_t list,
                              SYSTEMUTIL_DLIST_ListNode_t lnode,
                              void *context);
PRIVATE void OUTPUT_destroySpanNode(SYSTEMUTIL_DLIST_List_t list,
                            SYSTEMUTIL_DLIST_ListNode_t lnode,
                            void *context);

/**  @brief Append a piece of data in the given list.
  */
PRIVATE SYSTEM_STATUS OUTPUT_AddDataInList(SYSTEMUTIL_DLIST_List_t list,
                                           void *p_object_data)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL; /* Systemutil node is actaully a pointer. */

    DIAG_DECLARE_FUNCTION("OUTPUT_AddDataNode");

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeCreate(&node,
                                                    g_captrans_utils_ctx,
                                                    p_object_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_DLIST_NodeCreate() failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Append(list, node)))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_DLIST_Append() failed."));
    }
    else
    {
        status = CAPTRANS_STATUS_OK;
    }

    return status;
}

/**  @brief Callback that checks whether we have a mtached node in a list
  */
PRIVATE int32_t UTILS_matchHandleInOutput(const void *data, const void *key)
{
    int32_t ret = -1;
    CAPTRANS_OUTPUT_ObjectData *p_object_data = (CAPTRANS_OUTPUT_ObjectData*)data;

    if (p_object_data->handle == *(uint32_t*)key)
    {
        ret = 0;
    }

    return ret;
}

/**  @brief Make a handle for the given pointer.
  */
PRIVATE SYSTEM_STATUS OUTPUT_MakeHandle(void *data, uint32_t *handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_Handle output_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_Data *p_output_object = NULL;
    SYSTEMUTIL_DLIST_List_t list = NULL;
    bool do_add_list = false;
    CAPTRANS_OUTPUT_ObjectData *p_object_data = data;

    DIAG_DECLARE_FUNCTION("OUTPUT_MakeHandle");

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_Create(g_captrans_utils_hdl_client_id,
                                                   data,
                                                   handle)))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_Create() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    switch (p_object_data->type)
    {
        case CAPTRANS_DATA_TYPE_OUTPUT:
            DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("Data type: CAPTRANS_DATA_TYPE_OUTPUT"));
            do_add_list = false;
            break;

        case CAPTRANS_DATA_TYPE_OUTPUT_FONT:
            DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("Data type: CAPTRANS_DATA_TYPE_OUTPUT_FONT"));
            output_handle = p_object_data->output_handle;

            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(output_handle, (void **)&p_output_object)))
            {
                DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed with handle %#x.", output_handle));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else
            {
                list = p_output_object->font_list;
                DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("dlist %#x", list));
                do_add_list = true;
            }
            break;

        case CAPTRANS_DATA_TYPE_OUTPUT_STYLE:
            DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("Data type: CAPTRANS_DATA_TYPE_OUTPUT_STYLE"));
            output_handle = p_object_data->output_handle;

            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(output_handle, (void **)&p_output_object)))
            {
                DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed with handle %#x.", output_handle));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else
            {
                list = p_output_object->style_list;
                do_add_list = true;
            }
            break;
        case CAPTRANS_DATA_TYPE_OUTPUT_REGION:
            DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("Data type: CAPTRANS_DATA_TYPE_OUTPUT_REGION"));
            output_handle = p_object_data->output_handle;
            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(output_handle, (void **)&p_output_object)))
            {
                DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed with handle %#x.", output_handle));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else
            {
                list = p_output_object->region_list;
                do_add_list = true;
            }
            break;
        case CAPTRANS_DATA_TYPE_OUTPUT_CUE:
            DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("Data type: CAPTRANS_DATA_TYPE_OUTPUT_CUE"));
            output_handle = p_object_data->output_handle;

            if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(output_handle, (void **)&p_output_object)))
            {
                DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed with handle %#x.", output_handle));
                status = CAPTRANS_STATUS_NOT_OK;
            }
            else
            {
                list = p_output_object->cue_list;
                do_add_list = true;
            }
            break;
        default:
            DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Unsupported data type: %d.", p_object_data->type));
            status = CAPTRANS_STATUS_NOT_OK;
            break;
    }

    if (true == do_add_list)
    {
        if (!SYSTEM_STATUS_IS_OK(OUTPUT_AddDataInList(list, p_object_data)))
        {
            DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("OUTPUT_AddDataNode() failed."));
            status = CAPTRANS_STATUS_NOT_OK;

            (void)SYSTEMUTIL_HDL_Destroy(*handle);
        }

        (void)SYSTEMUTIL_HDL_UnlockHandle(output_handle);
    }

    return status;
}

/**  @brief Delete the handle and free all resource associated.
  This handle should not be locked!
  */

PRIVATE SYSTEM_STATUS OUTPUT_DeleteHandle(uint32_t handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_Handle output_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_Data *p_output_object = NULL;
    SYSTEMUTIL_DLIST_List_t list = NULL;
    bool do_remove_entry = false;
    SYSTEMUTIL_DLIST_ListNode_t node = NULL;
    CAPTRANS_OUTPUT_ObjectData *p_object_data = NULL;

    DIAG_DECLARE_FUNCTION("OUTPUT_DeleteHandle");

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject(handle, (void**)&p_object_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_Create() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        switch (p_object_data->type)
        {
            case CAPTRANS_DATA_TYPE_OUTPUT:
                DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("Data type: CAPTRANS_DATA_TYPE_OUTPUT"));
                do_remove_entry = false;
                break;

            case CAPTRANS_DATA_TYPE_OUTPUT_FONT:
                DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("Data type: CAPTRANS_DATA_TYPE_OUTPUT_FONT"));
                output_handle = p_object_data->output_handle;

                if (NULL != p_object_data->attributes.font.attribute.family)
                {
                    (void)CAPTRANS_FREE(p_object_data->attributes.font.attribute.family);
                }

                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(output_handle, (void **)&p_output_object)))
                {
                    DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed with handle %#x.", output_handle));
                    status = CAPTRANS_STATUS_NOT_OK;
                }
                else
                {
                    list = p_output_object->font_list;
                    do_remove_entry = true;
                }
                break;

            case CAPTRANS_DATA_TYPE_OUTPUT_STYLE:
                DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("Data type: CAPTRANS_DATA_TYPE_OUTPUT_STYLE"));

                (void)OUTPUT_UpdateRef_Drop(p_object_data->attributes.style.attribute.font_handle);
                (void)OUTPUT_UpdateRef_Drop(p_object_data->attributes.style.attribute.parent_style_handle);

                output_handle = p_object_data->output_handle;

                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(output_handle, (void **)&p_output_object)))
                {
                    DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed with handle %#x.", output_handle));
                    status = CAPTRANS_STATUS_NOT_OK;
                }
                else
                {
                    list = p_output_object->style_list;
                    do_remove_entry = true;
                }
                break;

            case CAPTRANS_DATA_TYPE_OUTPUT_REGION:
                DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("Data type: CAPTRANS_DATA_TYPE_OUTPUT_REGION"));

                if (NULL != p_object_data->attributes.region.attribute.region_id)
                {
                    (void)CAPTRANS_FREE(p_object_data->attributes.region.attribute.region_id);
                }

                if (NULL != p_object_data->attributes.region.utf8_image)
                {
                    (void)CAPTRANS_FREE(p_object_data->attributes.region.utf8_image);
                }

                (void)OUTPUT_UpdateRef_Drop(p_object_data->attributes.region.attribute.style_handle);

                output_handle = p_object_data->output_handle;
                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(output_handle, (void **)&p_output_object)))
                {
                    DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed with handle %#x.", output_handle));
                    status = CAPTRANS_STATUS_NOT_OK;
                }
                else
                {
                    list = p_output_object->region_list;
                    do_remove_entry = true;
                }
                break;

            case CAPTRANS_DATA_TYPE_OUTPUT_CUE:
                DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("Data type: CAPTRANS_DATA_TYPE_OUTPUT_CUE"));
                output_handle = p_object_data->output_handle;

                if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle(output_handle, (void **)&p_output_object)))
                {
                    DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed with handle %#x.", output_handle));
                    status = CAPTRANS_STATUS_NOT_OK;
                }
                else
                {
                    list = p_output_object->cue_list;
                    do_remove_entry = true;
                }
                break;

            default:
                DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Unsupported data type: %d.", p_object_data->type));
                status = CAPTRANS_STATUS_NOT_OK;
                break;
        }


        if (true == do_remove_entry)
        {
            uint32_t result = 0U;
            status = SYSTEMUTIL_DLIST_Count(list, &result);
            node = SYSTEMUTIL_DLIST_Find(list, &handle, UTILS_matchHandleInOutput);
            if (NULL == node)
            {
                DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Handle %#x not found in list of type %d.", handle, p_object_data->type));
            }
            else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Remove(list, node)))
            {
                DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_DLIST_Remove() failed for list of type %d.", p_object_data->type));
            }
            else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_NodeDestroy(node)))
            {
                DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_DLIST_NodeDestroy() failed for list of type %d.", p_object_data->type));
            }
            else
            {
            /* Nothing more needed to be done. */
            }

            (void)SYSTEMUTIL_HDL_UnlockHandle(output_handle);
        }

        (void)CAPTRANS_FREE(p_object_data);
    }

    (void)SYSTEMUTIL_HDL_Destroy(handle);
    return status;
}

/**  @brief Retrieve data from its handle.
  */
PRIVATE SYSTEM_STATUS OUTPUT_GetObject(uint32_t handle, void **object_data)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    DIAG_DECLARE_FUNCTION("OUTPUT_GetDataNode");
    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject(handle, object_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }

    return status;
}

/**  @brief Store data in its handle.
  */
PRIVATE SYSTEM_STATUS OUTPUT_SetObject(uint32_t handle, void *object_data)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    CAPTRANS_IGNORE_UNUSED_PARAM(handle);
    CAPTRANS_IGNORE_UNUSED_PARAM(object_data);

    return status;
}

/**  @brief Retrieve the reference counter of the given handle.
  */
PRIVATE SYSTEM_STATUS OUTPUT_GetRefCount(uint32_t handle, uint32_t *ref_count)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ObjectData *p_object_data = NULL;

    DIAG_DECLARE_FUNCTION("OUTPUT_GetRefCount");

    if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_GetObject(handle, (void**)&p_object_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        *ref_count = p_object_data->ref_count;
        DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("Handle %#x; ref count %d.", handle, *ref_count));
    }

    return status;
}


/**  @brief Decrease the reference counter of the given handle
  */
PRIVATE SYSTEM_STATUS OUTPUT_UpdateRef_Drop(uint32_t handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ObjectData *p_object_data = NULL;
    bool to_delete = false;

    DIAG_DECLARE_FUNCTION("OUTPUT_UpdateRef_Drop");

    if (CAPTRANS_HANDLE_INVALID == handle)
    {
        DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("OUTPUT_UpdateRef_Drop: NULL handle. No ref count will be dropped."));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle((SYSTEMUTIL_HDL_Handle_t)handle, (void **)&p_object_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed with handle %#x.", handle));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        if (0U == p_object_data->ref_count)
        {
            DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("Its ref count is already zero!"));
        }
        else
        {
            p_object_data->ref_count--;
            DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("OUTPUT_UpdateRef_Drop: p_ref_count = %d for handle %#x.", p_object_data->ref_count, handle));

            if (0U == p_object_data->ref_count)
            {
                to_delete = true;
            }

            (void)SYSTEMUTIL_HDL_UnlockHandle(handle);

            if (true == to_delete)
            {
                if (!SYSTEM_STATUS_IS_OK(OUTPUT_DeleteHandle(handle)))
                {
                    DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_DeleteHandle() failed."));
                    status = CAPTRANS_STATUS_NOT_OK;
                }
                else
                {
                    DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("OUTPUT_UpdateRef_Drop: Handle %#x deleted.", handle));
                }
            }
        }
    }

    return status;

}

/**  @brief Increase the reference counter of the given handle.
  */
PRIVATE SYSTEM_STATUS OUTPUT_UpdateRef_Add(uint32_t handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ObjectData *p_object_data = NULL;

    DIAG_DECLARE_FUNCTION("OUTPUT_UpdateRef_Add");

    if (CAPTRANS_HANDLE_INVALID == handle)
    {
        DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("OUTPUT_UpdateRef_Add: NULL handle. No ref count will be added."));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_HDL_LockHandle((SYSTEMUTIL_HDL_Handle_t)handle, (void**)&p_object_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("OUTPUT_UpdateRef_Add: SYSTEMUTIL_HDL_GetObject() failed with handle %#x.", handle));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        p_object_data->ref_count++;
        DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("OUTPUT_UpdateRef_Add: p_ref_count = %d for handle %#x.", p_object_data->ref_count, handle));

        (void)SYSTEMUTIL_HDL_UnlockHandle(handle);
    }

    return status;
}

/**  @brief Delete a node in a given list, free all resource associated.
  */
PRIVATE void OUTPUT_destroyObjectNode(SYSTEMUTIL_DLIST_List_t list,
                                      SYSTEMUTIL_DLIST_ListNode_t lnode,
                                      void *context)
  {
    CAPTRANS_OUTPUT_ObjectData *p_object_data = (CAPTRANS_OUTPUT_ObjectData*)SYSTEMUTIL_DLIST_NodeGet(lnode);

    if (NULL != p_object_data)
    {
        (void)SYSTEMUTIL_HDL_Destroy(p_object_data->handle);
        (void)CAPTRANS_FREE(p_object_data);
    }
    CAPTRANS_IGNORE_UNUSED_PARAM(context);
    CAPTRANS_ARG_COULD_BE_CONST(list);
}

/**  @brief Delete a node in span list.
  */
PRIVATE void OUTPUT_destroySpanNode(SYSTEMUTIL_DLIST_List_t list,
                                    SYSTEMUTIL_DLIST_ListNode_t lnode,
                                    void *context)
{
    CAPTRANS_OUTPUT_Span *p_span_data = (CAPTRANS_OUTPUT_Span*)SYSTEMUTIL_DLIST_NodeGet(lnode);

    if (NULL != p_span_data)
    {
        (void)OUTPUT_UpdateRef_Drop(p_span_data->style_handle);
        (void)CAPTRANS_FREE(p_span_data->utf8_text);
        (void)CAPTRANS_FREE(p_span_data);
    }

    CAPTRANS_IGNORE_UNUSED_PARAM(context);
    CAPTRANS_ARG_COULD_BE_CONST(list);
}

/*===========================================================================*/
/**  @brief Interface that initiate a output.
  *
  *  @param[out] output_handle - output handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_OUTPUT_Init(CAPTRANS_OUTPUT_Handle *output_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_Data *p_ouput_data = NULL;
    CAPTRANS_OUTPUT_FontHandle l_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_Init");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("output_handle %#x.", output_handle));

    if (NULL == output_handle)
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (NULL == (p_ouput_data = CAPTRANS_ALLOC(sizeof(CAPTRANS_OUTPUT_Data))))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to allocate memory."));
    }
    else
    {
        CAPTRANS_MEMSET(p_ouput_data, 0x00, sizeof(CAPTRANS_OUTPUT_Data));
        p_ouput_data->type = CAPTRANS_DATA_TYPE_OUTPUT;

        if (!SYSTEM_STATUS_IS_OK(OUTPUT_MakeHandle((void*)p_ouput_data, (uint32_t*)&l_handle)))
        {
            DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_MakeHandle() failed."));
            (void)CAPTRANS_FREE(p_ouput_data);
            p_ouput_data = NULL;
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&p_ouput_data->font_list,
                                              g_captrans_utils_ctx,
                                              SYSTEMUTIL_DLIST_COUNT_T_MAX)))
        {
            DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to create font list."));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&p_ouput_data->style_list,
                                              g_captrans_utils_ctx,
                                              SYSTEMUTIL_DLIST_COUNT_T_MAX)))
        {
            DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to create style list."));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&p_ouput_data->cue_list,
                                              g_captrans_utils_ctx,
                                              SYSTEMUTIL_DLIST_COUNT_T_MAX)))
        {
            DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to create cue list."));
        }
        else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&p_ouput_data->region_list,
                                              g_captrans_utils_ctx,
                                              SYSTEMUTIL_DLIST_COUNT_T_MAX)))
        {
            DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to create region list."));
        }
        else
        {
            p_ouput_data->handle = l_handle;
            *output_handle = l_handle;
            DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("Output %#x created.", l_handle));
            status = CAPTRANS_STATUS_OK;
        }
    }

    if ((CAPTRANS_STATUS_OK != status) && (p_ouput_data != NULL))
    {
        if (0U != p_ouput_data->font_list)
        {
            (void)SYSTEMUTIL_DLIST_Destroy(p_ouput_data->font_list);
        }

        if (0U != p_ouput_data->style_list)
        {
            (void)SYSTEMUTIL_DLIST_Destroy(p_ouput_data->style_list);
        }

        if (0U != p_ouput_data->cue_list)
        {
            (void)SYSTEMUTIL_DLIST_Destroy(p_ouput_data->cue_list);
        }

        if (0U != p_ouput_data->region_list)
        {
            (void)SYSTEMUTIL_DLIST_Destroy(p_ouput_data->region_list);
        }
        (void)SYSTEMUTIL_HDL_Destroy((uint32_t)l_handle);
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;

}

/*===========================================================================*/
/**  @brief Interface that terminate a output.
  *
  *  @param[out] output_handle - output handle
  *
  *  @return CAPTRANS_STATUS_OK upon successful completion
  *  @return CAPTRANS_STATUS_NOT_OK on any other error.
  */
/*===========================================================================*/
SYSTEM_STATUS CAPTRANS_OUTPUT_Term(CAPTRANS_OUTPUT_Handle output_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_Data *p_ouput_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_Term");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("output_handle %#x.", output_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(output_handle, (void**)&p_ouput_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        (void)SYSTEMUTIL_DLIST_Process(p_ouput_data->font_list, NULL, OUTPUT_destroyObjectNode);
        (void)SYSTEMUTIL_DLIST_DestroyNodes(p_ouput_data->font_list);
        (void)SYSTEMUTIL_DLIST_Destroy(p_ouput_data->font_list);
        (void)SYSTEMUTIL_DLIST_Process(p_ouput_data->style_list, NULL, OUTPUT_destroyObjectNode);
        (void)SYSTEMUTIL_DLIST_DestroyNodes(p_ouput_data->style_list);
        (void)SYSTEMUTIL_DLIST_Destroy(p_ouput_data->style_list);
        (void)SYSTEMUTIL_DLIST_Process(p_ouput_data->cue_list, NULL, OUTPUT_destroyObjectNode);
        (void)SYSTEMUTIL_DLIST_DestroyNodes(p_ouput_data->cue_list);
        (void)SYSTEMUTIL_DLIST_Destroy(p_ouput_data->cue_list);
        (void)SYSTEMUTIL_DLIST_Process(p_ouput_data->region_list, NULL, OUTPUT_destroyObjectNode);
        (void)SYSTEMUTIL_DLIST_DestroyNodes(p_ouput_data->region_list);
        (void)SYSTEMUTIL_DLIST_Destroy(p_ouput_data->region_list);

        (void)OUTPUT_DeleteHandle(output_handle);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Add a font in a given output.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_addFont(CAPTRANS_OUTPUT_Handle output_handle,
                                             CAPTRANS_OUTPUT_FontHandle *font_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_font_data = NULL;
    CAPTRANS_OUTPUT_FontHandle l_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_addFont");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("output_handle %#x; font_handle %#x.", output_handle, font_handle));

    if (NULL == font_handle)
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (NULL == (p_font_data = CAPTRANS_ALLOC(sizeof(CAPTRANS_OUTPUT_ObjectData))))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to allocate memory."));
    }
    else
    {
        CAPTRANS_MEMSET(p_font_data, 0x00, sizeof(CAPTRANS_OUTPUT_ObjectData));
        p_font_data->output_handle = output_handle;
        p_font_data->type = CAPTRANS_DATA_TYPE_OUTPUT_FONT;

        if (!SYSTEM_STATUS_IS_OK(OUTPUT_MakeHandle((void*)p_font_data, (uint32_t*)&l_handle)))
        {
            DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_MakeHandle() failed."));
            (void)CAPTRANS_FREE(p_font_data);
        }
        else if (!SYSTEM_STATUS_IS_OK(OUTPUT_UpdateRef_Add(l_handle)))
        {
            DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_MakeHandle() failed."));
            (void)CAPTRANS_FREE(p_font_data);
            (void)OUTPUT_DeleteHandle(l_handle);
        }
        else
        {
            p_font_data->handle = l_handle;
            *font_handle = l_handle;
            DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("Font handle %#x created for output %#x.", l_handle, output_handle));
            status = CAPTRANS_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Delete a font in a given output
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_removeFont(CAPTRANS_OUTPUT_FontHandle font_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_removeFont");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("font_handle %#x.", font_handle));

    status = OUTPUT_UpdateRef_Drop(font_handle);
    DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief set font attribute
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_setFontAttributes(CAPTRANS_OUTPUT_FontHandle font_handle,
                                                        const CAPTRANS_OUTPUT_ATTRIBUTE_Font *font)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_font_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_setFontAttributes");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("font_handle %#x; font %#x.", font_handle, font));

    if (NULL == font)
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(font_handle, (void**)&p_font_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed."));
    }
    else if (NULL == (p_font_data->attributes.font.attribute.family = CAPTRANS_ALLOC(strlen((const char*)font->family)+1U)))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to allocate memory."));
    }
    else
    {
        CAPTRANS_MEMCPY((uint8_t*)p_font_data->attributes.font.attribute.family, font->family, (strlen((const char*)font->family)+1U));
        p_font_data->attributes.font.attribute.bold = font->bold;
        p_font_data->attributes.font.attribute.font_style = font->font_style;
        p_font_data->attributes.font.attribute.size = font->size;
        p_font_data->attributes.font.attribute.width= font->width;

        (void)OUTPUT_SetObject(font_handle, (void*)p_font_data);

        status = CAPTRANS_STATUS_OK;
    }
    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief get font attribute
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_getFontAttributes(CAPTRANS_OUTPUT_FontHandle font_handle,
                                                        CAPTRANS_OUTPUT_ATTRIBUTE_Font *font)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_font_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_getFontAttributes");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("font_handle %#x; font_handle %#x.", font_handle, font));

    if (NULL == font)
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(font_handle, (void**)&p_font_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed."));
    }
    else
    {
        CAPTRANS_MEMCPY(font, &p_font_data->attributes.font.attribute, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Font));
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Add a style in a given output.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_addStyle(CAPTRANS_OUTPUT_Handle output_handle,
                                               CAPTRANS_OUTPUT_StyleHandle *style_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_style_data = NULL;
    SYSTEMUTIL_HDL_Handle_t l_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_addStyle");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("output_handle %#x; style_handle %#x.", output_handle, style_handle));

    if (NULL == style_handle)
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (NULL == (p_style_data = CAPTRANS_ALLOC(sizeof(CAPTRANS_OUTPUT_ObjectData))))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to allocate memory."));
    }
    else
    {
        CAPTRANS_MEMSET(p_style_data, 0x00, sizeof(CAPTRANS_OUTPUT_ObjectData));
        p_style_data->output_handle = output_handle;
        p_style_data->type = CAPTRANS_DATA_TYPE_OUTPUT_STYLE;

        if (!SYSTEM_STATUS_IS_OK(OUTPUT_MakeHandle((void*)p_style_data, (uint32_t*)&l_handle)))
        {
            DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_MakeHandle() failed."));
            (void)CAPTRANS_FREE(p_style_data);
        }
        else if (!SYSTEM_STATUS_IS_OK(OUTPUT_UpdateRef_Add(l_handle)))
        {
            DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_MakeHandle() failed."));
            (void)CAPTRANS_FREE(p_style_data);
            (void)OUTPUT_DeleteHandle(l_handle);
        }
        else
        {
            p_style_data->handle = l_handle;
            *style_handle = (CAPTRANS_OUTPUT_StyleHandle)l_handle;
            DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("Style handle %#x created for output %#x.", l_handle, output_handle));
            status = CAPTRANS_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Delete a style
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_removeStyle(CAPTRANS_OUTPUT_StyleHandle style_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_removeStyle");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("style_handle %#x.", style_handle));

    status = OUTPUT_UpdateRef_Drop(style_handle);
    DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief set style attribute
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_setStyleAttributes(CAPTRANS_OUTPUT_StyleHandle style_handle,
                                                         const CAPTRANS_OUTPUT_ATTRIBUTE_Style *style)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ObjectData *p_style_data = NULL;
    CAPTRANS_OUTPUT_StyleHandle l_style_handle = CAPTRANS_HANDLE_INVALID;
    CAPTRANS_OUTPUT_FontHandle l_font_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_setStyleAttributes");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("style_handle %#x.", style_handle));

    if (NULL == style)
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(style_handle, (void**)&p_style_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        l_font_handle =  p_style_data->attributes.style.attribute.font_handle;
        l_style_handle =  p_style_data->attributes.style.attribute.parent_style_handle;
        CAPTRANS_MEMCPY((uint8_t*)&p_style_data->attributes.style.attribute, style, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Style));

        DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("l_font_handle %#x, l_style_handle %#x, style->font_handle %#x,  style->parent_style_handle %#x",
                l_font_handle, l_style_handle, style->font_handle,  style->parent_style_handle));

        if (l_font_handle != style->font_handle)
        {
            status = OUTPUT_UpdateRef_Drop(l_font_handle);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);
            status = OUTPUT_UpdateRef_Add(style->font_handle);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);
        }

        if (l_style_handle != style->parent_style_handle)
        {
            status = OUTPUT_UpdateRef_Drop(l_style_handle);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);
            status = OUTPUT_UpdateRef_Add(style->parent_style_handle);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);
        }


        (void)OUTPUT_SetObject(style_handle, (void*)p_style_data);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Get style attributes
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_getStyleAttributes(CAPTRANS_OUTPUT_StyleHandle style_handle,
                                                        CAPTRANS_OUTPUT_ATTRIBUTE_Style *style)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_style_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_getStyleAttributes");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("style_handle %#x.", style_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(style_handle, (void**)&p_style_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        CAPTRANS_MEMCPY(style, &p_style_data->attributes.style.attribute, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Style));
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Add a span in a given cue.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_addSpan(CAPTRANS_OUTPUT_CueHandle cue_handle,
                                             const CAPTRANS_OUTPUT_Span *span)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;
    CAPTRANS_OUTPUT_Span *p_span_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_addSpan");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("cue_handle %#x", cue_handle));

    if  (NULL == span)
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    /* Murphy: Lock it?*/
    else if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_HDL_GetObject() failed."));
    }
    else if (NULL == (p_span_data = CAPTRANS_ALLOC(sizeof(CAPTRANS_OUTPUT_Span))))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to allocate memory."));
    }
    else if (NULL == (p_span_data->utf8_text = CAPTRANS_ALLOC(strlen((const char*)span->utf8_text)+1U))) /* space for '\0' */
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to allocate memory."));
        (void)CAPTRANS_FREE(p_span_data);
    }
    else if (!SYSTEM_STATUS_IS_OK(OUTPUT_AddDataInList(p_cue_data->element_list, (void*)p_span_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_AddDataInList() failed."));
        (void)CAPTRANS_FREE(p_span_data->utf8_text);
        (void)CAPTRANS_FREE(p_span_data);
    }
    else
    {
        p_span_data->style_handle = span->style_handle;
        CAPTRANS_MEMCPY((uint8_t*)p_span_data->utf8_text, span->utf8_text, (strlen((const char*)span->utf8_text)+1U));


        (void)OUTPUT_SetObject(cue_handle, (void**)&p_cue_data);

        /* Murphy: Is it allowed a span does not have a style? */
        status = OUTPUT_UpdateRef_Add(span->style_handle);
        DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);

        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Get the amount of spans in a cue.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_getNumSpans(CAPTRANS_OUTPUT_CueHandle cue_handle,
                                                 uint32_t *num_spans)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;
    uint32_t l_num_spans = 0U;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_getNumSpans");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("cue_handle %#x.", cue_handle));

    if (NULL == num_spans)
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Count(p_cue_data->element_list, &l_num_spans)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_DLIST_Count() failed."));
    }
    else
    {
        *num_spans = l_num_spans;
        DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("There are %d spans in cue %#x.", l_num_spans, cue_handle));

        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Get spans in a cue. The spans will be copied in an array. This array
must be allocated beforhand.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_getSpan(CAPTRANS_OUTPUT_CueHandle cue_handle,
                                             uint32_t num_spans,
                                             CAPTRANS_OUTPUT_Span *spans)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_getSpan");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("cue_handle %#x; num_spans %d, spans %#x.", cue_handle, spans));

    if ((NULL == spans) || (0U == num_spans))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        SYSTEMUTIL_DLIST_ListNode_t node = NULL;
        CAPTRANS_OUTPUT_Span *p_span_data = NULL;
        uint32_t i;

        for (i = 0U; i < num_spans; i++)
        {
            if (NULL == node)
            {
                node = SYSTEMUTIL_DLIST_First(p_cue_data->element_list);
            }
            else
            {
                node = SYSTEMUTIL_DLIST_Next(p_cue_data->element_list, node);
            }

            if (NULL == node)
            {
                DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Get a invalid span node (#%d) in cue %#x", i, cue_handle));
                break;
            }
            else
            {
                p_span_data = (CAPTRANS_OUTPUT_Span*)SYSTEMUTIL_DLIST_NodeGet(node);
                CAPTRANS_MEMCPY(&spans[i], p_span_data, sizeof(CAPTRANS_OUTPUT_Span));
            }
        }

        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}


/**  @brief Add cue in a given output. Set the cue attributes at the same time.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_addCue(CAPTRANS_OUTPUT_Handle output_handle,
                                             const CAPTRANS_OUTPUT_ATTRIBUTE_Cue *cue,
                                             CAPTRANS_OUTPUT_CueHandle *cue_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;
    CAPTRANS_OUTPUT_CueHandle l_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_addCue");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("output_handle %#x; cue_handle %#x.", output_handle, cue_handle));

    if (NULL == cue_handle)
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (NULL == (p_cue_data = CAPTRANS_ALLOC(sizeof(CAPTRANS_OUTPUT_ObjectData))))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to allocate memory."));
    }
    else
    {
        CAPTRANS_MEMSET(p_cue_data, 0x00, sizeof(CAPTRANS_OUTPUT_ObjectData));
        if (!SYSTEM_STATUS_IS_OK(SYSTEMUTIL_DLIST_Create(&p_cue_data->element_list,
                                                      g_captrans_utils_ctx,
                                                      SYSTEMUTIL_DLIST_COUNT_T_MAX)))
        {
            DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("SYSTEMUTIL_DLIST_Create() failed."));
        }
        else
        {
            CAPTRANS_MEMCPY(&p_cue_data->attributes.cue.attribute, cue, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Cue));
            p_cue_data->attributes.cue.region_handle = CAPTRANS_HANDLE_INVALID;
            p_cue_data->attributes.cue.start_time.pts.high = TIMING_INVALID;
            p_cue_data->attributes.cue.start_time.pts.low = TIMING_INVALID;
            p_cue_data->attributes.cue.end_time.pts.high = TIMING_INVALID;
            p_cue_data->attributes.cue.end_time.pts.low = TIMING_INVALID;
            p_cue_data->output_handle = output_handle;
            p_cue_data->type = CAPTRANS_DATA_TYPE_OUTPUT_CUE;
            if (!SYSTEM_STATUS_IS_OK(OUTPUT_MakeHandle((void*)p_cue_data, (uint32_t*)&l_handle)))
            {
                DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("OUTPUT_MakeHandle() failed."));
                (void)SYSTEMUTIL_DLIST_Destroy(p_cue_data->element_list);
            }
            else if (!SYSTEM_STATUS_IS_OK(OUTPUT_UpdateRef_Add(l_handle)))
            {
                DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_MakeHandle() failed."));
                (void)SYSTEMUTIL_DLIST_Destroy(p_cue_data->element_list);
                (void)OUTPUT_DeleteHandle(l_handle);
            }
            else
            {
                p_cue_data->handle = l_handle;
                *cue_handle = (CAPTRANS_OUTPUT_StyleHandle)l_handle;
                DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("Cue handle %#x created for output %#x.", l_handle, output_handle));
                status = CAPTRANS_STATUS_OK;
            }
        }
    }

    if (CAPTRANS_STATUS_OK != status)
    {
        if (NULL != p_cue_data)
        {
            (void)CAPTRANS_FREE(p_cue_data);
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief delete a cue.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_removeCue(CAPTRANS_OUTPUT_CueHandle cue_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;


    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_removeCue");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("cue_handle %#x.", cue_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        status = OUTPUT_UpdateRef_Drop(p_cue_data->attributes.cue.region_handle);
        DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);

        (void)SYSTEMUTIL_DLIST_Process(p_cue_data->element_list, NULL, OUTPUT_destroySpanNode);
        (void)SYSTEMUTIL_DLIST_DestroyNodes(p_cue_data->element_list);
        (void)SYSTEMUTIL_DLIST_Destroy(p_cue_data->element_list);
        (void)OUTPUT_DeleteHandle(cue_handle);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief clone a given cue. The attribute of the cloned cue will be identical
with the original one.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_cloneCue(CAPTRANS_OUTPUT_CueHandle cue_handle, CAPTRANS_OUTPUT_CueHandle *clone_cue_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;
    CAPTRANS_OUTPUT_CueHandle l_handle = CAPTRANS_HANDLE_INVALID;
    uint32_t num_spans;
    CAPTRANS_OUTPUT_Span *spans;
    uint32_t i;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_cloneCue");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("cue_handle %#x; clone_cue_handle %f.", cue_handle, clone_cue_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_addCue(p_cue_data->output_handle, &p_cue_data->attributes.cue.attribute, &l_handle)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("CAPTRANS_OUTPUT_addCue() failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_setCueStartTime(l_handle, &p_cue_data->attributes.cue.start_time)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("CAPTRANS_OUTPUT_setCueStartTime() failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_setCueEndTime(l_handle, &p_cue_data->attributes.cue.end_time)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("CAPTRANS_OUTPUT_setCueEndTime() failed."));
    }
    else if (!SYSTEM_STATUS_IS_OK(CAPTRANS_OUTPUT_setCueInRegion(l_handle, p_cue_data->attributes.cue.region_handle)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("CAPTRANS_OUTPUT_setCueInRegion() failed."));
    }
    else
    {
        status = CAPTRANS_STATUS_OK;

        (void)CAPTRANS_OUTPUT_getNumSpans(cue_handle, &num_spans);
        if(num_spans > 0U)
        {
            spans = (CAPTRANS_OUTPUT_Span*)CAPTRANS_ALLOC(num_spans*sizeof(CAPTRANS_OUTPUT_Span));
            if(spans != NULL)
            {
                status |= CAPTRANS_OUTPUT_getSpan(cue_handle, num_spans, spans);
                for(i = 0U; i < num_spans; i++)
                {
                    status |= CAPTRANS_OUTPUT_addSpan(l_handle, &spans[i]);
                }
                (void)CAPTRANS_FREE(spans);
            }
            else
            {
                status = CAPTRANS_STATUS_OUT_OF_MEMORY;
            }
        }

        if(SYSTEM_STATUS_IS_OK(status))
        {
            *clone_cue_handle = l_handle;
            DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("Cue %#x cloned from cue %#x.", l_handle, cue_handle));
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Set the region of a given cue.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_setCueInRegion(CAPTRANS_OUTPUT_CueHandle cue_handle,
                                                     CAPTRANS_OUTPUT_RegionHandle region_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;
    CAPTRANS_OUTPUT_RegionHandle l_region_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_setCueInRegion");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("cue_handle %#x; region_handle %#x.", cue_handle, region_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        l_region_handle = p_cue_data->attributes.cue.region_handle;
        p_cue_data->attributes.cue.region_handle = region_handle;

        if (l_region_handle != region_handle)
        {
            status = OUTPUT_UpdateRef_Add(region_handle);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);
            status = OUTPUT_UpdateRef_Drop(l_region_handle);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);
        }

        (void)OUTPUT_SetObject(cue_handle, (void**)&p_cue_data);
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Get the region of a given cue.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_getCueInRegion(CAPTRANS_OUTPUT_CueHandle cue_handle,
                                                     CAPTRANS_OUTPUT_RegionHandle *region_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_getCueInRegion");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("cue_handle %#x; region_handle %#x.", cue_handle, region_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
        status = CAPTRANS_STATUS_NOT_OK;
    }
    else
    {
        *region_handle = p_cue_data->attributes.cue.region_handle;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Set the cue start time.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_setCueStartTime(CAPTRANS_OUTPUT_CueHandle cue_handle,
                                                     const CAPTRANS_OUTPUT_Time *start_time)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_setCueStartTime");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("cue_handle %#x.", cue_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        CAPTRANS_MEMCPY(&p_cue_data->attributes.cue.start_time, start_time, sizeof(CAPTRANS_OUTPUT_Time));

        (void)OUTPUT_SetObject(cue_handle, (void**)&p_cue_data);

        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Se the cue end time.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_setCueEndTime(CAPTRANS_OUTPUT_CueHandle cue_handle,
                                                   const CAPTRANS_OUTPUT_Time *end_time)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_setCueEndTime");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("cue_handle %#x.", cue_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        CAPTRANS_MEMCPY(&p_cue_data->attributes.cue.end_time, end_time, sizeof(CAPTRANS_OUTPUT_Time));
        (void)OUTPUT_SetObject(cue_handle, (void**)&p_cue_data);

        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Get the cue start time
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_getCueStartTime(CAPTRANS_OUTPUT_CueHandle cue_handle,
                                                     CAPTRANS_OUTPUT_Time *start_time)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_getCueStartTime");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("cue_handle %#x.", cue_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        CAPTRANS_MEMCPY(start_time, &p_cue_data->attributes.cue.start_time, sizeof(CAPTRANS_OUTPUT_Time));
        DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID,("CAPTRANS_OUTPUT_getCueStartTime: start_time.ms: high:low =  %ld:%ld",
            xint64_t_high(&start_time->ms), xint64_t_low(&start_time->ms)));
        DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID,("CAPTRANS_OUTPUT_getCueStartTime: start_time.pts: high:low =  %ld:%ld",
            start_time->pts.high, start_time->pts.low));
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Get the cue end time.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_getCueEndTime(CAPTRANS_OUTPUT_CueHandle cue_handle,
                                                   CAPTRANS_OUTPUT_Time *end_time)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_getCueEndTime");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("cue_handle %#x.", cue_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        CAPTRANS_MEMCPY(end_time, &p_cue_data->attributes.cue.end_time, sizeof(CAPTRANS_OUTPUT_Time));

        DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID,("CAPTRANS_OUTPUT_getCueEndTime: end_time.ms: high:low =  %ld:%ld",
            xint64_t_high(&end_time->ms), xint64_t_low(&end_time->ms)));
        DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID,("CAPTRANS_OUTPUT_getCueEndTime: end_time.pts: high:low =  %ld:%ld",
            end_time->pts.high, end_time->pts.low));
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Get the cue attributes.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_getCueAttributes(CAPTRANS_OUTPUT_CueHandle cue_handle,
                                                     CAPTRANS_OUTPUT_ATTRIBUTE_Cue *cue)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_cue_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_getCueAttributes");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("style_handle %#x.", cue_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(cue_handle, (void**)&p_cue_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        CAPTRANS_MEMCPY(cue, &p_cue_data->attributes.cue.attribute, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Cue));
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;

}

/**  @brief Add a region in a output.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_addRegion(CAPTRANS_OUTPUT_Handle output_handle,
                                               CAPTRANS_OUTPUT_RegionHandle *region_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_region_data = NULL;
    CAPTRANS_OUTPUT_RegionHandle l_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_addRegion");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("output_handle %#x; region_handle %#x.", output_handle, region_handle));

    if (NULL == region_handle)
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (NULL == (p_region_data = CAPTRANS_ALLOC(sizeof(CAPTRANS_OUTPUT_ObjectData))))
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to allocate memory."));
    }
    else
    {
        CAPTRANS_MEMSET(p_region_data, 0x00, sizeof(CAPTRANS_OUTPUT_ObjectData));
        p_region_data->output_handle = output_handle;
        p_region_data->type = CAPTRANS_DATA_TYPE_OUTPUT_REGION;
        p_region_data->attributes.region.utf8_image = NULL;

        if (!SYSTEM_STATUS_IS_OK(OUTPUT_MakeHandle((void*)p_region_data, (uint32_t*)&l_handle)))
        {
            DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("OUTPUT_MakeHandle() failed."));
            (void)CAPTRANS_FREE(p_region_data);
        }
        else if (!SYSTEM_STATUS_IS_OK(OUTPUT_UpdateRef_Add(l_handle)))
        {
            DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_MakeHandle() failed."));
            (void)CAPTRANS_FREE(p_region_data);
            (void)OUTPUT_DeleteHandle(l_handle);
        }
        else
        {
            p_region_data->handle = l_handle;
            *region_handle = (CAPTRANS_OUTPUT_StyleHandle)l_handle;
            DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("Region handle %#x created for output %#x.", l_handle, output_handle));
            status = CAPTRANS_STATUS_OK;
        }
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Delete the region.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_removeRegion(CAPTRANS_OUTPUT_RegionHandle region_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_PARAMETER_ERROR;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_removeRegion");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("region_handle %#x.", region_handle));

    status = OUTPUT_UpdateRef_Drop(region_handle);
    DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Set the region attribute.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_setRegionAttributes(CAPTRANS_OUTPUT_RegionHandle region_handle,
                                                         const CAPTRANS_OUTPUT_ATTRIBUTE_Region *region)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_region_data = NULL;
    CAPTRANS_OUTPUT_StyleHandle l_style_handle = CAPTRANS_HANDLE_INVALID;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_setRegionAttributes");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("region_handle %#x.", region_handle));

    if (NULL == region)
    {
        DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Invalid parameters."));
        status = CAPTRANS_STATUS_PARAMETER_ERROR;
    }
    else if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(region_handle, (void**)&p_region_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        if(p_region_data->attributes.region.attribute.region_id)
        {
            (void)CAPTRANS_FREE(p_region_data->attributes.region.attribute.region_id);
            p_region_data->attributes.region.attribute.region_id = NULL;
        }

        l_style_handle = p_region_data->attributes.region.attribute.style_handle;
        CAPTRANS_MEMCPY(&p_region_data->attributes.region.attribute, region, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Region));

        if (NULL == (p_region_data->attributes.region.attribute.region_id = CAPTRANS_ALLOC(strlen((const char*)region->region_id)+1U)))
        {
            DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to allocate memory."));
        }
        else
        {
            CAPTRANS_MEMCPY((uint8_t*)p_region_data->attributes.region.attribute.region_id, region->region_id, (strlen((const char*)region->region_id)+1U));

            status = CAPTRANS_STATUS_OK;
        }

        if (l_style_handle != region->style_handle)
        {
            status = OUTPUT_UpdateRef_Drop(l_style_handle);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);
            status = OUTPUT_UpdateRef_Add(region->style_handle);
            DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);
        }

        (void)OUTPUT_SetObject(region_handle, (void**)&p_region_data);

    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Get the region attribute
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_getRegionAttributes(CAPTRANS_OUTPUT_RegionHandle region_handle,
                                                         CAPTRANS_OUTPUT_ATTRIBUTE_Region *region)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_region_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_getRegionAttributes");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("region_handle %#x.", region_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(region_handle, (void**)&p_region_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        CAPTRANS_MEMCPY(region, &p_region_data->attributes.region.attribute, sizeof(CAPTRANS_OUTPUT_ATTRIBUTE_Region));
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Set the default region of a output.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_setDefaultRegion(CAPTRANS_OUTPUT_Handle output_handle,
                                                      CAPTRANS_OUTPUT_RegionHandle region_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_Data *p_output_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_setDefaultRegion");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("output_handle %#x; region_handle %#x.", output_handle, region_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(output_handle, (void**)&p_output_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        status = OUTPUT_UpdateRef_Drop(p_output_data->default_region);
        DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);

        p_output_data->default_region = region_handle;

        status = OUTPUT_UpdateRef_Add(region_handle);
        DIAG_LOG_ASSERT_EQUAL(CAPTRANS_OUTPUT_LogID, CAPTRANS_STATUS_OK, status);

        DIAG_LOG_INFO(CAPTRANS_OUTPUT_LogID, ("Default region has been set as %#x.", region_handle));
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Get the default region of a given output.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_getDefaultRegion(CAPTRANS_OUTPUT_Handle output_handle,
                                                      CAPTRANS_OUTPUT_RegionHandle *region_handle)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_Data *p_output_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_getDefaultRegion");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("output_handle %#x; region_handle %#x.", output_handle, region_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(output_handle, (void**)&p_output_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        *region_handle = p_output_data->default_region;
        status = CAPTRANS_STATUS_OK;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;

}

/**  @brief Sets regions bacground image from a chunk list.
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_setRegionImageFromChunkList(CAPTRANS_OUTPUT_RegionHandle region_handle, const CAPTRANS_UTILS_ChunkList* image)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_region_data = NULL;
    CAPTRANS_UTILS_ChunkList* current_chunk;
    uint32_t pos;
    uint8_t* utf8_image;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_setRegionImageFromChunkList");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("region_handle %#x.", region_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(region_handle, (void**)&p_region_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        if(p_region_data->attributes.region.utf8_image != NULL)
        {
            (void)CAPTRANS_FREE(p_region_data->attributes.region.utf8_image);
        }

        utf8_image = CAPTRANS_ALLOC(image->chunk_length+1U);
        if (NULL == utf8_image)
        {
            DIAG_LOG_WARN(CAPTRANS_OUTPUT_LogID, ("Failed to allocate memory."));
        }
        else
        {
            current_chunk = image->next;
            pos = 0U;
            while(current_chunk != image)
            {
                if((current_chunk->chunk_length + pos) > image->chunk_length)
                {
                    DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("Invalid chunk_list chunk_length."));
                    break;
                }
                CAPTRANS_MEMCPY(&utf8_image[pos], current_chunk->chunk_data, (size_t)current_chunk->chunk_length);
                pos += current_chunk->chunk_length;
                current_chunk = current_chunk->next;
            }
            utf8_image[image->chunk_length] = 0U;
            p_region_data->attributes.region.utf8_image = utf8_image;
        }

        (void)OUTPUT_SetObject(region_handle, (void**)&p_region_data);

    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}

/**  @brief Gets regions bacground image .
  */
SYSTEM_STATUS CAPTRANS_OUTPUT_getRegionImage(CAPTRANS_OUTPUT_RegionHandle region_handle, const uint8_t ** image)
{
    SYSTEM_STATUS status = CAPTRANS_STATUS_NOT_OK;
    CAPTRANS_OUTPUT_ObjectData *p_region_data = NULL;

    DIAG_DECLARE_FUNCTION("CAPTRANS_OUTPUT_getRegionImage");
    DIAG_LOG_FN_ENTRY(CAPTRANS_OUTPUT_LogID);

    DIAG_LOG_PARAMS(CAPTRANS_OUTPUT_LogID, ("region_handle %#x.", region_handle));

    if (!SYSTEM_STATUS_IS_OK(OUTPUT_GetObject(region_handle, (void**)&p_region_data)))
    {
        DIAG_LOG_ERROR(CAPTRANS_OUTPUT_LogID, ("OUTPUT_GetObject() failed."));
    }
    else
    {
        *image = p_region_data->attributes.region.utf8_image;
    }

    DIAG_LOG_FN_EXIT(CAPTRANS_OUTPUT_LogID, status);
    return status;
}


