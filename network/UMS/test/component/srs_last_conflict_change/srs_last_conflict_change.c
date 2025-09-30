/*
 * Copyright (c) NDS Limited 2013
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
 *
 * File :        srs_last_change.c
 * Description : This file contains the SRS LastChange test suite.
 *
 *
 */

#include <semaphore.h>

#include "ums_srs.h"

#include "system_common.h"
#include "ums.h"

#include "CUnit.h"

#include "profile_cfg.h"
#include "compare_utils.h"
#include "timeutils.h"
#include "ums_test.h"
#include "ssm_upnp_mock.h"

#include "ums.h"
#include "ums_cat.h"



/* define location of test directory/files */
#define RES(x)      RESOURCE_ROOT "srs_last_conflict_change/" x

/* Timeout tests at 390ms */
#define LCC_TIMEOUT_NS 390000000


static IXML_Document *f_exp_lastchange;
static sem_t f_sem;

static void lastchange_cb(const char *value, void *priv)
{
    UNUSED(priv);

    if (f_exp_lastchange != NULL)
    {
        IXML_Document *lc;
        int result;

        lc = ixmlParseBuffer(value);

        result = compareNodes((IXML_Node *)lc,
                              (IXML_Node *)f_exp_lastchange);
        CU_ASSERT(result == 0);
        if (result != 0)
        {
            DBG(("LastChange did not match expected. Got %s.\n",
                 value));
        }

        ixmlDocument_free(lc);

        (void)sem_post(&f_sem);
    }
}

static void prepare_test(const char *exp_result_file)
{
    DBG_START_TEST();

    f_exp_lastchange = ixmlLoadDocument(exp_result_file);
    CU_ASSERT_FATAL(f_exp_lastchange != NULL);
}

static void wait_for_update(void)
{
    int err;
    static struct timespec t;

    (void) timespec_getrel(&t, 0, LCC_TIMEOUT_NS);

    err = sem_timedwait(&f_sem, &t);
    CU_ASSERT(err == 0);

    ixmlDocument_free(f_exp_lastchange);
}

/* Initialises SRS ready for tests. */
static int init_tests(void)
{
    int rc = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        mock_ssm_upnp_init();

        f_exp_lastchange = NULL;

        if (sem_init(&f_sem, 0, 0u) == 0)
        {
            if (mock_SSM_registerStateVarListener("X_NDS_LastConflictChange",
                                                  lastchange_cb,
                                                  NULL) == 0)
            {
                mock_ssm_upnp_start_stop(true);

                if (UMS_Init(NULL) == UMS_STATUS_OK)
                {
                    if (UMS_SRS_Init() == UMS_SRS_STATUS_OK)
                    {
                        /* Prepare for first initialisation test */
                        f_exp_lastchange = ixmlLoadDocument(RES("lcc_update_on_init.xml"));

                        if (f_exp_lastchange != NULL)
                        {
                            if (UMS_SRS_StartService() == UMS_SRS_STATUS_OK)
                            {
                                rc = 0;
                            }
                        }

                        if (rc == 1)
                        {
                            (void)UMS_SRS_Term();
                        }
                    }

                    if (rc == 1)
                    {
                        (void)UMS_Term();
                    }
                }
            }
        }

        if (rc == 1)
        {
            mock_ssm_upnp_start_stop(false);

            mock_ssm_upnp_term();
        }
    }

    return rc;
}

/* Terminates CDS, SRS and CAT mocks. */
static int term_tests(void)
{
    int rc = 0;

    if (UMS_SRS_StopService() != UMS_SRS_STATUS_OK)
    {
        rc = 1;
    }

    if (UMS_SRS_Term() != UMS_SRS_STATUS_OK)
    {
        rc = 1;
    }

    if (UMS_Term() != UMS_STATUS_OK)
    {
        rc = 1;
    }

    mock_ssm_upnp_start_stop(false);

    mock_ssm_upnp_term();

    return rc;
}

/* Tests UMS BM interfaces for invalid parameters */
static void test_valid_params(void)
{
    SYSTEM_STATUS status;
    uint32_t list[2];

    status = UMS_BM_LCC_ImmDiskCnfAdd(123u, 456u, list, 0u, NULL, 0u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);

    status = UMS_BM_LCC_ImmDiskCnfAdd(123u, 456u, NULL, 3u, NULL, 0u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);

    status = UMS_BM_LCC_ImmDiskCnfAdd(123u, 456u, NULL, 0u, list, 0u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);

    status = UMS_BM_LCC_ImmDiskCnfAdd(123u, 456u, NULL, 0u, NULL, 3u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);

    status = UMS_BM_LCC_ImmDiskCnfAdd(123u, 456u, NULL, 0u, NULL, 0u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);


    status = UMS_BM_LCC_ImmDiskCnfUpd(123u, 456u, list, 0u, NULL, 0u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);

    status = UMS_BM_LCC_ImmDiskCnfUpd(123u, 456u, NULL, 3u, NULL, 0u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);

    status = UMS_BM_LCC_ImmDiskCnfUpd(123u, 456u, NULL, 0u, list, 0u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);

    status = UMS_BM_LCC_ImmDiskCnfUpd(123u, 456u, NULL, 0u, NULL, 3u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);

    status = UMS_BM_LCC_ImmDiskCnfUpd(123u, 456u, NULL, 0u, NULL, 0u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);


    status = UMS_BM_LCC_TunerCnfChange(UMS_BM_LCC_TUNER_UNDEF, 100u, 123u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);

    status = UMS_BM_LCC_TunerCnfChange(UMS_BM_LCC_TUNER_LASTVALUE, 100u, 123u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_INVALID_PARAMETER);
}

