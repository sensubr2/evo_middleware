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

#include "ums_test.h"
#include "profile_cfg.h"

static int init_get_version(void)
{
    int rc;

    DBG_START_SUITE();

    rc = set_profile(DEFAULT_CFG);

    return rc;
}

/* Test that the component version string is provided */

static void test_version(void)
{
    SYSTEM_STATUS status;
    char string[COMPONENT_MAX_VERSION_STRING_LENGTH + 16];
    size_t len;

    DBG_START_TEST();

    /* Populate string with something */
    memset(string, 'x', sizeof(string));

    /* Actual test */
    status = UMS_GetVersionString(string);

    DBG(("UMS Version string is:%s\n", string));

    /* String must be:
     * - more than 0 characters
     * - less than COMPONENT_MAX_VERSION_STRING_LENGTH characters
     * - start with UMS
     */
    len = strlen(string);

    CU_ASSERT(status == UMS_STATUS_OK);
    CU_ASSERT(len > 0u);
    CU_ASSERT(len <= (size_t)COMPONENT_MAX_VERSION_STRING_LENGTH);
    CU_ASSERT(0 == memcmp("UMS", string, sizeof("UMS") - 1u));
}

/***************
 * CU TEST INFO
 ***************/

static struct CU_TestInfo f_get_version_tests[] =
{
    { "Get version", test_version },

    CU_TEST_INFO_NULL /* Terminate array */
};

struct CU_SuiteInfo get_version =
{
    "Component version",
    init_get_version,
    NULL,
    f_get_version_tests
};

