/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2007-2010 ACCESS CO., LTD. All rights reserved.
 *
 */

#include <sii/unittest.h>
#include <sii/string.h>

static sii_bool
utFStringTestFixture_SetUp(utFTestFixture *base)
{
    return sii_package_all_initialize();
}

static void
utFStringTestFixture_TearDown(utFTestFixture *base)
{
    sii_package_all_finalize();
}

SII_UT_FIXTURE(sii_nil)
utFTestFixture *
utFStringTestFixture_NewChildFixture(utFTestFixture *in_parent)
{
    return utFTestFixture_NewChildFixture(in_parent, sii_sizeof(utFTestFixture), utFStringTestFixture_SetUp, utFStringTestFixture_TearDown, sii_nil);
}

SII_UT_TESTCASE(utFStringTestFixture_NewChildFixture) void
test_0001(utFTestFixture *in_fixture)
{
    sii_wchar bug[] = {'b','u','g'};
    FString *s, *t;

    s = FString_NewSS(bug, 3);
    SII_UT_ASSERT(FString_Length(s) == 3);
    SII_UT_ASSERT(FString_CharAt(s, 0) == 'b');
    SII_UT_ASSERT(FString_CharAt(s, 1) == 'u');
    SII_UT_ASSERT(FString_CharAt(s, 2) == 'g');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 0) == 'b');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 1) == 'u');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 2) == 'g');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 3) == '\0');
    t = FString_NewFS(s);
    SII_UT_ASSERT(FString_Length(t) == 3);
    SII_UT_ASSERT(FString_CharAt(t, 0) == 'b');
    SII_UT_ASSERT(FString_CharAt(t, 1) == 'u');
    SII_UT_ASSERT(FString_CharAt(t, 2) == 'g');
    SII_UT_ASSERT(*(FString_GetBuffer(t) + 0) == 'b');
    SII_UT_ASSERT(*(FString_GetBuffer(t) + 1) == 'u');
    SII_UT_ASSERT(*(FString_GetBuffer(t) + 2) == 'g');
    SII_UT_ASSERT(*(FString_GetBuffer(t) + 3) == '\0');
    FString_Delete(s);
    FString_Delete(t);
}

SII_UT_TESTCASE(utFStringTestFixture_NewChildFixture) void
test_0002(utFTestFixture *in_fixture)
{
    sii_char bug[] = {'b','u','g'};
    FString *s;

    s = FString_NewSSA(bug, 3);
    SII_UT_ASSERT(FString_Length(s) == 3);
    SII_UT_ASSERT(FString_CharAt(s, 0) == 'b');
    SII_UT_ASSERT(FString_CharAt(s, 1) == 'u');
    SII_UT_ASSERT(FString_CharAt(s, 2) == 'g');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 0) == 'b');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 1) == 'u');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 2) == 'g');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 3) == '\0');
    FString_Delete(s);
}

SII_UT_TESTCASE(utFStringTestFixture_NewChildFixture) void
test_0003(utFTestFixture *in_fixture)
{
    sii_wchar bug[] = {'b','u','g','\0'};
    FString *s;

    s = FString_NewCS(bug);
    SII_UT_ASSERT(FString_Length(s) == 3);
    SII_UT_ASSERT(FString_CharAt(s, 0) == 'b');
    SII_UT_ASSERT(FString_CharAt(s, 1) == 'u');
    SII_UT_ASSERT(FString_CharAt(s, 2) == 'g');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 0) == 'b');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 1) == 'u');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 2) == 'g');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 3) == '\0');
    FString_Delete(s);
}

SII_UT_TESTCASE(utFStringTestFixture_NewChildFixture) void
test_0004(utFTestFixture *in_fixture)
{
    sii_char bug[] = {'b','u','g','\0'};
    FString *s;

    s = FString_NewCSA(bug);
    SII_UT_ASSERT(FString_Length(s) == 3);
    SII_UT_ASSERT(FString_CharAt(s, 0) == 'b');
    SII_UT_ASSERT(FString_CharAt(s, 1) == 'u');
    SII_UT_ASSERT(FString_CharAt(s, 2) == 'g');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 0) == 'b');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 1) == 'u');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 2) == 'g');
    SII_UT_ASSERT(*(FString_GetBuffer(s) + 3) == '\0');
    FString_Delete(s);
}

