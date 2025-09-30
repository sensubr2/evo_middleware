/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <jsb/jsbinding.h>
#include "idl_mockdom.h"
#include "idl_mockdom_cyclecollector.h"

static sii_bool
utFJSBindingCycleCollectorTestFixture_SetUp(utFTestFixture *base)
{
    return sii_package_all_initialize();
}

static void
utFJSBindingCycleCollectorTestFixture_TearDown(utFTestFixture *base)
{
    sii_package_all_finalize();
}

SII_UT_FIXTURE(sii_nil)
utFTestFixture *
utFJSBindingCycleCollectorTestFixture_NewChildFixture(utFTestFixture *in_parent)
{
    return utFTestFixture_NewChildFixture(in_parent, sii_sizeof(utFTestFixture), utFJSBindingCycleCollectorTestFixture_SetUp, utFJSBindingCycleCollectorTestFixture_TearDown, sii_nil);
}

SII_UT_TESTCASE(utFJSBindingCycleCollectorTestFixture_NewChildFixture) void
test_cyclecollector_0001(utFTestFixture *in_fixture)
{
    /* We assume that interface MyAny does not have any methods and attributes. */
    SII_UT_ASSERT(sii_sizeof(jsbFIMyAny_vtbl) == sii_sizeof(jsbFIUnknown_vtbl));
    SII_UT_ASSERT(sii_sizeof(jsbFMyAny_vtbl0) == sii_sizeof(jsbFIUnknown_vtbl));
}

SII_UT_TESTCASE(utFJSBindingCycleCollectorTestFixture_NewChildFixture) void
test_cyclecollector_0002(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *scriptengine;
    jsbFBindContext *bindcontext;
    jsbFHostContext hostcontext;
    jsbFMyFailNode *mynode;
    sii_int nest_level;
    
    scriptengine = jsbFScriptEngine_New();
    bindcontext = jsbFBindContext_New(scriptengine, sii_nil);
    jsbFHostContext_Initialize(&hostcontext, bindcontext, sii_nil);

    nest_level = 1;
    mynode = jsbFMyFailNode_New(bindcontext, &hostcontext, &nest_level);
    SII_UT_ASSERT(mynode == sii_nil);

    jsbFHostContext_Finalize(&hostcontext);
    jsbFBindContext_DelRef(bindcontext);
    jsbFScriptEngine_Delete(scriptengine);
}

struct test_cyclecollector_info_ {
    sii_int fInitialize;
    sii_int fFinalize;
};
typedef struct test_cyclecollector_info_ test_cyclecollector_info;

static sii_bool
test_cyclecollector_query_initialize(sii_opaque in_userdata)
{
    test_cyclecollector_info *info = sii_reint_cast(test_cyclecollector_info *, in_userdata);
    if (info->fInitialize <= 0)
        return sii_false;
    info->fInitialize--;
    return sii_true;
}

static void
test_cyclecollector_notify_finalize(sii_opaque in_userdata)
{
    test_cyclecollector_info *info = sii_reint_cast(test_cyclecollector_info *, in_userdata);
    info->fFinalize++;
}

SII_UT_TESTCASE(utFJSBindingCycleCollectorTestFixture_NewChildFixture) void
test_cyclecollector_0003(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *scriptengine;
    jsbFBindContext *bindcontext;
    jsbFHostContext hostcontext;
    jsbFMyNodeC1 *mynode;
    test_cyclecollector_info info;
    sii_int i;
    
    scriptengine = jsbFScriptEngine_New();
    bindcontext = jsbFBindContext_New(scriptengine, sii_nil);
    jsbFHostContext_Initialize(&hostcontext, bindcontext, sii_nil);

    for (i = 0; i < 7; i++) {
        info.fInitialize = i;
        info.fFinalize = 0;
        mynode = jsbFMyNodeC1_New(bindcontext, &hostcontext, sii_reint_cast(sii_opaque, &info), test_cyclecollector_query_initialize, test_cyclecollector_notify_finalize);
        SII_ASSERT(mynode == sii_nil);
        SII_UT_ASSERT(info.fFinalize == i); /* assume that mynode was finalized. */
    }
    info.fInitialize = 7;
    info.fFinalize = 0;
    mynode = jsbFMyNodeC1_New(bindcontext, &hostcontext, sii_reint_cast(sii_opaque, &info), test_cyclecollector_query_initialize, test_cyclecollector_notify_finalize);
    SII_ASSERT(mynode != sii_nil);
    jsbFMyNodeC1_DelRef(mynode);
    SII_UT_ASSERT(info.fFinalize == 7); /* assume that mynode was finalized. */

    jsbFHostContext_Finalize(&hostcontext);
    jsbFBindContext_DelRef(bindcontext);
    jsbFScriptEngine_Delete(scriptengine);
}

