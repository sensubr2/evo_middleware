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
 * File :        transform_vendor_actions.c
 * Description : This file contains the test suite for CDS Transforms Vendor defined actions
 *
 *
 */

#include "system_common.h"
#include "ums.h"

#include "CUnit.h"

#include "profile_cfg.h"
#include "ums_c_mock.h"
#include "ums_c_test_callbacks.h"
#include "compare_utils.h"
#include "ums_test.h"
#include "ssm_upnp_mock.h"
#include "cds_action_support.h"
#include "ums_transforms_mock.h"

#include "ums_cds.h"
#include "ums_tfm.h"

/* define location of test directory/files */
#define RES(x)      RESOURCE_ROOT "transform_vendor_actions/" x

#define UPNP_ACTION_SUCCESS                 0
#define UPNP_ACTION_FAILED                  501
#define UPNP_ACTION_INVALID_ARGS            402

static int init_tests(void)
{
    int rc = 1;
    struct UMS_TFM_Callbacks cbs;
    struct tfm_cbs_ret_status cb_status;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        mock_ssm_upnp_init();

        mock_ssm_upnp_start_stop(true);

        if (UMS_Init(NULL) == UMS_STATUS_OK)
        {
            if(UMS_CDS_Init(NULL) == UMS_CDS_STATUS_OK)
            {
                if(UMS_TFM_Init() == UMS_TFM_STATUS_OK)
                {
                    mock_tfm_gettransform_callbacks(&cbs);
                    if(UMS_TFM_RegisterCallbacks(&cbs) == UMS_TFM_STATUS_OK)
                    {
                        if(init_tfm_mock() == 0)
                        {
                            mock_tfm_get_cbs_ret_status_ok(&cb_status);
                            mock_tfm_set_cbs_ret_status(&cb_status);
                            if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
                            {
                                rc = 0;
                            }

                            if(rc == 1)
                            {
                                (void)term_tfm_mock();
                            }
                        }
                        if(rc == 1)
                        {
                            (void)UMS_TFM_Term();
                        }
                    }
                }
                if(rc == 1)
                {
                    UMS_CDS_Term();
                }
            }
            if(rc == 1)
            {
                UMS_Term();
            }
        }
    }

    return rc;
}

static int term_tests(void)
{
    int rc = 0;

    if (UMS_CDS_StopService() != UMS_CDS_STATUS_OK)
    {
        rc = 1;
    }

    if (term_tfm_mock() == 1)
    {
        rc = 1;
    }

    if (UMS_TFM_Term() != UMS_TFM_STATUS_OK)
    {
        rc = 1;
    }

    UMS_CDS_Term();

    UMS_Term();

    mock_ssm_upnp_start_stop(false);
    mock_ssm_upnp_term();

    return rc;
}

