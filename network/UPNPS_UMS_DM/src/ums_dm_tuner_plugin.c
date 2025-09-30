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
*  Project Name      : Companion Device
*  Task/Module Name  : Tuner Container
*  File Name         : ums_dm_tuner_plugin.c
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the definitions of the functions required to register container,
*                      item properties, and to allocate and free search and sort filters and list handle
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/

#include <stdio.h>
#include "type.h"
#include "device.h"

#include "apitype.h"
#include "api_upnp.h"
#include "ums_cds.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_dm_mw_if.h"
#include "ums_dm.h"
#include "ums_dm_init_handler.h"
#include "ums_dm_tuner_plugin.h"
#include "ums_dm_tuner_plugin_cbs.h"
/*For debugs*/
#include "coredbg.h"
#include "apixdbg.h"

/*lint +e19 +e612 +e49 +e601 +e606 +e607 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e553 */

/*This is added to remove pclint warning. TRUE and FALSE is getting redefined in systemutil_xml_private.h.
  This needs to be removed once system_util_xml header file placements are resolved*/
#undef TRUE
#undef FALSE

/*Static Function Declarations*/

/*#defines for tuner container*/
#define UMS_DM_LIVE_STREAMING_URL_SCHEME                "http://"

/* CQ 1482892 List of Callbacks supported by TUNER Container*/
static struct UMS_CDS_ContainerCbs f_tuner_cont_cbs =
{
    TUNERContainer_BrowseStart,
    TUNERContainer_BrowseEnd,
    TUNERContainer_SearchStart,
    TUNERContainer_SearchEnd,
    NULL,   /*Update object not supported*/
    NULL,   /*Update object commit not supported*/
    TUNERContainer_IsDbAvailable,
    TUNERContainer_SortCriteriaToSortOrder,
    TUNERContainer_FreeSortOrder,
    NULL,   /* update_cds_filter_cb not supported */
    TUNERContainer_GetList,
    TUNERContainer_FreeList,
    NULL,   /*GetNumListObj not supported*/
    TUNERContainer_GetListObject,
    TUNERContainer_FreeObject,
    NULL,   /*GetNumObjProps not supported*/
    NULL,   /*GetObjProp not supported*/
    TUNERContainer_GetLocatedObject,
    TUNERContainer_GetItemRefId,
    TUNERContainer_GetItemRestricted,
    TUNERContainer_GetItemLocator,
    NULL, /* get_ext_container_obj */
    NULL, /* get_ext_container_info */
    NULL, /* free_ext_container_info */
    NULL, /* get_ext_cont_update_id_cb */
    NULL, /* get_updated_ext_conts_cb */
    NULL, /* free_updated_ext_conts_cb */
    NULL, /*Destroy object  is not supported*/
    TUNERContainer_GetDefaultObjectFilter,
    TUNERContainer_CdsGetObjectFilter,
    TUNERContainer_FreeObjectFilter,
};

/* CQ 1482892 */
static struct UMS_CDS_ItemCbs f_tuner_cont_item_cbs = {
    NULL
};

#define TUNER_CONTAINER_FEATURE_NAME          "TUNER"
#define CDS_FEATURE_VERSION                   (1)
#define OBJECT_ID_LIST_LENGTH                 (11)

/*Static data structures for tuner container plugin*/
/*Following are the list of containers which needs to be registered with UMS client*/
static struct UMS_CDS_Container f_tuner_cont = {NULL, UMS_CDS_INVALID_CONT_TYPE, UMS_CDS_ROOT_CONTAINER_ID,
                                                UMS_CDS_INVALID_ITEM_TYPE, NULL, true, true};

/*This holds the UMS Id of tuner container after registration with UMS*/
ULONG f_tuner_container_id;

/* CQ 1482892 */
static STATUS TunerContainer_Cont_Init(void);
static STATUS TunerContainer_RegisterContainerProps(void);
static STATUS TunerContainer_RegisterItemProps(void);

static UMS_DM_SUB_MODULE f_sub_modules[] =
{
    {"Tuner Container Init",TunerContainer_Cont_Init, NULL},
    {"Tuner Container Prop Init",TunerContainer_RegisterContainerProps ,NULL},
    {"Tuner Item Props Init", TunerContainer_RegisterItemProps, NULL},
    {"Tuner Container DB Init", TunerContainer_DB_Init, TunerContainer_DB_Term}
};

