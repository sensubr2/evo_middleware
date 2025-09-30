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

#include <stddef.h>
#include "CUnit.h"

#include "ums_test.h"
#include "ixml/test_ixml.h"
#include "dxml/dxml.h"
#include "bit_array/bit_array.h"
#include "upnp_err/upnp_err.h"
#include "fmt_if/fmt_if.h"

#ifdef UMS_PRJ_USE_CDS
#include "feature_list/feature_list.h"
#include "st_vars/st_vars.h"
#include "prop_conv/prop_conv.h"
#include "cdss_scp/test_cdss_scp.h"
#include "containers/containers.h"
#include "items/items.h"
#endif

#ifdef UMS_PRJ_USE_SRS
#include "conv/mdate.h"
#endif


#include "mod_suites.h"

static const struct CU_SuiteInfo *suites[] =
{
    /* Common module tests */
    &dxml,
    &test_ixml,
    &bit_array,
    &upnp_err,
    &format_if,

#ifdef UMS_PRJ_USE_CDS
    /* CDS module tests.
     *
     * Note that even though the property conversion module is common,
     * the majority of the prop conv tests rely on CDS being present so
     * only run the tests when CDS has been configured for the build.
     */
    &prop_conv,
    &feature_list,
    &st_vars,
    &cdss_scp,
    &container,
    &items,
#endif

#ifdef UMS_PRJ_USE_SRS
    /* SRS module tests. */
    &mdate,
#endif

    NULL
};

const struct CU_SuiteInfo **get_mod_suites(void)
{
    return &suites[0];
}

size_t get_n_mod_suites(void)
{
    return ARRAY_SIZE(suites) - 1u;
}
