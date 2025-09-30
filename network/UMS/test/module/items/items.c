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

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "system_common.h"

#include "CUnit.h"
#include "ums.h"
#include "ums_cds.h"
#include "ums_common.h"
#include "ums_common_priv.h"
#include "ustring.h"
#include "ums_dxml.h"
#include "ums_bit_array.h"
#include "cds_dispatcher.h"
#include "cds_items.h"
#include "ixml.h"
#include "ssm_upnp_mock.h"

#include "ums_test.h"
#include "profile_cfg.h"


#define UPNP_SOAP_E_OK 0

#define PREFIX_1 "PRF1"
#define PREFIX_2 "PRF2"
#define PREFIX_3 "PRF3"
#define PREFIX_4 "PRF4"
#define PREFIX_OVERLONG U("_PREFIX_")
#define PREFIX_NULL U("")

static int start_UMS_item(void)
{
    int retval = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        mock_ssm_upnp_init();

        if (UMS_Init(NULL) == UMS_STATUS_OK)
        {
            if (UMS_CDS_Init(NULL) == UMS_CDS_STATUS_OK)
            {
                /* just testing initialisation, so terminate the item initialisation before continuing */
                UMS_CDSS_ITEM_Term();
                retval = 0;
            }
            else
            {
                (void)UMS_Term();
            }
        }

        if (retval == 1)
        {
            mock_ssm_upnp_term();
        }
    }

    return retval;
}

static int stop_UMS_item(void)
{
    int retval = 0;

    /* testing shutdown, so initialise first */
    UMS_CDSS_ITEM_Init();

    if (UMS_CDS_Term() != UMS_CDS_STATUS_OK)
    {
        retval = 1;
    }
    if (UMS_Term() != UMS_STATUS_OK)
    {
        retval = 1;
    }

    mock_ssm_upnp_term();

    return retval;
}

static void test_item_add(void)
{
    uint32_t item_number;

    struct cdss_item item = {PREFIX_1, NULL, 0u, 1u};

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item,
                               &item_number)));

    UMS_CDSS_ITEM_Term();
}

static void test_add_many_items(void)
{
    struct cdss_item item_1 = {PREFIX_1, NULL, 0u, 1u};
    struct cdss_item item_2 = {PREFIX_2, NULL, 1u, 1u};
    struct cdss_item item_3 = {PREFIX_3, NULL, 0u, 2u};
    uint32_t item_n1, item_n2, item_n3;

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_1,
                               &item_n1)));
    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_2,
                               &item_n2)));
    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_3,
                               &item_n3)));
    CU_ASSERT_EQUAL(UMS_CDSS_ITEM_getNumItemTypes(), 3u);

    UMS_CDSS_ITEM_Term();
}

static void test_find_item_type(void)
{
    struct cdss_item item_1 = {PREFIX_1, NULL, 0u, 1u};
    struct cdss_item item_2 = {PREFIX_2, NULL, 1u, 1u};
    struct cdss_item item_3 = {PREFIX_3, NULL, 2u, 1u};
    uint32_t item_n1, item_n2, item_n3, item_test;

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_1,
                                                            &item_n1)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_2,
                                                            &item_n2)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_3,
                                                            &item_n3)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_ITEM_findItemType(U(PREFIX_2), &item_test)));

    CU_ASSERT(item_test == item_n2);

    UMS_CDSS_ITEM_Term();
}

static void test_get_item_details(void)
{
    struct cdss_item item_1 = {PREFIX_1, NULL, 0u, 1u};
    struct cdss_item item_2 = {PREFIX_2, (void*)0xFEEDABBA, 1u, 2u};
    struct cdss_item item_3 = {PREFIX_3, NULL, 2u, 3u};
    uint32_t item_n1, item_n2, item_n3;
    const struct cdss_item *item_details;

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_1,
                                                            &item_n1)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_2,
                                                            &item_n2)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_3,
                                                            &item_n3)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
            UMS_CDSS_ITEM_getDetails(item_n2, &item_details)));

    CU_ASSERT_STRING_EQUAL(item_details->prefix, item_2.prefix);
    CU_ASSERT_EQUAL(item_details->priv, item_2.priv);
    CU_ASSERT_EQUAL(item_details->pg_id, item_2.pg_id);
    CU_ASSERT_EQUAL(item_details->bound_cont_id, item_2.bound_cont_id);

    UMS_CDSS_ITEM_Term();
}

