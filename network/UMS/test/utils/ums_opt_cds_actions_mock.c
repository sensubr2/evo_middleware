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
 *
 *  ums_opt_cds_actions_mock.c : This file contains the UMS client callback function
 *                               implementation for CDS optional actions.
 *
 *
 */

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "ustring.h"
#include "ums_cds.h"
#include "ums_opt_cds_actions_mock.h"

#define UPNP_ACTION_SUCCESS                 0
#define UPNP_ACTION_FAILED                  501
#define UPNP_ACTION_INVALID_ARGS            402

union test_cds_opt_action_params f_cds_opt_action_params;
int32_t f_exp_upnp_error_code = 0;
uint32_t f_exp_cb_status = 0u;

static uint32_t test_delete_resource(const UMS_String resource_uri,
                                     void *request_handle);

static struct UMS_CDS_ActionCbs f_cds_opt_action_cbs =
{
    test_delete_resource
};

static uint32_t test_delete_resource(const UMS_String resource_uri,
                                     void *request_handle)
{
    uint32_t err_code = f_exp_cb_status;

    if (err_code == 0u)
    {
        if (ustrcmp(resource_uri, f_cds_opt_action_params.del_resource.res_uri) == 0)
        {
            UMS_CDS_SendDeleteResResp(request_handle,
                                      (uint32_t)f_exp_upnp_error_code);
        }
        else
        {
            err_code = (int32_t)UPNP_ACTION_INVALID_ARGS;
        }
    }

    return err_code;
}

void TH_SetOptActionCallbackStatus(uint32_t exp_cb_status)
{
    f_exp_cb_status = exp_cb_status;
}

void TH_SetOptActionsParams(union test_cds_opt_action_params *params,
                            int32_t upnp_error_code)
{
    memset(&f_cds_opt_action_params, 0 , sizeof(f_cds_opt_action_params));
    if (NULL != params)
    {
        memcpy(&f_cds_opt_action_params, params, sizeof(f_cds_opt_action_params));
    }
    f_exp_upnp_error_code = upnp_error_code;
}

int TH_InitCDSOptionalActions(void)
{
    int rc = 1;

    if (UMS_CDS_RegisterOptCDSActions(&f_cds_opt_action_cbs) == UMS_CDS_STATUS_OK)
    {
        rc = 0;
    }

    return rc;
}


