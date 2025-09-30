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
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "system_common.h"

#include "CUnit.h"
#include "ums_test.h"
#include "profile_cfg.h"

#include "ums.h"
#include "ums_common.h"
#include "ums_cds.h"
#include "ums_cds_callbacks.h"
#include "cds_st_vars.h"
#include "ssm_upnp_mock.h"

ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
static void *MAGIC_NUM_1 = (void *)0xabcd;
ALLOW_CAST_BETWEEN_PTR_AND_UINT32()
static void *MAGIC_NUM_2 = (void *)0xbadaa;

static const uint32_t CONTAINER_ID = 1u;
static const uint32_t UPDATE_ID_1 = 100u;
static const uint32_t UPDATE_ID_2 = 200u;

static char *test_string_1 = "Test String 1";
static char *test_string_2 = "Test String 2";

static bool buffer_1_alloc = false;
static bool buffer_2_alloc = false;

static bool update_fn_called = false;

static void reset_bools(void)
{
    buffer_1_alloc = false;
    buffer_2_alloc = false;

    update_fn_called = false;
}

static void get_cb(void* priv, char **buffer)
{
    NON_CONST(priv);

    if (priv == MAGIC_NUM_1)
    {
        *buffer = test_string_1;
        buffer_1_alloc = true;
    }
    else if (priv == MAGIC_NUM_2)
    {
        *buffer = test_string_2;
        buffer_2_alloc = true;
    }
    else
    {
        CU_FAIL("Private data not recognised");
    }
}

static void free_cb(void* priv, char *buffer)
{
    NON_CONST(priv);
    NON_CONST(buffer);

    if (priv == MAGIC_NUM_1)
    {
        CU_ASSERT(test_string_1 == buffer);
        buffer_1_alloc = false;
    }
    else if (priv == MAGIC_NUM_2)
    {
        CU_ASSERT(test_string_2 == buffer);
        buffer_2_alloc = false;
    }
    else
    {
        CU_FAIL("Private data not recognised");
    }
}

static void update_cb(void *priv,
                      uint32_t system_update_id,
                      uint32_t container_id,
                      uint32_t cont_update_id,
                      void *st_var_priv)
{
    NON_CONST(priv);
    NON_CONST(st_var_priv);

    if (priv == MAGIC_NUM_1)
    {
        CU_ASSERT(system_update_id == (uint32_t)UPDATE_ID_1);
        CU_ASSERT(container_id == (uint32_t)CONTAINER_ID);
        CU_ASSERT(cont_update_id == (uint32_t)UPDATE_ID_2);
        CU_ASSERT(st_var_priv == MAGIC_NUM_2);
        update_fn_called = true;
    }
    else
    {
        CU_FAIL("Private data not recognised");
    }
}

static int st_vars_init(void)
{
    int rc = 1;

    if (set_profile(DEFAULT_CFG) == 0)
    {
        mock_ssm_upnp_init();

        if (UMS_Init(NULL) == UMS_STATUS_OK)
        {
            if (UMS_CDS_Init(NULL) == UMS_CDS_STATUS_OK)
            {
                /* just testing initiailisation, so terminate the test
                 * initialisation before continuing */
                UMS_CDSS_STVAR_Term();

                rc = 0;
            }
            else
            {
                (void)UMS_CDS_Term();
            }
        }

        if (rc == 1)
        {
            mock_ssm_upnp_term();
        }
    }

    return rc;
}

static int st_vars_term(void)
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

static void test_init_st_vars(void)
{
    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(5u)));

    UMS_CDSS_STVAR_Term();
}

static void test_register_st_var(void)
{
    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(5u)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_registerStVar("testStateVar1",
                                                               MAGIC_NUM_1,
                                                               get_cb,
                                                               free_cb,
                                                               update_cb)));

    UMS_CDSS_STVAR_Term();
}

static void test_register_st_vars(void)
{
    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(5u)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                    UMS_CDSS_STVAR_registerStVar("testStateVar1",
                                                 MAGIC_NUM_1,
                                                 get_cb,
                                                 free_cb,
                                                 update_cb)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                    UMS_CDSS_STVAR_registerStVar("testStateVar2",
                                                 MAGIC_NUM_2,
                                                 get_cb,
                                                 free_cb,
                                                 update_cb)));
    UMS_CDSS_STVAR_Term();
}

static void test_get_state_var_list(void)
{
    char *name_list[2];
    char *value_list[2];
    uint32_t num_vars;

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(5u)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                     UMS_CDSS_STVAR_registerStVar("testStateVar1",
                                                  MAGIC_NUM_1,
                                                  get_cb,
                                                  free_cb,
                                                  update_cb)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                     UMS_CDSS_STVAR_registerStVar("testStateVar2",
                                                  MAGIC_NUM_2,
                                                  get_cb,
                                                  free_cb,
                                                  update_cb)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                    UMS_CDSS_STVAR_getStateVarList(ARRAY_SIZE(name_list),
                                                   name_list,
                                                   value_list,
                                                   &num_vars)));

    CU_ASSERT(num_vars == 2u);

    CU_ASSERT(strncmp(name_list[0], "testStateVar1", UMS_CDS_MAX_SV_NAME_BUFSIZE) == 0);
    CU_ASSERT(strncmp(value_list[0], test_string_1, strlen(test_string_1) + 1u) == 0);
    CU_ASSERT(buffer_1_alloc ==  true);
    CU_ASSERT(strncmp(name_list[1], "testStateVar2", UMS_CDS_MAX_SV_NAME_BUFSIZE) == 0);
    CU_ASSERT(strncmp(value_list[1], test_string_2, strlen(test_string_2) + 1u) == 0);
    CU_ASSERT(buffer_2_alloc ==  true);

    UMS_CDSS_STVAR_freeStateVars((const char**)name_list, value_list, num_vars);

    CU_ASSERT(buffer_1_alloc == false);
    CU_ASSERT(buffer_2_alloc == false);

    UMS_CDSS_STVAR_Term();
}

