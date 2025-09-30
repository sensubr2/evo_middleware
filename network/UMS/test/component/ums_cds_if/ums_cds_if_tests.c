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

#include "CUnit.h"


#include "ums_test.h"
#include "profile_cfg.h"

#include "ums.h"
#include "ums_cds.h"

#include "ssm_upnp_mock.h"


/* This test suite tests the UMS CDS interface. This interface is mainly a
 * wrapper around the internal CDS interface and so this suite focuses on testing
 * the wrapper i.e. checking for invalid parameters, various return statuses etc.
 * rather than on functional CDS tests which will be performed by other module/
 * component tests.
 */


/* Initialise test suite */
static int init_test(void)
{
    int rc = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        mock_ssm_upnp_init();

        if(SYSTEM_STATUS_IS_OK(UMS_Init(NULL)))
        {
            if(SYSTEM_STATUS_IS_OK(UMS_CDS_Init(NULL)))
            {
                rc = 0;
            }
            else
            {
                (void)UMS_Term();
            }
        }

        if (rc == 1)
        {
            mock_ssm_upnp_term();
        }
    }

    return rc;
}

/* Terminate test suite */
static int term_test(void)
{
    int rc = 0;

    if(!SYSTEM_STATUS_IS_OK(UMS_CDS_Term()))
    {
        rc = 1;
    }

    if(!SYSTEM_STATUS_IS_OK(UMS_Term()))
    {
        rc = 1;
    }

    mock_ssm_upnp_term();

    return rc;
}

/* Clean up a test. There are no APIs to deregister containers etc. so between
 * tests we need to term/init to free resources. */
