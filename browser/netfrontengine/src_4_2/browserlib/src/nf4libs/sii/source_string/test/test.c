/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/source_string.h>

static sii_bool
utFSourceStringTestFixture_SetUp(utFTestFixture *base)
{
    return sii_package_all_initialize();
}

static void
utFSourceStringTestFixture_TearDown(utFTestFixture *base)
{
    sii_package_all_finalize();
}

SII_UT_FIXTURE(sii_nil)
utFTestFixture *
utFSourceStringTestFixture_NewChildFixture(utFTestFixture *in_parent)
{
    return utFTestFixture_NewChildFixture(in_parent, sii_sizeof(utFTestFixture), utFSourceStringTestFixture_SetUp, utFSourceStringTestFixture_TearDown, sii_nil);
}

SII_UT_TESTCASE(utFSourceStringTestFixture_NewChildFixture) void
test_0001(utFTestFixture *in_fixture)
{
    FVarBag vbag;
    FSourceString source;
    FString *s[2];
    static sii_wchar ss0[] = { 'b', 'a', 'r' };
    static sii_wchar ss1[] = { 'p', 'o', 'i' };

    FVarBag_Initialize(&vbag);
    FSourceString_Initialize(&source, &vbag);
    s[0] = FString_NewSS(ss0, SII_ARRAYSIZE(ss0));
    s[1] = FString_NewSS(ss1, SII_ARRAYSIZE(ss1));
    FSourceString_Append(&source, s[0]);
    FSourceString_Append(&source, s[1]);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'b');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'a');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'r');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'p');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'o');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'i');
    SII_UT_ASSERT(FSourceString_HasContent(&source));
    FSourceString_Consume(&source);
    SII_UT_ASSERT(!FSourceString_HasContent(&source));
    FSourceString_Finalize(&source);
    FVarBag_Finalize(&vbag);
}

SII_UT_TESTCASE(utFSourceStringTestFixture_NewChildFixture) void
test_0002(utFTestFixture *in_fixture)
{
    FVarBag vbag;
    FSourceString source;
    FString *s[2];
    static sii_wchar ss0[] = { 'b', 'a', 'r' };
    static sii_wchar ss1[] = { 'p', 'o', 'i' };

    FVarBag_Initialize(&vbag);
    FSourceString_Initialize(&source, &vbag);
    s[0] = FString_NewSS(ss0, SII_ARRAYSIZE(ss0));
    s[1] = FString_NewSS(ss1, SII_ARRAYSIZE(ss1));
    FSourceString_Append(&source, s[0]);
    FSourceString_Append(&source, s[1]);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'b');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'a');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'r');
    FSourceString_Consume(&source);
    FSourceString_UngetChar(&source, 'r');
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'r');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'p');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'o');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'i');
    SII_UT_ASSERT(FSourceString_HasContent(&source));
    FSourceString_Consume(&source);
    SII_UT_ASSERT(!FSourceString_HasContent(&source));
    FSourceString_Finalize(&source);
    FVarBag_Finalize(&vbag);
}

SII_UT_TESTCASE(utFSourceStringTestFixture_NewChildFixture) void
test_0003(utFTestFixture *in_fixture)
{
    FVarBag vbag;
    FSourceString source;
    FString *s[2];
    static sii_wchar ss0[] = { 'b', 'a', 'r' };
    static sii_wchar ss1[] = { 'p', 'o', 'i' };

    FVarBag_Initialize(&vbag);
    FSourceString_Initialize(&source, &vbag);
    s[0] = FString_NewSS(ss0, SII_ARRAYSIZE(ss0));
    s[1] = FString_NewSS(ss1, SII_ARRAYSIZE(ss1));
    FSourceString_Append(&source, s[0]);
    SII_UT_ASSERT(FSourceString_Length(&source) == 3);
    SII_UT_ASSERT(FSourceString_HasContent(&source));
    SII_UT_ASSERT(!FSourceString_HasUngottenChar(&source));

    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'b');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_Length(&source) == 2);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'a');

    SII_UT_ASSERT(FSourceString_GetChar(&source) == 'a');
    SII_UT_ASSERT(FSourceString_Length(&source) == 1);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'r');

    FSourceString_Append(&source, s[1]);
    SII_UT_ASSERT(FSourceString_Length(&source) == 4);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'r');

    FSourceString_UngetChar(&source, 'a');
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'a');
    SII_UT_ASSERT(FSourceString_Length(&source) == 5);
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_Length(&source) == 4);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'r');

    FSourceString_UngetChar(&source, 'a');
    SII_UT_ASSERT(FSourceString_Length(&source) == 5);
    SII_UT_ASSERT(FSourceString_GetChar(&source) == 'a');
    SII_UT_ASSERT(FSourceString_Length(&source) == 4);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'r');

    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_Length(&source) == 3);

    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'p');
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_Length(&source) == 2);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'o');

    SII_UT_ASSERT(FSourceString_GetChar(&source) == 'o');
    SII_UT_ASSERT(FSourceString_Length(&source) == 1);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'i');

    FSourceString_UngetChar(&source, 'o');
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'o');
    SII_UT_ASSERT(FSourceString_Length(&source) == 2);
    FSourceString_Consume(&source);
    SII_UT_ASSERT(FSourceString_Length(&source) == 1);
    SII_UT_ASSERT(FSourceString_PeekChar(&source) == 'i');

    SII_UT_ASSERT(!FSourceString_HasUngottenChar(&source));
    FSourceString_UngetChar(&source, 'o');
    SII_UT_ASSERT(FSourceString_HasUngottenChar(&source));
    SII_UT_ASSERT(FSourceString_Length(&source) == 2);
    FSourceString_UngetChar(&source, 'p');
    SII_UT_ASSERT(FSourceString_HasUngottenChar(&source));
    SII_UT_ASSERT(FSourceString_Length(&source) == 3);

    SII_UT_ASSERT(FSourceString_GetChar(&source) == 'p');
    SII_UT_ASSERT(FSourceString_HasUngottenChar(&source));
    SII_UT_ASSERT(FSourceString_Length(&source) == 2);
    SII_UT_ASSERT(FSourceString_GetChar(&source) == 'o');
    SII_UT_ASSERT(!FSourceString_HasUngottenChar(&source));
    SII_UT_ASSERT(FSourceString_Length(&source) == 1);
    SII_UT_ASSERT(FSourceString_GetChar(&source) == 'i');

    SII_UT_ASSERT(FSourceString_Length(&source) == 0);
    SII_UT_ASSERT(!FSourceString_HasContent(&source));
    SII_UT_ASSERT(!FSourceString_HasUngottenChar(&source));
    FSourceString_Finalize(&source);
    FVarBag_Finalize(&vbag);
}

