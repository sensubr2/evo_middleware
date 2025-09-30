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
*  File Name         : epgcont_cbs.h
*  Author            : Abhijit Pal
*  Originated        :
*
*  Description       : This containes the declaration of the callbacks which will be called by UMS
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/

#ifndef EPG_CBS_H
#define EPG_CBS_H

/*Declaration of container callbacks*/
void EPGContainer_BrowseStart(void *priv);

void EPGContainer_BrowseEnd(void *priv);

void EPGContainer_SearchStart(void *priv);

void EPGContainer_SearchEnd(void *priv);

SYSTEM_STATUS EPGContainer_IsDbAvailable(void *priv,bool *db_is_available);

SYSTEM_STATUS EPGContainer_SortCriteriaToSortOrder(const struct UMS_CDS_SortCriteria *sort_criteria,void *priv, UMS_CDS_FILTER_HANDLE object_filter,UMS_CDS_SORT_ORDER *sort_order);

SYSTEM_STATUS EPGContainer_FreeSortOrder(UMS_CDS_SORT_ORDER sort_order,void *priv);

SYSTEM_STATUS EPGContainer_GetList(const struct UMS_CDS_GetListParams *get_list_params,
                                   uint32_t *total_num_objs,
                                   uint32_t *actual_num_objs,
                                   UMS_CDS_LIST_HANDLE *list);

SYSTEM_STATUS EPGContainer_FreeList(UMS_CDS_LIST_HANDLE list_handle,void *priv);

SYSTEM_STATUS EPGContainer_GetListObject(UMS_CDS_LIST_HANDLE list_handle,uint32_t object_index,void *priv,
                                         UMS_CDS_OBJECT_HANDLE *object, uint32_t *object_type);

SYSTEM_STATUS EPGContainer_FreeObject(UMS_CDS_OBJECT_HANDLE object,void *priv);

SYSTEM_STATUS EPGContainer_GetItemRefId(UMS_CDS_OBJECT_HANDLE object,void *priv,uint32_t buffer_length,UBYTE *refCdsId_buffer);

SYSTEM_STATUS EPGContainer_GetItemRestricted(UMS_CDS_OBJECT_HANDLE object,void *priv,bool *restricted);

SYSTEM_STATUS EPGContainer_GetItemLocator(UMS_CDS_OBJECT_HANDLE object,void *priv,uint32_t buffer_length,uint8_t *locator_buffer);

SYSTEM_STATUS EPGContainer_GetLocatedObject(uint32_t item_type, const UMS_String locator,void *priv,UMS_CDS_OBJECT_HANDLE *object);

SYSTEM_STATUS EPGContainer_GetDefaultObjectFilter(void *priv,UMS_CDS_FILTER_HANDLE *object_filter);

SYSTEM_STATUS EPGContainer_CdsGetObjectFilter(const UMS_String search_criteria,
                                              void *priv,
                                              UMS_CDS_FILTER_HANDLE *object_filter);

SYSTEM_STATUS EPGContainer_FreeObjectFilter(UMS_CDS_FILTER_HANDLE object_filter,void *priv);

SYSTEM_STATUS EPGContainer_HandleCdsId(const UMS_String obj_id,void *payload,void *priv);

SYSTEM_STATUS EPGContainer_GetPropertyValue(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS EPGContainer_GetNumOfPropertyInst(void *client_prop_id,UMS_CDS_OBJECT_HANDLE object,void *priv,uint32_t *num_prop_inst);

SYSTEM_STATUS EPGContainer_GetPropertyString(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS EPGContainer_GetResValue(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS EPGContainer_GetResDuration(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS EPGContainer_GetEventID(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS EPGContainer_GetSeriesID(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS EPGContainer_GetServiceID(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS EPGContainer_GetPropertyByte(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS EPGContainer_GetPropertyShort(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS EPGContainer_GetTime(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS EPGContainer_GetPropertyInteger(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS EPGContainer_ContGetNumOfPropertyInst(void *client_prop_id,UMS_CDS_OBJECT_HANDLE object,void *priv,uint32_t *num_prop_inst);

SYSTEM_STATUS EPGContainer_ReadContProp(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,
                                        void *priv, uint8_t *prop_value_buffer, uint32_t buffer_length);

#endif /*EPG_CBS_H*/
