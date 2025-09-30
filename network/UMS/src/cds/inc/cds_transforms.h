/*
 * Copyright (c) Cisco Limited 2013
 *
 * P R O P R I E T A R Y & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in NDS
 * Limited and may not be used except in accordance with the terms of
 * the licence that you have entered into with NDS Limited.  Use of
 * this material without an express licence from NDS Limited shall be
 * an infringement of copyright and any other intellectual property
 * rights that may be incorporated with this material.
 */

#ifndef CDS_TRANSFORMS_H
#define CDS_TRANSFORMS_H

#include <stdint.h>
#include "systemutil_xml.h"
#include "ums_common.h"
#include "ums_tfm.h"
#include "ums_cds_callbacks.h"

/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_ACTIONS CDS Transforms actions
 * @ingroup UMS_CDS_SERVER
 *
 * This module exposes CDS Transform action functions and where appropriate
 * will farm CDS Transform requests to registered client callbacks
 */

 /** @addtogroup UMS_CDS_ACTIONS
 * @{
 */

/** @brief Callback for getting the object information such CDS object handle ,
 *         its corresponding container private data and container callbacks registered
 *
 *  @param[in] container_id - id of the container as returned during registration
 *                            or #UMS_CDS_INVALID_CONTAINER_ID for an external
 *                            container.
 *  @param[in] container_id_string - container id string. Null for registered containers,
 *                                non-null for external containers.
 *  @param[in] item_type - item type handle.
 *  @param[in] item_id - substring of CDS object id, following the separator.
 *  @param[out] cont_priv - Cont priv that was registered against the container
 *  @param[out] cont_cbs - Cont callbacks that was registered against the container
 *  @param[out] object - CDS object handle for the item with object id obj_id
 *  @return - upnp_error
 */

typedef int32_t (*cdss_tfm_get_object_info)(uint32_t container_id,
                                            const UMS_String container_id_string,
                                            uint32_t item_type,
                                            const UMS_String item_id,
                                            void **cont_priv,
                                            struct UMS_CDS_ContainerCbs **cont_cbs,
                                            UMS_CDS_OBJECT_HANDLE *object);

/** @brief Callback for Freeing the object information such as object handle which was
 *         retrevied earlier using UMSGenericTFMGetObjectInfo
 *
 *  @param[in] object - CDS object handle for the item to be freed
 *  @param[in] cont_cbs - Cont callbacks that was registered against the container
 *  @param[in] cont_priv - Cont priv that was registered against the container
 *  @return - upnp_error
 */

typedef int32_t (*cdss_tfm_free_object_info)(UMS_CDS_OBJECT_HANDLE object,
                                const struct UMS_CDS_ContainerCbs *cont_cbs,
                                void *cont_priv);

/** This is the structure used to register the internal CDS callbacks which the
 *  will be used by the transforms module to retrieve/free CDS object info such
 *  as Object Handle , container private data and container callbacks
 */

struct cds_tfm_int_cbs
{
    cdss_tfm_get_object_info get_obj_info;
    cdss_tfm_free_object_info free_obj_info;
};

/**
 * @brief Registers the transform callbacks
 *
 * @param[in] cbs - client callbacks to be called for transform actions
 * @param[in] int_cbs - CDS internal callbacks which shall be used by transform module
 *                      to get/free object info
 */

void UMS_CDSS_TFM_RegisterCallbacks(const struct UMS_TFM_Callbacks *cbs,
                                    const struct cds_tfm_int_cbs *int_cbs);


/**
 * @brief Parses Transform requests and calls corresponding handlers to
 *        handle the action request
 * @param[in] action_name - action name
 * @param[in] action_request - action request ixml
 * @param[out] action_response - action response ixml
 * @param[in] cookie - private data to return to SSM
 */

void UMS_CDSS_TFM_HandleTransformRequest(const char *action_name,
                                         SYSTEMUTIL_XML_Node_t action_request,
                                         SYSTEMUTIL_XML_Node_t action_response,
                                         void *cookie);

/**
 * @brief Handles the start transform task action response event
 *        forms the response XML and sends it to SSM
 * @param[in] request_handle - Request handle passed in UMS_TFM_StartTransfmTask callback
 * @param[in] transform_task_id - Transform Task ID of the transform created
 * @param[in] upnp_error_code - error code in case of failure
 */

void UMS_CDSS_TFM_HandleStartTfmTaskResp(void *request_handle,
                                         const UMS_String transform_task_id,
                                         int32_t upnp_error_code);


/**
 * @brief Handles the get current transform status list response event
 *        forms the response XML and sends it to SSM
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetCurTransfmStList() callback.
 *  @param[in] status_array - array of all submitted transforms and their status.
 *  @param[in] num_statuses - number of entries in \p status_array.
 *  @param[in] free_cb - callback to free resources for \p status_array.
 *  @param[in] upnp_error_code - the upnp error code in case of an error
 */