static bool run_transform_vendor_actions_test(const char *test_name,
                                              uint32_t exp_upnp_err,
                                              const char *action_name,
                                              bool set_exp_args,
                                              bool validate_resp)
{
    bool test_passed = false;
    int err = 0;
    struct testdata t_req;
    struct testdata t_resp;

    DBG_START_TEST();

    t_req.doc = NULL;
    t_resp.doc = NULL;


    err = mock_tfm_set_exp_req("transform_vendor_actions",
                               test_name,
                               set_exp_args);

    if (err == 0)
    {
        err = TH_GetReqTD("transform_vendor_actions",
                          test_name,
                          action_name,
                          &t_req);
    }
    else
    {
        DBG(("TFM_set_exp_result failed\n"));
    }

    if (err == 0)
    {
        if ((exp_upnp_err == UPNP_ACTION_SUCCESS) && (validate_resp == true))
        {
            err = TH_GetRespTD("transform_vendor_actions",
                               test_name,
                               action_name,
                               &t_resp,
                               NULL,
                               0);
        }
    }
    else
    {
        DBG(("TH_GetReqTD failed\n"));
    }

    if (err != 0)
    {
        DBG(("TH_GetRespTD failed\n"));
    }
    else
    {
        SYSTEM_STATUS status;
        IXML_Document *xml_out = NULL;
        int32_t upnp_err;

        status = mock_UMS_AsyncAction(action_name, t_req.node,
                                      &xml_out, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
            DBG(("mock_UMS_AsyncAction()() FAILED (input %s_in.xml, status 0x%08x)\n",
                 test_name, status));
        }
        else
        {
            CU_ASSERT(upnp_err == exp_upnp_err);
            if (upnp_err != exp_upnp_err)
            {
                DBG(("Unexpected UPnP error %d (input %s_in.xml)\n",
                     upnp_err, test_name));
            }
            else
            {
                /* we got the expected result. If it wasn't success then there's
                 * no response to check and so test passed. */
                if (upnp_err != UPNP_ACTION_SUCCESS)
                {
                    test_passed = true;
                }
                else if(validate_resp == true)
                {
                    IXML_Node *result_node = ixmlNode_getFirstChild(
                        (IXML_Node *)xml_out);

                    if (result_node == NULL)
                    {
                        CU_FAIL("result_node == NULL");
                        DBG(("result_node == NULL"));
                    }
                    else
                    {
                        if (compareNodes_debug("transform_vendor_actions", test_name,
                                               result_node, t_resp.node) != 0)
                        {
                            CU_FAIL("compareNodes(result_node, expected) != 0");
                            DBG(("compareNodes(result_node, expected) != 0\n"));
                        }
                        else
                        {
                            test_passed = true;
                        }
                    }
                    TH_FreeTD(&t_resp);
                }
                else
                {
                    test_passed = true;
                }
            }

            if (xml_out != NULL)
            {
                ixmlDocument_free(xml_out);
            }
        }

        TH_FreeTD(&t_req);
    }

    return test_passed;
}

/* Test X_NDS_GetTransformTaskQueuePosition action success */
static void test_get_tfm_task_position_success(void)
{
    union tfm_response resp;

    resp.get_tfm_task_pos.queue_position = 2u;
    resp.get_tfm_task_pos.queue_size = 5u;

    mock_tfm_set_exp_resp(&resp, UPNP_ACTION_SUCCESS);

    CU_ASSERT(run_transform_vendor_actions_test("x_nds_get_tfm_task_queue_pos_01",
                                                UPNP_ACTION_SUCCESS,
                                                "X_NDS_GetTransformTaskQueuePosition",
                                                true,
                                                true));
}

/* Test X_NDS_GetTransformTaskQueuePosition action failure where client callback returns failure */
static void test_get_tfm_task_position_client_cb_failed(void)
{
    struct tfm_cbs_ret_status cb_status;

    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    cb_status.get_transform_task_pos_status = UMS_TFM_STATUS_FAILED;
    mock_tfm_set_cbs_ret_status(&cb_status);

    CU_ASSERT(run_transform_vendor_actions_test("x_nds_get_tfm_task_queue_pos_02",
                                                UPNP_ACTION_FAILED,
                                                "X_NDS_GetTransformTaskQueuePosition",
                                                false,
                                                true));
}

/* Test X_NDS_GetTransformTaskQueuePosition action failure */
static void test_get_tfm_task_position_client_error(void)
{
    mock_tfm_set_exp_cb_err_code(UPNP_ACTION_FAILED);

    CU_ASSERT(run_transform_vendor_actions_test("x_nds_get_tfm_task_queue_pos_03",
                                                UPNP_ACTION_FAILED,
                                                "X_NDS_GetTransformTaskQueuePosition",
                                                false,
                                                true));
    mock_tfm_set_exp_cb_err_code(0);
}

