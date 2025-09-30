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
*  Task/Module Name  : EPG Container
*  File Name         : epgcont_plugin.c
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

#include <string.h>
#include "type.h"
#include "ums_cds.h"
#include "apitype.h"
#include "api_upnp.h"
#include "cmi_cmm.h"
#include "eitdb_norm.h"
#include "epgcont_cbs.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_dm_mw_if.h"

#include "ums_dm.h"
#include "ums_dm_init_handler.h"
#include "epgcont_plugin.h"
/*Required for Debug*/
#include "apixdbg.h"
#include "coredbg.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/*This is added to remove pclint warning. TRUE and FALSE is getting redefined in systemutil_xml_private.h.
  This needs to be removed once system_util_xml header file placements are resolved*/
#undef TRUE
#undef FALSE

/*defines*/
#define MAX_NUM_OF_SORT_ORDER              5
#define MAX_NUM_OF_SEARCH_FILTER           5
#define MAX_NUM_OF_LIST_HANDLE             5
#define MAX_NUM_OF_DEFAULT_SEARCH_FILTERS  5
#define EPG_CONTAINER_FEATURE_NAME         "EPG"
#define CDS_FEATURE_VERSION                (1)
#define OBJECT_ID_LIST_LENGTH              11

/*A partition of 200KB needs to be allocated for use of EPG conatiner*/
#ifndef EPG_CONTAINER_MEMORY_PARTITION
#define EPG_CONTAINER_MEMORY_PARTITION     200 *1024
#endif

/*Partition tag for EPG Container*/
PARTITION_TAG f_epgcont_partition_tag;

/*Static definitions*/
/*Partition for EPG Conatainer*/
static UBYTE f_epg_cont_partition[EPG_CONTAINER_MEMORY_PARTITION];

static ULONG f_epg_container_id;
/*Search filter*/
CDS_EPG_SEARCH_FILTER epg_cont_search_filter[MAX_NUM_OF_SEARCH_FILTER];
/*Sort filter*/
CDS_EPG_SORT_ORDER epg_cont_sort_order[MAX_NUM_OF_SORT_ORDER];
/*List handle*/
CDS_EPG_LIST_HANDLE  epg_cont_list_handle[MAX_NUM_OF_LIST_HANDLE];
/*Default search filter*/
CDS_EPG_SEARCH_FILTER default_search_filters[MAX_NUM_OF_DEFAULT_SEARCH_FILTERS];

static BOOLEAN epg_container_inited = FALSE;

/* CQ 1482892 */
static STATUS EPGContainer_Cont_Init(void);
static STATUS EPGContainer_RegisterContainerProps(void);
static STATUS EPGContainer_RegisterItemProps(void);
static STATUS EPGContainer_MemoryInit(void);
static STATUS EPGContainer_MemoryTerm(void);
static STATUS EPGContainer_EITDBInit(void);
static STATUS EPGContainer_EITDBTerm(void);

/* CQ 1482892 */
static UMS_DM_SUB_MODULE f_sub_modules[] =
{
    {"EPG Container Init",EPGContainer_Cont_Init, NULL},
    {"EPG Container Prop Init",EPGContainer_RegisterContainerProps ,NULL},
    {"EPG Item Props Init", EPGContainer_RegisterItemProps, NULL},
    {"EPG Cont Memory Init", EPGContainer_MemoryInit, EPGContainer_MemoryTerm },
    {"EPG Cont EITDB Init", EPGContainer_EITDBInit, EPGContainer_EITDBTerm }
};

/*List of UMS properties to be registered with UMS*/
static UMS_DM_PROPERTY_TABLE_INDEX epgcont_prop_list[] =
{
        PROP_INDEX_TITLE,
        PROP_INDEX_CLASS,
        PROP_INDEX_RES,
        PROP_INDEX_RES_PROTOCOL_INFO,
        PROP_INDEX_RES_DURATION,
        PROP_INDEX_PROGRAM_ID,
        PROP_INDEX_PROGRAM_ID_TYPE,
        PROP_INDEX_CHANNEL_ID,
        PROP_INDEX_CHANNEL_ID_TYPE,
        PROP_INDEX_CHANNEL_NR,
        PROP_INDEX_CHANNEL_NAME,
        PROP_INDEX_RATING,
        PROP_INDEX_RATING_TYPE,
        PROP_INDEX_SERIES_ID,
        PROP_INDEX_SERIES_ID_TYPE,
        PROP_INDEX_SCHD_START_TIME,
        PROP_INDEX_SCHD_END_TIME,
        PROP_INDEX_DESCRIPTION,
        PROP_INDEX_LONG_DESCRIPTION,
        PROP_INDEX_GENRE,
        PROP_INDEX_GENRE_EXTENDED,
        PROP_INDEX_SERVICE_PROVIDER,
        PROP_INDEX_PAY_PERVIEW,
        PROP_INDEX_RECORDABLE,
        PROP_INDEX_FLAGS,
        PROP_INDEX_FLAGS_HD,
        PROP_INDEX_FLAGS_IS_LINKED,
        PROP_INDEX_FLAGS_IPPV,
        PROP_INDEX_FLAGS_OPPV,
        PROP_INDEX_FAV_CHANNEL_NUMBER,
        PROP_INDEX_SERVICE_TYPE,
        PROP_INDEX_CANONICAL_NAME,
        PROP_INDEX_CONTENT_FLAGS,
        PROP_INDEX_SFLAGS,
        PROP_INDEX_SFLAGS_MANUALLY_ADDED,
        PROP_INDEX_SFLAGS_IN_BOUQUET,
        PROP_INDEX_SFLAGS_HIDDEN_FROM_GUIDE,
        PROP_INDEX_PARENT_SERV_LOCATOR
};

