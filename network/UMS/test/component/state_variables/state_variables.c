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
#include <time.h>

#include "system_common.h"
#include "ums.h"

#include "CUnit.h"

#include "ums_c_test_callbacks.h"
#include "ums_c_mock.h"

#include "ssm_upnp_mock.h"

#include "semaphore.h"

#include "ums_test.h"
#include "profile_cfg.h"
#include "action_utils.h"
#include "cds_action_support.h"
#include "compare_utils.h"
#include "browse_utils.h"
#include "timeutils.h"

#define RES(x) RESOURCE_ROOT "state_variables/" x

#define VENDOR_ST_VAR_NAME "X_NDS_VENDOR_ST_VAR"
#define STATEVAR_VALUE_SIZE (128u)

#define UPNP_ACTION_SUCCESS (0u)

struct st_var_priv
{
    sem_t sem;
    char value[STATEVAR_VALUE_SIZE];
    bool in_use;
};

static struct st_var_priv f_sys_id_update_priv;
static struct st_var_priv f_cont_id_update_priv;
static struct st_var_priv f_vendor_st_var_update_priv;

static const char *f_esc_map[] = { "GetSystemUpdateID" };

static void test_st_var_cb(const char *value, void *priv)
{
    struct st_var_priv *st_priv = priv;
    struct st_var_priv *sys_id_exp_priv = &f_sys_id_update_priv;
    struct st_var_priv *cont_id_exp_priv = &f_cont_id_update_priv;
    struct st_var_priv *vendor_st_var_exp_priv = &f_vendor_st_var_update_priv;

    if (st_priv->in_use == true)
    {
        if (st_priv == sys_id_exp_priv)
        {
            strncpy(sys_id_exp_priv->value, value, STATEVAR_VALUE_SIZE);
        }
        else if (st_priv == cont_id_exp_priv)
        {
            strncpy(cont_id_exp_priv->value, value, STATEVAR_VALUE_SIZE);
        }
        else if (st_priv == vendor_st_var_exp_priv)
        {
            strncpy(vendor_st_var_exp_priv->value, value, STATEVAR_VALUE_SIZE);
        }
        else
        {
            CU_FAIL("Invalid priv passed in test_st_var_cb");
        }
        (void)sem_post(&st_priv->sem);
    }
}

/* registers the state variables with SSM mock to receive the callbacks
   on update */
static int register_st_vars_with_mock(void)
{
    int rc = 0;

    memset(&f_cont_id_update_priv, 0 ,
           sizeof(f_cont_id_update_priv));

    (void)sem_init(&f_cont_id_update_priv.sem, 0, 0u);

    if (mock_SSM_registerStateVarListener("ContainerUpdateIDs",
                                     test_st_var_cb,
                                     (void *)&f_cont_id_update_priv) != 0)
    {
        rc = 1;
    }

    memset(&f_sys_id_update_priv, 0 ,
           sizeof(f_sys_id_update_priv));

    (void)sem_init(&f_sys_id_update_priv.sem, 0, 0u);

    if (mock_SSM_registerStateVarListener("SystemUpdateID",
                                     test_st_var_cb,
                                     (void *)&f_sys_id_update_priv) != 0)
    {
        rc = 1;
    }

    memset(&f_vendor_st_var_update_priv, 0 ,
           sizeof(f_vendor_st_var_update_priv));

    (void)sem_init(&f_vendor_st_var_update_priv.sem, 0, 0u);

    if (mock_SSM_registerStateVarListener(VENDOR_ST_VAR_NAME,
                                     test_st_var_cb,
                                     (void *)&f_vendor_st_var_update_priv) != 0)
    {
        rc = 1;
    }

    return rc;
}

/* Unregisters the state variables registered with mock SSM  */
static int unregister_st_vars_with_mock(void)
{
    int rc = 0;

    memset(&f_cont_id_update_priv, 0 ,
           sizeof(f_cont_id_update_priv));

    (void)sem_destroy(&f_cont_id_update_priv.sem);

    if (mock_SSM_unregisterStateVarListener("ContainerUpdateIDs") != 0)
    {
        rc = 1;
    }

    memset(&f_sys_id_update_priv, 0 ,
           sizeof(f_sys_id_update_priv));

    (void)sem_destroy(&f_sys_id_update_priv.sem);

    if (mock_SSM_unregisterStateVarListener("SystemUpdateID") != 0)
    {
        rc = 1;
    }

    memset(&f_vendor_st_var_update_priv, 0 ,
           sizeof(f_vendor_st_var_update_priv));

    (void)sem_destroy(&f_vendor_st_var_update_priv.sem);

    if (mock_SSM_unregisterStateVarListener(VENDOR_ST_VAR_NAME) != 0)
    {
        rc = 1;
    }

    return rc;
}