static void cleanup(void)
{
    SYSTEM_STATUS st;

    st = UMS_CDS_Term();
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    st = UMS_Term();
    CU_ASSERT_EQUAL(st, UMS_STATUS_OK);
    mock_ssm_upnp_term();
    mock_ssm_upnp_init();
    st = UMS_Init(NULL);
    CU_ASSERT_EQUAL(st, UMS_STATUS_OK);
    st = UMS_CDS_Init(NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
}

/******************************************************************
 * Dummy callback functions used when registering containers etc. *
 ******************************************************************/

static SYSTEM_STATUS dummySortCriteriaToSortOrder(const struct UMS_CDS_SortCriteria *sort_criteria,
                                                  void *priv,
                                                  UMS_CDS_FILTER_HANDLE object_filter,
                                                  UMS_CDS_SORT_ORDER *sort_order)
{
    UNUSED(sort_criteria);
    UNUSED(priv);
    UNUSED(sort_order);

    return UMS_CDS_CB_STATUS_FAILED;
}

static SYSTEM_STATUS dummyGetDefaultObjectFilter(void *priv,
                                                 UMS_CDS_FILTER_HANDLE *object_filter)
{
    UNUSED(priv);
    UNUSED(object_filter);

    return UMS_CDS_CB_STATUS_FAILED;
}

static SYSTEM_STATUS dummyCdsGetObjectFilter(
                                const UMS_String search_criteria,
                                void *priv,
                                UMS_CDS_FILTER_HANDLE *object_filter)
{
    UNUSED(search_criteria);
    UNUSED(priv);
    UNUSED(object_filter);

    return UMS_CDS_CB_STATUS_FAILED;
}

static SYSTEM_STATUS dummyGetList(const struct UMS_CDS_GetListParams *params,
                                  uint32_t *total_num_items,
                                  uint32_t *actual_num_items,
                                  UMS_CDS_LIST_HANDLE *list)
{
    UNUSED(total_num_items);
    UNUSED(actual_num_items);
    UNUSED(list);

    return UMS_CDS_CB_STATUS_FAILED;
}

static SYSTEM_STATUS dummyGetNumListObj(UMS_CDS_LIST_HANDLE list_handle,
                                        void *priv,
                                        uint32_t *num_obj)
{
    UNUSED(priv);
    UNUSED(num_obj);

    return UMS_CDS_CB_STATUS_FAILED;
}

static SYSTEM_STATUS dummyGetListObject(UMS_CDS_LIST_HANDLE list_handle,
                                        uint32_t object_index,
                                        void *priv,
                                        UMS_CDS_OBJECT_HANDLE *object,
                                        uint32_t *object_type)
{
    UNUSED(priv);
    UNUSED(object);
    UNUSED(object_type);

    return UMS_CDS_CB_STATUS_FAILED;
}

static SYSTEM_STATUS dummyGetNumObjProps(UMS_CDS_OBJECT_HANDLE object,
                                         void *priv,
                                         uint32_t *num_props)
{
    UNUSED(priv);
    UNUSED(num_props);

    return UMS_CDS_CB_STATUS_FAILED;
}

static SYSTEM_STATUS dummyGetObjProp(UMS_CDS_OBJECT_HANDLE object,
                                     uint32_t prop_index,
                                     void *priv,
                                     uint32_t *ums_prop_id)
{
    UNUSED(priv);
    UNUSED(ums_prop_id);

    return UMS_CDS_CB_STATUS_FAILED;
}

static SYSTEM_STATUS dummyGetLocatedObject(uint32_t item_type,
                                           const UMS_String locator,
                                           void *priv,
                                           UMS_CDS_OBJECT_HANDLE *object)
{
    UNUSED(priv);
    UNUSED(object);

    return UMS_CDS_CB_STATUS_FAILED;
}

static SYSTEM_STATUS dummyGetItemRefId(UMS_CDS_OBJECT_HANDLE object,
                                       void *priv,
                                       uint32_t buffer_length,
                                       uint8_t *refCdsId_buffer)
{
    UNUSED(priv);
    UNUSED(refCdsId_buffer);

    return UMS_CDS_CB_STATUS_FAILED;
}

static SYSTEM_STATUS dummyGetItemLocator(UMS_CDS_OBJECT_HANDLE object,
                                         void *priv,
                                         uint32_t buffer_length,
                                         uint8_t *locator_buffer)
{
    UNUSED(priv);
    UNUSED(locator_buffer);

    return UMS_CDS_CB_STATUS_FAILED;
}

static SYSTEM_STATUS dummyReadPropVal(void *client_prop_id,
                                      uint32_t instance,
                                      UMS_CDS_OBJECT_HANDLE object,
                                      void *priv,
                                      uint8_t *prop_value_buffer,
                                      uint32_t buffer_length)
{
    UNUSED(client_prop_id);
    UNUSED(priv);
    UNUSED(prop_value_buffer);

    return UMS_CDS_CB_STATUS_FAILED;
}

/* Test initialisation and termination */
static void test_init_term(void)
{
    SYSTEM_STATUS st;

    DBG_START_TEST();

    /* already init at start of this test so another init should pass */
    st = UMS_CDS_Init(NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    st = UMS_CDS_Term();
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    st = UMS_CDS_Term();
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    /* init again ready for next test */
    st = UMS_Term();
    CU_ASSERT_EQUAL(st, UMS_STATUS_OK);
    mock_ssm_upnp_term();
    mock_ssm_upnp_init();
    st = UMS_Init(NULL);
    CU_ASSERT_EQUAL(st, UMS_STATUS_OK);
    st = UMS_CDS_Init(NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
}

/* Test registering CDS properties */
static void test_reg_cds_prop(void)
{
    SYSTEM_STATUS st;
    uint32_t ums_prop_id;
    uint32_t ums_prop_id_2;

    DBG_START_TEST();

    /* test invalid parameters */
    cleanup();
    st = UMS_CDS_RegisterCDSProp(NULL, NULL, false, false, false, NULL, &ums_prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_RegisterCDSProp(U("dc:title"), NULL, false, false, false, NULL, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* first reg prop must be dc:title */
    st = UMS_CDS_RegisterCDSProp(U("upnp:class"), NULL, false, false, false, NULL, &ums_prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_NOT_REQ_PROP);

    st = UMS_CDS_RegisterCDSProp(U("dc:title"), NULL, false, false, false, NULL, &ums_prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(ums_prop_id, UMS_CDS_UNDEFINED_PROP_ID);

    /* second reg prop must be upnp:class */
    st = UMS_CDS_RegisterCDSProp(U("dc:creator"), NULL, false, false, false, NULL, &ums_prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_NOT_REQ_PROP);

    st = UMS_CDS_RegisterCDSProp(U("upnp:class"), NULL, false, false, false, NULL, &ums_prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(ums_prop_id, UMS_CDS_UNDEFINED_PROP_ID);

    /* registering a property again should give the same ums prop id */
    st = UMS_CDS_RegisterCDSProp(U("upnp:class"), NULL, false, false, false, NULL, &ums_prop_id_2);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_EQUAL(ums_prop_id, ums_prop_id_2);

}

/* Test registering container type */
static void test_reg_cont_type(void)
{
    SYSTEM_STATUS st;
    uint32_t cont_type;
    struct UMS_CDS_ContainerCbs cbs = {0};

    DBG_START_TEST();

    st = UMS_CDS_RegisterContainerType(NULL, &cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_RegisterContainerType(&cbs, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* Some of the callbacks are manadatory so go through all possible combinations */
    cbs.sort_criteria_to_sort_order_cb = NULL;
    cbs.get_default_obj_filter_cb = dummyGetDefaultObjectFilter;
    cbs.get_obj_filter_cb = dummyCdsGetObjectFilter;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    cbs.sort_criteria_to_sort_order_cb = dummySortCriteriaToSortOrder;
    cbs.get_default_obj_filter_cb = NULL;
    cbs.get_obj_filter_cb = dummyCdsGetObjectFilter;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    cbs.sort_criteria_to_sort_order_cb = dummySortCriteriaToSortOrder;
    cbs.get_default_obj_filter_cb = dummyGetDefaultObjectFilter;
    cbs.get_obj_filter_cb = NULL;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    cbs.sort_criteria_to_sort_order_cb = dummySortCriteriaToSortOrder;
    cbs.get_default_obj_filter_cb = dummyGetDefaultObjectFilter;
    cbs.get_obj_filter_cb = dummyCdsGetObjectFilter;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(cont_type, UMS_CDS_INVALID_CONT_TYPE);

    cbs.get_list_cb = dummyGetList;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    cbs.get_num_list_obj_cb = NULL;
    cbs.get_list_object_cb = dummyGetListObject;
    cbs.get_num_obj_props_cb = dummyGetNumObjProps;
    cbs.get_obj_prop_cb = dummyGetObjProp;
    cbs.get_located_object_cb = dummyGetLocatedObject;
    cbs.get_item_ref_id = dummyGetItemRefId;
    cbs.get_item_locator_cb = dummyGetItemLocator;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    cbs.get_num_list_obj_cb = dummyGetNumListObj;
    cbs.get_list_object_cb = NULL;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    cbs.get_list_object_cb = dummyGetListObject;
    cbs.get_num_obj_props_cb = NULL;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    cbs.get_num_obj_props_cb = dummyGetNumObjProps;
    cbs.get_obj_prop_cb = NULL;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    cbs.get_obj_prop_cb = dummyGetObjProp;
    cbs.get_located_object_cb = NULL;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    cbs.get_located_object_cb = dummyGetLocatedObject;
    cbs.get_item_ref_id = NULL;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    cbs.get_item_ref_id = dummyGetItemRefId;
    cbs.get_item_locator_cb = NULL;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    cbs.get_item_locator_cb = dummyGetItemLocator;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(cont_type, UMS_CDS_INVALID_CONT_TYPE);

    cleanup();
}

/* Test registering container properties */
static void test_reg_cont_prop(void)
{
    SYSTEM_STATUS st;
    uint32_t ums_prop_id[3];
    uint32_t prop_id;
    uint32_t cont_type;
    struct UMS_CDS_PropertyCbs prop_cbs = {0};
    struct UMS_CDS_ContainerCbs cont_cbs = {0};
    void *client_prop_id_0 = (void *)0xABCD;
    void *client_prop_id_1 = (void *)0x1234;
    void *client_prop_id_2 = (void *)0x4567;
    void *client_prop_id;
    DBG_START_TEST();

    /* first register some properties */
    st = UMS_CDS_RegisterCDSProp(U("dc:title"), NULL, false, true, true, NULL,
                                 &ums_prop_id[0]);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    st = UMS_CDS_RegisterCDSProp(U("upnp:class"), NULL, false, true, true, NULL,
                                 &ums_prop_id[1]);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    st = UMS_CDS_RegisterCDSProp(U("upnp:artist"), NULL, false, true, true, NULL,
                                 &ums_prop_id[2]);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    /* create a container type */
    cont_cbs.sort_criteria_to_sort_order_cb = dummySortCriteriaToSortOrder;
    cont_cbs.get_default_obj_filter_cb = dummyGetDefaultObjectFilter;
    cont_cbs.get_obj_filter_cb = dummyCdsGetObjectFilter;

    st = UMS_CDS_RegisterContainerType(&cont_cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(cont_type, UMS_CDS_INVALID_CONT_TYPE);

    /* invalid container type */
    st = UMS_CDS_RegisterContainerProp(UMS_CDS_INVALID_CONT_TYPE,
                                       ums_prop_id[0],
                                       true,
                                       client_prop_id_0,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* invalid UMS prop id */
    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       9999u,
                                       true,
                                       client_prop_id_0,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* null callbacks */
    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       ums_prop_id[0],
                                       true,
                                       client_prop_id_0,
                                       NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* null client prop id */
    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       ums_prop_id[0],
                                       true,
                                       NULL,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* null read property callback */
    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       ums_prop_id[0],
                                       true,
                                       client_prop_id_0,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* registering of dc:title and upnp:class */
    prop_cbs.read_prop_cb = dummyReadPropVal;

    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       ums_prop_id[1],
                                       true,
                                       client_prop_id_1,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_NOT_REQ_PROP);

    /* dc:title is a required prop - pass in false */
    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       ums_prop_id[0],
                                       false,
                                       client_prop_id_0,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_NOT_REQ_PROP);

    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       ums_prop_id[0],
                                       true,
                                       client_prop_id_0,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       ums_prop_id[2],
                                       true,
                                       client_prop_id_2,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_NOT_REQ_PROP);

    /* upnp:class is a required prop - pass in false */
    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       ums_prop_id[1],
                                       false,
                                       client_prop_id_1,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_NOT_REQ_PROP);

    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       ums_prop_id[1],
                                       true,
                                       client_prop_id_1,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       ums_prop_id[2],
                                       true,
                                       client_prop_id_2,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    /* try registering property again */
    st = UMS_CDS_RegisterContainerProp(cont_type,
                                       ums_prop_id[2],
                                       true,
                                       client_prop_id_2,
                                       &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_PROP_EXISTS);

    /* test converting from client property id to ums property id */
    st = UMS_CDS_ContPropToUmsProp(cont_type, client_prop_id_1, &prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_EQUAL(prop_id, ums_prop_id[1]);

    /* test invalid container type and NULL ums property id */
    st = UMS_CDS_ContPropToUmsProp(999u, client_prop_id_2, &prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);
    st = UMS_CDS_ContPropToUmsProp(cont_type, client_prop_id_2, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* test converting from ums property id to client property id */
    st = UMS_CDS_UmsPropToContProp(cont_type, ums_prop_id[2], &client_prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_EQUAL(client_prop_id, client_prop_id_2);

    /* test invalid container type and NULL client property id */
    st = UMS_CDS_UmsPropToContProp(999u, ums_prop_id[1], &client_prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);
    st = UMS_CDS_UmsPropToContProp(cont_type, ums_prop_id[1], NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    cleanup();
}

/* Test registering item type */
static void test_reg_item_type(void)
{
    SYSTEM_STATUS st;
    uint32_t item_type;
    struct UMS_CDS_ItemCbs item_cbs = {0};

    DBG_START_TEST();

    /* NULL prefix */
    st = UMS_CDS_RegisterItemType(NULL, &item_cbs, &item_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* NULL callbacks */
    st = UMS_CDS_RegisterItemType(U("BOOK"), NULL, &item_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* NULL item type */
    st = UMS_CDS_RegisterItemType(U("BOOK"), &item_cbs, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* prefix too long */
    st = UMS_CDS_RegisterItemType(U("ABCDEFGH"), &item_cbs, &item_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* success */
    st = UMS_CDS_RegisterItemType(U("BOOK"), &item_cbs, &item_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(item_type, UMS_CDS_INVALID_ITEM_TYPE);

    /* item type with duplicate prefix */
    st = UMS_CDS_RegisterItemType(U("BOOK"), &item_cbs, &item_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);

    cleanup();
}

/* Test registering item property */
static void test_reg_item_prop(void)
{
    SYSTEM_STATUS st;
    uint32_t ums_prop_id[3];
    uint32_t prop_id;
    uint32_t item_type;
    struct UMS_CDS_ItemCbs item_cbs = {0};
    struct UMS_CDS_PropertyCbs prop_cbs = {0};
    void *client_prop_id_0 = (void *)0xBAAD;
    void *client_prop_id_1 = (void *)0x4567;
    void *client_prop_id_2 = (void *)0x1234;
    void *client_prop_id;

    DBG_START_TEST();

    /* first register some properties */
    st = UMS_CDS_RegisterCDSProp(U("dc:title"), NULL, false, true, true, NULL,
                                 &ums_prop_id[0]);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    st = UMS_CDS_RegisterCDSProp(U("upnp:class"), NULL, false, true, true, NULL,
                                 &ums_prop_id[1]);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    st = UMS_CDS_RegisterCDSProp(U("upnp:artist"), NULL, false, true, true, NULL,
                                 &ums_prop_id[2]);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    /* create item type */
    st = UMS_CDS_RegisterItemType(U("BOOK"), &item_cbs, &item_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(item_type, UMS_CDS_INVALID_ITEM_TYPE);

    /* invalid item type */
    st = UMS_CDS_RegisterItemProp(UMS_CDS_INVALID_ITEM_TYPE,
                                  ums_prop_id[0],
                                  true,
                                  client_prop_id_1,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* invalid UMS prop id */
    st = UMS_CDS_RegisterItemProp(item_type,
                                  9999u,
                                  true,
                                  client_prop_id_1,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* null callbacks */
    st = UMS_CDS_RegisterItemProp(item_type,
                                  ums_prop_id[0],
                                  true,
                                  client_prop_id_0,
                                  NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* null client prop id */
    st = UMS_CDS_RegisterItemProp(item_type,
                                  ums_prop_id[0],
                                  true,
                                  NULL,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* null read property callback */
    st = UMS_CDS_RegisterItemProp(item_type,
                                  ums_prop_id[0],
                                  true,
                                  client_prop_id_0,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* registering of dc:title and upnp:class */
    prop_cbs.read_prop_cb = dummyReadPropVal;

    st = UMS_CDS_RegisterItemProp(item_type,
                                  ums_prop_id[1],
                                  true,
                                  client_prop_id_1,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_NOT_REQ_PROP);

    /* dc:title is a required prop - pass in false */
    st = UMS_CDS_RegisterItemProp(item_type,
                                  ums_prop_id[0],
                                  false,
                                  client_prop_id_0,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_NOT_REQ_PROP);

    st = UMS_CDS_RegisterItemProp(item_type,
                                  ums_prop_id[0],
                                  true,
                                  client_prop_id_0,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    st = UMS_CDS_RegisterItemProp(item_type,
                                  ums_prop_id[2],
                                  true,
                                  client_prop_id_2,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_NOT_REQ_PROP);

    /* upnp:class is a required prop - pass in false */
    st = UMS_CDS_RegisterItemProp(item_type,
                                  ums_prop_id[1],
                                  false,
                                  client_prop_id_1,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_NOT_REQ_PROP);

    st = UMS_CDS_RegisterItemProp(item_type,
                                  ums_prop_id[1],
                                  true,
                                  client_prop_id_1,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    st = UMS_CDS_RegisterItemProp(item_type,
                                  ums_prop_id[2],
                                  true,
                                  client_prop_id_2,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    /* try registering property again */
    st = UMS_CDS_RegisterItemProp(item_type,
                                  ums_prop_id[2],
                                  true,
                                  client_prop_id_2,
                                  &prop_cbs);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_PROP_EXISTS);

    /* test converting from client property id to ums property id */
    st = UMS_CDS_ItemPropToUmsProp(item_type, client_prop_id_2, &prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_EQUAL(prop_id, ums_prop_id[2]);

    /* test invalid container type and NULL ums property id */
    st = UMS_CDS_ItemPropToUmsProp(999u, client_prop_id_2, &prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);
    st = UMS_CDS_ItemPropToUmsProp(item_type, client_prop_id_2, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* test converting from ums property id to client property id */
    st = UMS_CDS_UmsPropToItemProp(item_type, ums_prop_id[1], &client_prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_EQUAL(client_prop_id, client_prop_id_1);

    /* test invalid container type and NULL client property id */
    st = UMS_CDS_UmsPropToItemProp(999u, ums_prop_id[1], &client_prop_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);
    st = UMS_CDS_UmsPropToItemProp(item_type, ums_prop_id[1], NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    cleanup();
}

static void test_reg_cont(void)
{
    SYSTEM_STATUS st;
    uint32_t alloc_cont_id;
    uint32_t root_cont_id;
    uint32_t cont_id_1;
    uint32_t cont_id_2;
    uint32_t cont_type;
    uint32_t item_type;
    struct UMS_CDS_Container cont;
    struct UMS_CDS_ContainerCbs cbs = {0};
    struct UMS_CDS_ItemCbs item_cbs = {0};

    DBG_START_TEST();

    /* create container type */
    cbs.sort_criteria_to_sort_order_cb = dummySortCriteriaToSortOrder;
    cbs.get_default_obj_filter_cb = dummyGetDefaultObjectFilter;
    cbs.get_obj_filter_cb = dummyCdsGetObjectFilter;

    /* create item_type */
    st = UMS_CDS_RegisterItemType(U("BOOK"), &item_cbs, &item_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(item_type, UMS_CDS_INVALID_ITEM_TYPE);

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(cont_type, UMS_CDS_INVALID_CONT_TYPE);

    /* NULL container structure */
    st = UMS_CDS_RegisterContainer(NULL, UMS_CDS_INVALID_CONTAINER_ID, &alloc_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* NULL allocated container id */
    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_INVALID_CONTAINER_ID, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* invalid container_type */
    cont.container_type = UMS_CDS_INVALID_CONT_TYPE;

    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_INVALID_CONTAINER_ID, &alloc_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* invalid bound_item_type */
    cont.container_type = cont_type;
    cont.bound_item_type = 9999u;

    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_INVALID_CONTAINER_ID, &alloc_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* try creating non root container first */
    cont.bound_item_type = UMS_CDS_INVALID_ITEM_TYPE;

    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_INVALID_CONTAINER_ID, &alloc_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);

    /* try creating root container with invalid parent */
    cont.parent_cont_id = 1u;
    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_ROOT_CONTAINER_ID, &alloc_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);

    /* successfully create root container */
    cont.cont_id_str = NULL;
    cont.parent_cont_id = UMS_CDS_INVALID_CONTAINER_ID;
    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_ROOT_CONTAINER_ID, &root_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(alloc_cont_id, UMS_CDS_INVALID_CONTAINER_ID);

    /* try registering root container again */
    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_ROOT_CONTAINER_ID, &alloc_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);

    /* try creating a container with invalid parent */
    cont.parent_cont_id = 9999u;
    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_INVALID_CONTAINER_ID, &cont_id_1);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);

    /* successfully create container with root as parent */
    cont.parent_cont_id = root_cont_id;
    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_INVALID_CONTAINER_ID, &cont_id_1);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    /* try creating another container with exactly the same container id. we should
     * be allocated a different one. */
    st = UMS_CDS_RegisterContainer(&cont, cont_id_1, &cont_id_2);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(cont_id_1, cont_id_2);

    /* try creating a container where we specify the container id */
    st = UMS_CDS_RegisterContainer(&cont, 100u, &alloc_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_EQUAL(alloc_cont_id, 100u);

    /* try creating a bound container */
    cont.bound_item_type = item_type;
    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_INVALID_CONTAINER_ID, &alloc_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    /* try creating another bound container bound to the same item type */
    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_INVALID_CONTAINER_ID, &alloc_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);

    cleanup();
}


static void test_unreg_cont(void)
{
    SYSTEM_STATUS st;
    uint32_t root_cont_id;
    uint32_t cont_id_1;
    uint32_t cont_type;
    struct UMS_CDS_Container cont = {0};
    struct UMS_CDS_ContainerCbs cbs = {0};

    DBG_START_TEST();

    /* try non existent container */
    st = UMS_CDS_UnregisterContainer(1u);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);

    /* create container type */
    cbs.sort_criteria_to_sort_order_cb = dummySortCriteriaToSortOrder;
    cbs.get_default_obj_filter_cb = dummyGetDefaultObjectFilter;
    cbs.get_obj_filter_cb = dummyCdsGetObjectFilter;

    st = UMS_CDS_RegisterContainerType(&cbs,&cont_type);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(cont_type, UMS_CDS_INVALID_CONT_TYPE);

    /* create root container */
    cont.cont_id_str = NULL;
    cont.parent_cont_id = UMS_CDS_INVALID_CONTAINER_ID;
    cont.container_type = cont_type;
    cont.bound_item_type = UMS_CDS_INVALID_ITEM_TYPE;
    cont.priv = "XYZ";

    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_ROOT_CONTAINER_ID, &root_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    CU_ASSERT_NOT_EQUAL(root_cont_id, UMS_CDS_INVALID_CONTAINER_ID);

    /* create child container */
    cont.parent_cont_id = root_cont_id;
    st = UMS_CDS_RegisterContainer(&cont, UMS_CDS_INVALID_CONTAINER_ID, &cont_id_1);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    /* try removing root container */
    st = UMS_CDS_UnregisterContainer(root_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);

    /* remove child and then root*/
    st = UMS_CDS_UnregisterContainer(cont_id_1);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);
    st = UMS_CDS_UnregisterContainer(root_cont_id);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    cleanup();
}


/* Test registering features */
static void test_reg_feature(void)
{
    SYSTEM_STATUS st;

    DBG_START_TEST();

    /* test invalid parameters */
    st = UMS_CDS_RegisterFeature(NULL, U("1"), 1u);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_RegisterFeature(U("EPG"), NULL, 1u);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* successfully register feature */
    st = UMS_CDS_RegisterFeature(U("EPG"), U("1"), 1u);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    /* try registering feature again */
    st = UMS_CDS_RegisterFeature(U("EPG"), U("1"), 1u);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);

    cleanup();
}


/******************************************************
 * Dummy callback functions used by test_reg_st_var() *
 ******************************************************/

static void GetStVar(void* priv, char **buffer)
{
    UNUSED(priv);
    UNUSED(buffer);
}

static void StVarUpdate(void *priv,
                        uint32_t system_update_id,
                        uint32_t container_id,
                        uint32_t cont_update_id,
                        void *st_var_priv)
{
    UNUSED(priv);
    UNUSED(system_update_id);
    UNUSED(container_id);
    UNUSED(cont_update_id);
    UNUSED(st_var_priv);
}

/* Test registering vendor state variables */
static void test_reg_st_var(void)
{
    SYSTEM_STATUS st;

    DBG_START_TEST();

    cleanup();

    /* test invalid parameters */
    st = UMS_CDS_RegisterVendorStVar(NULL, NULL, GetStVar, NULL, StVarUpdate);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_RegisterVendorStVar("X_NDS_Dummy", NULL, NULL, NULL, StVarUpdate);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_RegisterVendorStVar("X_NDS_dummy", NULL, GetStVar, NULL, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* St var must begin with X_NDS_ */
    st = UMS_CDS_RegisterVendorStVar("dummy", NULL, GetStVar, NULL, StVarUpdate);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_RegisterVendorStVar("X_NDS_Dummy", NULL, GetStVar, NULL, StVarUpdate);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    /* registering duplicate st var */
    st = UMS_CDS_RegisterVendorStVar("X_NDS_Dummy", NULL, GetStVar, NULL, StVarUpdate);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);
}

/*********************************************************
 * Dummy callback function used by test_vendor_actions() *
 *********************************************************/

static uint32_t VendorAction(SYSTEMUTIL_XML_Node_t action_request,
                             SYSTEMUTIL_XML_Node_t action_result,
                             void *priv,
                             void *request_handle)
{
    UNUSED(action_request);
    UNUSED(action_result);
    UNUSED(priv);
    UNUSED(request_handle);

    return 0u;
}

/* Test registering proprietary vendor actions */
static void test_vendor_actions(void)
{
    SYSTEM_STATUS st;
    SYSTEMUTIL_XML_NODE_OPAQUE_TYPE node;
    uint32_t req_handle;

    DBG_START_TEST();

    cleanup();

    /* test invalid parameters */
    st = UMS_CDS_RegisterVendorAction(NULL, NULL, VendorAction);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_RegisterVendorAction("dummy", NULL, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* action name too long */
    st = UMS_CDS_RegisterVendorAction("dummydummydummydummydummydummydummy",
                                      NULL, VendorAction);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* action name must begin with X_NDS_ */
    st = UMS_CDS_RegisterVendorAction("dummy", NULL, VendorAction);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_RegisterVendorAction("X_NDS_dummy", NULL, VendorAction);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    /* registering duplicate action */
    st = UMS_CDS_RegisterVendorAction("X_NDS_dummy", NULL, VendorAction);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);

    /* Pass NULL req_handle */
    st = UMS_CDS_SendVendorActionResp(NULL, &node, 0u);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* Pass NULL action_result */
    st = UMS_CDS_SendVendorActionResp(&req_handle, NULL, 0u);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);
}

/* Test miscellaneous APIs */
static void test_remaining_apis(void)
{
    SYSTEM_STATUS st;
    UMS_CDS_LIST_HANDLE list = 1u;
    struct UMS_CDS_Update container_update;
    DBG_START_TEST();

    cleanup();

    st = UMS_CDS_SetUpnpErrorText(800u, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_SetUpnpErrorText(800u, U("Error"));
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_OK);

    st = UMS_CDS_SetUpnpErrorText(800u, U("Error"));
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_FAILED);

    st = UMS_CDS_ContainerUpdate(100u);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_SendDestroyObjResp(NULL, 800u);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_DispatchToCdsIdHandler(NULL, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    container_update.is_reg_container = true;
    container_update.u.reg_container_id = 1;

    st = UMS_CDS_InsertObjNotify(&container_update, UMS_CDS_NULL_LIST_HANDLE);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_DeleteObjNotify(&container_update, UMS_CDS_NULL_LIST_HANDLE);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_UpdateObjNotify(&container_update, UMS_CDS_NULL_LIST_HANDLE);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    container_update.u.reg_container_id = 100u;
    st = UMS_CDS_InsertObjNotify(&container_update, list);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_DeleteObjNotify(&container_update, list);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_UpdateObjNotify(&container_update, list);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_UmsPropToCDSProp(1, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);

    st = UMS_CDS_CDSPropToUmsProp(NULL, NULL);
    CU_ASSERT_EQUAL(st, UMS_CDS_STATUS_INVALID_PARAMETER);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_ums_cds_if_tests[] =
{
    { "Test UMS_CDS_Init/Term", test_init_term},
    { "Test UMS_CDS_RegisterCDSProp", test_reg_cds_prop},
    { "Test UMS_CDS_RegisterContainerType", test_reg_cont_type},
    { "Test UMS_CDS_RegisterContainerProp", test_reg_cont_prop},
    { "Test UMS_CDS_RegisterItemType", test_reg_item_type},
    { "Test UMS_CDS_RegisterItemProp", test_reg_item_prop},
    { "Test UMS_CDS_RegisterContainer", test_reg_cont},
    { "Test UMS_CDS_UnregisterContainer", test_unreg_cont},
    { "Test UMS_CDS_RegisterFeature", test_reg_feature },
    { "Test UMS_CDS_RegisterStVar", test_reg_st_var},
    { "Test UMS_CDS_RegisterVendorAction", test_vendor_actions},
    { "Test remaining APIs", test_remaining_apis},
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo ums_cds_if =
{
    "Test UMS CDS interfaces",
    init_test,
    term_test,
    f_ums_cds_if_tests
};

