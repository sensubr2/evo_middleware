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
#ifndef UMS_TRANSFORMS_MOCK_H
#define UMS_TRANSFORMS_MOCK_H

#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include "ums_common.h"
#include "ums_tfm.h"

/* Contains all the return statuses for mock TFM callback functions */
struct tfm_cbs_ret_status
{
    SYSTEM_STATUS get_allowed_transforms_status;
    SYSTEM_STATUS get_all_available_status;
    SYSTEM_STATUS start_transform_task_status;
    SYSTEM_STATUS cancel_transform_task_status;
    SYSTEM_STATUS get_transform_task_result_status;
    SYSTEM_STATUS get_transforms_status;
    SYSTEM_STATUS get_curr_transformstatus_list_status;
    SYSTEM_STATUS get_transform_status_status;
    SYSTEM_STATUS free_transform_status;
    SYSTEM_STATUS get_transform_task_pos_status;
    SYSTEM_STATUS set_transform_task_pos_status;
};

/* Structure to hold the parameters to be sent in start transform response */
struct start_tfm_task_resp
{
    UMS_String transform_task_id;
};

/* Structure to hold the parameters to be sent in get current transform status list response */
struct tfm_status_list_resp
{
    struct UMS_TFM_TransformStatus *status_array;
    uint32_t num_statuses;
    UMS_TFM_FreeRespArray free_cb;
};

/* Structure to hold the parameters to be sent in GetAllAvailableTransforms/GetAllowedTransforms
   status list response */
struct transform_list_resp
{
    struct UMS_TFM_TransformList *transform_list;
    UMS_TFM_FreeResp free_cb;
};

/* Structure to hold the parameters to be sent in get transform task result response */
struct get_transform_task_result_resp
{
    struct UMS_TFM_TransformTaskResult *transform_task_result;
    UMS_TFM_FreeResp free_cb;
};

/* Structure to hold the parameters to be sent in X_NDS_SetTransformTaskQueuePosition result response */
struct get_transform_task_position_resp
{
    uint32_t queue_position;
    uint32_t queue_size;
};

/* Union of storing the exp response for different actions */
union tfm_response
{
    struct start_tfm_task_resp start_transform_task;
    struct tfm_status_list_resp curr_tfm_status_list;
    struct transform_list_resp transform_list;
    struct get_transform_task_result_resp get_tfm_task_result;
    struct get_transform_task_position_resp get_tfm_task_pos;
};

int init_tfm_mock(void);
int term_tfm_mock(void);
int init_tfm_mock_db(const char *db_filename);
int term_tfm_mock_db(void);

int mock_tfm_set_exp_req(const char *test_suite,
                         const char *test_name,
                         bool set_exp_args);

void mock_tfm_set_exp_resp(union tfm_response *resp, int32_t upnp_error_code);

void mock_tfm_gettransform_callbacks(struct UMS_TFM_Callbacks *cbs);

void mock_tfm_set_exp_cb_err_code(int32_t err_code);

/* Defaults all the callback statuses to UMS_TFM_STATUS_OK */
void mock_tfm_get_cbs_ret_status_ok(struct tfm_cbs_ret_status *cbs_status);

/* Sets the callback statuses */
void mock_tfm_set_cbs_ret_status(struct tfm_cbs_ret_status *cbs_status);

UMS_String mock_tfm_Strdup(const UMS_String in_str);


#endif