static void test_get_pg_id(void)
{
    struct cdss_item item_1 = {PREFIX_1, NULL, 0u, 1u};
    uint32_t item_n1;
    uint32_t pg_id;

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_1,
                                                            &item_n1)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_getPG(item_n1,
                                                      &pg_id)));

    CU_ASSERT(pg_id == 0u);

    UMS_CDSS_ITEM_Term();
}

static void test_get_cont_id(void)
{
    struct cdss_item item_1 = {PREFIX_1, NULL, 0u, 1u};
    uint32_t item_n1;
    uint32_t cont_id;

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_1,
                                                            &item_n1)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_getContainerId(item_n1,
                                                      &cont_id)));

    CU_ASSERT(cont_id == 1u);

    UMS_CDSS_ITEM_Term();
}

static void fail_add_item_prefix_twice(void)
{
    struct cdss_item item_1 = {PREFIX_1, NULL, 0u, 1u};
    struct cdss_item item_2 = {PREFIX_1, NULL, 1u, 1u};
    uint32_t item_n1, item_n2;

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_1,
                                                            &item_n1)));
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_2,
                                                            &item_n2)));
    UMS_CDSS_ITEM_Term();
}

static void fail_get_pg_id_invalid_itemtype(void)
{
    uint32_t pg_id;

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    /* item 1 is invalid */
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_ITEM_getPG(1u, &pg_id)));

    UMS_CDSS_ITEM_Term();
}

static void fail_get_cont_id_invalid_item(void)
{
    uint32_t cont_id;

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    /* item 1 is invalid */
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_ITEM_getContainerId(1u, &cont_id)));

    UMS_CDSS_ITEM_Term();
}

static void fail_get_details_invalid_item(void)
{
    const struct cdss_item *item;

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    /* item 1 is invalid */
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_ITEM_getDetails(1u, &item)));

    UMS_CDSS_ITEM_Term();
}

static void fail_find_item_type(void)
{
    struct cdss_item item_1 = {PREFIX_1, NULL, 0u, 1u};
    struct cdss_item item_2 = {PREFIX_2, NULL, 1u, 1u};
    struct cdss_item item_3 = {PREFIX_3, NULL, 2u, 1u};
    uint32_t item_n1, item_n2, item_n3, item_test;

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_1,
                                                            &item_n1)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_2,
                                                            &item_n2)));
    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item_3,
                                                            &item_n3)));

    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_ITEM_findItemType(U(PREFIX_4), &item_test)));

    UMS_CDSS_ITEM_Term();
}

static void fail_find_item_overlong_prefix(void)
{
    uint32_t item_number, item_test;

    struct cdss_item item = {PREFIX_1, NULL, 0u, 1u};

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item,
                                                            &item_number)));

    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_ITEM_findItemType(PREFIX_OVERLONG, &item_test)));

    UMS_CDSS_ITEM_Term();
}

static void fail_find_item_zerolen_prefix(void)
{
    uint32_t item_number, item_test;

    struct cdss_item item = {PREFIX_1, NULL, 0u, 1u};

    DBG_START_TEST();

    UMS_CDSS_ITEM_Init();

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_ITEM_addItemType(&item,
                                                            &item_number)));

    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
            UMS_CDSS_ITEM_findItemType(PREFIX_NULL, &item_test)));

    UMS_CDSS_ITEM_Term();
}

struct CU_TestInfo item_tests[] =
{
    { "Test item add",                          test_item_add },
    { "Test add many items",                    test_add_many_items },
    { "Test get Property Group",                test_get_pg_id},
    { "Test get Container Id",                  test_get_cont_id},
    { "Test find item type",                    test_find_item_type },
    { "Test get item details",                  test_get_item_details },
    { "Fail to add items prefix twice",         fail_add_item_prefix_twice },
    { "Fail get PG id on invalid item type",    fail_get_pg_id_invalid_itemtype},
    { "Fail get Container id on invalid item",  fail_get_cont_id_invalid_item },
    { "Fail get item details for invalid item", fail_get_details_invalid_item },
    { "Fail to find unregistered item type",    fail_find_item_type },
    { "Fail to find item over length prefix",   fail_find_item_overlong_prefix },
    { "Fail to find item zero length prefix",   fail_find_item_zerolen_prefix },
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo items =
{
    "Item type module",
    start_UMS_item,
    stop_UMS_item,
    item_tests
};

