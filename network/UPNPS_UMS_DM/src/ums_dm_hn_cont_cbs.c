/*****************************************************************************
 *  Copyright (c) 2013  : Cisco
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in Cisco Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  Metadata Aggregator
 *  Task/Module Name    :  UMS DM HN Plugin
 *  File Name           :  ums_dm_hn_cont_cbs.c
 *  Author              :  Madhusudhan N
 *
 *  Description: This file has the implementation of the Container callbacks registered with
 *               UMS for the HN container
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#include "type.h"
#include "apitype.h"

#include "upnp_mgr.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"


#include "ums_cds_callbacks.h"
#include "ums_scp.h"
#include "ums_cds.h"

#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_dm_plugin_common_utils.h"
#include "ums_dm_hn.h"
#include "ums_dm_hn_cont_cbs.h"
#include "ums_dm_hn_items.h"

#include "ma_db_type.h"
#include "ma_db_api.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

static SYSTEM_STATUS ReadHnContainerProp(void *client_prop_id,
                             uint8_t *prop_value_buffer,uint32_t buffer_length);

static SYSTEM_STATUS ReadExternalContainerProp(UMS_DM_HN_OBJ_HANDLE *obj_handle, void *client_prop_id, void *priv,
                             uint8_t *prop_value_buffer,uint32_t buffer_length);

static STATUS GetExternalContainerInfo(UMS_DM_HN_OBJ_HANDLE *obj_handle,
                                       struct UMS_CDS_ExtContainerInfo *ext_cont_info);

static void FreeExternalContainerInfo(const struct UMS_CDS_ExtContainerInfo *ext_cont_info);


void Ums_Dm_Hn_Cont_BrowseStartCB(void *priv)
{
    /* No Operation */
}


void Ums_Dm_Hn_Cont_BrowseEndCB(void *priv)
{
    /* No Operation */
}

void Ums_Dm_Hn_Cont_SearchStartCB(void *priv)
{
    /* No Operation */
}

void Ums_Dm_Hn_Cont_SearchEndCB(void *priv)
{
    /* No Operation */
}

uint32_t Ums_Dm_Hn_Cont_UpdateObjStartCB(UMS_CDS_OBJECT_HANDLE object,
                                              void *priv,
                                              const uint8_t *secure_key_buffer,
                                              uint32_t secure_key_buffer_len)
{
    /* No Operation */
    return UMS_DM_SOAP_E_INVALID_ACTION;
}

