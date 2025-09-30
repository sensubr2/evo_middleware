/*

 * Copyright (c) Cisco Limited 2013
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
 * File :        transform_status_update.c
 * Description : This file contains the test suite for TransformStatus State variable updates
 *
 *
 */

#include "system_common.h"
#include "ums.h"

#include "CUnit.h"

#include "profile_cfg.h"
#include "ums_c_mock.h"
#include "ums_c_test_callbacks.h"
#include "compare_utils.h"
#include "ums_test.h"
#include "ssm_upnp_mock.h"
#include "cds_action_support.h"
#include "ums_transforms_mock.h"
#include "timeutils.h"

#include "ums_cds.h"
#include "ums_tfm.h"

/* define location of test directory/files */
#define RES(x)      RESOURCE_ROOT "transform_status_update/" x

#define UPNP_ACTION_SUCCESS                 0
#define UPNP_ACTION_FAILED                  501

struct st_var_priv
{
    sem_t sem;
    IXML_Document *value_doc;
    bool in_use;
};

static struct st_var_priv f_state_var_priv;

static void tfm_status_state_var_cb(const char *value, void *priv)
{
    struct st_var_priv *st_priv = priv;

    if (st_priv->in_use == true)
    {
        if (NULL != value)
        {
            st_priv->value_doc = ixmlParseBuffer(value);
            if (NULL == st_priv->value_doc)
            {
                CU_FAIL("ixmlParseBuffer failed !!!");
            }
        }
        (void)sem_post(&st_priv->sem);
    }
}

static int register_state_vars_with_mock(void)
{
    int ret = 0;
    f_state_var_priv.in_use = false;
    f_state_var_priv.value_doc = NULL;

    (void)sem_init(&f_state_var_priv.sem, 0, 0u);

    ret = mock_SSM_registerStateVarListener("TransformStatus",
                                            tfm_status_state_var_cb,
                                            &f_state_var_priv);

    return ret;
}

static int unregister_state_vars_with_mock(void)
{
    int ret = 0;

    if (f_state_var_priv.value_doc != NULL)
    {
        ixmlDocument_free(f_state_var_priv.value_doc);
        f_state_var_priv.value_doc = NULL;
    }
    (void)sem_destroy(&f_state_var_priv.sem);

    ret = mock_SSM_unregisterStateVarListener("TransformStatus");

    return ret;
}

static int init_tests(void)
{
    int rc = 1;
    struct UMS_TFM_Callbacks cbs;
    struct tfm_cbs_ret_status cb_status;

    DBG_START_SUITE();

    if (set_profile(DEFAULT_CFG) == 0)
    {
        mock_ssm_upnp_init();

        mock_ssm_upnp_start_stop(true);

        if (UMS_Init(NULL) == UMS_STATUS_OK)
        {
            if(UMS_CDS_Init(NULL) == UMS_CDS_STATUS_OK)
            {
                if(UMS_TFM_Init() == UMS_TFM_STATUS_OK)
                {
                    mock_tfm_gettransform_callbacks(&cbs);
                    if(UMS_TFM_RegisterCallbacks(&cbs) == UMS_TFM_STATUS_OK)
                    {
                        mock_tfm_get_cbs_ret_status_ok(&cb_status);
                        mock_tfm_set_cbs_ret_status(&cb_status);

                        if (register_state_vars_with_mock() == 0)
                        {
                            if (UMS_CDS_StartService() == UMS_CDS_STATUS_OK)
                            {
                                rc = 0;
                            }
                        }
                    }
                    if(rc == 1)
                    {
                        (void)UMS_TFM_Term();
                    }
                }
                if(rc == 1)
                {
                    UMS_CDS_Term();
                }
            }
            if(rc == 1)
            {
                UMS_Term();
            }
        }
    }

    return rc;
}

static int term_tests(void)
{
    int rc = 0;

    if (UMS_CDS_StopService() != UMS_CDS_STATUS_OK)
    {
        rc = 1;
    }

    if (UMS_TFM_Term() != UMS_TFM_STATUS_OK)
    {
        rc = 1;
    }

    if (unregister_state_vars_with_mock() != 0)
    {
        rc = 1;
    }

    UMS_CDS_Term();

    UMS_Term();

    mock_ssm_upnp_start_stop(false);
    mock_ssm_upnp_term();

    return rc;
}