static UMS_DM_PROPERTY_TABLE_INDEX f_tunercont_prop_list[] =
{
    PROP_INDEX_TITLE,
    PROP_INDEX_CLASS,
    PROP_INDEX_RES,
    PROP_INDEX_RES_PROTOCOL_INFO,
    PROP_INDEX_CHANNEL_ID,
    PROP_INDEX_CHANNEL_ID_TYPE,
    PROP_INDEX_CHANNEL_NR,
    PROP_INDEX_CHANNEL_NAME,
    PROP_INDEX_GENRE,
    PROP_INDEX_GENRE_EXTENDED,
    PROP_INDEX_FLAGS,
    PROP_INDEX_FLAGS_HD,
    PROP_INDEX_SFLAGS,
    PROP_INDEX_SFLAGS_MANUALLY_ADDED,
    PROP_INDEX_SFLAGS_IN_BOUQUET,
    PROP_INDEX_SFLAGS_HAS_CA
};

/*List of UMS property with callback details and client property mapping details*/
static TUNERCONT_CLIENT_PROP_DETAILS f_tunercont_prop_table[] =
{
    /*dc:title*/
    {
        TUNERCONT_EVENT_PROP_TITLE,
        PROP_INDEX_TITLE,
        TUNERContainer_GetPropertyString
    },
    /*upnp:class*/
    {
        TUNERCONT_EVENT_PROP_CLASS,
        PROP_INDEX_CLASS,
        TUNERContainer_GetPropertyString
    },
    /*res*/
    {
        TUNERCONT_EVENT_PROP_RES,
        PROP_INDEX_RES,
        TUNERContainer_GetPropertyString
    },
    /* res@protocolinfo*/
    {
        TUNERCONT_EVENT_PROP_RES_PROTOCOL_INFO,
        PROP_INDEX_RES_PROTOCOL_INFO,
        TUNERContainer_GetPropertyString
    },
    /* upnp:channelID */
    {
        TUNERCONT_EVENT_PROP_SERVICE_ID,
        PROP_INDEX_CHANNEL_ID,
        TUNERContainer_GetServiceID
    },
    /* upnp:channelID@type */
    {
        TUNERCONT_EVENT_PROP_SERVICE_ID_TYPE,
        PROP_INDEX_CHANNEL_ID_TYPE,
        TUNERContainer_GetPropertyString
    },
    /* upnp:channelNr */
    {
        TUNERCONT_EVENT_PROP_SERVICE_NUMBER,
        PROP_INDEX_CHANNEL_NR,
        TUNERContainer_GetPropertyShort
    },
    /* upnp:channelName */
    {
        TUNERCONT_EVENT_PROP_SERVICE_NAME,
        PROP_INDEX_CHANNEL_NAME,
        TUNERContainer_GetPropertyString
    },
    /* vx:X_genre */
    {
        TUNERCONT_EVENT_PROP_GENRE,
        PROP_INDEX_GENRE,
        TUNERContainer_GetPropertyInteger
    },
    /* vx:X_genre@extended */
    {
        TUNERCONT_EVENT_PROP_SUB_GENRE,
        PROP_INDEX_GENRE_EXTENDED,
        TUNERContainer_GetPropertyString
    },
    /* vx:X_flags*/
    {
        TUNERCONT_EVENT_PROP_FLAGS,
        PROP_INDEX_FLAGS,
        TUNERContainer_GetPropertyString
    },
    /* vx:X_flags@hd*/
    {
        TUNERCONT_EVENT_PROP_FLAGS_HD,
        PROP_INDEX_FLAGS_HD,
        TUNERContainer_GetPropertyByte
    },
    /* vx:X_serviceFlags*/
    {
        TUNERCONT_EVENT_PROP_SERVICE_FLAGS,
        PROP_INDEX_SFLAGS,
        TUNERContainer_GetPropertyString
    },
    /* vx:X_serviceFlags@manuallyAdded */
    {
        TUNERCONT_EVENT_PROP_SFLAGS_MANUALLY_ADDED,
        PROP_INDEX_SFLAGS_MANUALLY_ADDED,
        TUNERContainer_GetPropertyString
    },
    /* vx:X_serviceFlags@inBouquet */
    {
        TUNERCONT_EVENT_PROP_SFLAGS_IN_BOUQUET,
        PROP_INDEX_SFLAGS_IN_BOUQUET,
        TUNERContainer_GetPropertyString
    },
        /* vx:X_serviceFlags@hasCA */
    {
        TUNERCONT_EVENT_PROP_SFLAGS_HAS_CA,
        PROP_INDEX_SFLAGS_HAS_CA,
        TUNERContainer_GetPropertyString
    }
};