/*List of UMS property with callback details and client property mapping details*/
CLIENT_PROP_DETAILS epgcont_prop_table[] =
{
    /*dc:title*/
    {
        E_EVENT_PROP_EVENT_NAME,
        PROP_INDEX_TITLE,
        EPGContainer_GetPropertyString
    },
    /* upnp:class */
    {
        E_EVENT_PROP_UPNP_CLASS,
        PROP_INDEX_CLASS,
        EPGContainer_GetPropertyString
    },
    /* res */
    {
        E_EVENT_PROP_EVENT_RES,
        PROP_INDEX_RES,
        EPGContainer_GetResValue
    },
    /* res@protocolinfo*/
    {
        E_EVENT_PROP_EVENT_RES_PROTOCOL_INFO,
        PROP_INDEX_RES_PROTOCOL_INFO,
        EPGContainer_GetPropertyString
    },
    /* res@duration */
    {
        E_EVENT_PROP_EVENT_RES_DURATION,
        PROP_INDEX_RES_DURATION,
        EPGContainer_GetResDuration
    },
    /* upnp:programID */
    {
        E_EVENT_PROP_EVENT_ID,
        PROP_INDEX_PROGRAM_ID,
        EPGContainer_GetEventID
    },
     /* upnp:programID@type */
    {
        E_EVENT_PROP_EVENT_ID_TYPE,
        PROP_INDEX_PROGRAM_ID_TYPE,
        EPGContainer_GetPropertyString
    },
    /* upnp:channelID */
    {
        E_EVENT_PROP_SERVICE_ID,
        PROP_INDEX_CHANNEL_ID,
        EPGContainer_GetServiceID
    },
    /* upnp:channelID@type */
    {
        E_EVENT_PROP_SERVICE_ID_TYPE,
        PROP_INDEX_CHANNEL_ID_TYPE,
        EPGContainer_GetPropertyString
    },
    /* upnp:channelNr */
    {
        E_EVENT_PROP_SERVICE_NUMBER,
        PROP_INDEX_CHANNEL_NR,
        EPGContainer_GetPropertyShort
    },
    /* upnp:channelName */
    {
        E_EVENT_PROP_SERVICE_NAME,
        PROP_INDEX_CHANNEL_NAME,
        EPGContainer_GetPropertyString
    },
    /* upnp:rating */
    {
        E_EVENT_PROP_EVENT_RATING,
        PROP_INDEX_RATING,
        EPGContainer_GetPropertyByte
    },
    /* upnp:rating@type*/
    {
        E_EVENT_PROP_EVENT_RATING_TYPE,
        PROP_INDEX_RATING_TYPE,
        EPGContainer_GetPropertyString
    },
    /* upnp:seriesID */
    {
        E_EVENT_PROP_SERIES_ID,
        PROP_INDEX_SERIES_ID,
        EPGContainer_GetSeriesID
    },
    /* upnp:seriesID@type */
    {
        E_EVENT_PROP_SERIES_ID_TYPE,
        PROP_INDEX_SERIES_ID_TYPE,
        EPGContainer_GetPropertyString
    },
    /* upnp:scheduledStartTime */
    {
        E_EVENT_PROP_EVENT_START_TIME,
        PROP_INDEX_SCHD_START_TIME,
        EPGContainer_GetTime
    },
    /* upnp:scheduledEndTime */
    {
        E_EVENT_PROP_EVENT_END_TIME,
        PROP_INDEX_SCHD_END_TIME,
        EPGContainer_GetTime
    },
    /* dc:description */
    {
        E_EVENT_PROP_EVENT_DESC,
        PROP_INDEX_DESCRIPTION,
        EPGContainer_GetPropertyString
    },
    /* upnp:longDescription */
    {
        E_EVENT_PROP_EVENT_LONG_DESC,
        PROP_INDEX_LONG_DESCRIPTION,
        EPGContainer_GetPropertyString
    },
    /* vx:X_genre */
    {
        E_EVENT_PROP_EVENT_GENRE,
        PROP_INDEX_GENRE,
        EPGContainer_GetPropertyByte
    },
    /* vx:X_genre@extended */
    {
        E_EVENT_PROP_EVENT_SUB_GENRE,
        PROP_INDEX_GENRE_EXTENDED,
        EPGContainer_GetPropertyByte
    },
    /* upnp:serviceProvider => Network name*/
    {
        E_EVENT_PROP_SERVICE_PROVIDER,
        PROP_INDEX_SERVICE_PROVIDER,
        EPGContainer_GetPropertyString
    },
    /* upnp:payPerView */
    {
        E_EVENT_PROP_PAY_PER_VIEW,
        PROP_INDEX_PAY_PERVIEW,
        EPGContainer_GetPropertyInteger
    },
    /* upnp:recordable */
    {
        E_EVENT_PROP_RECORDABLE,
        PROP_INDEX_RECORDABLE,
        EPGContainer_GetPropertyInteger
    },
    /* vx:X_flags => Null string*/
    {
        E_EVENT_PROP_X_FLAGS,
        PROP_INDEX_FLAGS,
        EPGContainer_GetPropertyString
    },
    /* vx:X_flags@hd => Service type from SDT(BOOLEAN)*/
    {
        E_EVENT_PROP_X_FLAG_IS_HD_EVENT,
        PROP_INDEX_FLAGS_HD,
        EPGContainer_GetPropertyInteger
    },
    /* vx:X_flags@isLinked */
    {
        E_EVENT_PROP_X_FLAG_IS_LINKED,
        PROP_INDEX_FLAGS_IS_LINKED,
        EPGContainer_GetPropertyInteger
    },
    /* vx:X_flags@ippv */
    {
        E_EVENT_PROP_X_FLAG_IS_IPPV,
        PROP_INDEX_FLAGS_IPPV,
        EPGContainer_GetPropertyInteger
    },
    /* vx:X_flags@oppv */
    {
        E_EVENT_PROP_X_FLAG_IS_OPPV,
        PROP_INDEX_FLAGS_OPPV,
        EPGContainer_GetPropertyInteger
    },
    /* vx:X_favChannelNr */
    {
        E_EVENT_PROP_X_FAV_CHANNEL_NUMBER,
        PROP_INDEX_FAV_CHANNEL_NUMBER,
        EPGContainer_GetPropertyInteger
    },
    /* vx:X_serviceType */
    {
        E_EVENT_PROP_X_SERVICE_TYPE,
        PROP_INDEX_SERVICE_TYPE,
        EPGContainer_GetPropertyString
    },
    /* vx:X_canonicalName */
    {
        E_EVENT_PROP_X_CANONICAL_NAME,
        PROP_INDEX_CANONICAL_NAME,
        EPGContainer_GetPropertyString
    },
    /* vx:X_ContentFlags */
    {
        E_EVENT_PROP_X_CONTENT_FLAGS,
        PROP_INDEX_CONTENT_FLAGS,
        EPGContainer_GetPropertyInteger
    },
    /* vx:X_serviceFlags */
    {
        E_EVENT_PROP_X_SERVICE_FLAGS,
        PROP_INDEX_SFLAGS,
        EPGContainer_GetPropertyInteger
    },
    /* vx:X_serviceFlags@manuallyAdded */
    {
        E_EVENT_PROP_X_SFLAG_MANUALLY_ADDED,
        PROP_INDEX_SFLAGS_MANUALLY_ADDED,
        EPGContainer_GetPropertyInteger
    },
    /* vx:X_serviceFlags@inBouquet */
    {
        E_EVENT_PROP_X_SFLAG_IN_BOUQUET,
        PROP_INDEX_SFLAGS_IN_BOUQUET,
        EPGContainer_GetPropertyInteger
    },
    /* vx:X_serviceFlags@hiddenFromGuide */
    {
        E_EVENT_PROP_X_SFLAG_HIDDEN_FROM_GUIDE,
        PROP_INDEX_SFLAGS_HIDDEN_FROM_GUIDE,
        EPGContainer_GetPropertyInteger
    },
    /* vx:X_parentServiceLocator */
    {
        E_EVENT_PROP_X_PARENT_SERVICE_LOCATOR,
        PROP_INDEX_PARENT_SERV_LOCATOR,
        EPGContainer_GetPropertyString
    }
};

