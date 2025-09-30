/*
 * Copyright (c) NDS Limited 2011
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#include <stdint.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "system_common.h"

#include "ums_common.h"
#include "ums_diag.h"
#include "ums_mem.h"
#include "ustring.h"
#include "ums_cds.h"

#include "cds_dispatcher.h"

#include "cds_items.h"

/*******************/
/* Local Variables */
/*******************/
static struct cdss_item *f_item_types = NULL;

static uint32_t f_num_item_types = 0u;

/**********************/
/* Exported Functions */
/**********************/

void UMS_CDSS_ITEM_Init(void)
{
    f_item_types = NULL;
    f_num_item_types = 0u;
}

void UMS_CDSS_ITEM_Term(void)
{
    if (f_item_types != NULL)
    {
        (void)UMS_SV_free(f_item_types);
    }
}

SYSTEM_STATUS UMS_CDSS_ITEM_addItemType(const struct cdss_item *item,
                                        uint32_t *type_handle)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint32_t tmp_handle;

    UMS_DECLARE_FN();

    if (SYSTEM_STATUS_IS_OK(
                UMS_CDSS_ITEM_findItemType(item->prefix,
                                           &tmp_handle)))
    {
        UMS_LOG_ERROR(("Attempt to re-register item type prefix %s", item->prefix));
    }
    else
    {
        struct cdss_item *new_item_types;
        size_t mem_size = sizeof(*f_item_types) * (size_t)(f_num_item_types + 1u);

        new_item_types = UMS_SV_realloc(f_item_types, mem_size);

        if (new_item_types != NULL)
        {
            uint32_t hdl = f_num_item_types;

            f_item_types = new_item_types;
            f_num_item_types++;

            (void)ustrncpy(f_item_types[hdl].prefix, item->prefix,
                    UMS_CDS_MAX_PREFIX_LEN);
            f_item_types[hdl].prefix[UMS_CDS_MAX_PREFIX_LEN] = 0u;
            f_item_types[hdl].pg_id = item->pg_id;
            f_item_types[hdl].priv = item->priv;
            f_item_types[hdl].bound_cont_id = item->bound_cont_id;

            *type_handle = hdl;
            status = UMS_STATUS_OK;
        }
        else
        {
            UMS_LOG_ERROR(("UMS_SV_realloc failed"));
        }
    }

    return status;

}

SYSTEM_STATUS UMS_CDSS_ITEM_findItemType(const UMS_String prefix,
                                          uint32_t *type_handle)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;
    uint32_t i;
    uint32_t len = 0u;

    UMS_DECLARE_FN();

    len = ustrlen(prefix);

    if ((len > UMS_CDS_MAX_PREFIX_LEN) ||
        (len == 0u))
    {
        UMS_LOG_ERROR(("Item prefix length invalid (%u bytes, max %u)",
                len, UMS_CDS_MAX_PREFIX_LEN));
    }
    else
    {
        for (i = 0u; i < f_num_item_types; i++)
        {
            if (ustrncmp(f_item_types[i].prefix, prefix, UMS_CDS_MAX_PREFIX_BUFSIZE)
                    == 0)
            {
                *type_handle = i;
                status = UMS_STATUS_OK;
                break;
            }
        }
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_ITEM_getPG(uint32_t type_handle,
                                  uint32_t *pg_id)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;

    UMS_DECLARE_FN();

    if (type_handle >= f_num_item_types)
    {
        UMS_LOG_ERROR(("Invalid type_handle"));
    }
    else
    {
        *pg_id = f_item_types[type_handle].pg_id;
        status = UMS_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_ITEM_getContainerId(uint32_t type_handle,
                                           uint32_t *cont_id)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;

    UMS_DECLARE_FN();

    if (type_handle >= f_num_item_types)
    {
        UMS_LOG_ERROR(("Invalid type_handle"));
    }
    else
    {
        *cont_id = f_item_types[type_handle].bound_cont_id;
        status = UMS_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_ITEM_getDetails(uint32_t type_handle,
                                       const struct cdss_item **item)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;

    UMS_DECLARE_FN();

    if (type_handle >= f_num_item_types)
    {
        UMS_LOG_ERROR(("Invalid type_handle"));
    }
    else
    {
        *item = &f_item_types[type_handle];
        status = UMS_STATUS_OK;
    }

    return status;
}

SYSTEM_STATUS UMS_CDSS_ITEM_bindToContainer(uint32_t type_handle,
                                            uint32_t container_id)
{
    SYSTEM_STATUS status = UMS_STATUS_FAILED;

    UMS_DECLARE_FN();

    if (type_handle >= f_num_item_types)
    {
        UMS_LOG_ERROR(("Invalid type_handle"));
    }
    else
    {
        f_item_types[type_handle].bound_cont_id = container_id;
        status = UMS_STATUS_OK;
    }

    return status;
}

uint32_t UMS_CDSS_ITEM_getNumItemTypes(void)
{
    return f_num_item_types;
}

