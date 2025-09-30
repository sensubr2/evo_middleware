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
 *  File Name           :  ums_dm_root_cont.c
 *  Author              :  Madhusudhan N
 *
 *  Description:
 ******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <stdint.h>
#include <stdbool.h>

#include "type.h"
#include "apitype.h"
#include "api_upnp.h"
#include "apixdbg.h"
#include "coredbg.h"

#include "system_common.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_common.h"
#include "ums_cds.h"
#include "ums_cds_callbacks.h"

#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_dm_root_cont.h"
#include "ums_dm_root_cont_cbs.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/


struct UMS_CDS_Container f_root_cont = {
              NULL, /* Container ID string */
              UMS_CDS_INVALID_CONT_TYPE,    /* Container type */
              UMS_CDS_INVALID_CONTAINER_ID, /* Parent container ID */
              UMS_CDS_INVALID_ITEM_TYPE,    /* Bound Item type */
              NULL,  /* Priv will be filled later */
              false, /* Restricted */
              false  /* Searchable */
};

const struct UMS_CDS_ContainerCbs f_root_cont_cbs =
{
    Ums_Dm_Root_Cont_BrowseStartCB,
    Ums_Dm_Root_Cont_BrowseEndCB,
    NULL,
    NULL,
    NULL,
    NULL,
    Ums_Dm_Root_Cont_IsDBAvailableCB,
    Ums_Dm_Root_Cont_SortCriteriaToSortOrderCB,
    Ums_Dm_Root_Cont_FreeSortOrderCB,
    NULL,
    Ums_Dm_Root_Cont_GetListCB,
    Ums_Dm_Root_Cont_FreeListCB,
    NULL,
    Ums_Dm_Root_Cont_GetListObjectCB,
    Ums_Dm_Root_Cont_FreeObjectCB,
    NULL,
    NULL,
    Ums_Dm_Root_Cont_GetLocatedObjectCB,
    Ums_Dm_Root_Cont_GetItemRefCB,
    Ums_Dm_Root_Cont_GetItemRestrictedCB,
    Ums_Dm_Root_Cont_GetItemLocatorCB,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    Ums_Dm_Root_Cont_GetDefaultObjFilterCB,
    Ums_Dm_Root_Cont_GetObjectFilterCB,
    Ums_Dm_Root_Cont_FreeObjectFilterCB
};

static UMS_DM_PROPERTY_TABLE_INDEX f_ums_dm_root_prop_list[] =
{
    PROP_INDEX_TITLE,
    PROP_INDEX_CLASS
};

static STATUS Ums_Dm_Register_Root_Cont_Props(void);
static STATUS Ums_Dm_Register_Root_Cont_Props(void);

static UMS_DM_ROOT_CONT_PROP f_root_cont_props[] =
{
    {
        /* dc:title */
        PROP_INDEX_TITLE,
        Ums_Dm_Root_Cont_ReadConstantStr
    },
    {
        /* upnp:class */
        PROP_INDEX_CLASS,
        Ums_Dm_Root_Cont_ReadConstantStr
    },
};

/******************************************************************************
 * @brief   This function returns whether a property of the root container is a REQUIRED
 *          property or not
 *
 *
 * @param[in]   prop_id - Global property table index of the root container property
 *
 * @return       true - If it is required
 *               false : If it is not required
 *
 ******************************************************************************/

static bool Ums_Dm_Root_Cont_IsReqProp(UMS_DM_PROPERTY_TABLE_INDEX prop_id)
{
    prop_id = prop_id;

    /* Currently Root container has only two properties dc:title and upnp:class
       and both are REQUIRED */
    return true;
}

/******************************************************************************
 * @brief   This function Registers the root container properties with UMS
 *
 *
 * @param[in]   None
 *
 * @return       OK - If success
 *               NOT_OK : If failure
 *
 ******************************************************************************/

static STATUS Ums_Dm_Register_Root_Cont_Props()
{
    STATUS status = OK;
    const struct UMS_CDS_Container_Props *gp_table_instance = NULL;
    struct UMS_CDS_PropertyCbs prop_cbs = {Ums_Dm_Root_Cont_GetNumInst,
                                           NULL,
                                           NULL,
                                           NULL};
    bool required_property = false;
    USHORT indx = 0;
    SYSTEM_STATUS sys_status;
    uint32_t cont_type = f_root_cont.container_type;
    UMS_DM_ROOT_CONT_PROP *prop_table = f_root_cont_props;

    UMS_DM_ROOT_FUNC_ENTRY();

    for (indx = 0; indx<ARRAY_SIZE(f_root_cont_props); prop_table++, indx++)
    {
        gp_table_instance = UMS_DM_GetGlobalPropertyInstance(prop_table->global_table_prop_id);
        required_property = Ums_Dm_Root_Cont_IsReqProp(prop_table->global_table_prop_id);
        prop_cbs.read_prop_cb = prop_table->prop_read_callback;

        if(gp_table_instance->enabled & UMS_DM_ROOT_BMASK)
        {
            sys_status = UMS_CDS_RegisterContainerProp(cont_type,
                                                       gp_table_instance->ums_property_id,
                                                       required_property,
                                                       prop_table,
                                                       &prop_cbs);
            if(sys_status != UMS_CDS_STATUS_OK)
            {
                UMS_DM_ROOT_ERR(("Failed to register Container prop global_table_prop_id = %u status = %u",\
                              prop_table->global_table_prop_id, sys_status));
                status = NOT_OK;
                break;
            }
        }
    }

    UMS_DM_ROOT_FUNC_EXIT(status);

    return status;
}

/******************************************************************************
 * @brief   This function Initialises the root container
 *          Registers a container type for root container
 *          Registers an instance of root container type
 *          Registers the properties associated with root container with UMS
 *
 * @param[in]   None
 *
 * @return       OK - If success
 *               NOT_OK : If failure
 *
 ******************************************************************************/

STATUS UMS_DM_Root_Cont_Init()
{
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    uint32_t alloc_cont_id = 0;
    uint32_t cont_type = 0;
    struct UMS_CDS_Container *cont = &f_root_cont;
    STATUS status = NOT_OK;

    UMS_DM_ROOT_FUNC_ENTRY();

    sys_status = UMS_CDS_RegisterContainerType(&f_root_cont_cbs,
                                               &cont_type);

    if(UMS_CDS_STATUS_OK == sys_status)
    {
        cont->container_type = cont_type;
        cont->priv = cont;

        sys_status  = UMS_CDS_RegisterContainer(cont, UMS_CDS_ROOT_CONTAINER_ID,
                                                &alloc_cont_id);
    }

    if(UMS_CDS_STATUS_OK == sys_status)
    {
        status = Ums_Dm_Register_Root_Cont_Props();
    }

    return status;
}

/******************************************************************************
 * @brief   Returns the pointer to the property table having the
 *                  index of properties supported by Root plugin
 *
 * @param[in]   None
 *
 * @return       : Pointer to UMS_DM_PROPERTY_TABLE_INDEX if successful
 *                  NULL on failure
 *
 ******************************************************************************/

UMS_DM_PROPERTY_TABLE_INDEX *UMS_DM_ROOT_CONT_GetContainerIndexList(uint32_t *num_of_props)
{
    UMS_DM_PROPERTY_TABLE_INDEX * prop_list = NULL;

    if(NULL != num_of_props)
    {
        *num_of_props = ARRAY_SIZE(f_ums_dm_root_prop_list);
         prop_list = f_ums_dm_root_prop_list;
    }

    return prop_list;
}


