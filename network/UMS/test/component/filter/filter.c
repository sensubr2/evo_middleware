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
#include "system_common.h"
#include "ums.h"

#include "CUnit.h"

#include "ums_c_test_callbacks.h"
#include "ums_c_mock.h"
#include "ums_test.h"
#include "browse_utils.h"

#define RES(x) RESOURCE_ROOT "filter/" x

/* UPnP error codes */

#define UPNP_SOAP_E_ACTION_SUCCESS          0
#define UPNP_SOAP_E_ACTION_FAILED           501
#define UPNP_SOAP_E_ARG_VALUE_OOR           601
#define UPNP_SOAP_E_CDS_INVALID_OBJECT      701


/* Initialises the test suite */
static int init_filter(void)
{
    DBG_START_SUITE();

    return TH_init_browse_test(RES("filter_config.xml"), RES("filter_db.xml"));
}

/* Terminates the test suite */
static int term_filter(void)
{
    return TH_term_browse_test();
}


/* Test browsing when Filter is empty. We should only return the required CDS
 * properties and not any client UMS properties. In our config res is a client
 * required property so we should not see this in the results. */
static void test_empty_filter(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("filter", /* Test suite */
                                       "browseEmptyFilter", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "",           /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing with a Filter of '*' i.e. all properties. */
static void test_all_props_filter(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("filter", /* Test suite */
                                       "browseAllPropsFilter", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* This tests browsing with a filter that has independent and dependent properties.
 * The test config has 2 independent and 2 dependent properties that are not required
 * properties. The filter only includes 1 of each so we should not see the others
 * in the response. */
static void test_props_filter(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("filter", /* Test suite */
                                       "browsePropsFilter", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "upnp:programID,res@nrAudioChannels", /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* This tests browsing with a filter that contains a property that is not supported.
 * This should be ignored. */
static void test_not_supported_prop_filter(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("filter", /* Test suite */
                                       "browseNotSupPropFilter", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "upnp:seriesID,upnp:programID,res@nrAudioChannels", /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* This tests browsing with a filter that contains a non-required dependent
 * property. Therefore its parent (genre) should be added and any required
 * children (id) should be added. Any non-required children should not be added
 * (type).
 * Also as this filter only contains a dependent property we would expect to see
 * any required independent properties (res) and their required children only
 * (protocolInfo). */
static void test_dep_prop_only_filter(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("filter", /* Test suite */
                                       "browseDepPropOnlyFilter", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "upnp:genre@extended",   /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* This tests that if the filter contains an independent property (upnp:genre)
 * but excludes a required child (id) then the required child gets added. */
static void test_req_dep_prop_exc_filter(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("filter", /* Test suite */
                                       "browseReqDepPropExcFilter", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "upnp:genre", /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* This tests that browsing with a filter that contains a didl-lite namespace is
 * accepted. */
static void test_didl_lite_ns_filter(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("filter", /* Test suite */
                                       "browseDidlLiteNSFilter", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "didl-lite:res", /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_filter_tests[] =
{
    { "Browse with empty filter", test_empty_filter },
    { "Browse with * filter", test_all_props_filter },
    { "Browse with indep, dep props", test_props_filter },
    { "Browse with not supported prop", test_not_supported_prop_filter },
    { "Browse with dep prop only", test_dep_prop_only_filter },
    { "Browse with req dep prop excluded", test_req_dep_prop_exc_filter },
    { "Browse with didl-lite ns prefix", test_didl_lite_ns_filter },

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo filter =
{
    "Filter tests",
    init_filter,
    term_filter,
    f_filter_tests
};