/* Initialises the test suite */
static int init_state_vars(void)
{
    int rc;

    DBG_START_SUITE();

    rc = set_profile(DEFAULT_CFG);

    if (rc == 0)
    {
        mock_ssm_upnp_init();

        mock_ssm_upnp_start_stop(true);

        if (rc == 0)
        {
            rc = TH_PrepareUmsCDSConfig(RES("state_vars_config.xml"), NULL);

            if (rc == 0)
            {
                if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
                {
                    rc = register_st_vars_with_mock();
                }
                else
                {
                    rc = 1;
                    TH_CleanupUmsCDSConfig();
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

/* Terminates the test suite */
static int term_state_vars(void)
{
    int rc = 0;

    if (unregister_st_vars_with_mock() != 0)
    {
        rc = 1;
    }

    if (UMS_CDS_StopService() != UMS_CDS_STATUS_OK)
    {
        rc = 1;
    }

    TH_CleanupUmsCDSConfig();

    /* This suite isn't using a db file but this checks that all resources
     * allocated via callbacks have been freed. */
    rc = TH_CleanupUmsCDSDb();

    mock_ssm_upnp_start_stop(false);

    mock_ssm_upnp_term();

    return rc;
}

static bool execute_st_var_update_test(const char *st_var_name,
                                       uint32_t cont_id,
                                       bool test_sys_update_id,
                                       bool test_cont_update_id,
                                       bool is_vendor_specific)
{
    bool retval = false;
    SYSTEM_STATUS status;

    if (test_cont_update_id == true)
    {
        status = UMS_CDS_ContainerUpdate(cont_id);
    }
    else if (test_sys_update_id == true)
    {
        UMS_CDS_SystemUpdate();
        status = UMS_CDS_STATUS_OK;
    }
    else
    {
        TH_SetStVarValues(cont_id , (void *)&f_vendor_st_var_update_priv);
        status = UMS_CDS_VendorStVarUpdate(cont_id, st_var_name,
                                           (void *)&f_vendor_st_var_update_priv);
    }

    if (status != UMS_CDS_STATUS_OK)
    {
        CU_FAIL("UMS_CDS_NotifySystemUpdate call failed ");

    }
    else
    {
        struct timespec t = {0, 0};

        if (test_sys_update_id == true)
        {
            (void)timespec_getrel(&t, 3, 0);

            if (sem_timedwait(&f_sys_id_update_priv.sem, &t) != 0)
            {
                CU_FAIL("Sys Update Id Semaphore Timeout ");
                retval = false;
            }
            else
            {
               if (f_sys_id_update_priv.value[0] != 0)
               {
                   retval = true;
               }
            }
        }

        if (test_cont_update_id == true)
        {
            (void)timespec_getrel(&t, 3, 0);

            if (sem_timedwait(&f_cont_id_update_priv.sem, &t) != 0)
            {
                CU_FAIL("Cont Update Id Semaphore Timeout ");
                retval = false;
            }
            else
            {
               if (f_cont_id_update_priv.value[0] != 0)
               {
                   retval = true;
               }
            }
        }

        if (is_vendor_specific == true)
        {
            (void)timespec_getrel(&t, 3, 0);

            if (sem_timedwait(&f_vendor_st_var_update_priv.sem, &t) != 0)
            {
                CU_FAIL("Vendor St var Semaphore Timeout ");
                retval = false;
            }
            else
            {
                char *st_var = TH_GetStVarValue();
                retval = true;

                if (strcmp(st_var, f_vendor_st_var_update_priv.value) != 0)
                {
                    CU_FAIL("State Variable value doesn't match expected");
                    retval = false;
                }
            }
        }
    }
    return retval;
}

static void test_container_id_update(void)
{
    bool result;

    DBG_START_TEST();

    memset(f_cont_id_update_priv.value, 0 , STATEVAR_VALUE_SIZE);
    f_cont_id_update_priv.in_use = true;

    result = execute_st_var_update_test("ContainerUpdateIDs", /* St-Var name */
                                        1u,                   /* Container - Id */
                                        false,                /* Test SystemUpdateId */
                                        true,                 /* Test ContainerUpdateId */
                                        false);               /* Is Vendor Specific */
    CU_ASSERT_EQUAL(result, true);

    f_cont_id_update_priv.in_use = false;
}

static void test_system_id_update(void)
{
    bool result;

    DBG_START_TEST();

    memset(f_sys_id_update_priv.value, 0 , STATEVAR_VALUE_SIZE);
    f_sys_id_update_priv.in_use = true;

    result = execute_st_var_update_test("SystemUpdateID",             /* St-Var name */
                                        UMS_CDS_INVALID_CONTAINER_ID, /* Container Id */
                                        true,                         /* test SystemUpdateId */
                                        false,                        /* test ContainerUpdateId */
                                        false);                       /* Is Vendor Specific */

    CU_ASSERT_EQUAL(result, true);

    f_sys_id_update_priv.in_use = false;
}

static void test_system_cont_id_update(void)
{
    bool result;

    DBG_START_TEST();

    memset(f_cont_id_update_priv.value, 0 , STATEVAR_VALUE_SIZE);
    memset(f_sys_id_update_priv.value, 0 , STATEVAR_VALUE_SIZE);
    f_sys_id_update_priv.in_use = true;
    f_cont_id_update_priv.in_use = true;

    result = execute_st_var_update_test("ContainerUpdateIds", /* St-var name */
                                        1u,                   /* Container Id */
                                        true,                 /* test SystemUpdateId */
                                        true,                 /* test ContainerUpdateId */
                                        false);               /* Is Vendor Specific */

    CU_ASSERT_EQUAL(result, true);

    f_sys_id_update_priv.in_use = false;
    f_cont_id_update_priv.in_use = false;
}

static void test_vendor_st_var_update(void)
{
    bool result;

    DBG_START_TEST();

    memset(f_cont_id_update_priv.value, 0 , STATEVAR_VALUE_SIZE);
    memset(f_sys_id_update_priv.value, 0 , STATEVAR_VALUE_SIZE);
    memset(f_vendor_st_var_update_priv.value, 0 , STATEVAR_VALUE_SIZE);
    f_sys_id_update_priv.in_use = true;
    f_cont_id_update_priv.in_use = true;
    f_vendor_st_var_update_priv.in_use = true;

    result = execute_st_var_update_test(VENDOR_ST_VAR_NAME, /* St-var name */
                                        1u,                 /* Container Id */
                                        true,               /* test SystemUpdateId */
                                        true,               /* test ContainerUpdateId */
                                        true);              /* Is Vendor Specific */
    CU_ASSERT_EQUAL(result, true);

    f_sys_id_update_priv.in_use = false;
    f_cont_id_update_priv.in_use = false;
    f_vendor_st_var_update_priv.in_use = false;
}

static void test_get_system_update_id(void)
{
    IXML_Document *request_doc;
    IXML_Document *response;
    int32_t upnp_err;
    SYSTEM_STATUS status;
    struct testdata t_resp;
    int err;

    DBG_START_TEST();

    request_doc = TH_ConstructGenericReq("GetSystemUpdateID", 2u);

    err = TH_GetRespTD("state_variables",
                       "GetSystemUpdateId",
                       "GetSystemUpdateID",
                       &t_resp,
                       f_esc_map,
                       ARRAY_SIZE(f_esc_map));

    if (request_doc == NULL)
    {
        CU_FAIL("TH_ConstructGenericReq failed");
    }
    else if (err != 0)
    {
        CU_FAIL("TH_GetRespTD failed");
    }
    else
    {
        IXML_Node *request;

        request = ixmlNode_getFirstChild((IXML_Node *)request_doc);

        status = mock_UMS_AsyncAction("GetSystemUpdateID", (IXML_Node *)request,
                                      &response, &upnp_err);

        if (!SYSTEM_STATUS_IS_OK(status))
        {
            CU_FAIL("mock_UMS_AsyncAction() FAILED");
        }
        else
        {
            if (upnp_err != UPNP_ACTION_SUCCESS)
            {
                CU_FAIL("Didn't get expected UPnP error");
            }
            else
            {
                IXML_Node *result_node = ixmlNode_getFirstChild(
                                                            (IXML_Node *)response);
                if (result_node == NULL)
                {
                    CU_FAIL("result_node == NULL");
                }
                else if(compareNodes_debug("state_variables", "GetSystemUpdateId",
                                      result_node, t_resp.node) != 0)
                {
                    CU_FAIL("Unexpected response");
                }

                TH_FreeTD(&t_resp);
            }
        }
    }

    ixmlDocument_free(request_doc);
}

static void test_get_ext_cont_update_id(void)
{
    bool result;
    struct UMS_CDS_ExtContainerUpdate ext_cont_updates[3] =
        {
            {U("\\Home\\Albums"), 45u},
            {U("\\Home\\Photos"), 12345u},
            {U("\\Home\\Video\\Movies"), 275u}
        };

    DBG_START_TEST();

    memset(f_cont_id_update_priv.value, 0 , STATEVAR_VALUE_SIZE);
    f_cont_id_update_priv.in_use = true;

    TH_SetExtContUpdateParams(ext_cont_updates,
                              ARRAY_SIZE(ext_cont_updates),
                              UMS_CDS_CB_STATUS_OK);

    result = execute_st_var_update_test("ContainerUpdateIDs", /* St-Var name */
                                        UMS_CDS_INVALID_CONTAINER_ID, /* External containers */
                                        false,                /* Test SystemUpdateId */
                                        true,                 /* Test ContainerUpdateId */
                                        false);               /* Is Vendor Specific */
    CU_ASSERT_EQUAL(result, true);

    if (result == true)
    {
        CU_ASSERT(strcmp(f_cont_id_update_priv.value,
                        "\\Home\\Albums,45,\\Home\\Photos,12345,\\Home\\Video\\Movies,275") == 0);
    }

    TH_SetExtContUpdateParams(NULL,
                              0u,
                              UMS_CDS_CB_STATUS_OK);

    f_cont_id_update_priv.in_use = false;
}

static void test_reg_and_ext_cont_update_id(void)
{
    bool result;
    struct UMS_CDS_ExtContainerUpdate ext_cont_updates[2] =
        {
            {U("\\Home\\Albums"), 45u},
            {U("\\Home\\Photos"), 12345u}
        };

    DBG_START_TEST();

    memset(f_cont_id_update_priv.value, 0 , STATEVAR_VALUE_SIZE);
    f_cont_id_update_priv.in_use = true;

    TH_SetExtContUpdateParams(ext_cont_updates,
                              ARRAY_SIZE(ext_cont_updates),
                              UMS_CDS_CB_STATUS_OK);

    result = execute_st_var_update_test("ContainerUpdateIDs", /* St-Var name */
                                        1u,                   /* Container - Id */
                                        false,                /* Test SystemUpdateId */
                                        true,                 /* Test ContainerUpdateId */
                                        false);               /* Is Vendor Specific */
    CU_ASSERT_EQUAL(result, true);

    if (result == true)
    {
        CU_ASSERT(strcmp(f_cont_id_update_priv.value,
                        "\\Home\\Albums,45,\\Home\\Photos,12345,1,4") == 0);
    }

    TH_SetExtContUpdateParams(NULL,
                              0u,
                              UMS_CDS_CB_STATUS_OK);

    f_cont_id_update_priv.in_use = false;
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_state_vars_tests[] =
{
    {"Test ContainerID Update Id only ", test_container_id_update},
    {"Test SystemID Update Id only ", test_system_id_update},
    {"Test Both SystemID Update Id and Cont Update Id", test_system_cont_id_update},
    {"Test Vendor St-Var Update", test_vendor_st_var_update},
    {"Test getting SystemUpdateID", test_get_system_update_id},
    {"Test external container update ids", test_get_ext_cont_update_id},
    {"Test register and external container update ids", test_reg_and_ext_cont_update_id},
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo state_variables =
{
    "State Variables tests",
    init_state_vars,
    term_state_vars,
    f_state_vars_tests
};

