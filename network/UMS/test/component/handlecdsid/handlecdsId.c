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

#include "ssm_upnp_mock.h"

#include "ums_test.h"
#include "profile_cfg.h"
#include "action_utils.h"
#include "cds_action_support.h"
#include "compare_utils.h"

#define RES(x) RESOURCE_ROOT "handlecdsid/" x


/* Initialises the test suite */
static int init_handlecdsid(void)
{
    int rc;

    DBG_START_SUITE();

    rc = set_profile(DEFAULT_CFG);

    if (rc == 0)
    {
        rc = TH_PrepareUmsCDSConfig(RES("handlecdsid_config.xml"), NULL);

        if (rc == 0)
        {
            rc = TH_PrepareUmsCDSDb(RES("handlecdsid_db.xml"));

            if (rc == 0)
            {
                if (UMS_CDS_StartService() != UMS_CDS_STATUS_OK)
                {
                    rc = 1;
                    (void)TH_CleanupUmsCDSDb();
                    TH_CleanupUmsCDSConfig();
                }
            }
            else
            {
                TH_CleanupUmsCDSConfig();
            }
        }
    }

    return rc;
}

/* Terminates the test suite */
static int term_handlecdsid(void)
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

    return rc;
}

/* Test valid CDS id handler dispatch */
static void test_handle_cds_id_valid(void)
{
    const UMS_String cds_id[] = {U("CHAN:1.2.3"), U("BOOK:1.2.3")};
    const UMS_String obj_id[] = {U("1.2.3"), U("1.2.3")};
    SYSTEM_STATUS status;
    void *priv;
    uint32_t item_type;

    DBG_START_TEST();
    priv = TH_GetRegisteredContPriv("TUNER");
    CU_ASSERT_NOT_EQUAL(priv, NULL);

    item_type = TH_GetRegisteredItemType("TUNER_OBJ");
    CU_ASSERT_NOT_EQUAL(item_type, UMS_CDS_INVALID_ITEM_TYPE);

    TH_SetHandleCdsIdParams(obj_id[0], item_type, (void *)cds_id[0], priv);

    status = UMS_CDS_DispatchToCdsIdHandler(cds_id[0], (void *)cds_id[0]);
    CU_ASSERT_EQUAL(status, UMS_CDS_CB_STATUS_OK);

    priv = TH_GetRegisteredContPriv("PVR");
    CU_ASSERT_NOT_EQUAL(priv, NULL);

    item_type = TH_GetRegisteredItemType("PVR_OBJ");
    CU_ASSERT_NOT_EQUAL(item_type, UMS_CDS_INVALID_ITEM_TYPE);

    TH_SetHandleCdsIdParams(obj_id[1], item_type, (void *)cds_id[1], priv);

    status = UMS_CDS_DispatchToCdsIdHandler(cds_id[1], (void *)cds_id[1]);
    CU_ASSERT_EQUAL(status, UMS_CDS_CB_STATUS_OK);

    /* reset params that was set with Test Harness */
    TH_SetHandleCdsIdParams(NULL, 0u, NULL, NULL);
}

/* Test in-valid CDS id handler dispatch */
static void test_handle_cds_id_invalid(void)
{
    const UMS_String cds_id[] = {U("CHAN:1.2.6"), /* Invalid obj_id */
                                 U("REC:1.2.3")   /* Invalid prefix */};
    SYSTEM_STATUS status;
    void *priv;

    DBG_START_TEST();
    priv = TH_GetRegisteredContPriv("TUNER");
    CU_ASSERT_NOT_EQUAL(priv, NULL);

    status = UMS_CDS_DispatchToCdsIdHandler(cds_id[0], (void *)cds_id[0]);
    CU_ASSERT_EQUAL(status, UMS_CDS_CB_STATUS_FAILED);

    priv = TH_GetRegisteredContPriv("PVR");
    CU_ASSERT_NOT_EQUAL(priv, NULL);

    status = UMS_CDS_DispatchToCdsIdHandler(cds_id[1], (void *)cds_id[1]);
    CU_ASSERT_EQUAL(status, UMS_CDS_STATUS_FAILED);

    /* reset params that was set with Test Harness */
    TH_SetHandleCdsIdParams(NULL, UMS_CDS_INVALID_ITEM_TYPE, NULL, NULL);

}

