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
#include <stdbool.h>

#include "system_common.h"
#include "systemutil_xml.h"

#include "CUnit.h"

#include "ums_c_mock.h"

#include "ssm_upnp_mock.h"

#include "ums_test.h"
#include "profile_cfg.h"
#include "TestDB.h"
#include "ums_cds.h"
#include "cds_action_support.h"
#include "compare_utils.h"
#include "action_utils.h"

#define RES(x) RESOURCE_ROOT "getsearchsortcaps/" x

#define UPNP_SOAP_E_ACTION_SUCCESS          0
#define UPNP_SOAP_E_ACTION_FAILED           501

#define SSM_UPNP_SOAP_E_INVALID_ACTION    401

static const char *f_esc_map[] = { "GetSearchCapabilities", "GetSortCapabilities"};

/* Initialises the test suite */
static int init_getsearchsortcaps(void)
{
    int rc;

    DBG_START_SUITE();

    rc = set_profile(DEFAULT_CFG);

    if (rc == 0)
    {
        mock_ssm_upnp_init();

        mock_ssm_upnp_start_stop(true);
    }

    return rc;
}

/* Terminates the test suite */
static int term_getsearchsortcaps(void)
{
    int rc = 0;

    mock_ssm_upnp_start_stop(false);

    mock_ssm_upnp_term();

    return rc;
}

static bool execute_getsearchsortcaps_test(const char *test_name,
                                           const char *action_name,
                                           const char *config_fn,
                                           uint32_t cds_version,
                                           int32_t expected_upnp_err)
{
    IXML_Document *req_doc;
    IXML_Document *response;
    int32_t upnp_err;
    SYSTEM_STATUS status;
    bool test_passed = false;
    IXML_Node *request;
    int rc = 1;

    rc = TH_PrepareUmsCDSConfig(config_fn, NULL);

    if (rc != 0)
    {
        CU_FAIL("TH_PrepareUmsCDSConfig failed");
        DBG(("TH_PrepareUmsCDSConfig failed for test %s\n", test_name));
    }
    else
    {
        if (UMS_CDS_StartService() != UMS_CDS_STATUS_OK)
        {
            rc = 1;
            CU_FAIL("UMS_CDS_StartService failed");
            DBG(("UMS_CDS_StartService failed for test %s\n", test_name));
        }
    }

    if (rc == 0)
    {
        req_doc = TH_ConstructGenericReq(action_name, cds_version);

        if (req_doc == NULL)
        {
            CU_FAIL("TH_ConstructGenericReq failed");
            DBG(("TH_ConstructGenericReq failed for test %s\n", test_name));
        }
        else
        {
            request = ixmlNode_getFirstChild((IXML_Node *)req_doc);
            status = mock_UMS_SyncAction(action_name,
                                         (IXML_Node *)request, &response, &upnp_err);

            if (!SYSTEM_STATUS_IS_OK(status))
            {
                CU_FAIL("mock_UMS_AsyncAction() FAILED");
                DBG(("%s FAILED (status 0x%08x) for test %s\n",action_name, status, test_name));
            }
            else
            {
                if (upnp_err != expected_upnp_err)
                {
                    DBG(("upnp ERROR 0x%08x for %s in test %s\n", upnp_err, action_name, test_name));
                    CU_FAIL("Didn't get the expected upnp ERROR");
                }
                else
                {
                    if (upnp_err != UPNP_SOAP_E_ACTION_SUCCESS)
                    {
                        /* we got the expected UPnP error. It's not success so
                         * nothing else to check. */
                        test_passed = true;
                    }
                    else
                    {
                        IXML_Node *result_node = ixmlNode_getFirstChild(
                                                                    (IXML_Node *)response);
                        if (result_node == NULL)
                        {
                            CU_FAIL("result_node == NULL");
                            DBG(("result_node == NULL for %s in test %s\n", action_name, test_name));
                        }
                        else
                        {
                            struct testdata t;

                            if (TH_GetRespTD("getsearchsortcaps",
                                             test_name,
                                             action_name,
                                             &t,
                                             f_esc_map,
                                             ARRAY_SIZE(f_esc_map)) == 0)
                            {
                                if (compareNodes_debug("getsearchsortcaps", test_name,
                                                       result_node, t.node) == 0)
                                {
                                    test_passed = true;
                                }
                                else
                                {
                                    CU_FAIL("compareNodes(result_node, expected) != 0");
                                    DBG(("compareNodes(result_node, expected) != 0"
                                         " for getsearchsortcaps in test %s\n", test_name));
                                }
                                TH_FreeTD(&t);
                            }
                        }
                        ixmlDocument_free(response);
                    }
                }
            }
            ixmlDocument_free(req_doc);
        }
        (void)UMS_CDS_StopService();
        TH_CleanupUmsCDSConfig();
    }
    return test_passed;
}