/* CQ 1482892 */
/* List of properties used for Tuner container and its assocated read callbacks */
static TUNERCONT_CLIENT_CONT_PROP_DETAILS f_tuner_cont_props[] =
{
    {
        /* dc:title */
        PROP_INDEX_TITLE,
        TUNERContainer_ReadContProp
    },
    {
        /* upnp:class */
        PROP_INDEX_CLASS,
        TUNERContainer_ReadContProp
    },
};

/***************************************************************************
 *
 *  Function Name : TUNERContainer_Init
 *  Description   : Initialises the tuner container plugin
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK - If successfully initialsed
 *                  NOT_OK  - On failure
 ******************************************************************************/

STATUS TUNERContainer_Init()
{
    STATUS status;

    status = UMS_DM_Init_Handler(f_sub_modules, ARRAY_SIZE(f_sub_modules));

    return status;
}

/***************************************************************************
 *
 *  Function Name : TUNERContainer_Term
 *  Description   : Terminates the Tuner container plugin
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK - If successfully initialsed
 *                  NOT_OK  - On failure
 ******************************************************************************/

STATUS TUNERContainer_Term()
{
    STATUS status;

    status = UMS_DM_Term_Handler(f_sub_modules, ARRAY_SIZE(f_sub_modules));

    return status;
}

/***************************************************************************
 *
 *  Function Name : TunerContainer_Cont_Init
 *  Description   : This function registers the TUNER container with UMS
 *                  Registers the container type for TUNER container
 *                  Registers an item type that is bound with TUNER container
 *                  Registers the instance of EPG container type
 *
 *  Parameters    : None
 *  Changes       : Registers the TUNER container
 *  Returns       : OK - If registration was successful
 *                  NOT_OK - If registration failed
 *
 ******************************************************************************/
static STATUS TunerContainer_Cont_Init()
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status;
    struct UMS_CDS_Container *cont = &f_tuner_cont;

    TUNERCONT_FUNC_ENTRY();

    /* First register the container type for Tuner container */
    sys_status = UMS_CDS_RegisterContainerType(&f_tuner_cont_cbs,
                                               &(cont->container_type));

    if(UMS_CDS_STATUS_OK == sys_status)
    {
        /* Register the Item type to be bound with Tuner container */
        sys_status = UMS_CDS_RegisterItemType((const UMS_String)TUNERCONT_CDS_ID_PREFIX,
                                             &f_tuner_cont_item_cbs,
                                             &(cont->bound_item_type));

        if(sys_status == UMS_CDS_STATUS_OK)
        {
            cont->priv = cont;

            /* Register the Tuner container with UMS client*/
            sys_status = UMS_CDS_RegisterContainer(cont,UMS_CDS_INVALID_CONTAINER_ID,
                                                  (uint32_t *)&f_tuner_container_id);

            if(sys_status == UMS_CDS_STATUS_OK)
            {
                status = OK;
                TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                            __FUNCTION__,
                            "Tuner Container init success container_type = %u Item type = %u cont_id = %u",
                            cont->container_type, cont->bound_item_type, f_tuner_container_id));
            }
            else
            {
                TUNERCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,
                            "UMS_CDS_RegisterContainer failed"));
            }
        }
        else
        {
            TUNERCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,
                        "UMS_CDS_RegisterItemType failed"));
        }
    }
    else
    {
        TUNERCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,
                    "UMS_CDS_RegisterContainerType failed"));
    }

    TUNERCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_GetContainerIndexList
 *  Description   : This funtion is called by UMS client to fetch the property list
 *                  supported by TUNER Container
 *
 *  Parameters    : Pointer to the variable to hold the number of properties.
 *  Changes       :
 *  Returns       : Array to list or properties exposed by EPG Container
 *
 ******************************************************************************/