void UMS_CDSS_TFM_HandleCurTfmStatusListResp(void *request_handle,
                                             struct UMS_TFM_TransformStatus *status_array,
                                             uint32_t num_statuses,
                                             UMS_TFM_FreeRespArray free_cb,
                                             int32_t upnp_error_code);

/**
 * @brief Handles the getallavailabletransforms response event
 *        forms the response XML and sends it to SSM
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetAllAvailTransfms() callback.
 *  @param[in] transform_list - list of allowed transforms.
 *  @param[in] free_cb - callback to free resources for \p transform_list.
 *  @param[in] upnp_error_code - upnp error code for GetAllAvailableTransforms response.
 */

void UMS_CDSS_TFM_HandleGetAllAvailTfmsResp(void *request_handle,
                                            struct UMS_TFM_TransformList *transform_list,
                                            UMS_TFM_FreeResp free_cb,
                                            int32_t upnp_error_code);

/**
 * @brief Handles the getallowedtransforms response event
 *        forms the response XML and sends it to SSM
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetAllowedTransfms() callback.
 *  @param[in] transform_list - list of allowed transforms.
 *  @param[in] free_cb - callback to free resources for \p transform_list.
 *  @param[in] upnp_error_code - upnp error code for UMS_TFM_GetAllowedTransfms response.
 */

void UMS_CDSS_TFM_HandleGetAllowedTfmsResp(void *request_handle,
                                           struct UMS_TFM_TransformList *transform_list,
                                           UMS_TFM_FreeResp free_cb,
                                           int32_t upnp_error_code);

/**
 * @brief Handles the CancelTransformTask response event
 *        forms the response XML and sends it to SSM
 *  @param[in] request_handle - supplied in call to UMS_TFM_CancelTransfmTask() callback.
 *  @param[in] upnp_error_code - upnp error code for UMS_TFM_CancelTransfmTask response.
 */
void UMS_CDSS_TFM_HandleCancelTransformTaskResp(void *request_handle,
                                                int32_t upnp_error_code);



/**
 * @brief Handles the GetTransformTaskResult response event
 *        forms the response XML and sends it to SSM
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetTransfmTaskResult() callback.
 *  @param[in] transform_task_result - Transform task result response
 *  @param[in] free_cb - callback to free resources for \p transform_task_result.
 *  @param[in] upnp_error_code - upnp error code for UMS_TFM_GetTransfmTaskResult response.
 */
void UMS_CDSS_TFM_HandleGetTransformTaskResultResp(void *request_handle,
                                                   struct UMS_TFM_TransformTaskResult *transform_task_result,
                                                   UMS_TFM_FreeResp free_cb,
                                                   int32_t upnp_error_code);


/** Handles the UMS_CDS_ITC_EV_TFM_STATUS_UPDATE_EVENT event.
 *
 * @param[in] payload - unused, set to NULL.
 */
void UMS_CDSS_TFM_handleTfmStatusUpdateEvent(const void *payload);

/** Handles the UMS_CDS_ITC_EV_TFM_STATUS_UPDATE_ALARM event.
 *
 * @param[in] payload - unused, set to NULL.
 */
void UMS_CDSS_TFM_handleTfmStatusUpdateAlarm(const void *payload);

/** Handles the UMS_CDS_ITC_EV_GET_TFM_TASK_POS_RESP event.
 *
 * @param[in] payload - unused, set to NULL.
 */
void UMS_CDSS_TFM_HandleGetTfmPositionResp(void *request_handle,
                                           uint32_t queue_position,
                                           uint32_t queue_size,
                                           int32_t upnp_error_code);

/** Handles the UMS_CDS_ITC_EV_SET_TFM_TASK_POS_RESP event.
 *
 * @param[in] payload - unused, set to NULL.
 */

void UMS_CDSS_TFM_HandleSetTfmPositionResp(void *request_handle,
                                           int32_t upnp_error_code);

/**
 * @brief Handles the start transform task action response from the client
 *        posts an event to CDS thread to be handled in its context
 * @param[in] request_handle - Request handle passed in UMS_TFM_StartTransfm callback
 * @param[in] transform_task_id - Transform Task ID of the transform created
 * @param[in] upnp_error_code - error code in case of failure
 */
SYSTEM_STATUS UMS_CDSS_TFM_StartTransfmTaskResp(void *request_handle,
                                                const UMS_String transform_task_id,
                                                int32_t upnp_error_code);


/**
 * @brief Handles the get current transform status list response from the client
 *        posts an event to CDS thread to be handled in its context
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetCurTransfmStList() callback.
 *  @param[in] status_array - array of all submitted transforms and their status.
 *  @param[in] num_statuses - number of entries in \p status_array.
 *  @param[in] free_cb - callback to free resources for \p status_array.
 *  @param[in] upnp_error_code - upnp error code for GetCurrentTransformStatusList response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 */

