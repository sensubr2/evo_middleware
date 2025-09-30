/*****************************************************************************
*  Copyright (c) 2013  : CISCO Video Technologies Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Content Streaming And Transcoding
*  Task/Module Name       : UMS Data Manager, Transform Plugin
*  File Name              : ums_tfm_dm_plugin_cbs.h
*  Author                 : Suresh Gani
*  Originated             :
*
*  Description            : This header file contains Transform Plugin
                            callbacks declaration.
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifndef _UMS_TFM_DM_PLUGIN_CBS_H
#define _UMS_TFM_DM_PLUGIN_CBS_H

#ifdef __cplusplus
extern "C" {
#endif

/* Maximum number of resources transcoding supported per request */
#define MAX_TRANS_RESOURCES_SUPPORTED_PER_REQ (1)

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllAvailableTransformsCb(void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllowedTransformsCb(const struct UMS_TFM_ResourceDesc *resource,
                                                        void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_StartTransformTaskCb(const struct UMS_TFM_ResourceDesc *resource_array,
                                                  uint32_t num_resources,
                                                  const struct UMS_TFM_Setting *settings_array,
                                                  bool overwrite,
                                                  bool rollback,
                                                  void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_CancelTransformTaskCb(const UMS_String transform_id,
                                                    void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetCurTransformStListCb(void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformTaskResultCb(const UMS_String transform_id,
                                                    const struct UMS_TFM_TransfmTaskResultFilter *result_filter,
                                                    void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformCb(const UMS_String transform_id,
                                                void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformStatusCb(void *request_handle,
                                            struct UMS_TFM_TransformStatus **transfm_status_array,
                                            uint32_t *num_status_entries);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransfmTaskQueuePositionCb(const UMS_String transform_task_id,
                                                             void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_SetTransfmTaskQueuePositionCb(const UMS_String transform_task_id,
                                                             uint32_t queue_position,
                                                             void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_FreeTransformStatusCb(void *request_handle,
                                            struct UMS_TFM_TransformStatus *transfm_status_array,
                                            uint32_t num_status_entries);

void UMS_TFM_DM_Plugin_CurStListFreeCb(void *response_data_array, uint32_t num_elements);

void UMS_TFM_DM_Plugin_TransformTaskResultFreeCb(void *response_data);

/* ********************************************************************************
    Valid Callback function when SYNC and GO feature is enabled 
**********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllAvailableTransforms(void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllowedTransforms(const struct UMS_TFM_ResourceDesc *resource,
                                                        void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_StartTransformTask(const struct UMS_TFM_ResourceDesc *resource_array,
                                                  uint32_t num_resources,
                                                  const struct UMS_TFM_Setting *settings_array,
                                                  bool overwrite,
                                                  bool rollback,
                                                  void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_CancelTransformTask(const UMS_String transform_id,
                                                    void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetCurTransformStList(void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformTaskResult(const UMS_String transform_id,
                                                    const struct UMS_TFM_TransfmTaskResultFilter *result_filter,
                                                    void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransform(const UMS_String transform_id,
                                                void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformStatus(void *request_handle,
                                            struct UMS_TFM_TransformStatus **transfm_status_array,
                                            uint32_t *num_status_entries);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransfmTaskQueuePosition(const UMS_String transform_task_id,
                                                             void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_SetTransfmTaskQueuePosition(const UMS_String transform_task_id,
                                                             uint32_t queue_position,
                                                             void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_FreeTransformStatus(void *request_handle,
                                            struct UMS_TFM_TransformStatus *transfm_status_array,
                                            uint32_t num_status_entries);

/*********************************************************************************
    Invalid/NULL Callback function when SYNC and GO feature is disabled 
**********************************************************************************/

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllAvailableTransformsNullCb(void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllowedTransformsNullCb(const struct UMS_TFM_ResourceDesc *resource,
                                                        void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_StartTransformTaskNullCb(const struct UMS_TFM_ResourceDesc *resource_array,
                                                  uint32_t num_resources,
                                                  const struct UMS_TFM_Setting *settings_array,
                                                  bool overwrite,
                                                  bool rollback,
                                                  void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_CancelTransformTaskNullCb(const UMS_String transform_id,
                                                    void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetCurTransformStListNullCb(void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformTaskResultNullCb(const UMS_String transform_id,
                                                    const struct UMS_TFM_TransfmTaskResultFilter *result_filter,
                                                    void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformNullCb(const UMS_String transform_id,
                                                void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformStatusNullCb(void *request_handle,
                                            struct UMS_TFM_TransformStatus **transfm_status_array,
                                            uint32_t *num_status_entries);

SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransfmTaskQueuePositionNullCb(const UMS_String transform_task_id,
                                                             void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_SetTransfmTaskQueuePositionNullCb(const UMS_String transform_task_id,
                                                             uint32_t queue_position,
                                                             void *request_handle);

SYSTEM_STATUS UMS_TFM_DM_Plugin_FreeTransformStatusNullCb(void *request_handle,
                                            struct UMS_TFM_TransformStatus *transfm_status_array,
                                            uint32_t num_status_entries);

/*Common functions used by callbacks to post event to engine*/
STATUS UMS_TFM_DM_PostEvent(void *payload,UBYTE payload_size,ULONG msg_ev);

STATUS UMS_TFM_DM_CreateTransformID(ULONG prog_id, char *transform_id);

#ifdef __cplusplus
}
#endif
#endif /* _UMS_TFM_DM_PLUGIN_CBS_H */