SII_UT_TESTCASE(utFStringTestFixture_NewChildFixture) void
test_0005(utFTestFixture *in_fixture)
{
    FString *s, *t, *u;
    sii_wchar bug[] = {'b','u','g','\0'};
    sii_wchar bugbug[] = {'b','u','g','b','u','g','\0'};

    s = FString_NewCS(bug);
    t = FString_NewCS(bug);
    u = FString_NewCS(bugbug);

    SII_UT_ASSERT(FString_EqualSS(s, bug, 3));
    SII_UT_ASSERT(!FString_EqualSS(s, bug, 2));
    SII_UT_ASSERT(!FString_EqualSS(s, bug, 4));

    SII_UT_ASSERT(FString_EqualCS(s, bug));
    SII_UT_ASSERT(!FString_EqualCS(s, bugbug));

    SII_UT_ASSERT(FString_EqualFS(s, t));
    SII_UT_ASSERT(!FString_EqualFS(s, u));

    FString_Delete(u);
    FString_Delete(t);
    FString_Delete(s);
}

SII_UT_TESTCASE(utFStringTestFixture_NewChildFixture) void
test_0006(utFTestFixture *in_fixture)
{
    FStringBuilder builder;
    FString *s;

    sii_char hoge[] = {'h','o','g','e','\0'};
    sii_char foo[] = {'f','o','o'};
    sii_wchar tako[] = {'t','a','k','o','\0'};
    sii_wchar ika[] = {'i','k','a'};

    sii_wchar hogefootakoika12a[] = {'h','o','g','e','f','o','o','t','a','k','o','i','k','a','1','2','a','\0'};

    FStringBuilder_Initialize(&builder);

    SII_UT_ASSERT(FStringBuilder_Length(&builder) == 0);
    s = FStringBuilder_ExportString(&builder);
    SII_UT_ASSERT(FString_Length(s) == 0);
    FString_Delete(s);
    s = FStringBuilder_ToString(&builder);
    SII_UT_ASSERT(FString_Length(s) == 0);
    FString_Delete(s);

    FStringBuilder_AppendCSA(&builder, hoge);
    SII_UT_ASSERT(FStringBuilder_Length(&builder) == 4);

    FStringBuilder_AppendSSA(&builder, foo, 3);
    SII_UT_ASSERT(FStringBuilder_Length(&builder) == 7);

    FStringBuilder_AppendCS(&builder, tako);
    SII_UT_ASSERT(FStringBuilder_Length(&builder) == 11);

    FStringBuilder_AppendSS(&builder, ika, 3);
    SII_UT_ASSERT(FStringBuilder_Length(&builder) == 14);

    FStringBuilder_AppendInt(&builder, 12);
    SII_UT_ASSERT(FStringBuilder_Length(&builder) == 16);

    FStringBuilder_AppendChar(&builder, 'a');
    SII_UT_ASSERT(FStringBuilder_Length(&builder) == 17);

    s = FStringBuilder_ExportString(&builder);
    SII_UT_ASSERT(FString_EqualCS(s, hogefootakoika12a));
    SII_UT_ASSERT(FStringBuilder_Length(&builder) == 17);
    FString_Delete(s);

    s = FStringBuilder_ToString(&builder);
    SII_UT_ASSERT(FString_EqualCS(s, hogefootakoika12a));
    SII_UT_ASSERT(FStringBuilder_Length(&builder) == 0);
    FString_Delete(s);

    FStringBuilder_Finalize(&builder);
}

