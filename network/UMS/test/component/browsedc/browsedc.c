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
#include "ums_cds.h"

#include "CUnit.h"

#include "ums_c_test_callbacks.h"
#include "ums_c_mock.h"
#include "ums_test.h"
#include "action_utils.h"
#include "browse_utils.h"

#define RES(x) RESOURCE_ROOT "browsedc/" x

/* UPnP error codes */

#define UPNP_SOAP_E_ACTION_SUCCESS          0
#define UPNP_SOAP_E_INVALID_ARGS            402
#define UPNP_SOAP_E_ACTION_FAILED           501
#define UPNP_SOAP_E_ARG_VALUE_OOR           601
#define UPNP_SOAP_E_CDS_NO_SUCH_OBJECT      701
#define UPNP_SOAP_E_CDS_CANNOT_PROCESS      720

struct property
{
    const char *qname;
    const char *qattr;
};

/* Initialises the test suite */
static int init_browsedc(void)
{
    DBG_START_SUITE();

    return TH_init_browse_test(RES("browsedc_config.xml"), RES("browsedc_db.xml"));
}

/* Terminates the test suite */
static int term_browsedc(void)
{
    return TH_term_browse_test();
}

/* Checks filter is set as we expect */
static SYSTEM_STATUS validate_filter(bool *filter_props,
                                     uint32_t num_filter_props)
{
    uint32_t i;
    uint32_t ums_prop_id;
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_OK;

    /* list of filter properties we expect to see */
    const struct property exp_filter_props[] = {{"dc:title", ""},
                                                {"upnp:class", ""},
                                                {"res", ""},
                                                {"res", "size"},
                                                {"res", "protocolInfo"}};

    CU_ASSERT(num_filter_props != 0u);

    if (num_filter_props == 0u)
    {
        ret_status = UMS_CDS_CB_STATUS_FAILED;
    }

    /* First we need to check that only the filter bits we expect are set */
    for (i = 0; (i < ARRAY_SIZE(exp_filter_props)) && (ret_status == UMS_CDS_CB_STATUS_OK); i++)
    {
        ums_prop_id = TH_GetRegUmsPropIdByPropName(exp_filter_props[i].qname,
                                                   exp_filter_props[i].qattr);

        CU_ASSERT(ums_prop_id != UMS_CDS_UNDEFINED_PROP_ID);

        if (ums_prop_id != UMS_CDS_UNDEFINED_PROP_ID)
        {
            CU_ASSERT(filter_props[ums_prop_id] == true);
            filter_props[ums_prop_id] = false;
        }
        else
        {
            ret_status = UMS_CDS_CB_STATUS_FAILED;
        }
    }

    if (ret_status == UMS_CDS_CB_STATUS_OK)
    {
        /* we've checked and cleared all the properties we expect to be present
         * so check that all entries are now false. If not this means UMS has
         * added extra properties we do't expect. */
        for (i = 0u; i < num_filter_props; i++)
        {
            CU_ASSERT(filter_props[i] == false);

            if (filter_props[i] == true)
            {
                ret_status = UMS_CDS_CB_STATUS_FAILED;
                break;
            }
        }
    }

    if (ret_status == UMS_CDS_CB_STATUS_OK)
    {
        /* add back in all the expected properties */
        for (i = 0; i < ARRAY_SIZE(exp_filter_props); i++)
        {
            ums_prop_id = TH_GetRegUmsPropIdByPropName(exp_filter_props[i].qname,
                                                       exp_filter_props[i].qattr);
            filter_props[ums_prop_id] = true;
        }
    }

    return ret_status;
}


/* Custom filter processing for test_browsedc_custom_filter() */
static SYSTEM_STATUS update_cds_filter(bool is_item_type,
                                       uint32_t object_type,
                                       bool *filter_props,
                                       uint32_t num_filter_props)
{
    uint32_t ums_prop_id;
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_OK;

    ret_status = validate_filter(filter_props, num_filter_props);

    if (ret_status == UMS_CDS_CB_STATUS_OK)
    {
        /* now update the filter with an extra property */
        ums_prop_id = TH_GetRegUmsPropIdByPropName("upnp:programID","");
        filter_props[ums_prop_id] = true;

        /* add unexpected property, (last property is not registered for this
         * container. */
        filter_props[num_filter_props - 1u] = true;
    }

    return ret_status;
}

