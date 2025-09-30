/* -*- indent-tabs-mode: nil; c-basic-offset: 4 -*-
 * vim: set sw=4 et :
 *
 * Copyright(c) 2009 ACCESS CO., LTD.
 * All rights are reserved by ACCESS CO., LTD., whether the whole or
 * part of the source code including any modifications.
 *
 */

#include <sii/unittest.h>
#include <sii/uri.h>
#include <sii/memory.h>
#include <sii/encode.h>

SII_UT_TESTCASE(sii_nil) void
test_GetJavascriptScheme(utFTestFixture *in_fixture)
{
    FURIString *uri;
    sii_int err, len;
    sii_bool ok;
    sii_wchar *buf;

    /* javascript:expression */
    sii_wchar s_javascript[] = {0x006a, 0x0061, 0x0076, 0x0061, 0x0073, 0x0063, 0x0072, 0x0069, 0x0070, 0x0074, 0x003a, 0x0065, 0x0078, 0x0070, 0x0072, 0x0065, 0x0073, 0x0073, 0x0069, 0x006f, 0x006e, 0x0000};
    /* javascript:exp:exp:exp */
    sii_wchar s_javascript_exp[] = {0x006a, 0x0061, 0x0076, 0x0061, 0x0073, 0x0063, 0x0072, 0x0069, 0x0070, 0x0074, 0x003a, 0x0065, 0x0078, 0x0070, 0x003a, 0x0065, 0x0078, 0x0070, 0x003a, 0x0065, 0x0078, 0x0070, 0x0000};


    (void)in_fixture;

    ok = sii_package_all_initialize();
    SII_ASSERT(ok);

    uri = FURIString_NewCS(s_javascript, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(err == SII_E_OK);
    SII_UT_ASSERT(uri->fComponentOffLen[FURIString_COMPONENT_TYPE_OPAQUE].off == 11 && uri->fComponentOffLen[FURIString_COMPONENT_TYPE_OPAQUE].len == 10);
    SII_UT_ASSERT(FURIString_GetPort(uri) == -1);
    len = FURIString_Length(uri);
    SII_UT_ASSERT(len == 21);
    buf = FURIString_PeekBuffer(uri);
    SII_UT_ASSERT(sii_uc_strncmp(buf, s_javascript, len) == 0);
    SII_UT_ASSERT(FURIString_GetSchemeId(uri) == FURIStringSchemeInfo_SCHEME_ID_JAVASCRIPT);
    FURIString_Delete(uri);

    uri = FURIString_NewCS(s_javascript_exp, FCodec_CHARSET_UTF8, &err);
    SII_ASSERT(err == SII_E_OK);
    SII_UT_ASSERT(uri->fComponentOffLen[FURIString_COMPONENT_TYPE_OPAQUE].off == 11 && uri->fComponentOffLen[FURIString_COMPONENT_TYPE_OPAQUE].len == 11);
    SII_UT_ASSERT(FURIString_GetPort(uri) == -1);
    len = FURIString_Length(uri);
    SII_UT_ASSERT(len == 22);
    buf = FURIString_PeekBuffer(uri);
    SII_UT_ASSERT(sii_uc_strncmp(buf, s_javascript_exp, len) == 0);
    SII_UT_ASSERT(FURIString_GetSchemeId(uri) == FURIStringSchemeInfo_SCHEME_ID_JAVASCRIPT);
    FURIString_Delete(uri);

    sii_package_all_finalize();
}
