/*
 * Copyright (c) NDS Limited 2011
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
#include <string.h>
#include <time.h>

#include "system_common.h"
#include "ums.h"

#include "CUnit.h"

#include "ums_c_test_callbacks.h"
#include "ums_c_mock.h"

#include "ssm_upnp_mock.h"

#include "semaphore.h"

#include "ums_test.h"
#include "profile_cfg.h"
#include "action_utils.h"
#include "cds_action_support.h"
#include "compare_utils.h"
#include "browse_utils.h"
#include "timeutils.h"

#define RES(x) RESOURCE_ROOT "vendor_actions/" x

#define VENDOR_ACTION_NAME "X_NDS_Vendor_Action"

#define UPNP_SOAP_E_ACTION_SUCCESS          0
#define UPNP_SOAP_E_ACTION_FAILED           501

#define SSM_UPNP_SOAP_E_INVALID_ACTION    401

#define SET_TYPE(a,b)   ((a)(void *)(b))

/* Initialises the test suite */
static int init_vendor_actions(void)
{
    int rc;

    DBG_START_SUITE();

    rc = set_profile(DEFAULT_CFG);

    if (rc == 0)
    {
        mock_ssm_upnp_init();

        mock_ssm_upnp_start_stop(true);
        rc = TH_PrepareUmsCDSConfig(RES("vendor_actions_config.xml"), NULL);

        if (rc == 0)
        {

            rc = TH_PrepareUmsCDSDb(RES("vendor_actions_db.xml"));

            if (rc == 0)
            {
                if (UMS_CDS_StartService() != UMS_CDS_STATUS_OK)
                {
                    rc = 1;
                    (void)TH_CleanupUmsCDSDb();
                    TH_CleanupUmsCDSConfig();
                }
            }
        }

        if (rc == 1)
        {
            mock_ssm_upnp_start_stop(false);
            mock_ssm_upnp_term();
        }
    }

    return rc;
}

/* Terminates the test suite */
static int term_vendor_actions(void)
{
    int rc = 0;

    if (UMS_CDS_StopService() != UMS_CDS_STATUS_OK)
    {
        rc = 1;
    }

    if (TH_CleanupUmsCDSDb() != 0)
    {
        rc = 1;
    }

    TH_CleanupUmsCDSConfig();

    mock_ssm_upnp_start_stop(false);

    mock_ssm_upnp_term();

    return rc;
}

static bool execute_vendor_action_test(const char *test_name,
                                      const char *action_name,
                                      uint32_t cds_version,
                                      int32_t exp_upnp_err)
{
    IXML_Document *request_doc;
    IXML_Document *response;
    int32_t upnp_err;
    SYSTEM_STATUS status;
    bool test_passed = false;

    DBG_START_TEST();

    request_doc = TH_ConstructGenericReq(action_name, cds_version);

    if (request_doc == NULL)
    {
        CU_FAIL("TH_ConstructGenericReq failed");
        DBG(("TH_ConstructGenericReq failed for test %s\n", test_name));
    }
    else
    {
        IXML_Node *request;

        request = ixmlNode_getFirstChild((IXML_Node *)request_doc);

        TH_SetVendorActionParams(SET_TYPE(SYSTEMUTIL_XML_Node_t, request));

        status = mock_UMS_AsyncAction(action_name, (IXML_Node *)request,
                                      &response, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
            DBG(("%s FAILED (status 0x%08x) for test %s\n",
                 action_name, status, test_name));
        }
        else
        {
            if (upnp_err != exp_upnp_err)
            {
                CU_FAIL("Didn't get expected UPnP error");
                DBG(("UPnP error %u, expected %u for %s in test %s\n",
                      upnp_err, exp_upnp_err, action_name, test_name));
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

static void test_vendor_action_success(void)
{
    bool result;

    DBG_START_TEST();

    result = execute_vendor_action_test("vendoractionsuccess",
                                        VENDOR_ACTION_NAME,
                                        2u,
                                        UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(result, true);

}

static void test_vendor_action_failed(void)
{
    bool result;

    DBG_START_TEST();

    TH_Set_TestCase_id(1u);

    result = execute_vendor_action_test("vendoractionfailed",
                                        VENDOR_ACTION_NAME,
                                        2u,
                                        UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(result, true);

}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_vendor_action_tests[] =
{
    {"Test Vendor Action Success", test_vendor_action_success},
    {"Test Vendor Action failed", test_vendor_action_failed},
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo vendor_actions =
{
    "Vendor Action tests",
    init_vendor_actions,
    term_vendor_actions,
    f_vendor_action_tests
};


