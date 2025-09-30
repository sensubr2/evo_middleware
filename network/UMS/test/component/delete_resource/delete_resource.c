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
 * File :        delete_resource.c
 * Description : This file contains the DeleteResource test suite.
 *
 *
 */

#include <stdint.h>
#include <stdbool.h>

#include "system_common.h"
#include "systemutil_xml.h"
#include "CUnit.h"

#include "profile_cfg.h"
#include "compare_utils.h"
#include "ums_test.h"
#include "ssm_upnp_mock.h"

#include "ums.h"
#include "ums_cds.h"

#include "xml_utils.h"
#include "action_utils.h"
#include "ums_opt_cds_actions_mock.h"

#define UPNP_ACTION_SUCCESS                 0
#define UPNP_ACTION_FAILED                  501
#define UPNP_ACTION_INVALID_ARGS            402

static int init_tests(void)
{
    int rc = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        mock_ssm_upnp_init();

        mock_ssm_upnp_start_stop(true);

        if (UMS_Init(NULL) == UMS_STATUS_OK)
        {
            if(UMS_CDS_Init(NULL) == UMS_CDS_STATUS_OK)
            {
                if(TH_InitCDSOptionalActions() == 0)
                {
                    if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
                    {
                        rc = 0;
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

    UMS_CDS_Term();

    UMS_Term();

    mock_ssm_upnp_start_stop(false);
    mock_ssm_upnp_term();

    return rc;
}

static bool run_delete_resource_test(const char *test_name,
                                     uint32_t cds_version,
                                     const UMS_String res_uri_arg,
                                     int32_t exp_upnp_err)
{
    IXML_Document *request_doc;
    IXML_Document *response;
    int32_t upnp_err;
    SYSTEM_STATUS status;
    bool test_passed = false;
    union test_cds_opt_action_params params;

    DBG_START_TEST();

    request_doc = TH_ConstructDeleteResource((const char *)res_uri_arg);

    if (request_doc == NULL)
    {
        CU_FAIL("TH_ConstructDeleteResource failed");
        DBG(("TH_ConstructDeleteResource failed for test %s\n", test_name));
    }
    else
    {
        IXML_Node *request;

        request = ixmlNode_getFirstChild((IXML_Node *)request_doc);

        /* Set Expected Args */
        params.del_resource.res_uri = res_uri_arg;
        TH_SetOptActionsParams(&params, exp_upnp_err);

        status = mock_UMS_AsyncAction("DeleteResource", (IXML_Node *)request,
                                      &response, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
            DBG(("DeleteResource FAILED (status 0x%08x) for test %s\n",
                 status, test_name));
        }
        else
        {
            if (upnp_err != exp_upnp_err)
            {
                CU_FAIL("Didn't get expected UPnP error");
                DBG(("UPnP error %u, expected %u for DeleteResource in test %s\n",
                      upnp_err, exp_upnp_err, test_name));
            }
            else
            {
                test_passed = true;
            }
        }
    }

    ixmlDocument_free(request_doc);

    return test_passed;
}

static void test_delete_resource_success(void)
{
    bool result;

    DBG_START_TEST();

    result = run_delete_resource_test("delete_resource_success",
                                      2u,
                                      U("http://10.201.100.12/pvr/onelife.ts"),
                                      UPNP_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(result, true);

}

static void test_delete_resource_cb_failed(void)
{
    bool result;

    DBG_START_TEST();

    TH_SetOptActionCallbackStatus((uint32_t)UPNP_ACTION_FAILED);

    result = run_delete_resource_test("delete_resource_cb_failed",
                                      2u,
                                      U("http://10.201.100.12/pvr/onelife.ts"),
                                      UPNP_ACTION_FAILED);
    CU_ASSERT_EQUAL(result, true);

}

static void test_delete_resource_error(void)
{
    bool result;

    DBG_START_TEST();

    result = run_delete_resource_test("delete_resource_error",
                                      2u,
                                      U("http://10.201.100.12/pvr/onelife.ts"),
                                      UPNP_ACTION_FAILED);
    CU_ASSERT_EQUAL(result, true);

}

static void test_delete_resource_invalid_args(void)
{
    bool result;

    DBG_START_TEST();

    result = run_delete_resource_test("delete_resource_invalid_args",
                                      2u,
                                      NULL,
                                      UPNP_ACTION_INVALID_ARGS);
    CU_ASSERT_EQUAL(result, true);

}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_delete_resource_tests[] =
{
    {"Test Delete Resource Success", test_delete_resource_success},
    {"Test Delete Resource Callback failed", test_delete_resource_cb_failed},
    {"Test Delete Resource Error", test_delete_resource_error},
    {"Test Delete Resource Invalid Args", test_delete_resource_invalid_args},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo delete_resource =
{
    "Delete Resource tests",
    init_tests,
    term_tests,
    f_delete_resource_tests
};