SII_UT_TESTCASE(utFSourceStringTestFixture_NewChildFixture) void
test_0004(utFTestFixture *in_fixture)
{
    FVarBag vbag;
    FSourceString source;
    FString *s[2];
    static sii_wchar ss0[] = { 'b', 'a', 'r' };
    static sii_wchar ss1[] = { 'p', 'o', 'i' };
    sii_bool ok;
    sii_wchar uc;

    FVarBag_Initialize(&vbag);
    FSourceString_Initialize(&source, &vbag);
    s[0] = FString_NewSS(ss0, SII_ARRAYSIZE(ss0));
    s[1] = FString_NewSS(ss1, SII_ARRAYSIZE(ss1));
    FSourceString_Append(&source, s[0]);
    FSourceString_Append(&source, s[1]);
    SII_UT_ASSERT(FSourceString_Length(&source) == 6);

    FSourceString_Seek(&source, -1);
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'i');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'o');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'p');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'r');

    FSourceString_UngetPrevChar(&source, 'r');
    FSourceString_UngetPrevChar(&source, 'p');
    FSourceString_UngetPrevChar(&source, 'o');
    FSourceString_UngetPrevChar(&source, 'i');

    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'i');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'o');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'p');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'r');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'a');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'b');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(!ok);

    FSourceString_UngetPrevChar(&source, 'b');
    FSourceString_UngetPrevChar(&source, 'a');
    FSourceString_UngetPrevChar(&source, 'r');
    FSourceString_UngetPrevChar(&source, 'p');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'p');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'r');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'a');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(ok && uc == 'b');
    ok = FSourceString_GetPrevChar(&source, &uc);
    SII_UT_ASSERT(!ok);

    FSourceString_Finalize(&source);
    FVarBag_Finalize(&vbag);
}

SII_UT_TESTCASE(utFSourceStringTestFixture_NewChildFixture) void
test_0005(utFTestFixture *in_fixture)
{
    FVarBag vbag;
    FSourceString source;
    FString *s[2];
    static sii_wchar ss0[] = { 'b', 'a', 'r' };
    static sii_wchar ss1[] = { 'p', 'o', 'i' };

    FVarBag_Initialize(&vbag);
    FSourceString_Initialize(&source, &vbag);
    s[0] = FString_NewSS(ss0, SII_ARRAYSIZE(ss0));
    s[1] = FString_NewSS(ss1, SII_ARRAYSIZE(ss1));
    FSourceString_Append(&source, s[0]);
    FSourceString_Append(&source, s[1]);
    SII_UT_ASSERT(FSourceString_Length(&source) == 6);
    FSourceString_ConsumeLastChars(&source, 1);
    SII_UT_ASSERT(FSourceString_Length(&source) == 5);
    FSourceString_ConsumeLastChars(&source, 1);
    SII_UT_ASSERT(FSourceString_Length(&source) == 4);
    FSourceString_ConsumeLastChars(&source, 1);
    SII_UT_ASSERT(FSourceString_Length(&source) == 3);
    FSourceString_ConsumeLastChars(&source, 1);
    SII_UT_ASSERT(FSourceString_Length(&source) == 2);
    FSourceString_ConsumeLastChars(&source, 1);
    SII_UT_ASSERT(FSourceString_Length(&source) == 1);
    FSourceString_ConsumeLastChars(&source, 1);
    SII_UT_ASSERT(FSourceString_Length(&source) == 0);

    FSourceString_Finalize(&source);
    FVarBag_Finalize(&vbag);
}