uint32_t Ums_Dm_Hn_Cont_UpdateObjCommitCB(UMS_CDS_OBJECT_HANDLE object,
                                            void *priv,
                                            bool commit)
{
    /* No Operation */
    return UMS_DM_SOAP_E_INVALID_ACTION;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_IsDBAvailableCB(void *priv,
                                             bool *db_is_available)

{

    UMS_DM_HN_FUNC_ENTRY();

    /* TODO : This should be coming from MA DB manager once the interface is available */
    if(NULL != db_is_available)
    {
        *db_is_available = true;
    }
    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_SortCriteriaToSortOrderCB(const struct UMS_CDS_SortCriteria *sort_criteria,
                                                       void *priv,
                                                       UMS_CDS_FILTER_HANDLE object_filter,
                                                       UMS_CDS_SORT_ORDER *sort_order)
{
    return UMS_CDS_CB_STATUS_INVALID_SORT;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeSortOrderCB(UMS_CDS_SORT_ORDER sort_order,
                                 void *priv)
{
    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_UpdateCDSFilter(bool is_item_type,
                                   uint32_t object_type,
                                   bool *filter_props,
                                   uint32_t num_filter_props)
{
    /* No operation */
    UMS_DM_HN_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetListCB(const struct UMS_CDS_GetListParams *get_list_params,
                                       uint32_t *total_num_objs,
                                       uint32_t *actual_num_objs,
                                       UMS_CDS_LIST_HANDLE *list)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    MA_DB_STATUS db_ret_code;
    MA_DB_BROWSE_REQUEST_PARAMS request;
    MA_DB_RESPONSE response;

    UMS_DM_HN_FUNC_ENTRY();

    memset(&request, 0 ,sizeof(request));
    memset(&response, 0 ,sizeof(response));


    if((NULL != get_list_params) && (NULL != total_num_objs) &&
       (NULL != actual_num_objs) && (list != NULL))
    {
        strncpy((char *)request.id.data, (char*)get_list_params->cont_priv,
                MA_DB_MAX_LEN_STRING_DATA);
        request.starting_index = get_list_params->start_index;
        request.num_requested_items = get_list_params->req_num_objs;

        if(get_list_params->list_object_type == UMS_CDS_OT_CONTAINER)
        {
            request.resp_type = MA_DB_RESP_TYPE_CONTAINERS;
        }
        else if(get_list_params->list_object_type == UMS_CDS_OT_ITEM)
        {
            request.resp_type = MA_DB_RESP_TYPE_ITEMS;
        }
        else
        {
            /* Should not come here */
        }

        db_ret_code = MA_DB_Browse(&request, &response);
        if(db_ret_code == MA_DB_STATUS_OK)
        {
            if(response.count > 0)
            {
                *total_num_objs = response.total_count;
                *actual_num_objs = response.count;
                *list = response.resp_handle;
                status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                *total_num_objs = 0;
                *actual_num_objs = 0;
                status = UMS_CDS_CB_STATUS_OK;
                MA_DB_Destroy_Response(response.resp_handle);
            }
        }
        else if(db_ret_code == MA_DB_STATUS_OBJECT_NOT_FOUND)
        {
            *total_num_objs = 0;
            *actual_num_objs = 0;
            status = UMS_CDS_CB_STATUS_OK;
        }
        else
        {
            status = UMS_CDS_CB_STATUS_FAILED;
        }
    }

    UMS_DM_HN_FUNC_EXIT(status);
    return status;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeListCB(UMS_CDS_LIST_HANDLE list_handle,
                            void *priv)

{
    UMS_DM_HN_FUNC_ENTRY();
    MA_DB_Destroy_Response((MA_DB_UINT32)list_handle);
    return UMS_CDS_CB_STATUS_OK;
}
SYSTEM_STATUS Ums_Dm_Hn_Cont_NumOfListObjs(UMS_CDS_LIST_HANDLE list_handle,
                                 void *priv,
                                 uint32_t *num_obj)
{
    /* Not supported */
    UMS_DM_HN_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_FAILED;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetListObjectCB(UMS_CDS_LIST_HANDLE list_handle,
                                             uint32_t object_index,
                                             void *priv,
                                             UMS_CDS_OBJECT_HANDLE *object,
                                             uint32_t *object_type)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    UMS_DM_HN_OBJ_HANDLE *obj_handle = NULL;
    MA_DB_REQUESTED_DATA data = {0};
    MA_DB_OBJECT_HANDLE object_handle = 0;
    MA_DB_RESPONSE_HANDLE resp_handle = (MA_DB_RESPONSE_HANDLE)list_handle;

    UMS_DM_HN_FUNC_ENTRY();

    if(NULL != object && NULL != object_type)
    {
        obj_handle = UPNP_MGR_MemoryAllocate(sizeof(*obj_handle));

        if(NULL != obj_handle)
        {
            obj_handle->type = UMS_DM_HN_LIST_OBJ;

            if(MA_DB_Get_ObjectHandles(resp_handle, object_index, 1,
                                       &object_handle) == MA_DB_STATUS_OK)
            {
                obj_handle->object_handle = object_handle;

                MA_DB_Get_Property(object_handle,
                                   0,
                                   1,
                                   MA_DB_PROPERTY_OBJECT_TYPE,
                                   &data);

                if(data.ulong_value == (MA_DB_ULONG)MA_DB_CDS_CONTAINER)
                {
                    *object_type = Ums_Dm_Hn_Get_Cont_Type();
                }
                else
                {
                    *object_type = Ums_Dm_Hn_Get_Ums_Item_type((MA_DB_OBJECT_TYPE)data.ulong_value);
                }
                *object = (UMS_CDS_OBJECT_HANDLE)obj_handle;
                status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                UMS_DM_HN_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __func__,
                                "Failed to allocate memory "));
                status = UMS_CDS_CB_STATUS_FAILED;
            }
        }
        else
        {
            UMS_DM_HN_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __func__,
                           "Failed to allocate memory "));
            status = UMS_CDS_CB_STATUS_FAILED;
        }
    }

    UMS_DM_HN_FUNC_EXIT(status);

    return status;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeObjectCB(UMS_CDS_OBJECT_HANDLE object,
                              void *priv)
{
    UMS_DM_HN_OBJ_HANDLE *obj_handle = (UMS_DM_HN_OBJ_HANDLE *)object;

    UMS_DM_HN_FUNC_ENTRY();

    if(NULL != obj_handle)
    {
        if((obj_handle->type == UMS_DM_HN_CONT_OBJ) ||
           (obj_handle->type == UMS_DM_HN_LOCATED_OBJ))
        {
            MA_DB_Destroy_Response(obj_handle->db_resp_handle);
        }

        UPNP_MGR_MemoryFree(obj_handle);
    }
    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_NumOfObjProps(UMS_CDS_OBJECT_HANDLE object,
                                 void *priv,
                                 uint32_t *num_props)
{
    /* Not supported */
    UMS_DM_HN_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_FAILED;
}


SYSTEM_STATUS Ums_Dm_Hn_Cont_GetObjPropCb(UMS_CDS_OBJECT_HANDLE object,
                              uint32_t prop_index,
                              void *priv,
                              uint32_t *ums_prop_id)
{
    /* Not supported */
    UMS_DM_HN_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_FAILED;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetLocatedObjectCB(uint32_t item_type,
                                               const UMS_String locator,
                                               void *priv,
                                               UMS_CDS_OBJECT_HANDLE *object)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    MA_DB_RESPONSE_HANDLE resp_handle;
    UMS_DM_HN_OBJ_HANDLE *obj_handle = NULL;
    MA_DB_STATUS db_status = MA_DB_STATUS_FAILED;
    MA_DB_OBJECT_HANDLE object_handle = 0;

    UMS_DM_HN_FUNC_ENTRY();

    if((NULL != locator) && (NULL != object))
    {
        obj_handle = UPNP_MGR_MemoryAllocate(sizeof(*obj_handle));
        if(NULL != obj_handle)
        {
            obj_handle->type = UMS_DM_HN_LOCATED_OBJ;
            db_status = MA_DB_Retrieve_Metadata((char *)locator, &resp_handle);

            if(db_status == MA_DB_STATUS_OK)
            {
                db_status = MA_DB_Get_ObjectHandles(resp_handle,
                                            0, 1, &object_handle);
            }
            else if(db_status == MA_DB_STATUS_OBJECT_NOT_FOUND)
            {
                status = UMS_CDS_CB_NO_SUCH_OBJECT;
            }
            else
            {
                status = UMS_CDS_CB_STATUS_FAILED;
            }

            if(db_status == MA_DB_STATUS_OK)
            {
                obj_handle->db_resp_handle = resp_handle;
                obj_handle->object_handle = object_handle;
                *object = (UMS_CDS_OBJECT_HANDLE)obj_handle;
                status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                UPNP_MGR_MemoryFree(obj_handle);
            }
        }
    }

    return status;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetItemRefCB(UMS_CDS_OBJECT_HANDLE object,
                                          void *priv,
                                          uint32_t buffer_length,
                                          uint8_t *refCdsId_buffer)
{
    UMS_DM_HN_FUNC_ENTRY();
    if(NULL != refCdsId_buffer)
    {
        /* TODO read  from DB and */
        refCdsId_buffer[0] = '\0';
    }
    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetItemRestrictedCB(UMS_CDS_OBJECT_HANDLE object,
                                                 void *priv,
                                                 bool *restricted)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;

    UMS_DM_HN_FUNC_ENTRY();

    if(NULL != restricted)
    {
        *restricted = true;
        status = UMS_CDS_CB_STATUS_OK;
    }

    UMS_DM_HN_FUNC_EXIT(status);

    return status;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetItemLocatorCB(UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint32_t buffer_length,
                                             uint8_t *locator_buffer)
{
    UMS_DM_HN_OBJ_HANDLE *obj_handle = (UMS_DM_HN_OBJ_HANDLE *)object;
    MA_DB_REQUESTED_DATA data = {0};
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;

    UMS_DM_HN_FUNC_ENTRY();

    if(NULL != obj_handle)
    {
        memset(locator_buffer, 0, buffer_length);

        data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
        data.string.string_data.plain_string.pString = (char *)locator_buffer;
        data.string.string_data.plain_string.string_len = buffer_length;

        MA_DB_Get_Property(obj_handle->object_handle,
                           0,
                           1,
                           MA_DB_PROPERTY_OBJ_ID, &data);

        status = UMS_CDS_CB_STATUS_OK;
    }
    return status;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetContainerObj(const UMS_String container_id_str,
                                             UMS_CDS_OBJECT_HANDLE *container_object)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    UMS_DM_HN_OBJ_HANDLE *obj_handle = NULL;
    MA_DB_STATUS db_status;
    MA_DB_REQUESTED_DATA data = {0};
    MA_DB_OBJECT_HANDLE object_handle = 0;
    MA_DB_RESPONSE_HANDLE resp_handle = 0;

    UMS_DM_HN_FUNC_ENTRY();

    if((NULL != container_id_str) && (NULL != container_object))
    {
        UMS_DM_HN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__,
                       " container_id_str = %s ", container_id_str));

        status = UMS_CDS_CB_STATUS_FAILED;

        do
        {
            obj_handle = UPNP_MGR_MemoryAllocate(sizeof(*obj_handle));
            if(NULL == obj_handle)
            {
                UMS_DM_HN_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __func__,
                               "Memory allocation failed !!!"));
                break;
            }
            obj_handle->type = UMS_DM_HN_CONT_OBJ;

            /* Get the response handle for the object */
            db_status = MA_DB_Retrieve_Metadata((char *)container_id_str,
                                                &resp_handle);

            if(db_status != MA_DB_STATUS_OK)
            {
                UMS_DM_HN_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __func__,
                               "MA_DB_Retrieve_Metadata failed !!! status = %x",
                               db_status));
                if(db_status == MA_DB_STATUS_OBJECT_NOT_FOUND)
                {
                    status = UMS_CDS_CB_NO_SUCH_OBJECT;
                }
                break;
            }

            db_status = MA_DB_Get_ObjectHandles(resp_handle,
                                                0, 1, &object_handle);
            if(db_status != MA_DB_STATUS_OK)
            {
                UMS_DM_HN_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __func__,
                               "MA_DB_Get_ObjectHandles failed !!! status = %x",
                               db_status));
                MA_DB_Destroy_Response(resp_handle);
                break;
            }

            MA_DB_Get_Property(object_handle,
                               0, 1,
                               MA_DB_PROPERTY_OBJECT_TYPE,
                               &data);

            if(data.ulong_value == (MA_DB_ULONG)MA_DB_CDS_CONTAINER)
            {
                obj_handle->db_resp_handle = resp_handle;
                obj_handle->object_handle = object_handle;
                *container_object = (UMS_CDS_OBJECT_HANDLE)obj_handle;
            }
            else
            {
                UMS_DM_HN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__,
                               "%s is not an container \n", container_id_str));
                status = UMS_CDS_CB_NO_SUCH_OBJECT;
                MA_DB_Destroy_Response(resp_handle);
                break;
            }

            status = UMS_CDS_CB_STATUS_OK;

        }while(0);

        if(status != UMS_CDS_CB_STATUS_OK)
        {
            (void)UPNP_MGR_MemoryFree(obj_handle);
        }
    }

    UMS_DM_HN_FUNC_EXIT(status);

    return status;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetExtContainerInfo(UMS_CDS_OBJECT_HANDLE container_object,
                                                 struct UMS_CDS_ExtContainerInfo *ext_cont_info)
{
    UMS_DM_HN_OBJ_HANDLE *obj_handle = (UMS_DM_HN_OBJ_HANDLE *)container_object;
    STATUS status;
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;