/* Custom filter processing for test_browsedc_custom_filter_clear_bit() */
static SYSTEM_STATUS update_cds_filter_clear_bit(bool is_item_type,
                                                 uint32_t object_type,
                                                 bool *filter_props,
                                                 uint32_t num_filter_props)
{
    uint32_t ums_prop_id;
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_OK;

    ret_status = validate_filter(filter_props, num_filter_props);

    if (ret_status == UMS_CDS_CB_STATUS_OK)
    {
        /* now clear bit that was set by UMS */
        ums_prop_id = TH_GetRegUmsPropIdByPropName("res","");
        filter_props[ums_prop_id] = false;
    }

    return ret_status;
}

/* Failed custom filter processing for test_browsedc_custom_filter_fail() */
static SYSTEM_STATUS update_cds_filter_fail(bool is_item_type,
                                            uint32_t object_type,
                                            bool *filter_props,
                                            uint32_t num_filter_props)
{
    return UMS_CDS_CB_STATUS_FAILED;
}

/* Test browsing root container */
static void test_browsedc_root(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseRoot", /* Test name */
                                       true,         /* BrowseDC */
                                       "0",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);

    CU_ASSERT_EQUAL(test_pass, true);
}

/* Basic browse test of a container and verify that browse start/end callbacks were
 * invoked. */
static void test_browsedc_container(void)
{
    bool test_pass;
    const struct th_browse_search_cb_status *browse_search_cb_status;

    TH_ClearBrowseSearchCbStatus();

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseCont", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);

    browse_search_cb_status = TH_GetBrowseSearchCbStatus();
    CU_ASSERT_EQUAL(browse_search_cb_status->start_browse_cb_called, true);
    CU_ASSERT_EQUAL(browse_search_cb_status->end_browse_cb_called, true);
}

/* Test browsing of non-existent container */
static void test_browsedc_non_exist_cont(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseNonExistCont", /* Test name */
                                       true,         /* BrowseDC */
                                       "99",         /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_CDS_NO_SUCH_OBJECT);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing with non zero StartingIndex */
