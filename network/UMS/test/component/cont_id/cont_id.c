/*
 * Copyright (c) NDS Limited 2012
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
#include "system_common.h"
#include "ums.h"
#include "ums_cds.h"

#include "CUnit.h"

#include "ssm_upnp_mock.h"
#include "ums_c_test_callbacks.h"
#include "ums_c_mock.h"
#include "ums_test.h"
#include "action_utils.h"
#include "browse_utils.h"

#define RES(x) RESOURCE_ROOT "cont_id/" x

/* UPnP error codes */

#define UPNP_SOAP_E_ACTION_SUCCESS          0
#define UPNP_SOAP_E_ACTION_FAILED           501
#define UPNP_SOAP_E_CDS_NO_SUCH_OBJECT      701


/* Initialises the test suite */
static int init_cont_id(void)
{
    DBG_START_SUITE();

    return TH_init_browse_test(RES("cont_id_config.xml"), RES("cont_id_db.xml"));
}

/* Terminates the test suite */
static int term_cont_id(void)
{
    return TH_term_browse_test();
}

/* Test browsing an arbitrary container id.
 *
 * This test confirms that if we perform a BrowseDC on an arbitrary container id
 * we can resolve it to the correct container. */
static void test_browsedc_root(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("cont_id", /* Test suite */
                                       "browseRoot", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browse metadata on an item whose CDS Object ID contains an arbitrary
 * container id string. This tests that we can resolve it to the correct
 * container. */
static void test_browsemd_item(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("cont_id", /* Test suite */
                                       "browseMDItem", /* Test name */
                                       false,         /* BrowseDC */
                                       "\\Home Network\\PVR@VIDEO:45:213:356", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       1u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/** Test destroy on an item whose CDS Object ID contains an arbitrary
  * container id string. */
static void test_destroy_object(void)

{
    IXML_Document *request_doc;
    IXML_Document *response;
    int32_t upnp_err;
    SYSTEM_STATUS status;

    DBG_START_TEST();

    request_doc = TH_ConstructDestroyObject(false, "\\Home Network@AUDIO:4:5:6", NULL);

    if (request_doc == NULL)
    {
        CU_FAIL("TH_ConstructDestroyObject failed");
    }
    else
    {
        IXML_Node *request;

        request = ixmlNode_getFirstChild((IXML_Node *)request_doc);

        status = mock_UMS_AsyncAction("DestroyObject", (IXML_Node *)request, &response, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
        }
        else
        {
            if (upnp_err != UPNP_SOAP_E_ACTION_SUCCESS)
            {
                CU_FAIL("Didn't get expected UPnP error");
            }
        }
    }

    ixmlDocument_free(request_doc);
}

/* Test we reject requests to browse an unknown container */
static void test_browsedc_unknown_cont(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("cont_id", /* Test suite */
                                       "browseUnknownCont", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);

    CU_ASSERT_EQUAL(test_pass, true);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_cont_id_tests[] =
{
    { "BrowseDC root container", test_browsedc_root },
    { "BrowseMD item", test_browsemd_item },
    { "DestroyObject", test_destroy_object },
    { "BrowseDC unknown container", test_browsedc_unknown_cont },
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo container_id =
{
    "Container Id tests",
    init_cont_id,
    term_cont_id,
    f_cont_id_tests
};

