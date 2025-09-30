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
 * File :        srs_vendor_st_var.c
 * Description : This file contains the SRS vendor state variable test suite.
 *
 *
 */

#include <semaphore.h>

#include "ums_srs.h"

#include "system_common.h"
#include "ums.h"

#include "CUnit.h"

#include "profile_cfg.h"
#include "timeutils.h"
#include "ums_test.h"
#include "ssm_upnp_mock.h"
#include "mock_cat.h"

#include "ums.h"
#include "ums_cat.h"


/* vendor state variable names */
#define SRS_VENDOR_ST_VAR_NAME_1 "X_NDS_SRS_VENDOR_ST_VAR_ONE"
#define SRS_VENDOR_ST_VAR_NAME_2 "X_NDS_SRS_VENDOR_ST_VAR_TWO"

/* Timeout tests at 400ms */
#define ST_VAR_TIMEOUT 400000000

/* Semaphores posted when state variable is updated by SSM mock */
static sem_t f_sem1;
static sem_t f_sem2;

/* Private data passed in when registering vendor state variables */
static const char *f_st_var_reg_priv_1 = "PRIVATE_ONE";
static const char *f_st_var_reg_priv_2 = "PRIVATE_TWO";

/* Holds the state variable update */
static char f_st_var_update1[50];
static char f_st_var_update2[50];

/* Expected value of private data associated with update */
static void *f_exp_upd_priv1 = NULL;
static void *f_exp_upd_priv2 = NULL;

/* Expected value of StateUpdateID for update */
static uint32_t f_exp_state_update_id = 0u;

/* Expected value of private data that was registered with state variable */
static void *f_exp_reg_priv1 = NULL;
static void *f_exp_reg_priv2 = NULL;

/* Set to true if init callback invoked */
static bool f_init_st_var_1 = false;
static bool f_init_st_var_2 = false;

/* Callback to get buffer containing updated value of vendor state variable */
static void getStVar1(void *priv, char **buffer)
{
    CU_ASSERT_EQUAL(priv, f_exp_reg_priv1);

    *buffer = f_st_var_update1;
}

/* Callback to get buffer containing updated value of vendor state variable */
static void getStVar2(void *priv, char **buffer)
{
    CU_ASSERT_EQUAL(priv, f_exp_reg_priv2);

    *buffer = f_st_var_update2;
}

/* Callback to initialise state variable */
static void initStVar1(void *priv)
{
    f_init_st_var_1 = true;
    CU_ASSERT_EQUAL(priv, f_exp_reg_priv1);
}

/* Callback to initialise state variable */
static void initStVar2(void *priv)
{
    f_init_st_var_2 = true;
    CU_ASSERT_EQUAL(priv, f_exp_reg_priv2);
}

/* Callback to free buffer containing updated value of vendor state variable */
static void freeStVar1(void *priv, char *buffer)
{
    CU_ASSERT_EQUAL(priv, f_exp_reg_priv1);
    CU_ASSERT_EQUAL(buffer, f_st_var_update1);
}

/* Callback to free buffer containing updated value of vendor state variable */
static void freeStVar2(void *priv, char *buffer)
{
    CU_ASSERT_EQUAL(priv, f_exp_reg_priv2);
    CU_ASSERT_EQUAL(buffer, f_st_var_update2);
}

/* Callback containing update to vendor state variable 1 */
static void stVarUpdate1(void *priv,
                         uint32_t state_update_id,
                         void *upd_priv)
{
    CU_ASSERT_EQUAL(priv, f_exp_reg_priv1);
    CU_ASSERT_EQUAL(state_update_id, f_exp_state_update_id);
    CU_ASSERT_EQUAL(upd_priv, f_exp_upd_priv1);

    snprintf(f_st_var_update1, sizeof(f_st_var_update1),
             "%s,%u,%s", (char *)priv, state_update_id, (char *)upd_priv);
}

/* Callback containing update to vendor state variable 2 */
static void stVarUpdate2(void *priv,
                         uint32_t state_update_id,
                         void *upd_priv)
{
    CU_ASSERT_EQUAL(priv, f_exp_reg_priv2);
    CU_ASSERT_EQUAL(state_update_id, f_exp_state_update_id);
    CU_ASSERT_EQUAL(upd_priv, f_exp_upd_priv2);

    snprintf(f_st_var_update2, sizeof(f_st_var_update2),
             "%s,%u,%s", (char *)priv, state_update_id, (char *)upd_priv);
}