/* List of EPG container properties */
static CLIENT_CONT_PROP_DETAILS f_epg_cont_props[] =
{
    {
        /* dc:title */
        PROP_INDEX_TITLE,
        EPGContainer_ReadContProp
    },
    {
        /* upnp:class */
        PROP_INDEX_CLASS,
        EPGContainer_ReadContProp
    },
};


/*List of Callbacks supported by EPG Container*/
struct UMS_CDS_ContainerCbs f_epg_cont_cbs =
{
    EPGContainer_BrowseStart,
    EPGContainer_BrowseEnd,
    EPGContainer_SearchStart,
    EPGContainer_SearchEnd,
    NULL,   /*Update object not supported*/
    NULL,   /*Update object commit not supported*/
    EPGContainer_IsDbAvailable,
    EPGContainer_SortCriteriaToSortOrder,
    EPGContainer_FreeSortOrder,
    NULL,   /* update_cds_filter_cb not supported */
    EPGContainer_GetList,
    EPGContainer_FreeList,
    NULL,   /*GetNumListObj not supported*/
    EPGContainer_GetListObject,
    EPGContainer_FreeObject,
    NULL,   /*GetNumObjProps not supported*/
    NULL,   /*GetObjProp not supported*/
    EPGContainer_GetLocatedObject,
    EPGContainer_GetItemRefId,
    EPGContainer_GetItemRestricted,
    EPGContainer_GetItemLocator,
    NULL, /* get_ext_container_obj */
    NULL, /* get_ext_container_info */
    NULL, /* free_ext_container_info */
    NULL, /* get_ext_cont_update_id_cb */
    NULL, /* get_updated_ext_conts_cb */
    NULL, /* free_updated_ext_conts_cb */
    NULL, /*Destroy object  is not supported*/
    EPGContainer_GetDefaultObjectFilter,
    EPGContainer_CdsGetObjectFilter,
    EPGContainer_FreeObjectFilter,
};

