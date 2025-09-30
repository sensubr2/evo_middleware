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
*  File Name              : ums_dm_planner_plugin_int.h
*  Author                 :
*  Originated             :
*
*  Description            : This file is internal header file to planner plugin
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _UMS_DM_PLANNER_PLUGIN_INT_INCLUDED
#define _UMS_DM_PLANNER_PLUGIN_INT_INCLUDED

bool IsValidObjectHandle(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle);

bool IsValidListHandle(UMS_DM_PLANNER_LIST_HANDLE *list_handle);

bool IsValidSortOrder(UMS_DM_PLANNER_SORT_ORDER *sort_order);

bool IsValidSearchFIlter(UMS_DM_PLANNER_SEARCH_FILTER *search_filter);

void GetSortString(UBYTE *p_title,
                   ULONG p_title_len,
                   UBYTE *sort_string,
                   ULONG sort_string_len);

STATUS AddPropertyToUpdateList(UMS_DM_PROPERTY_TABLE_INDEX prop_id,
                               uint32_t instance,
                               const UMS_String prop_value_str);

STATUS SendUpdateObjectReqToApp(XPROGRAM_ID program_id, void *priv);

/* CQ:01709606 */
STATUS X_NDS_SendUpdateObjectReqToApp(XPROGRAM_ID program_id,
                                            void *priv,
                                            const char *security_key,
                                            ULONG sec_key_len);

STATUS GetFreeSortOrder(UMS_DM_PLANNER_SORT_ORDER **sort_order);

void FreeSortOrder(UMS_DM_PLANNER_SORT_ORDER *sort_order);

STATUS GetFreeSearchFilter(UMS_DM_PLANNER_SEARCH_FILTER **search_filter);

STATUS CreateDefaultObjectFilter(UMS_DM_PLANNER_SEARCH_FILTER *search_filter);

UBYTE GetNumberofParamBags(struct UMS_SCP_Tree *tree);

STATUS GetFreeListHandle(UMS_DM_PLANNER_LIST_HANDLE **list_handle);

STATUS GetFreeObjectHandle(UMS_DM_PLANNER_PLUGIN_OBJECT **object_handle);

void FreeObjectHandle(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle);

STATUS SendDestroyObjectReq(XPROGRAM_ID program_id, void *req_handle);

/* CQ:01709606, Destroy object which is PIN protected */
STATUS X_NDS_SendDestroyObjectReq(XPROGRAM_ID program_id,
                                const char *security_key,
                                ULONG sk_length,
                                void *request_handle);

STATUS X_NDS_SendSetFriendlyNameDescriptor(UBYTE *friendly_name, void *priv);

STATUS X_NDS_SendSetPlaybackPinDescriptor(UBYTE *playback_pin, void *priv);

STATUS X_NDS_SendGetOfferDetails(UBYTE *offer_id,
                                 UBYTE *program_code,
                                 UBYTE *fecm_buffer,
                                 void *request_handle);

void ResetUpdateObjPropList(void);

void FreeSearchFilter(UMS_DM_PLANNER_SEARCH_FILTER *search_filter);

void FreeListHandle(UMS_DM_PLANNER_LIST_HANDLE *list_handle);

STATUS CreateProgIdBasedSearchFilter(UMS_DM_PLANNER_SEARCH_FILTER *search_filter,
                                     ULONG prog_id);

bool IsPropertyUpdatable(UMS_DM_PROPERTY_TABLE_INDEX prop_id);

ULONG ConvertXServTypeToUpnp(ULONG x_serv_type);

void ConvertBytesToHexString(UBYTE *from_bytes, ULONG from_bytes_len,
                             UBYTE *to_bytes, ULONG to_bytes_len);


#endif

