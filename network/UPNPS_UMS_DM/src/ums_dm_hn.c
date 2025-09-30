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
 *  File Name           :  ums_dm_hn.c
 *  Author              :  Madhusudhan N
 *
 *  Description: This file contains the implementaion of the UMS plugin for HN container
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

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

#include "ma_db_api.h"

#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_dm_hn.h"
#include "ums_dm_root_cont.h"
#include "ums_dm_hn_cont_cbs.h"
#include "ums_dm_hn_items.h"
#include "ums_dm_hn_items_cb.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

struct UMS_CDS_Container f_hn_cont = {
              (UMS_String)MA_DB_CONTAINER_ID_HN, /* Container ID string */
              UMS_CDS_INVALID_CONT_TYPE, /* Container type */
              UMS_CDS_ROOT_CONTAINER_ID, /* Parent container ID */
              UMS_CDS_INVALID_ITEM_TYPE,    /* Bound Item type */
              NULL,  /* Priv will be filled later */
              false, /* Restricted */
              true   /* Searchable */
};

const struct UMS_CDS_ContainerCbs f_hn_cont_cbs =
{
    Ums_Dm_Hn_Cont_BrowseStartCB,
    Ums_Dm_Hn_Cont_BrowseEndCB,
    Ums_Dm_Hn_Cont_SearchStartCB,
    Ums_Dm_Hn_Cont_SearchEndCB,
    Ums_Dm_Hn_Cont_UpdateObjStartCB,
    Ums_Dm_Hn_Cont_UpdateObjCommitCB,
    Ums_Dm_Hn_Cont_IsDBAvailableCB,
    Ums_Dm_Hn_Cont_SortCriteriaToSortOrderCB,
    Ums_Dm_Hn_Cont_FreeSortOrderCB,
    Ums_Dm_Hn_Cont_UpdateCDSFilter,
    Ums_Dm_Hn_Cont_GetListCB,
    Ums_Dm_Hn_Cont_FreeListCB,
    Ums_Dm_Hn_Cont_NumOfListObjs,
    Ums_Dm_Hn_Cont_GetListObjectCB,
    Ums_Dm_Hn_Cont_FreeObjectCB,
    Ums_Dm_Hn_Cont_NumOfObjProps,
    Ums_Dm_Hn_Cont_GetObjPropCb,
    Ums_Dm_Hn_Cont_GetLocatedObjectCB,
    Ums_Dm_Hn_Cont_GetItemRefCB,
    Ums_Dm_Hn_Cont_GetItemRestrictedCB,
    Ums_Dm_Hn_Cont_GetItemLocatorCB,
    Ums_Dm_Hn_Cont_GetContainerObj,
    Ums_Dm_Hn_Cont_GetExtContainerInfo,
    Ums_Dm_Hn_Cont_FreeExtContainerInfo,
    Ums_Dm_Hn_Cont_GetExtContUpdateId,
    Ums_Dm_Hn_Cont_GetUpdatedExtConts,
    Ums_Dm_Hn_Cont_FreeUpdatedExtConts,
    Ums_Dm_Hn_Cont_DestroyObjectCB,
    Ums_Dm_Hn_Cont_GetDefaultObjFilterCB,
    Ums_Dm_Hn_Cont_GetObjectFilterCB,
    Ums_Dm_Hn_Cont_FreeObjectFilterCB
};

/* This table has to be updated with all the properties used by HN plugin irrespective
  of which container/item the property is used for */
static UMS_DM_PROPERTY_TABLE_INDEX f_ums_dm_hn_prop_list[] =
{
    PROP_INDEX_TITLE,
    PROP_INDEX_CLASS,
    PROP_INDEX_RES,
    PROP_INDEX_RES_DURATION,
    PROP_INDEX_RES_PROTOCOL_INFO,
    PROP_INDEX_RES_BITRATE,
    PROP_INDEX_ALBUM_ART_URI,
    PROP_INDEX_UPNP_GENRE,
    PROP_INDEX_DESCRIPTION,
    PROP_INDEX_LONG_DESCRIPTION,
    PROP_INDEX_RATING,
    PROP_INDEX_DIRECTOR,
    PROP_INDEX_ACTOR
};

static STATUS Ums_Dm_Hn_Cont_Init(void);
static STATUS Ums_Dm_Register_Hn_Cont_Props(void);

static UMS_DM_CONT_PROP f_hn_cont_props[] =
{
    {
        /* dc:title */
        PROP_INDEX_TITLE,
        MA_DB_PROPERTY_TITLE,
        Ums_Dm_Hn_Cont_ReadContanierProp
    },
    {
        /* upnp:class */
        PROP_INDEX_CLASS,
        MA_DB_PROPERTY_CLASS,
        Ums_Dm_Hn_Cont_ReadContanierProp
    },
};


