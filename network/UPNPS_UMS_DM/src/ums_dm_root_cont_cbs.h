/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :    UMS DM HN plugin
*  File Name           :    ums_dm_root_cont_cbs.h
*  Author              :    Madhusudhan N
*  Originated          :
*                      :
*
*******************************************************************************/
#ifndef UMS_DM_ROOT_CONT_CBS_INC
#define UMS_DM_ROOT_CONT_CBS_INC

void Ums_Dm_Root_Cont_BrowseStartCB(void *priv);

void Ums_Dm_Root_Cont_BrowseEndCB(void *priv);

SYSTEM_STATUS Ums_Dm_Root_Cont_IsDBAvailableCB(void *priv,
                                             bool *db_is_available);

SYSTEM_STATUS Ums_Dm_Root_Cont_SortCriteriaToSortOrderCB(const struct UMS_CDS_SortCriteria *sort_criteria,
                                                         void *priv,
                                                         UMS_CDS_FILTER_HANDLE object_filter,
                                                         UMS_CDS_SORT_ORDER *sort_order);

SYSTEM_STATUS Ums_Dm_Root_Cont_FreeSortOrderCB(UMS_CDS_SORT_ORDER sort_order,
                                    void *priv);

SYSTEM_STATUS Ums_Dm_Root_Cont_GetListCB(const struct UMS_CDS_GetListParams *get_list_params,
                             uint32_t *total_num_objs,
                             uint32_t *actual_num_objs,
                             UMS_CDS_LIST_HANDLE *list);

SYSTEM_STATUS Ums_Dm_Root_Cont_FreeListCB(UMS_CDS_LIST_HANDLE list_handle,
                               void *priv);

SYSTEM_STATUS Ums_Dm_Root_Cont_GetListObjectCB(UMS_CDS_LIST_HANDLE list_handle,
                                    uint32_t object_index,
                                    void *priv,
                                    UMS_CDS_OBJECT_HANDLE *object,
                                    uint32_t *object_type);

SYSTEM_STATUS Ums_Dm_Root_Cont_FreeObjectCB(UMS_CDS_OBJECT_HANDLE object,
                                 void *priv);

SYSTEM_STATUS Ums_Dm_Root_Cont_GetLocatedObjectCB(uint32_t item_type,
                                                  const UMS_String locator,
                                                  void *priv,
                                                  UMS_CDS_OBJECT_HANDLE *object);


SYSTEM_STATUS Ums_Dm_Root_Cont_GetItemRefCB(UMS_CDS_OBJECT_HANDLE object,
                                              void *priv,
                                              uint32_t buffer_length,
                                              uint8_t *refCdsId_buffer);

SYSTEM_STATUS Ums_Dm_Root_Cont_GetItemRestrictedCB(UMS_CDS_OBJECT_HANDLE object,
                                                   void *priv,
                                                   bool *restricted);

SYSTEM_STATUS Ums_Dm_Root_Cont_GetItemLocatorCB(UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                uint32_t buffer_length,
                                                uint8_t *locator_buffer);

SYSTEM_STATUS Ums_Dm_Root_Cont_GetDefaultObjFilterCB(void *priv,
                                                   UMS_CDS_FILTER_HANDLE *object_filter);

SYSTEM_STATUS Ums_Dm_Root_Cont_GetObjectFilterCB(const UMS_String search_criteria,
                                                 void *priv,
                                                 UMS_CDS_FILTER_HANDLE *object_filter);

SYSTEM_STATUS Ums_Dm_Root_Cont_FreeObjectFilterCB(UMS_CDS_FILTER_HANDLE object_filter,
                                                  void *priv);

SYSTEM_STATUS Ums_Dm_Root_Cont_GetNumInst(void *client_prop_id,
                                          UMS_CDS_OBJECT_HANDLE object,
                                          void *priv,
                                          uint32_t *num_prop_inst);

SYSTEM_STATUS Ums_Dm_Root_Cont_ReadConstantStr(void *client_prop_id,uint32_t instance,
                                               UMS_CDS_OBJECT_HANDLE object,void *priv,
                                               uint8_t *prop_value_buffer,uint32_t buffer_length);

#endif

