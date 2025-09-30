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

#ifndef CDS_TRANSFORMS_INT_H
#define CDS_TRANSFORMS_INT_H

/** @cond PRIVATE_API */

/** @defgroup UMS_CDS_TRANSFORM_INTERNAL_TYPES CDS transform type definitions
 * @ingroup UMS_CDSS_TRANSFORMS
 */

/** @addtogroup UMS_CDS_TRANSFORM_INTERNAL_TYPES
 * @{
 */

/** Transform res desc info */
struct cds_transform_res_desc
{
    UMS_String obj_id; /* Object ID of the resource */
    UMS_String res_id; /* res@id property of the resource
                          componentIDs and objectUpdateID are not supported now */

    UMS_CDS_OBJECT_HANDLE object; /* CDS object handle for the object id */
    void *cont_priv;              /* The corresponding container private data of which the item is a part of */
    struct UMS_CDS_ContainerCbs *cont_cbs; /* The container cbs are stored
                                               which shall be used to free the object handle*/
};

/* Msg structure to post the StartTransformTask resp to UMS CDS Thread */
struct cds_start_transfm_task_resp_msg
{
    void *request_handle;
    const UMS_String transform_task_id;
    int32_t upnp_error_code;
};

/* Msg structure to post the GetCurrentTransformStatusList resp to UMS CDS Thread */
struct cds_cur_transfm_status_list_resp_msg
{
    void *request_handle;
    struct UMS_TFM_TransformStatus *status_array;
    uint32_t num_statuses;
    UMS_TFM_FreeRespArray free_cb;
    int32_t upnp_error_code;
};

/* Msg structure to post the GetAllAvailableTransforms/GetAllowedTransforms resp to UMS CDS Thread */
struct cds_transform_list_resp_msg
{
    void *request_handle;
    struct UMS_TFM_TransformList *transform_list;
    UMS_TFM_FreeResp free_cb;
    int32_t upnp_error_code;
};

/* Msg structure to post the CancelTransformTask resp to UMS CDS Thread */
struct cds_cancel_transform_task_resp
{
    void *request_handle;
    int32_t upnp_error_code;
};

/* Msg structure to post the GetTransformTaskResult resp to UMS CDS Thread */
struct cds_transform_task_result_resp
{
    void *request_handle;
    struct UMS_TFM_TransformTaskResult *transform_task_result;
    UMS_TFM_FreeResp free_cb;
    int32_t upnp_error_code;
};

/* Msg structure to post the X_NDS_GetTransformTaskQueuePosition resp to UMS CDS Thread */
struct cds_get_tfm_queue_pos_resp
{
    void *request_handle;
    uint32_t queue_position;
    uint32_t queue_size;
    int32_t upnp_error_code;
};

/* Msg structure to post the X_NDS_SetTransformTaskQueuePosition resp to UMS CDS Thread */
struct cds_set_tfm_queue_pos_resp
{
    void *request_handle;
    int32_t upnp_error_code;
};

/* Msg structure to post the UMS_TFM_TransfmStatusUpdate notification to UMS CDS Thread */
struct cds_transform_status_update
{
    void *request_handle;
};

#endif