    UMS_DM_HN_FUNC_ENTRY();

    if((NULL != ext_cont_info) && (NULL != obj_handle))
    {
        status = GetExternalContainerInfo(obj_handle, ext_cont_info);

        ret_status = (status == OK)? UMS_CDS_CB_STATUS_OK : UMS_CDS_CB_STATUS_FAILED;
    }

    UMS_DM_HN_FUNC_EXIT(ret_status);
    return ret_status;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeExtContainerInfo(const struct UMS_CDS_ExtContainerInfo *ext_cont_info)
{
    UMS_DM_HN_FUNC_ENTRY();

    if(NULL != ext_cont_info)
    {
        FreeExternalContainerInfo(ext_cont_info);
    }

    return UMS_CDS_CB_STATUS_OK;
}


SYSTEM_STATUS Ums_Dm_Hn_Cont_GetExtContUpdateId(const UMS_String container_id_str,
                                                uint32_t *update_id)
{
    UMS_DM_HN_FUNC_ENTRY();

    if(NULL != update_id)
    {
        /* TBD = Container update id has to be queried from DB */
        *update_id = 1;
    }
    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetUpdatedExtConts(
                       const struct UMS_CDS_ExtContainerUpdate **ext_cont_updates,
                       uint32_t *number_of_updates)
{
    UMS_DM_HN_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_FAILED;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeUpdatedExtConts(const struct UMS_CDS_ExtContainerUpdate cont_updates[])
{
    UMS_DM_HN_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_FAILED;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_DestroyObjectCB(UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             const uint8_t *secure_key_buffer,
                                             uint32_t secure_key_buffer_len,
                                             void *request_handle)
{
    UMS_DM_HN_FUNC_ENTRY();

    /* Destroy object not supported */
    return UMS_DM_SOAP_E_INVALID_ACTION;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetDefaultObjFilterCB(void *priv,
                                                   UMS_CDS_FILTER_HANDLE *object_filter)
{
    UMS_DM_HN_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetObjectFilterCB(const UMS_String search_criteria,
                                              void *priv,
                                              UMS_CDS_FILTER_HANDLE *object_filter)
{
    UMS_DM_HN_FUNC_ENTRY();
    /* Search not supported currently */
    return UMS_CDS_CB_STATUS_INVALID_SEARCH;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeObjectFilterCB(UMS_CDS_FILTER_HANDLE object_filter,
                                               void *priv)
{
    UMS_DM_HN_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetNumInst(void *client_prop_id,
                                        UMS_CDS_OBJECT_HANDLE object,
                                        void *priv,
                                        uint32_t *num_prop_inst)
{
    UMS_DM_HN_FUNC_ENTRY();
    if(NULL != num_prop_inst)
    {
        *num_prop_inst = 1; /* TBD  - to be queried from DB */
        return UMS_CDS_CB_STATUS_OK;
    }

    return UMS_CDS_CB_STATUS_INVALID_PARAM;
}


SYSTEM_STATUS Ums_Dm_Hn_Cont_ReadContanierProp(void *client_prop_id,uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    UMS_DM_HN_OBJ_HANDLE *obj_handle = (UMS_DM_HN_OBJ_HANDLE *)object;

    UMS_DM_HN_FUNC_ENTRY();

    if((NULL != client_prop_id) && (NULL != prop_value_buffer)
        && (buffer_length > 0))
    {
        sys_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0, buffer_length);

        if(object == UMS_CDS_NULL_OBJECT_HANDLE)
        {
            sys_status = ReadHnContainerProp(client_prop_id, prop_value_buffer,
                                             buffer_length);
        }
        else
        {
            sys_status = ReadExternalContainerProp(obj_handle, client_prop_id, priv,
                                                   prop_value_buffer, buffer_length);
        }
    }

    UMS_DM_HN_FUNC_EXIT(sys_status);

    return sys_status;
}

static SYSTEM_STATUS ReadHnContainerProp(void *client_prop_id,
                             uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    UMS_DM_CONT_PROP *prop_table_indx = NULL;
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_OK;

    UMS_DM_HN_FUNC_ENTRY();

    prop_table_indx = (UMS_DM_CONT_PROP *)client_prop_id;

    switch(prop_table_indx->global_table_prop_id)
    {
        case PROP_INDEX_TITLE:
        {
            snprintf((char *)prop_value_buffer,buffer_length,MA_DB_CONTAINER_NAME_HN);
        }
        break;

        case PROP_INDEX_CLASS:
        {
            snprintf((char *)prop_value_buffer,buffer_length,MA_DB_CONTAINER_CLASS);
        }
        break;

        default:
        sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        break;
    }

    return sys_status;
}

static SYSTEM_STATUS ReadExternalContainerProp(UMS_DM_HN_OBJ_HANDLE *obj_handle, void *client_prop_id, void *priv,
                             uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    UMS_DM_CONT_PROP *prop_table_indx = (UMS_DM_CONT_PROP *)client_prop_id;
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_OK;
    MA_DB_REQUESTED_DATA data = {0};

    UMS_DM_HN_FUNC_ENTRY();

    switch(prop_table_indx->global_table_prop_id)
    {
        case PROP_INDEX_TITLE:
        {
            data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
            data.string.string_data.plain_string.pString = (char *)prop_value_buffer;
            data.string.string_data.plain_string.string_len = buffer_length - 1;

             MA_DB_Get_Property(obj_handle->object_handle,
                                0,
                                1,
                                MA_DB_PROPERTY_TITLE,
                                &data);

             UMS_DM_HN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__,
                            "PROP_INDEX_TITLE property value is %s",prop_value_buffer));
        }
        break;

        case PROP_INDEX_CLASS:
        {
            data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
            data.string.string_data.plain_string.pString = (char *)prop_value_buffer;
            data.string.string_data.plain_string.string_len = buffer_length - 1;

             MA_DB_Get_Property(obj_handle->db_resp_handle,
                                0,
                                1,
                                MA_DB_PROPERTY_CLASS,
                                &data);

             UMS_DM_HN_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE, __func__,
                            "PROP_INDEX_CLASS property value is %s",prop_value_buffer));
        }
        break;

        default:
            sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
            break;
    }


    UMS_DM_HN_FUNC_EXIT(sys_status);
    return sys_status;
}

static STATUS GetExternalContainerInfo(UMS_DM_HN_OBJ_HANDLE *obj_handle,
                                       struct UMS_CDS_ExtContainerInfo *ext_cont_info)
{
    STATUS status = NOT_OK;
    ULONG size = 0;
    MA_DB_REQUESTED_DATA data = {0};

    UMS_DM_HN_FUNC_ENTRY();

    do
    {
        ext_cont_info->container_type  = Ums_Dm_Hn_Get_Cont_Type();
        ext_cont_info->restricted = true;
        ext_cont_info->searchable = true;

        ext_cont_info->container_id_str = UPNP_MGR_MemoryAllocate(MA_DB_MAX_STR_LEN + 1);

        if (NULL == ext_cont_info->container_id_str)
        {
            UMS_DM_HN_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE, __func__,
                           "Memory allocation failed for container_id_str"));
            break;
        }

        memset(ext_cont_info->container_id_str, 0 , (MA_DB_MAX_STR_LEN + 1));

        data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
        data.string.string_data.plain_string.pString = (char *)ext_cont_info->container_id_str;
        data.string.string_data.plain_string.string_len = MA_DB_MAX_STR_LEN;

        MA_DB_Get_Property(obj_handle->object_handle,
                           0,
                           1,
                           MA_DB_PROPERTY_OBJ_ID,
                           &data);

        /* Use container id itself as the priv for external containers */
        size = data.string.string_data.plain_string.string_len + 1;
        ext_cont_info->priv = UPNP_MGR_MemoryAllocate(size);
        if (NULL == ext_cont_info->priv)
        {
            UMS_DM_HN_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__func__,
                           "Memory allocation failed for priv "));
            break;
        }