SYSTEM_STATUS UMS_CDSS_TFM_GetCurTransfmStListResp(void *request_handle,
                                                   struct UMS_TFM_TransformStatus *status_array,
                                                   uint32_t num_statuses,
                                                   UMS_TFM_FreeRespArray free_cb,
                                                   uint32_t upnp_error_code);


/**
 * @brief Handles the GetAllAvailableTransforms list response from the client
 *        posts an event to CDS thread to be handled in its context
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetAllAvailTransfms() callback.
 *  @param[in] transform_list - list of allowed transforms.
 *  @param[in] free_cb - callback to free resources for \p transform_list.
 *  @param[in] upnp_error_code - upnp error code for GetAllAvailableTransforms response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CDSS_TFM_GetAllAvailTransfmsResp(void *request_handle,
                                                   struct UMS_TFM_TransformList *transform_list,
                                                   UMS_TFM_FreeResp free_cb,
                                                   uint32_t upnp_error_code);


/**
 * @brief Handles the GetAllowedTransforms list response from the client
 *        posts an event to CDS thread to be handled in its context
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetAllowedTransfms() callback.
 *  @param[in] transform_list - list of allowed transforms.
 *  @param[in] free_cb - callback to free resources for \p transform_list.
 *  @param[in] upnp_error_code - upnp error code for UMS_TFM_GetAllowedTransfms response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 */

SYSTEM_STATUS UMS_CDSS_TFM_GetAllowedTransfmsResp(void *request_handle,
                                                  struct UMS_TFM_TransformList *transform_list,
                                                  UMS_TFM_FreeResp free_cb,
                                                  uint32_t upnp_error_code);

/**
 * @brief Handles the CancelTransformTask response from the client
 *        posts an event to CDS thread to be handled in its context
 *  @param[in] request_handle - supplied in call to UMS_TFM_CancelTransfmTask() callback.
 *  @param[in] upnp_error_code - upnp error code for UMS_TFM_CancelTransfmTask response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 */

SYSTEM_STATUS UMS_CDSS_TFM_CancelTransformTaskResp(void *request_handle,
                                                   uint32_t upnp_error_code);

/**
 * @brief Handles the GetTransformTaskResult response from the client
 *        posts an event to CDS thread to be handled in its context
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetTransfmTaskResult() callback.
 *  @param[in] transform_task_result - status of each object that was submitted to be
 *             transformed using the StartTransformTask action, and where the result can be located.
 *  @param[in] free_cb - callback to free resources for \p transform_result.
 *  @param[in] upnp_error_code - upnp error code for GetAllowedTransforms response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CDSS_TFM_GetTransformTaskResultResp(void *request_handle,
                                                      struct UMS_TFM_TransformTaskResult *transform_task_result,
                                                      UMS_TFM_FreeResp free_cb,
                                                      uint32_t upnp_error_code);

/** @brief Informs UMS of a TransformStatus update and triggers UMS to event it
 *         after the moderation period has expired.
 *
 *  @param[in] request_handle - Request handle to identify the notification which shall be passed in
 *             the callbacks UMS_TFM_GetTransfmStatus() and UMS_TFM_FreeTransfmStatus()
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 */
SYSTEM_STATUS UMS_CDSS_TFM_TransfmStatusUpdate(void *request_handle);


/**
 * @brief Handles the CDS:X_NDS_GetTransformTaskQueuePosition response from the client
 *        posts an event to CDS thread to be handled in its context
 *  @param[in] request_handle - supplied in call to UMS_TFM_GetTransfmTaskQueuePosition() callback.
 *  @param[in] queue_position - current position of the transform task in the queue
 *  @param[in] queue_size - size of the queue
 *  @param[in] upnp_error_code - upnp error code for X_NDS_GetTransformTaskQueuePosition response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 */

SYSTEM_STATUS UMS_CDSS_TFM_GetTransfmQueuePositionResp(void *request_handle,
                                                       uint32_t queue_position,
                                                       uint32_t queue_size,
                                                       uint32_t upnp_error_code);

/**
 * @brief Handles the CDS:X_NDS_SetTransformTaskQueuePosition response from the client
 *        posts an event to CDS thread to be handled in its context
 *  @param[in] request_handle - supplied in call to UMS_TFM_SetTransfmTaskQueuePosition() callback.
 *  @param[in] upnp_error_code - upnp error code for X_NDS_SetTransformTaskQueuePosition response.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 */

SYSTEM_STATUS UMS_CDSS_TFM_SetTransfmQueuePositionResp(void *request_handle,
                                                       uint32_t upnp_error_code);

#endif

