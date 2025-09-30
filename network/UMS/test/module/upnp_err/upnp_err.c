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
#include <stddef.h>
#include <string.h>

#include "system_common.h"

#include "CUnit.h"
#include "TestDB.h"

#include "ssm_upnp.h"

#include "ums_upnp_err.h"
#include "ums_common.h"
#include "ums_common_priv.h"
#include "ums.h"
#include "ums_av.h"

#include "profile_cfg.h"

/***************/
/* Local types */
/***************/

#define INVALID_ERR_CODE 555

struct test_data
{
    int32_t err_code;
    const char *exp_err_desc;
};

static const struct test_data f_common_data[] =
{
    {SSM_UPNP_SOAP_E_INVALID_ACTION, "Invalid Action"},
    {SSM_UPNP_SOAP_E_INVALID_ARGS, "Invalid Args"},
    {SSM_UPNP_SOAP_E_INVALID_VAR, "Invalid Var"},
    {SSM_UPNP_SOAP_E_ACTION_FAILED, "Action Failed"},
    {UPNP_SOAP_E_OUT_OF_MEMORY, "Out Of Memory"},
    {INVALID_ERR_CODE, NULL}
};

#if defined(UMS_PRJ_USE_CDS)
static const struct test_data f_cds_tst[] =
{
    {701 , "No such object"},
    {702 , "Invalid currentTagValue"},
    {703 , "Invalid newTagValue"},
    {704 , "Required tag"},
    {705 , "Read only tag"},
    {706 , "Parameter mismatch"},
    {707 , "Unsupported or invalid search criteria"},
    {708 , "Unsupported or invalid sort criteria"},
    {709 , "No such container"},
    {710 , "Restricted object"},
    {711 , "Bad metadata"},
    {712 , "Restricted parent object"},
    {713 , "No such resource"},
    {714 , "Source resource access denied"},
    {715 , "Transfer busy"},
    {716 , "No such file transfer"},
    {717 , "No such destination resource"},
    {718 , "Destination resource access denied"},
    {719 , "Cannot process the request"},
    {INVALID_ERR_CODE, NULL}
};
#endif /* UMS_PRJ_USE_CDS */

#if defined(UMS_PRJ_USE_SRS)
static const struct test_data f_srs_tst[] =
{
    {701 , "Invalid Syntax"},
    {702 , "Invalid Value"},
    {703 , "No such recordSchedule ID"},
    {704 , "Active recordTask"},
    {705 , "Read-only property"},
    {706 , "Required property"},
    {707 , "Unsupported or invalid sort criteria"},
    {708 , "Invalid DataTypeID"},
    {709 , "No such recordTask ID"},
    {710 , "Cannot process the request"},
    {711 , "Conflict"},
    {712 , "Protected Contents"},
    {713 , "Purchase required"},
    {714 , "Card Not Present"},
    {715 , "No PDL Subscription"},
    {716 , "No Media"},
    {717 , "Media Write Protect"},
    {718 , "Media No Space"},
    {719 , "Media Error"},
    {720 , "Too many record schedules"},
    {721 , "Too many PDL jobs in download queue"},
    {722 , "Resource Error"},
    {723 , "Cannot enable/disable recordSchedule"},
    {724 , "recordSchedule \"COMPLETED\""},
    {725 , "recordTask in \"DONE\" phase"},
    {726 , "recordTask has no link"},
    {INVALID_ERR_CODE, NULL}
};
#endif /* UMS_PRJ_USE_SRS */

static int upnp_err_init(void)
{
    int rc = 1;

    if (set_profile(DEFAULT_CFG) == 0)
    {
        if (SYSTEM_STATUS_IS_OK(UMS_Init(NULL)))
        {
            rc = 0;
        }
    }

    return rc;
}

static int upnp_err_term(void)
{
    int rc = 1;

    if (SYSTEM_STATUS_IS_OK(UMS_Term()))
    {
        rc = 0;
    }
    return rc;
}

static void test_upnp_err_init_and_term(void)
{
    SYSTEM_STATUS status;

    status = UMS_ERR_Init();

    CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

    status = UMS_ERR_Term();

    CU_ASSERT_EQUAL(status, UMS_STATUS_OK);

}
static void test_get_common_err_txt(void)
{

    SYSTEM_STATUS status = UMS_STATUS_OK;
#if defined(UMS_PRJ_USE_CDS) || defined(UMS_PRJ_USE_SRS)
    const char *res = NULL;
    uint32_t i;
    int32_t err;
    uint32_t exp_err;
#endif /* UMS_PRJ_USE_CDS || UMS_PRJ_USE_SRS */

    status = UMS_ERR_Init();

    CU_ASSERT_EQUAL_FATAL(status, UMS_STATUS_OK);

#if defined(UMS_PRJ_USE_CDS)
    for (i = 0u; i < ARRAY_SIZE(f_common_data); i++)
    {
        err = f_common_data[i].err_code;

        res = UMS_ERR_GetCDSErrTxt(&err);

        if (res != NULL)
        {
            CU_ASSERT_STRING_EQUAL(res, f_common_data[i].exp_err_desc);
        }
        else
        {
            CU_ASSERT_EQUAL(res, f_common_data[i].exp_err_desc);
        }

        exp_err = ((uint32_t)f_common_data[i].err_code & UPNP_ERR_NUM_MASK);
        CU_ASSERT_EQUAL(err, (int32_t)exp_err);
    }
#endif /* UMS_PRJ_USE_CDS */

#if defined(UMS_PRJ_USE_SRS)
    for (i = 0u; i < ARRAY_SIZE(f_common_data); i++)
    {
        err = f_common_data[i].err_code;

        res = UMS_ERR_GetSRSErrTxt(&err);

        if (res != NULL)
        {
            CU_ASSERT_STRING_EQUAL(res, f_common_data[i].exp_err_desc);
        }
        else
        {
            CU_ASSERT_EQUAL(res, f_common_data[i].exp_err_desc);
        }

        exp_err = ((uint32_t)f_common_data[i].err_code & UPNP_ERR_NUM_MASK);
        CU_ASSERT_EQUAL(err, (int32_t)exp_err);
    }
#endif /* UMS_PRJ_USE_SRS */

    status = UMS_ERR_Term();

    CU_ASSERT_EQUAL_FATAL(status, UMS_STATUS_OK);

}