static void test_update_on_init(void)
{
    DBG_START_TEST();

    /* preparation is done in init_tests() */
    wait_for_update();
}

static void test_bt_tuner_cnf_add(void)
{
    SYSTEM_STATUS status;

    prepare_test(RES("lcc_bt_tuner_add.xml"));

    status = UMS_BM_LCC_TunerCnfChange(UMS_BM_LCC_TUNER_BT_ADD, 1u, 0x456u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_OK);

    wait_for_update();
}

static void test_bt_tuner_cnf_upd(void)
{
    SYSTEM_STATUS status;

    prepare_test(RES("lcc_bt_tuner_upd.xml"));

    status = UMS_BM_LCC_TunerCnfChange(UMS_BM_LCC_TUNER_BT_UPD, 10u, 0x276u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_OK);

    wait_for_update();
}

static void test_bt_tuner_cnf_rem(void)
{
    SYSTEM_STATUS status;

    prepare_test(RES("lcc_bt_tuner_rem.xml"));

    status = UMS_BM_LCC_TunerCnfChange(UMS_BM_LCC_TUNER_BT_REM, 101u, 0x1357u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_OK);

    wait_for_update();
}

static void test_imm_tuner_cnf_add(void)
{
    SYSTEM_STATUS status;

    prepare_test(RES("lcc_imm_tuner_add.xml"));

    status = UMS_BM_LCC_TunerCnfChange(UMS_BM_LCC_TUNER_IMM_ADD, 5u, 0x298u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_OK);

    wait_for_update();
}

static void test_imm_tuner_cnf_upd(void)
{
    SYSTEM_STATUS status;

    prepare_test(RES("lcc_imm_tuner_upd.xml"));

    status = UMS_BM_LCC_TunerCnfChange(UMS_BM_LCC_TUNER_IMM_UPD, 1704u, 0x276u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_OK);

    wait_for_update();
}

static void test_imm_tuner_cnf_rem(void)
{
    SYSTEM_STATUS status;

    prepare_test(RES("lcc_imm_tuner_rem.xml"));

    status = UMS_BM_LCC_TunerCnfChange(UMS_BM_LCC_TUNER_IMM_REM, 555u, 0x2222u);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_OK);

    wait_for_update();
}

static void test_imm_disk_cnf_add(void)
{
    SYSTEM_STATUS status;
    uint32_t warn_list[] = {0x10, 0x20, 0x30};
    uint32_t sugg_list[] = {0x40, 0x50};
    prepare_test(RES("lcc_imm_disk_add.xml"));

    status = UMS_BM_LCC_ImmDiskCnfAdd(50u, 0x2468,
                                      warn_list, ARRAY_SIZE(warn_list),
                                      sugg_list, ARRAY_SIZE(sugg_list));
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_OK);

    wait_for_update();
}

static void test_imm_disk_cnf_upd(void)
{
    SYSTEM_STATUS status;
    uint32_t warn_list[] = {0x11, 0x22, 0x33, 0x44};
    uint32_t sugg_list[] = {0x55, 0x66, 0x77};
    prepare_test(RES("lcc_imm_disk_upd.xml"));

    status = UMS_BM_LCC_ImmDiskCnfUpd(570u, 0x1289,
                                      warn_list, ARRAY_SIZE(warn_list),
                                      sugg_list, ARRAY_SIZE(sugg_list));
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_OK);

    wait_for_update();
}

static void test_imm_disk_cnf_rem(void)
{
    SYSTEM_STATUS status;
    prepare_test(RES("lcc_imm_disk_rem.xml"));

    status = UMS_BM_LCC_ImmDiskCnfRem(1000u, 0x8888);
    CU_ASSERT_EQUAL(status, UMS_BM_STATUS_OK);

    wait_for_update();
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_srs_last_conflict_change_tests[] =
{
    { "Test update sent on initialisation", test_update_on_init },
    { "Test booking timer tuner conflict add", test_bt_tuner_cnf_add },
    { "Test booking timer tuner conflict update", test_bt_tuner_cnf_upd },
    { "Test booking timer tuner conflict remove", test_bt_tuner_cnf_rem },
    { "Test imminent tuner conflict add", test_imm_tuner_cnf_add },
    { "Test imminent tuner conflicts update", test_imm_tuner_cnf_upd },
    { "Test imminent tuner conflicts remove", test_imm_tuner_cnf_rem },
    { "Test imminent disk conflict add", test_imm_disk_cnf_add },
    { "Test imminent disk conflict update", test_imm_disk_cnf_upd },
    { "Test imminent disk conflict remove", test_imm_disk_cnf_rem },
    { "Test parameter validation", test_valid_params },

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo srs_last_conflict_change =
{
    "SRS LastConflictChange tests",
    init_tests,
    term_tests,
    f_srs_last_conflict_change_tests
};