        memset(ext_cont_info->priv, 0 , size);

        strcpy((char *)ext_cont_info->priv,
               (char *)ext_cont_info->container_id_str);

        ext_cont_info->parent_container_id_str = UPNP_MGR_MemoryAllocate(MA_DB_MAX_STR_LEN + 1);
        if(NULL == ext_cont_info->parent_container_id_str)
        {
            UMS_DM_HN_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE, __func__,
                           "Memory allocation failed for parent_container_id_str "));
            break;
        }

        /* Get the Parent Container - Id*/
        data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
        data.string.string_data.plain_string.pString = (char *)ext_cont_info->parent_container_id_str;
        data.string.string_data.plain_string.string_len = MA_DB_MAX_STR_LEN;

        MA_DB_Get_Property(obj_handle->object_handle,
                           0,
                           1,
                           MA_DB_PROPERTY_PARENT_ID ,
                           &data);

        memset(&data, 0 ,sizeof(data));

        /* Get the child count */
        if(MA_DB_Get_Property(obj_handle->object_handle,
                           0,
                           1,
                           MA_DB_PROPERTY_CHILD_COUNT,
                           &data) == MA_DB_STATUS_OK)
        {
            ext_cont_info->child_count = data.ulong_value;
        }

        status = OK;
    }while(0);

    return status;
}

static void FreeExternalContainerInfo(const struct UMS_CDS_ExtContainerInfo *ext_cont_info)
{
    UMS_DM_HN_FUNC_ENTRY();

    if(NULL != ext_cont_info->container_id_str)
    {
        UPNP_MGR_MemoryFree(ext_cont_info->container_id_str);
    }

    if(NULL != ext_cont_info->parent_container_id_str)
    {
        UPNP_MGR_MemoryFree(ext_cont_info->parent_container_id_str);
    }

    if(NULL != ext_cont_info->priv)
    {
        UPNP_MGR_MemoryFree(ext_cont_info->priv);
    }
    return;
}

