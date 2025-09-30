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
 * File :        cancel_transform.c
 * Description : This file contains the Cancel Transform test suite.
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
#define RES(x)      RESOURCE_ROOT "cancel_transform_task/" x

#define UPNP_ACTION_SUCCESS                 0
#define UPNP_ACTION_FAILED                  501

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

static bool run_cancel_transform_task_test(const char *test_name,
                                      uint32_t exp_upnp_err,
                                      bool set_exp_args)
{
    bool test_passed = false;
    int err = 0;
    struct testdata t_req;

    DBG_START_TEST();

    t_req.doc = NULL;

    mock_tfm_set_exp_resp(NULL, exp_upnp_err);

    if(err == 0)
    {
        err = mock_tfm_set_exp_req("cancel_transform_task",
                                   test_name,
                                   set_exp_args);
    }

    if (err == 0)
    {
        err = TH_GetReqTD("cancel_transform_task",
                          test_name,
                          "CancelTransformTask",
                          &t_req);
    }
    else
    {
        DBG(("TFM_set_exp_result failed\n"));
    }

    if (err != 0)
    {
        DBG(("TH_GetReqTD failed\n"));
    }
    else
    {
        SYSTEM_STATUS status;
        IXML_Document *xml_out = NULL;
        int32_t upnp_err;

        status = mock_UMS_AsyncAction("CancelTransformTask", t_req.node,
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
                test_passed = true;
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

/* Test Cancel transform action success*/
static void test_cancel_transform_task_success(void)
{
    CU_ASSERT(run_cancel_transform_task_test("cancel_transform_task_01",
                                             UPNP_ACTION_SUCCESS,
                                             true));
}

/* Test Cancel transform client callback failed */
static void test_cancel_transform_task_client_cb_failed(void)
{
    struct tfm_cbs_ret_status cb_status;
    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    cb_status.cancel_transform_task_status = UMS_TFM_STATUS_FAILED;
    mock_tfm_set_cbs_ret_status(&cb_status);

    CU_ASSERT(run_cancel_transform_task_test("cancel_transform_task_02",
                                             UPNP_ACTION_FAILED,
                                             true));

    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    mock_tfm_set_cbs_ret_status(&cb_status);
}

/* Test Cancel transform client error  */
static void test_cancel_transform_task_error(void)
{
    CU_ASSERT(run_cancel_transform_task_test("cancel_transform_task_03",
                                            UPNP_ACTION_FAILED,
                                            true));
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_cancel_transform_task_tests[] =
{
    { "Cancel Transform Task Success",                test_cancel_transform_task_success},
    { "Cancel Transform Task client callback failed", test_cancel_transform_task_client_cb_failed},
    { "Cancel Transform Task Error",                  test_cancel_transform_task_error},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo cancel_transform_task =
{
    "Cancel tests",
    init_tests,
    term_tests,
    f_cancel_transform_task_tests
};