static void test_getsearchcaps_valid(void)
{
    bool test_pass;

    DBG_START_TEST();

    test_pass = execute_getsearchsortcaps_test("getsearchcaps_valid",
                                               "GetSearchCapabilities",
                                               RES("getsearchsortcaps_cfg.xml"),
                                               2u,
                                               UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

static void test_getsearchcaps_invalid_cds_version(void)
{
    bool test_pass;

    DBG_START_TEST();

    test_pass = execute_getsearchsortcaps_test("getsearchcaps_invalid_cds_version",
                                               "GetSearchCapabilities",
                                               RES("getsearchsortcaps_cfg.xml"),
                                               4u,
                                               SSM_UPNP_SOAP_E_INVALID_ACTION);
    CU_ASSERT_EQUAL(test_pass, true);
}

static void test_getsearchcaps_nosearchableprops(void)
{
    bool test_pass;

    DBG_START_TEST();

    test_pass = execute_getsearchsortcaps_test("getsearchcaps_no_searchable",
                                               "GetSearchCapabilities",
                                               RES("getsearchcaps_no_searchable_cfg.xml"),
                                               2u,
                                               UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

static void test_getsearchcaps_allsearchable(void)
{
    bool test_pass;

    DBG_START_TEST();

    test_pass = execute_getsearchsortcaps_test("getsearchcaps_all_searchable",
                                               "GetSearchCapabilities",
                                               RES("getsearchcaps_all_searchable_cfg.xml"),
                                               2u,
                                               UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

static void test_getsortcaps_valid(void)
{
    bool test_pass;

    DBG_START_TEST();

    test_pass = execute_getsearchsortcaps_test("getsortcaps_valid",
                                               "GetSortCapabilities",
                                               RES("getsearchsortcaps_cfg.xml"),
                                               2u,
                                               UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

static void test_getsortcaps_invalid_cds_version(void)
{
    bool test_pass;

    DBG_START_TEST();

    test_pass = execute_getsearchsortcaps_test("getsortcaps_invalid_cds_version",
                                               "GetSortCapabilities",
                                               RES("getsearchsortcaps_cfg.xml"),
                                               4u,
                                               SSM_UPNP_SOAP_E_INVALID_ACTION);
    CU_ASSERT_EQUAL(test_pass, true);
}

static void test_getsortcaps_nosortableprops(void)
{
    bool test_pass;

    DBG_START_TEST();

    test_pass = execute_getsearchsortcaps_test("getsortcaps_no_sortable",
                                               "GetSortCapabilities",
                                               RES("getsortcaps_no_sortable_cfg.xml"),
                                               2u,
                                               UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

static void test_getsearchcaps_allsortable(void)
{
    bool test_pass;

    DBG_START_TEST();

    test_pass = execute_getsearchsortcaps_test("getsortcaps_all_sortable",
                                               "GetSortCapabilities",
                                               RES("getsortcaps_all_sortable_cfg.xml"),
                                               2u,
                                               UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_getsearchsortcaps_tests[] =
{
    {"Test Valid GetSearchCapabilities", test_getsearchcaps_valid},
    {"Test GetSearchCapabilities Invalid CDS Version", test_getsearchcaps_invalid_cds_version},
    {"Test GetSearchCapabilities No Searchable props", test_getsearchcaps_nosearchableprops},
    {"Test GetSearchCapabilities All Searchable props", test_getsearchcaps_allsearchable},
    {"Test Valid GetSortCapabilities", test_getsortcaps_valid},
    {"Test GetSortCapabilities Invalid CDS Version", test_getsortcaps_invalid_cds_version},
    {"Test GetSortCapabilities No Sortable props", test_getsortcaps_nosortableprops},
    {"Test GetSortCapabilities All Sortable props", test_getsearchcaps_allsortable},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo getsearchsortcaps =
{
    "GetSearchSortCapabilities tests",
    init_getsearchsortcaps,
    term_getsearchsortcaps,
    f_getsearchsortcaps_tests
};