const struct UMS_CDS_ItemCbs f_epg_cont_item_cbs = {
    NULL
};

/*EITDB client handle for epg container*/
EITDB_CLIENT_HANDLE f_epgcont_client_handle = 0;

/*EITDB session handle for EPG container*/
EITDB_SESSION_HANDLE f_epgcont_session_handle = 0;

/*Following are the list of containers which needs to be registered with UMS client*/
static struct UMS_CDS_Container f_epg_cont = {NULL,UMS_CDS_INVALID_CONT_TYPE,
                                            UMS_CDS_ROOT_CONTAINER_ID, UMS_CDS_INVALID_ITEM_TYPE, NULL,
                                            true,true};


/*******************************************************************************
 *  Function Name : IsRequiredProperty
 *  Description   : Function to check if a property is reuqired or not.
 *
 *  Parameters    : [in]prop_id: Property to check
 *  Changes       :
 *  Returns       : TRUE if required, else FALSE
 *
 ******************************************************************************/
static BOOLEAN IsRequiredProperty(EITDB_EVENT_PROPERTY prop_idx)
{
    BOOLEAN req_prop = FALSE;
    EPGCONT_FUNC_ENTRY();

    switch(prop_idx)
    {
        case E_EVENT_PROP_UPNP_CLASS:
        case E_EVENT_PROP_EVENT_NAME:
        case E_EVENT_PROP_EVENT_RES_PROTOCOL_INFO:
        case E_EVENT_PROP_EVENT_ID_TYPE:
        case E_EVENT_PROP_SERVICE_ID_TYPE:
        case E_EVENT_PROP_SERIES_ID_TYPE:
        {
            req_prop = TRUE;
            break;
        }
        default:
            break;
    }
    EPGCONT_FUNC_EXIT(OK);
    return req_prop;
}

/*******************************************************************************
 *  Function Name : IsSortableProperty
 *  Description   : Function to check if a property is sortable or not
 *
 *  Parameters    : [in]prop_id: Property to check
 *  Changes       :
 *  Returns       : TRUE if sortable, else FALSE
 *
 ******************************************************************************/
BOOLEAN IsSortableProperty(EITDB_EVENT_PROPERTY prop_id)
{
    BOOLEAN prop_sortable = FALSE;
    EPGCONT_FUNC_ENTRY();
    switch(prop_id)
    {
        case E_EVENT_PROP_EVENT_START_TIME:
        {
            prop_sortable = TRUE;
            break;
        }
        default:
            break;
    }
    EPGCONT_FUNC_EXIT(OK);
    return prop_sortable;
}


/*******************************************************************************
 *  Function Name : IsSearchableProperty
 *  Description   : Function to check if a property is searchable or not
 *
 *  Parameters    : [in]prop_id: Property to check
 *  Changes       :
 *  Returns       : OK if searchable, else NOT_OK
 *
 ******************************************************************************/
