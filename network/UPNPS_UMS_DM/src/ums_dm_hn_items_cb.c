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
 *  File Name           :  ums_dm_hn_items_cbs.c
 *  Author              :  Madhusudhan N
 *
 *  Description:This file has the implementation of the Item callbacks registered with
 *              UMS for the HN container Item types
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include "type.h"
#include "apitype.h"
#include "api_upnp.h"

#include "system_common.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_common.h"
#include "ums_cds.h"
#include "ums_cds_callbacks.h"
#include "ums_fmt.h"

#include "ma_db_api.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_dm_hn.h"
#include "ums_dm_root_cont.h"
#include "ums_dm_hn_cont_cbs.h"
#include "ums_dm_hn_items.h"
#include "ums_dm_hn_items_cb.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

SYSTEM_STATUS Ums_Dm_Hn_Item_GetNumInst(void * client_prop_id,
                                 UMS_CDS_OBJECT_HANDLE object,
                                 void * priv,
                                 uint32_t *num_prop_inst)
{
    if(NULL != num_prop_inst)
    {
        /* TBD - No. of instances has to be queried from DB */
        *num_prop_inst = 1;
        return UMS_CDS_CB_STATUS_OK;
    }

    return UMS_CDS_CB_STATUS_INVALID_PARAM;
}

SYSTEM_STATUS Ums_Dm_Hn_Item_ReadStringCB(void *client_prop_id,
                                          uint32_t instance,
                                          UMS_CDS_OBJECT_HANDLE object,
                                          void *priv,
                                          uint8_t *prop_value_buffer,
                                          uint32_t buffer_length)
{
    UMS_DM_HN_OBJ_HANDLE *obj_handle = (UMS_DM_HN_OBJ_HANDLE *)object;
    MA_DB_REQUESTED_DATA data;
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    UMS_DM_HN_ITEM_PROP_TABLE_ENTRY *prop_priv = NULL;

    if((NULL != client_prop_id) && (NULL != prop_value_buffer)
        && (buffer_length > 0) && (NULL != obj_handle))
    {
        memset(prop_value_buffer, 0 ,buffer_length);
        prop_priv = (UMS_DM_HN_ITEM_PROP_TABLE_ENTRY *)client_prop_id;

        data.string.string_type = MA_DB_STRING_TYPE_PLAIN_STRING;
        data.string.string_data.plain_string.pString = (char *)prop_value_buffer;
        data.string.string_data.plain_string.string_len = buffer_length;

        MA_DB_Get_Property(obj_handle->object_handle,
                           instance,
                           1,
                           prop_priv->db_prop_id,
                           &data);

        status = UMS_CDS_CB_STATUS_OK;
    }
    return status;
}

SYSTEM_STATUS Ums_Dm_Hn_Item_ReadDurationCB(void *client_prop_id,
                                          uint32_t instance,
                                          UMS_CDS_OBJECT_HANDLE object,
                                          void *priv,
                                          uint8_t *prop_value_buffer,
                                          uint32_t buffer_length)
{
    UMS_DM_HN_OBJ_HANDLE *obj_handle = (UMS_DM_HN_OBJ_HANDLE *)object;
    MA_DB_REQUESTED_DATA data;
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    UMS_DM_HN_ITEM_PROP_TABLE_ENTRY *prop_priv = NULL;

    if((NULL != client_prop_id) && (NULL != prop_value_buffer)
        && (buffer_length > 0) && (NULL != obj_handle))
    {
        prop_priv = (UMS_DM_HN_ITEM_PROP_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 ,buffer_length);

        MA_DB_Get_Property(obj_handle->object_handle,
                           instance,
                           1,
                           prop_priv->db_prop_id,
                           &data);

        (void)UMS_FMT_FormatResDuration((uint32_t) data.ulong_value, prop_value_buffer);

        status = UMS_CDS_CB_STATUS_OK;
    }
    return status;
}


SYSTEM_STATUS Ums_Dm_Hn_Item_ReadLongCB(void *client_prop_id,
                                        uint32_t instance,
                                        UMS_CDS_OBJECT_HANDLE object,
                                        void *priv,
                                        uint8_t *prop_value_buffer,
                                        uint32_t buffer_length)
{
    UMS_DM_HN_OBJ_HANDLE *obj_handle = (UMS_DM_HN_OBJ_HANDLE *)object;
    MA_DB_REQUESTED_DATA data;
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    UMS_DM_HN_ITEM_PROP_TABLE_ENTRY *prop_priv = NULL;

    if((NULL != client_prop_id) && (NULL != prop_value_buffer)
        && (buffer_length > 0) && (NULL != obj_handle))
    {
        prop_priv = (UMS_DM_HN_ITEM_PROP_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 ,buffer_length);

        if(MA_DB_Get_Property(obj_handle->object_handle,
                              instance,
                              1,
                              prop_priv->db_prop_id,
                              &data) == MA_DB_STATUS_OK)
        {
            UMS_FMT_FormatUint32(data.ulong_value,
                                 prop_value_buffer);
        }

        status = UMS_CDS_CB_STATUS_OK;
    }
    return status;
}