SII_UT_TESTCASE(utFStringTestFixture_NewChildFixture) void
test_0007(utFTestFixture *in_fixture)
{
    static sii_wchar abcdefghi[] = { 'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 0, };
    static sii_wchar bc[] = { 'b', 'c', 0, };
    static sii_wchar abc[] = { 'a', 'b', 'c', 0, };
    static sii_wchar bcdefghi[] = { 'b', 'c', 'd', 'e', 'f', 'g', 'h', 'i', 0, };
    FString *s, *ss;

    s = FString_NewSS(abcdefghi, SII_ARRAYSIZE(abcdefghi) - 1);
    ss = FString_MakeSubstring(s, 1, 3);
    SII_UT_ASSERT(FString_EqualCS(ss, bc));
    FString_Delete(ss);
    ss = FString_MakeSubstring(s, -1, 3);
    SII_UT_ASSERT(FString_EqualCS(ss, abc));
    FString_Delete(ss);
    ss = FString_MakeSubstring(s, 1, 100);
    SII_UT_ASSERT(FString_EqualCS(ss, bcdefghi));
    FString_Delete(ss);
    ss = FString_MakeSubstring(s, -100, 100);
    SII_UT_ASSERT(FString_EqualCS(ss, abcdefghi));
    FString_Delete(ss);
    ss = FString_MakeSubstring(s, -100, -50);
    SII_UT_ASSERT(FString_Length(ss) == 0);
    FString_Delete(ss);
    ss = FString_MakeSubstring(s, 50, 100);
    SII_UT_ASSERT(FString_Length(ss) == 0);
    FString_Delete(ss);
    ss = FString_MakeSubstring(s, 100, 1);
    SII_UT_ASSERT(FString_Length(ss) == 0);
    FString_Delete(ss);
    ss = FString_MakeSubstring(s, -1, -100);
    SII_UT_ASSERT(FString_Length(ss) == 0);
    FString_Delete(ss);
    ss = FString_MakeSubstring(s, 100, 50);
    SII_UT_ASSERT(FString_Length(ss) == 0);
    FString_Delete(ss);
    FString_Delete(s);
}

SII_UT_TESTCASE(utFStringTestFixture_NewChildFixture) void
test_0008(utFTestFixture *in_fixture)
{
    FString *s, *ss, *empty, *sss;

    s = FString_NewCSA(SII_T("abcdefghi"));
    ss = FString_MakeSubstring(s, 1, 3);
    empty = FString_NewSS(sii_nil, 0);
    sss = FString_NewCSA(SII_T("hoge"));
    SII_UT_ASSERT(FString_IndexOfFS(s, ss, 0) == 1);
    SII_UT_ASSERT(FString_IndexOfFS(s, ss, 1) == 1);
    SII_UT_ASSERT(FString_IndexOfFS(s, ss, 2) == -1);
    SII_UT_ASSERT(FString_IndexOfFS(s, ss, -1) == 1);
    SII_UT_ASSERT(FString_IndexOfFS(s, empty, -1) == 0);
    SII_UT_ASSERT(FString_IndexOfFS(s, empty, 100) == 9);
    SII_UT_ASSERT(FString_IndexOfFS(s, sss, 0) == -1);
    FString_Delete(ss);
    FString_Delete(empty);
    FString_Delete(sss);
    FString_Delete(s);
}

SII_UT_TESTCASE(utFStringTestFixture_NewChildFixture) void
test_0009(utFTestFixture *in_fixture)
{
    FString *s, *ss, *empty, *sss;

    s = FString_NewCSA(SII_T("abcdefghi"));
    ss = FString_MakeSubstring(s, 1, 3);
    empty = FString_NewSS(sii_nil, 0);
    sss = FString_NewCSA(SII_T("hoge"));
    SII_UT_ASSERT(FString_LastIndexOfFS(s, ss, FString_Length(s)) == 1);
    SII_UT_ASSERT(FString_LastIndexOfFS(s, ss, 3) == 1);
    SII_UT_ASSERT(FString_LastIndexOfFS(s, ss, 2) == 1);
    SII_UT_ASSERT(FString_LastIndexOfFS(s, ss, 1) == 1);
    SII_UT_ASSERT(FString_LastIndexOfFS(s, ss, 0) == -1);
    SII_UT_ASSERT(FString_LastIndexOfFS(s, ss, SII_INT_MAX) == 1);
    SII_UT_ASSERT(FString_LastIndexOfFS(s, empty, SII_INT_MAX) == FString_Length(s));
    SII_UT_ASSERT(FString_LastIndexOfFS(s, empty, -1) == 0);
    SII_UT_ASSERT(FString_LastIndexOfFS(s, sss, FString_Length(s)) == -1);
    FString_Delete(ss);
    FString_Delete(empty);
    FString_Delete(sss);
    FString_Delete(s);
}

SII_UT_TESTCASE(utFStringTestFixture_NewChildFixture) void
test_0010(utFTestFixture *in_fixture)
{
    FString *fmix, *fempty, *fupper, *flower;
    sii_wchar *s, *t;
    sii_wchar empty[] = {'\0'};
    sii_wchar mix[] =   {'A',0x0100,'a',0x0101,'\0'};
    sii_wchar upper[] = {'A',0x0100,'A',0x0100,'\0'};
    sii_wchar lower[] = {'a',0x0101,'a',0x0101,'\0'};
    sii_int i;

    fempty = FString_NewCS(empty);
    flower = FString_MakeLowerCase_Simple(fempty);
    fupper = FString_MakeUpperCase_Simple(fempty);
    SII_UT_ASSERT(FString_Length(flower) == 0 && *(FString_GetBuffer(flower)) == '\0');
    SII_UT_ASSERT(FString_Length(fupper) == 0 && *(FString_GetBuffer(fupper)) == '\0');
    FString_Delete(fempty);
    FString_Delete(flower);
    FString_Delete(fupper);

    fmix = FString_NewCS(mix);

    flower = FString_MakeLowerCase_Simple(fmix);
    SII_UT_ASSERT(FString_Length(flower) == FString_Length(fmix));
    s = lower;
    t = FString_GetBuffer(flower);
    for (i = 0; i < SII_ARRAYSIZE(mix); i++) {
        SII_UT_ASSERT(s[i] == t[i]);
    }
    FString_Delete(flower);

    fupper = FString_MakeUpperCase_Simple(fmix);
    SII_UT_ASSERT(FString_Length(fupper) == FString_Length(fmix));
    s = upper;
    t = FString_GetBuffer(fupper);
    for (i = 0; i < SII_ARRAYSIZE(mix); i++) {
        SII_UT_ASSERT(s[i] == t[i]);
    }
    FString_Delete(fupper);

    FString_Delete(fmix);
}

SII_UT_TESTCASE(utFStringTestFixture_NewChildFixture) void
test_0011(utFTestFixture *in_fixture)
{
    FString *fmix, *fempty, *fupper, *flower;
    sii_wchar *s, *t;
    sii_wchar empty[] = {'\0'};
    sii_wchar mix[] =   {'A',0x0100,0x0101,0x00df,       0x0130,       0xfb00,       0xfb03,              0xd801,0xdc00,0xd801,0xdc28,'a','\0'};
    sii_wchar lower[] = {'a',0x0101,0x0101,0x00df,       0x0069,0x0307,0xfb00,       0xfb03,              0xd801,0xdc28,0xd801,0xdc28,'a','\0'};
    sii_wchar upper[] = {'A',0x0100,0x0100,0x0053,0x0053,0x0130,       0x0046,0x0046,0x0046,0x0046,0x0049,0xd801,0xdc00,0xd801,0xdc00,'A','\0'};
    sii_int i;

    fempty = FString_NewCS(empty);
    flower = FString_MakeLowerCase_Full(fempty);
    fupper = FString_MakeUpperCase_Full(fempty);
    SII_UT_ASSERT(FString_Length(flower) == 0 && *(FString_GetBuffer(flower)) == '\0');
    SII_UT_ASSERT(FString_Length(fupper) == 0 && *(FString_GetBuffer(fupper)) == '\0');
    FString_Delete(fempty);
    FString_Delete(flower);
    FString_Delete(fupper);

    fmix = FString_NewCS(mix);

    flower = FString_MakeLowerCase_Full(fmix);
    SII_UT_ASSERT(FString_Length(flower) == SII_ARRAYSIZE(lower) - 1);
    s = lower;
    t = FString_GetBuffer(flower);
    for (i = 0; i < SII_ARRAYSIZE(mix); i++) {
        SII_UT_ASSERT(s[i] == t[i]);
    }
    FString_Delete(flower);

    fupper = FString_MakeUpperCase_Full(fmix);
    SII_UT_ASSERT(FString_Length(fupper) == SII_ARRAYSIZE(upper) - 1);
    s = upper;
    t = FString_GetBuffer(fupper);
    for (i = 0; i < SII_ARRAYSIZE(mix); i++) {
        SII_UT_ASSERT(s[i] == t[i]);
    }
    FString_Delete(fupper);

    FString_Delete(fmix);
}