STATUS IsSearchableProperty(EITDB_EVENT_PROPERTY prop_id)
{
    STATUS prop_searchable = OK;
    EPGCONT_FUNC_ENTRY();
    switch(prop_id)
    {
        case E_EVENT_PROP_EVENT_ID:
        case E_EVENT_PROP_SERVICE_ID:
        case E_EVENT_PROP_EVENT_START_TIME:
        case E_EVENT_PROP_EVENT_END_TIME:
        {
            break;
        }
        default:
        {
            prop_searchable = NOT_OK;
            break;
        }
    }
    EPGCONT_FUNC_EXIT(OK);
    return prop_searchable;
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetFreeDefaultSearchFilter
 *  Description   : This will fetch a free defualt search Filter Handle for storing the search parameters on
 *                   request of UMS.
 *
 *  Parameters    : [out]**search_filter =>Pointer to hold the search filter data structure
 *  Changes       :
 *  Returns       : OK => Success, else Failure.
 *
 ******************************************************************************/
STATUS EPGContainer_GetFreeDefaultSearchFilter(CDS_EPG_SEARCH_FILTER **search_filter)
{
    STATUS status = NOT_OK;
    UBYTE filter_idx;

    EPGCONT_FUNC_ENTRY();
    if(search_filter != NULL)
    {
        for(filter_idx = 0; filter_idx < MAX_NUM_OF_DEFAULT_SEARCH_FILTERS; filter_idx++)
        {
            if(default_search_filters[filter_idx].sch_param_bag_tag == NULL)
            {
                *search_filter = default_search_filters + filter_idx;
                status = OK;
                break;
            }
        }
    }
    EPGCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_IsDefaultSearchCriteria
 *  Description   : To check if the search criteria is a default search criteria or not
 *
 *  Parameters    : [in]*search_filter => Pointer holding the search filter
 *                  [out]*is_default_criteria => if deafult search criteria or not
 *  Changes       :
 *  Returns       : None
 ******************************************************************************/
void EPGContainer_IsDefaultSearchCriteria(CDS_EPG_SEARCH_FILTER *search_filter,BOOLEAN *is_default_criteria)
{
    UBYTE filter_idx = 0;
    EPGCONT_FUNC_ENTRY();
    if((search_filter != NULL)&&(is_default_criteria != NULL))
    {
        *is_default_criteria = FALSE;
        for(;filter_idx < MAX_NUM_OF_DEFAULT_SEARCH_FILTERS;filter_idx++)
        {
            if(search_filter == default_search_filters + filter_idx)
            {
                *is_default_criteria = TRUE;
                break;
            }
        }
    }
    EPGCONT_FUNC_EXIT(OK);
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetFreeSearchFilter
 *  Description   : This will fetch a free Search Filter Handle for storing the search parameters on
 *                  request of UMS.
 *
 *  Parameters    : [out]**search_filter =>Pointer to hold the search filter data structure
 *  Changes       :
 *  Returns       : OK => Success, else Failure.
 *
 ******************************************************************************/
STATUS EPGContainer_GetFreeSearchFilter(CDS_EPG_SEARCH_FILTER **search_filter)
{
    STATUS status = NOT_OK;
    UBYTE filter_idx;
    EPGCONT_FUNC_ENTRY();
    if(search_filter != NULL)
    {
        for(filter_idx = 0; filter_idx < MAX_NUM_OF_SEARCH_FILTER; filter_idx++)
        {
            if(epg_cont_search_filter[filter_idx].sch_param_bag_tag == NULL)
            {
                *search_filter = &(epg_cont_search_filter[filter_idx]);
                status = OK;
                break;
            }
        }
    }
    EPGCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetFreeListHandle
 *  Description   : This will fetch a free List Handle for creating a list of events on request of UMS.
 *
 *  Parameters    : [out]**list_handle =>Pointer to hold the list handle data structure
 *  Changes       :
 *  Returns       : OK => Success, else Failure.
 *
 ******************************************************************************/
STATUS EPGContainer_GetFreeListHandle(CDS_EPG_LIST_HANDLE **list_handle)
{
    STATUS status = NOT_OK;
    UBYTE list_handle_idx = 0;
    EPGCONT_FUNC_ENTRY();
    if(list_handle != NULL)
    {
        for(;list_handle_idx < MAX_NUM_OF_LIST_HANDLE;list_handle_idx++)
        {
            if(epg_cont_list_handle[list_handle_idx].list_handle_tag == NULL)
            {
                *list_handle = &epg_cont_list_handle[list_handle_idx];
                status = OK;
                break;
            }
        }
    }
    EPGCONT_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : EPGContainer_GetFreeSortOrder
 *  Description   : This will fetch a free Sort Order for storing sort parameters on request of UMS.
 *
 *  Parameters    : [out]**sort_order =>Pointer to hold the sort order data structure
 *  Changes       :
 *  Returns       : OK => Success, else Failure.
 *
 ******************************************************************************/
STATUS EPGContainer_GetFreeSortOrder(CDS_EPG_SORT_ORDER **sort_order)
{
    STATUS status = NOT_OK;
    UBYTE sort_order_idx = 0;
    EPGCONT_FUNC_ENTRY();
    if(sort_order != NULL)
    {
        for(;sort_order_idx < MAX_NUM_OF_SORT_ORDER;sort_order_idx++)
        {
            if(epg_cont_sort_order[sort_order_idx].sort_order_tag == NULL)
            {
                *sort_order = &epg_cont_sort_order[sort_order_idx];
                status = OK;
                break;
            }
        }
    }
    EPGCONT_FUNC_EXIT(status);
    return status;
}


/*******************************************************************************
 *
 *  Function Name : Filters_Handles_Init
 *  Description   : To initialize the search and sort filters and list handles to be used by EPG Container
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
static void Filters_Handles_Init()
{
    UBYTE filter_index;
    EPGCONT_FUNC_ENTRY();
    /*Initialize search filters*/
    for(filter_index = 0;filter_index < MAX_NUM_OF_SEARCH_FILTER;filter_index++)
    {
        epg_cont_search_filter[filter_index].num_of_params = 0;
        epg_cont_search_filter[filter_index].sch_param_bag_tag = NULL;
     }
    /*Initialize sort filters*/
    for(filter_index = 0;filter_index < MAX_NUM_OF_SORT_ORDER;filter_index++)
    {
        epg_cont_sort_order[filter_index].sort_order_tag = NULL;
    }
    /*Initialize list handles*/
    for(filter_index = 0;filter_index < MAX_NUM_OF_LIST_HANDLE;filter_index++)
    {
        epg_cont_list_handle[filter_index].list_lock_status = CMM_UNLOCKED;
        epg_cont_list_handle[filter_index].list_handle_tag = NULL;
        epg_cont_list_handle[filter_index].num_of_items = 0;
    }
    /*Initialize default search filters*/
    for(filter_index = 0;filter_index < MAX_NUM_OF_DEFAULT_SEARCH_FILTERS;filter_index++)
    {
        default_search_filters[filter_index].num_of_params = 0;
        default_search_filters[filter_index].sch_param_bag_tag = NULL;
    }
    EPGCONT_FUNC_EXIT(OK);
}

/*******************************************************************************
 *
 *  Function Name : EPGContainer_Init
 *  Description   : Initialises the EPG Container Plugin
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK => Success, else Failure.
 *
 ******************************************************************************/
STATUS EPGContainer_Init()
{
    STATUS status = NOT_OK;

    EPGCONT_FUNC_ENTRY();

    /* Initialise all the submodules of the EPG container */
    if(epg_container_inited == FALSE)
    {
        /* CQ 1482892 */
        status = UMS_DM_Init_Handler(f_sub_modules, ARRAY_SIZE(f_sub_modules));

        if(status == OK)
        {
            epg_container_inited = TRUE;
        }
    }
    else
    {
        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
                     "EPG Container already initialized"));
        status = OK;
    }

    EPGCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EPGContainer_Term
 *  Description   : This will terminate the EPG container plugin
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK => Success, else Failure.
 *
 ******************************************************************************/
STATUS EPGContainer_Term()
{
    STATUS status = NOT_OK;
    EPGCONT_FUNC_ENTRY();

    if(epg_container_inited == TRUE)
    {
        /* CQ 1482892 */
        status = UMS_DM_Term_Handler(f_sub_modules, ARRAY_SIZE(f_sub_modules));
        if(status == OK)
        {
            epg_container_inited = FALSE;
        }
    }
    else
    {
        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPG Container not initialized"));
    }

    EPGCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_GetContainerIndexList
 *  Description   : This funtion is called by UMS client to fetch the property list supported by EPG
 *                  Container
 *
 *  Parameters    : Pointer to the variable to hold the number of properties.
 *  Changes       :
 *  Returns       : Array to list or properties exposed by EPG Container
 *
 ******************************************************************************/
UMS_DM_PROPERTY_TABLE_INDEX *EPGContainer_GetContainerIndexList(uint32_t *num_of_props)
{
    if(num_of_props != NULL)
    {
        *num_of_props = sizeof(epgcont_prop_list)/sizeof(UMS_DM_PROPERTY_TABLE_INDEX);
        return epgcont_prop_list;
    }
    return NULL;
}


/***************************************************************************
 *
 *  Function Name : EPGContainer_Cont_Init
 *  Description   : This function registers the EPG container with UMS
 *                  Registers the container type for EPG container
 *                  Registers an item type that is bound with EPG container
 *                  Registers the instance of EPG container type
 *
 *  Parameters    : None
 *  Changes       : Registers the EPG container
 *  Returns       : OK - If registration was successful
 *                  NOT_OK - If registration failed
 *
 ******************************************************************************/
static STATUS EPGContainer_Cont_Init()
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status;
    struct UMS_CDS_Container *cont = &f_epg_cont;

    EPGCONT_FUNC_ENTRY();

    /* CQ 1482892 */
    /* First register the container type for EPG container */
    sys_status = UMS_CDS_RegisterContainerType(&f_epg_cont_cbs,
                                               &(cont->container_type));

    if(UMS_CDS_STATUS_OK == sys_status)
    {
        /* Register the Item type to be bound with EPG container */
        sys_status = UMS_CDS_RegisterItemType((const UMS_String)EPG_CONT_CDS_ID_PREFIX,
                                             &f_epg_cont_item_cbs,
                                             &(cont->bound_item_type));

        if(sys_status == UMS_CDS_STATUS_OK)
        {
            cont->priv = cont;

            /* Register the EPG container with UMS client*/
            sys_status = UMS_CDS_RegisterContainer(cont,UMS_CDS_INVALID_CONTAINER_ID,
                                                  (uint32_t *)&f_epg_container_id);

            if(sys_status == UMS_CDS_STATUS_OK)
            {
                status = OK;
                EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,
                            __FUNCTION__,
                            "EPG Container init success container_type = %u Item type = %u cont_id = %u",
                            cont->container_type, cont->bound_item_type, f_epg_container_id));
            }
            else
            {
                EPGCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,
                            "UMS_CDS_RegisterContainer failed"));
            }
        }
        else
        {
            EPGCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,
                        "UMS_CDS_RegisterItemType failed"));
        }
    }
    else
    {
        EPGCONT_DBG((CORE_SEVERITY_CRITICAL,INS_FILE_LINE,__FUNCTION__,
                    "UMS_CDS_RegisterContainerType failed"));
    }
    EPGCONT_FUNC_EXIT(status);
    return status;
}