UMS_DM_PROPERTY_TABLE_INDEX *TUNERContainer_GetContainerIndexList(uint32_t *num_of_props)
{
    UMS_DM_PROPERTY_TABLE_INDEX *prop_table_index = NULL;
    if(num_of_props != NULL)
    {
        *num_of_props = sizeof(f_tunercont_prop_list)/sizeof(UMS_DM_PROPERTY_TABLE_INDEX);
        prop_table_index = f_tunercont_prop_list;
    }
    return prop_table_index;
}

/*******************************************************************************
 *  Function Name : IsRequiredProperty
 *  Description   : Function to check if a property is reuqired or not.
 *
 *  Parameters    : [in]prop_id: Property to check
 *  Changes       :
 *  Returns       : TRUE if required, else FALSE
 *
 ******************************************************************************/
static BOOLEAN IsRequiredProperty(TUNERCONT_EVENT_PROPERTY prop_idx)
{
    BOOLEAN req_prop = FALSE;
    TUNERCONT_FUNC_ENTRY();

    switch(prop_idx)
    {
        case TUNERCONT_EVENT_PROP_CLASS:
        case TUNERCONT_EVENT_PROP_TITLE:
        case TUNERCONT_EVENT_PROP_RES_PROTOCOL_INFO:
        case TUNERCONT_EVENT_PROP_SERVICE_ID_TYPE:
        case TUNERCONT_EVENT_PROP_FLAGS_HD:
        case TUNERCONT_EVENT_PROP_SFLAGS_MANUALLY_ADDED:
        case TUNERCONT_EVENT_PROP_SFLAGS_IN_BOUQUET:
        case TUNERCONT_EVENT_PROP_SFLAGS_HAS_CA:
        {
            req_prop = TRUE;
            break;
        }
        default:
            break;
    }
    TUNERCONT_FUNC_EXIT(OK);
    return req_prop;
}

/***************************************************************************
 *
 *  Function Name : TunerContainer_RegisterContainerProps
 *  Description   : This function registers the properties associated with TUNER container with UMS
 *
 *  Parameters    : None
 *  Returns       : OK - If registration was successful
 *                  NOT_OK - If registration failed
 *
 ******************************************************************************/

static STATUS TunerContainer_RegisterContainerProps()
{
    STATUS status = OK;
    const struct UMS_CDS_Container_Props *gp_table_instance = NULL;
    struct UMS_CDS_PropertyCbs prop_cbs = {TUNERContainer_ContGetNumOfPropertyInst,
                                           NULL,
                                           NULL,
                                           NULL};
    BOOLEAN required_property = TRUE;
    USHORT indx = 0;
    USHORT max_size = ARRAY_SIZE(f_tuner_cont_props);
    SYSTEM_STATUS sys_status;
    uint32_t cont_type = f_tuner_cont.container_type;
    TUNERCONT_CLIENT_CONT_PROP_DETAILS *prop_table = f_tuner_cont_props;

    for (indx = 0; indx<max_size; prop_table++, indx++)
    {
        gp_table_instance = UMS_DM_GetGlobalPropertyInstance(prop_table->global_table_prop_id);
        prop_cbs.read_prop_cb = prop_table->prop_read_callback;

        if(gp_table_instance->enabled & UMS_DM_TUNER_BMASK)
        {
            sys_status = UMS_CDS_RegisterContainerProp(cont_type,
                                                       gp_table_instance->ums_property_id,
                                                       (bool)required_property,
                                                       prop_table,
                                                       &prop_cbs);
            if(sys_status != UMS_CDS_STATUS_OK)
            {
                TUNERCONT_DBG((CORE_SEVERITY_CRITICAL,
                                 INS_FILE_LINE,
                                 __FUNCTION__,
                                "Failed to register Container prop global_table_prop_id = %u status = %u",\
                                prop_table->global_table_prop_id, sys_status));

                status = NOT_OK;
                break;
            }
        }
    }

    return status;
}