#if defined(UMS_PRJ_USE_CDS)
static void test_cds_err_code_txt(void)
{
    uint32_t i;
    int32_t err;
    SYSTEM_STATUS status = UMS_STATUS_OK;
    const char *res = NULL;
    uint32_t exp_err;

    status = UMS_ERR_Init();

    CU_ASSERT_EQUAL_FATAL(status, UMS_STATUS_OK);

    for (i = 0u; i < ARRAY_SIZE(f_cds_tst); i++)
    {
        err = f_cds_tst[i].err_code;

        status = UMS_ERR_SetCDSErrTxt(f_cds_tst[i].err_code,
                                      f_cds_tst[i].exp_err_desc);

        CU_ASSERT_EQUAL_FATAL(status , UMS_STATUS_OK);
    }

    /* attempt to add duplicate */
    status = UMS_ERR_SetCDSErrTxt(f_cds_tst[0].err_code,
                                  f_cds_tst[0].exp_err_desc);
    CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

    for (i = 0u; i < ARRAY_SIZE(f_cds_tst); i++)
    {
        err = f_cds_tst[i].err_code;

        res = UMS_ERR_GetCDSErrTxt(&err);

        if (res != NULL)
        {
            CU_ASSERT_STRING_EQUAL(res, f_cds_tst[i].exp_err_desc);
        }
        else
        {
            CU_ASSERT_EQUAL(res, f_cds_tst[i].exp_err_desc);
        }

        exp_err = ((uint32_t)f_cds_tst[i].err_code & UPNP_ERR_NUM_MASK);
        CU_ASSERT_EQUAL(err, (int32_t)exp_err);
    }

    status = UMS_ERR_Term();

    CU_ASSERT_EQUAL_FATAL(status, UMS_STATUS_OK);
}
#endif /* UMS_PRJ_USE_CDS */

#if defined(UMS_PRJ_USE_SRS)
static void test_srs_err_code_txt(void)
{
    uint32_t i;
    int32_t err;
    SYSTEM_STATUS status = UMS_STATUS_OK;
    const char *res = NULL;
    uint32_t exp_err;

    status = UMS_ERR_Init();

    CU_ASSERT_EQUAL_FATAL(status, UMS_STATUS_OK);

    for (i = 0u; i < ARRAY_SIZE(f_srs_tst); i++)
    {
        err = f_srs_tst[i].err_code;

        status = UMS_ERR_SetSRSErrTxt(err, f_srs_tst[i].exp_err_desc);

        CU_ASSERT_EQUAL_FATAL(status, UMS_STATUS_OK);
    }

    /* attempt to add duplicate */
    status = UMS_ERR_SetSRSErrTxt(f_srs_tst[0].err_code,
                                  f_srs_tst[0].exp_err_desc);

    CU_ASSERT_EQUAL(status, UMS_STATUS_FAILED);

    for (i = 0u; i < ARRAY_SIZE(f_srs_tst); i++)
    {
        err = f_srs_tst[i].err_code;

        res = UMS_ERR_GetSRSErrTxt(&err);

        if (res != NULL)
        {
            CU_ASSERT_STRING_EQUAL(res, f_srs_tst[i].exp_err_desc);
        }
        else
        {
            CU_ASSERT_EQUAL(res, f_srs_tst[i].exp_err_desc);
        }

        exp_err = ((uint32_t)f_srs_tst[i].err_code & UPNP_ERR_NUM_MASK);
        CU_ASSERT_EQUAL(err, (int32_t)exp_err);
    }

    status = UMS_ERR_Term();

    CU_ASSERT_EQUAL_FATAL(status, UMS_STATUS_OK);

}
#endif /* UMS_PRJ_USE_SRS */

struct CU_TestInfo upnp_err_tests[] =
{
    { "Test UPNP ERR Init and Term ",            test_upnp_err_init_and_term },
    { "Test retrieve common error description",      test_get_common_err_txt },
#if defined(UMS_PRJ_USE_CDS)
    { "Test set and retrieve CDS error description",   test_cds_err_code_txt },
#endif /* UMS_PRJ_USE_CDS */
#if defined(UMS_PRJ_USE_SRS)
    { "Test set and retrieve SRS error description",   test_srs_err_code_txt },
#endif /* UMS_PRJ_USE_SRS */

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo upnp_err =
{
    "Set and Retrieve CDS and SRS error description",
    upnp_err_init,
    upnp_err_term,
    upnp_err_tests
};