/***************************************************************************
 *
 *  Function Name : EPGContainer_RegisterContainerProps
 *  Description   : This function registers properties associated with the EPG container with UMS
 *
 *  Parameters    : None
 *  Changes       : Registers the EPG container properties
 *  Returns       : OK - If registration was successful
 *                  NOT_OK - If registration failed
 *
 ******************************************************************************/

static STATUS EPGContainer_RegisterContainerProps()
{
    STATUS status = OK;
    const struct UMS_CDS_Container_Props *gp_table_instance = NULL;
    struct UMS_CDS_PropertyCbs prop_cbs = {EPGContainer_ContGetNumOfPropertyInst,
                                           NULL,
                                           NULL,
                                           NULL};
    BOOLEAN required_property = true;
    USHORT indx = 0;
    USHORT max_size = ARRAY_SIZE(f_epg_cont_props);
    SYSTEM_STATUS sys_status;
    uint32_t cont_type = f_epg_cont.container_type;
    CLIENT_CONT_PROP_DETAILS *prop_table = f_epg_cont_props;

    for (indx = 0; indx<max_size; prop_table++, indx++)
    {
        gp_table_instance = UMS_DM_GetGlobalPropertyInstance(prop_table->global_table_prop_id);
        prop_cbs.read_prop_cb = prop_table->prop_read_callback;

        if(gp_table_instance->enabled & UMS_DM_EPG_BMASK)
        {
            sys_status = UMS_CDS_RegisterContainerProp(cont_type,
                                                       gp_table_instance->ums_property_id,
                                                       (bool)required_property,
                                                       prop_table,
                                                       &prop_cbs);
            if(sys_status != UMS_CDS_STATUS_OK)
            {
                EPGCONT_DBG((CORE_SEVERITY_CRITICAL,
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
 *
 *  Function Name : EPGContainer_RegisterItemProps
 *  Description   : This funtion is called by UMS to register the item properties
 *                  for EPG conatiner with UMS.
 *
 *  Parameters    :
 *  Changes       : Registers the item properties of EPG container
 *  Returns       : OK => If any of the properties are registered successfully else NOT_OK
 *
 ******************************************************************************/
static STATUS EPGContainer_RegisterItemProps()
{
    STATUS status = OK;
    SYSTEM_STATUS sys_status = UMS_CDS_STATUS_FAILED;
    EITDB_EVENT_PROPERTY prop_idx;
    BOOLEAN required_property;
    const struct UMS_CDS_Container_Props *epgcont_global_prop = NULL;
    /*Structure holding the property callbacks*/
    struct UMS_CDS_PropertyCbs epg_cont_prop_cbs = {EPGContainer_GetNumOfPropertyInst,NULL,NULL,NULL};
    ULONG item_type = f_epg_cont.bound_item_type;

    EPGCONT_FUNC_ENTRY();

    for(prop_idx = E_EVENT_PROP_EVENT_NAME;prop_idx < E_EVENT_PROP_MAX_PROP; prop_idx++)
    {
        epgcont_global_prop = UMS_DM_GetGlobalPropertyInstance(epgcont_prop_table[prop_idx].global_table_prop_id);

        if(epgcont_global_prop->enabled & UMS_DM_EPG_BMASK)
        {
            required_property = IsRequiredProperty(prop_idx);

            epg_cont_prop_cbs.read_prop_cb = epgcont_prop_table[prop_idx].prop_read_callback;

            sys_status = UMS_CDS_RegisterItemProp(item_type,
                                                  epgcont_global_prop->ums_property_id,
                                                  required_property,
                                                  (void *)(&epgcont_prop_table[prop_idx].client_prop_id),
                                                   &epg_cont_prop_cbs);

            if(!SYSTEM_STATUS_IS_OK(sys_status))
            {
                status = NOT_OK;
                EPGCONT_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Registering item %s with CDS Failed,Status :%X",
                                                                            epgcont_global_prop->property_name,sys_status));
                break;
            }
        }
    }

    EPGCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EPGContainer_MemoryInit
 *  Description   : Initialses the memory partition used by EPG plugin
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK => If memory init was successfull else NOT_OK
 *
 ******************************************************************************/

static STATUS EPGContainer_MemoryInit()
{
    STATUS status;

    status = CMIPartitionRequest(&f_epgcont_partition_tag,
                                 EPG_CONTAINER_MEMORY_PARTITION,
                                 (void *)f_epg_cont_partition);

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EPGContainer_MemoryTerm
 *  Description   : Releases the memory partition used by EPG plugin
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK => If memory release was successfull else NOT_OK
 *
 ******************************************************************************/

static STATUS EPGContainer_MemoryTerm()
{
    STATUS status;

    status = CMIPartitionRelease(f_epgcont_partition_tag);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EPGContainer_EITDBInit
 *  Description   : Registers EPG conainer plugin as a client with EITDB and creates a session
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK => Successfull
 *                  NOT_OK => Failed
 *
 ******************************************************************************/

static STATUS EPGContainer_EITDBInit()
{
    STATUS status;

    /*EITDB client callbacks to notify status of operations to EPGCONT. Currently unused*/
    EITDB_CLIENT_CBS epgcont_client_cbs = {NULL,NULL,NULL};

    EITDB_Init();

    status = EITDB_RegisterClient(&epgcont_client_cbs, &f_epgcont_client_handle);
    if(status == OK)
    {
        status = EITDB_CreateSession(f_epgcont_client_handle,&f_epgcont_session_handle);
        if(status == OK)
        {
            Filters_Handles_Init();
            EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EPG Container init success"));
        }
    }

    return status;
}

/*******************************************************************************
 *
 *  Function Name : EPGContainer_EITDBTerm
 *  Description   : Releases the EITDB session and unregisters EPG container as a client with EITDB
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK => Successfull
 *                  NOT_OK => Failed
 *
 ******************************************************************************/

static STATUS EPGContainer_EITDBTerm()
{
    STATUS status;

    EITDB_ReleaseSession(f_epgcont_session_handle);

    status = EITDB_UnRegisterClient(f_epgcont_client_handle);

    EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"EITDB term status = %u ",status));

    return status;
}

/*******************************************************************************
 *  Function Name : EPGContainer_RegisterFeature
 *  Description   : This funtion is called by UMS to register the EPG as a feature
 *                  to UMS
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : OK => If the feature is registered successfully else NOT_OK
 *
 ******************************************************************************/
STATUS EPGContainer_RegisterFeature()
{
    STATUS status = NOT_OK;
    SYSTEM_STATUS sys_status;
    UBYTE object_id_list[OBJECT_ID_LIST_LENGTH];
    EPGCONT_FUNC_ENTRY();
    snprintf((char *)object_id_list,OBJECT_ID_LIST_LENGTH,"%lu",f_epg_container_id);

    sys_status = UMS_CDS_RegisterFeature((const UMS_String)EPG_CONTAINER_FEATURE_NAME,object_id_list,CDS_FEATURE_VERSION);
    if(sys_status == UMS_CDS_STATUS_OK)
    {
        status = OK;
    }
    EPGCONT_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : EPGContainer_GetItemType
 *  Description   : Returns the item type registered for items associated with EPG container
 *
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : ULONG - Item type
 *
 *
 ******************************************************************************/

ULONG EPGContainer_GetItemType()
{
    return f_epg_cont.bound_item_type;
}

/*******************************************************************************
 *
 *  Function Name : EPGContainer_GetContainerID
 *  Description   : Returns the container id of EPG container returned by UMS
 *
 *
 *  Parameters    : [out]cont_id - pointer to the container id
 *  Changes       :
 *  Returns       : None
 *
 *
 ******************************************************************************/

void EPGContainer_GetContainerID(ULONG *cont_id)
{
    if(NULL != cont_id)
    {
        *cont_id = f_epg_container_id;
    }
}

