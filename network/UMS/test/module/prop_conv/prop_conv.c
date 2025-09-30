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

#include <stdio.h>
#include <string.h>

#include "CUnit.h"

#include "system_common.h"

#include "profile_cfg.h"

#include "ums.h"
#include "ums_common.h"
#include "ums_prop_conv.h"
#include "ustring.h"
#include "ums_bit_array.h"
#include "ums_test.h"

/* To get the number of SRS properties */
#include "../../../src/srs/inc/ums_srs_props.h"

struct ums_prop
{
    const UMS_String qname;
    const UMS_String qattr;
    bool sortable;
    bool searchable;
    uint32_t ums_prop_id;
    bool add_to_pg;
    bool required;
    bool is_parent;
    bool is_child;
};

/* max prop name length is upnp:actor@role */
#define MAX_PROP_LEN 16

#define UPNP_CLASS_IDX 1
#define RES_IDX 3
#define RES_SIZE_IDX 4
#define RES_DURATION_IDX 5
#define RES_BITRATE_IDX 6

static struct ums_prop f_test_ums_props[] =
{
    {U("dc:title"),
     NULL,
     true,
     true,
     UMS_PROP_UNDEFINED_ID,
     true,
     true,
     true,
     false},

    {U("upnp:class"),
     NULL,
     true,
     true,
     UMS_PROP_UNDEFINED_ID,
     true,
     true,
     true,
     false},

    {U("dc:creator"),
     NULL,
     false,
     false,
     UMS_PROP_UNDEFINED_ID,
     false,
     false,
     true,
     false},

    {U("res"),
     NULL,
     true,
     false,
     UMS_PROP_UNDEFINED_ID,
     true,
     true,
     true,
     false},

    {U("res"),
     U("size"),
     false,
     true,
     UMS_PROP_UNDEFINED_ID,
     true,
     true,
     false,
     true},

    {U("res"),
     U("duration"),
     false,
     false,
     UMS_PROP_UNDEFINED_ID,
     true,
     false,
     false,
     true},

    {U("res"),
     U("bitrate"),
     false,
     false,
     UMS_PROP_UNDEFINED_ID,
     true,
     true,
     false,
     true},

    {U("upnp:actor"),
     NULL,
     true,
     true,
     UMS_PROP_UNDEFINED_ID,
     true,
     false,
     true,
     false},

    {U("upnp:actor"),
     U("role"),
     true,
     true,
     UMS_PROP_UNDEFINED_ID,
     true,
     true,
     false,
     true}
};

static uint32_t f_test_pg_id;

/* The following are used by test_delete_prop_group */
#define TEST_PG_PRIV_VALUE   0xABCDEF
#define TEST_PROP_PRIV_VALUE 0xDEADBEEF

static uint32_t f_test_pg_priv = TEST_PG_PRIV_VALUE;
static uint32_t f_test_prop_priv = TEST_PROP_PRIV_VALUE;
static bool f_free_pg_priv_cb_called = false;
static uint32_t f_free_prop_priv_cb_called_count = 0u;

static SYSTEM_STATUS register_test_properties(void)
{
    SYSTEM_STATUS status = UMS_STATUS_OK;
    uint32_t i;

    /* create property table */
    for (i = 0u; (i < ARRAY_SIZE(f_test_ums_props)) && (status == UMS_STATUS_OK); i++)
    {
        status = UMS_PROP_RegisterProp(f_test_ums_props[i].qname,
                                       f_test_ums_props[i].qattr,
                                       true,
                                       f_test_ums_props[i].sortable,
                                       f_test_ums_props[i].searchable,
                                       NULL,
                                       &f_test_ums_props[i].ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
    }

    /* add properties to PG */

    status = UMS_PROP_CreatePG(NULL, NULL, NULL, &f_test_pg_id);
    CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        for (i = 0u; (i < ARRAY_SIZE(f_test_ums_props)) && (status == UMS_STATUS_OK); i++)
        {
            if (f_test_ums_props[i].add_to_pg)
            {
                status = UMS_PROP_AddPropToPG(f_test_pg_id,
                                              f_test_ums_props[i].ums_prop_id,
                                              f_test_ums_props[i].required,
                                              NULL);
                CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
            }
        }
    }
    return status;
}

