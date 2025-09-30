/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/socket.h>

/* common functions */

static sii_int 
netcon_query_proc(sii_opaque in_userdata)
{
    return (sii_int)in_userdata;
}

static void
netcon_confirm_proc_allowed_status(sii_int in_ret, sii_opaque in_userdata)
{
    sii_int *allowed_status = (sii_int *)in_userdata;

    *allowed_status = in_ret; 
}

/* test cases */

/* 0001: interaction with application */

SII_UT_TESTCASE(sii_nil) void
netcon_test_0001(utFTestFixture *in_fixture)
{
    sii_int err;
    FNetworkConnectionManagerItem *item;
    sii_int allowed_status = SII_E_GENERIC;

    sii_package_all_initialize();

    /* always succeeds without setting QueryProc */
    item = FNetworkConnectionManagerItem_New(sii_nil, sii_nil);
    SII_UT_ASSERT(sii_nil != item);
    err = FNetworkConnectionManagerItem_Confirm(item);
    SII_UT_ASSERT(SII_E_OK == err);
    FNetworkConnectionManagerItem_Delete(item);

    /* synchronously allowed */
    FNetworkConnectionManager_SetQueryProc(netcon_query_proc, (sii_opaque)SII_E_OK);

    item = FNetworkConnectionManagerItem_New(sii_nil, sii_nil);
    SII_UT_ASSERT(sii_nil != item);
    err = FNetworkConnectionManagerItem_Confirm(item);
    SII_UT_ASSERT(SII_E_OK == err);
    FNetworkConnectionManagerItem_Delete(item);

    /* synchronously denied */
    FNetworkConnectionManager_SetQueryProc(netcon_query_proc, (sii_opaque)SII_E_GENERIC);

    item = FNetworkConnectionManagerItem_New(sii_nil, sii_nil);
    SII_UT_ASSERT(sii_nil != item);
    err = FNetworkConnectionManagerItem_Confirm(item);
    SII_UT_ASSERT(SII_E_GENERIC == err);
    FNetworkConnectionManagerItem_Delete(item);

    /* asynchronous communication */
    FNetworkConnectionManager_SetQueryProc(netcon_query_proc, (sii_opaque)SII_E_IOSLEEP);

    /* asynchronously allowed */
    item = FNetworkConnectionManagerItem_New(netcon_confirm_proc_allowed_status, (sii_opaque)&allowed_status);
    SII_UT_ASSERT(sii_nil != item);
    err = FNetworkConnectionManagerItem_Confirm(item);
    SII_UT_ASSERT(SII_E_IOSLEEP == err);
    FNetworkConnectionManager_ReplyToQuery(sii_true);
    SII_UT_ASSERT(SII_E_OK == allowed_status);
    FNetworkConnectionManagerItem_Delete(item);

    /* asynchronously denied */
    item = FNetworkConnectionManagerItem_New(netcon_confirm_proc_allowed_status, (sii_opaque)&allowed_status);
    SII_UT_ASSERT(sii_nil != item);
    err = FNetworkConnectionManagerItem_Confirm(item);
    SII_UT_ASSERT(SII_E_IOSLEEP == err);
    FNetworkConnectionManager_ReplyToQuery(sii_false);
    SII_UT_ASSERT(SII_E_GENERIC == allowed_status);
    FNetworkConnectionManagerItem_Delete(item);

    sii_package_all_finalize();
}

/* 0002: multiple connection requests */

SII_UT_TESTCASE(sii_nil) void
netcon_test_0002(utFTestFixture *in_fixture)
{
    sii_int err;
    sii_int allowed_status[2];
    FNetworkConnectionManagerItem *item[2];

    sii_package_all_initialize();

    FNetworkConnectionManager_SetQueryProc(netcon_query_proc, (sii_opaque)SII_E_IOSLEEP);

    /* multiple requests */
    item[0] = FNetworkConnectionManagerItem_New(netcon_confirm_proc_allowed_status, (sii_opaque)&allowed_status[0]);
    SII_UT_ASSERT(sii_nil != item);
    err = FNetworkConnectionManagerItem_Confirm(item[0]);
    SII_UT_ASSERT(SII_E_IOSLEEP == err);

    item[1] = FNetworkConnectionManagerItem_New(netcon_confirm_proc_allowed_status, (sii_opaque)&allowed_status[1]);
    SII_UT_ASSERT(sii_nil != item);
    err = FNetworkConnectionManagerItem_Confirm(item[1]);
    SII_UT_ASSERT(SII_E_IOSLEEP == err);

    allowed_status[0] = allowed_status[1] = SII_E_GENERIC;
    FNetworkConnectionManager_ReplyToQuery(sii_true);
    SII_UT_ASSERT(SII_E_OK == allowed_status[0]);
    SII_UT_ASSERT(SII_E_OK == allowed_status[1]);
    FNetworkConnectionManagerItem_Delete(item[0]);
    FNetworkConnectionManagerItem_Delete(item[1]);

    /* cancel request */
    item[0] = FNetworkConnectionManagerItem_New(netcon_confirm_proc_allowed_status, (sii_opaque)&allowed_status[0]);
    SII_UT_ASSERT(sii_nil != item);
    err = FNetworkConnectionManagerItem_Confirm(item[0]);
    SII_UT_ASSERT(SII_E_IOSLEEP == err);

    item[1] = FNetworkConnectionManagerItem_New(netcon_confirm_proc_allowed_status, (sii_opaque)&allowed_status[1]);
    SII_UT_ASSERT(sii_nil != item);
    err = FNetworkConnectionManagerItem_Confirm(item[1]);
    SII_UT_ASSERT(SII_E_IOSLEEP == err);

    allowed_status[0] = allowed_status[1] = SII_E_OK;
    FNetworkConnectionManagerItem_Delete(item[0]);
    FNetworkConnectionManager_ReplyToQuery(sii_false);
    SII_UT_ASSERT(SII_E_OK == allowed_status[0]);
    SII_UT_ASSERT(SII_E_GENERIC == allowed_status[1]);
    FNetworkConnectionManagerItem_Delete(item[1]);

    sii_package_all_finalize();
}