static void test_update_state_var(void)
{
    reset_bools();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(5u)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                     UMS_CDSS_STVAR_registerStVar("testStateVar1",
                                                  MAGIC_NUM_1,
                                                  get_cb,
                                                  free_cb,
                                                  update_cb)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                     UMS_CDSS_STVAR_registerStVar("testStateVar2",
                                                  MAGIC_NUM_2,
                                                  get_cb,
                                                  free_cb,
                                                  update_cb)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                    UMS_CDSS_STVAR_stateVarUpdated("testStateVar1",
                                                   UPDATE_ID_1,
                                                   CONTAINER_ID,
                                                   UPDATE_ID_2,
                                                   MAGIC_NUM_2)));

    CU_ASSERT(update_fn_called == true);

    UMS_CDSS_STVAR_Term();
}

static void fail_init_st_vars(void)
{
    CU_ASSERT(!SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(0u)));
}

static void fail_register_st_var_too_short(void)
{
    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(5u)));

    CU_ASSERT(!SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_registerStVar("",
                                                                MAGIC_NUM_1,
                                                                get_cb,
                                                                free_cb,
                                                                update_cb)));

    UMS_CDSS_STVAR_Term();
}

static void fail_register_st_var_no_get_cb(void)
{
    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(5u)));

    CU_ASSERT(!SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_registerStVar("testStateVar1",
                                                                MAGIC_NUM_1,
                                                                NULL,
                                                                free_cb,
                                                                update_cb)));

    UMS_CDSS_STVAR_Term();
}

static void fail_register_st_var_too_long(void)
{
    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(5u)));

    CU_ASSERT(!SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_registerStVar(
                                  "StateVariableNameIsLongerThanThirtyTwoBytes",
                                  MAGIC_NUM_1,
                                  get_cb,
                                  free_cb,
                                  update_cb)));

    UMS_CDSS_STVAR_Term();
}

static void test_register_st_var_duplicate(void)
{
    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(5u)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                    UMS_CDSS_STVAR_registerStVar("testStateVar1",
                                                 MAGIC_NUM_1,
                                                 get_cb,
                                                 free_cb,
                                                 update_cb)));

    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
                    UMS_CDSS_STVAR_registerStVar("testStateVar1",
                                                 MAGIC_NUM_2,
                                                 get_cb,
                                                 free_cb,
                                                 update_cb)));
    UMS_CDSS_STVAR_Term();
}


static void fail_get_state_var_list(void)
{
    char *name_list[1];
    char *value_list[1];
    uint32_t num_vars;

    reset_bools();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(2u)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                     UMS_CDSS_STVAR_registerStVar("testStateVar1",
                                                  MAGIC_NUM_1,
                                                  get_cb,
                                                  free_cb,
                                                  update_cb)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                     UMS_CDSS_STVAR_registerStVar("testStateVar2",
                                                  MAGIC_NUM_2,
                                                  get_cb,
                                                  free_cb,
                                                  update_cb)));

    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
                    UMS_CDSS_STVAR_getStateVarList(ARRAY_SIZE(name_list),
                                                   name_list,
                                                   value_list,
                                                   &num_vars)));

    UMS_CDSS_STVAR_freeStateVars((const char**)name_list, value_list, num_vars);

    UMS_CDSS_STVAR_Term();
}

static void fail_update_state_var(void)
{
    reset_bools();

    CU_ASSERT_FATAL(SYSTEM_STATUS_IS_OK(UMS_CDSS_STVAR_Init(5u)));

    CU_ASSERT(SYSTEM_STATUS_IS_OK(
                     UMS_CDSS_STVAR_registerStVar("testStateVar1",
                                                  MAGIC_NUM_1,
                                                  get_cb,
                                                  free_cb,
                                                  update_cb)));

    CU_ASSERT(!SYSTEM_STATUS_IS_OK(
                    UMS_CDSS_STVAR_stateVarUpdated("DoesNotExist",
                                                   UPDATE_ID_1,
                                                   CONTAINER_ID,
                                                   UPDATE_ID_2,
                                                   MAGIC_NUM_2)));

    CU_ASSERT(update_fn_called == false);

    UMS_CDSS_STVAR_Term();
}

struct CU_TestInfo st_var_tests[] =
{
    { "Test init state variable",               test_init_st_vars },
    { "Test register state variable",           test_register_st_var },
    { "Test register state variables",          test_register_st_vars },
    { "Test get state variable list",           test_get_state_var_list },
    { "Test update state variable",             test_update_state_var },

    { "Fail init state variable",               fail_init_st_vars },
    { "Fail register state var, name too short",fail_register_st_var_too_short },
    { "Fail register state var, name too long", fail_register_st_var_too_long },
    { "Fail register state var, no get callback",fail_register_st_var_no_get_cb },
    { "Fail register duplicate state var",      test_register_st_var_duplicate },
    { "Fail get state var list (too short)",    fail_get_state_var_list },
    { "Fail to update unregistered state variable", fail_update_state_var },

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo st_vars =
{
    "State Variable tests",
    st_vars_init,
    st_vars_term,
    st_var_tests
};