#define TEST_VERIFY_QUERYINTERFACE(self_type, self, query_type, expected)   \
    {                                                                   \
        query_type *ptr;                                                \
        ptr = self_type##_QueryInterface(self, query_type);             \
        SII_UT_ASSERT(ptr == expected);                                 \
        if (ptr != sii_nil)                                             \
            query_type##_DelRef(ptr);                                   \
    }

#define TEST_VERIFY_DYNAMICCAST(self_type, self, query_type, expected)  \
    {                                                                   \
        query_type *ptr;                                                \
        ptr = self_type##_DynamicCast(self, query_type);                \
        SII_UT_ASSERT(ptr == expected);                                 \
    }

SII_UT_TESTCASE(utFJSBindingCycleCollectorTestFixture_NewChildFixture) void
test_rtti_0001(utFTestFixture *in_fixture)
{
    jsbFScriptEngine *scriptengine;
    jsbFBindContext *bindcontext;
    jsbFHostContext hostcontext;
    test_cyclecollector_info info;
    jsbFIMyNodeA1 *ia1;
    jsbFIMyNodeA2 *ia2;
    jsbFIMyNodeA3 *ia3;
    jsbFIMyNodeA4 *ia4;
    jsbFMyNodeA1 *a1;
    jsbFMyNodeA2 *a2;
    jsbFMyNodeA3 *a3;
    jsbFMyNodeA4 *a4;
    jsbFMyNodeB1 *b1;
    jsbFMyNodeB2 *b2;
    jsbFMyNodeC1 *c1;
    
    /* test for query interface */
    scriptengine = jsbFScriptEngine_New();
    bindcontext = jsbFBindContext_New(scriptengine, sii_nil);
    jsbFHostContext_Initialize(&hostcontext, bindcontext, sii_nil);

    info.fInitialize = 7;
    info.fFinalize = 0;
    c1 = jsbFMyNodeC1_New(bindcontext, &hostcontext, sii_reint_cast(sii_opaque, &info), test_cyclecollector_query_initialize, test_cyclecollector_notify_finalize);
    SII_ASSERT(c1 != sii_nil);

    ia1 = jsbFMyNodeC1_tojsbFIMyNodeA1(c1);
    ia2 = jsbFMyNodeC1_tojsbFIMyNodeA2(c1);
    ia3 = jsbFMyNodeC1_tojsbFIMyNodeA3(c1);
    ia4 = jsbFMyNodeC1_tojsbFIMyNodeA4(c1);
    a1 = jsbFMyNodeC1_tojsbFMyNodeA1(c1);
    a2 = jsbFMyNodeC1_tojsbFMyNodeA2(c1);
    a3 = jsbFMyNodeC1_tojsbFMyNodeA3(c1);
    a4 = jsbFMyNodeC1_tojsbFMyNodeA4(c1);
    b1 = jsbFMyNodeC1_tojsbFMyNodeB1(c1);
    b2 = jsbFMyNodeC1_tojsbFMyNodeB2(c1);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFIMyNodeA1, ia1);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFIMyNodeA2, ia2);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFIMyNodeA3, ia3);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFIMyNodeA4, ia4);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFMyNodeA1, a1);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFMyNodeA2, a2);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFMyNodeA3, a3);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFMyNodeA4, a4);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFMyNodeB1, b1);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFMyNodeB2, b2);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFMyNodeC1, c1);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeC1, c1, jsbFMyNode, sii_nil);

    /* cross cast */
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeA2, a2, jsbFMyNodeA3, a3);
    TEST_VERIFY_QUERYINTERFACE(jsbFMyNodeA3, a3, jsbFMyNodeA2, a2);

    TEST_VERIFY_DYNAMICCAST(jsbFMyNodeA2, a2, jsbFMyNodeA3, a3);
    TEST_VERIFY_DYNAMICCAST(jsbFMyNodeA3, a3, jsbFMyNodeA2, a2);

    jsbFMyNodeC1_DelRef(c1);

    jsbFHostContext_Finalize(&hostcontext);
    jsbFBindContext_DelRef(bindcontext);
    jsbFScriptEngine_Delete(scriptengine);
}