/* Test Transform status update success */
static void test_tfm_status_update_success(void)
{
    SYSTEM_STATUS status;
    struct timespec t = {0, 0};
    IXML_Document *exp_doc = NULL;

    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transform_status_update_mock_db.xml")), 0);

    f_state_var_priv.in_use = true;

    status = UMS_TFM_TransfmStatusUpdate(NULL);
    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);

    (void)timespec_getrel(&t, 3, 0);

    if (sem_timedwait(&f_state_var_priv.sem, &t) != 0)
    {
        CU_FAIL("State Variable Semaphore Timeout ");
    }
    else
    {
       if (f_state_var_priv.value_doc != NULL)
       {
           exp_doc = ixmlLoadDocument(RES("transform_status_update_exp_01.xml"));
           if (NULL == exp_doc)
           {
               CU_FAIL("ixmlLoadDocument failed !!");
           }
           else
           {
               CU_ASSERT_EQUAL(compareNodes_debug("TransformStatusUpdate",
                                                  "test_tfm_status_update_01",
                                                  (IXML_Node *)f_state_var_priv.value_doc,
                                                  (IXML_Node *)exp_doc), 0);

               ixmlDocument_free(exp_doc);
           }
       }
    }

    f_state_var_priv.in_use = false;

    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test Multiple Transform status update success */
static void test_multiple_tfm_status_update_success(void)
{
    SYSTEM_STATUS status;
    struct timespec t = {0, 0};
    IXML_Document *exp_doc = NULL;

    CU_ASSERT_EQUAL(init_tfm_mock_db(RES("transform_status_update_mock_db.xml")), 0);

    f_state_var_priv.in_use = true;

    status = UMS_TFM_TransfmStatusUpdate(NULL);
    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);

    status = UMS_TFM_TransfmStatusUpdate(NULL);
    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);

    (void)timespec_getrel(&t, 3, 0);

    if (sem_timedwait(&f_state_var_priv.sem, &t) != 0)
    {
        CU_FAIL("State Variable Semaphore Timeout ");
    }
    else
    {
       if (f_state_var_priv.value_doc != NULL)
       {
           exp_doc = ixmlLoadDocument(RES("transform_status_update_exp_02.xml"));
           if (NULL == exp_doc)
           {
               CU_FAIL("ixmlLoadDocument failed !!");
           }
           else
           {
               CU_ASSERT_EQUAL(compareNodes_debug("TransformStatusUpdate",
                                                  "test_tfm_status_update_02",
                                                  (IXML_Node *)f_state_var_priv.value_doc,
                                                  (IXML_Node *)exp_doc), 0);

               ixmlDocument_free(exp_doc);
           }
       }
    }

    f_state_var_priv.in_use = false;

    CU_ASSERT_EQUAL(term_tfm_mock_db(), 0);
}

/* Test Transform status update callback failed */
static void test_transform_status_update_cb_failed(void)
{
    struct tfm_cbs_ret_status cb_status;
    SYSTEM_STATUS status;

    mock_tfm_get_cbs_ret_status_ok(&cb_status);
    cb_status.get_transform_status_status = UMS_TFM_STATUS_FAILED;
    mock_tfm_set_cbs_ret_status(&cb_status);

    status = UMS_TFM_TransfmStatusUpdate(NULL);
    CU_ASSERT_EQUAL(status, UMS_TFM_STATUS_OK);
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_transform_status_update_tests[] =
{
    {"Test Transform Status Update Success ", test_tfm_status_update_success},
    {"Test multiple Transform Status Update Success", test_multiple_tfm_status_update_success},
    {"Test Transform Status Update Callback failed ", test_transform_status_update_cb_failed},
    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo transform_status_update =
{
    "Transform Status Update tests",
    init_tests,
    term_tests,
    f_transform_status_update_tests
};

