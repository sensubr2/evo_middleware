/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Companion Device
*  Task/Module Name       : UMS Data Manager
*  File Name              : ums_dm_planner_callbacks.h
*  Author                 :
*  Originated             :
*
*  Description            : This file is internal header file to planner plugin having all the callback function declaration
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/* UMS Property Read CALLBACKS */

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetNumInst(void *client_prop_id,
                                                UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                uint32_t *num_prop_inst);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadResCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadResIdCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadResExtIdCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadResSizeCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadIsPPVFlagCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadBookingActiveFlag(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadRecFailedFlag(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTimeCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadDurationCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadRecSchId(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadRecTaskId(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadSortStringCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadLongCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadBoolCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadShortCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
/*CQ1723942*/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadLongLongCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadStringCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

/*CQ1744146*/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPriceStringCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadCharCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadDataCB(void *client_prop_id,
                                               uint32_t instance,
                                               UMS_CDS_OBJECT_HANDLE object,
                                               void *priv,
                                               uint8_t *prop_value_buffer,
                                               uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadClass(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadRecSchId(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadRecTaskId(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadConstantString(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadDiskQuotaNameCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadServiceTypeCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadHexStringCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_WritePropVal(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             const UMS_String prop_value_str);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ContGetNumInst(void *client_prop_id,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint32_t *num_prop_inst);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadContProp(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadContClassProp(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadContStorageProp(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPropResolution(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPropBitRate(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPropSampleFreq(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);


SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPropProtocolInfo(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPropUsageInfo(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadResExtCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadProfileNameCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTfmPercentageCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadLongExCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskIDCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskStateCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTransProgressMsgCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTransBookingStatusCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length);

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTransProfilesCB(void *client_prop_id,
                                                        uint32_t instance,
                                                        UMS_CDS_OBJECT_HANDLE object,
                                                        void *priv,
                                                        uint8_t *prop_value_buffer,
                                                        uint32_t buffer_length);

/* UMS-CDS CALLBACKS */

void UMS_DM_PLANNER_PLUGIN_BrowseStartCB(void *priv);
void UMS_DM_PLANNER_PLUGIN_BrowseEndCB(void *priv);

void UMS_DM_PLANNER_PLUGIN_SearchStartCB(void *priv);
void UMS_DM_PLANNER_PLUGIN_SearchEndCB(void *priv);


 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_UpdateObjStartCB(UMS_CDS_OBJECT_HANDLE object,
                                     void *priv,
                                     const uint8_t *secure_key_buffer,
                                     uint32_t secure_key_buffer_len);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_UpdateObjCommitCB(UMS_CDS_OBJECT_HANDLE object,
                                     void *priv, bool commit);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_IsDBAvailableCB(void *priv,
                                               bool *db_is_available);


 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_SortCriteriaToSortOrderCB(const struct UMS_CDS_SortCriteria *sort_criteria,
                                                         void *priv,
                                                         UMS_CDS_FILTER_HANDLE object_filter,
                                                         UMS_CDS_SORT_ORDER *sort_order);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_FreeSortOrderCB(UMS_CDS_SORT_ORDER sort_order,
                                               void *priv);


 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetDefaultObjFilterCB(void *priv,
                                                        UMS_CDS_FILTER_HANDLE *object_filter);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB(const UMS_String search_criteria,
                                                  void *priv,
                                                  UMS_CDS_FILTER_HANDLE *object_filter);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_DestroyObjectFilterCB(UMS_CDS_FILTER_HANDLE object_filter,
                                                                 void *priv);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetListCB(const struct UMS_CDS_GetListParams *get_list_params,
                                               uint32_t *total_num_objs,
                                               uint32_t *actual_num_objs,
                                               UMS_CDS_LIST_HANDLE *list);


 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_FreeListCB(UMS_CDS_LIST_HANDLE list_handle,
                                             void *priv);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_NumOfListObjs(UMS_CDS_LIST_HANDLE list_handle,
                                                   void *priv,
                                                   uint32_t *num_obj);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetListObjectCB(UMS_CDS_LIST_HANDLE list_handle,
                                               uint32_t object_index,
                                               void *priv,
                                               UMS_CDS_OBJECT_HANDLE *object,
                                               uint32_t *object_type);


 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_FreeObjectCB(UMS_CDS_OBJECT_HANDLE object,
                                            void *priv);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_NumOfObjProps(UMS_CDS_OBJECT_HANDLE object,
                                                  void *priv,
                                                  uint32_t *num_props);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetObjPropCb(UMS_CDS_OBJECT_HANDLE object,
                                                 uint32_t prop_index,
                                                 void *priv,
                                                 uint32_t *ums_prop_id);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB(uint32_t item_type,
                                                  const UMS_String locator,
                                                  void *priv,
                                                  UMS_CDS_OBJECT_HANDLE *object);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetItemRefCB(UMS_CDS_OBJECT_HANDLE object,
                                              void *priv,
                                              uint32_t buffer_length,
                                              uint8_t *refCdsId_buffer);

 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetItemRestrictedCB(UMS_CDS_OBJECT_HANDLE object,
                                                   void *priv,
                                                   bool *restricted);


 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetItemLocatorCB(UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                uint32_t buffer_length,
                                                uint8_t *locator_buffer);


 SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_DestroyObjectCB(UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                const uint8_t *secure_key_buffer,
                                                uint32_t secure_key_buffer_len,
                                                void *request_handle);