/* Callback function to free PG private data */
static void free_pg_priv_cb(void *priv)
{
    const uint32_t *pg_priv = priv;

    CU_ASSERT_EQUAL(*pg_priv, TEST_PG_PRIV_VALUE);
    f_free_pg_priv_cb_called = true;
}

/* Callback function to property's private data */
static void free_prop_priv_cb(void *priv)
{
    const uint32_t *prop_priv = priv;

    CU_ASSERT_EQUAL(*prop_priv, TEST_PROP_PRIV_VALUE);
    f_free_prop_priv_cb_called_count++;
}

static int init_test(void)
{
    int retval = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (UMS_Init(NULL) == UMS_STATUS_OK)
        {
            /* tests will init and term prop conversion */
            if (UMS_PROP_Term() == UMS_STATUS_OK)
            {
                retval = 0;
            }
        }
    }

    return retval;
}

static int term_test(void)
{
    int retval = 1;

    /* tests will init and term prop conversion so need to do another init as
     * UMS will do a prop term. */
    if (UMS_PROP_Init() == UMS_STATUS_OK)
    {
        retval = 0;
    }

    if (UMS_Term() == UMS_STATUS_OK)
    {
        retval = 0;
    }

    return retval;
}

/* Test registering UMS proprties */
static void test_register_prop(void)
{
    SYSTEM_STATUS status;
    uint32_t ums_prop_id;

    DBG_START_TEST();

    status = UMS_PROP_Init();
    CU_ASSERT_FATAL(status == UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        uint32_t max_ums_prop_id;
        uint32_t exp_max_ums_prop_id;
        uint32_t res_ums_prop_id;
        uint32_t max_reg_ums_prop_id;

        max_ums_prop_id = UMS_PROP_GetMaxUmsPropId();
        /* The expected max prop id should be the number of CDS props plus the
         * number of SRS props minus 1 since the prop ids start at 0 */
        exp_max_ums_prop_id = (uint32_t)(UMS_PRJ_MAX_NUM_CDS_PROPS +
                                        (UMS_PROP_SRS_LASTVALUE - 1) - 1);
        CU_ASSERT_EQUAL(max_ums_prop_id, exp_max_ums_prop_id);

        /* try registering child property as first registered property */
        status = UMS_PROP_RegisterProp(U("res"), U("size"), true, true, true, NULL, &ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

        status = UMS_PROP_RegisterProp(U("dc:title"), NULL, true, true, true, NULL, &ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        CU_ASSERT_NOT_EQUAL(ums_prop_id, UMS_PROP_UNDEFINED_ID);

        status = UMS_PROP_RegisterProp(U("upnp:class"), NULL, true, true, true, NULL, &ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        CU_ASSERT_NOT_EQUAL(ums_prop_id, UMS_PROP_UNDEFINED_ID);

        /* try registering child property before parent */
        status = UMS_PROP_RegisterProp(U("res"), U("size"), true, true, true, NULL, &ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

        status = UMS_PROP_RegisterProp(U("res"), NULL, true, true, true, NULL, &res_ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        CU_ASSERT_NOT_EQUAL(res_ums_prop_id, UMS_PROP_UNDEFINED_ID);

        status = UMS_PROP_RegisterProp(U("res"), U("size"), true, true, true, NULL, &ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        CU_ASSERT_NOT_EQUAL(ums_prop_id, UMS_PROP_UNDEFINED_ID);

        /* The max. registered prop id should be the same as the last one we
         * registered. */
        max_reg_ums_prop_id = UMS_PROP_GetMaxRegUmsPropId();
        CU_ASSERT_EQUAL(max_reg_ums_prop_id, ums_prop_id);

        /* test that if we add duplicate property we get the same ums prop id */
        status = UMS_PROP_RegisterProp(U("res"), NULL, true, true, true, NULL, &ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        CU_ASSERT_EQUAL(ums_prop_id, res_ums_prop_id);

        CU_ASSERT_EQUAL(UMS_PROP_IsValidUmsPropId(ums_prop_id), true);
        CU_ASSERT_EQUAL(UMS_PROP_IsValidUmsPropId(9999u), false);
        CU_ASSERT_EQUAL(UMS_PROP_IsValidUmsPropId(UMS_PROP_UNDEFINED_ID), false);

        status = UMS_PROP_Term();
        CU_ASSERT_FATAL(status == UMS_STATUS_OK);
    }

}


/* Test registering max number of properties */
static void test_max_num_props(void)
{
    SYSTEM_STATUS status;
    uint32_t ums_prop_id;

    DBG_START_TEST();

    status = UMS_PROP_Init();
    CU_ASSERT_FATAL(status == UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        uint32_t i;
        char prop_name[10];
        uint32_t max_srs_props;
        bool is_cds_prop;

        /* The two required CDS properties must be registered first. dc:title must be
         * registered first then upnp:class. Test this. */
        status = UMS_PROP_RegisterProp(U("dc:title"), NULL, true, true, true, NULL, &ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        status = UMS_PROP_RegisterProp(U("upnp:class"), NULL, true, true, true, NULL, &ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        max_srs_props = (uint32_t)(UMS_PROP_SRS_LASTVALUE - 1);
        for (i = 0u; i < (uint32_t)(UMS_PRJ_MAX_NUM_CDS_PROPS + max_srs_props - 2); i++)
        {
            sprintf(prop_name, "prop%d", i);

            /* Property table is sized for CDS and SRS properties so work out
             * whether this is a CDS or SRS property. */
            if (i < (uint32_t)(UMS_PRJ_MAX_NUM_CDS_PROPS - 2))
            {
                is_cds_prop = true;
            }
            else
            {
                is_cds_prop = false;
            }

            status = UMS_PROP_RegisterProp((UMS_String)prop_name, NULL, is_cds_prop,
                                            true, true, NULL, &ums_prop_id);
            CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        }

        CU_ASSERT(UMS_PROP_GetNumRegProps() == (UMS_PRJ_MAX_NUM_CDS_PROPS + max_srs_props));
        /* property table should now be full */
        status = UMS_PROP_RegisterProp(U("res"), NULL, true, true, true, NULL, &ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

        status = UMS_PROP_Term();
        CU_ASSERT_FATAL(status == UMS_STATUS_OK);
    }

}

/* Test creation of single property group */
static void test_prop_groups(void)
{
    SYSTEM_STATUS status;
    uint32_t ums_prop_id[7];

    DBG_START_TEST();

    status = UMS_PROP_Init();
    CU_ASSERT_FATAL(status == UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        bool is_pg_prop;
        uint32_t pg_id;
        uint32_t max_pg_prop_id;
        void *priv;
        void *ret_priv;

        status = UMS_PROP_RegisterProp(U("dc:title"), NULL, true, true, true, NULL, &ums_prop_id[0]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_RegisterProp(U("upnp:class"), NULL, true, true, true, NULL, &ums_prop_id[1]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_RegisterProp(U("dc:creator"), NULL, true, true, true, NULL, &ums_prop_id[2]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        /* test creating property group */
        status = UMS_PROP_CreatePG(&priv, NULL, NULL, &pg_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_PgGetPriv(pg_id, &ret_priv);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        CU_ASSERT_EQUAL(ret_priv, &priv);

        /* try getting priv for non existent property group */
        status = UMS_PROP_PgGetPriv(9999u, &ret_priv);
        CU_ASSERT_EQUAL(status, UMS_STATUS_INVALID_PARAMETER);

        max_pg_prop_id = UMS_PROP_PgGetMaxPropId(pg_id);
        CU_ASSERT_EQUAL(max_pg_prop_id, UMS_PROP_UNDEFINED_ID);

        /* try adding to non existent PG */
        status = UMS_PROP_AddPropToPG(999u, ums_prop_id[0], false, NULL);
        CU_ASSERT_NOT_EQUAL(status, UMS_STATUS_OK);

        /* try adding non existent property to PG */
        status = UMS_PROP_AddPropToPG(pg_id, 12345u, false, NULL);
        CU_ASSERT_NOT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_AddPropToPG(pg_id, UMS_PROP_UNDEFINED_ID, false, NULL);
        CU_ASSERT_NOT_EQUAL(status, UMS_STATUS_OK);

        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[0], true, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[1], true, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[2], false, &priv);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        /* check we get correct private data back */
        status = UMS_PROP_PgGetPropPriv(pg_id, ums_prop_id[2], &ret_priv);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        CU_ASSERT_EQUAL(ret_priv, &priv);

        /* check getting private data for property not part of PG */
        status = UMS_PROP_PgGetPropPriv(pg_id, 4u, &ret_priv);
        CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

        max_pg_prop_id = UMS_PROP_PgGetMaxPropId(pg_id);
        CU_ASSERT_EQUAL(max_pg_prop_id, 2u);
        max_pg_prop_id = UMS_PROP_PgGetMaxPropId(999u);
        CU_ASSERT_EQUAL(max_pg_prop_id, UMS_PROP_UNDEFINED_ID);

        /* an independent property and its children must be added sequentially
         * so test this. */
        status = UMS_PROP_RegisterProp(U("res"), NULL, true, true, true, NULL, &ums_prop_id[3]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_RegisterProp(U("res"), U("size"), true, true, true, NULL, &ums_prop_id[4]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_RegisterProp(U("res"), U("duration"), true, true, true, NULL, &ums_prop_id[5]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_RegisterProp(U("upnp:artist"), NULL, true, true, true, NULL, &ums_prop_id[6]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        /* try registering child before parent */
        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[4], false, NULL);
        CU_ASSERT_NOT_EQUAL(status, UMS_STATUS_OK);

        /* register parent then child */
        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[3], false, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[4], false, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        max_pg_prop_id = UMS_PROP_PgGetMaxPropId(pg_id);
        CU_ASSERT_EQUAL(max_pg_prop_id, 4u);

        /* test checking property group membership */
        status = UMS_PROP_PgIsPgProp(pg_id, ums_prop_id[4], &is_pg_prop);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        CU_ASSERT_EQUAL(is_pg_prop, true);

        status = UMS_PROP_PgIsPgProp(99999u, ums_prop_id[0], &is_pg_prop);
        CU_ASSERT_EQUAL(status, UMS_STATUS_INVALID_PARAMETER);

        /* register a different independent property, upnp:artist and then try
         * registering another child, res@duration. This should pass as we've
         * enforced the order of adding children in UMS_PROP_RegisterProp */
        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[6], false, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[5], false, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        /* try registering a duplicate property */
        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[3], false, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_PROP_EXISTS);

        status = UMS_PROP_Term();
        CU_ASSERT_FATAL(status == UMS_STATUS_OK);
    }

}

/* Test that multiple property groups can be created */
static void test_multi_prop_groups(void)
{
    SYSTEM_STATUS status;
    uint32_t ums_prop_id[3];

    DBG_START_TEST();

    status = UMS_PROP_Init();
    CU_ASSERT_FATAL(status == UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        uint32_t pg_id_1;
        uint32_t pg_id_2;
        uint32_t max_pg_prop_id;

        status = UMS_PROP_RegisterProp(U("dc:title"), NULL, true, true, true, NULL, &ums_prop_id[0]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_RegisterProp(U("upnp:class"), NULL, true, true, true, NULL, &ums_prop_id[1]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_RegisterProp(U("dc:creator"), NULL, true, true, true, NULL, &ums_prop_id[2]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        /* test creating property group */
        status = UMS_PROP_CreatePG(NULL, NULL, NULL, &pg_id_1);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_AddPropToPG(pg_id_1, ums_prop_id[0], true, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_AddPropToPG(pg_id_1, ums_prop_id[1], true, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_AddPropToPG(pg_id_1, ums_prop_id[2], false, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        max_pg_prop_id = UMS_PROP_PgGetMaxPropId(pg_id_1);
        CU_ASSERT_EQUAL(max_pg_prop_id, 2u);

        /* test we can create another group */
        status = UMS_PROP_CreatePG(NULL, NULL, NULL, &pg_id_2);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        CU_ASSERT_NOT_EQUAL(pg_id_1, pg_id_2);
        status = UMS_PROP_AddPropToPG(pg_id_2, ums_prop_id[0], true, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_AddPropToPG(pg_id_2, ums_prop_id[1], true, NULL);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        max_pg_prop_id = UMS_PROP_PgGetMaxPropId(pg_id_2);
        CU_ASSERT_EQUAL(max_pg_prop_id, 1u);
        CU_ASSERT_EQUAL(UMS_PROP_GetNumPgIds(), 2u);

        status = UMS_PROP_Term();
        CU_ASSERT_FATAL(status == UMS_STATUS_OK);
    }

}

/* tests the various property conversion functions */
static void test_prop_conversion(void)
{
    SYSTEM_STATUS status;
    DBG_START_TEST();

    status = UMS_PROP_Init();
    CU_ASSERT_FATAL(status == UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        uint32_t i;
        const UMS_String prop_qname;
        const UMS_String prop_qattr;
        char buff[MAX_PROP_LEN];

        if (register_test_properties() == UMS_STATUS_OK)
        {
            uint32_t ums_prop_id;

            /* test UMS prop to UPnP conversion */
            for (i = 0u; i < ARRAY_SIZE(f_test_ums_props); i++)
            {
                status = UMS_PROP_UmsPropToUpnp(f_test_ums_props[i].ums_prop_id,
                                                &prop_qname, &prop_qattr);
                CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
                CU_ASSERT_STRING_EQUAL(prop_qname, f_test_ums_props[i].qname);

                if (f_test_ums_props[i].qattr != NULL)
                {
                    CU_ASSERT_STRING_EQUAL(prop_qattr, f_test_ums_props[i].qattr);
                }
            }

            /* try unknown properties */
            status = UMS_PROP_UmsPropToUpnp(UMS_PROP_UNDEFINED_ID,
                                            &prop_qname, &prop_qattr);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

            status = UMS_PROP_UmsPropToUpnp(9999u, &prop_qname, &prop_qattr);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

            /* test UPnP to UMS property conversion */
            for (i = 0u; i < ARRAY_SIZE(f_test_ums_props); i++)
            {
                if (f_test_ums_props[i].qattr == NULL)
                {
                    snprintf(buff, sizeof(buff), "%s", f_test_ums_props[i].qname);
                }
                else
                {
                    snprintf(buff, sizeof(buff), "%s@%s", f_test_ums_props[i].qname,
                             f_test_ums_props[i].qattr);
                }

                status = UMS_PROP_UpnpToUmsProp((const UMS_String)buff, &ums_prop_id);
                CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
                CU_ASSERT_EQUAL(ums_prop_id, f_test_ums_props[i].ums_prop_id);
            }

            /* try unknown property */
            status = UMS_PROP_UpnpToUmsProp(U("priority"), &ums_prop_id);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);
        }

        status = UMS_PROP_Term();
        CU_ASSERT_FATAL(status == UMS_STATUS_OK);
    }
}


/* tests the search/sort capabilities  */
static void test_prop_capabilities(void)
{
    SYSTEM_STATUS status;
    DBG_START_TEST();

    status = UMS_PROP_Init();
    CU_ASSERT_FATAL(status == UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        if (register_test_properties() == UMS_STATUS_OK)
        {
            const struct bit_array *search_props;
            const struct bit_array *sort_props;
            bool bit_value;
            uint32_t i;

            search_props = UMS_PROP_GetSearchableProps();
            sort_props = UMS_PROP_GetSortableProps();

            for (i = 0u; i < ARRAY_SIZE(f_test_ums_props); i++)
            {
                bit_value = UMS_BITARRAY_CheckBit(search_props, f_test_ums_props[i].ums_prop_id);
                CU_ASSERT_EQUAL(bit_value, f_test_ums_props[i].searchable);

                bit_value = UMS_BITARRAY_CheckBit(sort_props, f_test_ums_props[i].ums_prop_id);
                CU_ASSERT_EQUAL(bit_value, f_test_ums_props[i].sortable);
            }
        }

        status = UMS_PROP_Term();
        CU_ASSERT_FATAL(status == UMS_STATUS_OK);
    }
}


/* tests required properties  */
static void test_required_props(void)
{
    SYSTEM_STATUS status;
    DBG_START_TEST();

    status = UMS_PROP_Init();
    CU_ASSERT_FATAL(status == UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        if (register_test_properties() == UMS_STATUS_OK)
        {
            const struct bit_array *act_props;
            struct bit_array *exp_props;
            uint32_t max_prop_id;
            uint32_t i;

            status = UMS_PROP_PgGetReqProps(999u, &act_props);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

            status = UMS_PROP_PgGetReqProps(f_test_pg_id, &act_props);
            CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

            max_prop_id = UMS_PROP_PgGetMaxPropId(f_test_pg_id);
            CU_ASSERT_NOT_EQUAL(max_prop_id, UMS_PROP_UNDEFINED_ID);

            /* this should only contain the required independent properties */
            exp_props = UMS_BITARRAY_Alloc(max_prop_id);
            CU_ASSERT_NOT_EQUAL(exp_props, NULL);

            if (exp_props != NULL)
            {
                bool act_bit;
                bool exp_bit;

                /* add required independent props */
                for (i = 0u; i < ARRAY_SIZE(f_test_ums_props); i++)
                {
                    if ((f_test_ums_props[i].qattr == NULL) &&
                        (f_test_ums_props[i].required == true))
                    {
                        UMS_BITARRAY_SetBit(exp_props, f_test_ums_props[i].ums_prop_id);
                    }
                }

                /* now check results */
                for (i = 0u; i <= UMS_PROP_PgGetMaxPropId(f_test_pg_id); i++)
                {
                    act_bit = UMS_BITARRAY_CheckBit(act_props, i);
                    exp_bit = UMS_BITARRAY_CheckBit(exp_props, i);
                    CU_ASSERT_EQUAL(act_bit, exp_bit);
                }

                UMS_BITARRAY_Free(exp_props);
            }
        }

        status = UMS_PROP_Term();
        CU_ASSERT_FATAL(status == UMS_STATUS_OK);
    }
}


/* tests parent properties  */
static void test_parent_props(void)
{
    SYSTEM_STATUS status;
    DBG_START_TEST();

    status = UMS_PROP_Init();
    CU_ASSERT_FATAL(status == UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        if (register_test_properties() == UMS_STATUS_OK)
        {
            uint32_t i;
            bool is_parent;
            uint32_t parent_pg_prop_id;
            uint32_t current_parent_prop_id = UMS_PROP_UNDEFINED_ID;

            for (i = 0u; i < ARRAY_SIZE(f_test_ums_props); i++)
            {
                if (f_test_ums_props[i].add_to_pg == true)
                {
                    status = UMS_PROP_PgIsParentProp(f_test_pg_id,
                                                     f_test_ums_props[i].ums_prop_id,
                                                     &is_parent);
                    CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
                    CU_ASSERT_EQUAL(is_parent, f_test_ums_props[i].is_parent);
                }
            }

            /* go through test data and get all parent props */
            for (i = 0u; i < ARRAY_SIZE(f_test_ums_props); i++)
            {
                if (f_test_ums_props[i].add_to_pg == true)
                {
                    status = UMS_PROP_PgGetParentProp(f_test_pg_id,
                                                      f_test_ums_props[i].ums_prop_id,
                                                      &parent_pg_prop_id);
                    CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

                    /* if this is a parent property then its parent is itself */
                    if (f_test_ums_props[i].is_parent == true)
                    {
                        CU_ASSERT_EQUAL(parent_pg_prop_id, f_test_ums_props[i].ums_prop_id);

                        /* make a note of the current parent as any consecutive
                         * child properties should have this as its parent */
                        current_parent_prop_id = parent_pg_prop_id;
                    }

                    /* if this is a child property then check its parent */
                    if (f_test_ums_props[i].is_child == true)
                    {
                        CU_ASSERT_EQUAL(parent_pg_prop_id, current_parent_prop_id);
                    }
                }
            }

            /* test invalid cases */
            status = UMS_PROP_PgIsParentProp(999u,
                                             f_test_ums_props[0].ums_prop_id,
                                             &is_parent);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

            status = UMS_PROP_PgIsParentProp(f_test_pg_id,
                                             999u,
                                             &is_parent);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

            status = UMS_PROP_PgGetParentProp(999u,
                                              f_test_ums_props[RES_SIZE_IDX].ums_prop_id,
                                              &parent_pg_prop_id);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

            status = UMS_PROP_PgGetParentProp(f_test_pg_id,
                                              999u,
                                              &parent_pg_prop_id);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);
        }

        status = UMS_PROP_Term();
        CU_ASSERT_FATAL(status == UMS_STATUS_OK);
    }
}


/* tests child properties  */
static void test_child_props(void)
{
    SYSTEM_STATUS status;
    DBG_START_TEST();

    status = UMS_PROP_Init();
    CU_ASSERT_FATAL(status == UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        if (register_test_properties() == UMS_STATUS_OK)
        {
            uint32_t first_child_pg_prop;
            uint32_t last_child_pg_prop;
            const struct bit_array *required_props;
            bool bit_val;

            /* test independent property with children */
            status = UMS_PROP_PgGetChildProps(f_test_pg_id,
                                              f_test_ums_props[RES_IDX].ums_prop_id,
                                              &first_child_pg_prop,
                                              &last_child_pg_prop);
            CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
            CU_ASSERT_EQUAL(first_child_pg_prop, f_test_ums_props[RES_IDX].ums_prop_id + 1u);
            CU_ASSERT_EQUAL(last_child_pg_prop, f_test_ums_props[RES_BITRATE_IDX].ums_prop_id);

            /* test independent property with no children */
            status = UMS_PROP_PgGetChildProps(f_test_pg_id,
                                              f_test_ums_props[UPNP_CLASS_IDX].ums_prop_id,
                                              &first_child_pg_prop,
                                              &last_child_pg_prop);
            CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
            CU_ASSERT_EQUAL(first_child_pg_prop, UMS_PROP_UNDEFINED_ID);
            CU_ASSERT_EQUAL(last_child_pg_prop, UMS_PROP_UNDEFINED_ID);

            /* test invalid cases */
            status = UMS_PROP_PgGetChildProps(f_test_pg_id,
                                              f_test_ums_props[RES_SIZE_IDX].ums_prop_id,
                                              &first_child_pg_prop,
                                              &last_child_pg_prop);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

            status = UMS_PROP_PgGetChildProps(999u,
                                              f_test_ums_props[RES_IDX].ums_prop_id,
                                              &first_child_pg_prop,
                                              &last_child_pg_prop);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

            status = UMS_PROP_PgGetChildProps(f_test_pg_id,
                                              999u,
                                              &first_child_pg_prop,
                                              &last_child_pg_prop);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

            /* test required child properties */
            status = UMS_PROP_PgGetChildReqProps(f_test_pg_id,
                                                 f_test_ums_props[RES_IDX].ums_prop_id,
                                                 &required_props);
            CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
            bit_val = UMS_BITARRAY_CheckBit(required_props,
                                            f_test_ums_props[RES_SIZE_IDX].ums_prop_id);
            CU_ASSERT_EQUAL(bit_val, true);
            bit_val = UMS_BITARRAY_CheckBit(required_props,
                                            f_test_ums_props[RES_DURATION_IDX].ums_prop_id);
            CU_ASSERT_EQUAL(bit_val, false);
            bit_val = UMS_BITARRAY_CheckBit(required_props,
                                            f_test_ums_props[RES_BITRATE_IDX].ums_prop_id);
            CU_ASSERT_EQUAL(bit_val, true);

            /* test invalid cases */
            status = UMS_PROP_PgGetChildReqProps(f_test_pg_id,
                                                 f_test_ums_props[RES_SIZE_IDX].ums_prop_id,
                                                 &required_props);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

            status = UMS_PROP_PgGetChildReqProps(999u,
                                                 f_test_ums_props[RES_IDX].ums_prop_id,
                                                 &required_props);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

            status = UMS_PROP_PgGetChildReqProps(f_test_pg_id,
                                                 999u,
                                                 &required_props);
            CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);
        }

        status = UMS_PROP_Term();
        CU_ASSERT_FATAL(status == UMS_STATUS_OK);
    }
}

static void test_delete_prop_group(void)
{
    SYSTEM_STATUS status;
    uint32_t ums_prop_id[7];

    DBG_START_TEST();

    status = UMS_PROP_Init();
    CU_ASSERT_FATAL(status == UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        uint32_t pg_id;

        status = UMS_PROP_RegisterProp(U("dc:title"), NULL, true, true, true, NULL, &ums_prop_id[0]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_RegisterProp(U("upnp:class"), NULL, true, true, true, NULL, &ums_prop_id[1]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_RegisterProp(U("dc:creator"), NULL, true, true, true, NULL, &ums_prop_id[2]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        /* test creating property group */
        status = UMS_PROP_CreatePG(&f_test_pg_priv,
                                   free_pg_priv_cb,
                                   free_prop_priv_cb,
                                   &pg_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[0], true, &f_test_prop_priv);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[1], true, &f_test_prop_priv);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id[2], false, &f_test_prop_priv);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        status = UMS_PROP_DestroyPG(pg_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        CU_ASSERT_EQUAL(f_free_pg_priv_cb_called, true);
        CU_ASSERT_EQUAL(f_free_prop_priv_cb_called_count, 3u);

        /* try invalid PG */
        status = UMS_PROP_DestroyPG(9999u);
        CU_ASSERT_EQUAL(status, UMS_STATUS_INVALID_PARAMETER);

        status = UMS_PROP_Term();
        CU_ASSERT_FATAL(status == UMS_STATUS_OK);
    }

}

static void test_priv_property_conv(void)
{
    SYSTEM_STATUS status;
    uint32_t ums_prop_id_arr[3];
    const uint32_t priv_prop_id_arr[3] = {0x1234, 0xABCD, 0x1357};
    const uint32_t pg_priv_prop_id_arr[3] = {0x2468, 0xABBA, 0x9966};
    DBG_START_TEST();

    status = UMS_PROP_Init();
    CU_ASSERT_FATAL(status == UMS_STATUS_OK);

    if (status == UMS_STATUS_OK)
    {
        uint32_t idx;
        uint32_t ums_prop_id;
        uint32_t pg_id;
        void *priv;

        status = UMS_PROP_RegisterProp(U("dc:title"), NULL, true, true, true,
                                       (void *)priv_prop_id_arr[0], &ums_prop_id_arr[0]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_RegisterProp(U("upnp:class"), NULL, true, true, true,
                                       (void *)priv_prop_id_arr[1], &ums_prop_id_arr[1]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        status = UMS_PROP_RegisterProp(U("dc:creator"), NULL, true, true, true,
                                       (void *)priv_prop_id_arr[2], &ums_prop_id_arr[2]);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        /* test conversion from private property id to ums property id */
        for (idx = 0; idx < ARRAY_SIZE(priv_prop_id_arr); idx++)
        {
            status = UMS_PROP_CDSPrivPropToUmsProp((void *)priv_prop_id_arr[idx],
                                                   &ums_prop_id);

            CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
            CU_ASSERT_EQUAL(ums_prop_id, ums_prop_id_arr[idx]);
        }

        /* test unknown private property id */
        status = UMS_PROP_CDSPrivPropToUmsProp((void *)0x2468, &ums_prop_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

        /* test conversion from ums property id to private property id */
        for (idx = 0; idx < ARRAY_SIZE(ums_prop_id_arr); idx++)
        {
            status = UMS_PROP_UmsPropToCDSPrivProp(ums_prop_id_arr[idx],
                                                   &priv);

            CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
            CU_ASSERT_EQUAL((uint32_t)priv, priv_prop_id_arr[idx]);
        }

        /* test unknown ums property id */
        status = UMS_PROP_UmsPropToCDSPrivProp(10u, &priv);
        CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

        /* now test property conversion with PGs */
        status = UMS_PROP_CreatePG(&priv, NULL, NULL, &pg_id);
        CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

        for (idx = 0; idx < ARRAY_SIZE(ums_prop_id_arr); idx++)
        {
            status = UMS_PROP_AddPropToPG(pg_id, ums_prop_id_arr[idx], true,
                                          (void *)pg_priv_prop_id_arr[idx]);
            CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
        }

        /* test conversion from ums property id to private property id */
        for (idx = 0; idx < ARRAY_SIZE(ums_prop_id_arr); idx++)
        {
            status = UMS_PROP_PgGetPropPriv(pg_id,
                                            ums_prop_id_arr[idx],
                                            &priv);

            CU_ASSERT_EQUAL(status, UMS_STATUS_OK);
            CU_ASSERT_EQUAL((uint32_t)priv, pg_priv_prop_id_arr[idx]);
        }

        /* test unknown ums property id */
        status = UMS_PROP_PgGetPropPriv(pg_id, 10u, &priv);
        CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

        /* test invalid PG id */
        status = UMS_PROP_PgGetPropPriv(100u, ums_prop_id_arr[0], &priv);
        CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

        status = UMS_PROP_Term();
        CU_ASSERT_FATAL(status == UMS_STATUS_OK);
    }
}

 /***************
 * CU TEST INFO
 ***************/

struct CU_TestInfo suite_prop_conv_tests[] =
{
    { "Test register prop", test_register_prop },
    { "Test max num of props", test_max_num_props },
    { "Test property groups", test_prop_groups },
    { "Test multiple property groups", test_multi_prop_groups },
    { "Test property conversion", test_prop_conversion },
    { "Test sort/search capabilities", test_prop_capabilities },
    { "Test required properties", test_required_props },
    { "Test parent properties", test_parent_props },
    { "Test child properties", test_child_props },
    { "Test delete property group", test_delete_prop_group },
    { "Test priv property conversion", test_priv_property_conv },

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo prop_conv =
{
    "Property conversion",
    init_test,
    term_test,
    suite_prop_conv_tests
};