static bool Ums_Dm_Hn_Cont_IsReqProp(UMS_DM_PROPERTY_TABLE_INDEX prop_id)
{
    bool ret_val = false;

    switch(prop_id)
    {
        case PROP_INDEX_TITLE:
        case PROP_INDEX_CLASS:
            ret_val = true;
            break;
        default:
            break;
    }

    return ret_val;
}

STATUS UMS_DM_HN_Plugin_Init(void)
{
    STATUS status = NOT_OK;

    /* Register the HN container first */
    status = Ums_Dm_Hn_Cont_Init();

    if(OK == status)
    {
        /* Register the properties for the HN container */
        status = Ums_Dm_Register_Hn_Cont_Props();
    }

    if(OK == status)
    {
        /* Register the Item types and properties for each item type */
        status = Ums_Dm_Hn_Register_Item_Types();
    }

    if(OK == status)
    {
        if(MA_DB_STATUS_OK != MA_DB_Init())
        {
            status = NOT_OK;
        }
    }

    return status;
}

STATUS UMS_DM_HN_Plugin_Term(void)
{
    STATUS status = OK;

    if(MA_DB_STATUS_OK != MA_DB_Term())
    {
        status = NOT_OK;
    }

    return status;
}

static STATUS Ums_Dm_Hn_Cont_Init()
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    uint32_t alloc_cont_id;
    uint32_t cont_type;
    struct UMS_CDS_Container *cont = &f_hn_cont;
    STATUS status = NOT_OK;

    UMS_DM_HN_FUNC_ENTRY();

    /* First register the container type for HN container */
    sys_status = UMS_CDS_RegisterContainerType(&f_hn_cont_cbs,
                                               &cont_type);

    if(UMS_CDS_STATUS_OK == sys_status)
    {
        cont->container_type = cont_type;
        cont->priv = cont->cont_id_str;

        /* Register an instance of HN container type */
        sys_status  = UMS_CDS_RegisterContainer(cont, UMS_CDS_INVALID_CONTAINER_ID,
                                                &alloc_cont_id);
    }

    status = (sys_status == UMS_CDS_STATUS_OK ? OK : NOT_OK);

    return status;
}

static STATUS Ums_Dm_Register_Hn_Cont_Props()
{
    STATUS status = OK;
    const struct UMS_CDS_Container_Props *gp_table_instance = NULL;
    struct UMS_CDS_PropertyCbs prop_cbs = {Ums_Dm_Hn_Cont_GetNumInst,
                                           NULL,
                                           NULL,
                                           NULL};
    bool required_property = false;
    USHORT indx = 0;
    USHORT max_size = ARRAY_SIZE(f_hn_cont_props);
    SYSTEM_STATUS sys_status;
    uint32_t cont_type = f_hn_cont.container_type;
    UMS_DM_CONT_PROP *prop_table = f_hn_cont_props;

    UMS_DM_HN_FUNC_ENTRY();

    for (indx = 0; indx<max_size; prop_table++, indx++)
    {
        gp_table_instance = UMS_DM_GetGlobalPropertyInstance(prop_table->global_table_prop_id);
        required_property = Ums_Dm_Hn_Cont_IsReqProp(prop_table->global_table_prop_id);
        prop_cbs.read_prop_cb = prop_table->prop_read_callback;

        if(gp_table_instance->enabled & UMS_DM_HN_BMASK)
        {
            sys_status = UMS_CDS_RegisterContainerProp(cont_type,
                                                       gp_table_instance->ums_property_id,
                                                       required_property,
                                                       prop_table,
                                                       &prop_cbs);
            if(sys_status != UMS_CDS_STATUS_OK)
            {
                UMS_DM_HN_DBG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE, __func__,
                               "Failed to register Container prop global_table_prop_id = %u status = %u",\
                              prop_table->global_table_prop_id, sys_status));
                status = NOT_OK;
                break;
            }
        }
    }

    UMS_DM_HN_FUNC_EXIT(status);

    return status;
}


void Ums_Dm_Hn_Get_Cont_Priv(void ** priv)
{
    *priv = (void *)f_hn_cont.cont_id_str;
}

uint32_t Ums_Dm_Hn_Get_Cont_Type()
{
    return f_hn_cont.container_type;
}

UMS_DM_PROPERTY_TABLE_INDEX *UMS_DM_HN_Plugin_GetContainerIndexList(uint32_t *num_of_props)
{
    if(num_of_props != NULL)
    {
        *num_of_props = ARRAY_SIZE(f_ums_dm_hn_prop_list);
        return f_ums_dm_hn_prop_list;
    }
    return NULL;
}


