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
*  File Name         : epgcont_plugin.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the declarations of the functions required to register container,
*                      item properties, and to allocate and free search and sort filters and list handle
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef CDS_PLUGIN_H
#define CDS_PLUGIN_H

#define EPG_CONT_CDS_ID_PREFIX             ("PROG")
#define EPG_CONT_NAME                      ("EPG")
#define EPG_CONT_CLASS                     ("object.container.epgContainer")

typedef struct
{
    /*Memory tag to store the sort criteria*/
    MEMORY_TAG sort_order_tag;
}CDS_EPG_SORT_ORDER;

typedef struct
{
    /*Memory tag which points to the param bag for the search filter*/
    MEMORY_TAG sch_param_bag_tag;
    /*Number of search params*/
    ULONG num_of_params;
}CDS_EPG_SEARCH_FILTER;

typedef struct
{
/*Memory tag which points to the param bag for the list handle*/
    MEMORY_TAG list_handle_tag;
/*The list is locked or not. The list will be locked when an object
  is read from the list through "EPGContainer_GetListObject"*/
    UBYTE list_lock_status;
/*The num of items stored in the list*/
    ULONG num_of_items;
}CDS_EPG_LIST_HANDLE;

typedef struct
{
    EITDB_EVENT_PROPERTY client_prop_id;
    UMS_DM_PROPERTY_TABLE_INDEX global_table_prop_id;
    UMS_CDS_ReadPropVal prop_read_callback;
}CLIENT_PROP_DETAILS;

typedef struct
{
    UMS_DM_PROPERTY_TABLE_INDEX global_table_prop_id;
    UMS_CDS_ReadPropVal prop_read_callback;
}CLIENT_CONT_PROP_DETAILS;

/*Defines for entry exit function for EPG Container*/
#define EPGCONT_FUNC_ENTRY()        EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Entry"))
#define EPGCONT_FUNC_EXIT(status)   EPGCONT_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Exit Status: %X",status))


BOOLEAN IsSortableProperty(EITDB_EVENT_PROPERTY prop_id);

STATUS IsSearchableProperty(EITDB_EVENT_PROPERTY prop_id);


STATUS EPGContainer_GetFreeSortOrder(CDS_EPG_SORT_ORDER **sort_order);

STATUS EPGContainer_GetFreeListHandle(CDS_EPG_LIST_HANDLE **list_handle);

STATUS ValidateObjectFilter(CDS_EPG_SEARCH_FILTER *search_filter);

STATUS EPGContainer_GetFreeSearchFilter(CDS_EPG_SEARCH_FILTER **search_filter);

STATUS EPGContainer_GetFreeDefaultSearchFilter(CDS_EPG_SEARCH_FILTER **search_filter);

void EPGContainer_IsDefaultSearchCriteria(CDS_EPG_SEARCH_FILTER *search_filter,BOOLEAN *is_default_criteria);

UMS_DM_PROPERTY_TABLE_INDEX *EPGContainer_GetContainerIndexList(uint32_t *num_of_props);

STATUS EPGContainer_RegisterFeature(void);

ULONG EPGContainer_GetItemType(void);

STATUS EPGContainer_Init(void);

STATUS EPGContainer_Term(void);

void EPGContainer_GetContainerID(ULONG *cont_id);

#endif /*CDS_PLUGIN_H*/