/* Test X_NDS_GetTransformTaskQueuePosition Invalid Args */
static void test_get_tfm_task_position_invalid_args(void)
{
    CU_ASSERT(run_transform_vendor_actions_test("x_nds_get_tfm_task_queue_pos_04",
                                                UPNP_ACTION_INVALID_ARGS,
                                                "X_NDS_GetTransformTaskQueuePosition",
                                                false,
                                                false));
}

/* Test X_NDS_SetTransformTaskQueuePosition action success */
static void test_set_tfm_task_position_success(void)
{
    CU_ASSERT(run_transform_vendor_actions_test("x_nds_set_tfm_task_queue_pos_01",
                                                UPNP_ACTION_SUCCESS,
                                                "X_NDS_SetTransformTaskQueuePosition",
                                                true,
                                                false));
}

/* Test X_NDS_SetTransformTaskQueuePosition action invalid position */
static void test_set_tfm_task_position_invalid_position(void)
{
    CU_ASSERT(run_transform_vendor_actions_test("x_nds_set_tfm_task_queue_pos_02",
                                                UPNP_ACTION_INVALID_ARGS,
                                                "X_NDS_SetTransformTaskQueuePosition",
                                                false,
                                                false));
}

/* Test X_NDS_SetTransformTaskQueuePosition action failure where client callback returns failure */
static void test_set_tfm_task_position_client_cb_failed(void)
{
    struct tfm_cbs_ret_status cb_status;

    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    cb_status.set_transform_task_pos_status = UMS_TFM_STATUS_FAILED;
    mock_tfm_set_cbs_ret_status(&cb_status);

    CU_ASSERT(run_transform_vendor_actions_test("x_nds_set_tfm_task_queue_pos_03",
                                                UPNP_ACTION_FAILED,
                                                "X_NDS_SetTransformTaskQueuePosition",
                                                false,
                                                false));
}

/* Test X_NDS_SetTransformTaskQueuePosition action failure */
static void test_set_tfm_task_position_client_error(void)
{
    mock_tfm_set_exp_cb_err_code(UPNP_ACTION_FAILED);

    CU_ASSERT(run_transform_vendor_actions_test("x_nds_set_tfm_task_queue_pos_04",
                                                UPNP_ACTION_FAILED,
                                                "X_NDS_SetTransformTaskQueuePosition",
                                                false,
                                                false));
    mock_tfm_set_exp_cb_err_code(0);
}

/* Test X_NDS_SetTransformTaskQueuePosition invalid arguments */
static void test_set_tfm_task_position_invalid_args(void)
{
    CU_ASSERT(run_transform_vendor_actions_test("x_nds_set_tfm_task_queue_pos_05",
                                                UPNP_ACTION_INVALID_ARGS,
                                                "X_NDS_SetTransformTaskQueuePosition",
                                                false,
                                                false));
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_transform_vendor_actions_tests[] =
{
    { "X_NDS_GetTransformTaskQueuePosition Success",                test_get_tfm_task_position_success},
    { "X_NDS_GetTransformTaskQueuePosition client callback failed", test_get_tfm_task_position_client_cb_failed},
    { "X_NDS_GetTransformTaskQueuePosition Error",                  test_get_tfm_task_position_client_error},
    { "X_NDS_GetTransformTaskQueuePosition Invalid args",           test_get_tfm_task_position_invalid_args},

    { "X_NDS_SetTransformTaskQueuePosition Success",                test_set_tfm_task_position_success},
    { "X_NDS_SetTransformTaskQueuePosition invalid position ",      test_set_tfm_task_position_invalid_position},
    { "X_NDS_SetTransformTaskQueuePosition client callback failed", test_set_tfm_task_position_client_cb_failed},
    { "X_NDS_SetTransformTaskQueuePosition Error",                  test_set_tfm_task_position_client_error},
    { "X_NDS_SetTransformTaskQueuePosition Invalid Args",           test_set_tfm_task_position_invalid_args},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo transform_vendor_actions =
{
    "Transforms Vendor Actions",
    init_tests,
    term_tests,
    f_transform_vendor_actions_tests
};

