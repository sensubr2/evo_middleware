/*****************************************************************************
 *  Copyright (c) 2001  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        :  DVR server
 *  Task/Module Name    :  UMS DM
 *  File Name           :  ums_dm_root_cont_cbs.c
 *  Author              :  Madhusudhan N
 *
 *  Description:
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#include "type.h"
#include "apitype.h"
#include "apixdbg.h"
#include "coredbg.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "upnp_mgr.h"

#include "ums_cds_callbacks.h"
#include "ums_scp.h"
#include "ums_cds.h"

#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_dm_root_cont.h"
#include "ums_dm_plugin_common_utils.h"
#include "ums_dm_root_cont_cbs.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

void Ums_Dm_Root_Cont_BrowseStartCB(void *priv)
{
    /* No Operation */
}


void Ums_Dm_Root_Cont_BrowseEndCB(void *priv)
{
    /* No Operation */
}


SYSTEM_STATUS Ums_Dm_Root_Cont_IsDBAvailableCB(void *priv,
                                          bool *db_is_available)

{
    UMS_DM_ROOT_FUNC_ENTRY();

    /* We always say DB available for Root container */
    if(NULL != db_is_available)
    {
        *db_is_available = true;
    }

    UMS_DM_ROOT_FUNC_EXIT(UMS_CDS_CB_STATUS_OK);

    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_SortCriteriaToSortOrderCB(const struct UMS_CDS_SortCriteria *sort_criteria,
                                                         void *priv,
                                                         UMS_CDS_FILTER_HANDLE object_filter,
                                                         UMS_CDS_SORT_ORDER *sort_order)
{
    UMS_DM_ROOT_FUNC_ENTRY();

    /* Just return UMS_CDS_CB_STATUS_INVALID_SORT as we don't support sort on root */
    return UMS_CDS_CB_STATUS_INVALID_SORT;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_FreeSortOrderCB(UMS_CDS_SORT_ORDER sort_order,
                                 void *priv)
{
    UMS_DM_ROOT_FUNC_ENTRY();

    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_GetListCB(const struct UMS_CDS_GetListParams *get_list_params,
                                         uint32_t *total_num_objs,
                                         uint32_t *actual_num_objs,
                                         UMS_CDS_LIST_HANDLE *list)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;

    UMS_DM_ROOT_FUNC_ENTRY();

    if((NULL != get_list_params) && (NULL != total_num_objs) &&
       (NULL != actual_num_objs) && (NULL != list))
    {
        /* All static containers under ROOT are already registered with UMS
           and there are no items directly under ROOT container so always return 0 items */
        *total_num_objs = 0;
        *actual_num_objs = 0;
        *list = UMS_CDS_NULL_LIST_HANDLE;
        status = UMS_CDS_CB_STATUS_OK;
    }

    UMS_DM_ROOT_FUNC_EXIT(status);

    return status;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_FreeListCB(UMS_CDS_LIST_HANDLE list_handle,
                            void *priv)

{
    UMS_DM_ROOT_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_GetListObjectCB(UMS_CDS_LIST_HANDLE list_handle,
                                             uint32_t object_index,
                                             void *priv,
                                             UMS_CDS_OBJECT_HANDLE *object,
                                             uint32_t *object_type)
{
   UMS_DM_ROOT_FUNC_ENTRY();
   return UMS_CDS_CB_STATUS_FAILED;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_FreeObjectCB(UMS_CDS_OBJECT_HANDLE object,
                              void *priv)
{
    UMS_DM_ROOT_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_GetLocatedObjectCB(uint32_t item_type,
                                                  const UMS_String locator,
                                                  void *priv,
                                                  UMS_CDS_OBJECT_HANDLE *object)
{
    return UMS_CDS_CB_STATUS_FAILED;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_GetItemRefCB(UMS_CDS_OBJECT_HANDLE object,
                                            void *priv,
                                            uint32_t buffer_length,
                                            uint8_t *refCdsId_buffer)
{
    return UMS_CDS_CB_STATUS_FAILED;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_GetItemRestrictedCB(UMS_CDS_OBJECT_HANDLE object,
                                                   void *priv,
                                                   bool *restricted)
{
    UMS_DM_ROOT_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_FAILED;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_GetItemLocatorCB(UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint32_t buffer_length,
                                             uint8_t *locator_buffer)
{
    UMS_DM_ROOT_FUNC_ENTRY();
    return UMS_CDS_CB_STATUS_FAILED;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_GetDefaultObjFilterCB(void *priv,
                                                     UMS_CDS_FILTER_HANDLE *object_filter)
{
    UMS_DM_ROOT_FUNC_ENTRY();

    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_GetObjectFilterCB(const UMS_String search_criteria,
                                                 void *priv,
                                                 UMS_CDS_FILTER_HANDLE *object_filter)
{
    UMS_DM_ROOT_FUNC_ENTRY();

    /* Search not supported currently */
    return UMS_CDS_CB_STATUS_INVALID_SEARCH;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_FreeObjectFilterCB(UMS_CDS_FILTER_HANDLE object_filter,
                                                  void *priv)
{
    UMS_DM_ROOT_FUNC_ENTRY();

    return UMS_CDS_CB_STATUS_OK;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_GetNumInst(void *client_prop_id,
                                          UMS_CDS_OBJECT_HANDLE object,
                                          void *priv,
                                          uint32_t *num_prop_inst)
{

    UMS_DM_ROOT_FUNC_ENTRY();

    if(NULL != num_prop_inst)
    {
        /* Both the container properties dc:title and upnp:class have only one instance
           hence set the num of property instances to 1 */

        *num_prop_inst = 1;
        return UMS_CDS_CB_STATUS_OK;
    }
    return UMS_CDS_CB_STATUS_INVALID_PARAM;
}

SYSTEM_STATUS Ums_Dm_Root_Cont_ReadConstantStr(void *client_prop_id,uint32_t instance,
                                               UMS_CDS_OBJECT_HANDLE object,void *priv,
                                               uint8_t *prop_value_buffer,uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    UMS_DM_ROOT_CONT_PROP *prop_table_indx = NULL;

    UMS_DM_ROOT_FUNC_ENTRY();

    if((NULL != client_prop_id) && (NULL != prop_value_buffer) && (buffer_length > 0))
    {
        sys_status = UMS_CDS_CB_STATUS_OK;

        prop_table_indx = (UMS_DM_ROOT_CONT_PROP *)client_prop_id;

        switch(prop_table_indx->global_table_prop_id)
        {
            case PROP_INDEX_TITLE:
            {
                snprintf((char *)prop_value_buffer,buffer_length,UMS_DM_ROOT_CONT_NAME);
            }
            break;

            case PROP_INDEX_CLASS:
            {
                snprintf((char *)prop_value_buffer,buffer_length,UMS_DM_ROOT_CONT_CLASS);
            }
            break;

            default:
            sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
            break;
        }
    }

    UMS_DM_ROOT_FUNC_EXIT(sys_status);

    return sys_status;
}

