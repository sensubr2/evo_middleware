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
 * File :        ums_opt_cds_actions_mock.h
 *
 * This file provides the interfaces to get the test call back functions used
 * in Test harness
 */


#ifndef UMS_OPT_CDS_ACTIONS_MOCK_H
#define UMS_OPT_CDS_ACTIONS_MOCK_H

#include <stdint.h>

struct delete_resource_params
{
    const UMS_String res_uri;
};

union test_cds_opt_action_params
{
    struct delete_resource_params del_resource;
};

void TH_SetOptActionCallbackStatus(uint32_t exp_cb_status);
void TH_SetOptActionsParams(union test_cds_opt_action_params *params, int32_t upnp_error_code);
int TH_InitCDSOptionalActions(void);

#endif /* UMS_OPT_CDS_ACTIONS_MOCK_H */