/* Callback from SSM mock that indicates state variable has been updated */
static void mockStVarUpdated1(const char *value, void *priv)
{
    UNUSED(priv);

    if (value != NULL)
    {
        CU_ASSERT(strncmp(value, f_st_var_update1, sizeof(f_st_var_update1)) == 0);
    }
    else
    {
        CU_FAIL("NULL value");
    }

    (void)sem_post(&f_sem1);
}

/* Callback from SSM mock that indicates state variable has been updated */
static void mockStVarUpdated2(const char *value, void *priv)
{
    UNUSED(priv);

    if (value != NULL)
    {
        CU_ASSERT(strncmp(value, f_st_var_update2, sizeof(f_st_var_update2)) == 0);
    }
    else
    {
        CU_FAIL("NULL value");
    }

    (void)sem_post(&f_sem2);
}

/* Initialises mocks */
static int init_mocks(void)
{
    int rc = 1;

    mock_ssm_upnp_init();

    if (mock_SSM_registerStateVarListener(SRS_VENDOR_ST_VAR_NAME_1,
                                          mockStVarUpdated1,
                                          NULL) == 0)
    {
        if (mock_SSM_registerStateVarListener(SRS_VENDOR_ST_VAR_NAME_2,
                                              mockStVarUpdated2,
                                              NULL) == 0)
        {
            mock_ssm_upnp_start_stop(true);

            rc = mock_cat_init(NULL);
        }
    }

    return rc;
}

/* Terminates mocks */
static int term_mocks(void)
{
    int rc = mock_cat_term();

    mock_ssm_upnp_start_stop(false);

    mock_ssm_upnp_term();

    return rc;
}

/* Initialises SRS ready for tests. */
static int init_tests(void)
{
    int rc = 1;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (init_mocks() == 0)
        {
            if (sem_init(&f_sem1, 0, 0u) == 0)
            {
                if (sem_init(&f_sem2, 0, 0u) == 0)
                {
                    if (UMS_Init(NULL) == UMS_STATUS_OK)
                    {
                        if (UMS_SRS_Init() == UMS_SRS_STATUS_OK)
                        {
                            if (UMS_SRS_RegisterVendorStVar(SRS_VENDOR_ST_VAR_NAME_1,
                                                        (void *)f_st_var_reg_priv_1,
                                                        getStVar1,
                                                        initStVar1,
                                                        freeStVar1,
                                                        stVarUpdate1) == UMS_SRS_STATUS_OK)
                            {
                                if (UMS_SRS_RegisterVendorStVar(SRS_VENDOR_ST_VAR_NAME_2,
                                                            (void *)f_st_var_reg_priv_2,
                                                            getStVar2,
                                                            initStVar2,
                                                            freeStVar2,
                                                            stVarUpdate2) == UMS_SRS_STATUS_OK)
                                {
                                    /* store registered private data we expect to
                                     * receive in the callbacks */
                                    f_exp_reg_priv1 = (void *)f_st_var_reg_priv_1;
                                    f_exp_reg_priv2 = (void *)f_st_var_reg_priv_2;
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

            if (term_mocks() != 0)
            {
                rc = 1;
            }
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

    if (term_mocks() != 0)
    {
        rc = 1;
    }

    return rc;
}

/* Tests vendor state variable initialisation */
static void test_init_vendor_st_var(void)
{
    SYSTEM_STATUS status;
    struct timespec t;
    int err;

    DBG_START_TEST();

    f_init_st_var_1 = false;
    f_init_st_var_2 = false;

    f_st_var_update1[0] = '\0';
    f_st_var_update2[0] = '\0';

    /* start the SRS service and check that initialisation callbacks are invoked */
    status = UMS_SRS_StartService();
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_OK);

    CU_ASSERT_EQUAL(f_init_st_var_1, true);
    CU_ASSERT_EQUAL(f_init_st_var_2, true);

    /* wait for state variable updates */
    (void) timespec_getrel(&t, 0, ST_VAR_TIMEOUT);
    err = sem_timedwait(&f_sem1, &t);
    CU_ASSERT(err == 0);

    (void) timespec_getrel(&t, 0, ST_VAR_TIMEOUT);
    err = sem_timedwait(&f_sem2, &t);
    CU_ASSERT(err == 0);
}

/* Tests passing invalid values into the APIs */
static void test_vendor_st_var_api(void)
{
    SYSTEM_STATUS status;

    DBG_START_TEST();

    status = UMS_SRS_RegisterVendorStVar(NULL, NULL, getStVar1, initStVar1,
                                         freeStVar1, stVarUpdate1);
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_INVALID_PARAMETER);

    status = UMS_SRS_RegisterVendorStVar("X_NDS_TEST", NULL, NULL, initStVar1,
                                         freeStVar1, stVarUpdate1);
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_INVALID_PARAMETER);

    status = UMS_SRS_RegisterVendorStVar("X_NDS_TEST", NULL, getStVar1, initStVar1,
                                         freeStVar1, NULL);
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_INVALID_PARAMETER);

    status = UMS_SRS_RegisterVendorStVar("X_NDS_TEST", NULL, getStVar1, NULL,
                                         freeStVar1, stVarUpdate1);
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_INVALID_PARAMETER);

    status = UMS_SRS_RegisterVendorStVar("X_NDS_VERYVERYVERYVERYVERYVERYVERYLONGNAME",
                                         NULL, getStVar1, initStVar1, freeStVar1, stVarUpdate1);
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_INVALID_PARAMETER);

    status = UMS_SRS_RegisterVendorStVar("NOT_X_NDS",
                                         NULL, getStVar1, initStVar1, freeStVar1, stVarUpdate1);
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_INVALID_PARAMETER);

    status = UMS_SRS_RegisterVendorStVar(SRS_VENDOR_ST_VAR_NAME_1, NULL, getStVar1,
                                         initStVar1, freeStVar1, stVarUpdate1);
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_FAILED);

    status = UMS_SRS_VendorStVarUpdate("X_NDS_INVALID", NULL);
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_FAILED);
}

