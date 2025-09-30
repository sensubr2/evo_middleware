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

#define RES(x) RESOURCE_ROOT "multi_types/" x

/* UPnP error codes */

#define UPNP_SOAP_E_ACTION_SUCCESS          0
#define UPNP_SOAP_E_INVALID_ARGS            402
#define UPNP_SOAP_E_ACTION_FAILED           501
#define UPNP_SOAP_E_ARG_VALUE_OOR           601
#define UPNP_SOAP_E_CDS_NO_SUCH_OBJECT      701

struct property
{
    const char *qname;
    const char *qattr;
};

/* Initialises the test suite */
static int init_multi_types(void)
{
    DBG_START_SUITE();

    return TH_init_browse_test(RES("multi_types_config.xml"), RES("multi_types_db.xml"));
}

/* Terminates the test suite */
static int term_multi_types(void)
{
    return TH_term_browse_test();
}

/* Test browsing root container with * filter.
 *
 * The test configuration consists of a root container containing two containers
 * both defined with different types and also two objects of different types */
static void test_browsedc_root_no_filter(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseRootNoFilter", /* Test name */
                                       true,         /* BrowseDC */
                                       "0",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing root container with filter.
 *
 * The filter contains properties that are unique to each item/container type
 * and also properties that are common to each item/container type. This tests
 * that the filter is correctly processed depending on the properties that are
 * valid for each type. */
static void test_browsedc_root_with_filter(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseRootWithFilter", /* Test name */
                                       true,         /* BrowseDC */
                                       "0",          /* ObjectID */
                                       "upnp:storageMedium,dc:creator,dc:description,"
                                       "upnp:album,res@size,res@bitrate",
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* This tests browsing with a start index and count that straddles the list of
 * containers and items. */
static void test_browsedc_root_with_offset(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseRootOffset", /* Test name */
                                       true,         /* BrowseDC */
                                       "0",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       1u,           /* StartingIndex */
                                       2u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* This tests browsing with a start index and count that skips the list of
 * containers */
static void test_browsedc_root_with_offset2(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseRootOffset2", /* Test name */
                                       true,         /* BrowseDC */
                                       "0",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       3u,           /* StartingIndex */
                                       5u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* This tests browsing with a start index and count that only returns containers
 * and not any items */
static void test_browsedc_root_with_cont_subset(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseRootContSubset", /* Test name */
                                       true,         /* BrowseDC */
                                       "0",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       1u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Tests that BrowseMD of a container returns all the properties configured for
 * the container type. */
static void test_browsemd_tuner(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseMDTuner", /* Test name */
                                       false,         /* BrowseMD */
                                       "1",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Tests that BrowseMD of an item returns all the properties configured for the
 * item type. Also tests that the parsing of the CDS object ID format. */
static void test_browsemd_pvr_item(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseMDPVRItem", /* Test name */
                                       false,         /* BrowseMD */
                                       "3@VIDEO:45:213:356", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Tests BrowseMD where CDS Object ID contains an invalid container. */
static void test_browsemd_inv_cont(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseMDInvCont", /* Test name */
                                       false,         /* BrowseMD */
                                       "5@VIDEO:45:213:356", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Tests BrowseMD where CDS Object ID contains a prefix that is not valid for the
 * item. */
static void test_browsemd_inv_prefix_1(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseMDInvPrefix1", /* Test name */
                                       false,         /* BrowseMD */
                                       "3@AUDIO:45:213:356", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Tests BrowseMD where CDS Object ID contains an invalid prefix. */
static void test_browsemd_inv_prefix_2(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseMDInvPrefix2", /* Test name */
                                       false,         /* BrowseMD */
                                       "3@PHOTO:45:213:356", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Tests BrowseMD where CDS Object ID contains a prefix that is too long. */
static void test_browsemd_inv_prefix_3(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseMDInvPrefix2", /* Test name */
                                       false,         /* BrowseMD */
                                       "3@ABCDEFGHIJ:45:213:356", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Tests BrowseMD where the CDS Object ID has an invalid format. */
static void test_browsemd_inv_obj_id(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("multi_types", /* Test suite */
                                       "browseMDInvPrefix2", /* Test name */
                                       false,         /* BrowseMD */
                                       "3:VIDEO@45:213:356", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test that searching on a non-leaf container fails. */
static void test_search_non_leaf_cont(void)
{
    IXML_Document *request_doc;
    IXML_Document *response = NULL;
    int32_t upnp_err;
    SYSTEM_STATUS status;

    request_doc = TH_ConstructSearch("0",
                                     "dc:title contains \"XYZ\"",
                                     "*",
                                     "",
                                     0u,
                                     2u);

    if (request_doc == NULL)
    {
        CU_FAIL("TH_ConstructSearch failed");
    }
    else
    {
        IXML_Node *request;

        request = ixmlNode_getFirstChild((IXML_Node *)request_doc);

        status = mock_UMS_AsyncAction("Search", (IXML_Node *)request, &response, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
        }
        else
        {
            CU_ASSERT_EQUAL(upnp_err, UPNP_SOAP_E_ACTION_FAILED);
        }

        ixmlDocument_free(response);
        ixmlDocument_free(request_doc);
    }
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_multi_types_tests[] =
{
    { "BrowseDC root container no filter", test_browsedc_root_no_filter },
    { "BrowseDC root container with filter", test_browsedc_root_with_filter },
    { "BrowseDC root container with offset", test_browsedc_root_with_offset },
    { "BrowseDC root container with offset 2", test_browsedc_root_with_offset2 },
    { "BrowseDC root container with subset cont", test_browsedc_root_with_cont_subset },
    { "BrowseMD tuner container", test_browsemd_tuner },
    { "BrowseMD PVR item", test_browsemd_pvr_item },
    { "BrowseMD PVR invalid container", test_browsemd_inv_cont },
    { "BrowseMD PVR invalid prefix 1", test_browsemd_inv_prefix_1 },
    { "BrowseMD PVR invalid prefix 2", test_browsemd_inv_prefix_2 },
    { "BrowseMD PVR invalid prefix 3", test_browsemd_inv_prefix_3 },
    { "BrowseMD PVR invalid CDS Obj Id", test_browsemd_inv_obj_id },
    { "Search non-leaf container", test_search_non_leaf_cont },
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo multi_types =
{
    "Multi type tests",
    init_multi_types,
    term_multi_types,
    f_multi_types_tests
};