static void test_create_cds_obj_id(void)
{
    SYSTEM_STATUS ret_status;
    uint32_t bound_reg_cont_id;
    uint32_t unbound_reg_cont_id;
    uint32_t ext_cont_id = UMS_CDS_INVALID_CONTAINER_ID;
    uint32_t item_type;
    UMS_String cds_obj_id;

    DBG_START_TEST();
    CU_ASSERT(TH_GetContainerid("TUNER", &bound_reg_cont_id));
    CU_ASSERT(TH_GetContainerid("ROOT", &unbound_reg_cont_id));
    item_type = TH_GetRegisteredItemType("TUNER_OBJ");
    CU_ASSERT_NOT_EQUAL(item_type, UMS_CDS_INVALID_ITEM_TYPE);

    /* Invalid item type */
    ret_status = UMS_CDS_CreateCdsObjId(bound_reg_cont_id,
                                        NULL,
                                        UMS_CDS_INVALID_ITEM_TYPE,
                                        U("1:2:3"),
                                        &cds_obj_id);
    CU_ASSERT_EQUAL(ret_status, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* Null locator */
    ret_status = UMS_CDS_CreateCdsObjId(bound_reg_cont_id,
                                        NULL,
                                        item_type,
                                        NULL,
                                        &cds_obj_id);
    CU_ASSERT_EQUAL(ret_status, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* Null obj id */
    ret_status = UMS_CDS_CreateCdsObjId(bound_reg_cont_id,
                                        NULL,
                                        item_type,
                                        U("1:2:3"),
                                        NULL);
    CU_ASSERT_EQUAL(ret_status, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* Invalid item type */
    ret_status = UMS_CDS_CreateCdsObjId(bound_reg_cont_id,
                                        NULL,
                                        999u,
                                        U("1:2:3"),
                                        &cds_obj_id);
    CU_ASSERT_EQUAL(ret_status, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* Invalid registered container */
    ret_status = UMS_CDS_CreateCdsObjId(999u,
                                        NULL,
                                        item_type,
                                        U("1:2:3"),
                                        &cds_obj_id);
    CU_ASSERT_EQUAL(ret_status, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* Null external container id string */
    ret_status = UMS_CDS_CreateCdsObjId(UMS_CDS_INVALID_CONTAINER_ID,
                                        NULL,
                                        item_type,
                                        U("1:2:3"),
                                        &cds_obj_id);
    CU_ASSERT_EQUAL(ret_status, UMS_CDS_STATUS_INVALID_PARAMETER);

    /* Null CDS Obj id */
    CU_ASSERT_EQUAL(UMS_CDS_FreeCdsObjId(NULL), UMS_CDS_STATUS_INVALID_PARAMETER);

    /* Bound container cds id */
    ret_status = UMS_CDS_CreateCdsObjId(bound_reg_cont_id,
                                        NULL,
                                        item_type,
                                        U("4:5:6"),
                                        &cds_obj_id);
    CU_ASSERT_EQUAL(ret_status, UMS_CDS_STATUS_OK);
    CU_ASSERT_EQUAL(strcmp((char *)cds_obj_id, "CHAN:4:5:6"), 0);
    CU_ASSERT_EQUAL(UMS_CDS_FreeCdsObjId(cds_obj_id), UMS_CDS_STATUS_OK);

    /* Unbound container cds id */
    ret_status = UMS_CDS_CreateCdsObjId(unbound_reg_cont_id,
                                        NULL,
                                        item_type,
                                        U("5:6:7"),
                                        &cds_obj_id);
    CU_ASSERT_EQUAL(ret_status, UMS_CDS_STATUS_OK);
    CU_ASSERT_EQUAL(strcmp((char *)cds_obj_id, "0@CHAN:5:6:7"), 0);
    CU_ASSERT_EQUAL(UMS_CDS_FreeCdsObjId(cds_obj_id), UMS_CDS_STATUS_OK);

    /* External container id */
    ret_status = UMS_CDS_CreateCdsObjId(ext_cont_id,
                                        U("\\Tuner"),
                                        item_type,
                                        U("4:8:12"),
                                        &cds_obj_id);
    CU_ASSERT_EQUAL(ret_status, UMS_CDS_STATUS_OK);
    CU_ASSERT_EQUAL(strcmp((char *)cds_obj_id, "\\Tuner@CHAN:4:8:12"), 0);
    CU_ASSERT_EQUAL(UMS_CDS_FreeCdsObjId(cds_obj_id), UMS_CDS_STATUS_OK);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_handlecdsid_tests[] =
{
    {"Test valid handle cds id dispatch ",
      test_handle_cds_id_valid},
    {"Test invalid handle cds id dispatch ",
      test_handle_cds_id_invalid},
    { "Test UMS_CDS_CreateCdsObjId", test_create_cds_obj_id},
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo handlecdsid =
{
    "HandleCDSId tests",
    init_handlecdsid,
    term_handlecdsid,
    f_handlecdsid_tests
};