/*******************************************************************************
 *  Function Name : TUNERContainer_RegisterItemProps
 *  Description   : This funtion is called by UMS to register the item properties
 *                  for TUNER conatiner with UMS.
 *
 *  Parameters    :
 *  Changes       : Registers the item properties of TUNER container
 *  Returns       : OK => If any of the properties are registered successfully else NOT_OK
 *
 ******************************************************************************/
static STATUS TunerContainer_RegisterItemProps()
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status = UMS_CDS_STATUS_FAILED;
    STATUS prop_reg_status = OK;
    TUNERCONT_EVENT_PROPERTY prop_idx;
    BOOLEAN required_property;
    const struct UMS_CDS_Container_Props *tunercont_global_prop = NULL;
    /*Structure holding the property callbacks*/
    struct UMS_CDS_PropertyCbs tunercont_prop_cbs = {TUNERContainer_GetNumOfPropertyInst,NULL,NULL,NULL};
    ULONG item_type = f_tuner_cont.bound_item_type;

    TUNERCONT_FUNC_ENTRY();

    for(prop_idx = TUNERCONT_EVENT_PROP_TITLE;prop_idx < TUNERCONT_EVENT_MAX_PROP; prop_idx++)
    {
        tunercont_global_prop = UMS_DM_GetGlobalPropertyInstance(f_tunercont_prop_table[prop_idx].global_table_prop_id);

        if(tunercont_global_prop->enabled & UMS_DM_TUNER_BMASK)
        {
            required_property = IsRequiredProperty(prop_idx);

            tunercont_prop_cbs.read_prop_cb = f_tunercont_prop_table[prop_idx].prop_read_callback;

            TUNERCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Registering item %d with CDS for TUNER Container",prop_idx));

            /* CQ 1482892 */
            sys_status = UMS_CDS_RegisterItemProp(item_type,
                                                  tunercont_global_prop->ums_property_id,
                                                  (bool)required_property,
                                                  (void *)(&f_tunercont_prop_table[prop_idx].client_prop_id),
                                                   &tunercont_prop_cbs);

            if(!SYSTEM_STATUS_IS_OK(sys_status))
            {
                prop_reg_status = NOT_OK;
                TUNERCONT_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Registering item %d with CDS Failed",prop_idx));
                break;
            }
        }
    }

    if(prop_reg_status == OK)
    {
        status = OK;
    }

    TUNERCONT_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *  Function Name : TUNERContainer_RegisterFeature
 *  Description   : This funtion is called by UMS to register the TUNER as a feature
 *                  to UMS
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK => If the feature is registered successfully else NOT_OK
 *
 ******************************************************************************/
STATUS TUNERContainer_RegisterFeature()
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status;
    UBYTE object_id_list[OBJECT_ID_LIST_LENGTH];

    TUNERCONT_FUNC_ENTRY();

    snprintf((char *)object_id_list,OBJECT_ID_LIST_LENGTH,"%lu",f_tuner_container_id);

    sys_status = UMS_CDS_RegisterFeature((const UMS_String)TUNER_CONTAINER_FEATURE_NAME,object_id_list,CDS_FEATURE_VERSION);
    if (SYSTEM_STATUS_IS_OK(sys_status))
    {
        status = OK;
    }

    TUNERCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : TUNERContainer_GetItemType
 *  Description   : Returns the item type registered for items associated with TUNER container
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG - Item type
 *
 *
 ******************************************************************************/

uint32_t TUNERContainer_GetItemType()
{
    return f_tuner_cont.bound_item_type;
}

/*******************************************************************************
 *
 *  Function Name : TUNERContainer_GetContainerID
 *  Description   : Returns the container id of TUNER container returned by UMS
 *
 *
 *  Parameters    : [out ]cont_id - pointer to the container id
 *  Changes       :
 *  Returns       : None
 *
 *
 ******************************************************************************/

void TUNERContainer_GetContainerID(ULONG *cont_id)
{
    if(NULL != cont_id)
    {
        *cont_id = f_tuner_container_id;
    }
}