static void test_browsedc_non_zero_start(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseNon0StIdx", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       2u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing with out of range StartingIndex */
static void test_browsedc_oor_start(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseOorStart", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       5u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing with negative StartingIndex */
static void test_browsedc_neg_start(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseNegStart", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       MINUS_ONE,    /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_INVALID_ARGS);
    CU_ASSERT_EQUAL(test_pass, true);
}


/* Test browsing with StartingIndex != 0 and RequestedCount < number of avilable
 * items. */
static void test_browsedc_reqcnt_1(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseReqCnt1", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       1u,           /* StartingIndex */
                                       2u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing with StartingIndex != 0 and RequestedCount > number of avilable
 * items. */
static void test_browsedc_reqcnt_2(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseReqCnt2", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       1u,           /* StartingIndex */
                                       10u,          /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing with negative RequestedCount */
static void test_browsedc_neg_reqcnt(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseNegReqCnt", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u       ,    /* StartingIndex */
                                       MINUS_ONE,    /* RequestedCount */
                                       UPNP_SOAP_E_INVALID_ARGS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing when database is not available */
static void test_browsedc_db_not_avail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(1u);

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseDbNotAvail", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing when sort order conversion fails */
static void test_browsedc_sort_order_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(2u);

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseSortOrder", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "+upnp:programID", /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing when getting of default object filter fails */
static void test_browsedc_get_def_filter_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(3u);

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseDbGetDefFilt", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing when getting object list fails */
static void test_browsedc_get_list_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(4u);

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseDbGetList", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       1u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing when getting object list fails */
static void test_browsedc_get_list_no_obj(void)
{
    bool test_pass;

    TH_Set_TestCase_id(9u);

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseDbGetListNo Obj", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       1u,           /* RequestedCount */
                                       UPNP_SOAP_E_CDS_CANNOT_PROCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing when getting object from a list fails */
static void test_browsedc_get_obj_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(5u);

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseDbGetObj", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing when getting the number of property instances fails */
static void test_browsedc_num_prop_inst_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(6u);

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseDbNumPropInst", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing when the reading of a property fails */
static void test_browsedc_read_prop_fail(void)
{
    bool test_pass;

    TH_Set_TestCase_id(7u);

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseDbReadProp", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_FAILED);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Test browsing when Filter is empty */
static void test_browsedc_empty_filter(void)
{
    bool test_pass;

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseDbEmptyFilter", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);
}

/* Tests that UMS correctly handles custom processing of the CDS filter */
static void test_browsedc_custom_filter(void)
{
    bool test_pass;
    const struct th_browse_search_cb_status *browse_search_cb_status;

    /* Custom filter processing is disabled by default in the mock so we need
     * to terminate and then initialise again with custom filter processing set. */
    TH_SetUpdateCdsFilterCb(update_cds_filter);

    if (TH_term_browse_test() == 1)
    {
        CU_FAIL("TH_term_browse_test failed");
    }
    else if (TH_init_browse_test(RES("browsedc_config.xml"),
                                 RES("browsedc_db.xml")) == 1)
    {
        CU_FAIL("TH_init_browse_test failed");
    }
    else
    {
        TH_ClearBrowseSearchCbStatus();

        test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                           "browseCustomFilter", /* Test name */
                                           true,         /* BrowseDC */
                                           "2",          /* ObjectID */
                                           "res@size",   /* Filter */
                                           "",           /* SortCriteria */
                                           0u,           /* StartingIndex */
                                           0u,           /* RequestedCount */
                                           UPNP_SOAP_E_ACTION_SUCCESS);
        CU_ASSERT_EQUAL(test_pass, true);

        browse_search_cb_status = TH_GetBrowseSearchCbStatus();
        CU_ASSERT_EQUAL(browse_search_cb_status->start_browse_cb_called, true);
        CU_ASSERT_EQUAL(browse_search_cb_status->end_browse_cb_called, true);

        /* Turn custom filter processing off ready for next test */
        if (TH_term_browse_test() == 1)
        {
            CU_FAIL("TH_term_browse_test failed");
        }
        else
        {
            TH_SetUpdateCdsFilterCb(NULL);

            if (TH_init_browse_test(RES("browsedc_config.xml"),
                                     RES("browsedc_db.xml")) == 1)
            {
                CU_FAIL("TH_init_browse_test failed");
            }
        }
    }
}

/* Tests that UMS correctly handles custom processing of the CDS filter and that
 * if client clears bit then this is ignored */
static void test_browsedc_custom_filter_clear_bit(void)
{
    bool test_pass;
    const struct th_browse_search_cb_status *browse_search_cb_status;

    /* Custom filter processing is disabled by default in the mock so we need
     * to terminate and then initialise again with custom filter processing set. */
    TH_SetUpdateCdsFilterCb(update_cds_filter_clear_bit);

    if (TH_term_browse_test() == 1)
    {
        CU_FAIL("TH_term_browse_test failed");
    }
    else if (TH_init_browse_test(RES("browsedc_config.xml"),
                                 RES("browsedc_db.xml")) == 1)
    {
        CU_FAIL("TH_init_browse_test failed");
    }
    else
    {
        TH_ClearBrowseSearchCbStatus();

        test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                           "browseCustomFilterClearBit", /* Test name */
                                           true,         /* BrowseDC */
                                           "2",          /* ObjectID */
                                           "res@size",   /* Filter */
                                           "",           /* SortCriteria */
                                           0u,           /* StartingIndex */
                                           0u,           /* RequestedCount */
                                           UPNP_SOAP_E_ACTION_SUCCESS);
        CU_ASSERT_EQUAL(test_pass, true);

        browse_search_cb_status = TH_GetBrowseSearchCbStatus();
        CU_ASSERT_EQUAL(browse_search_cb_status->start_browse_cb_called, true);
        CU_ASSERT_EQUAL(browse_search_cb_status->end_browse_cb_called, true);

        /* Turn custom filter processing off ready for next test */
        if (TH_term_browse_test() == 1)
        {
            CU_FAIL("TH_term_browse_test failed");
        }
        else
        {
            TH_SetUpdateCdsFilterCb(NULL);

            if (TH_init_browse_test(RES("browsedc_config.xml"),
                                     RES("browsedc_db.xml")) == 1)
            {
                CU_FAIL("TH_init_browse_test failed");
            }
        }
    }
}

/* Tests when custom processing of the CDS filter fails. Callback returns fail */
static void test_browsedc_custom_filter_fail(void)
{
    bool test_pass;
    const struct th_browse_search_cb_status *browse_search_cb_status;

    /* Custom filter processing is disabled by default in the mock so we need
     * to terminate and then initialise again with custom filter processing set. */
    TH_SetUpdateCdsFilterCb(update_cds_filter_fail);

    if (TH_term_browse_test() == 1)
    {
        CU_FAIL("TH_term_browse_test failed");
    }
    else if (TH_init_browse_test(RES("browsedc_config.xml"),
                                 RES("browsedc_db.xml")) == 1)
    {
        CU_FAIL("TH_init_browse_test failed");
    }
    else
    {
        TH_ClearBrowseSearchCbStatus();

        test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                           "browseCustomFilter", /* Test name */
                                           true,         /* BrowseDC */
                                           "2",          /* ObjectID */
                                           "*",          /* Filter */
                                           "",           /* SortCriteria */
                                           0u,           /* StartingIndex */
                                           0u,           /* RequestedCount */
                                           UPNP_SOAP_E_ACTION_FAILED);
        CU_ASSERT_EQUAL(test_pass, true);

        browse_search_cb_status = TH_GetBrowseSearchCbStatus();
        CU_ASSERT_EQUAL(browse_search_cb_status->start_browse_cb_called, true);
        CU_ASSERT_EQUAL(browse_search_cb_status->end_browse_cb_called, true);

        /* Turn custom filter processing off ready for next test */
        if (TH_term_browse_test() == 1)
        {
            CU_FAIL("TH_term_browse_test failed");
        }
        else
        {
            TH_SetUpdateCdsFilterCb(NULL);

            if (TH_init_browse_test(RES("browsedc_config.xml"),
                                     RES("browsedc_db.xml")) == 1)
            {
                CU_FAIL("TH_init_browse_test failed");
            }
        }
    }
}

/* Basic browse test of a container where client skips adding a property */
static void test_browsedc_skip_property(void)
{
    bool test_pass;
    const struct th_browse_search_cb_status *browse_search_cb_status;

    TH_ClearBrowseSearchCbStatus();

    TH_Set_TestCase_id(8u);

    test_pass = TH_execute_browse_test("browsedc", /* Test suite */
                                       "browseSkipProp", /* Test name */
                                       true,         /* BrowseDC */
                                       "2",          /* ObjectID */
                                       "*",          /* Filter */
                                       "",           /* SortCriteria */
                                       0u,           /* StartingIndex */
                                       0u,           /* RequestedCount */
                                       UPNP_SOAP_E_ACTION_SUCCESS);
    CU_ASSERT_EQUAL(test_pass, true);

    browse_search_cb_status = TH_GetBrowseSearchCbStatus();
    CU_ASSERT_EQUAL(browse_search_cb_status->start_browse_cb_called, true);
    CU_ASSERT_EQUAL(browse_search_cb_status->end_browse_cb_called, true);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_browsedc_tests[] =
{
    { "BrowseDC root container", test_browsedc_root },
    { "BrowseDC container", test_browsedc_container },
    { "BrowseDC non-existent container", test_browsedc_non_exist_cont },
    { "BrowseDC non-zero StartingIndex", test_browsedc_non_zero_start },
    { "BrowseDC out of range StartingIndex", test_browsedc_oor_start },
    { "BrowseDC negative StartingIndex", test_browsedc_neg_start },
    { "BrowseDC RequestedCount less than avail items", test_browsedc_reqcnt_1 },
    { "BrowseDC RequestedCount greater than avail items", test_browsedc_reqcnt_2 },
    { "BrowseDC negative RequestedCount", test_browsedc_neg_reqcnt },
    { "BrowseDC Db not available", test_browsedc_db_not_avail },
    { "BrowseDC sort order fail", test_browsedc_sort_order_fail },
    { "BrowseDC get default obj filter fail", test_browsedc_get_def_filter_fail },
    { "BrowseDC get list fail", test_browsedc_get_list_fail },
    { "BrowseDC get list no obj", test_browsedc_get_list_no_obj },
    { "BrowseDC get object fail", test_browsedc_get_obj_fail },
    { "BrowseDC get num prop instance fail", test_browsedc_num_prop_inst_fail },
    { "BrowseDC read property fail", test_browsedc_read_prop_fail },
    { "BrowseDC empty filter", test_browsedc_empty_filter },
    { "BrowseDC custom filter processing", test_browsedc_custom_filter },
    { "BrowseDC custom filter processing - clear bit", test_browsedc_custom_filter_clear_bit },
    { "BrowseDC custom filter processing failure", test_browsedc_custom_filter_fail },
    { "BrowseDC skip property", test_browsedc_skip_property },
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo browsedc =
{
    "BrowseDC tests",
    init_browsedc,
    term_browsedc,
    f_browsedc_tests
};

