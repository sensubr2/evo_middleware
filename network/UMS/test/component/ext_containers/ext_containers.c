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


/* Location of test files */
#define RES(x) RESOURCE_ROOT "ext_containers/" x

/* UPnP error codes */
#define UPNP_SOAP_E_ACTION_SUCCESS          0
#define UPNP_SOAP_E_ACTION_FAILED           501


/* Initialises the test suite */
static int init_ext_containers(void)
{
    DBG_START_SUITE();

    return TH_init_browse_test(RES("ext_containers_config.xml"),
                               RES("ext_containers_db.xml"));
}

/* Terminates the test suite */
static int term_ext_containers(void)
{
    return TH_term_browse_test();
}


/* In all of the the following tests, a registered container holds both
 * external containers and items. */


/* Test browsing returning everything by passing in 0 for RequestedCount */
static void test_browsedc_all_1(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseAll1", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\Albums", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing returning everything by passing in a RequestedCount greater than
 * the total number of containers/items available. */
static void test_browsedc_all_2(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseAll2", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\Albums", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       10u,          /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing a subset where the subset consists of external containers and
 * items */
static void test_browsedc_subset_1(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseSubset1", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\Albums", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       1u,           /* StartingIndex */
                                       2u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing a subset where the subset consists of items only */
static void test_browsedc_subset_2(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseSubset2", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\Albums", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       2u,           /* StartingIndex */
                                       2u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing a subset where the subset consists of external containers only */
static void test_browsedc_subset_3(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseSubset3", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\Albums", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       2u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing when the callback to get external container info fails */
static void test_browsedc_fail_1(void)
{
    bool test_pass;

    TH_Set_TestCase_id(1u);

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseFail1", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\Albums", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       2u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_FAILED);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing when the callback to get the number of instances of a property
 * for an external container fails */
static void test_browsedc_fail_2(void)
{
    bool test_pass;

    TH_Set_TestCase_id(2u);

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseFail2", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\Albums", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       2u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_FAILED);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing an external container returning everything */
static void test_browsedc_ext_cont(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseExtCont", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\Albums\\Bjork", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing an external container returning a subset consisting of items and
 * external containers */
static void test_browsedc_ext_cont_subset_1(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseExtContSubset1", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\Albums\\Bjork", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       1u,           /* StartingIndex */
                                       2u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing an external container returning a subset consisting of items only */
static void test_browsedc_ext_cont_subset_2(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseExtContSubset2", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\Albums\\Bjork", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       2u,           /* StartingIndex */
                                       2u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing an external container returning a subset consisting of external
 * containers only */
static void test_browsedc_ext_cont_subset_3(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseExtContSubset3", /* Test name */
                                       true,         /* BrowseDC */
                                       "\\Home Network\\Albums\\Bjork", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       2u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing the metadata of an external container */
static void test_browsemd_ext_cont(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseMDExtCont", /* Test name */
                                       false,         /* BrowseMD */
                                       "\\Home Network\\Albums\\Bjork", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       1u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing the metadata of an item within an external container */
static void test_browsemd_item_in_ext_cont(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("ext_containers", /* Test suite */
                                       "browseMDItemInExtCont", /* Test name */
                                       false,         /* BrowseMD */
                                       "\\Home Network\\Albums\\Bjork@AUDIO:45:54:67", /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       1u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_ext_containers_tests[] =
{
    { "BrowseDC reg container everything 1 ", test_browsedc_all_1 },
    { "BrowseDC reg container everything 2", test_browsedc_all_2 },
    { "BrowseDC reg container, subset items and containers", test_browsedc_subset_1 },
    { "BrowseDC reg container, subset items", test_browsedc_subset_2 },
    { "BrowseDC reg container, subset containers", test_browsedc_subset_3 },
    { "BrowseDC reg container, get ext container info fails", test_browsedc_fail_1 },
    { "BrowseDC reg container, get num prop instances fails", test_browsedc_fail_2 },
    { "BrowseDC ext container", test_browsedc_ext_cont },
    { "BrowseDC ext container, subset items and containers", test_browsedc_ext_cont_subset_1 },
    { "BrowseDC ext container, subset items", test_browsedc_ext_cont_subset_2 },
    { "BrowseDC ext container, subset containers", test_browsedc_ext_cont_subset_3 },
    { "BrowseMD ext container", test_browsemd_ext_cont },
    { "BrowseMD item in ext container", test_browsemd_item_in_ext_cont },
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo external_containers =
{
    "External container tests",
    init_ext_containers,
    term_ext_containers,
    f_ext_containers_tests
};