/* Tests updating a vendor state variable */
static void test_update_vendor_st_var(void)
{
    SYSTEM_STATUS status;
    struct timespec t;
    int err;
    const char *update_priv_1 = "UPDATE_PRIV_ONE";
    const char *update_priv_2 = "UPDATE_PRIV_TWO";

    DBG_START_TEST();

    /* update first vendor variable */
    f_exp_state_update_id = 1u;
    f_exp_upd_priv1 = (void *)update_priv_1;
    f_st_var_update1[0] = '\0';

    status = UMS_SRS_VendorStVarUpdate(SRS_VENDOR_ST_VAR_NAME_1, (void *)update_priv_1);
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_OK);
    (void) timespec_getrel(&t, 0, ST_VAR_TIMEOUT);
    err = sem_timedwait(&f_sem1, &t);
    CU_ASSERT(err == 0);

    /* update second vendor variable */
    f_exp_state_update_id = 2u;
    f_exp_upd_priv2 = (void *)update_priv_2;
    f_st_var_update2[0] = '\0';

    status = UMS_SRS_VendorStVarUpdate(SRS_VENDOR_ST_VAR_NAME_2, (void *)update_priv_2);
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_OK);
    (void) timespec_getrel(&t, 0, ST_VAR_TIMEOUT);
    err = sem_timedwait(&f_sem2, &t);
    CU_ASSERT(err == 0);

    /* update first vendor variable again */
    f_exp_reg_priv1 = (void *)f_st_var_reg_priv_1;
    f_exp_state_update_id = 3u;
    f_exp_upd_priv1 = (void *)update_priv_1;
    f_st_var_update1[0] = '\0';

    status = UMS_SRS_VendorStVarUpdate(SRS_VENDOR_ST_VAR_NAME_1, (void *)update_priv_1);
    CU_ASSERT_EQUAL(status, UMS_SRS_STATUS_OK);
    (void) timespec_getrel(&t, 0, ST_VAR_TIMEOUT);
    err = sem_timedwait(&f_sem1, &t);
    CU_ASSERT(err == 0);
}


/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_srs_vendor_st_var_tests[] =
{
    { "Test init vendor state variable", test_init_vendor_st_var},
    { "Test vendor state variable API", test_vendor_st_var_api},
    { "Test update vendor state variable", test_update_vendor_st_var},

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo srs_vendor_st_var =
{
    "SRS vendor state variable tests",
    init_tests,
    term_tests,
    f_srs_vendor_st_var_tests
};

