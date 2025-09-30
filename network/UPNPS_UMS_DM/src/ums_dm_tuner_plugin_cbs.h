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
*  File Name         : ums_dm_tuner_plugin_cbs.h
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

#ifndef UMS_DM_TUNER_PLUGIN_CBS_H
#define UMS_DM_TUNER_PLUGIN_CBS_H


SYSTEM_STATUS TUNERContainer_GetPropertyString(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                              uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS TUNERContainerGetResValue(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                        uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS TUNERContainer_GetServiceID(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                         uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS TUNERContainer_GetPropertyShort(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS TUNERContainer_GetPropertyInteger(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                               uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS TUNERContainer_GetPropertyByte(void *client_prop_id,uint32_t instance,UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

SYSTEM_STATUS TUNERContainer_GetNumOfPropertyInst(void *client_prop_id,UMS_CDS_OBJECT_HANDLE object,void *priv,uint32_t *num_prop_inst);

SYSTEM_STATUS TUNERContainer_ContGetNumOfPropertyInst(void *client_prop_id,UMS_CDS_OBJECT_HANDLE object,void *priv,uint32_t *num_prop_inst);

SYSTEM_STATUS TUNERContainer_ReadContProp(void *client_prop_id,
                                        uint32_t instance,
                                        UMS_CDS_OBJECT_HANDLE object,
                                        void *priv,
                                        uint8_t *prop_value_buffer,
                                        uint32_t buffer_length);

void TUNERContainer_BrowseStart(void *priv);

void TUNERContainer_SearchStart(void *priv);

void TUNERContainer_BrowseEnd(void *priv);

void TUNERContainer_SearchEnd(void *priv);

SYSTEM_STATUS TUNERContainer_IsDbAvailable(void *priv,bool *db_is_available);

SYSTEM_STATUS TUNERContainer_SortCriteriaToSortOrder(const struct UMS_CDS_SortCriteria *sort_criteria,
                                                     void *priv,UMS_CDS_FILTER_HANDLE object_filter,
                                                     UMS_CDS_SORT_ORDER *sort_order);

SYSTEM_STATUS TUNERContainer_FreeSortOrder(UMS_CDS_SORT_ORDER sort_order,void *priv);

SYSTEM_STATUS TUNERContainer_GetList(const struct UMS_CDS_GetListParams *get_list_params,
                                     uint32_t *total_num_objs,
                                     uint32_t *actual_num_objs,
                                     UMS_CDS_LIST_HANDLE *list);

SYSTEM_STATUS TUNERContainer_FreeList(UMS_CDS_LIST_HANDLE list_handle,void *priv);

SYSTEM_STATUS TUNERContainer_GetListObject(UMS_CDS_LIST_HANDLE list_handle,uint32_t object_index,void *priv,
                                           UMS_CDS_OBJECT_HANDLE *object,uint32_t *object_type);

SYSTEM_STATUS TUNERContainer_FreeObject(UMS_CDS_OBJECT_HANDLE object,void *priv);

SYSTEM_STATUS TUNERContainer_GetItemRefId(UMS_CDS_OBJECT_HANDLE object,void *priv,
                                        uint32_t buffer_length,uint8_t *refCdsId_buffer);

SYSTEM_STATUS TUNERContainer_GetItemRestricted(UMS_CDS_OBJECT_HANDLE object,void *priv,bool *restricted);

SYSTEM_STATUS TUNERContainer_GetItemLocator(UMS_CDS_OBJECT_HANDLE object,void *priv,
                                          uint32_t buffer_length,uint8_t *locator_buffer);

SYSTEM_STATUS TUNERContainer_GetLocatedObject(uint32_t item_type,
                                              const UMS_String locator,
                                              void *priv,UMS_CDS_OBJECT_HANDLE *object);

SYSTEM_STATUS TUNERContainer_GetDefaultObjectFilter(void *priv,UMS_CDS_FILTER_HANDLE *object_filter);

SYSTEM_STATUS TUNERContainer_CdsGetObjectFilter(const UMS_String search_criteria,
                                              void *priv,
                                              UMS_CDS_FILTER_HANDLE *object_filter);

SYSTEM_STATUS TUNERContainer_FreeObjectFilter(UMS_CDS_FILTER_HANDLE object_filter,void *priv);

STATUS TunerContainer_DB_Init(void);

STATUS TunerContainer_DB_Term(void);

#endif
