/*****************************************************************************
*  Copyright (c) 2013  : Cisco
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in Cisco . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Metadata Aggregator
*  Task/Module Name    :    UMS DM HN plugin
*  File Name           :    ums_dm_hn_cont_cbs.h
*  Author              :    Madhusudhan N
*  Originated          :
*                      :
*
*******************************************************************************/
#ifndef UMS_DM_HN_CONT_CBS_INC
#define UMS_DM_HN_CONT_CBS_INC

void Ums_Dm_Hn_Cont_BrowseStartCB(void *priv);

void Ums_Dm_Hn_Cont_BrowseEndCB(void *priv);

void Ums_Dm_Hn_Cont_SearchStartCB(void *priv);

void Ums_Dm_Hn_Cont_SearchEndCB(void *priv);

uint32_t Ums_Dm_Hn_Cont_UpdateObjStartCB(UMS_CDS_OBJECT_HANDLE object,
                                         void *priv,
                                         const uint8_t *secure_key_buffer,
                                         uint32_t secure_key_buffer_len);

uint32_t Ums_Dm_Hn_Cont_UpdateObjCommitCB(UMS_CDS_OBJECT_HANDLE object,
                                          void *priv,
                                          bool commit);

SYSTEM_STATUS Ums_Dm_Hn_Cont_IsDBAvailableCB(void *priv,
                                             bool *db_is_available);

SYSTEM_STATUS Ums_Dm_Hn_Cont_SortCriteriaToSortOrderCB(const struct UMS_CDS_SortCriteria *sort_criteria,
                                                         void *priv,
                                                         UMS_CDS_FILTER_HANDLE object_filter,
                                                         UMS_CDS_SORT_ORDER *sort_order);

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeSortOrderCB(UMS_CDS_SORT_ORDER sort_order,
                                    void *priv);

SYSTEM_STATUS Ums_Dm_Hn_Cont_UpdateCDSFilter(bool is_item_type,
                                      uint32_t object_type,
                                      bool *filter_props,
                                      uint32_t num_filter_props);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetListCB(const struct UMS_CDS_GetListParams *get_list_params,
                             uint32_t *total_num_objs,
                             uint32_t *actual_num_objs,
                             UMS_CDS_LIST_HANDLE *list);

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeListCB(UMS_CDS_LIST_HANDLE list_handle,
                               void *priv);

SYSTEM_STATUS Ums_Dm_Hn_Cont_NumOfListObjs(UMS_CDS_LIST_HANDLE list_handle,
                                    void *priv,
                                    uint32_t *num_obj);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetListObjectCB(UMS_CDS_LIST_HANDLE list_handle,
                                    uint32_t object_index,
                                    void *priv,
                                    UMS_CDS_OBJECT_HANDLE *object,
                                    uint32_t *object_type);

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeObjectCB(UMS_CDS_OBJECT_HANDLE object,
                                 void *priv);

SYSTEM_STATUS Ums_Dm_Hn_Cont_NumOfObjProps(UMS_CDS_OBJECT_HANDLE object,
                                    void *priv,
                                    uint32_t *num_props);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetObjPropCb(UMS_CDS_OBJECT_HANDLE object,
                                 uint32_t prop_index,
                                 void *priv,
                                 uint32_t *ums_prop_id);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetLocatedObjectCB(uint32_t item_type,
                                                  const UMS_String locator,
                                                  void *priv,
                                                  UMS_CDS_OBJECT_HANDLE *object);


SYSTEM_STATUS Ums_Dm_Hn_Cont_GetItemRefCB(UMS_CDS_OBJECT_HANDLE object,
                                              void *priv,
                                              uint32_t buffer_length,
                                              uint8_t *refCdsId_buffer);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetItemRestrictedCB(UMS_CDS_OBJECT_HANDLE object,
                                                   void *priv,
                                                   bool *restricted);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetItemLocatorCB(UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                uint32_t buffer_length,
                                                uint8_t *locator_buffer);


SYSTEM_STATUS Ums_Dm_Hn_Cont_GetContainerObj(const UMS_String container_id_str,
                                                 UMS_CDS_OBJECT_HANDLE *container_object);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetExtContainerInfo(UMS_CDS_OBJECT_HANDLE container_object,
                                                 struct UMS_CDS_ExtContainerInfo *ext_cont_info);

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeExtContainerInfo(const struct UMS_CDS_ExtContainerInfo *ext_cont_info);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetExtContUpdateId(const UMS_String container_id_str,
                                                    uint32_t *update_id);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetUpdatedExtConts(
                       const struct UMS_CDS_ExtContainerUpdate **ext_cont_updates,
                       uint32_t *number_of_updates);

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeUpdatedExtConts(const struct UMS_CDS_ExtContainerUpdate cont_updates[]);

SYSTEM_STATUS Ums_Dm_Hn_Cont_DestroyObjectCB(UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             const uint8_t *secure_key_buffer,
                                             uint32_t secure_key_buffer_len,
                                             void *request_handle);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetDefaultObjFilterCB(void *priv,
                                                   UMS_CDS_FILTER_HANDLE *object_filter);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetObjectFilterCB(const UMS_String search_criteria,
                                                 void *priv,
                                                 UMS_CDS_FILTER_HANDLE *object_filter);

SYSTEM_STATUS Ums_Dm_Hn_Cont_FreeObjectFilterCB(UMS_CDS_FILTER_HANDLE object_filter,
                                                  void *priv);

SYSTEM_STATUS Ums_Dm_Hn_Cont_GetNumInst(void *client_prop_id,
                                          UMS_CDS_OBJECT_HANDLE object,
                                          void *priv,
                                          uint32_t *num_prop_inst);

SYSTEM_STATUS Ums_Dm_Hn_Cont_ReadContanierProp(void *client_prop_id,uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,void *priv,
                                             uint8_t *prop_value_buffer,uint32_t buffer_length);

#endif
