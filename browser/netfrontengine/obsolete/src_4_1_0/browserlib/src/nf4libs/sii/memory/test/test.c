/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009-2010 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/memory.h>

SII_UT_TESTCASE(sii_nil) void
test_0001(utFTestFixture *in_fixture)
{
    sii_byte *p, *pp;
    p = sii_reint_cast(sii_byte *, sii_memory_alloc(100));
    if (!p) {
        SII_UT_ERROR("cannot alloc memory");
        return;
    }
    SII_UT_ASSERT_NOT_NULL(p);
    p[0] = 0xcc;
    p[99] = 0xcc;
    pp = sii_memory_realloc(p, 200);
    if (!pp) {
        SII_UT_ERROR("cannot realloc memory");
        return;
    }
    SII_UT_ASSERT_NOT_NULL(pp);
    SII_UT_ASSERT(pp[0] == 0xcc);
    SII_UT_ASSERT(pp[99] == 0xcc);
    pp[199] = 0xcc;
    sii_memory_free(pp);
}

static sii_bool g_memory_unittest_fail = sii_false;

static sii_bool
sii_memory_unittest_callback(sii_int in_size)
{
    return g_memory_unittest_fail;
}

SII_UT_TESTCASE(sii_nil) void
test_0002(utFTestFixture *in_fixture)
{
#ifdef SII_CONFIG_DEBUG
    void *p, *pp;

    sii_memory_debug_set_intentional_fail_proc(sii_memory_unittest_callback);

    g_memory_unittest_fail = sii_true;
    p = sii_memory_alloc(10);
    SII_UT_ASSERT_NULL(p);

    g_memory_unittest_fail = sii_false;
    p = sii_memory_alloc(10);
    SII_UT_ASSERT_NOT_NULL(p);

    g_memory_unittest_fail = sii_true;
    pp = sii_memory_realloc(p, 20);
    SII_UT_ASSERT_NULL(pp);

    g_memory_unittest_fail = sii_false;
    pp = sii_memory_realloc(p, 20);
    SII_UT_ASSERT_NOT_NULL(pp);
    sii_memory_free(pp);

    sii_memory_debug_set_intentional_fail_proc(sii_nil);

    p = sii_memory_alloc(10);
    SII_UT_ASSERT_NOT_NULL(p);
    sii_memory_free(p);
#endif
}

SII_UT_TESTCASE(sii_nil) void
test_0003(utFTestFixture *in_fixture)
{
    sii_byte *p;
    int i;

    p = sii_reint_cast(sii_byte *, sii_memory_zeroalloc(100));
    SII_UT_ASSERT_NOT_NULL(p);
    for (i = 0; i < 100; i++) {
        SII_UT_ASSERT(p[i] == 0);
    }
    sii_memory_free(p);
}
